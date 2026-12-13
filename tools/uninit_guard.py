#!/usr/bin/env python3
"""Fail the build when a mirrored PS2 function reads an uninitialised local, or can end without a return value, that config/uninit_expected.txt does not explain.

The matching-C sources contain reads of locals that were never assigned (register-allocation filler such as
`if (!new_var2 && ...) {}`, `ret++; ret--;`, or a value the PS2 left in a register). MWCC compiled them to harmless
loads; clang treats the read as undefined behaviour and may delete or arbitrarily fold every path that depends on it
(public issue 20: the whole body of shdPersonaEnterCloseState was deleted and the Velvet Room Compendium crashed).

A function that ends without `return value` hands the caller whatever the register holds (the PS2 leaves its last value in v0, the
port's x86-64/arm64 code returns an undefined one): the same class of difference, reported by -Wreturn-type.

Every mirror64 unit is compiled with -Wuninitialized -Wsometimes-uninitialized -Wreturn-type and
tools/port64/unit64.py keeps the diagnostics next to the object (`<unit>.64.o.uninitialized`). (-Wconditional-uninitialized is not enabled: it reports every `if (a) x = 1; if (b) use(x);` pair the compiler
cannot correlate, 140 sites; docs/ub_audit.md.) This tool collects them,
names each by (unit, variable, warning) and compares the set with config/uninit_expected.txt:

    <unit> TAB <variable> TAB <warning> TAB <sites> TAB <reason>   (variable is - for a missing return)

A warning that is not listed (or more sites than listed) fails the build. The fix is a config/mirror_fixes.txt row (or an edit of the override) that
initialises the local, `[host UB] ...`; list it here only when the read is proven harmless, with the reason. A listed
entry that no longer warns is reported (a note, not a failure: the Linux, Windows, Android and macOS builds see slightly
different sets).

usage: uninit_guard.py --units-dir <gen>/obj64/units --gen <gen> --expected config/uninit_expected.txt [--strict-stale]
       uninit_guard.py --units-dir D --gen G --expected F --list      print every warning as an expected-file row
"""
import argparse
import os
import re
import sys

WARNING = re.compile(r"^(?P<file>.+?):(?P<line>\d+):(?P<col>\d+): warning: (?P<msg>.*) \[(?P<flag>-W(?:[a-z-]*uninitialized|return-type))\]\s*$")
VARIABLE = re.compile(r"(?:variable|field) '([^']+)'")
SUFFIX = ".uninitialized"


def mirror_path(path):
    """The path of a diagnostic relative to the mirror (`src/...` or `include/...`)."""
    path = path.replace("\\", "/")
    index = path.rfind("/decomp/")
    return path[index + len("/decomp/"):] if index >= 0 else path


class Sources:
    """Mirror sources, to name the function around a diagnostic's line."""

    def __init__(self, gen):
        self.gen = gen
        self.cache = {}

    def lines(self, rel):
        if rel not in self.cache:
            try:
                with open(os.path.join(self.gen, "decomp", rel), encoding="utf-8", errors="replace") as source:
                    self.cache[rel] = source.read().split("\n")
            except OSError:
                self.cache[rel] = None
        return self.cache[rel]

    def function(self, rel, line):
        """The name of the function whose body contains `line` (1-based): the nearest `{` in column 0 above it names the header."""
        text = self.lines(rel)
        if not text or line > len(text):
            return "?"
        i = line - 1
        while i > 0 and not (text[i].startswith("{") or (text[i][:1].isalpha() and "(" in text[i] and text[i].rstrip().endswith("{"))):
            i -= 1
        header = i
        if text[i].startswith("{"):
            header = i - 1
            while header > 0 and not text[header].strip():
                header -= 1
        names = re.findall(r"([A-Za-z_]\w*)\s*\(", text[header])
        return names[0] if names else "?"


