#!/usr/bin/env python3
"""Event-camera field of view in the wide picture (video.cutscene_fov, src/render/p4gl_camera.c p4gl_scene_fov).

Reads the "p4gl: event camera fov A -> B (aspect X)" lines a run prints with P4PC_SCENE_FOV_LOG=1 and checks each against
the rule: PCSX2's widescreen patch divides the FOV by 1.2578125 at 16:9; at another aspect the width that patch shows is
kept (tan(B/2) = tan(A/2 / 1.2578125) * (16/9) / X), and a scene is never made wider than its own FOV. `wide` (the mode
that leaves event cameras alone) must print B == A."""
import argparse
import math
import re
import sys

LINE = re.compile(r"p4gl: event camera fov (-?[0-9.]+) -> (-?[0-9.]+) \(aspect ([0-9.]+)\)")
DIVISOR = 1.2578125


def expected(fov, aspect, mode):
    if mode == "wide" or aspect <= 1.0001 or fov <= 0 or fov >= 170:
        return fov
    half = math.radians(fov) / 2
    if abs(aspect - 16 / 9) < 1e-3:
        return fov / DIVISOR
    patched = math.tan(half / DIVISOR) * (16 / 9) / aspect
    if patched >= math.tan(half):
        return fov
    return math.degrees(math.atan(patched)) * 2


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("log")
    ap.add_argument("--mode", choices=("matched", "wide"), default="matched")
    ap.add_argument("--aspect", type=float, required=True, help="expected aspect of the run (16:9 = 1.7778)")
    ap.add_argument("--min-lines", type=int, default=1)
    args = ap.parse_args()
    rows = []
    for line in open(args.log, errors="replace"):
        m = LINE.search(line)
        if m:
            rows.append(tuple(float(x) for x in m.groups()))
    if len(rows) < args.min_lines:
        print(f"scene_fov_check: {len(rows)} event-camera lines, wanted at least {args.min_lines}: the run never reached an event scene")
        return 1
    bad = 0
    zoomed = 0
    for fov, out, aspect in rows:
        if abs(aspect - args.aspect) > 0.01:
            print(f"scene_fov_check: aspect {aspect} is not the expected {args.aspect}")
            bad += 1
            continue
        want = expected(fov, aspect, args.mode)
        if abs(out - want) > 2e-3 + 1e-4 * fov:
            print(f"scene_fov_check: fov {fov} -> {out}, expected {want:.4f} ({args.mode})")
            bad += 1
        if out < fov - 1e-3:
            zoomed += 1
    if args.mode == "matched" and zoomed == 0:
        print("scene_fov_check: no event camera was narrowed: the matched mode is not active")
        bad += 1
    if args.mode == "wide" and zoomed:
        print("scene_fov_check: event cameras were narrowed in wide mode")
        bad += 1
    print(f"scene_fov_check: {len(rows)} event-camera changes, {zoomed} narrowed, {args.mode}: {'FAIL' if bad else 'ok'}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
