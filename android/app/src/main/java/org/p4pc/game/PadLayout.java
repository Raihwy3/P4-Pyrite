package org.p4pc.game;

/**
 * Touch-pad geometry in overlay-local pixels. The safe rectangle is supplied in root-view coordinates, since a parent may already have moved the
 * overlay.
 *
 * Two columns, one on each side of the picture: shoulders L2 and L1 on top of the left one, R2, R1 and CONFIG on the right one; the d-pad (or
 * the stick, one control switched by the toggle pill) at the bottom left with SELECT and the toggle just above it; the face buttons bottom
 * right with START above them. On a phone wider than 16:9 the columns fill the bars beside the 4:3 picture, so the picture stays clear;
 * on a narrower screen they sit over its edges. Every touch target is at least {@link #MIN_TOUCH_DP} dp high, the d-pad and the stick are about
 * 150 dp across. SELECT and START are the exception to the size of the other pills: they are drawn as the small 2.8 : 1 pills of version 0.1.4 (they
 * matter least), but their touch regions ({@link #touchHalfW}, {@link #touchHalfH}) still reach {@link #MIN_TOUCH_DP} dp.
 */
final class PadLayout {
    /** Android's accessibility guideline for a touch target. */
    static final float MIN_TOUCH_DP = 48f;
    final float left, top, width, height, gutter, unit, dpadX, dpadY, faceX, faceY;
    final boolean sideBars;
    /** The free space left and right of the 4:3 picture, which is centred in the whole view (not in the safe rectangle), up to the safe edges. */
    final float gutterLeft, gutterRight;
    /** Width of each control column. */
    final float column;
    /** Radius of the d-pad ring and the stick's travel, of a face button, and the face buttons' distance from their centre. */
    final float dpadRadius, faceRadius, faceOffset;
    /** Per control (PadCustomization ids): centre, half size. Pills are rounded rectangles; the stick, the d-pad and the face buttons are round. */
    final float[] cx = new float[PadCustomization.COUNT], cy = new float[PadCustomization.COUNT];
    final float[] halfW = new float[PadCustomization.COUNT], halfH = new float[PadCustomization.COUNT];
    /** Per control: half size of the touch region, which is the drawn size except for SELECT and START (drawn small, touched at 48 dp). */
    final float[] touchHalfW = new float[PadCustomization.COUNT], touchHalfH = new float[PadCustomization.COUNT];
    /** Unit of the small SELECT and START pills: the pad unit of version 0.1.4 (their height is one of it, their width 2.8). */
    final float smallUnit;