def collect(units_dir, gen):
    """{(unit, variable, warning): [(function, line), ...]} over every `.uninitialized` file below units_dir. The function is the
    nearest one above the diagnostic's line: the rewritten mirror shifts lines by a few, so it is information, not part of the key."""
    sources = Sources(gen)
    found = {}
    for directory, _, files in os.walk(units_dir):
        for name in sorted(files):
            if not name.endswith(SUFFIX):
                continue
            with open(os.path.join(directory, name), encoding="utf-8", errors="replace") as text:
                for raw in text:
                    m = WARNING.match(raw.rstrip())
                    if not m:
                        continue
                    rel = mirror_path(m.group("file"))
                    line = int(m.group("line"))
                    variable = VARIABLE.search(m.group("msg"))
                    key = (rel, variable.group(1) if variable else "-", m.group("flag"))
                    site = (sources.function(rel, line), line)
                    if site not in found.setdefault(key, []):
                        found[key].append(site)
    return found


def read_expected(path):
    """{(unit, variable, warning): (count, reason)}"""
    expected = {}
    if not os.path.exists(path):
        return expected
    with open(path, encoding="utf-8") as listing:
        for number, row in enumerate(listing, 1):
            row = row.rstrip(chr(10))
            if not row.strip() or row.startswith("#"):
                continue
            parts = row.split(chr(9))
            if len(parts) != 5 or not all(p.strip() for p in parts) or not parts[3].isdecimal():
                raise SystemExit("%s:%d: expected unit<TAB>variable<TAB>warning<TAB>sites<TAB>reason" % (path, number))
            expected[tuple(parts[:3])] = (int(parts[3]), parts[4])
    return expected


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--units-dir", required=True)
    parser.add_argument("--gen", required=True, help="the build's generated directory (holds decomp/, the mirror)")
    parser.add_argument("--expected", required=True)
    parser.add_argument("--strict-stale", action="store_true", help="also fail on listed entries that no longer warn")
    parser.add_argument("--list", action="store_true", help="print every warning as an expected-file row and exit 0")
    parser.add_argument("--warn-only", action="store_true", help="report and exit 0 (a toolchain no lane has verified: macOS)")
    args = parser.parse_args(argv)
    found = collect(args.units_dir, args.gen)
    if args.list:
        for key in sorted(found):
            print(chr(9).join(key + (str(len(found[key])), "TODO: reason (" + ", ".join(sorted({f for f, _ in found[key]})) + ")")))
        return 0
    expected = read_expected(args.expected)
    bad = []
    for key in sorted(found):
        allowed = expected.get(key, (0, ""))[0]
        if len(found[key]) > allowed:
            bad.append(key)
            sites = ", ".join("%s line %d" % site for site in found[key][:6])
            print("uninit_guard: %s: %s %s at %d site(s), %d explained (%s): clang treats an uninitialised read as undefined and may delete the "
                  "code behind it, and a missing return hands the caller an undefined value. Initialise the local with a [host UB] row in "
                  "config/mirror_fixes.txt (or in the override), or list it in %s with the reason"
                  % (key[0], "reads uninitialised" if key[2] != "-Wreturn-type" else "has a function ending without a return,",
                     key[1] if key[1] != "-" else "(-Wreturn-type)", len(found[key]), allowed, sites, os.path.basename(args.expected)))
    stale = sorted(key for key in expected if len(found.get(key, [])) < expected[key][0])
    for key in stale:
        print("uninit_guard: note: %s lists %d site(s) of %s %s %s but the build reports %d" % (os.path.basename(args.expected), expected[key][0], *key,
                                                                                           len(found.get(key, []))))
    if bad or (stale and args.strict_stale):
        print("uninit_guard: %d unexplained warning kind(s)%s" % (len(bad), "; %d stale entr(y/ies)" % len(stale) if stale and args.strict_stale else ""))
        return 0 if args.warn_only else 1
    print("uninit_guard: %d warning kind(s), all explained by %s" % (len(found), os.path.basename(args.expected)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
