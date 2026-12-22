"""Bake the project's Latin glyphs to the two native bottom LCD sizes."""
import json
from pathlib import Path


def camp_atlas(rows):
    """Typeset three sizes of outlined lettering in a single 256² coverage map.

    Values below 128 encode white outline coverage. Higher values encode
    charcoal ink over white. The LCD and GPU use the same coverage values.
    """
    from math import floor, hypot
    words = ["Skill", "Item", "Equip", "Persona", "Status", "S.Link", "System", "Quest"]
    hints = ["Use a skill", "Use an item", "Change gear", "View Personas",
             "Party status", "Social Links", "Game settings", "Check quests"]
    # Extra pages stay on the CPU for the touch screen.
    field = ["Menu", "Forecast", "Config", "Close"]
    battle = ["Analysis","Tactics","Guard","Attack","Skill","Persona","Item","Escape"]
    lists = ["Previous","Next","Confirm","Back"]
    atlas = bytearray(256 * (256 + 256))
    rects = []
    for line, (height, border, weight, text) in enumerate((
        (16, 1.2, 0.08, words), (27, 1.85, 0.4, words), (15, 1.0, 0.0, hints),
        (20, 1.5, 0.16, words), (30, 2, 0.35, field),
        (19, 1.5, 0.2, battle), (20, 1.5, 0.2, lists)
    )):
        for id, word in enumerate(text):
            src = [[] for _ in range(32)]
            for c in word:
                _, left, right, bitmap = rows[ord(c) - 32]
                for y, row in enumerate(src):
                    if bitmap:
                        row.extend(int(v, 16) for v in bitmap[y][left:right+1])
                        row.extend([0] * (1 if line == 2 else 2))
                    else:
                        row.extend([0] * 10)
            scale = (height - 2*border) / 24
            width = min(126, round(len(src[0]) * scale * (0.94 if line == 2 else 1.0) + 2*border))
            sx = len(src[0]) / (width - 2*border)
            mask = [[0.0]*width for _ in range(height)]
            for y in range(height):
                for x in range(width):
                    for dy in (0.125, 0.375, 0.625, 0.875):
                        v = int((y+dy-border) / scale + 4)
                        if v < 0 or v >= 32:
                            continue
                        for dx in (0.125, 0.375, 0.625, 0.875):
                            u = floor((x+dx-border)*sx)
                            if 0 <= u < len(src[v]):
                                mask[y][x] += (src[v][u] / 15) ** 1.55 / 16

            def dilate(src, radius):
                offsets = [(dx,dy,max(0,1+radius-hypot(dx,dy))) for dx in range(-2,3) for dy in range(-2,3)
                           if hypot(dx,dy) < 1+radius]
                return [[min(1.0, max(src[y+dy][x+dx]*k for dx,dy,k in offsets
                                      if 0 <= x+dx < width and 0 <= y+dy < height))
                         for x in range(width)] for y in range(height)]
            ink = dilate(mask, weight)
            edge = dilate(ink, border)
            x0 = (id%2)*128 + 1
            if line < 3:
                y0 = (id//2)*64 + (1,19,48)[line]
            else:
                y0 = (0,80,140,216)[line-3] + (id//2)*height
            rects.append("{%d,%d,%d,%d}" % (x0,y0,width,height))
            for y in range(height):
                for x in range(width):
                    a, b = ink[y][x], edge[y][x]
                    atlas[((256 if line >= 3 else 0)+y0+y)*256+x0+x] = round(128 + 127*a if a > 0.04 or b >= 1 else 127*b)
    return ["static const uint8_t camp_rects[][4] = {" + ",".join(rects) + "};",
            "static const uint8_t camp_coverage[] = {" + ",".join(map(str,atlas)) + "};"]


def field_atlas():
    """The prefiltered SVG keeps normal builds independent of host fonts."""
    import zlib
    atlas = bytearray(zlib.decompress(Path(__file__).with_name("field_hud.rgba.z").read_bytes()))
    if len(atlas) != 256*128*4:
        raise ValueError("Invalid HUD atlas size")
    # Keep these IDs aligned with hud_word() and title_star().
    rects = [(1+i*11, 37, 10, 8) for i in range(11)]  # MM/DD
    rects += [(123+i*19, 37, 18, 8) for i in range(7)]  # weekdays
    rects += [  # period labels, date bar, title star and glow
        (1, 1, 86, 17), (89, 1, 55, 17), (146, 1, 67, 17),
        (1, 19, 66, 17), (69, 19, 78, 17), (149, 19, 53, 17), (1, 50, 54, 17),
        (60, 50, 89, 8), (126, 62, 64, 64), (191, 62, 64, 64),
    ]
    # Star and glow masks share unused space on the HUD sheet.
    from math import exp
    for j in range(64):
        for i in range(64):
            x, y = abs(i-31.5), abs(j-31.5)
            a = max(0, min(1, (31 - x - y - x*y*.63) / (1 + .48*(x+y)) + .5))
            glow = exp(-.009*(x*x+y*y)) + .45*exp(-.025*x*x-.003*y*y)
            glow += .4*exp(-.004*x*x-.025*y*y) * (1 if j%5==1 else .25)
            for n, coverage in ((26, a), (27, min(1, glow))):
                offset = 4*((rects[n][1]+j)*256+rects[n][0]+i)
                atlas[offset:offset+4] = bytes((255, 255, 255, round(coverage*255)))
    for n, (x, y, w, h) in enumerate(rects):
        if x+w > 256 or y+h > 128:
            raise ValueError(f"HUD sprite {n} outside atlas")
        for k, (u, v, a, b) in enumerate(rects[:n]):
            if x < u+a and u < x+w and y < v+b and v < y+h:
                raise ValueError(f"HUD sprites {k} and {n} overlap")
    return ["static const uint8_t hud_rects[][4] = {" +
            ",".join("{%d,%d,%d,%d}" % r for r in rects) + "};",
            "static const uint8_t hud_rgba[] = {" + ",".join(map(str,atlas)) + "};"]


def build_font(output):
    rows = json.loads(Path(__file__).with_name("p4pyrite_font.json").read_text())
    # Align descenders (g, j, p, q, y) to the shared x-height and baseline.
    for ch, dy in (("g", 3), ("j", 2), ("p", 3), ("q", 3), ("y", 3)):
        idx = ord(ch) - 32
        bmp = rows[idx][3]
        blank = "0" * len(bmp[0])
        rows[idx][3] = [blank] * dy + bmp[:-dy]
    lines = ["/* Generated from p4pyrite_font.json by touch_font.py */"]
    # Box filter in source pixel space. Trim empty side bearings for menus.
    alpha = [0, 5, 11, 14, 19, 24, 31, 37, 58, 50, 54, 72, 94, 102, 112, 128]
    for size in (18, 24):
        pixels, glyphs = [], []
        for index, _, _, bitmap in rows:
            if not index:
                glyphs.append((0, 0))
                continue
            xs = [x for row in bitmap for x, v in enumerate(row) if v != '0']
            left = min(xs, default=0)
            width = max(xs, default=0) + 1 - left
            advance = max(1, round(width * size / 32))
            glyphs.append((len(pixels), advance))
            for y in range(size):
                for x in range(advance):
                    total = 0
                    for j in range(y*32//size, ((y+1)*32-1)//size+1):
                        dy = min((y+1)*32, (j+1)*size) - max(y*32, j*size)
                        for i in range(x*width//advance, ((x+1)*width-1)//advance+1):
                            dx = min((x+1)*width, (i+1)*advance) - max(x*width, i*advance)
                            total += dx * dy * alpha[int(bitmap[j][left+i], 16)]
                    pixels.append(min(255, round(total * 2 / (width * 32))))
        lines += [f"static const Glyph glyphs{size}[] = {{" +
                  ",".join("{%d,%d}" % g for g in glyphs) + "};",
                  f"static const uint8_t pixels{size}[] = {{" +
                  ",".join(map(str, pixels)) + "};"]
    lines.extend(camp_atlas(rows))
    lines.extend(field_atlas())
    import zlib
    display = json.loads(Path(__file__).with_name("lcd_type.json").read_text())
    ink = zlib.decompress(bytes.fromhex(display["coverage"]))
    assert all(o+w*h <= len(ink) <= 65535 for o,w,h in display["rects"])
    lines += ["static const uint16_t lcd_rects[][3] = {" +
              ",".join("{%d,%d,%d}" % tuple(r) for r in display["rects"]) + "};",
              "static const uint8_t lcd_coverage[] = {" + ",".join(map(str, ink)) + "};"]
    data = "\n".join(lines) + "\n"
    if not output.exists() or output.read_text() != data:
        output.write_text(data)


if __name__ == "__main__":
    import sys
    build_font(Path(sys.argv[1]))