    PadLayout(int viewWidth, int viewHeight, int rootWidth, int rootHeight, int viewX, int viewY,
              int insetLeft, int insetTop, int insetRight, int insetBottom, float density) {
        left = Math.max(0, Math.min(viewWidth, insetLeft - viewX));
        top = Math.max(0, Math.min(viewHeight, insetTop - viewY));
        final float right = Math.max(left, Math.min(viewWidth, rootWidth - insetRight - viewX));
        final float bottom = Math.max(top, Math.min(viewHeight, rootHeight - insetBottom - viewY));
        width = right - left;
        height = bottom - top;
        final float pictureLeft = Math.max(0f, (viewWidth - viewHeight * 4f / 3f) / 2f);
        gutterLeft = Math.max(0f, pictureLeft - left);
        gutterRight = Math.max(0f, right - (viewWidth - pictureLeft));
        gutter = Math.min(gutterLeft, gutterRight);
        sideBars = gutter >= height * 0.32f && height > 0f;
        final float dp = Math.max(0.5f, density);
        // The right column is the tallest stack: R2, R1, CONFIG, then START, the face buttons and their margins (6.4 u and four pill heights, plus a
        // gap of 0.2 u between pills). Pills are 1.3 u high but never under 48 dp: where that is the larger, u shrinks until the column fits.
        final float minPill = MIN_TOUCH_DP * dp;
        float fit = (height - 4f * minPill) / 6.6f;
        if (1.3f * fit > minPill) fit = height / 11.8f;
        final float wanted = sideBars ? Math.min(Math.min(gutter / 5.4f, height / 12.5f), fit) : Math.min(Math.min(height / 14.4f, width / 22f), fit);
        // a face button (1.9 u across) is never under 48 dp where the height allows it, even if its column then runs into the picture
        final float u = Math.max(1f, Math.max(wanted, Math.min(MIN_TOUCH_DP * dp / 1.9f, fit)));
        unit = u;
        column = sideBars ? gutter : 5.4f * u;
        dpadRadius = 2.45f * u;
        faceRadius = 0.95f * u;
        faceOffset = 1.62f * u;
        // column centres; never so close to a safe edge that the ring or the face cluster (2.6 u from their centre) would leave the safe area
        final float leftX = Math.max(left + (sideBars ? gutterLeft : column) / 2f, left + 2.6f * u);
        final float rightX = Math.min(right - (sideBars ? gutterRight : column) / 2f, right - 2.6f * u);
        dpadX = leftX;
        dpadY = top + height - 0.5f * u - dpadRadius; // clear of the bottom edge, where the home gesture starts
        faceX = rightX;
        faceY = dpadY;

        final float pillH = Math.max(1.3f * u, minPill), pillHalfH = pillH / 2f;
        smallUnit = Math.max(1f, sideBars ? Math.min(height / 14.4f, gutter / 6.4f) : Math.min(width, height * 1.7f) / 17f);
        final float shoulderHalfW = Math.min(column - 0.3f * u, 4.4f * u) / 2f;
        final float row1 = top + 0.3f * u + pillHalfH, row2 = row1 + pillH + 0.2f * u, row3 = row2 + pillH + 0.2f * u;
        set(PadCustomization.L2, leftX, row1, shoulderHalfW, pillHalfH);
        set(PadCustomization.L1, leftX, row2, shoulderHalfW, pillHalfH);
        set(PadCustomization.R2, rightX, row1, shoulderHalfW, pillHalfH);
        set(PadCustomization.R1, rightX, row2, shoulderHalfW, pillHalfH);
        set(PadCustomization.CONFIG, rightX, row3, shoulderHalfW, pillHalfH);
        // SELECT and the toggle share the width of the column over the d-pad, START takes the face buttons'
        final float above = dpadY - dpadRadius - 0.3f * u - pillHalfH;
        final float half = (column - 0.5f * u) / 4f;
        final float selectHalfW = Math.min(1.4f * smallUnit, half), startHalfW = Math.min(1.4f * smallUnit, shoulderHalfW);
        set(PadCustomization.SELECT, leftX - half - 0.1f * u, above, selectHalfW, Math.min(selectHalfW / 2.8f, pillHalfH));
        set(PadCustomization.TOGGLE, leftX + half + 0.1f * u, above, half, pillHalfH);
        set(PadCustomization.START, rightX, above, startHalfW, Math.min(startHalfW / 2.8f, pillHalfH));
        // touched like any pill: a finger finds the 48 dp around the small pill's centre (the room is there, the larger pill filled it)
        touchHalfW[PadCustomization.SELECT] = Math.max(halfW[PadCustomization.SELECT], Math.min(minPill / 2f, half));
        touchHalfW[PadCustomization.START] = Math.max(halfW[PadCustomization.START], Math.min(minPill / 2f, shoulderHalfW));
        touchHalfH[PadCustomization.SELECT] = touchHalfH[PadCustomization.START] = pillHalfH;
        set(PadCustomization.STICK, dpadX, dpadY, dpadRadius, dpadRadius);
        set(PadCustomization.DPAD, dpadX, dpadY, dpadRadius, dpadRadius);
        final float reach = faceOffset;
        set(PadCustomization.CROSS, faceX, faceY + reach, faceRadius, faceRadius);
        set(PadCustomization.CIRCLE, faceX + reach, faceY, faceRadius, faceRadius);
        set(PadCustomization.TRIANGLE, faceX, faceY - reach, faceRadius, faceRadius);
        set(PadCustomization.SQUARE, faceX - reach, faceY, faceRadius, faceRadius);
    }

    private void set(int id, float x, float y, float hw, float hh) {
        cx[id] = x; cy[id] = y; halfW[id] = touchHalfW[id] = hw; halfH[id] = touchHalfH[id] = hh;
    }
}
