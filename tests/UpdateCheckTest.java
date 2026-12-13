package org.p4pc.game;

import java.io.IOException;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicInteger;

/** The launcher's update check (UpdateCheck): versions, the release JSON, the schedule, the opt-out, and the request with a fake transport. Needs no device or network. */
final class UpdateCheckTest {
    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    private static final String RELEASE = "{\"url\":\"https://api.github.com/repos/Raikaru/Izanagi/releases/1\",\"html_url\":\"https://github.com/Raikaru/Izanagi/releases/tag/v0.1.6\","
            + "\"id\":1,\"author\":{\"login\":\"x\",\"html_url\":\"https://github.com/x\",\"tag_name\":\"v9.9.9\"},\"node_id\":\"RE_1\",\"tag_name\":\"v0.1.6\","
            + "\"target_commitish\":\"main\",\"name\":\"Izanagi v0.1.6\",\"draft\":false,\"prerelease\":false,\"assets\":[{\"name\":\"a.zip\",\"tag_name\":\"v8.8.8\"}],"
            + "\"body\":\"Notes with \\\"quotes\\\" and a tag_name: v7.7.7 inside text\"}";

    static final class MemoryStore implements UpdateCheck.Store {
        UpdateCheck.State state = new UpdateCheck.State();
        boolean enabled = true;
        int saves;

        @Override public UpdateCheck.State load() {
            final UpdateCheck.State copy = new UpdateCheck.State();
            copy.checkedMs = state.checkedMs;
            copy.answered = state.answered;
            copy.latest = state.latest;
            return copy;
        }

        @Override public void save(UpdateCheck.State s) {
            state = s;
            saves++;
        }

        @Override public boolean enabled() { return enabled; }

        @Override public void setEnabled(boolean on) { enabled = on; }
    }

    static final class FakeFetcher implements UpdateCheck.Fetcher {
        final AtomicInteger calls = new AtomicInteger();
        volatile String body = RELEASE;
        volatile boolean fail;
        volatile boolean block;
        final CountDownLatch started = new CountDownLatch(1);
        private final Object gate = new Object();
        private boolean cancelled;

        @Override public String fetch(String url) throws IOException {
            calls.incrementAndGet();
            check(url.equals(UpdateCheck.API_URL), "only the releases API is asked: " + url);
            if (block) {
                started.countDown();
                synchronized (gate) {
                    while (!cancelled) {
                        try {
                            gate.wait();
                        } catch (InterruptedException e) {
                            throw new IOException(e);
                        }
                    }
                }
                throw new IOException("cancelled");
            }
            if (fail) throw new IOException("offline");
            return body;
        }

        @Override public void cancel() {
            synchronized (gate) {
                cancelled = true;
                gate.notifyAll();
            }
        }
    }

    static final class FakeClock implements UpdateCheck.Clock {
        long now = 2_000_000_000_000L;

        @Override public long nowMs() { return now; }
    }

