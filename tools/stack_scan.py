#!/usr/bin/env python3
"""Stack-layout scan: array accesses in decomp code that MWCC's frame let pass and clang's does not.

    python tools/stack_scan.py report  --build DIR [--json FILE] [--top N]
    python tools/stack_scan.py check   --build DIR --baseline config/stack_scan_baseline.txt
    python tools/stack_scan.py refresh --build DIR --baseline config/stack_scan_baseline.txt
    python tools/stack_scan.py crashes LOG... --bin DIR [--json FILE]

Why: the decomp was matched with MWCC, whose stack frames, member order and padding differ from clang's. A write one element past a local
array lands in a neighbouring local on MWCC and is harmless; clang's frame puts something else there (or a saved register) and the
host-only corruption shows up far from its cause, or only on one target. Lockstep and the scene gates find it only when a walk happens
to read the damaged neighbour. This scan finds the access itself, in two halves:

  compile time   `-DP4_STACK_SCAN=warn` (CMake; tools/port64/unit64.py --stack-scan) compiles every rewritten mirror unit with clang's
                 array-bound diagnostics (-Warray-bounds, -Warray-bounds-pointer-arithmetic, -Wsizeof-pointer-memaccess, ...) and keeps
                 each unit's in <object>.stackscan. `report` lists them, `check` fails on any not in the reviewed baseline.
  run time       `-DP4_STACK_SCAN=trap` also compiles -fsanitize=array-bounds,local-bounds as inline traps (no runtime library: the
                 images have no sanitizer runtime). A test or scene walk that indexes past a local or member array dies with SIGILL at
                 that instruction; `crashes` reads the crash handler's rows from the logs and resolves the instruction address to
                 function and file:line (llvm-symbolizer, -g1 line tables). A scanning build is never shipped.

The baseline lists each reviewed finding as `unit|category|file:line|message`; a line is a decision (fixed in the decomp, or a false
positive with its reason after `#`). `refresh` rewrites it from a build, keeping the comment of every line that survives.
"""
import argparse
import collections
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

DIAG = re.compile(r'^(?P<file>.+?):(?P<line>\d+):(?P<col>\d+): (?P<sev>warning|error): (?P<msg>.*?) \[(?P<cat>-W[\w+-]+)\]\s*$')
UNINIT_CATEGORIES = ('-Wuninitialized', '-Wsometimes-uninitialized', '-Wreturn-type')
UNIT = re.compile(r'(?:^|/)units/(?P<unit>.+?)\.64w?\.o\.stackscan$')
ROOTS = ('/decomp/', '/gen/decomp/', '/units/')
CRASH_PROG = re.compile(r'p4pc:   instruction \d+: (\S+?)\(')
CRASH_RIP_REG = re.compile(r'p4pc:   rip=([0-9a-f]{16})')
NO_WINDOW = getattr(subprocess, 'CREATE_NO_WINDOW', 0)


def relative(path):
    path = path.replace('\\', '/')
    for root in ROOTS:
        if root in path:
            return path.split(root, 1)[1]
    return path.rsplit('/', 1)[-1]


def parse_diagnostics(text, unit):
    """Findings of one unit's compiler output: dicts with key/unit/category/where/message."""
    found = []
    for line in text.splitlines():
        m = DIAG.match(line)
        if not m or m.group('cat') in UNINIT_CATEGORIES:   # (every unit build also reports uninitialised reads for tools/uninit_guard.py)
            continue
        where = '%s:%s' % (relative(m.group('file')), m.group('line'))
        message = re.sub(r"'[^']*/(?:[^/']+)'", "'<path>'", m.group('msg'))
        found.append({'unit': unit, 'category': m.group('cat'), 'where': where, 'message': message,
                      'key': '%s|%s|%s|%s' % (unit, m.group('cat'), where, message)})
    return found


def collect(build):
    findings = []
    seen = set()
    for dirpath, _, names in os.walk(build):
        for name in names:
            if not name.endswith('.stackscan'):
                continue
            path = Path(dirpath) / name
            m = UNIT.search(path.as_posix())
            unit = m.group('unit') if m else path.name
            for f in parse_diagnostics(path.read_text(encoding='utf-8', errors='replace'), unit):
                if f['key'] not in seen:
                    seen.add(f['key'])
                    findings.append(f)
    return sorted(findings, key=lambda f: f['key'])


def load_baseline(path):
    keys, notes = [], {}
    if path and Path(path).is_file():
        for line in Path(path).read_text(encoding='utf-8').splitlines():
            if not line.strip() or line.startswith('#'):
                continue
            key, _, note = line.partition(' # ')
            keys.append(key.strip())
            if note:
                notes[key.strip()] = note.strip()
    return keys, notes


def report(findings, top=30, out=sys.stdout):
    by_category = collections.Counter(f['category'] for f in findings)
    by_unit = collections.Counter(f['unit'] for f in findings)
    print('stack_scan: %d finding(s) in %d unit(s)' % (len(findings), len(by_unit)), file=out)
    for category, n in by_category.most_common():
        print('  %-36s %d' % (category, n), file=out)
    for f in findings[:top]:
        print('  %s %s %s' % (f['where'], f['category'], f['message']), file=out)
    if len(findings) > top:
        print('  ... %d more' % (len(findings) - top), file=out)


