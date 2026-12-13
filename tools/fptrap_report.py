#!/usr/bin/env python3
"""Resolve and classify the P4PC_FPTRAP float-exception sites of one or more runs.

    python tools/fptrap_report.py [--bin DIR] [--expected config/fptrap_expected.json] [--json FILE] [--top N] LOG...

A run with P4PC_FPTRAP=log (src/platform/ee_float.c, docs/platform/numeric_determinism.md "Float exceptions") prints one
`p4pc: fptrap: site site=exe+0x.. caller=exe+0x.. kinds=.. thread=.. hits=N prog=NAME` row per site at exit. LOG is any file that
holds those rows: a CTest `LastTest.log`, a captured stderr, a P4PC_FPTRAP_LOG file. The offsets are relative to the start of the
executable `prog`, found under --bin (the build directory); each is resolved to function and file:line with llvm-symbolizer (or
addr2line), inlined frames included.

A site is **expected** when its innermost frame is in a file of the EE-emulation numerics (config/fptrap_expected.json: the host
adder that overflows to +-FLT_MAX by design, the clamped divide, the libm translations): the PS2 computed something the host SSE
unit calls an exception and the port defines the result. Everything else is a **suspect**: port or decomp code that makes a host
NaN, Inf or overflow where the EE would have clamped, or a float-to-integer conversion of an out-of-range value. For an
expected site the callers are what to read (the guest function that did the add or divide), so the report lists both. A fault inside a
shared library on the game thread (the GL driver, llvmpipe, FFmpeg: `drivers` in the same file) is **driver** noise, listed apart and
never a suspect; libm is not in that list, because the port calling it with an exceptional operand is the port's. A **packed** site (the faulting instruction
is a packed SSE operation, `packed=1` in the row) is listed apart as well: a compiler that vectorises `a / b` fills the lanes it does not need with zeros or
leftovers, and the unit raises invalid or divide-by-zero for those lanes (`divps` with an `unpcklps`-built operand is the usual shape), so the exception may belong to
no value the program computes. Only a **scalar** site that is neither expected nor a driver is a suspect, which is also what the exit status counts; the packed list
is the one to read with the lanes in mind (a real packed event, such as a VU0 helper dividing four real values, shows up there too).

Exit: 0 when there is no suspect (or --no-fail), 1 when there is one, 2 when the logs hold no fptrap rows at all (the run did not
have the flavour on).
"""
import argparse
import collections
import fnmatch
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_EXPECTED = ROOT / 'config' / 'fptrap_expected.json'
ROW = re.compile(r'p4pc: fptrap: site site=(\S+) caller=(\S+) kinds=(\S+) thread=(\w+)( lib)? hits=(\d+)(?: prog=(\S+))?(?: packed=(\d))?')
OFFSET = re.compile(r'^exe\+0x([0-9a-f]+)$')
NO_WINDOW = getattr(subprocess, 'CREATE_NO_WINDOW', 0)


def parse(text):
    """Rows of one log: dicts site/caller/kinds/thread/lib/hits/prog."""
    rows = []
    for m in ROW.finditer(text):
        rows.append({'site': m.group(1), 'caller': m.group(2), 'kinds': m.group(3), 'thread': m.group(4), 'lib': bool(m.group(5)),
                     'hits': int(m.group(6)), 'prog': m.group(7) or '?', 'packed': m.group(8) == '1'})
    return rows


def merge(rows):
    """One record per (prog, site, caller): hits added, kinds united (the same program runs in many tests)."""
    merged = {}
    for r in rows:
        key = (r['prog'], r['site'], r['caller'], r['lib'])
        if key in merged:
            merged[key]['hits'] += r['hits']
            merged[key]['kinds'] = '+'.join(sorted(set(merged[key]['kinds'].split('+')) | set(r['kinds'].split('+'))))
            merged[key]['runs'] += 1
        else:
            merged[key] = dict(r, runs=1)
    return list(merged.values())


def load_expected(path):
    if path is None or not Path(path).is_file():
        return {'files': [], 'functions': []}
    return json.loads(Path(path).read_text(encoding='utf-8'))


def is_driver(label, expected):
    """A library site (`name.so+0xOFF`) whose module is a driver or media library, not libm or the C library."""
    module = label.split('+', 1)[0]
    return any(fnmatch.fnmatchcase(module, g) for g in expected.get('drivers', []))


def is_expected(frames, expected):
    """The innermost resolved frame decides: its file or its function is in the EE-emulation numerics."""
    if not frames:
        return False
    function, where = frames[0]
    path = where.rsplit(':', 2)[0].replace('\\', '/')
    return any(fnmatch.fnmatchcase(path, '*' + g) or fnmatch.fnmatchcase(path, g) for g in expected.get('files', [])) or \
        any(fnmatch.fnmatchcase(function, g) for g in expected.get('functions', []))


