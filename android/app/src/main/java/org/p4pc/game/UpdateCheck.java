package org.p4pc.game;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.nio.charset.StandardCharsets;
import java.util.Locale;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * The launcher's update check (the desktop game does the same in C: src/platform/diag/p4update.c). There is no store to update the app, so the launcher asks GitHub
 * whether a newer release of Raikaru/Izanagi exists: one HTTPS GET of the "latest release" API, at most once a day (a failed attempt, such as being offline,
 * after three hours), on a background thread the launcher never waits for, cancelled when the launcher closes. The request carries no identifier of the player or the
 * device (a fixed User-Agent). The answer is cached in the app's preferences, so an offline start still shows the last known release; offline, nothing is said.
 * Off with the launcher's "Check for updates" box. No telemetry. This file has no Android classes, so a host JDK tests it (tests/UpdateCheckTest.java).
 */
final class UpdateCheck {
    static final String API_URL = "https://api.github.com/repos/Raikaru/Izanagi/releases/latest";
    static final String PAGE_URL = "https://github.com/Raikaru/Izanagi/releases/tag/";
    static final long INTERVAL_MS = 24L * 3600 * 1000;
    static final long RETRY_MS = 3L * 3600 * 1000;
    private static final int BODY_CAP = 256 * 1024;

    /** What is kept between runs (the launcher backs it with SharedPreferences). */
    static final class State {
        long checkedMs;
        boolean answered;
        String latest = "";
    }

    interface Store {
        State load();

        void save(State state);

        boolean enabled();

        void setEnabled(boolean on);
    }

    /** The transport: the body of a 200 answer, or an IOException for anything else. Cancelled from another thread, it ends the read with an IOException. */
    interface Fetcher {
        String fetch(String url) throws IOException;

        void cancel();
    }

    interface Clock {
        long nowMs();
    }

    /** What the launcher shows. */
    static final class Status {
        final boolean enabled;
        final boolean available;
        final boolean current;
        final boolean checking;
        final boolean failed;
        final String latest;
        final String url;

        Status(boolean enabled, boolean available, boolean current, boolean checking, boolean failed, String latest) {
            this.enabled = enabled;
            this.available = available;
            this.current = current;
            this.checking = checking;
            this.failed = failed;
            this.latest = latest;
            this.url = latest.isEmpty() ? "" : PAGE_URL + latest;
        }
    }

    // ---- the pure parts ----

    private static final Pattern VERSION = Pattern.compile("^[vV]?(\\d{1,6})\\.(\\d{1,6})(?:\\.(\\d{1,6}))?(?:[-+].*)?$");

    /** "v0.1.6", "0.1.6", "v0.1.5-12-gabc1234-debug", "v0.2": the numbers, or null when it is not a version (a bare commit hash is not). */
    static int[] parseVersion(String text) {
        if (text == null) return null;
        final Matcher m = VERSION.matcher(text.trim());
        if (!m.matches()) return null;
        return new int[] {Integer.parseInt(m.group(1)), Integer.parseInt(m.group(2)), m.group(3) == null ? 0 : Integer.parseInt(m.group(3))};
    }

    static int compare(int[] a, int[] b) {
        for (int i = 0; i < 3; i++) {
            if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
        }
        return 0;
    }

    /** True when a request is due: never asked, or the last attempt is old enough (a day after an answer, three hours after a failure); a stamp in the future is due. */
    static boolean due(long checkedMs, boolean answered, long nowMs) {
        if (checkedMs <= 0 || checkedMs > nowMs) return true;
        return nowMs - checkedMs >= (answered ? INTERVAL_MS : RETRY_MS);
    }

    /**
     * The tag of a GitHub release object: only a top-level "tag_name" counts (the author's and the assets' objects are other things). Returns the tag, "" for a draft or
     * prerelease (never offered), or null when there is no usable tag. A body cut off after the tag is enough.
     */
    static String parseRelease(String json) {
        if (json == null) return null;
        int i = skipSpace(json, 0);
        if (i >= json.length() || json.charAt(i) != '{') return null;
        int depth = 0;
        String tag = null;
        boolean draft = false, pre = false;
        final int n = json.length();
        while (i < n) {
            final char c = json.charAt(i);
            if (c == '{' || c == '[') {
                depth++;
                i++;
            } else if (c == '}' || c == ']') {
                depth--;
                i++;
            } else if (c == '"') {
                final int[] end = {i};
                final String text = readString(json, end);
                if (text == null) break;
                int q = skipSpace(json, end[0]);
                if (depth == 1 && q < n && json.charAt(q) == ':') {
                    q = skipSpace(json, q + 1);
                    if (text.equals("tag_name") && q < n && json.charAt(q) == '"') {
                        final int[] e2 = {q};
                        final String value = readString(json, e2);
                        if (value != null) tag = value;
                    } else if (text.equals("draft") && json.startsWith("true", q)) {
                        draft = true;
                    } else if (text.equals("prerelease") && json.startsWith("true", q)) {
                        pre = true;
                    }
                }
                i = Math.max(q, i + 1);
            } else {
                i++;
            }
        }
        if (tag == null || tag.length() >= 32 || parseVersion(tag) == null || !tag.matches("[A-Za-z0-9._+-]+")) return null;
        return draft || pre ? "" : tag;
    }

    private static int skipSpace(String s, int i) {
        while (i < s.length() && Character.isWhitespace(s.charAt(i))) i++;
        return i;
    }

