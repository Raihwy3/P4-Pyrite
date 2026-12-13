#!/usr/bin/env python3
"""tools/check_no_fma.py finds fused multiply-add instructions, ignores everything else, and fails closed."""
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import check_no_fma  # noqa: E402

AARCH64 = '''
a.o:\tfile format elf64-littleaarch64

Disassembly of section .text:

0000000000000000 <plain>:
       0:      \tfmul\ts0, s0, s1
       4:      \tfadd\ts0, s0, s2
       8:      \tfsqrt\ts0, s0
       c:      \tret

0000000000000010 <contracted>:
      10:      \tfmadd\ts0, s0, s1, s2
      14:      \tfmsub\ts0, s0, s1, s2
      18:      \tfnmadd\td0, d0, d1, d2
      1c:      \tfmla\tv0.4s, v1.4s, v2.4s
      20:      \tfmls\tv0.4s, v1.4s, v2.s[1]
      24:      \tret
'''
X86 = '''
b.o:\tfile format elf64-x86-64

Disassembly of section .text:

0000000000000000 <plain>:
       0:      \tmulss\t%xmm1, %xmm0
       4:      \taddss\t%xmm2, %xmm0
       8:      \tvaddps\t%ymm1, %ymm0, %ymm0
       c:      \tretq

0000000000000010 <contracted>:
      10:      \tvfmadd213ss\t%xmm2, %xmm1, %xmm0
      15:      \tvfnmsub231pd\t%ymm2, %ymm1, %ymm0
      1a:      \tvfmaddsub132ps\t%xmm2, %xmm1, %xmm0
      20:      \tretq
'''
MACHO = '''
c.o:\tfile format mach-o arm64

Disassembly of section __TEXT,__text:

0000000000000000 <_f>:
       0:      \tfmul\ts0, s0, s1
       4:      \tfmadd\ts0, s0, s1, s2
'''


class Parse(unittest.TestCase):
    def test_aarch64(self):
        count, floats, hits, formats = check_no_fma.parse(AARCH64)
        self.assertEqual(count, 10)
        self.assertEqual(floats, 3)
        self.assertEqual([h[1].split()[1] for h in hits], ['fmadd', 'fmsub', 'fnmadd', 'fmla', 'fmls'])
        self.assertEqual({h[0] for h in hits}, {'contracted'})
        self.assertEqual(formats, {'elf64-littleaarch64'})

    def test_x86(self):
        count, floats, hits, formats = check_no_fma.parse(X86)
        self.assertEqual(floats, 3)
        self.assertEqual([h[1].split()[1] for h in hits], ['vfmadd213ss', 'vfnmsub231pd', 'vfmaddsub132ps'])

    def test_macho(self):
        count, floats, hits, formats = check_no_fma.parse(MACHO)
        self.assertEqual((count, floats, len(hits)), (2, 1, 1))
        self.assertEqual(hits[0][0], '_f')

    def test_names_that_only_look_similar_are_not_fused(self):
        text = 'x.o:\tfile format elf64-x86-64\n\n0000000000000000 <f>:\n       0:      \tfmov\ts0, s1\n       4:      \tfmax\ts0, s1, s2\n       8:      \tfcvt\ts0, d0\n'
        self.assertEqual(check_no_fma.parse(text)[2], [])


class FakeObjdump:
    """A llvm-objdump stand-in: a script that prints the file named by its last argument (a .txt next to the fake object)."""

    def __init__(self, directory):
        self.path = Path(directory) / 'fake-objdump.py'
        self.path.write_text('import sys\nsys.stdout.write(open(sys.argv[-1], encoding="utf-8").read())\n', encoding='utf-8')
        self.command = Path(directory) / ('fake-objdump.cmd' if sys.platform == 'win32' else 'fake-objdump')
        if sys.platform == 'win32':
            self.command.write_text('@"%s" "%s" %%*\n' % (sys.executable, self.path), encoding='utf-8')
        else:
            self.command.write_text('#!/bin/sh\nexec "%s" "%s" "$@"\n' % (sys.executable, self.path), encoding='utf-8')
            self.command.chmod(0o755)


