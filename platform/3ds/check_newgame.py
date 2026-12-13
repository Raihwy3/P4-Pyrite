#!/usr/bin/env python3
"""Run the actual mirrored scheduler's allocation/copy states without an emulator.

Requires the native build's mirror and ABI manifest. --iso also loads the April
script from a whole or split retail disc through the production disc reader.
"""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--iso", type=Path)
args = parser.parse_args()
with tempfile.TemporaryDirectory(prefix="p4-scheduler-") as temporary:
    objects = []
    binary = Path(temporary) / "scheduler"
    env = {**os.environ, "P4_PORT64_TARGET": "--target=x86_64-linux-gnu", "P4PC_JOBS": "1"}
    for index, unit in enumerate(("src/cldScheduler.c", "src/Kosaka/Field/k_fldrc_inferred_00468d10.c")):
        obj = Path(temporary) / f"unit{index}.o"
        subprocess.run([
            sys.executable, "tools/port64/unit64.py", "build", "--root", str(ROOT),
            "--gen", "build/3ds/gen", "--unit", unit,
            "--abi", "build/3ds/g64/abi.json", "--out", str(obj), "--opt", "O1",
            "--cflag=-ffunction-sections", "--cflag=-fdata-sections",
            "--cflag=-fsanitize=undefined",
        ], cwd=ROOT, env=env, check=True)
        objects.append(str(obj))
    subprocess.run([
        os.environ.get("CC", "clang"), "-std=c11", "-D_POSIX_C_SOURCE=200809L",
        "-no-pie", "-O1", "-fsanitize=undefined", "-ffunction-sections",
        "-fdata-sections", "-Wl,--gc-sections", "-Iinclude", "-Iplatform/3ds",
        "-Isrc/platform/files", "platform/3ds/tests/scheduler_test.c",
        "platform/3ds/optional_stubs_3ds.c", *objects,
        "src/platform/files/iso9660.c", "platform/3ds/disc_3ds.c", "-o", str(binary),
    ], cwd=ROOT, check=True)
    subprocess.run([str(binary)], cwd=ROOT, check=True)
    if args.iso:
        subprocess.run([str(binary), str(args.iso.resolve())], cwd=ROOT, check=True)
