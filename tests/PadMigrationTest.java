package org.p4pc.game;

/** A layout saved by 0.1.4 (version 1) is carried over to the current pad, and a damaged or unknown one falls back without losing what is valid. */
final class PadMigrationTest {
    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    /**
     * Strings written by 0.1.4's own PadCustomization.serialize (a copy of its class, built and run to make them), version 1: no visibility, no stick mode.
     * MOVED: global opacity 0.7, the stick (0.12, 0.35) at 1.5x, the d-pad (0.20, 0.62) at 1.3x, cross (0.80, 0.72) at 0.8x and 0.6 opacity,
     * START (0.55, 0.90), CONFIG at 0.6x. BENIGN: global opacity 0.85, the d-pad (0.35, 0.80) at 1.2x and 0.5 opacity, triangle in the middle of the picture,
     * START (0.55, 0.90): nothing that the current default controls reach. LANDS_ON_COLUMN: global opacity 0.4, triangle in the middle of the picture, L1 at (0.82, 0.30).
     */
    private static final String MOVED = "1,0.700,0.120,0.350,1.500,1.000,0.200,0.620,1.300,1.000,0.800,0.720,0.800,0.600,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,0.550,0.900,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,0.600,1.000,-1.000,-1.000,1.000,1.000";
    private static final String BENIGN = "1,0.850,-1.000,-1.000,1.000,1.000,0.350,0.800,1.200,0.500,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,0.500,0.500,1.000,1.000,-1.000,-1.000,1.000,1.000,0.550,0.900,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000";
    private static final String LANDS_ON_COLUMN = "1,0.400,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,0.500,0.500,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,0.820,0.300,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000,-1.000,-1.000,1.000,1.000";

    /** Landscape screens: width, height, density, and the system bars 0.1.4 kept clear of (left, top, right, bottom): none, a 3-button bar, a cut-out. */
    private static final float[][] SCREENS = {
        {2412, 1080, 2.5f, 0, 0, 0, 0},      // the Realme of issue 16 with the bar not reported
        {2412, 1080, 2.5f, 0, 0, 132, 0},    // ... and with its 3-button bar reported as an inset beside the screen
        {2412, 1080, 2.5f, 0, 0, 0, 120},    // ... or below it
        {2400, 1080, 2.8125f, 0, 0, 0, 144}, // Galaxy S20+, 3-button bar below
        {2340, 1080, 2.8125f, 132, 0, 0, 0}, // a cut-out on the left
        {1920, 1080, 2.0f, 0, 0, 0, 0},      // 16:9: no side bars, one left control
        {1920, 1200, 2.0f, 0, 0, 0, 96},
    };

    private static boolean shown(PadCustomization c, int id, boolean stickMode) {
        if (c.hidden[id]) return false;
        final boolean stick = c.hidden[PadCustomization.DPAD] || (!c.hidden[PadCustomization.STICK] && stickMode);
        if (id == PadCustomization.STICK) return stick;
        if (id == PadCustomization.DPAD) return !stick;
        if (id == PadCustomization.TOGGLE) return !c.hidden[PadCustomization.STICK] && !c.hidden[PadCustomization.DPAD];
        return true;
    }

    private static float cx(PadCustomization c, PadLayout n, int i) { return c.centerX(i, n.cx[i], n.halfW[i], n.halfH[i], n.left, n.width, n.height); }
    private static float cy(PadCustomization c, PadLayout n, int i) { return c.centerY(i, n.cy[i], n.halfW[i], n.halfH[i], n.top, n.width, n.height); }
    private static float sc(PadCustomization c, PadLayout n, int i) { return c.actualScale(i, n.halfW[i], n.halfH[i], n.width, n.height); }

    /** Every shown control inside the safe area and none on another (with the stick or with the d-pad as the left control). */
    private static void fits(PadCustomization c, PadLayout n, String what) {
        for (int mode = 0; mode < 2; mode++) {
            for (int a = 0; a < PadCustomization.COUNT; a++) {
                if (!shown(c, a, mode == 1)) continue;
                final float sa = sc(c, n, a), ax = cx(c, n, a), ay = cy(c, n, a);
                check(ax - n.halfW[a] * sa >= n.left - 0.5f && ax + n.halfW[a] * sa <= n.left + n.width + 0.5f &&
                      ay - n.halfH[a] * sa >= n.top - 0.5f && ay + n.halfH[a] * sa <= n.top + n.height + 0.5f, what + ": control " + a + " outside the safe area");
                for (int b = a + 1; b < PadCustomization.COUNT; b++) {
                    if (!shown(c, b, mode == 1)) continue;
                    final float sb = sc(c, n, b), dx = Math.abs(ax - cx(c, n, b)), dy = Math.abs(ay - cy(c, n, b));
                    final float wx = n.halfW[a] * sa + n.halfW[b] * sb, hy = n.halfH[a] * sa + n.halfH[b] * sb;
                    final boolean round = a <= PadCustomization.SQUARE && b <= PadCustomization.SQUARE;
                    check(!(round ? dx * dx / (wx * wx) + dy * dy / (hy * hy) < 1f : dx < wx && dy < hy), what + ": controls " + a + " and " + b + " overlap");
                }
            }
        }
    }

