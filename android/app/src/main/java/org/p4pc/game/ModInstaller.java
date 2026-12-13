package org.p4pc.game;

import android.content.ContentResolver;
import android.content.Context;
import android.database.Cursor;
import android.net.Uri;
import android.provider.DocumentsContract;
import android.util.Log;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.List;

/**
 * Mods on Android: where they live, how a player installs one, and the list the launcher shows.
 *
 *   files/mods            the player's mod root (the game's default: `mods/` beside p4pc.ini); import, update and remove write only here
 *   files/bundled-mods    the mods shipped in the APK (BundledMods), read-only
 *   files/mod-import      scratch: what a picked archive or folder unpacks to until the player confirms
 *
 * Nothing is installed that the game's own parser (package_registry.c through nativeCheck) refuses; the refusal reason is shown. Installing
 * never enables a mod and never touches p4pc.ini; only removing a mod takes its id out of the enabled and load-order lists.
 */
final class ModInstaller {
    private static final String TAG = "p4pc";
    private static boolean nativeReady;

    static {
        try {
            System.loadLibrary("main"); // the game's own library: the parser is the one the game uses
            nativeReady = true;
        } catch (UnsatisfiedLinkError e) {
            Log.e(TAG, "the game library is not available for mod checks", e);
        }
    }

    /** "OK\tid\tname\tversion" for a folder the game accepts as a mod, else "ERR\treason" (package_registry.c p4_mods_check_directory). */
    private static native String nativeCheck(String directory);

    /** One line per package folder in the player root, then the shipped one: kind(P/B) folder id name version valid reason shadows, tab separated. */
    private static native String nativeList(String root, String bundledRoot);

    /** A mod that passed the check and waits for the player's yes. */
    static final class Candidate {
        File dir;
        String id, name, version;
        /** The player's folder that already holds this id (an update), its version, and the shipped version this would shadow; else null. */
        String replacesFolder, replacesVersion, shadowsVersion;
    }

    /** A row of the installed list. */
    static final class Installed {
        boolean bundled, valid, enabled;
        String folder, id = "", name = "", version = "", reason = "", shadows = "";
    }

    private final Context context;
    private final File files;

    ModInstaller(Context context) {
        this.context = context;
        this.files = context.getFilesDir();
    }

    File root() {
        return AppMods.playerRoot(context);
    }

    private File staging() {
        return new File(files, "mod-import");
    }

    File bundledRoot() {
        return AppMods.bundledRoot(context);
    }

    // ---- the installed list -------------------------------------------------------------------------------------------------------

    List<Installed> list() throws IOException {
        final List<Installed> rows = new ArrayList<>();
        if (!nativeReady) throw new IOException("the game library could not be loaded");
        final File bundled = bundledRoot();
        final File root = root();
        final String text = nativeList(root.isDirectory() ? root.getPath() : "", bundled != null ? bundled.getPath() : "");
        if (text == null) throw new IOException("the mod folders could not be read");
        final List<String> enabled = ModConfig.ids(settingsText(), "enabled");
        for (String line : text.split("\n")) {
            final String[] f = line.split("\t", -1);
            if (f.length < 8) continue;
            final Installed row = new Installed();
            row.bundled = f[0].equals("B");
            row.folder = f[1];
            row.id = f[2];
            row.name = f[3];
            row.version = f[4];
            row.valid = f[5].equals("1");
            row.reason = f[6];
            row.shadows = f[7];
            row.enabled = row.valid && enabled.contains(row.id);
            rows.add(row);
        }
        return rows;
    }

    private File settingsFile() {
        return new File(files, "p4pc.ini");
    }

    private String settingsText() {
        return ModArchive.readText(settingsFile());
    }

    // ---- staging and checking ------------------------------------------------------------------------------------------------------

