#!/usr/bin/env python3
"""docs/golden_mode/specs/re/first-days-calendar-golden.md and golden-first-days-calendar-map.json: the events and field jumps of the April day slots (the first days of stage A).

Always: the slot decoder on a synthetic scheduler, the committed map and the document.  With P4PC_GOLDEN_DIR (the Steam install) scheduler_04.bf is decoded and compared with the map."""
import json
import os
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(ROOT / 'tools' / 'golden_mode'))
import golden_bf_proc_index as P  # noqa: E402
import golden_first_days_calendar as C  # noqa: E402

RE_DIR = ROOT / 'docs' / 'golden_mode' / 'specs' / 're'
MAP = RE_DIR / 'golden-first-days-calendar-map.json'
DOC = RE_DIR / 'first-days-calendar-golden.md'
STEAM = Path(os.environ.get('P4PC_GOLDEN_DIR', 'C:/Program Files (x86)/Steam/steamapps/common/Persona 4 Golden'))


def synthetic():
    d = bytearray(P.build_bf(['other', 'sdl04_11_PM_B', 'sdl04_11_PM_D'], code_words=40))
    w, n, o = P.sections(bytes(d))[2]
    words = [(C.OP_PUSHIS, 0), (C.OP_PUSHIS, 1), (C.OP_PUSHIS, 104), (C.OP_COMM, 50),
             (C.OP_PUSHIS, 0), (C.OP_PUSHIS, 8), (C.OP_PUSHIS, 2), (C.OP_PUSHIS, 8), (C.OP_COMM, 48), (9, 0),
             (C.OP_PUSHIS, 0), (C.OP_PUSHIS, 0), (C.OP_PUSHIS, 2), (C.OP_PUSHIS, 7), (C.OP_COMM, 48), (9, 0), (9, 0)]
    for i, (op, a) in enumerate(words):
        struct.pack_into('<Hh', d, o + 4 * i, op, a)
    # procedure table pcs: other at 0, PM_B at 0 (words 0..9), PM_D at 10
    t = P.sections(bytes(d))[0][2]
    for k, pc in enumerate((20, 0, 10)):
        struct.pack_into('<I', d, t + 32 * k + 24, pc)
    return bytes(d)


class Model(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = json.loads(MAP.read_text(encoding='utf-8'))
        cls.doc = DOC.read_text(encoding='utf-8')

    def test_decoder(self):
        s = C.slots(synthetic())
        self.assertEqual(s['sdl04_11_PM_B'], dict(events=[(104, 1)], jumps=[(8, 2, 8)]))
        self.assertEqual(s['sdl04_11_PM_D'], dict(events=[], jumps=[(7, 2, 0)]))
        self.assertNotIn('other', s)
        self.assertEqual(C.event_files(105, 1), ('EVENT/E100', 'E105_001', 'EVENT_DATA/SCRIPT/E105_001A.BF'))

    def test_map(self):
        days = self.m['days']
        by = {(d['day'], d['slot']): d for d in days}
        self.assertEqual(by[(11, 'PM_B')]['events'], [[104, 1], [105, 1]])
        self.assertEqual(by[(11, 'PM_B')]['jumps'], [[8, 2, 8]])
        self.assertEqual(by[(10, 'PM_D')]['events'], [[101, 1], [102, 1]])
        self.assertEqual(by[(14, 'AM_A')]['events'], [[881, 500]])
        c = self.m['event_classes']
        self.assertEqual(sum(c.values()), len(self.m['events']))
        self.assertEqual(c['pm-only/golden-pm-only'], 9)         # the Golden-only series 885_500..508
        for k in ('102_1', '881_500'):
            self.assertTrue(self.m['events'][k]['script_golden'] and not self.m['events'][k]['script_ps2'])

    def test_document(self):
        for needle in ('SCHEDULER_04.BF', 'sdl04_11_PM_B', '104', '105', 'COMM 50', 'COMM 48', '0x1765C0', '0x176450', '885_500', '881_500', 'golden-first-days-calendar-map.json',
                       'golden_first_days_calendar.py', 'PM1', 'f007', 'f008'):
            self.assertTrue(needle in self.doc, needle)


@unittest.skipUnless((STEAM / 'data.cpk').is_file(), 'Golden install not present')
class RealGolden(unittest.TestCase):
    def test_scheduler_04(self):
        import formats
        m = json.loads(MAP.read_text(encoding='utf-8'))
        f = open(STEAM / 'data.cpk', 'rb')
        entries = {p.lower(): (o, s, x) for p, o, s, x in formats.cpk_entries(formats.file_reader(f))}
        o, s, x = entries['scheduler/scheduler_04.bf']
        f.seek(o)
        raw = f.read(s)
        data = formats.crilayla(raw) if x != s else raw
        got = C.slots(data)
        for d in m['days']:
            name = 'sdl04_%02d_%s' % (d['day'], d['slot'])
            self.assertEqual([list(e) for e in got[name]['events']], d['events'], name)
            self.assertEqual([list(j) for j in got[name]['jumps']], d['jumps'], name)


if __name__ == '__main__':
    unittest.main()
