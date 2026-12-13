#!/usr/bin/env python3
"""Every weak extern declaration in src/ is on the macOS link line's -U list (cmake/sources/050-platform-flags.cmake).

Mach-O has no undefined weak symbols: a unit that declares `extern void f(void) __attribute__((weak));` and is linked into a test that does not define `f`
fails to link on macOS, and only the macOS CI job builds that. The list of `-Wl,-U,_name` flags is written by hand, so this check (Linux-runnable) finds every
weak declaration without a body in src/ and include/ and requires its name there; a name left on the list that no source declares weak any more is reported too.
"""
from pathlib import Path
import re
import sys
import unittest

ROOT = Path(__file__).resolve().parent.parent
FLAGS = ROOT / 'cmake' / 'sources' / '050-platform-flags.cmake'
WEAK = re.compile(r'__attribute__\s*\(\(\s*(?:__)?weak(?:__)?\s*\)\)')


def strip_comments(text):
    text = re.sub(r'/\*.*?\*/', lambda m: re.sub(r'[^\n]', ' ', m.group(0)), text, flags=re.S)
    text = re.sub(r'//[^\n]*', '', text)
    # preprocessor lines (with their continuations) are not part of a declaration; both branches of an #if/#else are scanned: either can be the build that links
    return re.sub(r'^[ \t]*#(?:[^\n\\]|\\\n|\\.)*', '', text, flags=re.M)


def weak_declarations(text):
    """Names of the weak declarations (no body, no initializer) in C source text: `extern T f(args) __attribute__((weak));`, in either attribute position."""
    names = []
    # split keeping the terminator, so a definition (ends with `{`) is told from a declaration (ends with `;`)
    for m in re.finditer(r'([^;{}]*)([;{])', strip_comments(text)):
        body, end = m.group(1), m.group(2)
        if end != ';' or not WEAK.search(body) or '=' in body:
            continue
        decl = ' '.join(WEAK.sub(' ', body).split())
        name = re.search(r'(\w+)\s*\(', decl) or re.search(r'(\w+)\s*(?:\[[^\]]*\]\s*)*$', decl)
        if name:
            names.append(name.group(1))
    return names


def source_weak_externs():
    found = {}
    for sub in ('src', 'include'):
        for path in sorted((ROOT / sub).rglob('*')):
            if path.suffix in ('.c', '.h') and path.is_file():
                for name in weak_declarations(path.read_text(encoding='utf-8', errors='replace')):
                    found.setdefault(name, str(path.relative_to(ROOT)))
    return found


def listed_names():
    text = FLAGS.read_text(encoding='utf-8')
    return set(re.findall(r'-Wl,-U,_(\w+)', text))


class Scanner(unittest.TestCase):
    def test_finds_declarations_in_both_attribute_positions(self):
        text = 'extern void a(int x) __attribute__((weak)); /* c */\n__attribute__((weak)) extern int b(void);\nextern int c[4] __attribute__((__weak__));\n'
        self.assertEqual(weak_declarations(text), ['a', 'b', 'c'])

    def test_skips_definitions_comments_and_plain_declarations(self):
        text = ('__attribute__((weak)) int d(void) { return 0; }\n// extern void e(void) __attribute__((weak));\n/* extern void f(void) __attribute__((weak)); */\n'
                'extern void g(void);\n__attribute__((weak)) int h = 3;\n')
        self.assertEqual(weak_declarations(text), [])


class RealTree(unittest.TestCase):
    def test_every_weak_extern_is_on_the_macho_undefined_list(self):
        found, listed = source_weak_externs(), listed_names()
        missing = sorted(n for n in found if n not in listed)
        self.assertEqual(missing, [], 'weak extern(s) not in P4_TARGET_LINK_FLAGS (-Wl,-U,_name) of cmake/sources/050-platform-flags.cmake, so the macOS link of any test '
                         'that does not define them fails: ' + ', '.join('%s (%s)' % (n, found[n]) for n in missing))

    def test_the_list_names_only_weak_externs(self):
        found, listed = source_weak_externs(), listed_names()
        self.assertEqual(sorted(listed - set(found)), [], 'names on the macOS -U list that no source declares weak any more')

    def test_the_scan_sees_the_known_ones(self):
        self.assertTrue({'kwlnTaskDumpAll', 'p4cfg_player_run', 'p4pc_heap_report_tick'} <= set(source_weak_externs()))


if __name__ == '__main__':
    sys.exit(unittest.main(verbosity=1).result.wasSuccessful() is False)
