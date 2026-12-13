package org.p4pc.game;

final class PadLayoutTest {
    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    /** Landscape screens: width, height, density (px per dp). */
    private static final float[][] SCREENS = {
        {2412, 1080, 2.5f},    // Realme 9 Pro, 20:9 (the screen in issue 16)
        {2400, 1080, 2.8125f}, // Galaxy S20+ scaled to 1080p, 20:9
        {2340, 1080, 2.8125f}, // 19.5:9
        {2160, 1080, 2.625f},  // 18:9
        {1920, 1080, 2.0f},    // 16:9 tablet or small TV
        {1920, 1200, 2.0f},    // 16:10 tablet
        {1280, 720, 2.0f},     // small 16:9
    };

    private static void inside(PadLayout p) {
        final float r = 2.6f * p.unit;
        check(p.dpadX - r >= p.left && p.dpadX + r <= p.left + p.width, "d-pad outside safe width");
        check(p.faceX - r >= p.left && p.faceX + r <= p.left + p.width, "face buttons outside safe width");
        check(p.dpadY - r >= p.top && p.dpadY + r <= p.top + p.height, "buttons outside safe height");
        check(p.unit > 0, "empty pad");
    }

    private static boolean round(int id) { return id <= PadCustomization.SQUARE; }

    private static boolean overlap(PadLayout p, int a, int b) {
        final float dx = Math.abs(p.cx[a] - p.cx[b]), dy = Math.abs(p.cy[a] - p.cy[b]);
        if (round(a) && round(b)) return Math.hypot(dx, dy) < p.halfW[a] + p.halfW[b];
        return dx < p.halfW[a] + p.halfW[b] && dy < p.halfH[a] + p.halfH[b];
    }

    /** Every control inside the safe area, none on another, each at least 48 dp each way, the picture clear where there are side bars. */
    private static void controls(PadLayout p, float density, String what) { controls(p, density, what, 48f, true); }

    private static void controls(PadLayout p, float density, String what, float minDp, boolean pictureClear) {
        for (int i = 0; i < PadCustomization.COUNT; i++) {
            check(p.cx[i] - p.halfW[i] >= p.left - 0.5f && p.cx[i] + p.halfW[i] <= p.left + p.width + 0.5f &&
                  p.cy[i] - p.halfH[i] >= p.top - 0.5f && p.cy[i] + p.halfH[i] <= p.top + p.height + 0.5f, what + ": control " + i + " leaves the safe area");
            check(2f * p.touchHalfW[i] >= minDp * density && 2f * p.touchHalfH[i] >= minDp * density,
                    what + ": control " + i + " is under " + minDp + " dp to touch: " + 2f * p.touchHalfW[i] / density + " x " + 2f * p.touchHalfH[i] / density);
            // a touch region that is larger than the drawn control (SELECT, START) must not reach another control
            for (int j = 0; j < PadCustomization.COUNT; j++) {
                if (j == i || (i != PadCustomization.START && i != PadCustomization.SELECT)) continue;
                check(Math.abs(p.cx[i] - p.cx[j]) >= p.touchHalfW[i] + p.halfW[j] - 0.5f || Math.abs(p.cy[i] - p.cy[j]) >= p.touchHalfH[i] + p.halfH[j] - 0.5f,
                        what + ": the touch region of control " + i + " reaches control " + j);
            }
            if (p.sideBars && pictureClear) {
                final boolean leftColumn = p.cx[i] < p.left + p.width / 2f;
                check(leftColumn ? p.cx[i] + p.halfW[i] <= p.left + p.gutterLeft + 0.5f : p.cx[i] - p.halfW[i] >= p.left + p.width - p.gutterRight - 0.5f,
                        what + ": control " + i + " covers the picture");
            }
            for (int j = i + 1; j < PadCustomization.COUNT; j++) {
                if (i == PadCustomization.STICK && j == PadCustomization.DPAD) continue; // one place: the d-pad or the stick
                check(!overlap(p, i, j), what + ": controls " + i + " and " + j + " overlap");
            }
        }
        check(2f * p.dpadRadius >= (minDp - 0.1f) * 2.0f * density, what + ": d-pad under 120 dp");
        startSelectSmall(p, density, what);
        check(p.halfW[PadCustomization.CROSS] * 2f >= (minDp - 0.1f) * density, what + ": face buttons under " + minDp + " dp");
    }

