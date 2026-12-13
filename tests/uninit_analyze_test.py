#!/usr/bin/env python3
"""tools/uninit_analyze.py turns a unit's compile command into an analyzer run and keeps only the reports that name an uninitialised read."""
import argparse
import contextlib
import io
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import uninit_analyze

SOURCE = """extern void sink(int);
int f(int mode, int *out)
{
    int v;
    int w;
    if (mode == 1) {
        v = 3;
    }
    w = v + 1;
    sink(w);
    if (!out) {
        return *out;
    }
    return w;
}
"""


class UninitAnalyzeTest(unittest.TestCase):
    clang = "clang"

    def test_command_drops_the_object_and_the_optimisation(self):
        command = uninit_analyze.analyzer_command({"command": "/x/clang -I/inc -O2 -g1 -DA=1 -o a.o -c /src/a.c", "file": "/src/a.c"}, "clang")
        self.assertEqual(command[:2], ["clang", "--analyze"])
        for word in ("-o", "a.o", "-c", "-O2", "-g1"):
            self.assertNotIn(word, command)
        self.assertEqual(command[-3:], ["-I/inc", "-DA=1", "/src/a.c"])

    def test_unit_name_is_relative_to_the_mirror(self):
        self.assertEqual(uninit_analyze.unit_name("/lane/build/gen/decomp/src/Battle/x.c"), "src/Battle/x.c")

    def test_reports_keep_only_the_uninitialised_reads(self):
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp, "a.c")
            source.write_text(SOURCE, encoding="ascii")
            entry = {"command": "clang -c %s -o a.o" % source, "file": str(source), "directory": tmp}
            try:
                subprocess.run([self.clang, "--analyze", "-o", "/dev/null", str(source)], check=True, capture_output=True, cwd=tmp)
            except (OSError, subprocess.CalledProcessError) as error:
                self.skipTest("%s has no static analyzer: %s" % (self.clang, error))
            _, reports = uninit_analyze.analyze(entry, self.clang, tmp)
        checkers = [checker for _, _, checker, _ in reports]
        self.assertIn("core.UndefinedBinaryOperatorResult", checkers, reports)
        self.assertNotIn("core.NullDereference", checkers)

    def test_check_fails_on_growth_and_refresh_rewrites_the_baseline(self):
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp, "a.c")
            source.write_text(SOURCE, encoding="ascii")
            Path(tmp, "compile_commands.json").write_text(json.dumps(
                [{"command": "clang -c %s -o CMakeFiles/p4decomp.dir/a.o" % source, "file": str(source), "directory": tmp}]), encoding="utf-8")
            baseline = Path(tmp, "baseline.txt")
            base = ["--build", tmp, "--clang", self.clang, "--jobs", "1", "--baseline", str(baseline)]
            try:
                subprocess.run([self.clang, "--analyze", "-o", "/dev/null", str(source)], check=True, capture_output=True, cwd=tmp)
            except (OSError, subprocess.CalledProcessError) as error:
                self.skipTest("%s has no static analyzer: %s" % (self.clang, error))
            with contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(uninit_analyze.main(base + ["--refresh"]), 0)
                self.assertGreater(len(uninit_analyze.read_baseline(str(baseline))), 0)
                self.assertEqual(uninit_analyze.main(base + ["--check"]), 0)
                baseline.write_text("# empty\n", encoding="utf-8")
                self.assertEqual(uninit_analyze.main(base + ["--check"]), 1)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--clang", default="clang")
    parser.add_argument("--nm")
    parser.add_argument("--objdump")
    options, rest = parser.parse_known_args()
    UninitAnalyzeTest.clang = options.clang
    unittest.main(argv=[sys.argv[0]] + rest)
