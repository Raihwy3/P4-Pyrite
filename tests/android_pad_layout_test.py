#!/usr/bin/env python3
"""Exercise the same safe-area geometry used by the Android overlay without a device."""
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path


class PadLayoutTest(unittest.TestCase):
    def test_safe_insets(self):
        javac, java = shutil.which("javac"), shutil.which("java")
        if not javac or not java:
            self.skipTest("JDK unavailable")
        root = Path(__file__).resolve().parent.parent
        with tempfile.TemporaryDirectory() as directory:
            subprocess.run([javac, "-d", directory,
                            str(root / "android/app/src/main/java/org/p4pc/game/PadLayout.java"),
                            str(root / "android/app/src/main/java/org/p4pc/game/PadCustomization.java"),
                            str(root / "android/app/src/main/java/org/p4pc/game/LegacyPadLayout.java"),
                            str(root / "android/app/src/main/java/org/p4pc/game/PadMigration.java"),
                            str(root / "tests/PadLayoutTest.java"),
                            str(root / "tests/PadMigrationTest.java")], check=True)
            subprocess.run([java, "-cp", directory, "org.p4pc.game.PadLayoutTest"], check=True)
            # a layout saved by 0.1.4 (version 1) is carried over to this geometry; a damaged or unknown one keeps what is valid and says so
            subprocess.run([java, "-cp", directory, "org.p4pc.game.PadMigrationTest"], check=True)

    def test_saved_layout_is_in_place_before_the_first_draw(self):
        """The player's saved layout is read from p4pc.ini and given to the pad when it is made, before it is attached (the game thread
        hands the same string over a second or more later; the default layout must never be what the first frames show)."""
        root = Path(__file__).resolve().parent.parent
        game = root / "android/app/src/main/java/org/p4pc/game"
        activity = (game / "P4Activity.java").read_text(encoding="utf-8")
        create = activity[activity.index("protected void onCreate"):activity.index("dispatchTouchEvent")]
        make, attach = create.index("new PadOverlay(this,"), create.index("addView(pad)")
        self.assertIn("savedPadLayout()", create[make:attach])
        self.assertLess(make, attach)
        self.assertNotIn("loadCustomization", create[attach:create.index("padedit")], "a late load is the flash of the default layout")
        overlay = (game / "PadOverlay.java").read_text(encoding="utf-8")
        ctor = overlay[overlay.index("PadOverlay(Context c, String saved)"):overlay.index("static boolean hasGamepad")]
        self.assertIn("adopt(saved)", ctor)
        self.assertIn("PadCustomization.load(value)", overlay)

    def test_old_layouts_are_migrated_by_the_pad_and_the_player_is_told(self):
        """Every way a layout string reaches the pad (the activity's early read, the game thread's later one) goes through adopt(), which migrates a
        0.1.4 layout against the real geometry, saves the result and shows the notice once; the 0.1.4 inset rule is applied only to that conversion."""
        root = Path(__file__).resolve().parent.parent
        overlay = (root / "android/app/src/main/java/org/p4pc/game/PadOverlay.java").read_text(encoding="utf-8")
        self.assertNotIn("PadCustomization.parse(", overlay, "a string that bypasses adopt() is never migrated")
        settle = overlay[overlay.index("private void settle()"):overlay.index("void loadCustomization")]
        for needle in ("PadMigration.migrate(", "PadMigration.resolve(", "PadMigration.notice(", "saveCustomization()", "Toast.makeText", "lastNotice"):
            self.assertIn(needle, settle)
        layout = overlay[overlay.index("private void layoutPad"):overlay.index("private void setRect")]
        self.assertIn("new LegacyPadLayout(", layout)
        self.assertIn("settle();", layout)
        self.assertIn("getSystemWindowInsetLeft", layout)
        self.assertEqual(overlay.count("getSystemWindowInsetLeft"), 1, "only the conversion of an old layout uses the bars' insets")

    def test_log_bundle(self):
        """The zip of the launcher's "Export logs": its entries, the path-free settings, a cut long log."""
        javac, java = shutil.which("javac"), shutil.which("java")
        if not javac or not java:
            self.skipTest("JDK unavailable")
        root = Path(__file__).resolve().parent.parent
        with tempfile.TemporaryDirectory() as directory:
            subprocess.run([javac, "-d", directory,
                            str(root / "android/app/src/main/java/org/p4pc/game/LogBundle.java"),
                            str(root / "tests/LogBundleTest.java")], check=True)
            subprocess.run([java, "-cp", directory, "org.p4pc.game.LogBundleTest"], check=True)

    def test_update_check(self):
        """The launcher's update check: versions, the release JSON, the once-a-day schedule, the opt-out, a cancel; with a fake transport."""
        javac, java = shutil.which("javac"), shutil.which("java")
        if not javac or not java:
            self.skipTest("JDK unavailable")
        root = Path(__file__).resolve().parent.parent
        with tempfile.TemporaryDirectory() as directory:
            subprocess.run([javac, "-d", directory,
                            str(root / "android/app/src/main/java/org/p4pc/game/UpdateCheck.java"),
                            str(root / "tests/UpdateCheckTest.java")], check=True)
            subprocess.run([java, "-cp", directory, "org.p4pc.game.UpdateCheckTest"], check=True)

    def test_launcher_notices_are_not_dialogs(self):
        """The crash report and the update line are banners in the launcher: no AlertDialog; only the update check opens a connection."""
        root = Path(__file__).resolve().parent.parent
        game = root / "android/app/src/main/java/org/p4pc/game"
        launcher = (game / "P4Launcher.java").read_text(encoding="utf-8")
        self.assertNotIn("AlertDialog", launcher)
        self.assertIn("UpdateCheck", launcher)
        self.assertIn("Save crash report", launcher)
        self.assertIn("Check for updates once a day", launcher)
        users = sorted(p.name for p in game.glob("*.java") if "HttpURLConnection" in p.read_text(encoding="utf-8"))
        self.assertEqual(users, ["UpdateCheck.java"], "the update check is the only code that opens a connection")
        manifest = (root / "android/app/src/main/AndroidManifest.xml").read_text(encoding="utf-8")
        self.assertEqual(manifest.count("android.permission.INTERNET"), 1)

    def test_mod_import(self):
        """The launcher's mod import and the APK's bundled mods: archive safety, mod lookup, assets copy, p4pc.ini lines."""
        javac, java = shutil.which("javac"), shutil.which("java")
        if not javac or not java:
            self.skipTest("JDK unavailable")
        root = Path(__file__).resolve().parent.parent
        game = root / "android/app/src/main/java/org/p4pc/game"
        with tempfile.TemporaryDirectory() as directory:
            subprocess.run([javac, "-d", directory, str(game / "ModArchive.java"), str(game / "BundledMods.java"),
                            str(game / "ModConfig.java"), str(root / "tests/ModImportTest.java")], check=True)
            subprocess.run([java, "-cp", directory, "org.p4pc.game.ModImportTest"], check=True)

    def test_apk_assets_carry_the_bundled_mods(self):
        """The Android build stages the committed mods/ tree as assets, and the activity hands the unpacked folder to the game."""
        root = Path(__file__).resolve().parent.parent
        script = (root / "tools/android_ci_run.sh").read_text(encoding="utf-8")
        self.assertIn('cp -R "$src/mods/." "$assets/mods/"', script)
        self.assertIn("package-assets", (root / "android/app/build.gradle").read_text(encoding="utf-8"))
        activity = (root / "android/app/src/main/java/org/p4pc/game/P4Activity.java").read_text(encoding="utf-8")
        self.assertIn('nativeSetEnv("P4PC_BUNDLED_MOD_DIR"', activity)
        self.assertLess(activity.index('"P4PC_BUNDLED_MOD_DIR"'), activity.index("final Bundle extras"),
                        "a test launch's own env extras must still be able to replace it")
        manifest = (root / "android/app/src/main/AndroidManifest.xml").read_text(encoding="utf-8")
        self.assertIn(".P4ModsActivity", manifest)
        self.assertTrue(sorted(p.name for p in (root / "mods").iterdir() if (p / "mod.ini").is_file()),
                        "the repository carries mods to ship")


if __name__ == "__main__":
    unittest.main()
