#!/usr/bin/env python3
"""Rewritten-mirror compiler flags, generation-only output and census contracts."""
from contextlib import redirect_stderr, redirect_stdout
import io
import json
import os
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "port64"))
import gen_port
import unit64


def setUpModule():
    global _cache_temp, _cache_env
    _cache_temp = tempfile.TemporaryDirectory()
    _cache_env = patch.dict(os.environ, {
        "P4PC_BUILD_CACHE_DIR": str(Path(_cache_temp.name) / "cache"),
        "P4PC_BUILD_CACHE_DISABLE": "0",
        "P4PC_BUILD_TOOLCHAIN_ID": "sha256:" + "1" * 64,
        "P4PC_BUILD_TRACE_DIR": str(Path(_cache_temp.name) / "trace"),
    })
    _cache_env.start()


def tearDownModule():
    _cache_env.stop()
    _cache_temp.cleanup()


class AutoInitTest(unittest.TestCase):
    def compile_command(self, mode, stack_scan=None):
        """Exercise the mirror path with cmd_build's complete CLI argument shape."""
        with tempfile.TemporaryDirectory() as work:
            directory = Path(work)
            original = directory / "preprocessed.i"
            original.write_text("float f(void) { float yaw; return yaw; }\n", encoding="utf-8")
            args = SimpleNamespace(gen=work, root=str(ROOT), decomp=None, unit="sample.c", out=str(directory / "sample.o"),
                                   abi=None, check=True, launcher="", clang="clang", opt="O2", auto_init=mode, keep_i=False,
                                   src=None, cflag=[], generate_only=False, stack_scan=stack_scan)
            rewritten = {"unsupported": "", "census": "", "text": original.read_text()}
            diagnostic = "sample.c:1:35: warning: variable 'yaw' is uninitialized when used here [-Wuninitialized]\n"
            with patch.object(unit64, "unit_flags", return_value=(str(original), [])), \
                    patch.object(gen_port, "read_symbols", return_value={}), \
                    patch.object(gen_port, "read_port_symbols", return_value={}), \
                    patch.object(unit64, "rewrite_outputs", return_value=(str(original), rewritten)), \
                    patch.object(unit64.subprocess, "run", return_value=SimpleNamespace(returncode=0, stderr=diagnostic)) as compiler, \
                    redirect_stderr(io.StringIO()) as stderr:
                unit64.cmd_build(args)
            self.assertFalse(Path(args.out + ".i").exists())
            retained = Path(args.out + ".uninitialized")
            self.stack_scan_file = Path(args.out + ".stackscan").read_text() if Path(args.out + ".stackscan").exists() else None
            return compiler.call_args.args[0], stderr.getvalue(), retained.read_text() if retained.exists() else None

    def test_both_modes_reach_final_compiler(self):
        for mode in ("pattern", "zero"):
            with self.subTest(mode=mode):
                command, diagnostic, retained = self.compile_command(mode)
                flag = "-ftrivial-auto-var-init=" + mode
                self.assertIn(flag, command)
                self.assertGreater(command.index(flag), command.index("-Wno-everything"))
                self.assertIn("-Wuninitialized", command)
                self.assertIn("-Wsometimes-uninitialized", command)
                self.assertIn("sample.c:1:35", diagnostic)
                self.assertIn("sample.c:1:35", retained)

    def test_stack_scan_modes(self):
        """tools/stack_scan.py: `warn` adds the array-bound diagnostics and keeps the unit's output; `trap` also compiles the checks in as inline traps."""
        command, _, _ = self.compile_command(None, "warn")
        self.assertIn("-Warray-bounds", command)
        self.assertGreater(command.index("-Warray-bounds"), command.index("-Wno-everything"))
        self.assertFalse(any(word.startswith("-fsanitize") for word in command))
        self.assertIn("sample.c:1:35", self.stack_scan_file)
        command, _, _ = self.compile_command(None, "trap")
        self.assertIn("-fsanitize=array-bounds,local-bounds", command)
        self.assertIn("-fsanitize-trap=array-bounds,local-bounds", command)
        self.assertIsNotNone(self.stack_scan_file)

    def test_shipping_default_keeps_the_code_and_retains_the_diagnostics(self):
        """No auto-init (the object code is the shipping one), but every build reports uninitialised reads and missing returns for
        tools/uninit_guard.py: the diagnostics are retained beside the object and not echoed."""
        command, diagnostic, retained = self.compile_command(None)
        self.assertFalse(any(word.startswith("-ftrivial-auto-var-init=") for word in command))
        for flag in ("-Wuninitialized", "-Wsometimes-uninitialized", "-Wreturn-type"):
            self.assertIn(flag, command)
            self.assertGreater(command.index(flag), command.index("-Wno-everything"))
        self.assertNotIn("sample.c:1:35", diagnostic)
        self.assertIn("sample.c:1:35", retained)
        self.assertNotIn("-Warray-bounds", command)
        self.assertFalse(any(word.startswith("-fsanitize") for word in command))
        self.assertIsNone(self.stack_scan_file)

    def test_generation_only_retains_source_and_census_without_compiling(self):
        with tempfile.TemporaryDirectory() as work:
            directory = Path(work)
            original = directory / "preprocessed.i"
            text = "int sample(void) { return 0; }\n"
            original.write_text(text, encoding="utf-8")
            args = SimpleNamespace(gen=work, root=str(ROOT), decomp=None, unit="sample.c", out=str(directory / "sample.c.64.o"),
                                   abi=None, check=True, launcher="", clang="clang", opt="O2", auto_init=None, keep_i=False,
                                   src=None, cflag=[], generate_only=True)
            rewritten = {"unsupported": "", "census": "pointer%20load=2\n", "text": text}
            with patch.object(unit64, "unit_flags", return_value=(str(original), [])), \
                    patch.object(gen_port, "read_symbols", return_value={}), \
                    patch.object(gen_port, "read_port_symbols", return_value={}), \
                    patch.object(unit64, "rewrite_outputs", return_value=(str(original), rewritten)) as rewrite, \
                    patch.object(unit64.subprocess, "run") as compiler:
                unit64.cmd_build(args)
            compiler.assert_not_called()
            self.assertFalse(Path(args.out).exists())
            self.assertEqual(Path(args.out + ".i").read_text(), text)
            self.assertEqual(Path(args.out + ".census").read_text(), "pointer%20load=2\n")
            self.assertEqual(rewrite.call_args.args[-1], (args.out + ".d", args.out + ".i"))

    def test_generated_census_drift_is_rejected(self):
        with tempfile.TemporaryDirectory() as work:
            directory = Path(work)
            units = directory / "units"
            units.mkdir()
            (units / "sample.c.64.o.census").write_text("abi=2\n", encoding="utf-8")
            active = directory / "active_units.txt"
            active.write_text("sample.c\n", encoding="utf-8")
            baseline = directory / "reviewed.txt"
            unit64.write_census_file(baseline, [{"major": 23, "patch": False, "units": {"sample.c": {"abi": 3}}}])
            args = SimpleNamespace(dir=str(units), census_baseline=str(baseline), census_refresh=None,
                                   clang="fixture-clang", active_units=str(active), baseline=None)
            output = io.StringIO()
            with patch.object(unit64, "clang_major", return_value=23), redirect_stdout(output), \
                    self.assertRaises(SystemExit) as error:
                unit64.cmd_report(args)
            self.assertEqual(error.exception.code, 1)
            self.assertIn("sample.c: rule abi: baseline 3, now 2", output.getvalue())

    def test_a_refresh_never_records_a_rise_in_record_without_oracle(self):
        """2026-11-04: the Android baseline was refreshed while a Bionic header conflict broke btlEffect.c's
        layout oracle (record-without-oracle 7 -> 12); every later check then accepted the broken state."""
        with tempfile.TemporaryDirectory() as work:
            directory = Path(work)
            units = directory / "units"
            units.mkdir()
            (units / "btlEffect.c.64.o.census").write_text("layout-asserts=312 record-without-oracle=12\n", encoding="utf-8")
            (units / "new.c.64.o.census").write_text("record-without-oracle=3\n", encoding="utf-8")
            baseline = directory / "android.txt"
            unit64.write_census_file(baseline, [{"major": 18, "patch": False, "units": {
                "btlEffect.c": {"layout-asserts": 345, "record-without-oracle": 7}}}])
            before = baseline.read_text(encoding="utf-8")
            args = SimpleNamespace(dir=str(units), census_baseline=None, census_refresh=str(baseline),
                                   clang="fixture-clang", active_units=None, baseline=None)
            with patch.object(unit64, "clang_major", return_value=18), redirect_stdout(io.StringIO()), \
                    self.assertRaises(SystemExit) as error:
                unit64.cmd_report(args)
            self.assertIn("btlEffect.c: record-without-oracle 7 -> 12", str(error.exception.code))
            self.assertNotIn("new.c", str(error.exception.code))   # a new unit has no earlier count to rise from
            self.assertEqual(baseline.read_text(encoding="utf-8"), before)
            (units / "btlEffect.c.64.o.census").write_text("layout-asserts=345 record-without-oracle=7\n", encoding="utf-8")
            with patch.object(unit64, "clang_major", return_value=18), redirect_stdout(io.StringIO()):
                unit64.cmd_report(args)
            self.assertIn("new.c", baseline.read_text(encoding="utf-8"))