    private static void movedLayoutOnEveryScreen() {
        for (String text : new String[] { MOVED, BENIGN }) for (float[] s : SCREENS) {
            final int w = (int) s[0], h = (int) s[1];
            final String what = w + "x" + h + " bars " + (int) s[3] + "," + (int) s[4] + "," + (int) s[5] + "," + (int) s[6];
            final LegacyPadLayout old = new LegacyPadLayout(w, h, w, h, 0, 0, (int) s[3], (int) s[4], (int) s[5], (int) s[6]);
            final PadLayout now = new PadLayout(w, h, w, h, 0, 0, 0, 0, 0, 0, s[2]);
            final PadCustomization.Loaded loaded = PadCustomization.load(text);
            check(loaded.legacy && !loaded.unreadable && loaded.damaged == 0, "a 0.1.4 string reads as legacy, whole");
            final PadCustomization before = PadCustomization.load(text).layout, c = loaded.layout;
            int customized = 0;
            for (int i = 0; i < PadCustomization.COUNT; i++) if (before.customized(i)) customized++;
            final int resets = PadMigration.migrate(c, old, now, false);
            fits(c, now, what);
            check(c.globalOpacity == (text == MOVED ? 0.7f : 0.85f), what + ": global opacity kept");
            check(text != MOVED || c.opacity[PadCustomization.CROSS] == 0.6f || !c.customized(PadCustomization.CROSS), what + ": opacity kept");
            check(text != BENIGN || c.opacity[PadCustomization.DPAD] == 0.5f, what + ": d-pad opacity kept");
            // controls the player had not touched stay the current default; a moved one is where it was in pixels, as big as it was in pixels
            int kept = 0;
            for (int i = 0; i < PadCustomization.COUNT; i++) {
                if (!before.customized(i)) {
                    check(!c.customized(i), what + ": untouched control " + i + " became custom");
                    continue;
                }
                if (!c.customized(i)) continue; // went back to the default (counted in resets)
                kept++;
                final float oldScale = before.actualScale(i, old.halfW[i], old.halfH[i], old.width, old.height);
                final float oldW = old.halfW[i] * oldScale;
                final float newW = now.halfW[i] * sc(c, now, i);
                final boolean limited = c.scale[i] == PadCustomization.MIN_SCALE || c.scale[i] == PadCustomization.MAX_SCALE;
                if (before.scale[i] != 1f && !limited) check(Math.abs(newW - oldW) < 0.01f * oldW + 0.5f, what + ": control " + i + " changed size in pixels: " + oldW + " -> " + newW);
                if (before.x[i] >= 0f && c.x[i] >= 0f) {
                    final float ox = before.centerX(i, old.cx[i], old.halfW[i], old.halfH[i], old.left, old.width, old.height);
                    final float oy = before.centerY(i, old.cy[i], old.halfW[i], old.halfH[i], old.top, old.width, old.height);
                    // the new size can need the centre moved inside the safe area, never by more than the size change
                    final float slack = Math.abs(newW - oldW) + Math.abs(now.halfH[i] * sc(c, now, i) - old.halfH[i] * oldScale) + 1.5f;
                    check(Math.abs(cx(c, now, i) - ox) <= slack && Math.abs(cy(c, now, i) - oy) <= slack,
                            what + ": control " + i + " moved on the screen: " + ox + "," + oy + " -> " + cx(c, now, i) + "," + cy(c, now, i));
                }
            }
            // every control the player had changed is either kept or counted as put back (never silently lost); a layout that nothing in the
            // current default reaches loses nothing
            check(kept + resets == customized, what + ": " + customized + " customized controls, " + kept + " kept, " + resets + " reset");
            check(text != BENIGN || !now.sideBars || resets == 0 && kept == 3, what + ": a layout with nothing in the way lost controls: " + kept + " kept, " + resets + " reset");
            // saved again it is a current, whole layout that reads back as it is
            final PadCustomization.Loaded again = PadCustomization.load(c.serialize());
            check(!again.legacy && again.damaged == 0 && !again.unreadable && again.layout.serialize().equals(c.serialize()), what + ": migrated layout does not round trip");
            check(PadMigration.resolve(again.layout, now) == 0, what + ": migrated layout is not stable");
            check(PadMigration.notice(again, 0).isEmpty(), what + ": a clean current layout is announced");
            check(!PadMigration.notice(loaded, resets).isEmpty(), what + ": migration is not announced");
            check(PadMigration.notice(loaded, resets).length() <= 80, what + ": the notice does not fit a toast: " + PadMigration.notice(loaded, resets));
        }
    }

