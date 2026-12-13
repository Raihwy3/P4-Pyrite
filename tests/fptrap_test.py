#!/usr/bin/env python3
"""P4PC_FPTRAP (src/platform/ee_float.c): float exceptions are reported by site, execution continues, the trap re-arms, and a library's faults are not the port's."""
from pathlib import Path
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import fptrap_report  # noqa: E402
LINUX_X64 = sys.platform.startswith('linux') and platform.machine() in ('x86_64', 'AMD64')
COMPILER = shutil.which('clang') or shutil.which('gcc') or shutil.which('cc')
SITE = re.compile(r'p4pc: fptrap: (new|site) site=(\S+) caller=(\S+) kinds=(\S+) thread=(\w+)( lib)? hits=(\d+)')


@unittest.skipUnless(LINUX_X64 and COMPILER, 'needs Linux x86-64 and a C compiler')
class FpTrap(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.dir = tempfile.mkdtemp(prefix='fptrap-test-')
        cls.exe = str(Path(cls.dir) / 'fptrap_main')
        cmd = [COMPILER, '-O1', '-g', '-fno-pie', '-no-pie', '-mfpmath=sse', '-msse2', '-ffp-contract=off', '-DP4_PC=1', '-w', '-include', 'p4pc/compat.h',   # (the build forces compat.h into every C unit before any feature macro)
               '-I', str(ROOT / 'include'), str(ROOT / 'src/platform/ee_float.c'), str(ROOT / 'tests/fptrap_main.c'), '-o', cls.exe, '-lm', '-lpthread']
        proc = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        if proc.returncode != 0:
            raise RuntimeError('compile failed: %s\n%s' % (' '.join(cmd), proc.stderr[-2000:]))

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.dir, ignore_errors=True)

    def run_cases(self, cases, env=None, timeout=60):
        environment = {'PATH': '/usr/bin:/bin'}
        environment.update(env or {})
        return subprocess.run([self.exe] + cases, env=environment, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, timeout=timeout)

    def sites(self, proc):
        return [m.groups() for m in map(SITE.match, proc.stderr.splitlines()) if m and m.group(1) == 'new']

    def test_off_by_default_and_exceptions_stay_masked(self):
        proc = self.run_cases(['div0', 'invalid', 'overflow', 'convert', 'clean'])
        self.assertEqual(proc.returncode, 0, proc.stderr)
        self.assertNotIn('fptrap', proc.stderr)
        self.assertIn('case div0 -> inf', proc.stdout)

    def test_every_kind_is_reported_once_per_site_and_the_run_continues(self):
        proc = self.run_cases(['div0', 'invalid', 'overflow', 'convert', 'clean'], {'P4PC_FPTRAP': 'log'})
        self.assertEqual(proc.returncode, 0, proc.stderr)
        kinds = sorted(s[3] for s in self.sites(proc))
        self.assertEqual(len(kinds), 4, proc.stderr)
        joined = ' '.join(kinds)
        self.assertIn('div0', joined)
        self.assertIn('overflow', joined)
        self.assertGreaterEqual(joined.count('invalid'), 2)   # zero * inf and the NaN conversion
        # the instructions completed as they would masked: 1/0 = inf, FLT_MAX * 10 = FLT_MAX (round toward zero), the clean add untouched
        self.assertIn('case div0 -> inf', proc.stdout)
        self.assertIn('case overflow -> 3.40282e+38', proc.stdout)
        self.assertIn('case clean -> 11 ', proc.stdout)
        self.assertRegex(proc.stderr, r'summary sites=4 hits=4 ')

    def test_the_trap_re_arms_after_each_instruction(self):
        proc = self.run_cases(['repeat'], {'P4PC_FPTRAP': 'log'})
        self.assertEqual(proc.returncode, 0, proc.stderr)
        self.assertEqual(len(self.sites(proc)), 1, proc.stderr)
        self.assertRegex(proc.stderr, r'summary sites=1 hits=5 ')
        # the same instruction reached from another call site is a site of its own
        proc = self.run_cases(['repeat', 'div0'], {'P4PC_FPTRAP': 'log'})
        self.assertRegex(proc.stderr, r'summary sites=2 hits=6 ')

    def test_sites_name_the_executable_and_its_caller(self):
        proc = self.run_cases(['div0'], {'P4PC_FPTRAP': 'log'})
        (kind, site, caller, kinds, thread, lib, hits), = self.sites(proc)
        self.assertRegex(site, r'^exe\+0x[0-9a-f]+$')
        self.assertRegex(caller, r'^exe\+0x[0-9a-f]+$')
        self.assertEqual((thread, lib), ('game', None))
        self.assertIn('div0', kinds)
        # the offsets resolve to the faulting function and to its caller (main)
        if shutil.which('addr2line') and shutil.which('readelf'):
            load = subprocess.run(['readelf', '-lW', self.exe], stdout=subprocess.PIPE, text=True).stdout
            base = int(re.search(r'LOAD\s+0x[0-9a-f]+\s+(0x[0-9a-f]+)', load).group(1), 16)
            for what, expected in ((site, 'site_div0'), (caller, 'main')):
                out = subprocess.run(['addr2line', '-f', '-e', self.exe, '0x%x' % (int(what[6:], 16) + base)], stdout=subprocess.PIPE, text=True).stdout
                self.assertTrue(out.startswith(expected), (what, out))

    def test_kind_selection(self):
        proc = self.run_cases(['div0', 'invalid', 'overflow'], {'P4PC_FPTRAP': 'log', 'P4PC_FPTRAP_KINDS': 'div0'})
        self.assertEqual(proc.returncode, 0, proc.stderr)
        self.assertEqual(len(self.sites(proc)), 1, proc.stderr)

    def test_a_packed_operation_is_marked_so_its_lanes_can_be_questioned(self):
        proc = self.run_cases(['packed', 'div0'], {'P4PC_FPTRAP': 'log'})
        self.assertEqual(proc.returncode, 0, proc.stderr)
        packed = [r for r in proc.stderr.splitlines() if 'packed=1' in r and ' site site=' in r]
        scalar = [r for r in proc.stderr.splitlines() if 'packed=0' in r and ' site site=' in r]
        self.assertEqual((len(packed), len(scalar)), (1, 1), proc.stderr)   # the vector divide, and the scalar one

    def test_library_fault_is_attributed_to_its_caller(self):
        proc = self.run_cases(['libm'], {'P4PC_FPTRAP': 'log'})
        self.assertEqual(proc.returncode, 0, proc.stderr)
        found = self.sites(proc)
        self.assertEqual(len(found), 1, proc.stderr)
        self.assertEqual(found[0][5], ' lib')
        self.assertRegex(found[0][2], r'^exe\+0x[0-9a-f]+$')   # the caller is the frame in the executable

    def test_other_threads(self):
        proc = self.run_cases(['thread'], {'P4PC_FPTRAP': 'log'})
        self.assertEqual(proc.returncode, 0, proc.stderr)
        found = self.sites(proc)
        self.assertEqual([s[4] for s in found], ['other'], proc.stderr)   # the executable's fault is reported, the library's on that thread is not
        self.assertRegex(proc.stderr, r'foreign_threads=1')

    def test_abort_stops_at_the_first_site(self):
        proc = self.run_cases(['clean', 'div0', 'invalid'], {'P4PC_FPTRAP': 'abort'})
        self.assertIn(proc.returncode, (-8, 136), proc.stderr)   # SIGFPE through the default action
        self.assertEqual(len(self.sites(proc)), 1)
        self.assertIn('case clean', proc.stdout)
        self.assertNotIn('case invalid', proc.stdout)

    def test_log_file(self):
        log = str(Path(self.dir) / 'sites.log')
        self.run_cases(['div0', 'convert'], {'P4PC_FPTRAP': 'log', 'P4PC_FPTRAP_LOG': log})
        text = Path(log).read_text(encoding='utf-8')
        self.assertEqual(text.count('fptrap: new site='), 2)
        self.assertIn('summary sites=2', text)

    def test_report_resolves_sites_and_fails_on_a_suspect(self):
        proc = self.run_cases(['div0', 'convert'], {'P4PC_FPTRAP': 'log'})
        log = Path(self.dir) / 'run.log'
        log.write_text(proc.stderr, encoding='utf-8')
        resolver = fptrap_report.Resolver(self.dir)
        if not (resolver.symbolizer or resolver.addr2line):
            self.skipTest('needs llvm-symbolizer or addr2line')
        records = fptrap_report.classify(fptrap_report.merge(fptrap_report.parse(proc.stderr)), resolver, {'files': [], 'functions': []})
        functions = sorted(r['frames'][0][0] for r in records)
        self.assertEqual(functions, ['site_convert', 'site_div0'])
        self.assertEqual(fptrap_report.main([str(log), '--bin', self.dir, '--expected', 'none']), 1)
        # with the test's own file declared EE numerics, both are expected
        expected = Path(self.dir) / 'expected.json'
        expected.write_text('{"files": ["tests/fptrap_main.c"], "functions": []}', encoding='utf-8')
        self.assertEqual(fptrap_report.main([str(log), '--bin', self.dir, '--expected', str(expected)]), 0)


if __name__ == '__main__':
    unittest.main()