    /** The string at the quote at end[0], unescaped for \" and \\ only; end[0] moves past the closing quote. Null when cut off. */
    private static String readString(String s, int[] end) {
        final StringBuilder out = new StringBuilder();
        int p = end[0] + 1;
        while (p < s.length() && s.charAt(p) != '"') {
            char c = s.charAt(p++);
            if (c == '\\' && p < s.length()) {
                c = s.charAt(p++);
                if (c != '"' && c != '\\') out.append('\\');
            }
            out.append(c);
        }
        if (p >= s.length()) return null;
        end[0] = p + 1;
        return out.toString();
    }

    // ---- the running check ----

    private final Store store;
    private final Fetcher fetcher;
    private final Clock clock;
    private final int[] current;
    private final Object lock = new Object();
    private State state;
    private boolean checking, failed, cancelled;
    private Thread thread;
    private Runnable onChange;

    /** `version` is this app's version name ("v0.1.5-3-gabc"); an unparseable one (a bare hash) means no check is ever made. */
    UpdateCheck(Store store, Fetcher fetcher, Clock clock, String version) {
        this.store = store;
        this.fetcher = fetcher;
        this.clock = clock;
        this.current = parseVersion(version);
        this.state = store.load();
    }

    boolean versionKnown() {
        return current != null;
    }

    /** Called (on the checker's thread) when a request ends. */
    void setOnChange(Runnable onChange) {
        this.onChange = onChange;
    }

    /** Starts a request when the setting is on and one is due. Returns whether it started one. */
    boolean startIfDue() {
        synchronized (lock) {
            if (!store.enabled() || current == null || !due(state.checkedMs, state.answered, clock.nowMs())) return false;
            return startLocked();
        }
    }

    /** The player asked ("Check now"): a request whatever the clock says, even with the setting off. False when one is running or the version is unknown. */
    boolean checkNow() {
        synchronized (lock) {
            return startLocked();
        }
    }

    private boolean startLocked() {
        if (checking || current == null) return false;
        checking = true;
        cancelled = false;
        thread = new Thread(this::run, "p4update");
        thread.setDaemon(true);
        thread.start();
        return true;
    }

    private void run() {
        String tag = null;
        boolean ok = false;
        try {
            final String body = fetcher.fetch(API_URL);
            tag = parseRelease(body);
            ok = tag != null;
        } catch (IOException | RuntimeException e) {
            ok = false;
        }
        synchronized (lock) {
            if (!cancelled) {
                final State next = new State();
                next.checkedMs = clock.nowMs();
                next.answered = ok;
                next.latest = ok && !tag.isEmpty() ? tag : state.latest;
                state = next;
                failed = !ok;
                store.save(next);
            }
            checking = false;
            lock.notifyAll();
        }
        final Runnable changed = onChange;
        if (changed != null && !cancelled) changed.run();
    }

    /** Stops a running request (the launcher is closing): no verdict is kept, the next start asks again. Waits a moment for the thread, never long. */
    void cancel() {
        final Thread t;
        synchronized (lock) {
            cancelled = true;
            t = thread;
        }
        fetcher.cancel();
        if (t != null && t != Thread.currentThread()) {
            try {
                t.join(300);
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
            }
        }
    }

    /** Waits for a running request (a test). True when none is running. */
    boolean await(long ms) {
        final long end = System.currentTimeMillis() + ms;
        synchronized (lock) {
            while (checking) {
                final long left = end - System.currentTimeMillis();
                if (left <= 0) return false;
                try {
                    lock.wait(left);
                } catch (InterruptedException e) {
                    Thread.currentThread().interrupt();
                    return false;
                }
            }
            return true;
        }
    }

    Status status() {
        synchronized (lock) {
            final boolean enabled = store.enabled();
            boolean available = false, isCurrent = false;
            String latest = "";
            final int[] v = enabled && current != null ? parseVersion(state.latest) : null;
            if (v != null) {
                latest = state.latest;
                available = compare(v, current) > 0;
                isCurrent = !available;
            }
            return new Status(enabled, available, isCurrent, checking, failed, latest);
        }
    }

    // ---- the transport ----

    /** HttpURLConnection, with timeouts; cancel() disconnects, which ends a blocked read. */
    static final class HttpFetcher implements Fetcher {
        private volatile HttpURLConnection connection;

        @Override
        public String fetch(String url) throws IOException {
            if (!url.startsWith("https://")) throw new IOException("not https");
            final HttpURLConnection c = (HttpURLConnection) java.net.URI.create(url).toURL().openConnection();
            connection = c;
            try {
                c.setConnectTimeout(6000);
                c.setReadTimeout(8000);
                c.setInstanceFollowRedirects(false);
                c.setUseCaches(false);
                c.setRequestProperty("Accept", "application/vnd.github+json");
                c.setRequestProperty("User-Agent", "Izanagi-update-check");
                c.setRequestProperty("X-GitHub-Api-Version", "2022-11-28");
                if (c.getResponseCode() != 200) throw new IOException("HTTP " + c.getResponseCode());
                try (InputStream in = c.getInputStream()) {
                    final ByteArrayOutputStream out = new ByteArrayOutputStream();
                    final byte[] buf = new byte[8192];
                    int n;
                    while ((n = in.read(buf)) > 0 && out.size() < BODY_CAP) out.write(buf, 0, n);
                    return new String(out.toByteArray(), StandardCharsets.UTF_8);
                }
            } finally {
                c.disconnect();
                connection = null;
            }
        }

        @Override
        public void cancel() {
            final HttpURLConnection c = connection;
            if (c != null) c.disconnect();
        }
    }

    static String describe(Status s) {
        if (!s.enabled) return "Update check is off.";
        if (s.checking) return "Checking for a newer release...";
        if (s.available) return String.format(Locale.US, "%s is available.", s.latest);
        if (s.current) return "This is the latest release.";
        return s.failed ? "Could not check for updates (offline?)." : "Not checked yet.";
    }
}
