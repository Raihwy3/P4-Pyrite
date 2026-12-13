package org.p4pc.game;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashSet;
import java.util.List;
import java.util.Set;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/**
 * The part of "Import mod" that needs no Android classes (so a host JDK tests it): unpacking a mod archive into a staging folder without
 * trusting its names, and finding the mod inside what was unpacked. The game's own parser (ModInstaller.nativeCheck) judges the result;
 * this class only refuses what could write outside the staging folder or fill the phone.
 */
final class ModArchive {
    /** Most files in one archive, and most bytes they may unpack to. A mod with models and textures is tens of megabytes. */
    static final int MAX_ENTRIES = 20000;
    static final long MAX_BYTES = 768L << 20;
    static final String MANIFEST = "mod.ini";

    /** A refusal the player can read: it is shown as it is. */
    static final class Refused extends Exception {
        /** Which mod was refused ("Name 1.0 (id)") when its manifest was read, else null. */
        final String mod;

        Refused(String reason) {
            this(reason, null);
        }

        Refused(String reason, String mod) {
            super(reason);
            this.mod = mod;
        }
    }

    private ModArchive() {}

    /** What one import may unpack in total (an archive or a picked folder). */
    static final class Budget {
        int files;
        long bytes;

        void file() throws Refused {
            if (++files > MAX_ENTRIES) throw new Refused("it holds more than " + MAX_ENTRIES + " files");
        }

        void bytes(int n) throws Refused {
            bytes += n;
            if (bytes > MAX_BYTES) throw new Refused("it unpacks to more than " + (MAX_BYTES >> 20) + " MB");
        }
    }

    /** True for the entries a mod does not contain: macOS resource folders, hidden files (.DS_Store, .git), the way `p4mod pack` leaves them out. */
    static boolean skipped(String[] parts) {
        for (String part : parts) {
            if (part.equals("__MACOSX") || part.startsWith(".")) return true;
        }
        return false;
    }

    /** The entry's path parts, or Refused for a name that points outside the folder (absolute, "..", a drive). */
    static String[] parts(String name) throws Refused {
        final String slashed = name.replace('\\', '/');
        if (slashed.startsWith("/") || slashed.matches("^[A-Za-z]:.*")) {
            throw new Refused("the archive holds an absolute path (" + shown(name) + ")");
        }
        final List<String> parts = new ArrayList<>();
        for (String part : slashed.split("/")) {
            if (part.isEmpty() || part.equals(".")) continue;
            if (part.equals("..")) throw new Refused("the archive holds a path that leaves its folder (" + shown(name) + ")");
            if (part.indexOf('\0') >= 0) throw new Refused("the archive holds a name with a NUL byte");
            parts.add(part);
        }
        return parts.toArray(new String[0]);
    }

    /** String.join needs API 26; the minimum here is 24. */
    static String join(String separator, String[] parts) {
        final StringBuilder out = new StringBuilder();
        for (int i = 0; i < parts.length; i++) out.append(i > 0 ? separator : "").append(parts[i]);
        return out.toString();
    }

    static boolean isLink(File file) {
        try {
            final File parent = file.getAbsoluteFile().getParentFile();
            final File resolved = parent == null ? file.getCanonicalFile() : new File(parent.getCanonicalFile(), file.getName());
            return !resolved.equals(file.getCanonicalFile());
        } catch (IOException e) {
            return true;
        }
    }

    /** The whole file as UTF-8 text, "" when it cannot be read (java.nio.file.Files needs API 26). */
    static String readText(File file) {
        try (InputStream in = new java.io.FileInputStream(file)) {
            final java.io.ByteArrayOutputStream out = new java.io.ByteArrayOutputStream();
            final byte[] buffer = new byte[8192];
            int n;
            while ((n = in.read(buffer)) > 0) out.write(buffer, 0, n);
            return new String(out.toByteArray(), java.nio.charset.StandardCharsets.UTF_8);
        } catch (IOException e) {
            return "";
        }
    }

    static void writeText(File file, String text) throws IOException {
        try (OutputStream out = new FileOutputStream(file)) {
            out.write(text.getBytes(java.nio.charset.StandardCharsets.UTF_8));
        }
    }

    private static String shown(String name) {
        final StringBuilder out = new StringBuilder();
        for (int i = 0; i < name.length() && out.length() < 80; i++) {
            final char c = name.charAt(i);
            out.append(c < 32 || c > 126 ? '?' : c);
        }
        return out.toString();
    }

    /** Unpacks the zip into `dir` (which must exist and be empty). Returns the number of files written. */
    static int unzip(InputStream in, File dir) throws IOException, Refused {
        final Set<String> seen = new HashSet<>();
        final byte[] buffer = new byte[64 * 1024];
        final String root = dir.getCanonicalPath() + File.separator;
        final Budget budget = new Budget();
        try (ZipInputStream zip = new ZipInputStream(in)) {
            ZipEntry entry;
            while ((entry = zip.getNextEntry()) != null) {
                final String[] parts;
                try {
                    parts = parts(entry.getName());
                } catch (IllegalArgumentException e) {
                    throw new Refused("the archive holds a name that cannot be read");
                }
                if (parts.length == 0 || skipped(parts)) continue;
                final File target = new File(dir, join(File.separator, parts));
                if (!target.getCanonicalPath().startsWith(root)) {
                    throw new Refused("the archive holds a path that leaves its folder (" + shown(entry.getName()) + ")");
                }
                if (entry.isDirectory()) {
                    if (!target.isDirectory() && !target.mkdirs()) throw new IOException("cannot create " + target);
                    continue;
                }
                if (!seen.add(join("/", parts))) throw new Refused("the archive lists " + shown(entry.getName()) + " twice");
                budget.file();
                final File parent = target.getParentFile();
                if (!parent.isDirectory() && !parent.mkdirs()) throw new Refused("the archive uses " + shown(parts[0]) + " as both a file and a folder");
                try (OutputStream out = new FileOutputStream(target)) {
                    int n;
                    while ((n = zip.read(buffer)) > 0) {
                        budget.bytes(n);
                        out.write(buffer, 0, n);
                    }
                }
            }
        }
        if (budget.files == 0) throw new Refused("the archive is empty, or not a zip file");
        return budget.files;
    }

    /**
     * The folder inside `stage` that is the mod: `stage` itself when mod.ini is at its top, else the one folder below it that has a mod.ini
     * (what `p4mod pack` writes: a single top folder named for the mod id).
     */
    static File findMod(File stage) throws Refused {
        if (new File(stage, MANIFEST).isFile()) return stage;
        final File[] children = stage.listFiles();
        final List<File> mods = new ArrayList<>();
        if (children != null) {
            Arrays.sort(children);
            for (File child : children) {
                if (child.isDirectory() && !child.getName().startsWith(".") && new File(child, MANIFEST).isFile()) mods.add(child);
            }
        }
        if (mods.size() == 1) return mods.get(0);
        if (mods.size() > 1) {
            throw new Refused("it holds " + mods.size() + " mods (" + mods.get(0).getName() + ", " + mods.get(1).getName()
                    + (mods.size() > 2 ? ", ..." : "") + "); import them one at a time");
        }
        throw new Refused("no " + MANIFEST + " found: a mod is a folder with a mod.ini at its top (or a zip of such a folder)");
    }

    /** Deletes a file or a folder with everything below it (read-only files included). Never follows a link out of the folder. */
    static void deleteTree(File file) {
        final File[] children = file.isDirectory() && !isLink(file) ? file.listFiles() : null;
        if (children != null) {
            for (File child : children) deleteTree(child);
        }
        file.setWritable(true);
        file.delete();
    }
}
