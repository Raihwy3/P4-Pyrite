package org.p4pc.game;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;

/**
 * The mods that ship with the game. Desktop packages carry them as a read-only `mods/` folder beside the program; an APK carries them as
 * assets, which the native code cannot list or open as host files, so the first start after an install or update unpacks them into the
 * app's private storage (files/bundled-mods) and the game is told that folder (P4PC_BUNDLED_MOD_DIR). It is a cache of the APK, never
 * written by the player or the game: files are read-only, and the whole folder is replaced when the APK is. Nothing in it is enabled.
 * Needs no Android classes beyond the Source the caller wraps around AssetManager, so a host JDK tests it.
 */
final class BundledMods {
    /** The APK's assets as this class needs them. list() of a file, or of a path that is not there, is empty. */
    interface Source {
        String[] list(String path) throws IOException;

        InputStream open(String path) throws IOException;
    }

    static final String ASSET_DIR = "mods";
    static final String DIR = "bundled-mods";
    static final String STAMP = "bundled-mods.stamp";

    private BundledMods() {}

    /**
     * Makes `<files>/bundled-mods` match the assets for `stamp` (anything that changes when the APK does). Returns the folder, or null when the
     * APK carries no mods or they could not be unpacked (the game then simply lists no shipped mods). Unpacks beside the old copy and swaps,
     * so a start killed half way leaves the previous copy or nothing, never half a mod.
     */
    static synchronized File sync(Source assets, File files, String stamp) {
        final File dest = new File(files, DIR);
        final File stampFile = new File(files, STAMP);
        try {
            if (assets.list(ASSET_DIR).length == 0) {
                if (dest.exists()) ModArchive.deleteTree(dest);
                stampFile.delete();
                return null;
            }
            if (dest.isDirectory() && stamp.equals(read(stampFile))) return dest;
            final File fresh = new File(files, DIR + ".new");
            if (fresh.exists()) ModArchive.deleteTree(fresh);
            if (!fresh.mkdirs()) throw new IOException("cannot create " + fresh);
            copy(assets, ASSET_DIR, fresh);
            stampFile.delete();
            if (dest.exists()) ModArchive.deleteTree(dest);
            if (!fresh.renameTo(dest)) throw new IOException("cannot move " + fresh + " to " + dest);
            ModArchive.writeText(stampFile, stamp);
            return dest;
        } catch (IOException | RuntimeException e) {
            System.err.println("p4pc: bundled mods could not be unpacked: " + e);
            return null;
        }
    }

    private static String read(File file) {
        return file.isFile() ? ModArchive.readText(file) : null;
    }

    private static void copy(Source assets, String path, File dir) throws IOException {
        final byte[] buffer = new byte[64 * 1024];
        for (String name : assets.list(path)) {
            final String child = path + "/" + name;
            final File target = new File(dir, name);
            if (assets.list(child).length > 0) {
                if (!target.mkdirs()) throw new IOException("cannot create " + target);
                copy(assets, child, target);
            } else {
                try (InputStream in = assets.open(child); OutputStream out = new FileOutputStream(target)) {
                    int n;
                    while ((n = in.read(buffer)) > 0) out.write(buffer, 0, n);
                }
                target.setReadOnly();
            }
        }
    }
}
