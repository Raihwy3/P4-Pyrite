package org.p4pc.game;

/**
 * Where version 0.1.4 put the pad's controls, kept only to carry a layout saved by that version over to the current pad (PadMigration). The
 * 0.1.4 pad took the system bars' insets into account, put the stick and the d-pad side by side and sized its pills from one unit; a saved
 * position is a fraction of that pad's safe rectangle and a saved size is a multiple of that pad's control, so neither means anything on the
 * current geometry until they are converted through this one. Arguments and result are PadLayout's, except that the insets are the 0.1.4 ones
 * (the system bars and the cut-out together) and that the controls are the 0.1.4 ones' bounds, by PadCustomization id.
 */
final class LegacyPadLayout {
    final float left, top, width, height, unit;
    final boolean sideBars;
    final float[] cx = new float[PadCustomization.COUNT], cy = new float[PadCustomization.COUNT];
    final float[] halfW = new float[PadCustomization.COUNT], halfH = new float[PadCustomization.COUNT];

    LegacyPadLayout(int viewWidth, int viewHeight, int rootWidth, int rootHeight, int viewX, int viewY,
                    int insetLeft, int insetTop, int insetRight, int insetBottom) {
        left = Math.max(0, Math.min(viewWidth, insetLeft - viewX));
        top = Math.max(0, Math.min(viewHeight, insetTop - viewY));
        final float right = Math.max(left, Math.min(viewWidth, rootWidth - insetRight - viewX));
        final float bottom = Math.max(top, Math.min(viewHeight, rootHeight - insetBottom - viewY));
        width = right - left;
        height = bottom - top;
        final float gutter = Math.max(0f, (width - height * 4f / 3f) / 2f);
        sideBars = gutter >= height * 0.32f && height > 0f;
        final float u = sideBars ? Math.min(height / 14.4f, gutter / 6.4f) : Math.min(width, height * 1.7f) / 17f;
        unit = u;
        final float dpadX = left + (sideBars ? gutter / 2f : 3.2f * u);
        final float dpadY = top + height - (sideBars ? 4.4f : 3.4f) * u;
        final float faceX = left + width - (dpadX - left), faceY = dpadY;
        final float shoulderW = 1.4f * u, shoulderH = 0.55f * u;
        set(PadCustomization.L1, dpadX, top + 0.95f * u, shoulderW, shoulderH);
        set(PadCustomization.L2, dpadX, top + 2.25f * u, shoulderW, shoulderH);
        set(PadCustomization.R1, faceX, top + 0.95f * u, shoulderW, shoulderH);
        set(PadCustomization.R2, faceX, top + 2.25f * u, shoulderW, shoulderH);
        set(PadCustomization.CONFIG, faceX, top + 3.55f * u, shoulderW, shoulderH);
        final float selectX = sideBars ? dpadX : left + width / 2f - 1.8f * u;
        final float startX = sideBars ? faceX : left + width / 2f + 1.8f * u;
        set(PadCustomization.SELECT, selectX, top + height - u, shoulderW, shoulderH);
        set(PadCustomization.START, startX, top + height - u, shoulderW, shoulderH);
        // the stick sat between L2 and the d-pad's ring beside it, and took the d-pad's place where there was room for one only
        set(PadCustomization.STICK, dpadX, sideBars ? (top + 3f * u + dpadY - 2.6f * u) / 2f : dpadY, 1.8f * u, 1.8f * u);
        set(PadCustomization.DPAD, dpadX, dpadY, 2.4f * u, 2.4f * u);
        if (sideBars) set(PadCustomization.TOGGLE, 0f, 0f, 0f, 0f); // no switch with both shown
        else set(PadCustomization.TOGGLE, dpadX, top + 3.55f * u, shoulderW, shoulderH);
        set(PadCustomization.CROSS, faceX, faceY + 1.5f * u, 0.9f * u, 0.9f * u);
        set(PadCustomization.CIRCLE, faceX + 1.5f * u, faceY, 0.9f * u, 0.9f * u);
        set(PadCustomization.TRIANGLE, faceX, faceY - 1.5f * u, 0.9f * u, 0.9f * u);
        set(PadCustomization.SQUARE, faceX - 1.5f * u, faceY, 0.9f * u, 0.9f * u);
    }

    private void set(int id, float x, float y, float hw, float hh) {
        cx[id] = x; cy[id] = y; halfW[id] = hw; halfH[id] = hh;
    }
}
