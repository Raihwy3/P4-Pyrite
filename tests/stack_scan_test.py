#!/usr/bin/env python3
"""tools/stack_scan.py: parses clang's array-bound diagnostics per unit, holds them to a reviewed baseline, and reads trap crashes."""
import io
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import stack_scan  # noqa: E402

DIAGNOSTICS = '''/home/p4pc/lane/build/gen/decomp/src/Battle/btl.c:120:9: warning: array index 8 is past the end of the array (that has type 'int[8]') [-Warray-bounds]
  120 |   buf[8] = 0;
      |   ^   ~
/home/p4pc/lane/build/gen/decomp/src/Battle/btl.c:80:5: note: array 'buf' declared here
/home/p4pc/lane/build/gen/decomp/src/Battle/btl.c:200:5: warning: 'memset' call operates on objects of type 'char *' while the size is based on a different type 'int' [-Wsizeof-pointer-memaccess]
1 warning generated.
'''
CRASH = '''p4pc: fatal signal; writing native crash report
p4pc: CRASH signal 4 code 2, fault address 0x4a1b22
p4pc:   instruction 0: ./p4pc64(+0xa1b22)[0x4a1b22]
p4pc:   rip=00000000004a1b22
p4pc:   eflags=0000000000010246
p4pc: fatal signal; writing native crash report
p4pc: CRASH signal 11 code 1, fault address 0x0
p4pc:   rip=0000000000400000
'''


def make_build(directory, text, unit='src/Battle/btl.c'):
    path = Path(directory) / 'gen' / 'obj64' / 'units' / (unit + '.64.o.stackscan')
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding='utf-8')


class Parse(unittest.TestCase):
    def test_only_warnings_with_a_category_count(self):
        found = stack_scan.parse_diagnostics(DIAGNOSTICS, 'src/Battle/btl.c')
        self.assertEqual([f['category'] for f in found], ['-Warray-bounds', '-Wsizeof-pointer-memaccess'])
        self.assertEqual(found[0]['where'], 'src/Battle/btl.c:120')
        self.assertIn("past the end of the array", found[0]['message'])

    def test_paths_are_relative_to_the_decomp(self):
        self.assertEqual(stack_scan.relative('/a/b/gen/decomp/src/x/y.c'), 'src/x/y.c')
        self.assertEqual(stack_scan.relative('C:\\w\\decomp\\src\\x\\y.c'), 'src/x/y.c')
        self.assertEqual(stack_scan.relative('/elsewhere/z.h'), 'z.h')

    def test_crash_sites_are_sigill_only(self):
        self.assertEqual(stack_scan.crash_sites(CRASH), [('p4pc64', 0x4a1b22)])


class Baseline(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)
        make_build(self.dir.name, DIAGNOSTICS)
        self.baseline = str(Path(self.dir.name) / 'baseline.txt')

    def run_cli(self, *args):
        return stack_scan.main(list(args) + ['--build', self.dir.name, '--baseline', self.baseline])

    def test_check_fails_on_a_new_finding_and_passes_after_refresh(self):
        out = io.StringIO()
        old, sys.stdout = sys.stdout, out
        try:
            self.assertEqual(self.run_cli('check'), 1)
            self.assertIn('NEW -Warray-bounds src/Battle/btl.c:120', out.getvalue())
            self.assertEqual(self.run_cli('refresh'), 0)
            self.assertEqual(self.run_cli('check'), 0)
        finally:
            sys.stdout = old

    def test_refresh_keeps_the_note_of_a_surviving_line_and_check_reports_stale_ones(self):
        self.run_cli('refresh')
        path = Path(self.baseline)
        lines = path.read_text(encoding='utf-8').splitlines()
        lines = [l + ' # the array is a union member, 8 is its other view' if 'Warray-bounds' in l and not l.startswith('#') else l for l in lines]
        lines.append('src/Gone/g.c|-Warray-bounds|src/Gone/g.c:1|array index 3 is past the end')
        path.write_text('\n'.join(lines) + '\n', encoding='utf-8')
        out = io.StringIO()
        old, sys.stdout = sys.stdout, out
        try:
            self.assertEqual(self.run_cli('check'), 0)
            self.assertIn('no longer found', out.getvalue())
            self.run_cli('refresh')
        finally:
            sys.stdout = old
        text = path.read_text(encoding='utf-8')
        self.assertIn('# the array is a union member', text)
        self.assertNotIn('src/Gone', text)

    def test_no_stackscan_files_is_not_a_pass(self):
        with tempfile.TemporaryDirectory() as empty:
            self.assertEqual(stack_scan.main(['check', '--build', empty, '--baseline', self.baseline]), 2)


if __name__ == '__main__':
    unittest.main()
