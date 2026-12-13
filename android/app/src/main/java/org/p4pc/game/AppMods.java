package org.p4pc.game;

import android.content.Context;
import android.content.pm.PackageInfo;
import android.os.Build;
import android.util.Log;

import java.io.File;
import java.io.IOException;
import java.io.InputStream;

/** BundledMods wired to this app's assets and version. Kept apart from ModInstaller so the game activity can use it without loading the native library. */
final class AppMods {
    private AppMods() {}

    /** The player's mod root: `mods/` beside p4pc.ini in the app's private files, which is where the game looks by default. */
    static File playerRoot(Context context) {
        return new File(context.getFilesDir(), "mods");
    }

    /** Unpacks the shipped mods if this APK's copy is not there yet; the folder, or null when the APK carries none. */
    static File bundledRoot(final Context context) {
        String stamp = "?";
        try {
            final PackageInfo info = context.getPackageManager().getPackageInfo(context.getPackageName(), 0);
            final long code = Build.VERSION.SDK_INT >= 28 ? info.getLongVersionCode() : info.versionCode;
            stamp = info.versionName + "/" + code + "/" + info.lastUpdateTime;
        } catch (Exception e) {
            Log.w("p4pc", "cannot read the app's version for the bundled mods", e);
        }
        return BundledMods.sync(new BundledMods.Source() {
            @Override
            public String[] list(String path) throws IOException {
                return context.getAssets().list(path);
            }

            @Override
            public InputStream open(String path) throws IOException {
                return context.getAssets().open(path);
            }
        }, context.getFilesDir(), stamp);
    }
}
