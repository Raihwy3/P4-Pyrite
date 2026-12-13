package org.p4pc.game;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.graphics.Typeface;
import android.net.Uri;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import java.util.List;

/**
 * Mods screen of the launcher: import a mod (a .zip, or a folder, from the system file picker), update or remove the ones you installed, and see
 * what ships with the game. Enabling and ordering mods stays in the game's own CONFIG > MODS page (touch pad's CONFIG button); this screen
 * only decides which mods are installed. The game's package parser checks every import and its refusal reason is shown as it is.
 *
 * Launch extra `import` = "zip" or "folder" opens the picker straight away (the launcher's "Import mod" button).
 */
public class P4ModsActivity extends Activity {
    private static final int REQ_ZIP = 20;
    private static final int REQ_TREE = 21;

    private ModInstaller installer;
    private LinearLayout list;
    private TextView status;
    private boolean busy;
    /** The id an "Update" pick must hold, or null for a plain import. */
    private String expectId;

    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        installer = new ModInstaller(this);
        final LinearLayout col = new LinearLayout(this);
        col.setOrientation(LinearLayout.VERTICAL);
        col.setPadding(48, 48, 48, 48);
        final TextView title = new TextView(this);
        title.setText("Mods");
        title.setTextSize(28);
        col.addView(title);
        final TextView help = new TextView(this);
        help.setPadding(0, 16, 0, 16);
        help.setText("Import a mod as a .zip or a folder. Installing does not turn it on: start the game, tap CONFIG, open MODS, and "
                + "enable it there (it takes effect after a restart). Mods that ship with the game are listed too.");
        col.addView(help);
        col.addView(button("Import mod (.zip)", v -> pickZip(null)));
        col.addView(button("Import mod folder", v -> pickTree()));
        status = new TextView(this);
        status.setPadding(0, 24, 0, 8);
        col.addView(status);
        list = new LinearLayout(this);
        list.setOrientation(LinearLayout.VERTICAL);
        col.addView(list);
        col.addView(button("Back", v -> finish()));
        final ScrollView scroll = new ScrollView(this);
        scroll.addView(col);
        setContentView(scroll);
        refresh();
        final String request = b == null ? getIntent().getStringExtra("import") : null; // not again after the system recreated us
        if ("zip".equals(request)) pickZip(null);
        else if ("folder".equals(request)) pickTree();
    }

    private Button button(String label, View.OnClickListener click) {
        final Button btn = new Button(this);
        btn.setText(label);
        btn.setOnClickListener(click);
        return btn;
    }

    private void pickZip(String id) {
        expectId = id;
        final Intent pick = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        pick.addCategory(Intent.CATEGORY_OPENABLE);
        pick.setType("*/*");
        startPicker(pick, REQ_ZIP);
    }

    private void pickTree() {
        expectId = null;
        startPicker(new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), REQ_TREE);
    }

    private void startPicker(Intent pick, int req) {
        try {
            startActivityForResult(pick, req);
        } catch (RuntimeException e) {
            Toast.makeText(this, "No file manager is available: " + e.getMessage(), Toast.LENGTH_LONG).show();
        }
    }

    @Override
    protected void onActivityResult(int req, int result, Intent data) {
        super.onActivityResult(req, result, data);
        if (result != RESULT_OK || data == null || data.getData() == null || busy) return;
        final Uri uri = data.getData();
        final boolean tree = req == REQ_TREE;
        busy = true;
        status.setText("Checking the mod...");
        new Thread(() -> {
            ModInstaller.Candidate candidate = null;
            String refusal = null, which = null;
            try {
                candidate = tree ? installer.stageTree(uri) : installer.stageZip(uri);
            } catch (ModArchive.Refused e) {
                refusal = e.getMessage();
                which = e.mod;
            } catch (Exception e) {
                refusal = "it could not be read: " + e.getMessage();
            }
            final ModInstaller.Candidate found = candidate;
            final String reason = refusal;
            final String label = which != null ? which : installer.displayName(uri, tree);
            runOnUiThread(() -> {
                busy = false;
                if (found == null) refused(label, reason);
                else confirm(found);
            });
        }, "mod-import").start();
    }

    private void refused(String which, String reason) {
        refresh();
        new AlertDialog.Builder(this).setTitle("Mod not installed")
                .setMessage(which + "\n\nRefused: " + reason + "\n\nNothing was installed.")
                .setPositiveButton("OK", null).show();
    }

    private void confirm(final ModInstaller.Candidate c) {
        if (expectId != null && !expectId.equals(c.id)) {
            installer.clearStage();
            refused(c.name + " (" + c.id + ")", "this archive is not the mod you are updating (" + expectId + ")");
            return;
        }
        final StringBuilder text = new StringBuilder();
        text.append(c.name).append(" ").append(c.version).append("\n").append(c.id).append("\n\n");
        if (c.replacesFolder != null) text.append("Replaces your installed version ").append(c.replacesVersion).append(".\n");
        if (c.shadowsVersion != null) text.append("Your copy will be used instead of the one shipped with the game (").append(c.shadowsVersion).append(").\n");
        text.append(c.replacesFolder != null ? "Whether it is turned on does not change."
                : "It is not turned on by installing: enable it in CONFIG > MODS.");
        new AlertDialog.Builder(this).setTitle(c.replacesFolder != null ? "Update this mod?" : "Install this mod?")
                .setMessage(text.toString())
                .setPositiveButton(c.replacesFolder != null ? "Update" : "Install", (d, w) -> {
                    try {
                        installer.install(c);
                        Toast.makeText(this, c.name + " installed.", Toast.LENGTH_LONG).show();
                    } catch (Exception e) {
                        installer.clearStage();
                        Toast.makeText(this, "Could not install: " + e.getMessage(), Toast.LENGTH_LONG).show();
                    }
                    refresh();
                })
                .setNegativeButton("Cancel", (d, w) -> installer.clearStage())
                .setOnCancelListener(d -> installer.clearStage())
                .show();
    }

    private void confirmRemove(final ModInstaller.Installed row) {
        final String name = row.valid ? row.name : row.folder;
        new AlertDialog.Builder(this).setTitle("Remove " + name + "?")
                .setMessage("Deletes the mod's files from the app" + (row.enabled ? " and turns it off" : "")
                        + ". Its saved settings are kept in case you install it again.")
                .setPositiveButton("Remove", (d, w) -> {
                    try {
                        installer.remove(row);
                    } catch (Exception e) {
                        Toast.makeText(this, "Could not remove: " + e.getMessage(), Toast.LENGTH_LONG).show();
                    }
                    refresh();
                })
                .setNegativeButton("Cancel", null).show();
    }

    private void refresh() {
        list.removeAllViews();
        final List<ModInstaller.Installed> rows;
        try {
            rows = installer.list();
        } catch (Exception e) {
            status.setText("The mod list could not be read: " + e.getMessage());
            return;
        }
        int own = 0, shipped = 0;
        for (ModInstaller.Installed row : rows) {
            if (row.bundled) shipped++;
            else own++;
        }
        status.setText("Installed by you: " + own + "    Shipped with the game: " + shipped);
        for (ModInstaller.Installed row : rows) {
            if (!row.bundled) list.addView(row(row));
        }
        for (ModInstaller.Installed row : rows) {
            if (row.bundled) list.addView(row(row));
        }
    }

    private View row(final ModInstaller.Installed row) {
        final LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding(0, 16, 0, 16);
        final TextView name = new TextView(this);
        name.setTypeface(null, Typeface.BOLD);
        name.setText(row.valid ? row.name + " " + row.version : "REFUSED: " + row.folder);
        box.addView(name);
        final TextView detail = new TextView(this);
        final StringBuilder text = new StringBuilder();
        if (row.valid) {
            text.append(row.id).append("  -  ").append(row.bundled ? "ships with the game" : "installed by you");
            if (row.enabled) text.append("  -  ENABLED");
            if (!row.shadows.isEmpty()) text.append("\n").append(row.shadows);
        } else {
            text.append(row.reason.isEmpty() ? "the game cannot read it" : row.reason);
        }
        detail.setText(text.toString());
        box.addView(detail);
        if (!row.bundled) {
            final LinearLayout buttons = new LinearLayout(this);
            buttons.setGravity(Gravity.START);
            if (row.valid) buttons.addView(button("Update (.zip)", v -> pickZip(row.id)));
            buttons.addView(button("Remove", v -> confirmRemove(row)));
            box.addView(buttons);
        }
        return box;
    }
}
