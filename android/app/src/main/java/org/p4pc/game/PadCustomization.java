package org.p4pc.game;

import java.util.Locale;

/**
 * Device-independent custom pad settings: per-control position, size, opacity and visibility, the global opacity and whether the left control
 * is the stick (otherwise the d-pad). Coordinates are fractions of the safe area. One string, saved with the game's other settings
 * (input.touch_layout). Version 1 (0.1.4: no visibility, no stick mode, other geometry) is still read and carried over (PadMigration).
 */
final class PadCustomization {
    static final int STICK = 0, DPAD = 1, CROSS = 2, CIRCLE = 3, TRIANGLE = 4, SQUARE = 5;
    static final int START = 6, SELECT = 7, L1 = 8, R1 = 9, L2 = 10, R2 = 11, CONFIG = 12, TOGGLE = 13, COUNT = 14;
    static final float MIN_SCALE = 0.5f, MAX_SCALE = 2f;
    final float[] x = new float[COUNT], y = new float[COUNT], scale = new float[COUNT], opacity = new float[COUNT];
    final boolean[] hidden = new boolean[COUNT];
    float globalOpacity = 1f;
    /** The left control is the analog stick (the d-pad is the default); one control switches between them. */
    boolean stickMode;

    PadCustomization() {
        for (int i = 0; i < COUNT; i++) {
            x[i] = y[i] = -1f; // use the current safe area's default position
            scale[i] = opacity[i] = 1f;
        }
    }

    /** What reading a saved string gave: the layout, and what was wrong with the string. */
    static final class Loaded {
        final PadCustomization layout = new PadCustomization();
        /** Version 1, from 0.1.4: positions and sizes refer to that version's pad and have to be carried over (PadMigration) before use. */
        boolean legacy;
        /** There was a string, but nothing in it could be used (an unknown version, or not a layout at all): the layout is the default. */
        boolean unreadable;
        /** Settings that were damaged or missing and were left at their default (the rest of the string was kept). */
        int damaged;
    }

    static PadCustomization parse(String value) { return load(value).layout; }

    /**
     * Reads a saved layout, keeping what is valid: a damaged control (a field that is not a number, a position or size outside its range, a flag that
     * is not 0 or 1) is left at its default and counted, and so is a header field or a control that is missing from a short string; an unknown version
     * or a string with no controls in it is unreadable and gives the default layout. Version 1 (0.1.4) loads as it is but is marked legacy.
     */
    static Loaded load(String value) {
        final Loaded result = new Loaded();
        if (value == null || value.trim().isEmpty()) return result;
        final String[] fields = value.trim().split(",", -1);
        final boolean v2 = fields[0].trim().equals("2");
        final int head = v2 ? 3 : 2, per = v2 ? 5 : 4;
        if (!v2 && !fields[0].trim().equals("1") || fields.length < head + per) {
            result.unreadable = true;
            return result;
        }
        result.legacy = !v2;
        final PadCustomization layout = result.layout;
        final float global = number(fields[1]);
        if (valid(global, 0f, 1f)) layout.globalOpacity = global;
        else result.damaged++;
        if (v2) {
            if (flag(fields[2]) >= 0) layout.stickMode = flag(fields[2]) == 1;
            else result.damaged++;
        }
        for (int i = 0; i < COUNT; i++) {
            final int p = head + i * per;
            if (p + per > fields.length) { result.damaged += COUNT - i; break; } // a short string: the controls it does not reach stay default
            final float x = number(fields[p]), y = number(fields[p + 1]), scale = number(fields[p + 2]), opacity = number(fields[p + 3]);
            final int hidden = v2 ? flag(fields[p + 4]) : 0;
            if (!((x == -1f && y == -1f) || (valid(x, 0f, 1f) && valid(y, 0f, 1f))) ||
                !valid(scale, MIN_SCALE, MAX_SCALE) || !valid(opacity, 0f, 1f) || hidden < 0) {
                result.damaged++;
                continue;
            }
            layout.x[i] = x; layout.y[i] = y; layout.scale[i] = scale; layout.opacity[i] = opacity; layout.hidden[i] = hidden == 1;
        }
        if (fields.length - head > COUNT * per) result.damaged++; // more than this version's controls: a newer or damaged string; the first ones were kept
        return result;
    }

    private static float number(String text) {
        try {
            return Float.parseFloat(text.trim());
        } catch (NumberFormatException ex) {
            return Float.NaN;
        }
    }

    /** 0 or 1, or -1 for anything else. */
    private static int flag(String text) {
        final String t = text.trim();
        return t.equals("0") ? 0 : t.equals("1") ? 1 : -1;
    }