    private static void controlOnTheNewColumnGoesBack() {
        final int w = 2412, h = 1080;
        final LegacyPadLayout old = new LegacyPadLayout(w, h, w, h, 0, 0, 0, 0, 0, 0);
        final PadLayout now = new PadLayout(w, h, w, h, 0, 0, 0, 0, 0, 0, 2.5f);
        final PadCustomization.Loaded loaded = PadCustomization.load(LANDS_ON_COLUMN);
        final PadCustomization c = loaded.layout;
        final int resets = PadMigration.migrate(c, old, now, false);
        // L1 at (0.82, 0.30) is on the right column's shoulder buttons now: it is back at its default, the triangle in the middle of the picture is kept
        check(resets == 1 && !c.customized(PadCustomization.L1), "L1 on the right column goes back to the default: " + resets);
        check(c.customized(PadCustomization.TRIANGLE), "the triangle on the picture was dropped");
        check(c.globalOpacity == 0.4f, "global opacity kept");
        fits(c, now, "column");
        check(PadMigration.notice(loaded, resets).contains("1 control reset (no longer fit)"), "the reset is named: " + PadMigration.notice(loaded, resets));
    }

    private static void stickChoiceOfTheOldPad() {
        // 16:9 has no side bars, so 0.1.4 had one left control and the saved choice of the stick; with side bars both showed and the choice meant nothing
        final PadLayout narrow = new PadLayout(1920, 1080, 1920, 1080, 0, 0, 0, 0, 0, 0, 2f);
        final PadCustomization one = PadCustomization.load(MOVED).layout;
        PadMigration.migrate(one, new LegacyPadLayout(1920, 1080, 1920, 1080, 0, 0, 0, 0, 0, 0), narrow, true);
        check(one.stickMode, "the stick chosen on a screen without side bars stays chosen");
        final PadLayout wide = new PadLayout(2412, 1080, 2412, 1080, 0, 0, 0, 0, 0, 0, 2.5f);
        final PadCustomization two = PadCustomization.load(MOVED).layout;
        PadMigration.migrate(two, new LegacyPadLayout(2412, 1080, 2412, 1080, 0, 0, 0, 0, 0, 0), wide, true);
        check(!two.stickMode, "with side bars the d-pad is the default left control");
    }