class Run(unittest.TestCase):
    def setUp(self):
        self.dir = Path(tempfile.mkdtemp(prefix='no-fma-test-'))
        self.addCleanup(shutil.rmtree, self.dir, ignore_errors=True)
        self.fake = FakeObjdump(self.dir)
        self.policy = self.dir / 'policy.json'
        self.policy.write_text(json.dumps({'scopes': {'game': ['gen/*', '*/gen/*'], 'all': ['*']},
                                           'allow': [{'glob': 'gen/allowed*', 'reason': 'test'}]}), encoding='utf-8')

    def obj(self, rel, text):
        path = self.dir / 'tree' / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding='utf-8')
        return path

    def main(self, *args):
        return check_no_fma.main(['--objdump', str(self.fake.command), '--policy', str(self.policy), '--min-fp', '1', *args])

    def test_clean_tree_passes(self):
        self.obj('gen/a.o', AARCH64.split('0000000000000010')[0])
        self.assertEqual(self.main(str(self.dir / 'tree')), 0)

    def test_fused_instruction_fails_with_summary(self):
        self.obj('gen/a.o', AARCH64)
        summary = self.dir / 'summary.json'
        self.assertEqual(self.main('--summary', str(summary), str(self.dir / 'tree')), 1)
        data = json.loads(summary.read_text())
        self.assertEqual(len(data['hits']), 5)
        self.assertEqual(data['hits'][0]['function'], 'contracted')

    def test_out_of_scope_object_is_not_scanned_but_all_scope_scans_it(self):
        self.obj('gen/a.o', AARCH64.split('0000000000000010')[0])
        self.obj('vendor/ffmpeg.o', X86)
        self.assertEqual(self.main(str(self.dir / 'tree')), 0)
        self.assertEqual(self.main('--scope', 'all', str(self.dir / 'tree')), 1)

    def test_allowed_object_is_reported_not_failed(self):
        self.obj('gen/allowed_a.o', AARCH64)
        summary = self.dir / 'summary.json'
        self.assertEqual(self.main('--summary', str(summary), str(self.dir / 'tree')), 0)
        data = json.loads(summary.read_text())
        self.assertEqual((len(data['hits']), len(data['allowed'])), (0, 5))
        self.assertEqual(data['allowed'][0]['reason'], 'test')

    def test_nothing_to_scan_and_too_few_float_instructions_are_not_a_pass(self):
        (self.dir / 'tree').mkdir()
        self.assertEqual(self.main(str(self.dir / 'tree')), 2)
        self.obj('gen/a.o', 'a.o:\tfile format elf64-x86-64\n\n0000000000000000 <f>:\n       0:      \tretq\n')
        self.assertEqual(self.main(str(self.dir / 'tree')), 2)

    def test_objects_file(self):
        a = self.obj('anywhere/a.o', MACHO)
        listing = self.dir / 'objects.txt'
        listing.write_text('%s\n\n' % a, encoding='utf-8')
        self.assertEqual(self.main('--objects-file', str(listing)), 1)
        listing.write_text('%s\n%s\n' % (a, self.dir / 'missing.o'), encoding='utf-8')
        self.assertEqual(self.main('--objects-file', str(listing)), 2)

    def test_unknown_scope(self):
        self.obj('gen/a.o', X86)
        self.assertEqual(self.main('--scope', 'nope', str(self.dir / 'tree')), 2)


def tool(*names):
    for name in names:
        found = shutil.which(name)
        if found:
            return found
    return None


@unittest.skipUnless(tool('clang', 'clang-19', 'clang-18', 'clang-20') and tool('llvm-objdump', 'llvm-objdump-19', 'llvm-objdump-18', 'llvm-objdump-20'),
                     'needs clang and llvm-objdump')
class RealCompiler(unittest.TestCase):
    """Positive and negative controls against the real compiler: the flag the build relies on really changes the objects."""
    SOURCE = 'float f(float a, float b, float c) { return a * b + c; }\ndouble g(double a, double b, double c) { return a * b + c; }\n'

    def compile(self, directory, target, flags, name):
        clang = tool('clang', 'clang-19', 'clang-18', 'clang-20')
        source = Path(directory) / 'k.c'
        source.write_text(self.SOURCE, encoding='utf-8')
        out = Path(directory) / name
        proc = subprocess.run([clang, '--target=' + target, '-O2', '-ffreestanding', '-nostdinc', '-c', *flags, str(source), '-o', str(out)],
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if proc.returncode != 0:
            self.skipTest('clang cannot compile for %s here: %s' % (target, proc.stderr.decode()[:120]))
        return out

    def check(self, path):
        return check_no_fma.main(['--min-fp', '0', '--policy', str(ROOT / 'config' / 'no_fma.json'), str(path)])

    def test_aarch64_contract_off_is_clean_and_on_is_fused(self):
        with tempfile.TemporaryDirectory() as d:
            self.assertEqual(self.check(self.compile(d, 'aarch64-linux-gnu', ['-ffp-contract=off'], 'off.o')), 0)
            self.assertEqual(self.check(self.compile(d, 'aarch64-linux-gnu', ['-ffp-contract=fast'], 'on.o')), 1)

    def test_x86_64_with_fma_hardware_enabled(self):
        with tempfile.TemporaryDirectory() as d:
            self.assertEqual(self.check(self.compile(d, 'x86_64-linux-gnu', ['-ffp-contract=off', '-mfma'], 'off.o')), 0)
            self.assertEqual(self.check(self.compile(d, 'x86_64-linux-gnu', ['-ffp-contract=fast', '-mfma'], 'on.o')), 1)

    def test_macos_arm64(self):
        with tempfile.TemporaryDirectory() as d:
            self.assertEqual(self.check(self.compile(d, 'arm64-apple-macos11', ['-ffp-contract=off'], 'off.o')), 0)
            self.assertEqual(self.check(self.compile(d, 'arm64-apple-macos11', ['-ffp-contract=fast'], 'on.o')), 1)


class Policy(unittest.TestCase):
    def test_repository_policy_has_the_scopes_the_build_names(self):
        policy = json.loads((ROOT / 'config' / 'no_fma.json').read_text(encoding='utf-8'))
        self.assertIn('game', policy['scopes'])
        self.assertIn('all', policy['scopes'])
        for entry in policy['allow']:
            self.assertTrue(entry.get('glob') and entry.get('reason'), entry)


if __name__ == '__main__':
    unittest.main()
