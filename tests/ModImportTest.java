package org.p4pc.game;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.Arrays;
import java.util.TreeSet;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

/** The Android mod import and bundled-mod logic that needs no device: archive unpacking, mod location, the APK-assets copy, the p4pc.ini lines. */
final class ModImportTest {
    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    private static byte[] zip(String... namesAndText) throws IOException {
        final ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        try (ZipOutputStream out = new ZipOutputStream(bytes)) {
            for (int i = 0; i < namesAndText.length; i += 2) {
                out.putNextEntry(new ZipEntry(namesAndText[i]));
                if (!namesAndText[i].endsWith("/")) out.write(namesAndText[i + 1].getBytes(StandardCharsets.UTF_8));
                out.closeEntry();
            }
        }
        return bytes.toByteArray();
    }

    private static File temp() throws IOException {
        return Files.createTempDirectory("p4pc-modimport").toFile();
    }

    private static String refusal(byte[] archive) throws IOException {
        final File dir = temp();
        try {
            ModArchive.unzip(new ByteArrayInputStream(archive), dir);
            return null;
        } catch (ModArchive.Refused e) {
            return e.getMessage();
        } finally {
            ModArchive.deleteTree(dir);
        }
    }

    private static String text(File file) throws IOException {
        try (InputStream in = new FileInputStream(file)) {
            return new String(in.readAllBytes(), StandardCharsets.UTF_8);
        }
    }

    public static void main(String[] args) throws Exception {
        archives();
        bundled();
        config();
        System.out.println("ModImportTest: PASS");
    }

    private static void archives() throws Exception {
        // `p4mod pack` writes one top folder named for the id; a hand-made zip may have mod.ini at its top.
        File dir = temp();
        check(ModArchive.unzip(new ByteArrayInputStream(zip("my.mod/", "", "my.mod/mod.ini", "[mod]\n", "my.mod/files/DATA/A.TXT", "a",
                "__MACOSX/my.mod/._mod.ini", "x", "my.mod/.DS_Store", "x")), dir) == 2, "hidden and __MACOSX entries are left out");
        check(new File(dir, "my.mod/files/DATA/A.TXT").isFile() && !new File(dir, "__MACOSX").exists()
                && !new File(dir, "my.mod/.DS_Store").exists(), "unpacked files");
        check(ModArchive.findMod(dir).equals(new File(dir, "my.mod")), "single top folder");
        ModArchive.deleteTree(dir);

        dir = temp();
        ModArchive.unzip(new ByteArrayInputStream(zip("mod.ini", "[mod]\n", "main.luau", "print(1)")), dir);
        check(ModArchive.findMod(dir).equals(dir), "mod.ini at the top");
        ModArchive.deleteTree(dir);

        dir = temp();
        ModArchive.unzip(new ByteArrayInputStream(zip("a\\mod.ini", "[mod]\n", "a\\files\\DATA\\B.TXT", "b")), dir);
        check(new File(dir, "a/files/DATA/B.TXT").isFile(), "backslash separators from a Windows zip");
        ModArchive.deleteTree(dir);

        // names that leave the folder, absolute names, drives, doubles, empties, non-zips
        check(refusal(zip("../evil.txt", "x")).contains("leaves its folder"), "dotdot");
        check(refusal(zip("a/../../evil.txt", "x")).contains("leaves its folder"), "nested dotdot");
        check(refusal(zip("/etc/passwd", "x")).contains("absolute"), "absolute");
        check(refusal(zip("C:/Windows/x", "x")).contains("absolute"), "drive");
        check(refusal(zip("a/mod.ini", "x", "a//mod.ini", "y")).contains("twice"), "duplicate entry");
        check(refusal(zip("a/", "")).contains("empty"), "directories only");
        check(refusal("this is not a zip".getBytes(StandardCharsets.UTF_8)).contains("not a zip"), "garbage");
        check(refusal(zip("a", "x", "a/b", "y")).contains("both a file and a folder"), "file then folder of the same name");

        // findMod
        dir = temp();
        new File(dir, "one").mkdirs();
        new File(dir, "two").mkdirs();
        Files.write(new File(dir, "one/mod.ini").toPath(), "[mod]".getBytes(StandardCharsets.UTF_8));
        Files.write(new File(dir, "two/mod.ini").toPath(), "[mod]".getBytes(StandardCharsets.UTF_8));
        try {
            ModArchive.findMod(dir);
            check(false, "two mods in one archive");
        } catch (ModArchive.Refused e) {
            check(e.getMessage().contains("2 mods") && e.getMessage().contains("one") && e.getMessage().contains("two"), e.getMessage());
        }
        ModArchive.deleteTree(dir);
        dir = temp();
        new File(dir, "empty").mkdirs();
        try {
            ModArchive.findMod(dir);
            check(false, "no mod.ini");
        } catch (ModArchive.Refused e) {
            check(e.getMessage().contains("mod.ini"), e.getMessage());
        }
        ModArchive.deleteTree(dir);

        // the byte budget: a bomb stops at the limit rather than filling the phone (the budget object, not 768 MB of test data)
        final ModArchive.Budget budget = new ModArchive.Budget();
        budget.bytes((int) (ModArchive.MAX_BYTES >> 1));
        budget.bytes((int) (ModArchive.MAX_BYTES >> 1));
        try {
            budget.bytes(1);
            check(false, "over the byte budget");
        } catch (ModArchive.Refused e) {
            check(e.getMessage().contains("MB"), e.getMessage());
        }
    }

