package org.p4pc.game;

/**
 * Carries a layout saved by 0.1.4 (version 1) over to the current pad, and puts right a layout that does not fit the screen it is loaded on.
 *
 * A saved position is a fraction of the safe rectangle and a saved size a multiple of the control's default size, and both pads differ in what
 * they mean: 0.1.4 took the system bars' insets into account (a phone with three-button navigation reports the hidden bar as an inset), put the
 * stick beside the d-pad where the current pad has one control for both, and sized every control from a smaller unit. Each control the player
 * had moved or resized is therefore converted through {@link LegacyPadLayout}: it keeps the place on the screen and the size in pixels it had,
 * written as a fraction of the current safe rectangle and a multiple of the current default size. A control the player had not touched takes the
 * current default (the rest of the current layout is kept). Where a converted control now sits on another control, it goes back to its
 * default place and size, and the player is told (see {@link #notice}).
 */
final class PadMigration {
    private PadMigration() { }

    /**
     * Converts `c` (a version 1 layout) in place. `stickSwitched` is 0.1.4's saved choice of the stick for the single left control that a
     * screen without side bars had. Returns how many controls had to go back to their default place.
     */
    static int migrate(PadCustomization c, LegacyPadLayout old, PadLayout now, boolean stickSwitched) {
        if (!old.sideBars && stickSwitched) c.stickMode = true;
        for (int id = 0; id < PadCustomization.COUNT; id++) {
            if (!c.customized(id)) continue;
            if (old.halfW[id] <= 0f || old.halfH[id] <= 0f) { // 0.1.4 had no such control here (the switch beside side bars): nothing of the player's
                c.resetControl(id);
                continue;
            }
            // where the control was and how big, on the 0.1.4 pad
            final float oldScale = c.actualScale(id, old.halfW[id], old.halfH[id], old.width, old.height);
            final float oldX = c.centerX(id, old.cx[id], old.halfW[id], old.halfH[id], old.left, old.width, old.height);
            final float oldY = c.centerY(id, old.cy[id], old.halfW[id], old.halfH[id], old.top, old.width, old.height);
            final float moved = c.x[id], movedY = c.y[id], opacity = c.opacity[id];
            final float scale = c.scale[id] == 1f ? 1f // the default size, which is the current one now
                    : Math.max(PadCustomization.MIN_SCALE, Math.min(PadCustomization.MAX_SCALE, oldScale * old.halfW[id] / now.halfW[id]));
            c.scale[id] = scale;
            if (moved < 0f) { // resized only: the default place
                c.x[id] = c.y[id] = -1f;
            } else {
                final float halfW = now.halfW[id] * scale, halfH = now.halfH[id] * scale;
                c.x[id] = (PadCustomization.clampCenter(oldX, halfW, now.left, now.width) - now.left) / now.width;
                c.y[id] = (PadCustomization.clampCenter(oldY, halfH, now.top, now.height) - now.top) / now.height;
            }
            c.opacity[id] = opacity;
        }
        return resolve(c, now);
    }

    private static boolean shown(PadCustomization c, int id, boolean stickMode) {
        if (c.hidden[id]) return false;
        final boolean stick = c.hidden[PadCustomization.DPAD] || (!c.hidden[PadCustomization.STICK] && stickMode);
        if (id == PadCustomization.STICK) return stick;
        if (id == PadCustomization.DPAD) return !stick;
        if (id == PadCustomization.TOGGLE) return !c.hidden[PadCustomization.STICK] && !c.hidden[PadCustomization.DPAD];
        return true;
    }

    private static boolean overlap(PadCustomization c, PadLayout now, int a, int b) {
        final float sa = c.actualScale(a, now.halfW[a], now.halfH[a], now.width, now.height);
        final float sb = c.actualScale(b, now.halfW[b], now.halfH[b], now.width, now.height);
        final float dx = Math.abs(c.centerX(a, now.cx[a], now.halfW[a], now.halfH[a], now.left, now.width, now.height)
                - c.centerX(b, now.cx[b], now.halfW[b], now.halfH[b], now.left, now.width, now.height));
        final float dy = Math.abs(c.centerY(a, now.cy[a], now.halfW[a], now.halfH[a], now.top, now.width, now.height)
                - c.centerY(b, now.cy[b], now.halfW[b], now.halfH[b], now.top, now.width, now.height));
        final float wx = now.halfW[a] * sa + now.halfW[b] * sb, hy = now.halfH[a] * sa + now.halfH[b] * sb;
        final boolean round = a <= PadCustomization.SQUARE && b <= PadCustomization.SQUARE;
        return round ? dx * dx / (wx * wx) + dy * dy / (hy * hy) < 1f : dx < wx && dy < hy;
    }

    /**
     * Puts every moved or resized control that lies on another control back to its default place and size (the controls that were not moved
     * always fit together, PadLayoutTest checks it), whichever of the stick and the d-pad is the left control. Returns how many went back.
     */
    static int resolve(PadCustomization c, PadLayout now) {
        int resets = 0;
        for (int round = 0; round < PadCustomization.COUNT; round++) {
            int victim = -1;
            for (int a = 0; a < PadCustomization.COUNT && victim < 0; a++) {
                for (int b = a + 1; b < PadCustomization.COUNT && victim < 0; b++) {
                    if (!c.customized(a) && !c.customized(b)) continue;
                    boolean together = false;
                    for (int mode = 0; mode < 2 && !together; mode++)
                        together = shown(c, a, mode == 1) && shown(c, b, mode == 1) && overlap(c, now, a, b);
                    if (together) victim = c.customized(b) ? b : a;
                }
            }
            if (victim < 0) break;
            c.resetControl(victim);
            resets++;
        }
        return resets;
    }

    /**
     * What the player is told after a layout was read: "" when it was a clean current one. One short line, because it goes in a toast and Android
     * cuts a toast at about 80 characters on a phone held sideways.
     */
    static String notice(PadCustomization.Loaded loaded, int resets) {
        if (loaded.unreadable) return "Saved touch layout unreadable; default layout used.";
        if (!loaded.legacy && loaded.damaged == 0 && resets == 0) return "";
        final StringBuilder out = new StringBuilder(loaded.legacy ? "Old touch layout carried over" : "Touch layout was damaged");
        if (loaded.damaged == 0 && resets == 0) return out.append('.').toString();
        out.append(": ");
        if (loaded.damaged > 0) out.append(loaded.damaged).append(loaded.damaged == 1 ? " setting" : " settings").append(" reset");
        if (loaded.damaged > 0 && resets > 0) out.append(", ");
        if (resets > 0) out.append(resets).append(resets == 1 ? " control" : " controls").append(" reset (no longer fit)");
        return out.toString();
    }
}
