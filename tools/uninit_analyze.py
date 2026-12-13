#!/usr/bin/env python3
"""Path-sensitive audit for reads of uninitialised memory in the mirrored PS2 sources: the clang static analyzer over every unit of
the i386 mirror (`p4decomp`) of a configured build, with only the checkers that name such a read.

tools/uninit_guard.py (the build-time check) sees what the compiler front end proves: a local read before any assignment, or on a
path that skips every assignment. The analyzer follows paths through calls and loops and also reports reads of array elements and
struct members that were only partly written; it has false positives where the matching C fills an array through a loop or a
helper the analyzer cannot see. docs/ub_audit.md lists what each report was found to be. The reviewed counts live in
config/uninit_analyzer_baseline.txt (`unit TAB checker TAB sites`); --check fails when a unit reports more than its baseline.

usage: uninit_analyze.py --build <build dir with compile_commands.json> [--clang clang] [--jobs N] [--check] [--refresh]
"""
import argparse
import collections
import concurrent.futures
import json
import os
import re
import shlex
import subprocess
import sys

CHECKERS = ",".join((
    "core.uninitialized.Assign", "core.uninitialized.Branch", "core.uninitialized.UndefReturn", "core.uninitialized.ArraySubscript",
    "core.UndefinedBinaryOperatorResult", "core.CallAndMessage"))
WANTED = frozenset(CHECKERS.split(","))
REPORT = re.compile(r"^(?P<file>.+?):(?P<line>\d+):(?P<col>\d+): warning: (?P<msg>.*) \[(?P<checker>core\.[A-Za-z.]+)\]$")
# a null function pointer or an arity mismatch is CallAndMessage's business, not an uninitialised read
NOT_UNINITIALISED = re.compile(r"null|fewer|dereference", re.I)
BASELINE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "config", "uninit_analyzer_baseline.txt")


def analyzer_command(entry, clang):
    """The unit's own compile command turned into an analyzer run: no object, no optimisation, the checkers above."""
    words = shlex.split(entry["command"])
    out = [clang, "--analyze", "-Xanalyzer", "-analyzer-checker=" + CHECKERS]
    skip = False
    for word in words[1:]:
        if skip:
            skip = False
        elif word == "-o":
            skip = True
        elif word in ("-c", "-g1", "-g") or word.startswith("-O") or word.startswith("-Wno-error"):
            continue
        else:
            out.append(word)
    return out


def analyze(entry, clang, directory):
    process = subprocess.run(analyzer_command(entry, clang) + ["-o", os.devnull], cwd=directory, capture_output=True, text=True, errors="replace")
    reports = []
    for line in process.stderr.splitlines():
        m = REPORT.match(line)
        # (the analyzer's default checkers - null dereference, shifts, dead stores - report too; they are not this tool's business)
        if m and m.group("checker") in WANTED and not NOT_UNINITIALISED.search(m.group("msg")):
            reports.append((m.group("file"), int(m.group("line")), m.group("checker"), m.group("msg")))
    return entry["file"], reports


def unit_name(path):
    path = path.replace("\\", "/")
    index = path.rfind("/decomp/")
    return path[index + len("/decomp/"):] if index >= 0 else path


def read_baseline(path):
    baseline = {}
    if os.path.exists(path):
        with open(path, encoding="utf-8") as rows:
            for row in rows:
                if row.strip() and not row.startswith("#"):
                    unit, checker, sites = row.rstrip(chr(10)).split(chr(9))
                    baseline[(unit, checker)] = int(sites)
    return baseline


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--build", required=True)
    parser.add_argument("--clang", default="clang")
    parser.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) - 1))
    parser.add_argument("--baseline", default=BASELINE)
    parser.add_argument("--check", action="store_true", help="fail when a unit reports more sites of a checker than its baseline row")
    parser.add_argument("--refresh", action="store_true", help="rewrite the baseline from this run (review the diff)")
    args = parser.parse_args(argv)
    with open(os.path.join(args.build, "compile_commands.json"), encoding="utf-8") as commands:
        entries = [e for e in json.load(commands) if "CMakeFiles/p4decomp.dir" in e["command"]]
    if not entries:
        print("uninit_analyze: no p4decomp units in compile_commands.json", file=sys.stderr)
        return 2
    counts = collections.Counter()
    sites = collections.defaultdict(list)
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        for file, reports in pool.map(lambda e: analyze(e, args.clang, e.get("directory", args.build)), entries):
            for path, line, checker, message in reports:
                key = (unit_name(path), checker)
                counts[key] += 1
                sites[key].append((line, message))
    for key in sorted(counts):
        print("uninit_analyze: %s %s x%d (first: line %d: %s)" % (key[0], key[1], counts[key], *sites[key][0]))
    print("uninit_analyze: %d report(s) in %d unit/checker pair(s) over %d units" % (sum(counts.values()), len(counts), len(entries)))
    if args.refresh:
        with open(args.baseline, "w", encoding="utf-8", newline="") as out:
            out.write("# clang static analyzer reports of the mirrored sources that were reviewed (docs/ub_audit.md): unit TAB checker TAB sites\n")
            for key in sorted(counts):
                out.write(chr(9).join((key[0], key[1], str(counts[key]))) + chr(10))
        return 0
    if args.check:
        baseline = read_baseline(args.baseline)
        worse = [(key, counts[key], baseline.get(key, 0)) for key in sorted(counts) if counts[key] > baseline.get(key, 0)]
        for key, found, allowed in worse:
            print("uninit_analyze: %s %s: %d site(s), %d reviewed: initialise the local (config/mirror_fixes.txt) or review it into %s"
                  % (key[0], key[1], found, allowed, os.path.basename(args.baseline)))
        return 1 if worse else 0
    return 0


if __name__ == "__main__":
    sys.exit(main())