    /**
     * The saved layout string in the text of p4pc.ini (`touch_layout` under `[input]`), or "" when there is none. The game thread only hands it to the
     * pad after it has started, a second or more into the launch; the activity reads the file itself so the first draw is already the player's layout.
     */
    static String fromIni(String text) {
        if (text == null) return "";
        String section = "";
        for (String line : text.split("\n", -1)) {
            final String t = line.trim();
            if (t.startsWith("[")) {
                final int close = t.indexOf(']');
                section = close > 0 ? t.substring(1, close).trim().toLowerCase(Locale.ROOT) : "";
            } else if (section.equals("input") && !t.startsWith("#") && !t.startsWith(";")) {
                final int eq = t.indexOf('=');
                if (eq > 0 && t.substring(0, eq).trim().equalsIgnoreCase("touch_layout")) {
                    String value = t.substring(eq + 1);
                    for (int i = 1; i < value.length(); i++) { // an inline comment starts at a ; or # after a space or tab (the game's rule)
                        final char c = value.charAt(i);
                        if ((c == ';' || c == '#') && (value.charAt(i - 1) == ' ' || value.charAt(i - 1) == '	')) {
                            value = value.substring(0, i);
                            break;
                        }
                    }
                    return value.trim();
                }
            }
        }
        return "";
    }

    private static boolean valid(float value, float min, float max) {
        return !Float.isNaN(value) && !Float.isInfinite(value) && value >= min && value <= max;
    }

    String serialize() {
        StringBuilder out = new StringBuilder("2");
        out.append(String.format(Locale.US, ",%.3f,%d", globalOpacity, stickMode ? 1 : 0));
        for (int i = 0; i < COUNT; i++)
            out.append(String.format(Locale.US, ",%.3f,%.3f,%.3f,%.3f,%d", x[i], y[i], scale[i], opacity[i], hidden[i] ? 1 : 0));
        return out.toString();
    }

    /** What the left control is right now. With only one of the two shown, that one; with both shown, the toggle's choice; with neither, none. */
    boolean stickActive() { return !hidden[STICK] && (hidden[DPAD] || stickMode); }
    boolean dpadActive() { return !hidden[DPAD] && !stickActive(); }
    /** The toggle only means something while both left controls can be shown. */
    boolean toggleUsable() { return !hidden[TOGGLE] && !hidden[STICK] && !hidden[DPAD]; }

    /** Whether a control has been moved or resized (its position or size is the player's, not the default's). */
    boolean customized(int id) { return x[id] >= 0f || scale[id] != 1f; }

    void resetControl(int id) { x[id] = y[id] = -1f; scale[id] = 1f; }

    /** Where a control's position and size live: the stick follows the d-pad's place and size until it has been moved or resized itself. */
    int src(int id) { return id == STICK && x[id] < 0f && scale[id] == 1f ? DPAD : id; }
    float scaleOf(int id) { return scale[src(id)]; }

    /** The scale a control is drawn at: its own, but never so large that it would not fit the safe area. */
    float actualScale(int id, float halfW, float halfH, float safeWidth, float safeHeight) {
        final float maxX = halfW > 0 ? safeWidth / (2f * halfW) : scaleOf(id);
        final float maxY = halfH > 0 ? safeHeight / (2f * halfH) : scaleOf(id);
        return Math.max(.001f, Math.min(scaleOf(id), Math.min(maxX, maxY)));
    }

    /** A control's centre, from its default centre (base) and its half size at scale 1: the saved fraction of the safe area, kept inside it. */
    float centerX(int id, float baseX, float halfW, float halfH, float safeLeft, float safeWidth, float safeHeight) {
        final int s = src(id);
        final float c = x[s] < 0f ? baseX : safeLeft + x[s] * safeWidth;
        return clampCenter(c, halfW * actualScale(id, halfW, halfH, safeWidth, safeHeight), safeLeft, safeWidth);
    }

    float centerY(int id, float baseY, float halfW, float halfH, float safeTop, float safeWidth, float safeHeight) {
        final int s = src(id);
        final float c = y[s] < 0f ? baseY : safeTop + y[s] * safeHeight;
        return clampCenter(c, halfH * actualScale(id, halfW, halfH, safeWidth, safeHeight), safeTop, safeHeight);
    }

    static float clampCenter(float center, float halfSize, float start, float length) {
        if (length <= 2f * halfSize) return start + length / 2f;
        return Math.max(start + halfSize, Math.min(start + length - halfSize, center));
    }
}