class CensusTerminalTest(unittest.TestCase):
    def test_census_publishes_exact_comparison_once(self):
        with tempfile.TemporaryDirectory() as work:
            path = Path(work) / "census.json"
            env = {"P4PC_CENSUS_RECORD": str(path), "P4PC_CENSUS_TEST_ID": "census_macos_arm64",
                   "P4PC_CENSUS_SCOPE": "macos-arm64"}
            with patch.dict(os.environ, env):
                unit64.publish_census_record({"a": 1}, {"a": 2}, ["a"])
                record = json.loads(path.read_text())
                self.assertEqual((record["outcome"], record["test"], record["scope"], record["drift_count"]),
                                 ("candidate_fail", "census_macos_arm64", "macos-arm64", 1))
                self.assertNotEqual(record["baseline_sha256"], record["observed_sha256"])
                with self.assertRaises(FileExistsError):
                    unit64.publish_census_record({"a": 1}, {"a": 1}, [])
                self.assertEqual(json.loads(path.read_text()), record)

    def test_census_rejects_mismatched_identity(self):
        with tempfile.TemporaryDirectory() as work, patch.dict(os.environ, {
                "P4PC_CENSUS_RECORD": str(Path(work) / "census.json"),
                "P4PC_CENSUS_TEST_ID": "census_macos_arm64", "P4PC_CENSUS_SCOPE": "macos-x86_64"}):
            with self.assertRaises(ValueError):
                unit64.publish_census_record({}, {}, [])


if __name__ == "__main__":
    unittest.main()
