#!/usr/bin/env python3
"""Field rain columns against the view they are drawn into (widescreen audit: the rain task sizes its columns once, from the camera view
window it reads between camera updates, which is the retail 4:3 window).

Reads a PS2 RAM image (P4PC_DUMP_RAM_AT) of a rainy field or event scene, finds the rain tasks (their work block is 0x78 bytes: state, pause,
three handles, acceleration, distance, speed, spacing, ..., column count, column timers, ..., window handle, origin, span, drops, a spare word) and
checks, for the aspect the run used, that each layer has the columns the wide view needs and that the retail columns are the retail count:

    retail columns = ceil(2 * originX / spacing) + 1   (originX = viewWindow.x * distance, kept by the task),
    wide columns   = ceil(2 * originX * scale / spacing) + 1, scale = aspect / (4/3),

the spare word holding the retail count whenever columns were added, 0 otherwise (the retail value). A 4:3 run must show the retail columns and a zero
spare word, so the check also proves nothing changes at the retail aspect.
"""
import math
import re
import struct
import sys

BASE = 0x00100000
END = 0x02000000
WORK_SIZE = 0x78


def f32(value):
    return struct.unpack("<f", struct.pack("<f", value))[0]


def read_u32(image, address):
    return struct.unpack_from("<I", image, address - BASE)[0]


def read_s32(image, address):
    return struct.unpack_from("<i", image, address - BASE)[0]


def read_f32(image, address):
    return struct.unpack_from("<f", image, address - BASE)[0]


def rain_works(image):
    """Every rain task work block of the image: dicts of its fields."""
    found = []
    for match in re.finditer(b"rain\x00", image):
        node = match.start() + BASE
        if node + 0x40 > END:
            continue
        work = read_u32(image, node + 0x38)
        if not (BASE <= work < END - WORK_SIZE and work % 4 == 0):
            continue
        state, paused = read_s32(image, work), read_s32(image, work + 4)
        columns, drops = read_s32(image, work + 52), read_s32(image, work + 64)
        if state not in (0, 1) or paused not in (0, 1) or not 0 < columns < 256 or drops != columns * 8:
            continue
        found.append({
            "distance": read_f32(image, work + 24), "spacing": read_f32(image, work + 32), "columns": columns,
            "originX": read_f32(image, work + 72), "spare": read_s32(image, work + 96),
        })
    return found


def columns_for(origin_x, spacing, scale):
    """The task's own formula in single precision: span / spacing, rounded up, plus one."""
    needed = f32(f32(2.0 * f32(origin_x * scale)) / spacing)
    count = int(needed)
    if not needed <= count:
        count += 1
    return count + 1


def check(image, aspect_scale):
    """(ok, text) for a RAM image of a run whose camera is widened by aspect_scale (1.0 at 4:3)."""
    works = rain_works(image)
    if not works:
        return False, "no rain task in the image"
    problems = []
    for index, work in enumerate(works):
        retail = columns_for(work["originX"], work["spacing"], 1.0)
        # the scale is a float computed by the port: accept the columns its rounding band allows
        low = columns_for(work["originX"], work["spacing"], aspect_scale * 0.999)
        high = columns_for(work["originX"], work["spacing"], aspect_scale * 1.001)
        wide = work["columns"]
        if aspect_scale <= 1.0:
            if wide != retail or work["spare"] != 0:
                problems.append(f"layer {index}: {wide} columns, spare word {work['spare']} at the retail aspect (want {retail}, 0)")
        else:
            if not low <= wide <= high:
                problems.append(f"layer {index}: {wide} columns for scale {aspect_scale:.4f} (want {low}..{high}, retail {retail})")
            if wide > retail and work["spare"] != retail:
                problems.append(f"layer {index}: spare word {work['spare']} is not the retail column count {retail}")
            if wide == retail and work["spare"] != 0:
                problems.append(f"layer {index}: spare word {work['spare']} with no added columns")
    summary = ", ".join(f"{w['columns']}c/{w['spacing']:g}" for w in works)
    if problems:
        return False, "; ".join(problems) + " [" + summary + "]"
    return True, f"{len(works)} rain layers, columns {summary} at scale {aspect_scale:.4f}"


def main(argv):
    if len(argv) != 3:
        print("usage: rain_columns.py 4:3|16:9|21:9|32:9 <ram image>", file=sys.stderr)
        return 2
    width, height = (float(part) for part in argv[1].split(":"))
    scale = (width / height) / (4.0 / 3.0)
    with open(argv[2], "rb") as handle:
        image = handle.read()
    ok, text = check(image, max(scale, 1.0))
    print(("rain_columns: PASS " if ok else "rain_columns: FAIL ") + text)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