class Resolver:
    """Offset in an executable -> [(function, file:line)] innermost first, through llvm-symbolizer or addr2line."""

    def __init__(self, bin_dir, symbolizer=None):
        self.bin_dir = Path(bin_dir) if bin_dir else None
        self.symbolizer = symbolizer or shutil.which('llvm-symbolizer') or shutil.which('llvm-symbolizer-19') or shutil.which('llvm-symbolizer-18')
        self.addr2line = shutil.which('addr2line')
        self.paths = {}
        self.bases = {}
        self.cache = {}

    def path(self, prog):
        if prog not in self.paths:
            found = None
            if self.bin_dir is not None:
                for dirpath, _, names in os.walk(self.bin_dir):
                    if prog in names and os.access(os.path.join(dirpath, prog), os.X_OK):
                        found = Path(dirpath) / prog
                        break
            self.paths[prog] = found
        return self.paths[prog]

    def base(self, exe):
        if exe not in self.bases:
            base = 0
            readelf = shutil.which('readelf') or shutil.which('llvm-readelf')
            if readelf:
                out = subprocess.run([readelf, '-lW', str(exe)], stdout=subprocess.PIPE, text=True, creationflags=NO_WINDOW).stdout
                m = re.search(r'LOAD\s+0x[0-9a-f]+\s+(0x[0-9a-f]+)', out)
                base = int(m.group(1), 16) if m else 0
            self.bases[exe] = base
        return self.bases[exe]

    def resolve(self, prog, label):
        m = OFFSET.match(label)
        exe = self.path(prog)
        if not m or exe is None:
            return []
        key = (prog, label)
        if key not in self.cache:
            address = '0x%x' % (int(m.group(1), 16) + self.base(exe))
            frames = []
            if self.symbolizer:
                out = subprocess.run([self.symbolizer, '--obj=%s' % exe, '--output-style=JSON', '--inlining', '--functions=linkage', address],
                                     stdout=subprocess.PIPE, text=True, creationflags=NO_WINDOW).stdout
                try:
                    item = json.loads(out.strip().splitlines()[0])
                    for frame in (item[0] if isinstance(item, list) else item).get('Symbol', []):
                        frames.append((frame.get('FunctionName', '?'), '%s:%s' % (frame.get('FileName', '?'), frame.get('Line', 0))))
                except (ValueError, IndexError):
                    pass
            elif self.addr2line:
                out = subprocess.run([self.addr2line, '-f', '-i', '-C', '-e', str(exe), address], stdout=subprocess.PIPE, text=True,
                                     creationflags=NO_WINDOW).stdout.splitlines()
                frames = list(zip(out[0::2], out[1::2]))
            self.cache[key] = frames
        return self.cache[key]


def classify(records, resolver, expected):
    for r in records:
        r['frames'] = resolver.resolve(r['prog'], r['site']) if not r['lib'] else []
        r['caller_frames'] = resolver.resolve(r['prog'], r['caller'])
        r['driver'] = r['lib'] and is_driver(r['site'], expected)
        r['expected'] = (not r['lib']) and is_expected(r['frames'], expected)
        r['packed'] = bool(r.get('packed')) and not r['lib']
    return records


def describe(r):
    site = '%s %s' % r['frames'][0] if r['frames'] else r['site']
    caller = '%s %s' % r['caller_frames'][0] if r['caller_frames'] else r['caller']
    return '%-9s hits=%-7d %s  <-  %s%s' % (r['kinds'], r['hits'], site, caller, '  [library]' if r['lib'] else '')


def report(records, top=40, out=sys.stdout):
    suspects = [r for r in records if not r['expected'] and not r['driver'] and not r['packed']]
    packed = [r for r in records if r['packed'] and not r['expected'] and not r['driver']]
    expected = [r for r in records if r['expected']]
    drivers = [r for r in records if r['driver']]
    by_caller = collections.Counter()
    for r in expected:
        by_caller[(r['caller_frames'][0][0] if r['caller_frames'] else r['caller'], r['kinds'])] += r['hits']
    print('fptrap: %d site(s): %d expected (EE-emulation numerics), %d driver (library noise), %d packed (lane padding possible), %d suspect (scalar)' % (
        len(records), len(expected), len(drivers), len(packed), len(suspects)), file=out)
    print('fptrap: scalar suspects (port or decomp code that reaches the host FPU with an exceptional operand):', file=out)
    for r in sorted(suspects, key=lambda r: -r['hits'])[:top]:
        print('  ' + describe(r) + '  [%s, %d run(s)]' % (r['prog'], r['runs']), file=out)
    if len(suspects) > top:
        print('  ... %d more' % (len(suspects) - top), file=out)
    for r in sorted(packed, key=lambda r: -r['hits'])[:top]:
        print('  packed    ' + describe(r) + '  [%s]' % r['prog'], file=out)
    for r in sorted(drivers, key=lambda r: -r['hits'])[:top]:
        print('  driver    ' + describe(r) + '  [%s]' % r['prog'], file=out)
    if by_caller:
        print('fptrap: guest/port functions that hit an expected site (clamped by the EE helpers on purpose; read these for the game-level event):', file=out)
        for (function, kinds), hits in by_caller.most_common(top):
            print('  %-9s hits=%-8d %s' % (kinds, hits, function), file=out)
    return len(suspects)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    parser.add_argument('logs', nargs='+')
    parser.add_argument('--bin')
    parser.add_argument('--expected', default=str(DEFAULT_EXPECTED))
    parser.add_argument('--json')
    parser.add_argument('--top', type=int, default=40)
    parser.add_argument('--no-fail', action='store_true')
    args = parser.parse_args(argv)
    rows = []
    for log in args.logs:
        rows += parse(Path(log).read_text(encoding='utf-8', errors='replace'))
    if not rows:
        print('fptrap: no `p4pc: fptrap: site` rows in %s: was the run made with P4PC_FPTRAP=log?' % ', '.join(args.logs), file=sys.stderr)
        return 2
    records = classify(merge(rows), Resolver(args.bin), load_expected(args.expected))
    suspects = report(records, args.top)
    if args.json:
        Path(args.json).write_text(json.dumps(records, indent=1) + '\n', encoding='utf-8')
    return 0 if args.no_fail or suspects == 0 else 1


if __name__ == '__main__':
    sys.exit(main())