    /** Unpacks a picked zip (a content:// document) into a fresh staging folder and checks the mod inside. */
    Candidate stageZip(Uri uri) throws IOException, ModArchive.Refused {
        final File stage = freshStage();
        try (InputStream in = context.getContentResolver().openInputStream(uri)) {
            if (in == null) throw new IOException("the file could not be opened");
            ModArchive.unzip(in, stage);
        } catch (IOException | ModArchive.Refused | RuntimeException e) {
            ModArchive.deleteTree(stage);
            throw e;
        }
        return checkStage(stage);
    }

    /** Copies a picked folder (a document tree) into a fresh staging folder and checks the mod inside. */
    Candidate stageTree(Uri tree) throws IOException, ModArchive.Refused {
        final File stage = freshStage();
        try {
            copyTree(tree, DocumentsContract.getTreeDocumentId(tree), stage, new ModArchive.Budget(), 0);
            if (stage.list() == null || stage.list().length == 0) throw new ModArchive.Refused("the folder is empty");
        } catch (IOException | ModArchive.Refused | RuntimeException e) {
            ModArchive.deleteTree(stage);
            throw e;
        }
        return checkStage(stage);
    }

    /** What the player picked, as the picker showed it (a file's name, a folder's name), for a refusal that has no mod name yet. */
    String displayName(Uri uri, boolean tree) {
        try {
            if (tree) {
                final String id = DocumentsContract.getTreeDocumentId(uri);
                return id.substring(Math.max(id.lastIndexOf('/'), id.lastIndexOf(':')) + 1);
            }
            try (Cursor c = context.getContentResolver().query(uri, new String[] {android.provider.OpenableColumns.DISPLAY_NAME}, null, null, null)) {
                if (c != null && c.moveToFirst() && c.getString(0) != null) return c.getString(0);
            }
        } catch (RuntimeException e) {
            Log.w(TAG, "cannot read the picked name", e);
        }
        return "the picked file";
    }

    private File freshStage() throws IOException {
        final File staging = staging();
        if (staging.exists()) ModArchive.deleteTree(staging);
        final File stage = new File(staging, "stage");
        if (!stage.mkdirs()) throw new IOException("cannot create " + stage);
        return stage;
    }

    /** Discards the staging folder (a cancelled or refused import). */
    void clearStage() {
        ModArchive.deleteTree(staging());
    }

    private void copyTree(Uri tree, String documentId, File dir, ModArchive.Budget budget, int depth)
            throws IOException, ModArchive.Refused {
        if (depth > 32) throw new ModArchive.Refused("its folders are nested more than 32 deep");
        final ContentResolver resolver = context.getContentResolver();
        final Uri children = DocumentsContract.buildChildDocumentsUriUsingTree(tree, documentId);
        final List<String[]> entries = new ArrayList<>();
        try (Cursor c = resolver.query(children, new String[] {DocumentsContract.Document.COLUMN_DOCUMENT_ID,
                DocumentsContract.Document.COLUMN_DISPLAY_NAME, DocumentsContract.Document.COLUMN_MIME_TYPE}, null, null, null)) {
            if (c == null) throw new IOException("the folder could not be read");
            while (c.moveToNext()) entries.add(new String[] {c.getString(0), c.getString(1), c.getString(2)});
        }
        final byte[] buffer = new byte[64 * 1024];
        for (String[] entry : entries) {
            final String[] parts = ModArchive.parts(entry[1] == null ? "" : entry[1]);
            if (parts.length != 1 || ModArchive.skipped(parts)) {
                if (parts.length > 1) throw new ModArchive.Refused("a file is named " + entry[1] + ", which is not a plain name");
                continue;
            }
            final File target = new File(dir, parts[0]);
            if (DocumentsContract.Document.MIME_TYPE_DIR.equals(entry[2])) {
                if (!target.mkdirs()) throw new IOException("cannot create " + target);
                copyTree(tree, entry[0], target, budget, depth + 1);
            } else {
                budget.file();
                final Uri document = DocumentsContract.buildDocumentUriUsingTree(tree, entry[0]);
                try (InputStream in = resolver.openInputStream(document); OutputStream out = new FileOutputStream(target)) {
                    if (in == null) throw new IOException(entry[1] + " could not be opened");
                    int n;
                    while ((n = in.read(buffer)) > 0) {
                        budget.bytes(n);
                        out.write(buffer, 0, n);
                    }
                }
            }
        }
    }

