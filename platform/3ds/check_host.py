#!/usr/bin/env python3
"""Exercise the actual 3DS CPU geometry and split-disc implementations on the host."""
from pathlib import Path
import os
import subprocess
import tempfile
ROOT = Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(prefix="p4-3ds-") as temp:
    subprocess.run(["python3", "platform/3ds/touch_font.py", str(Path(temp) / "touch_font.h")],
                   cwd=ROOT, check=True)
    for name in ("touch_ui", "geometry", "disc", "backend", "optional", "audio", "im2d_state"):
        binary = Path(temp) / name
        subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-g", "-O1",
                        "-fsanitize=address,undefined", "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections", "-fno-omit-frame-pointer",
                        *([f"-I{temp}", "-DP4_GUEST_RELOC=1", "-Iplatform/3ds/include"] if name == "touch_ui" else []),
                        *(["-Itests/3ds_audio_mock"] if name == "audio" else []),
                        "-Itests/3ds_mock", "-Isrc/platform/sound", "-Iplatform/3ds", "-Isrc/render", "-Iinclude",
                        f"platform/3ds/tests/{name}_test.c",
                        *([] if name in ("audio", "touch_ui") else ["platform/3ds/gl_stub_3ds.c", "platform/3ds/geometry_3ds.c", "src/render/p4gl_state.c"] if name in ("backend", "im2d_state") else ["platform/3ds/optional_stubs_3ds.c"] if name == "optional" else [f"platform/3ds/{name}_3ds.c"]),
                        "-lm", "-o", str(binary)], cwd=ROOT, check=True)
        subprocess.run([str(binary), temp], cwd=ROOT, check=True,
                       env={**os.environ, "ASAN_OPTIONS": "detect_leaks=0"})
        print(f"{name} checks passed", flush=True)
    for name in ("skin_fast", "skin_pose", "heap"):
        binary = Path(temp) / name
        subprocess.run([os.environ.get("CC", "cc"), "-O2", "-ffp-contract=off",
                        "-fsanitize=address,undefined", "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections",
                        "-Iinclude", "-Isrc/render", "-Isrc/platform",
                        f"platform/3ds/tests/{name}_test.c", "-lm", "-o", str(binary)], cwd=ROOT, check=True)
        subprocess.run([str(binary)], cwd=ROOT, check=True,
                       env={**os.environ, "ASAN_OPTIONS": "detect_leaks=0"})
    subprocess.run(["python3", "platform/3ds/tests/prepare_test.py"], cwd=ROOT, check=True)

    subprocess.run(["python3", "platform/3ds/tests/atomic_shader_test.py"], cwd=ROOT, check=True)
