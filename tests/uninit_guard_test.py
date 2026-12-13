#!/usr/bin/env python3
"""tools/uninit_guard.py names every uninitialised read and missing return of the mirror, and fails on the ones no row of
config/uninit_expected.txt explains. The test compiles the shapes of public issue 20 with the flags tools/port64/unit64.py uses."""
import argparse
import contextlib
import io
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "port64"))
import uninit_guard
import unit64

# shdPersonaEnterCloseState's shape (a filler read of a never-assigned local), shdPersonaDrawSlidingPanels' (a value assigned
# on one path), an assert-default switch and a function that ends without its return.
SOURCE = """extern void sink(int);
int filler(unsigned char *task)
{
    unsigned char *new_var2;
    int flags;
    if ((((!new_var2) && (!new_var2)) && (!new_var2)) != 0) {
    }
    flags = *(int *)(task + 0x534);
    sink(flags);
    return flags;
}

float panels(int flag, float x)
{
    float f25;
    if (flag & 0x10000) {
        f25 = 1.0f - x;
    }
    return 135.0f + 516.0f * f25;
}

int pick(int mode)
{
    int table;
    switch (mode) {
    case 0:
        table = 4;
        break;
    case 1:
        table = 8;
        break;
    default:
        sink(mode);
        break;
    }
    return table;
}

int noreturn_value(int a)
{
    sink(a);
}
"""


class UninitGuardTest(unittest.TestCase):
    clang = "clang"

    def build_tree(self, tmp, source=SOURCE):
        """gen/decomp/src/unit.c plus the diagnostics of compiling it the way unit64 does: gen/obj64/units/src/unit.c.64.o.uninitialized."""
        gen = Path(tmp, "gen")
        (gen / "decomp" / "src").mkdir(parents=True)
        unit = gen / "decomp" / "src" / "unit.c"
        unit.write_text(source, encoding="ascii")
        units = gen / "obj64" / "units" / "src"
        units.mkdir(parents=True)
        compiled = subprocess.run([self.clang, "--target=x86_64-linux-gnu", "-O2", "-Wno-everything", *unit64.UNINIT_WARNINGS, "-c", str(unit),
                                   "-o", str(units / "unit.c.64.o")], capture_output=True, text=True)
        self.assertEqual(compiled.returncode, 0, compiled.stderr)
        (units / "unit.c.64.o.uninitialized").write_text(compiled.stderr, encoding="utf-8")
        return gen

    def keys(self, gen):
        return sorted(uninit_guard.collect(str(gen / "obj64" / "units"), str(gen)))

    def test_every_class_is_found_with_its_function_and_variable(self):
        with tempfile.TemporaryDirectory() as tmp:
            keys = self.keys(self.build_tree(tmp))
        self.assertIn(("src/unit.c", "new_var2", "-Wuninitialized"), keys)
        self.assertIn(("src/unit.c", "f25", "-Wsometimes-uninitialized"), keys)
        self.assertIn(("src/unit.c", "table", "-Wsometimes-uninitialized"), keys)
        self.assertIn(("src/unit.c", "-", "-Wreturn-type"), keys)
        with tempfile.TemporaryDirectory() as tmp:
            found = uninit_guard.collect(str(self.build_tree(tmp) / "obj64" / "units"), str(Path(tmp) / "gen"))
        self.assertEqual([function for function, _ in found[("src/unit.c", "new_var2", "-Wuninitialized")]], ["filler"])
        self.assertEqual([function for function, _ in found[("src/unit.c", "-", "-Wreturn-type")]], ["noreturn_value"])

    def run_guard(self, gen, expected, *extra):
        with contextlib.redirect_stdout(io.StringIO()) as output:
            code = uninit_guard.main(["--units-dir", str(gen / "obj64" / "units"), "--gen", str(gen), "--expected", str(expected), *extra])
        return code, output.getvalue()

    def test_unexplained_warning_fails_and_listing_explains_it(self):
        with tempfile.TemporaryDirectory() as tmp:
            gen = self.build_tree(tmp)
            expected = Path(tmp, "expected.txt")
            expected.write_text("# nothing explained\n", encoding="utf-8")
            code, output = self.run_guard(gen, expected)
            self.assertEqual(code, 1)
            self.assertIn("src/unit.c: reads uninitialised new_var2", output)
            self.assertIn("config/mirror_fixes.txt", output)
            self.assertEqual(self.run_guard(gen, expected, "--warn-only")[0], 0)
            # the listing is a valid expected file once the reasons are filled in
            with contextlib.redirect_stdout(io.StringIO()) as listing:
                self.assertEqual(uninit_guard.main(["--units-dir", str(gen / "obj64" / "units"), "--gen", str(gen), "--expected", str(expected), "--list"]), 0)
            expected.write_text("".join(line.replace("TODO: reason", "reviewed: harmless in the test") + "\n" for line in listing.getvalue().splitlines()), encoding="utf-8")
            code, output = self.run_guard(gen, expected)
            self.assertEqual(code, 0, output)
            self.assertIn("all explained", output)

    def test_stale_entry_is_a_note_unless_strict(self):
        with tempfile.TemporaryDirectory() as tmp:
            gen = self.build_tree(tmp, "int ok(int a) { return a; }\n")
            expected = Path(tmp, "expected.txt")
            expected.write_text("src/unit.c\tx\t-Wuninitialized\t1\tused to warn\n", encoding="utf-8")
            code, output = self.run_guard(gen, expected)
            self.assertEqual(code, 0)
            self.assertIn("but the build reports 0", output)
            self.assertEqual(self.run_guard(gen, expected, "--strict-stale")[0], 1)

    def test_fixed_source_is_silent(self):
        fixed = SOURCE.replace("unsigned char *new_var2;", "unsigned char *new_var2 = 0;").replace("float f25;", "float f25 = 0.0f;") \
            .replace("int table;", "int table = 0;").replace("sink(a);\n}", "sink(a);\n    return 0;\n}")
        with tempfile.TemporaryDirectory() as tmp:
            self.assertEqual(self.keys(self.build_tree(tmp, fixed)), [])

    def test_malformed_expected_row_is_refused(self):
        with tempfile.TemporaryDirectory() as tmp:
            expected = Path(tmp, "expected.txt")
            expected.write_text("src/unit.c\tv\t-Wuninitialized\t1\n", encoding="utf-8")
            with self.assertRaises(SystemExit):
                uninit_guard.read_expected(str(expected))

    def test_committed_expected_file_parses_and_every_row_has_a_reason(self):
        rows = uninit_guard.read_expected(str(ROOT / "config" / "uninit_expected.txt"))
        for key, (sites, reason) in rows.items():
            self.assertGreater(len(reason.strip()), 20, key)
            self.assertGreater(sites, 0, key)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--clang", default="clang")
    parser.add_argument("--nm")  # the zig tool graph passes the CRT tools' triple of arguments
    parser.add_argument("--objdump")
    options, rest = parser.parse_known_args()
    UninitGuardTest.clang = options.clang
    unittest.main(argv=[sys.argv[0]] + rest)
