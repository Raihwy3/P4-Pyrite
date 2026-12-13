package org.p4pc.game;

import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/**
 * The two `[mods]` lines of p4pc.ini that the launcher reads and edits: `enabled` and `load_order` (docs/modding/files.md). The game owns the
 * file; the launcher only needs to know which installed mods are enabled and to take a removed mod's id out of both lines, so the next start does not
 * report it missing. Everything else in the text, comments included, comes back unchanged. No Android classes: a host JDK tests it.
 */
final class ModConfig {
    private ModConfig() {}

    /** The ids in the [mods] `key` line (comma separated, an inline ` ;`/` #` comment ignored); empty when the line is absent. */
    static List<String> ids(String text, String key) {
        final List<String> ids = new ArrayList<>();
        String section = "";
        for (String line : text.split("\n", -1)) {
            final String t = line.trim();
            if (t.startsWith("[")) {
                final int close = t.indexOf(']');
                section = close > 0 ? t.substring(1, close).trim().toLowerCase(Locale.ROOT) : "";
            } else if (section.equals("mods") && !t.startsWith("#") && !t.startsWith(";")) {
                final int eq = t.indexOf('=');
                if (eq > 0 && t.substring(0, eq).trim().equalsIgnoreCase(key)) {
                    for (String id : value(t.substring(eq + 1)).split(",")) {
                        if (!id.trim().isEmpty()) ids.add(id.trim());
                    }
                }
            }
        }
        return ids;
    }

    /** The text with `id` taken out of the [mods] enabled and load_order lines; the same text when it is in neither. */
    static String remove(String text, String id) {
        final StringBuilder out = new StringBuilder();
        String section = "";
        final String[] lines = text.split("\n", -1);
        for (int i = 0; i < lines.length; i++) {
            String line = lines[i];
            final String t = line.trim();
            if (t.startsWith("[")) {
                final int close = t.indexOf(']');
                section = close > 0 ? t.substring(1, close).trim().toLowerCase(Locale.ROOT) : "";
            } else if (section.equals("mods") && !t.startsWith("#") && !t.startsWith(";")) {
                final int eq = line.indexOf('=');
                final String key = eq > 0 ? line.substring(0, eq).trim() : "";
                if (key.equalsIgnoreCase("enabled") || key.equalsIgnoreCase("load_order")) {
                    int start = eq + 1;
                    while (start < line.length() && (line.charAt(start) == ' ' || line.charAt(start) == '\t')) start++;
                    final int end = commentStart(line, start);
                    final List<String> kept = new ArrayList<>();
                    boolean found = false;
                    for (String item : line.substring(start, end).split(",")) {
                        if (item.trim().equals(id)) found = true;
                        else if (!item.trim().isEmpty()) kept.add(item.trim());
                    }
                    if (found) line = line.substring(0, start) + ModArchive.join(",", kept.toArray(new String[0])) + line.substring(end);
                }
            }
            out.append(line);
            if (i < lines.length - 1) out.append('\n');
        }
        return out.toString();
    }

    private static String value(String raw) {
        final int start = 0;
        return raw.substring(start, commentStart(raw, start)).trim();
    }

    /** Where an inline comment begins: a `;` or `#` after a space or tab (the game's rule), else the end of the line (a trailing CR stays out of the value). */
    private static int commentStart(String line, int from) {
        for (int i = Math.max(from, 1); i < line.length(); i++) {
            final char c = line.charAt(i);
            if ((c == ';' || c == '#') && (line.charAt(i - 1) == ' ' || line.charAt(i - 1) == '\t')) {
                int start = i - 1;
                while (start > from && (line.charAt(start - 1) == ' ' || line.charAt(start - 1) == '\t')) start--;
                return start;
            }
        }
        return line.endsWith("\r") ? line.length() - 1 : line.length();
    }
}