def write_baseline(path, findings, notes):
    lines = ['# Reviewed stack_scan findings (tools/stack_scan.py check): unit|category|file:line|message, one decision per line.',
             '# Fix the decomp and drop the line, or keep it with ` # reason`. `refresh` keeps the comments of surviving lines.']
    for f in findings:
        lines.append(f['key'] + (' # ' + notes[f['key']] if f['key'] in notes else ''))
    Path(path).write_text('\n'.join(lines) + '\n', encoding='utf-8', newline='\n')


def symbolize(binary, address, base=0):
    tool = shutil.which('llvm-symbolizer') or shutil.which('llvm-symbolizer-19')
    if not tool:
        return []
    out = subprocess.run([tool, '--obj=%s' % binary, '--output-style=JSON', '--inlining', '0x%x' % (address + base)], stdout=subprocess.PIPE, text=True,
                         creationflags=NO_WINDOW).stdout
    try:
        item = json.loads(out.strip().splitlines()[0])
        return [(f.get('FunctionName', '?'), '%s:%s' % (f.get('FileName', '?'), f.get('Line', 0)))
                for f in (item[0] if isinstance(item, list) else item).get('Symbol', [])]
    except (ValueError, IndexError):
        return []


def crash_sites(text):
    """(program, instruction address) of every SIGILL the crash handler (src/platform/os/os_posix.c) reported: the trap of a failed array-bound check is `ud2`.
    The executables are linked -no-pie, so the register dump's rip is the address llvm-symbolizer wants."""
    found = []
    for block in re.split(r'(?=p4pc: CRASH signal)', text):
        if not block.startswith('p4pc: CRASH signal 4 '):
            continue
        rip = CRASH_RIP_REG.search(block)
        prog = CRASH_PROG.search(block)
        if rip:
            found.append((os.path.basename(prog.group(1)) if prog else '?', int(rip.group(1), 16)))
    return found


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    sub = parser.add_subparsers(dest='cmd', required=True)
    for name in ('report', 'check', 'refresh'):
        s = sub.add_parser(name)
        s.add_argument('--build', required=True)
        s.add_argument('--baseline', default=str(Path(__file__).resolve().parent.parent / 'config' / 'stack_scan_baseline.txt'))
        s.add_argument('--json')
        s.add_argument('--top', type=int, default=30)
    s = sub.add_parser('crashes')
    s.add_argument('logs', nargs='+')
    s.add_argument('--bin', required=True)
    s.add_argument('--json')
    args = parser.parse_args(argv)
    if args.cmd == 'crashes':
        sites = collections.Counter()
        for log in args.logs:
            sites.update(crash_sites(Path(log).read_text(encoding='utf-8', errors='replace')))
        print('stack_scan: %d distinct trap site(s) in %d crash report(s)' % (len(sites), sum(sites.values())))
        rows = []
        for (prog, address), count in sites.most_common():
            binary = next((Path(d) / prog for d, _, names in os.walk(args.bin) if prog in names), None)
            frames = symbolize(binary, address) if binary else []
            rows.append({'prog': prog, 'address': '0x%x' % address, 'count': count, 'frames': frames})
            print('  %-24s %-12s x%-3d %s' % (prog, '0x%x' % address, count, ' <- '.join('%s %s' % f for f in frames[:3]) or '(unresolved)'))
        if args.json:
            Path(args.json).write_text(json.dumps(rows, indent=1) + '\n', encoding='utf-8')
        return 1 if rows else 0
    findings = collect(args.build)
    if not findings and not any(Path(args.build).rglob('*.stackscan')):
        print('stack_scan: no .stackscan files under %s: configure with -DP4_STACK_SCAN=warn' % args.build, file=sys.stderr)
        return 2
    keys, notes = load_baseline(args.baseline)
    if args.cmd == 'report':
        report(findings, args.top)
    elif args.cmd == 'refresh':
        write_baseline(args.baseline, findings, notes)
        print('stack_scan: wrote %d finding(s) to %s' % (len(findings), args.baseline))
        return 0
    if args.json:
        Path(args.json).write_text(json.dumps(findings, indent=1) + '\n', encoding='utf-8')
    new = [f for f in findings if f['key'] not in set(keys)]
    gone = sorted(set(keys) - {f['key'] for f in findings})
    if args.cmd == 'check':
        for f in new:
            print('stack_scan: NEW %s %s: %s' % (f['category'], f['where'], f['message']))
        for key in gone:
            print('stack_scan: baseline line no longer found (fixed? drop it): %s' % key)
        print('stack_scan: %d finding(s), %d new, %d stale baseline line(s)' % (len(findings), len(new), len(gone)))
        return 1 if new else 0
    return 0


if __name__ == '__main__':
    sys.exit(main())
