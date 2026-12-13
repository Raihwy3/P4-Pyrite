#!/usr/bin/env python3
"""tools/fptrap_report.py parses the P4PC_FPTRAP rows, merges runs, separates the EE-emulation sites from suspects and fails on a suspect."""
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import fptrap_report  # noqa: E402

LOG = '''noise before
p4pc: fptrap: logging sites, trapping invalid div0 overflow (MXCSR 0000f940)
p4pc: fptrap: new site=exe+0x1000 caller=exe+0x2000 kinds=overflow thread=game hits=1 prog=p4pc64
p4pc: fptrap: site site=exe+0x1000 caller=exe+0x2000 kinds=overflow thread=game hits=40 prog=p4pc64
p4pc: fptrap: site site=exe+0x1100 caller=exe+0x2100 kinds=invalid thread=game hits=2 prog=p4pc64
p4pc: fptrap: site site=libm.so.6+0x4aa0 caller=exe+0x2200 kinds=invalid thread=game lib hits=3 prog=p4pc64
p4pc: fptrap: site site=libgallium-25.so+0x91e40 caller=exe+0x2300 kinds=invalid thread=game lib hits=900 prog=p4pc64
p4pc: fptrap: site site=exe+0x1200 caller=exe+0x2400 kinds=invalid+div0 thread=game hits=700 prog=p4pc64 packed=1
p4pc: fptrap: summary sites=5 hits=1645 foreign_hits=0 foreign_threads=0
'''
LOG2 = 'p4pc: fptrap: site site=exe+0x1000 caller=exe+0x2000 kinds=div0 thread=game hits=5 prog=p4pc64\n'


class FakeResolver:
    table = {
        ('p4pc64', 'exe+0x1000'): [('p4pc_ee_add', '/src/include/p4pc/eefloat.h:110')],
        ('p4pc64', 'exe+0x1100'): [('func_00123456', '/decomp/src/Battle/btl.c:77')],
        ('p4pc64', 'exe+0x1200'): [('p4gl_camera_object_matrix', '/src/render/p4gl_camera.c:312')],
        ('p4pc64', 'exe+0x2000'): [('func_0019c0d0', '/decomp/src/Battle/unit.c:9')],
        ('p4pc64', 'exe+0x2100'): [('main', '/decomp/src/Kernel/k.c:1')],
        ('p4pc64', 'exe+0x2200'): [('sinf_user', '/decomp/src/Math/m.c:5')],
    }

    def resolve(self, prog, label):
        return self.table.get((prog, label), [])


class Report(unittest.TestCase):
    def records(self):
        rows = fptrap_report.parse(LOG) + fptrap_report.parse(LOG2)
        expected = json.loads((ROOT / 'config' / 'fptrap_expected.json').read_text(encoding='utf-8'))
        return fptrap_report.classify(fptrap_report.merge(rows), FakeResolver(), expected)

    def test_parse_reads_site_rows_only(self):
        rows = fptrap_report.parse(LOG)
        self.assertEqual(len(rows), 5)   # the "new" row and the summary are not rows
        self.assertEqual([r['packed'] for r in rows], [False, False, False, False, True])
        self.assertEqual(rows[2]['lib'], True)
        self.assertEqual(rows[0]['prog'], 'p4pc64')
        self.assertEqual(fptrap_report.parse('p4pc: fptrap: site site=exe+0x1 caller=none kinds=invalid thread=other hits=1\n')[0]['prog'], '?')

    def test_merge_adds_hits_and_unites_kinds_across_runs(self):
        merged = {(r['site'], r['caller']): r for r in fptrap_report.merge(fptrap_report.parse(LOG) + fptrap_report.parse(LOG2))}
        row = merged[('exe+0x1000', 'exe+0x2000')]
        self.assertEqual((row['hits'], row['kinds'], row['runs']), (45, 'div0+overflow', 2))

    def test_classification_uses_the_innermost_frame(self):
        by_site = {r['site']: r for r in self.records()}
        self.assertTrue(by_site['exe+0x1000']['expected'])      # the EE adder's header
        self.assertFalse(by_site['exe+0x1100']['expected'])     # decomp code
        self.assertFalse(by_site['libm.so.6+0x4aa0']['expected'])   # a library called from the port is never expected
        self.assertFalse(by_site['libm.so.6+0x4aa0']['driver'])     # and libm is the port's to answer for
        self.assertTrue(by_site['libgallium-25.so+0x91e40']['driver'])
        self.assertTrue(by_site['exe+0x1200']['packed'])                # a packed divide: its lanes may be padding

    def test_report_lists_suspects_and_the_callers_of_expected_sites(self):
        out = io.StringIO()
        suspects = fptrap_report.report(self.records(), out=out)
        text = out.getvalue()
        self.assertEqual(suspects, 2)           # decomp code and a libm call; the driver site is noise and the packed one a lane question
        self.assertIn('driver    ', text)
        self.assertIn('packed    ', text)
        self.assertIn('1 packed', text)
        self.assertIn('func_00123456', text)
        self.assertIn('[library]', text)
        self.assertIn('func_0019c0d0', text)   # the guest function behind the expected overflow

    def test_main_exit_codes(self):
        with tempfile.TemporaryDirectory() as d:
            log = Path(d) / 'a.log'
            log.write_text(LOG, encoding='utf-8')
            empty = Path(d) / 'empty.log'
            empty.write_text('nothing\n', encoding='utf-8')
            self.assertEqual(fptrap_report.main([str(empty)]), 2)
            # without binaries nothing resolves, so every site is a suspect
            self.assertEqual(fptrap_report.main([str(log), '--top', '1']), 1)
            self.assertEqual(fptrap_report.main([str(log), '--no-fail']), 0)


if __name__ == '__main__':
    unittest.main()
