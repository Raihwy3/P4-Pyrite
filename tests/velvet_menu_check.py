#!/usr/bin/env python3
"""Judge the Velvet Room's command menu ("What will you do?": View Compendium, Register Persona, Talk, Done).

Its highlighted row ends in a bright yellow-green flourish. A translucent untextured panel that wrote Z once (the alpha-test regression of the Compendium's
description page) dropped it and the flourishes of the other rows: the row simply ended. The check counts the flourish's yellow-green pixels at the right
end of the highlighted row (the frame has about 1,060; without the flourish it has none).

    velvet_menu_check.py FRAME.png
"""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from png_diff import read_png
from scale_diff import box_pixel


def flourish(path):
    width, height, channels, pixels = read_png(path)
    count = 0
    for y in range(90, 120):
        for x in range(258, 300):
            if (width, height) == (640, 448):
                p = (y * width + x) * channels
                r, g, b = pixels[p:p + 3]
            else:
                r, g, b = box_pixel(pixels, width, height, channels, x, y, 640, 448)
            if g > 170 and r > 120 and b < 120:
                count += 1
    return count


def main():
    count = flourish(sys.argv[1])
    ok = count >= 400
    print(f"velvet_menu: highlighted row's flourish {count} yellow-green pixels (want >= 400): {'PASS' if ok else 'FAIL'}")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