    private static void damagedLayoutKeepsWhatIsValid() {
        final PadCustomization good = new PadCustomization();
        good.globalOpacity = 0.6f;
        good.stickMode = true;
        good.x[PadCustomization.DPAD] = 0.2f; good.y[PadCustomization.DPAD] = 0.6f; good.scale[PadCustomization.DPAD] = 1.4f;
        good.x[PadCustomization.CROSS] = 0.8f; good.y[PadCustomization.CROSS] = 0.7f;
        good.hidden[PadCustomization.CONFIG] = true;
        final String text = good.serialize();
        final String[] f = text.split(",", -1);
        final int per = 5, head = 3;
        // one control's position out of range, another's scale not a number, a third's flag unknown
        final String[] bad = f.clone();
        bad[head + PadCustomization.CROSS * per] = "1.700";
        bad[head + PadCustomization.START * per + 2] = "abc";
        bad[head + PadCustomization.L1 * per + 4] = "2";
        PadCustomization.Loaded l = PadCustomization.load(String.join(",", bad));
        check(!l.legacy && !l.unreadable && l.damaged == 3, "three damaged controls counted: " + l.damaged);
        check(l.layout.x[PadCustomization.CROSS] == -1f && l.layout.scale[PadCustomization.START] == 1f && !l.layout.hidden[PadCustomization.L1], "damaged controls are at their default");
        check(l.layout.x[PadCustomization.DPAD] == 0.2f && l.layout.scale[PadCustomization.DPAD] == 1.4f && l.layout.hidden[PadCustomization.CONFIG] && l.layout.stickMode && l.layout.globalOpacity == 0.6f,
                "the valid controls and the header are kept");
        check(PadMigration.notice(l, 0).contains("3 settings reset"), "damage is announced: " + PadMigration.notice(l, 0));
        // a damaged header field
        final String[] head1 = f.clone();
        head1[1] = "7.5";
        head1[2] = "x";
        l = PadCustomization.load(String.join(",", head1));
        check(l.damaged == 2 && l.layout.globalOpacity == 1f && !l.layout.stickMode && l.layout.x[PadCustomization.DPAD] == 0.2f, "damaged header, controls kept");
        // a string cut short keeps the controls it reaches
        final int keep = head + (PadCustomization.START + 1) * per;
        l = PadCustomization.load(String.join(",", java.util.Arrays.copyOf(f, keep)));
        check(l.damaged == PadCustomization.COUNT - PadCustomization.START - 1 && l.layout.x[PadCustomization.DPAD] == 0.2f && l.layout.x[PadCustomization.CROSS] == 0.8f, "short string: " + l.damaged);
        l = PadCustomization.load(String.join(",", java.util.Arrays.copyOf(f, keep + 2)));
        check(l.damaged == PadCustomization.COUNT - PadCustomization.START - 1, "a cut inside a control loses that control");
        // more fields than this version has controls (a newer string): the first controls are kept
        l = PadCustomization.load(text + ",0.5,0.5,1,1,0");
        check(l.damaged == 1 && l.layout.serialize().equals(text), "extra fields are ignored");
        // surrounding spaces and a trailing newline from a hand edit are fine
        check(PadCustomization.load("  " + text + " \n").damaged == 0, "whitespace");
        // unknown or unusable: the default layout, flagged
        for (String junk : new String[] { "3," + text.substring(2), "garbage", "2", "2,0.5,0", "1,NaN", "0," + text.substring(2), "[", ",,,,", "1" }) {
            l = PadCustomization.load(junk);
            check(l.unreadable && !l.legacy && l.layout.serialize().equals(new PadCustomization().serialize()), "unreadable: '" + junk + "'");
            check(!PadMigration.notice(l, 0).isEmpty(), "unreadable is announced: '" + junk + "'");
        }
        check(!PadCustomization.load("").unreadable && !PadCustomization.load(null).unreadable && PadMigration.notice(PadCustomization.load(""), 0).isEmpty(), "no layout is not an error");
        check(PadMigration.notice(PadCustomization.load(text), 0).isEmpty(), "a clean current layout needs no notice");
    }

    private static void overlappingLayoutIsPutRight() {
        // a layout whose controls sit on one place (hand edited, or saved on another screen shape): the one with the higher id goes back, the other stays
        final PadLayout now = new PadLayout(2412, 1080, 2412, 1080, 0, 0, 0, 0, 0, 0, 2.5f);
        final PadCustomization c = new PadCustomization();
        c.x[PadCustomization.CIRCLE] = 0.5f; c.y[PadCustomization.CIRCLE] = 0.5f;
        c.x[PadCustomization.CROSS] = 0.5f; c.y[PadCustomization.CROSS] = 0.52f;
        c.x[PadCustomization.START] = 0.9f; c.y[PadCustomization.START] = 0.1f; // on R2, a different control
        final int resets = PadMigration.resolve(c, now);
        check(resets >= 2 && c.customized(PadCustomization.CROSS) && !c.customized(PadCustomization.CIRCLE) && !c.customized(PadCustomization.START), "overlaps put right: " + resets);
        fits(c, now, "overlaps");
        // the stick and the d-pad share a place and never count against each other; a stick moved off the d-pad stays
        final PadCustomization s = new PadCustomization();
        s.x[PadCustomization.STICK] = 0.3f; s.y[PadCustomization.STICK] = 0.5f;
        check(PadMigration.resolve(s, now) == 0 && s.customized(PadCustomization.STICK), "the stick on its own place");
        check(PadMigration.resolve(new PadCustomization(), now) == 0, "the default layout is fine");
    }

    public static void main(String[] args) {
        movedLayoutOnEveryScreen();
        controlOnTheNewColumnGoesBack();
        stickChoiceOfTheOldPad();
        damagedLayoutKeepsWhatIsValid();
        overlappingLayoutIsPutRight();
        System.out.println("pad migration ok");
    }
}