    public static void main(String[] args) throws Exception {
        // versions
        check(java.util.Arrays.equals(UpdateCheck.parseVersion("v0.1.6"), new int[] {0, 1, 6}), "v0.1.6");
        check(java.util.Arrays.equals(UpdateCheck.parseVersion("0.1.6"), new int[] {0, 1, 6}), "0.1.6");
        check(java.util.Arrays.equals(UpdateCheck.parseVersion("v0.1.5-12-gabc1234-debug"), new int[] {0, 1, 5}), "a describe name is the release it is after");
        check(java.util.Arrays.equals(UpdateCheck.parseVersion("v0.2"), new int[] {0, 2, 0}), "v0.2");
        check(UpdateCheck.parseVersion("abc1234") == null && UpdateCheck.parseVersion("") == null && UpdateCheck.parseVersion(null) == null, "a bare hash is no version");
        check(UpdateCheck.parseVersion("v1") == null && UpdateCheck.parseVersion("v1.2.3.4") == null && UpdateCheck.parseVersion("v1..2") == null, "malformed");
        check(UpdateCheck.parseVersion("v99999999.1.1") == null, "absurd numbers");
        check(UpdateCheck.compare(UpdateCheck.parseVersion("v0.1.9"), UpdateCheck.parseVersion("v0.1.10")) < 0, "9 < 10 numerically");
        check(UpdateCheck.compare(UpdateCheck.parseVersion("v0.2.0"), UpdateCheck.parseVersion("v0.1.10")) > 0, "minor wins");
        check(UpdateCheck.compare(UpdateCheck.parseVersion("v1.0.0"), UpdateCheck.parseVersion("v1.0")) == 0, "a missing patch is 0");

        // the release JSON
        check("v0.1.6".equals(UpdateCheck.parseRelease(RELEASE)), "the top-level tag, not the author's or the asset's");
        check("".equals(UpdateCheck.parseRelease("{\"tag_name\":\"v0.1.7\",\"draft\":true}")), "a draft is never offered");
        check("".equals(UpdateCheck.parseRelease("{\"tag_name\":\"v0.1.7\",\"prerelease\":true}")), "a prerelease is never offered");
        check("v0.1.8".equals(UpdateCheck.parseRelease("{ \"tag_name\" : \"v0.1.8\" , \"name\" : \"x\" }")), "spaces");
        check("v0.1.6".equals(UpdateCheck.parseRelease(RELEASE.substring(0, RELEASE.indexOf("\"target_commitish\"")))), "cut off after the tag is enough");
        check(UpdateCheck.parseRelease("{\"tag_name\":\"nightly\"}") == null && UpdateCheck.parseRelease("{\"name\":\"x\"}") == null
                && UpdateCheck.parseRelease("[]") == null && UpdateCheck.parseRelease("") == null && UpdateCheck.parseRelease(null) == null, "no usable tag");
        check(UpdateCheck.parseRelease("{\"tag_name\":\"v0.1.6\\\"><script>\"}") == null && UpdateCheck.parseRelease("{\"tag_name\":\"v0.1.6 \"}") == null, "only a plain version");
        check(UpdateCheck.parseRelease("{\"message\":\"Not Found\"}") == null && UpdateCheck.parseRelease("{\"a\":{\"tag_name\":\"v5.0.0\"}}") == null, "errors and nested keys");
        check(UpdateCheck.parseRelease("{\"tag_name\":\"v0.1.6") == null, "cut inside the tag");

        // the schedule
        check(UpdateCheck.due(0, true, 1_000_000L), "never asked");
        check(!UpdateCheck.due(1_000_000L, true, 1_000_000L + 3_600_000L) && !UpdateCheck.due(1_000_000L, true, 1_000_000L + UpdateCheck.INTERVAL_MS - 1)
                && UpdateCheck.due(1_000_000L, true, 1_000_000L + UpdateCheck.INTERVAL_MS), "a day after an answer");
        check(!UpdateCheck.due(1_000_000L, false, 1_000_000L + 3_600_000L) && UpdateCheck.due(1_000_000L, false, 1_000_000L + UpdateCheck.RETRY_MS), "three hours after a failure");
        check(UpdateCheck.due(2_000_000L, true, 1_000_000L), "a stamp in the future");

        // the check
        final MemoryStore store = new MemoryStore();
        final FakeFetcher net = new FakeFetcher();
        final FakeClock clock = new FakeClock();
        final AtomicInteger changes = new AtomicInteger();
        UpdateCheck u = new UpdateCheck(store, net, clock, "v0.1.5");
        u.setOnChange(changes::incrementAndGet);
        check(u.versionKnown(), "version known");
        check(u.startIfDue() && u.await(5000), "the first start asks");
        UpdateCheck.Status s = u.status();
        check(net.calls.get() == 1 && s.enabled && s.available && !s.current && !s.failed && "v0.1.6".equals(s.latest), "an update is available");
        check(s.url.equals("https://github.com/Raikaru/Izanagi/releases/tag/v0.1.6"), "the release page: " + s.url);
        check(UpdateCheck.describe(s).equals("v0.1.6 is available."), UpdateCheck.describe(s));
        for (int i = 0; i < 400 && changes.get() < 1; i++) Thread.sleep(5); // the change callback runs just after the request ends
        check(changes.get() == 1 && store.state.checkedMs == clock.now && store.state.answered && "v0.1.6".equals(store.state.latest), "the answer is kept");

        // the next start within the day: no request, the answer still known (works offline)
        clock.now += 3_600_000L;
        net.fail = true;
        u = new UpdateCheck(store, net, clock, "v0.1.5");
        check(!u.startIfDue() && net.calls.get() == 1, "no second request within a day");
        check(u.status().available && "v0.1.6".equals(u.status().latest) && !u.status().failed, "known from the cache, offline");

        // a day later, offline: no answer, silently; the earlier answer stays; not asked again for three hours
        clock.now += UpdateCheck.INTERVAL_MS;
        check(u.startIfDue() && u.await(5000) && net.calls.get() == 2, "asked a day later");
        s = u.status();
        check(s.failed && s.available && !store.state.answered && store.state.checkedMs == clock.now, "failed quietly; the old answer stays");
        check(UpdateCheck.describe(s).equals("v0.1.6 is available."), "still says so");
        clock.now += 3_600_000L;
        check(!u.startIfDue() && net.calls.get() == 2, "not within three hours");
        clock.now += 2 * 3_600_000L;
        net.fail = false;
        net.body = "{\"tag_name\":\"v0.1.7\",\"draft\":false,\"prerelease\":false}";
        check(u.startIfDue() && u.await(5000) && net.calls.get() == 3 && u.status().available && "v0.1.7".equals(u.status().latest) && !u.status().failed, "retried after three hours");

        // the same release or a newer build: not an update
        check(!new UpdateCheck(store, net, clock, "v0.1.7").status().available && new UpdateCheck(store, net, clock, "v0.1.7").status().current, "up to date");
        check(!new UpdateCheck(store, net, clock, "v0.2.0-4-gdeadbee").status().available, "a newer build");
        check(new UpdateCheck(store, net, clock, "v0.1.5-3-gabc").status().available, "a build after v0.1.5 is still older than v0.1.7");

        // a prerelease or an error body is not an update; an unknown version never asks
        final MemoryStore fresh = new MemoryStore();
        final FakeFetcher net2 = new FakeFetcher();
        net2.body = "{\"tag_name\":\"v0.3.0\",\"prerelease\":true}";
        UpdateCheck v = new UpdateCheck(fresh, net2, clock, "v0.1.5");
        check(v.startIfDue() && v.await(5000) && !v.status().available && !v.status().failed && fresh.state.answered, "a prerelease is an answer, not an update");
        final MemoryStore errs = new MemoryStore();
        net2.body = "{\"message\":\"API rate limit exceeded\"}";
        v = new UpdateCheck(errs, net2, clock, "v0.1.5");
        check(v.startIfDue() && v.await(5000) && v.status().failed && !v.status().available, "an error body is no answer");
        v = new UpdateCheck(new MemoryStore(), net2, clock, "abc1234");
        check(!v.versionKnown() && !v.startIfDue() && !v.checkNow(), "an unknown version never asks");

        // the opt-out
        final MemoryStore off = new MemoryStore();
        off.enabled = false;
        final FakeFetcher net3 = new FakeFetcher();
        UpdateCheck o = new UpdateCheck(off, net3, clock, "v0.1.5");
        check(!o.startIfDue() && net3.calls.get() == 0, "off: no request at start");
        check(!o.status().enabled && !o.status().available && UpdateCheck.describe(o.status()).equals("Update check is off."), "off: nothing is shown");
        check(o.checkNow() && o.await(5000) && net3.calls.get() == 1, "the player asked: allowed");
        check(!o.status().available, "still off: nothing is shown");
        off.setEnabled(true);
        check(o.status().available && "v0.1.6".equals(o.status().latest), "turned on: the answer is there");

        // a cancel: the request ends, no verdict is kept, the next start asks again
        final MemoryStore cs = new MemoryStore();
        final FakeFetcher net4 = new FakeFetcher();
        net4.block = true;
        final UpdateCheck c = new UpdateCheck(cs, net4, clock, "v0.1.5");
        final AtomicInteger cancelChanges = new AtomicInteger();
        c.setOnChange(cancelChanges::incrementAndGet);
        check(c.startIfDue() && net4.started.await(5, TimeUnit.SECONDS), "running");
        check(c.status().checking && !c.checkNow(), "one at a time");
        c.cancel();
        check(c.await(2000) && !c.status().checking, "ended by the cancel");
        check(cs.saves == 0 && cs.state.checkedMs == 0 && cancelChanges.get() == 0, "nothing kept, nobody told");
        net4.block = false;
        check(new UpdateCheck(cs, net4, clock, "v0.1.5").startIfDue(), "the next start asks again");

        // https only
        boolean refused = false;
        try {
            new UpdateCheck.HttpFetcher().fetch("http://example.invalid/x");
        } catch (IOException e) {
            refused = true;
        }
        check(refused, "plain http is refused");
        System.out.println("UpdateCheckTest: ok");
    }
}
