#!/usr/bin/env python3
"""Edge coverage of the full-screen effects the widescreen mode has to carry past the 4:3 canvas (issue #12).

Each surface reads the retained window capture (`<capture>.win.png`: the presented drawable, side margins included) and
checks the margins, which a 4:3 canvas leaves empty: the forecast window's noise and its corner ring, the memory-card
screen's circles, the TV-entry tunnel. Statistics, not a reference image: they hold on any renderer, and they fail on
the 4:3-only behaviour (a flat margin)."""
from pathlib import Path
import argparse
import statistics
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from png_diff import read_png


def margin(width, height):
    return (width - height * 4 // 3) // 2


def luma(pixels, channels, width, x, y):
    p = (y * width + x) * channels
    return (pixels[p] * 299 + pixels[p + 1] * 587 + pixels[p + 2] * 114) / 1000


def forecast(path):
    width, height, channels, pixels = read_png(path)
    cl = margin(width, height)
    if cl < 40:
        return False, f"no side margin ({cl}px): not a widescreen capture"
    y0, y1 = int(height * .45), int(height * .80)

    def gradient(x0, x1):
        total = count = 0
        for y in range(y0, y1, 2):
            for x in range(x0, x1 - 1, 2):
                total += abs(luma(pixels, channels, width, x, y) - luma(pixels, channels, width, x + 1, y))
                count += 1
        return total / count

    left, right = gradient(8, cl - 8), gradient(width - cl + 8, width - 8)
    ring = 0
    for y in range(0, int(height * .5), 2):
        for x in range(0, cl, 2):
            p = (y * width + x) * channels
            r, g, b = pixels[p:p + 3]
            ring += r > 200 and 120 < g < 200 and b < 80
    ok = left >= 2.0 and right >= 2.0 and ring >= 500
    return ok, f"noise_gradient left={left:.2f} right={right:.2f} (need >=2.0), ring_pixels_in_left_margin={ring} (need >=500)"


def card_screen(paths):
    results = []
    for path in paths:
        width, height, channels, pixels = read_png(path)
        cl = margin(width, height)
        if cl < 40:
            return False, f"no side margin ({cl}px): not a widescreen capture"
        base = tuple(pixels[(2 * width + 2) * channels:(2 * width + 2) * channels + 3])
        differing = total = 0
        # The dark list band crosses the whole picture; the circles show above and below it.
        for x0, x1 in ((2, cl - 2), (width - cl + 2, width - 2)):
            for ya, yb in ((.04, .27), (.53, .95)):
                for y in range(int(height * ya), int(height * yb), 3):
                    for x in range(x0, x1, 3):
                        p = (y * width + x) * channels
                        differing += max(abs(a - b) for a, b in zip(pixels[p:p + 3], base)) > 6
                        total += 1
        results.append(differing / total)
    ok = all(value >= 0.05 for value in results)
    return ok, "margin_decoration=" + ",".join(f"{value:.3f}" for value in results) + " (each need >=0.05)"


def tunnel(paths):
    popping = 0
    for path in paths:
        width, height, channels, pixels = read_png(path)
        cl = margin(width, height)
        if cl < 40:
            return False, f"no side margin ({cl}px): not a widescreen capture"

        def region(x0, x1):
            values = [luma(pixels, channels, width, x, y) for y in range(0, height, 6) for x in range(x0, x1, 6)]
            return statistics.mean(values), statistics.pstdev(values)

        centre = region(cl + 2, width - cl - 2)[0]
        for mean, spread in (region(2, cl - 2), region(width - cl + 2, width - 2)):
            popping += spread < 12 and abs(mean - centre) > 40
    ok = popping <= 10
    return ok, f"flat_margins_off_the_picture={popping} over {len(paths)} frames (limit 10; the 4:3-only tunnel had 32 of 60)"


TV_GROW = 27  # the frame's straight edges are 2 x 27 canvas units longer than the retail frame's 575 (Golden's 16:9 frame: 2830 of 3840 pixels)


def tv_warp_x(x):
    """src/render/p4gl_im2d.c tv_warp_x: the retail frame (canvas x 32..607) grows by TV_GROW per side; its 40 end units move unscaled."""
    if x <= 72:
        return x - TV_GROW
    if x >= 567:
        return x + TV_GROW
    return x - TV_GROW + 2 * TV_GROW * (x - 72) / (567 - 72)


def party_x(x):
    """src/render/p4gl_im2d.c party_x: the party portraits are drawn 1.3 times as large, the right end of the circle the COMMAND lettering spins
    on (retail x 589) 4 canvas units from the right edge."""
    return 636 + 1.3 * (x - 589)


def battle_frame_span(width, height):
    """Where the battle TV frame's dark border (retail 4:3 canvas x 40..599, grown as above) and the party portraits' left edge (the retail
    circle at x 497.5 after party_x, hung from the right edge) are in a `width` x `height` window, in pixels: the frame is Golden's width (629
    canvas units), centred, but moves left (src/render/p4gl_im2d.c TV layout) as far as Persona 4 Golden moves it at 16:9 (10.5 % to 84.2 % of the
    width: 22.6 canvas units, none at 21:9 and wider) or as the portraits need to stay 8 canvas units outside it."""
    unit = height * 4 / 3 / 640
    ratio = width / (height * 4 / 3)
    cl = (width - height * 4 / 3) / 2
    left, right = cl + tv_warp_x(40) * unit, cl + tv_warp_x(599) * unit
    portrait = width - (640 - party_x(497.5)) * unit
    wide = (ratio - 1) * 3 if ratio <= 4 / 3 else 1 - (ratio - 4 / 3) / (1.75 - 4 / 3)
    shift = min(0.0, portrait - 8 * unit - (cl + tv_warp_x(607) * unit), -22.6 * unit * max(0.0, wide))
    return left + shift, right + shift, portrait, unit


def dark_columns(pixels, channels, width, height, y0, y1, limit=12, share=0.4):
    """The runs of columns whose rows y0..y1 are mostly near-black (the TV frame's border runs down both sides)."""
    rows = range(int(height * y0), int(height * y1), 3)
    runs, start = [], None
    for x in range(width + 1):
        dark = x < width and sum(luma(pixels, channels, width, x, y) < limit for y in rows) >= share * len(rows)
        if dark and start is None:
            start = x
        elif not dark and start is not None:
            runs.append((start, x - 1))
            start = None
    return runs


def battle_frame(paths):
    """The battle command menu's TV frame is one frame in the picture, not stretched over the target: its dark side borders stand where
    battle_frame_span() puts them (at 16:9 where Golden puts it, 21:9 and wider centred), the right border keeps clear of
    the party portraits hanging from the right edge, and no dark border runs down the right margin. The frame is Golden's width:
    629 canvas units (73.7 % of a 16:9 picture) between its outer edges."""
    report = []
    for path in paths:
        width, height, channels, pixels = read_png(path)
        cl = margin(width, height)
        if cl < 40:
            return False, f"no side margin ({cl}px): not a widescreen capture"
        left, right, portrait, unit = battle_frame_span(width, height)
        tolerance = 12 * unit
        runs = [run for run in dark_columns(pixels, channels, width, height, .25, .65) if run[1] - run[0] >= 4 * unit]
        got_left = any(abs(a - left) <= tolerance for a, _ in runs)
        got_right = any(abs(b - right) <= tolerance for _, b in runs)
        beyond = [run for run in runs if run[1] > right + tolerance]
        clear = not got_right or right < portrait - 4 * unit
        ok = got_left and got_right and not beyond and clear
        report.append((ok, f"left={left:.0f}{'' if got_left else '(missing)'} right={right:.0f}{'' if got_right else '(missing)'} portraits={portrait:.0f}"
                           f" beyond={[(a, b) for a, b in beyond]}"))
    return all(ok for ok, _ in report), "; ".join(detail for _, detail in report) + " (the stretched frame ran down the right margin and into the portraits)"


def calendar(paths):
    """The date-change calendar's weekday row runs on into the side margins (cut at the 4:3 canvas before)."""
    total = 0
    for path in paths:
        width, height, channels, pixels = read_png(path)
        cl = margin(width, height)
        if cl < 40:
            return False, f"no side margin ({cl}px): not a widescreen capture"
        for x0, x1 in ((2, cl - 2), (width - cl + 2, width - 2)):
            for y in range(int(height * .5), int(height * .85), 2):
                for x in range(x0, x1, 2):
                    total += luma(pixels, channels, width, x, y) > 30
    ok = total >= 800
    return ok, f"margin_row_pixels={total} over {len(paths)} frames (need >=800; the 4:3-only calendar had 47)"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("surface", choices=("forecast", "card-screen", "tv-tunnel", "battle-frame", "calendar"))
    parser.add_argument("images", nargs="+")
    args = parser.parse_args()
    if args.surface == "forecast":
        ok, detail = forecast(args.images[0])
    elif args.surface == "card-screen":
        ok, detail = card_screen(args.images)
    elif args.surface == "tv-tunnel":
        ok, detail = tunnel(args.images)
    elif args.surface == "battle-frame":
        ok, detail = battle_frame(args.images)
    else:
        ok, detail = calendar(args.images)
    print(f"effect_edges: {args.surface}: {detail}: {'PASS' if ok else 'FAIL'}")
    return int(not ok)


if __name__ == "__main__":
    raise SystemExit(main())