    /** SELECT and START are the small pills of version 0.1.4 (2.8 : 1, one 0.1.4 unit high), not the 48 dp pills of the other controls. */
    private static void startSelectSmall(PadLayout p, float density, String what) {
        for (int id : new int[] { PadCustomization.START, PadCustomization.SELECT }) {
            final float w = 2f * p.halfW[id], h = 2f * p.halfH[id];
            check(h <= p.smallUnit + 0.5f && w <= 2.8f * p.smallUnit + 0.5f, what + ": control " + id + " is bigger than the 0.1.4 pill: " + w / density + " x " + h / density);
            check(w / h >= 2.2f, what + ": control " + id + " is not a wide pill: " + w + " x " + h);
            check(h <= 2f * p.halfH[PadCustomization.L1] + 0.5f && w <= 2f * p.halfW[PadCustomization.L1] + 0.5f, what + ": control " + id + " is bigger than the shoulder pills");
        }
    }

    /** The layout the activity hands the pad before its first draw is read from p4pc.ini's [input] touch_layout. */
    private static void savedLayoutFromIni() {
        final PadCustomization c = new PadCustomization();
        c.stickMode = true;
        c.x[PadCustomization.DPAD] = 0.25f; c.y[PadCustomization.DPAD] = 0.5f; c.scale[PadCustomization.DPAD] = 1.5f;
        c.hidden[PadCustomization.CONFIG] = true;
        final String saved = c.serialize();
        final String ini = "[video]\ntouch_layout = wrong section\n[Input]\n# touch_layout=1\ntouch_scroll = 1\nTouch_Layout = " + saved + " ; a comment\n[mods]\n";
        check(PadCustomization.fromIni(ini).equals(saved), "the saved layout is not read from the settings text: " + PadCustomization.fromIni(ini));
        final PadCustomization back = PadCustomization.parse(PadCustomization.fromIni(ini));
        check(back.stickMode && back.hidden[PadCustomization.CONFIG] && back.scale[PadCustomization.DPAD] == 1.5f && back.x[PadCustomization.DPAD] == 0.25f,
                "the layout read from the settings is not the saved one");
        check(PadCustomization.fromIni("").isEmpty() && PadCustomization.fromIni(null).isEmpty(), "an empty or missing file has no layout");
        check(PadCustomization.fromIni("[input]\ntouch_scroll = 1\n").isEmpty(), "no touch_layout line, no layout");
        check(PadCustomization.fromIni("[video]\ntouch_layout = " + saved + "\n").isEmpty(), "touch_layout outside [input] is not the layout");
        check(PadCustomization.fromIni("[input]\ntouch_layout=" + saved + "\n").equals(saved), "no spaces around =");
    }