    /** Finds the mod in the staging folder and runs the game's own check on it. */
    private Candidate checkStage(File stage) throws IOException, ModArchive.Refused {
        final File mod;
        try {
            mod = ModArchive.findMod(stage);
        } catch (ModArchive.Refused e) {
            ModArchive.deleteTree(stage.getParentFile());
            throw e;
        }
        if (!nativeReady) {
            clearStage();
            throw new IOException("the game library could not be loaded, so the mod cannot be checked");
        }
        final String verdict = nativeCheck(mod.getPath());
        final String[] f = verdict.split("\t", -1);
        if (f.length < 2 || !f[0].equals("OK")) {
            clearStage();
            // ERR, reason, then the id, name and version when the manifest parsed far enough to have them
            final String id = f.length > 2 ? f[2] : "", name = f.length > 3 ? f[3] : "", version = f.length > 4 ? f[4] : "";
            final String which = id.isEmpty() ? null : (name.isEmpty() ? id : name + (version.isEmpty() ? "" : " " + version) + " (" + id + ")");
            throw new ModArchive.Refused(f.length >= 2 ? f[1] : "the game could not check it", which);
        }
        final Candidate candidate = new Candidate();
        candidate.dir = mod;
        candidate.id = f[1];
        candidate.name = f.length > 2 ? f[2] : f[1];
        candidate.version = f.length > 3 ? f[3] : "";
        for (Installed row : list()) {
            if (!row.valid || !row.id.equals(candidate.id)) continue;
            if (row.bundled) candidate.shadowsVersion = row.version;
            else {
                candidate.replacesFolder = row.folder;
                candidate.replacesVersion = row.version;
            }
        }
        return candidate;
    }

    // ---- installing and removing ---------------------------------------------------------------------------------------------------

    /** Moves the checked mod into the player root, replacing the player's copy of the same id. Installing enables nothing. */
    void install(Candidate candidate) throws IOException {
        final File root = root();
        if (!root.isDirectory() && !root.mkdirs()) throw new IOException("cannot create " + root);
        final File target = new File(root, candidate.replacesFolder != null ? candidate.replacesFolder : candidate.id);
        final File old = new File(staging(), "replaced");
        if (target.exists()) {
            ModArchive.deleteTree(old);
            if (!target.renameTo(old)) throw new IOException("cannot replace the installed copy");
        }
        if (!candidate.dir.renameTo(target)) {
            if (old.exists()) old.renameTo(target);
            throw new IOException("cannot move the mod into place");
        }
        clearStage();
    }

    /** Deletes a player mod and takes its id out of p4pc.ini's enabled and load_order lines. Its settings in mod-settings/ are kept. */
    void remove(Installed row) throws IOException {
        if (row.bundled || row.folder.isEmpty() || row.folder.contains("/") || row.folder.contains("\\") || row.folder.startsWith(".")) {
            throw new IOException("only a mod you installed can be removed");
        }
        final File dir = new File(root(), row.folder);
        if (!dir.isDirectory()) throw new IOException(row.folder + " is not installed");
        ModArchive.deleteTree(dir);
        if (dir.exists()) throw new IOException("the mod's files could not be deleted");
        if (!row.valid || row.id.isEmpty()) return;
        final File settings = settingsFile();
        if (!settings.isFile()) return;
        final String before = settingsText();
        final String after = ModConfig.remove(before, row.id);
        if (after.equals(before)) return;
        final File tmp = new File(files, "p4pc.ini.tmp");
        ModArchive.writeText(tmp, after);
        if (!tmp.renameTo(settings)) {
            tmp.delete();
            throw new IOException("the mod was removed, but p4pc.ini could not be updated");
        }
    }
}
