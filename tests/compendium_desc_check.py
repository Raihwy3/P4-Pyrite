#!/usr/bin/env python3
"""Judge the Compendium's description page (L1 on a Persona: its name plate, the dark text box with the description, and the Persona's 3D model).

Public issue 20 follow-up: the page came out empty (the brown panel over the whole page wrote Z, so the box, the text and the model drawn after it all failed
the depth test). The check counts what the retail frame has and the empty page does not: description text (light glyph pixels in the box), the dark box over the
panel (not the page's yellow showing through), and the blue Persona model (Pixie's suit).

    compendium_desc_check.py FRAME.png [--model-right]

--model-right also requires the model to stand right of the text box (retail x about 465 of 640; the view offset the model table gives through RwCameraSetViewOffset).
Limits measured on the retail frame (PCSX2) of the same page and the port: retail text 3545 glyph pixels, box luminance 56, model 2862 blue pixels at x 465;
the empty page measures 0, 62 (the panel alone), 0.
"""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from png_diff import read_png
from scale_diff import box_pixel


def measure(path):
    width, height, channels, pixels = read_png(path)

    def rgb(x, y):
        if (width, height) == (640, 448):
            p = (y * width + x) * channels
            return pixels[p], pixels[p + 1], pixels[p + 2]
        return box_pixel(pixels, width, height, channels, x, y, 640, 448)

    glyphs = 0
    for y in range(130, 345):
        for x in range(40, 325):
            r, g, b = rgb(x, y)
            if 0.2126 * r + 0.7152 * g + 0.0722 * b > 215:
                glyphs += 1
    box = 0.0
    count = 0
    for y in range(200, 330, 2):
        for x in range(60, 300, 2):
            r, g, b = rgb(x, y)
            box += 0.2126 * r + 0.7152 * g + 0.0722 * b
            count += 1
    blue = 0
    blue_x = 0
    for y in range(70, 400):
        for x in range(60, 640):
            r, g, b = rgb(x, y)
            if b > r + 30 and b > 70:
                blue += 1
                blue_x += x
    return glyphs, box / count, blue, (blue_x / blue if blue else -1.0)


def main():
    glyphs, box, blue, blue_x = measure(sys.argv[1])
    want_right = "--model-right" in sys.argv[2:]
    problems = []
    if glyphs < 1500:
        problems.append(f"description text {glyphs} glyph pixels (want >= 1500)")
    if box > 90.0:
        problems.append(f"text box luminance {box:.1f} (want <= 90: the dark box over the panel)")
    if blue < 800:
        problems.append(f"Persona model {blue} blue pixels (want >= 800)")
    if want_right and not 420.0 <= blue_x <= 580.0:
        problems.append(f"Persona model centre x {blue_x:.0f} (want 420..580, right of the text box)")
    print(f"compendium_desc: text {glyphs}, box {box:.1f}, model {blue} at x {blue_x:.0f}: {'FAIL ' + '; '.join(problems) if problems else 'PASS'}")
    return 1 if problems else 0


if __name__ == "__main__":
    raise SystemExit(main())