    public static void main(String[] args) {
        savedLayoutFromIni();
        for (float[] s : SCREENS) {
            final int w = (int) s[0], h = (int) s[1];
            final String what = w + "x" + h + "@" + s[2];
            final PadLayout p = new PadLayout(w, h, w, h, 0, 0, 0, 0, 0, 0, s[2]);
            controls(p, s[2], what);
            check(s[0] / s[1] < 2.1f || p.halfW[PadCustomization.CROSS] * 2f >= 52f * s[2], what + ": face buttons under 52 dp on a 19.5:9 or wider screen");
            inside(p);
            // with a camera cut-out on a side, and with a bar on the other side and below
            controls(new PadLayout(w, h, w, h, 0, 0, 132, 0, 0, 0, s[2]), s[2], what + " left cutout", 47.9f, false);
            // (a 640x360 dp screen with a bar below has no height left for 48 dp pills and large buttons: not required there)
            if (h >= 1000) controls(new PadLayout(w, h, w, h, 0, 0, 0, 0, 132, 48, s[2]), s[2], what + " right inset", 44f, false);
            System.out.printf("%s sideBars=%b dpad=%.0fdp face=%.0fdp shoulder=%.0fx%.0fdp start=%.0fx%.0fdp (touch %.0fx%.0f) select=%.0fx%.0fdp%n", what, p.sideBars,
                    2f * p.dpadRadius / s[2], 2f * p.halfW[PadCustomization.CROSS] / s[2],
                    2f * p.halfW[PadCustomization.L1] / s[2], 2f * p.halfH[PadCustomization.L1] / s[2],
                    2f * p.halfW[PadCustomization.START] / s[2], 2f * p.halfH[PadCustomization.START] / s[2],
                    2f * p.touchHalfW[PadCustomization.START] / s[2], 2f * p.touchHalfH[PadCustomization.START] / s[2],
                    2f * p.halfW[PadCustomization.SELECT] / s[2], 2f * p.halfH[PadCustomization.SELECT] / s[2]);
        }
        PadLayout plain = new PadLayout(2340, 1080, 2340, 1080, 0, 0, 0, 0, 0, 0, 2.8125f);
        check(plain.sideBars && plain.gutter == 450f && plain.dpadX == 225f, "unobstructed 19.5:9 layout changed");
        check(!new PadLayout(1920, 1080, 1920, 1080, 0, 0, 0, 0, 0, 0, 2f).sideBars, "16:9 has no side bars");
        PadLayout left = new PadLayout(2340, 1080, 2340, 1080, 0, 0, 132, 0, 0, 0, 2.8125f);
        check(left.left == 132f && left.dpadX - left.dpadRadius >= 132f, "132px left inset ignored");
        // the picture stays centred in the whole screen, not in what a cutout leaves: the bars are unequal and both are used as they are
        check(left.gutterLeft == 450f - 132f && left.gutterRight == 450f, "unequal bars beside the centred picture");
        // a 3-button bar the phone reports as an inset (issue 16): the same pad when it is not passed on as one
        PadLayout realme = new PadLayout(2412, 1080, 2412, 1080, 0, 0, 0, 0, 0, 0, 2.5f);
        check(realme.sideBars && realme.gutter == 486f && realme.dpadX == 243f, "20:9 phone without the bar as an inset");
        // 0.1.4's START and SELECT on the screen of issue 16: 84 x 30 dp pills (the 0.1.5 ones were 150 x 48 and 88 x 48 dp)
        check(Math.abs(2f * realme.halfW[PadCustomization.START] / 2.5f - 84f) < 2f && Math.abs(2f * realme.halfH[PadCustomization.START] / 2.5f - 30f) < 1.5f, "START is not the 0.1.4 pill");
        check(Math.abs(2f * realme.halfW[PadCustomization.SELECT] / 2.5f - 84f) < 2f && Math.abs(2f * realme.halfH[PadCustomization.SELECT] / 2.5f - 30f) < 1.5f, "SELECT is not the 0.1.4 pill");
        check(realme.dpadRadius * 2f / 2.5f >= 160f && realme.faceRadius * 2f / 2.5f >= 60f, "20:9 phone: big d-pad and face buttons");
        inside(left);
        PadLayout right = new PadLayout(2340, 1080, 2340, 1080, 0, 0, 0, 0, 132, 0, 2.8125f);
        check(right.left + right.width == 2208f, "right inset ignored");
        inside(right);
        PadLayout vertical = new PadLayout(2340, 1080, 2340, 1080, 0, 0, 0, 60, 0, 48, 2.8125f);
        check(vertical.top == 60f && vertical.height == 972f, "vertical insets ignored");
        inside(vertical);
        controls(vertical, 2.8125f, "vertical insets", 44f, false);
        PadLayout moved = new PadLayout(2208, 1080, 2340, 1080, 132, 0, 132, 0, 0, 0, 2.8125f);
        check(moved.left == 0f && moved.width == 2208f, "already-inset view was inset twice");
        inside(moved);
        PadLayout narrow = new PadLayout(1280, 720, 1280, 720, 0, 0, 132, 20, 50, 30, 2f);
        check(!narrow.sideBars, "narrow layout should overlay the frame");
        inside(narrow);

        PadCustomization custom = new PadCustomization();
        custom.x[PadCustomization.CROSS] = 0.75f;
        custom.y[PadCustomization.CROSS] = 0.4f;
        custom.scale[PadCustomization.CROSS] = 1.5f;
        custom.opacity[PadCustomization.CROSS] = 0.5f;
        custom.globalOpacity = 0.5f;
        PadCustomization roundTrip = PadCustomization.parse(custom.serialize());
        check(roundTrip.serialize().equals(custom.serialize()), "layout round trip");
        check(roundTrip.x[PadCustomization.CROSS] == 0.75f, "layout position");
        check(roundTrip.opacity[PadCustomization.CROSS] == 0.5f, "layout opacity");
        check(PadCustomization.parse(null).serialize().equals(new PadCustomization().serialize()), "missing layout fallback");
        check(PadCustomization.parse("1,NaN").serialize().equals(new PadCustomization().serialize()), "corrupt layout fallback");
        // a damaged setting resets that control only; the rest of the layout is kept (PadMigrationTest has the full rules)
        final PadCustomization damaged = PadCustomization.parse(custom.serialize().replace("0.750", "NaN"));
        check(damaged.x[PadCustomization.CROSS] == -1f && damaged.scale[PadCustomization.CROSS] == 1f && damaged.globalOpacity == 0.5f,
                "nonfinite control falls back alone");

        // the left control is the d-pad, the stick, or only the one of the two that is shown
        PadCustomization hide = new PadCustomization();
        check(hide.dpadActive() && !hide.stickActive() && hide.toggleUsable(), "default: d-pad, the switch usable");
        hide.stickMode = true;
        check(hide.stickActive() && !hide.dpadActive(), "stick mode");
        hide.hidden[PadCustomization.STICK] = true;
        check(!hide.stickActive() && hide.dpadActive() && !hide.toggleUsable(), "stick hidden: the d-pad stays, no switch");
        hide.hidden[PadCustomization.STICK] = false;
        hide.hidden[PadCustomization.DPAD] = true;
        check(hide.stickActive() && !hide.dpadActive() && !hide.toggleUsable(), "d-pad hidden: the stick, no switch");
        hide.hidden[PadCustomization.STICK] = true;
        check(!hide.stickActive() && !hide.dpadActive(), "both hidden: no left control");
        hide.hidden[PadCustomization.CONFIG] = true;
        PadCustomization hideTrip = PadCustomization.parse(hide.serialize());
        check(hideTrip.serialize().equals(hide.serialize()) && hideTrip.hidden[PadCustomization.CONFIG] && hideTrip.stickMode, "visibility round trip");
        // the settings buffer on the native side is 600 bytes: even the longest string must fit
        for (int i = 0; i < PadCustomization.COUNT; i++) {
            hide.x[i] = 0.123f; hide.y[i] = 0.456f; hide.scale[i] = 1.234f; hide.opacity[i] = 0.789f; hide.hidden[i] = true;
        }
        check(hide.serialize().length() < 599, "longest layout string fits the settings buffer: " + hide.serialize().length());
        check(PadCustomization.parse(hide.serialize()).hidden[PadCustomization.START], "all hidden round trip");
        // a version 1 string (saved before visibility existed) still loads: nothing hidden, d-pad
        StringBuilder v1 = new StringBuilder("1,0.800");
        for (int i = 0; i < PadCustomization.COUNT; i++)
            v1.append(i == PadCustomization.CROSS ? ",0.750,0.400,1.500,0.500" : ",-1.000,-1.000,1.000,1.000");
        PadCustomization old = PadCustomization.parse(v1.toString());
        check(old.x[PadCustomization.CROSS] == 0.75f && old.globalOpacity == 0.8f && !old.stickMode && !old.hidden[PadCustomization.CONFIG], "version 1 layout");
        final PadCustomization badFlag = PadCustomization.parse(hide.serialize().replaceFirst(",1$", ",7"));
        check(!badFlag.hidden[PadCustomization.TOGGLE] && badFlag.hidden[PadCustomization.START] && badFlag.x[PadCustomization.TOGGLE] == -1f, "bad hidden flag resets that control only");
        check(PadCustomization.clampCenter(0, 20, 100, 200) == 120, "left safe clamp");
        check(PadCustomization.clampCenter(400, 20, 100, 200) == 280, "right safe clamp");
        check(PadCustomization.clampCenter(0, 120, 100, 200) == 200, "oversize safe clamp");
    }
}