    private static final class FakeAssets implements BundledMods.Source {
        final File root;
        int opens;

        FakeAssets(File root) {
            this.root = root;
        }

        @Override
        public String[] list(String path) {
            final String[] names = new File(root, path).list();
            return names == null ? new String[0] : names;
        }

        @Override
        public InputStream open(String path) throws IOException {
            opens++;
            return new FileInputStream(new File(root, path));
        }
    }

    private static void put(File root, String path, String text) throws IOException {
        final File file = new File(root, path);
        file.getParentFile().mkdirs();
        Files.write(file.toPath(), text.getBytes(StandardCharsets.UTF_8));
    }

    private static void bundled() throws Exception {
        final File assets = temp(), files = temp();
        final FakeAssets source = new FakeAssets(assets);
        check(BundledMods.sync(source, files, "v1") == null, "an APK without mods has no bundled folder");
        put(assets, "mods/p4pc.one/mod.ini", "[mod]\nid = p4pc.one\n");
        put(assets, "mods/p4pc.one/files/DATA/A.TXT", "a");
        put(assets, "mods/p4pc.two/mod.ini", "[mod]\nid = p4pc.two\n");

        File out = BundledMods.sync(source, files, "v1");
        check(out != null && out.equals(new File(files, "bundled-mods")), "bundled folder");
        check(text(new File(out, "p4pc.one/files/DATA/A.TXT")).equals("a") && new File(out, "p4pc.two/mod.ini").isFile(), "contents");
        check(!new File(out, "p4pc.one/mod.ini").canWrite(), "shipped files are read-only");
        final int opens = source.opens;
        check(BundledMods.sync(source, files, "v1").equals(out) && source.opens == opens, "the same APK unpacks nothing again");

        // an update: the folder is replaced, a mod that left the APK goes, nothing half-written stays
        put(assets, "mods/p4pc.one/mod.ini", "[mod]\nid = p4pc.one\nversion = 2\n");
        ModArchive.deleteTree(new File(assets, "mods/p4pc.two"));
        out = BundledMods.sync(source, files, "v2");
        check(text(new File(out, "p4pc.one/mod.ini")).contains("version = 2") && !new File(out, "p4pc.two").exists(), "replaced on update");
        check(!new File(files, "bundled-mods.new").exists(), "no scratch left");
        check(new TreeSet<>(Arrays.asList(out.list())).toString().equals("[p4pc.one]"), "only the new set");

        // a player's own copy is never in this folder: removing the APK's mods leaves the player root alone
        final File player = new File(files, "mods");
        put(files, "mods/p4pc.one/mod.ini", "player copy");
        ModArchive.deleteTree(new File(assets, "mods"));
        check(BundledMods.sync(source, files, "v3") == null && !new File(files, "bundled-mods").exists(), "mods dropped from the APK");
        check(text(new File(player, "p4pc.one/mod.ini")).equals("player copy"), "player root untouched");
        ModArchive.deleteTree(assets);
        ModArchive.deleteTree(files);
    }

    private static void config() {
        final String ini = "[game]\niso = x ; mods = no\n[mods]\n# the list\nenabled = a, b ,c   ; my picks\nload_order = c,a\n[packs]\nenabled = a\n";
        check(ModConfig.ids(ini, "enabled").toString().equals("[a, b, c]"), ModConfig.ids(ini, "enabled").toString());
        check(ModConfig.ids(ini, "load_order").toString().equals("[c, a]"), "load_order");
        check(ModConfig.ids(ini, "missing").isEmpty(), "absent key");
        final String after = ModConfig.remove(ini, "a");
        check(after.equals("[game]\niso = x ; mods = no\n[mods]\n# the list\nenabled = b,c   ; my picks\nload_order = c\n[packs]\nenabled = a\n"), after);
        check(ModConfig.remove(ini, "zzz").equals(ini), "an id in neither list leaves the text unchanged");
        check(ModConfig.remove(ini, "b").contains("enabled = a,c   ; my picks") && ModConfig.remove(ini, "b").contains("load_order = c,a\n"), "inner id");
        check(ModConfig.remove("[mods]\r\nenabled = a\r\n", "a").equals("[mods]\r\nenabled = \r\n"), "CRLF file keeps its line ends");
        check(ModConfig.remove("[mods]\nenabled = only\n", "only").equals("[mods]\nenabled = \n"), "last id leaves an empty list");
        check(ModConfig.remove("[Mods]\nEnabled = a,b", "a").equals("[Mods]\nEnabled = b"), "case-insensitive names, no final newline");
    }

}
