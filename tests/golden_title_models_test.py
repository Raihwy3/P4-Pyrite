#!/usr/bin/env python3
"""docs/golden_mode/specs/re/title-models-golden-vs-ps2.md and golden-title-models-ps2-map.json: the eight title models, PS2 tc0N.RMD against Golden fc00N_title01.AMD.

Always: the committed numbers and verdicts. With the Golden install (P4PC_GOLDEN_DIR, default the Steam path): re-reads title/title.bin of data_e.cpk and re-measures
bones, the single 20-frame motion and the helper ids of the eight AMDs with the GMO walker below."""
import json
import os
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
sys.path.insert(0, str(Path(__file__).resolve().parent))
RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-title-models-ps2-map.json'
DOC = RE_DIR / 'title-models-golden-vs-ps2.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))


def amd_members(d):
    """CHNK archive: count, then name[16], u32 type, u32 length, payload."""
    n, o, out = struct.unpack_from('<I', d, 4)[0], 8, []
    for _ in range(n):
        name = d[o:o + 16].split(b'\0')[0].decode()
        _, ln = struct.unpack_from('<II', d, o + 16)
        out.append((name, d[o + 24:o + 24 + ln]))
        o += 24 + ln
    return out


def gmo_walk(g, o, end, depth=0):
    """blocks (type, name, args offset, data offset, children offset, size) and commands (type, offset, size) of a GMO range."""
    while o + 8 <= end:
        t, h = struct.unpack_from('<HH', g, o)
        s, c, a = struct.unpack_from('<III', g, o + 4)
        if h == 0 and t & 0x8000:
            yield (depth, 'cmd', t, o, s, None, 0, 0, 0)
            o += s
            continue
        if s < 16:
            return
        name = g[o + 16:o + h].split(b'\0')[0].decode('latin1')
        yield (depth, 'blk', t, o, s, name, h, a, c)
        yield from gmo_walk(g, o + c, o + s, depth + 1)
        o += s


def measure(amd):
    gm = dict(amd_members(amd))['MODEL_DATA']
    root = struct.unpack_from('<I', gm, 20)[0]
    bones = keys = curves = 0
    loop = fps = None
    times = set()
    helpers = []
    for dep, kind, t, o, s, name, h, a, c in gmo_walk(gm, 16, 16 + root):
        if kind == 'blk' and t == 4:
            bones += 1
        elif kind == 'cmd' and t == 0x80B1:
            loop = struct.unpack_from('<2f', gm, o + 8)
        elif kind == 'cmd' and t == 0x80B2:
            fps = struct.unpack_from('<f', gm, o + 8)[0]
        elif kind == 'blk' and t == 0xC:
            fmt, dim, n, _ = struct.unpack_from('<4I', gm, o + h)
            curves += 1
            keys += n
            if fmt & 0x80:
                row = 2 * (1 + dim)
                for i in range(n):
                    tm = struct.unpack_from('<e', gm, o + a + i * row)[0]
                    times.add(round(tm, 3))
    p = 0
    while True:
        p = gm.find(b'per3Helper', p)
        if p < 0:
            break
        helpers.append(struct.unpack_from('<i', gm, p + 12)[0])
        p += 1
    return dict(bones=bones, keys=keys, curves=curves, loop=loop, fps=fps, times=sorted(times), helper_ids=helpers)


class CommittedNumbers(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.map = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')
        cls.models = cls.map['models']

    def test_eight_models(self):
        self.assertEqual([m['slot'] for m in self.models], list(range(1, 9)))
        for m in self.models:
            self.assertEqual(len(m['ps2']['animations']), 3)
            self.assertEqual(m['ps2']['animations'][2]['seconds'], 0.667)
            self.assertEqual(m['golden']['motion_loop_frames'], [0.0, 20.0])
            self.assertEqual(m['golden']['fps'], 30.0)
            self.assertEqual(m['golden']['motions'], 1)

    def test_identity_bone_counts(self):
        counts = [(m['ps2']['hanim_nodes'], m['golden']['bones']) for m in self.models]
        self.assertEqual([c for c in counts[:7] if c[0] == c[1]], counts[:7])
        self.assertEqual(counts[7], (66, 56))

    def test_clip_is_animation_two(self):
        ids01 = {a['seconds'] for m in self.models for a in m['ps2']['animations'][:2]}
        self.assertNotIn(0.667, ids01)
        self.assertEqual({round(20 / 30, 3)}, {m['ps2']['animations'][2]['seconds'] for m in self.models})

    def test_node_100(self):
        for m in self.models[:7]:
            self.assertEqual(m['ps2']['helper_100'][0]['helper_id'], 100)
            self.assertEqual(m['ps2']['helper_100'][0]['hanim_node_id'], 5001)
        self.assertEqual(self.models[7]['ps2']['helper_100'], [])
        for m in self.models:
            self.assertNotIn(100, [h['helper_id'] for h in m['golden']['helpers']])

    def test_doc(self):
        for token in ('PS2 animation **id 2**', '0.667', 'node 100', 'Teddie', 'not found'):
            self.assertIn(token, self.doc)


@unittest.skipUnless((STEAM / 'data_e.cpk').is_file(), 'Golden install not present')
class InstalledAmds(unittest.TestCase):
    def test_remeasure(self):
        import formats
        sys.path.insert(0, str(Path(__file__).resolve().parent))
        import golden_field_convert as cv
        m = json.loads(MAP.read_text(encoding='utf-8'))['models']
        with open(STEAM / 'data_e.cpk', 'rb') as f:
            r = formats.file_reader(f)
            ents = {p.lower(): (off, st, ex) for p, off, st, ex in formats.cpk_entries(r)}
            off, st, ex = ents['title/title.bin']
            blob = r(off, st)
            if st != ex:
                blob = formats.crilayla(blob)
            members = cv.kind1_members(blob)
        for rec in m:
            got = measure(members[rec['golden']['member']])
            self.assertEqual(got['bones'], rec['golden']['bones'])
            self.assertEqual(got['keys'], rec['golden']['keys'])
            self.assertEqual(got['loop'], tuple(rec['golden']['motion_loop_frames']))
            self.assertEqual(got['fps'], 30.0)
            self.assertEqual(len(got['times']), 21)
            self.assertNotIn(100, got['helper_ids'])


if __name__ == '__main__':
    unittest.main()
