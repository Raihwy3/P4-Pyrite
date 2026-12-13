#!/usr/bin/env python3
"""The bust-up converter of the port (golden_bustup.c) against the reference of the specification (tests/golden_bustup.py) on a synthetic Golden portrait:
the same bytes (palette, CLUT order, indices, TMX header, PAK v1 container), the refusal of a body that is not 1024 x 1024 RGBA32, and the transform table."""
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import golden_bustup as B  # noqa: E402


def run(command, *args):
    return subprocess.run(command + [str(a) for a in args], capture_output=True, text=True, timeout=120)


def pak_v2(members):
    out = struct.pack('<I', len(members))
    for name, payload in members:
        out += name.encode('ascii').ljust(32, b'\0') + struct.pack('<I', len(payload)) + payload
    return out


def synthetic_body():
    """1024 x 1024: a shaded figure (body ellipse, head disc, an arm bar) with a soft alpha edge, GS alpha 0x80 = opaque."""
    px = bytearray(4 * 1024 * 1024)
    for y in range(1024):
        for x in range(1024):
            d = ((x - 500) / 300.0) ** 2 + ((y - 700) / 320.0) ** 2
            head = ((x - 500) / 110.0) ** 2 + ((y - 260) / 130.0) ** 2
            arm = 1.0 if 640 <= x <= 860 and 480 <= y <= 540 else 2.0
            inside = min(d, head, arm)
            if inside <= 1.0:
                edge = 1.0 if inside < 0.9 else (1.0 - inside) / 0.1
                shade = int(60 + 150 * (1 - min(d, 1.0)) * 0.5 + (x * 7 + y * 3) % 40)
                o = 4 * (y * 1024 + x)
                px[o:o + 4] = bytes((min(255, shade), min(255, 40 + (x // 8) % 120), min(255, 200 - y // 8), int(round(128 * edge))))
    return bytes(px)


def main():
    command = sys.argv[1:]
    done = run(command)
    assert done.returncode == 0 and 'golden_bustup_native: ok' in done.stdout, done.stdout + done.stderr
    body = synthetic_body()
    with tempfile.TemporaryDirectory(prefix='golden-bustup-') as directory:
        root = Path(directory)
        src = root / 'b33_1_0.bin'
        src.write_bytes(pak_v2([('b33_1_0.tmx', B.build_tmx_rgba32(1024, 1024, body)),
                                ('m33_1_0.tmx', B.build_tmx_rgba32(1024, 256, bytes(4 * 1024 * 256)))]))
        done = run(command, src, 'unused', 33, '33_1_0')
        assert done.returncode == 0, done.stdout + done.stderr
        got = bytes.fromhex(done.stdout.split()[0])
        assert len(got) == 166784, len(got)                          # two members: the size of the 838 PS2 files with a blink strip
        rgba = [tuple(body[4 * i:4 * i + 4]) for i in range(1024 * 1024)]
        s, tx, ty = 0.4, 57, -41                                      # the row of character 33
        want = B.ps2_bin('33_1_0', B.golden_body_to_ps2(rgba, s, tx, ty))
        assert got[:len(want) - 256] == want[:-256], 'the C converter differs from the reference at byte %d' % next(i for i in range(len(want)) if got[i] != want[i])
        members = B.pak_v1(got)
        assert [(n, o, sz) for n, o, sz in members] == [('b33_1_0.tmx', 256, 132160), ('m33_1_0.tmx', 256 + 132160 + 256, 33856)], members
        t = B.parse_tmx(got[256:256 + 132160])
        assert (t['palette_count'], t['w'], t['h'], t['pixel']) == (1, 512, 256, 0x13)
        # the strip of this portrait is fully transparent: a transparent 512 x 64 strip (blink overlay of docs/golden_mode/specs/re/bustup-strip-golden-vs-ps2.md)
        m_off = 256 + 132160 + 256
        st = got[m_off:m_off + 33856]
        assert st[8:12] == b'TMX0' and struct.unpack_from('<HH', st, 0x12) == (512, 64) and not any(st[0x40 + 1024:]), 'the transparent strip has index 0 everywhere'
        # a strip with a patch: Golden strip row r, column c lands at PS2 row 62 + y with r = (62 + y - ty) / s - 200 and X = tx + c * s
        strip = bytearray(4 * 1024 * 256)
        for r in range(100, 116):
            for c in range(400, 600):
                strip[4 * (r * 1024 + c):4 * (r * 1024 + c) + 4] = bytes((200, 30, 30, 128))
        src2 = root / 'b33_1_0_strip.bin'
        src2.write_bytes(pak_v2([('b33_1_0.tmx', B.build_tmx_rgba32(1024, 1024, body)), ('m33_1_0.tmx', B.build_tmx_rgba32(1024, 256, bytes(strip)))]))
        done = run(command, src2, 'unused', 33, '33_1_0')
        assert done.returncode == 0, done.stdout + done.stderr
        got2 = bytes.fromhex(done.stdout.split()[0])
        assert len(got2) == 166784 and got2[:m_off] == got[:m_off]
        st2 = got2[m_off:m_off + 33856]
        indices = st2[0x40 + 1024:]
        assert indices[20 * 512 + 257] != 0 and indices[2 * 512 + 257] == 0 and indices[20 * 512 + 100] == 0, 'the patch is at the predicted place'
        # a body that is not 1024 x 1024 RGBA32 is not converted (the caller keeps its shell)
        eight = root / 'eight.bin'
        eight.write_bytes(pak_v2([('b14_6_0.tmx', B.build_tmx_rgba32(512, 512, bytes(4 * 512 * 512)))]))
        done = run(command, eight, root / 'x.bin', 14, '14_6_0')
        assert done.returncode == 3, (done.returncode, done.stdout, done.stderr)
        # a truncated file is refused with a reason
        (root / 'cut.bin').write_bytes(src.read_bytes()[:1000])
        done = run(command, root / 'cut.bin', root / 'y.bin', 33, '33_1_0')
        assert done.returncode == 2 and 'span' in done.stderr, (done.returncode, done.stderr)
    print('golden_bustup_native: passed')


if __name__ == '__main__':
    main()
