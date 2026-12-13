#!/usr/bin/env python3
"""docs/golden_mode/specs/re/bf-quiz-channel-and-unentered-commands.md, golden-bf-quiz-unentered-map.json and unreached-files-golden-vs-ps2.md: committed numbers and statements."""
import json
from pathlib import Path
import unittest

RE_DIR = Path(__file__).resolve().parents[1] / 'docs' / 'golden_mode' / 'specs' / 're'


class QuizAndUnentered(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.map = json.loads((RE_DIR / 'golden-bf-quiz-unentered-map.json').read_text(encoding='utf-8'))
        cls.doc = (RE_DIR / 'bf-quiz-channel-and-unentered-commands.md').read_text(encoding='utf-8')
        cls.unreached = (RE_DIR / 'unreached-files-golden-vs-ps2.md').read_text(encoding='utf-8')

    def test_family_scripts(self):
        fam = self.map['e070_e075_e080']
        self.assertEqual(len(fam), 41)
        self.assertEqual(sum(1 for s in fam if s.lower().startswith('e070_')), 19)
        self.assertEqual(sum(1 for s in fam if s.lower().startswith('e075_')), 10)
        self.assertEqual(sum(1 for s in fam if s.lower().startswith('e080_')), 12)

    def test_no_ps2_named_script_uses_the_quiz_commands(self):
        for cmd in ('161', '162', '163', '165', '168', '169', '170', '171', '172', '174', '178', '181', '182', '186', '187'):
            self.assertEqual(self.map['commands'][cmd]['ps2_named'], [], cmd)
            self.assertEqual(self.map['commands'][cmd]['golden_only_count'], self.map['commands'][cmd]['scripts'], cmd)

    def test_unentered(self):
        c = self.map['commands']
        self.assertEqual(c['140']['scripts'], 4)
        self.assertEqual(c['12365']['ps2_named'], ['E700_100A.bf'])
        self.assertEqual(c['4166']['scripts'], 24)
        self.assertIn('E860_082A.bf', c['12359']['ps2_named'])

    def test_doc_states_the_verdicts(self):
        for token in ('refuse by name', 'f008.bf', 'consume 2 arguments, return 1', 'ch_quiz_qst', 'cmmFishingDATA', 'newer than'):
            self.assertIn(token, self.doc)
        for token in ('TRAEST.EPL', 'psc_basic.bin', 'w_c00.tmx', 'p4gstaff.bin', 'staff_before.spr', '512x1024'):
            self.assertIn(token, self.unreached)


if __name__ == '__main__':
    unittest.main()
