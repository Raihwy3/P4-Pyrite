#!/usr/bin/env python3
"""Parallel New 3DS (ARMv6K hard-float, relocatable guest RAM) build driver for P4PyriteCTR.

Stages:
  1. mirror  - gen_port.py units + gen_port.py mirror into build/3ds/gen
  2. abi     - unit64.py abi across all 1206 mirrored decomp units + unit64.py merge -> abi.json
  3. decomp  - unit64.py build across all 1206 mirrored decomp units -> build/3ds/g64/units/*.o
  4. port    - compile p4port + p4portee + platform/3ds C files -> build/3ds/port/*.o
  5. link    - gen_port.py tables --ptr64 + arm-none-eabi-gcc link -> P4PyriteCTR.elf / .3dsx
"""
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path
import argparse
import hashlib
import json
import os
import shlex
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[2]
DK = Path(os.environ.get("DEVKITPRO", "/opt/devkitpro"))
DEVKITARM_BIN = DK / "devkitARM/bin"
DEVKITARM_INC = DK / "devkitARM/arm-none-eabi/include"
LIBCTRU_INC = DK / "libctru/include"
LIBCTRU_LIB = DK / "libctru/lib"
TOOLS_BIN = DK / "tools/bin"

BUILD = ROOT / "build/3ds"
GEN = BUILD / "gen"
G64 = BUILD / "g64"
ABI_DIR = G64 / "abi"
UNITS_OUT = G64 / "units"
PORT_OUT = BUILD / "port"
ABI_JSON = G64 / "abi.json"
FFMPEG = BUILD / "ffmpeg/install"
OPENDSP = ROOT / "platform/3ds/vendor/OpenDSP/library"

TARGET_FLAGS = [
    "--target=armv6k-none-eabihf",
    "-mcpu=mpcore",
    "-mfloat-abi=hard",
    "-fno-math-errno",
    "-fsigned-char",
    "-DP4_GUEST_RELOC=1",
    "-D__3DS__",
    "-isystem", str(DEVKITARM_INC),
]

PORT_BASE_SRCS = [
    # Core & guest runtime
    "src/crt.c",
    "src/image.c",
    "src/vu0.c",
    "src/platform/guest.c",
    "src/platform/ee_float.c",
    "src/platform/ps2_kernel.c",
    "src/platform/kernel_init.c",
    "src/platform/kernel_heap.c",
    "src/platform/kernel_thread.c",
    "src/platform/cri_asm_callees.c",
    "src/platform/rx_heap_realloc.c",
    "src/platform/ps2_libc.c",
    "src/platform/ee_bytes.c",
    "src/platform/ps2_dma.c",
    # Shell / config / dt / diag / pad
    "src/platform/config/p4cfg.c",
    "src/platform/config/game_mode.c",
    "src/platform/dt.c",
    "src/platform/dt_core.c",
    "src/platform/diag/p4diag.c",
    "src/platform/diag/p4latency.c",
    "src/platform/diag/p4latency_install.c",
    "src/platform/diag/p4report.c",
    "src/platform/pad/ps2_pad.c",
    "src/platform/pad/walk_script.c",
    "src/platform/nav_probe.c",
    "src/platform/gport.c",
    # Files / VFS / ISO / ADXF / ROFS
    "src/platform/files/vfs.c",
    "src/platform/files/iso9660.c",
    "src/platform/files/io_worker.c",
    "src/platform/files/sce_file.c",
    "src/platform/files/sce_cdvd.c",
    "src/platform/files/sce_adxf.c",
    "src/platform/files/adxf_partition.c",
    "src/platform/files/adxf_fsvr.c",
    "src/platform/files/rofs_host.c",
    "src/platform/files/sce_rofs.c",
    # Memcard
    "src/platform/memcard/ps2_memcard.c",
    # Sound
    "src/platform/sound/ps2_sndcom.c",
    "src/platform/sound/p4snd_mixer.c",
    "src/platform/sound/p4snd_reverb.c",
    "src/platform/sound/axrna.c",
    "src/platform/sound/sdr.c",
    "src/platform/sound/sdr_mem.c",
    "src/platform/sound/spu_pitch.c",
    "src/platform/sound/hd_bank.c",
    "src/platform/sound/vag.c",
    "src/platform/sound/movie_audio.c",
    # RenderWare port helpers
    "src/platform/ps2_fpbit.c",
    "src/platform/rw_device_handle.c",
    "src/platform/rw_frame_register.c",
    "src/platform/rw_plugin_constructors.c",
    "src/platform/rw_freelist_thunks.c",
    "src/platform/rw_device_register.c",
    "src/platform/gc_compat.c",
    "src/platform/rw_p2_stalac.c",
    "src/platform/cdvd_device.c",
    "src/platform/rw_image_stream.c",
    # Drivers / harnesses
    "src/platform/battle_harness.c",
    "src/platform/battle_trace.c",
    "src/platform/shuffle_harness.c",
    "src/platform/menu_harness.c",
    "src/platform/newgame_gate.c",
    "src/platform/title_driver.c",
    "src/platform/battle_driver.c",
    "src/platform/profile.c",
    "src/platform/state_dump.c",
    # Soft-double & EE libc
    "src/platform/ee_heap.c",
    "src/platform/ee_dfloat.c",
    "src/platform/ee_dlibm.c",
    "src/platform/ee_decimal.c",
    "src/platform/ee_dtoa.c",
    "src/platform/ee_printf.c",
    "src/platform/ee_strtod.c",
    "src/platform/ee_scanf.c",
    # OS restart helper
    "src/platform/os/restart.c",
    # Movie: native MPEG-2 and ADX decoders on minimal static FFmpeg
    "src/movie/sfmpvp.c",
    "src/movie/mpeg2_dec.c",
    "src/movie/adx_dec.c",
    "src/movie/movie_upload.c",
    "src/movie/mwply.c",
    "src/movie/sfd_demux.c",
    "src/platform/sfd_condition_guard.c",
    # PNG / miniz
    "src/viewer/p4png.c",
    "third_party/miniz/miniz.c",
    "third_party/miniz/miniz_tdef.c",
    # Renderer (minus p4gl_gl.c and p4gl_context.c replaced by gl_stub_3ds.c)
    "src/render/p4gl_atomic.c",
    "src/render/p4gl_camera.c",
    "src/render/p4gl_device.c",
    "src/render/p4gl_rt.c",
    "src/render/p4gl_profile.c",
    "src/render/p4gl_im2d.c",
    "src/render/p4gl_image.c",
    "src/render/p4gl_im3d.c",
    "src/render/p4gl_mdleffect.c",
    "src/render/p4gl_native.c",
    "src/render/p4gl_nativetex.c",
    "src/render/p4gl_ptank.c",
    "src/render/p4gl_raster.c",
    "src/render/p4gl_yuv.c",
    "src/render/p4gl_readback.c",
    "src/render/p4gl_state.c",
    "src/render/p4tmx.c",
    "src/render/p4gl_golden.c",
    # p4portee (hand-written natives)
    "src/cri/aixp.c",
    "src/cri/acs.c",
    "src/cri/cri_glue.c",
    "src/platform/rw_skin_callees.c",
    "src/platform/rw_rtanim.c",
    "src/platform/rw_rtanim_record.c",
    "src/platform/rw_normalize2.c",
    "src/platform/rw_normalize3.c",
    "src/platform/rw_skytran.c",
    "src/platform/ee_libm.c",
    # Content digest
    "src/platform/content_digest.c",
    # 3DS platform replacements
    "platform/3ds/os_3ds.c",
    "platform/3ds/disc_3ds.c",
    "platform/3ds/pad_3ds.c",
    "platform/3ds/audio_ndsp_3ds.c",
    "platform/3ds/citro3d_p4.c",
    "platform/3ds/vendor/PICASR/fsr3ds.c",
    "platform/3ds/geometry_3ds.c",
    "platform/3ds/gl_stub_3ds.c",
    "platform/3ds/main_3ds.c",
    "platform/3ds/settings_3ds.c",
    "platform/3ds/touch_ui.c",
]

HOT_O3_SOURCES = {
    "platform/3ds/citro3d_p4.c",
    "platform/3ds/geometry_3ds.c",
    "platform/3ds/audio_ndsp_3ds.c",
    "src/render/p4gl_atomic.c",
    "src/render/p4gl_im2d.c",
    "src/render/p4gl_raster.c",
    "src/platform/sound/p4snd_mixer.c",
}


def fingerprint(paths, options=()):
    digest = hashlib.sha256(repr(options).encode())
    for path in sorted(set(paths)):
        digest.update(str(path.relative_to(ROOT) if path.is_relative_to(ROOT) else path).encode())
        digest.update(path.read_bytes())
    return digest.hexdigest()


def mirror_fingerprint():
    paths = [ROOT / "tools/gen_port.py"]
    for directory in ("decomp/src", "decomp/include", "decomp/config", "overrides", "config"):
        paths.extend(p for p in (ROOT / directory).rglob("*") if p.is_file())
    return fingerprint(paths)


def compile_fingerprint(clang, opt):
    paths = [Path(__file__), ROOT / "platform/3ds/touch_font.py", ROOT / "platform/3ds/p4pyrite_font.json",
             ROOT / "platform/3ds/field_hud.rgba.z", ROOT / "platform/3ds/lcd_type.json"]
    paths.extend((ROOT / "include").rglob("*.h"))
    paths.extend((ROOT / "src").rglob("*.h"))
    paths.extend((GEN / "decomp/include").rglob("*.h"))
    paths.extend(LIBCTRU_INC.rglob("*.h"))
    paths.extend(DEVKITARM_INC.rglob("*.h"))
    paths.extend((ROOT / "platform/3ds").rglob("*.h"))
    paths.extend((ROOT / "tools/port64").rglob("*.py"))
    version = subprocess.check_output([clang, "--version"], text=True)
    return fingerprint(paths, (TARGET_FLAGS, port_common_inc_def_flags(), opt, sorted(HOT_O3_SOURCES), version))


def get_port_sources():
    srcs = list(PORT_BASE_SRCS)
    for p in sorted((ROOT / "src/cri").glob("*.c")):
        rel = p.relative_to(ROOT).as_posix()
        if rel not in srcs:
            srcs.append(rel)
    return srcs


def port64_env():
    env = os.environ.copy()
    env["P4_PORT64_TARGET"] = " ".join(shlex.quote(x) for x in TARGET_FLAGS)
    return env


def read_units():
    units = []
    prefix = str((GEN / "decomp").resolve()) + os.sep
    for line in (GEN / "units.txt").read_text().splitlines():
        path, _, _ = line.partition("|")
        norm = str(Path(path).resolve())
        if not norm.startswith(prefix):
            raise RuntimeError(f"unexpected unit path in units.txt: {norm}")
        units.append(norm[len(prefix):])
    return units


def run_step(cmd, env=None):
    p = subprocess.run(cmd, env=env, capture_output=True, text=True, errors="replace")
    return p.returncode, p.stdout, p.stderr


def stage_mirror():
    GEN.mkdir(parents=True, exist_ok=True)
    for subcmd, extra in [
        ("units", ["--rw-clean", ""]),
        ("mirror", []),
    ]:
        cmd = [
            sys.executable, str(ROOT / "tools/gen_port.py"), subcmd,
            "--decomp", str(ROOT / "decomp"),
            "--build", str(GEN),
            *extra,
        ]
        print(f"[mirror] running gen_port.py {subcmd}...", flush=True)
        rc, out, err = run_step(cmd)
        if out.strip():
            print(out.strip(), flush=True)
        if rc != 0:
            sys.stderr.write(err)
            sys.exit(rc)

    # ARM EABI va_list is a struct (__va_list), not a pointer: pass &args in fclBankLogf.
    fcl = GEN / "decomp/src/Event/Fcl/fclBankManager.c"
    if fcl.exists():
        txt = fcl.read_text()
        old = "vprintf(fmt, (s32 *)args);"
        new = "vprintf(fmt, (s32 *)&args);\n    va_end(args);"
        if old in txt:
            fcl.write_text(txt.replace(old, new, 1))


def port_common_inc_def_flags():
    return [
        *(["-DP4_3DS_SSAA=1"] if os.environ.get("P4_3DS_SSAA") == "1" else []),
        *(["-DP4_3DS_BATTLE_TRACE=1"] if os.environ.get("P4_3DS_BATTLE_TRACE") == "1" else []),
        "-DP4_PC=1",
        "-DP4SND_HEADLESS=1",
        "-DP4PC_GLES=1",
        f"-I{BUILD}",
        f"-I{FFMPEG / 'include'}",
        f"-I{OPENDSP / 'include'}",
        f"-I{ROOT / 'include'}",
        f"-I{ROOT / 'src'}",
        f"-I{ROOT / 'src/platform'}",
        f"-I{ROOT / 'src/platform/files'}",
        f"-I{ROOT / 'src/platform/pad'}",
        f"-I{ROOT / 'src/platform/sound'}",
        f"-I{ROOT / 'src/movie'}",
        f"-I{ROOT / 'src/render'}",
        f"-I{ROOT / 'third_party'}",
        f"-I{ROOT / 'platform/3ds/include'}",
        f"-I{LIBCTRU_INC}",
    ]


def stage_abi(units, jobs, clang):
    ABI_DIR.mkdir(parents=True, exist_ok=True)
    env = port64_env()
    stamp = G64 / "abi-inputs.txt"
    sources = [GEN / "decomp" / u for u in units]
    sources += [ROOT / s for s in get_port_sources()]
    signature = fingerprint(sources, (compile_fingerprint(clang, "abi"),))
    fresh = not stamp.exists() or stamp.read_text() != signature
    abi_files = []
    todo = []
    for u in units:
        out = ABI_DIR / (u + ".abi.json")
        abi_files.append(out)
        if fresh or not out.exists():
            todo.append(("unit", u, out))

    port_cflags = [f"--cflag={f}" for f in port_common_inc_def_flags()]
    port_srcs = [s for s in get_port_sources() if not s.startswith("third_party/")]
    for s in port_srcs:
        src_path = ROOT / s
        out = ABI_DIR / "port" / (s + ".abi.json")
        abi_files.append(out)
        if fresh or not out.exists():
            todo.append(("port", s, out))

    if not todo and ABI_JSON.exists():
        print("[abi] inputs unchanged", flush=True)
        return
    t0 = time.time()
    print(f"[abi] {len(units)} units + {len(port_srcs)} port sources, {len(todo)} to collect ({jobs} workers)...", flush=True)
    failures = []

    def work(item):
        kind, name, out = item
        out.parent.mkdir(parents=True, exist_ok=True)
        if kind == "unit":
            cmd = [
                sys.executable, "-W", "ignore", str(ROOT / "tools/port64/unit64.py"), "abi",
                "--gen", str(GEN), "--root", str(ROOT),
                "--unit", name, "--out", str(out), "--clang", clang,
            ]
        else:
            cmd = [
                sys.executable, "-W", "ignore", str(ROOT / "tools/port64/unit64.py"), "abi",
                "--gen", str(GEN), "--root", str(ROOT),
                "--src", str(ROOT / name), "--out", str(out), "--clang", clang,
                *port_cflags,
            ]
        rc, stdout, stderr = run_step(cmd, env=env)
        return name, rc, stdout, stderr

    done = 0
    with ThreadPoolExecutor(max_workers=jobs) as ex:
        futs = [ex.submit(work, item) for item in todo]
        for fut in as_completed(futs):
            u, rc, stdout, stderr = fut.result()
            done += 1
            if rc != 0:
                failures.append((u, stdout + stderr))
                print(f"[abi] FAIL {u}:\n{(stdout + stderr)[:600]}", flush=True)
            elif done % 100 == 0 or done == len(todo):
                print(f"[abi] {done}/{len(todo)} ({time.time() - t0:.1f}s)", flush=True)

    if failures:
        print(f"[abi] {len(failures)} failures out of {len(todo)}", file=sys.stderr)
        sys.exit(1)

    abi_list = G64 / "abi-files.txt"
    abi_list.write_text("\n".join(str(p) for p in abi_files) + "\n")
    print("[abi] merging abi.json...", flush=True)
    rc, out, err = run_step([
        sys.executable, str(ROOT / "tools/port64/unit64.py"), "merge",
        "--clang", clang, "--gen", str(GEN), "--root", str(ROOT),
        "--decomp", str(ROOT / "decomp"), "--abi-files", str(abi_list),
        "--out", str(ABI_JSON),
    ], env=env)
    if rc != 0:
        sys.stderr.write(out + err)
        sys.exit(rc)
    stamp.write_text(signature)
    print(f"[abi] wrote {ABI_JSON} ({time.time() - t0:.1f}s)", flush=True)


def stage_decomp(units, jobs, clang, opt):
    UNITS_OUT.mkdir(parents=True, exist_ok=True)
    env = port64_env()
    abi_mtime = ABI_JSON.stat().st_mtime if ABI_JSON.exists() else 0
    stamp = G64 / "compile-inputs.txt"
    signature = compile_fingerprint(clang, opt)
    fresh = not stamp.exists() or stamp.read_text() != signature
    todo = []
    for u in units:
        out = UNITS_OUT / (u + ".o")
        if fresh or not out.exists() or out.stat().st_mtime < max(abi_mtime, (GEN / "decomp" / u).stat().st_mtime):
            todo.append((u, out))

    t0 = time.time()
    print(f"[decomp] {len(units)} total units, {len(todo)} to build ({jobs} workers, -{opt})...", flush=True)
    failures = []

    def work(item):
        u, out = item
        out.parent.mkdir(parents=True, exist_ok=True)
        cmd = [
            sys.executable, "-W", "ignore", str(ROOT / "tools/port64/unit64.py"), "build",
            "--gen", str(GEN), "--root", str(ROOT),
            "--unit", u, "--abi", str(ABI_JSON),
            "--out", str(out), "--clang", clang, "--opt", opt,
        ]
        rc, stdout, stderr = run_step(cmd, env=env)
        return u, rc, stdout, stderr

    done = 0
    with ThreadPoolExecutor(max_workers=jobs) as ex:
        futs = [ex.submit(work, item) for item in todo]
        for fut in as_completed(futs):
            u, rc, stdout, stderr = fut.result()
            done += 1
            if rc != 0:
                failures.append((u, stdout + stderr))
                print(f"[decomp] FAIL {u}:\n{(stdout + stderr)[:800]}", flush=True)
            elif done % 100 == 0 or done == len(todo):
                print(f"[decomp] {done}/{len(todo)} ({time.time() - t0:.1f}s, {len(failures)} fails)", flush=True)

    if failures:
        fail_log = BUILD / "decomp_failures.txt"
        fail_log.write_text("\n\n".join(f"=== {u} ===\n{msg}" for u, msg in failures))
        print(f"[decomp] {len(failures)} failures written to {fail_log}", file=sys.stderr)
        sys.exit(1)
    stamp.write_text(signature)
    print(f"[decomp] ALL {len(units)} units compiled to ARMv6K in {time.time() - t0:.1f}s!", flush=True)


def stage_media(jobs):
    env = {**os.environ, "DEVKITPRO": str(DK), "P4_MEDIA_JOBS": str(jobs)}
    subprocess.run([sys.executable, str(ROOT / "platform/3ds/build_ffmpeg_3ds.py")], env=env, check=True)
    rc, out, err = run_step(["make", "-C", str(OPENDSP), f"-j{jobs}"], env=env)
    if rc:
        sys.stderr.write(out + err)
        raise SystemExit(rc)


def stage_port(jobs, clang, opt):
    PORT_OUT.mkdir(parents=True, exist_ok=True)
    shaders = [
        ROOT / f"platform/3ds/{name}.v.pica"
        for name in ("p4_im2d", "p4_atomic", "p4_clip", "p4_static", "p4_upscale", "p4_stereo", "p4_stereo_clip")
    ]
    for shader in shaders:
        name = shader.name.split('.')[0]
        shader_bin = BUILD / f"{name}.shbin"
        subprocess.run([str(TOOLS_BIN / "picasso"), "-o", str(shader_bin), str(shader)], check=True)
        data = shader_bin.read_bytes()
        (BUILD / f"{name}_shbin.h").write_text(
            f"static const unsigned char {name}_shbin[] __attribute__((aligned(4))) = {{" +
            ",".join(str(b) for b in data) + "};\n" +
            f"static const unsigned int {name}_shbin_size = {len(data)};\n")
    srcs = get_port_sources()
    common_flags = [
        *TARGET_FLAGS,
        f"-{opt}",
        "-fno-strict-aliasing",
        "-fwrapv",
        "-ffp-contract=off",
        *port_common_inc_def_flags(),
        "-Wno-unused-function",
        "-Wno-unused-parameter",
    ]
    headers_mtime = max(p.stat().st_mtime for directory in (ROOT / "include", ROOT / "src", ROOT / "platform/3ds")
                        for p in directory.rglob("*.h"))
    shader_mtime = max(p.stat().st_mtime for p in shaders)
    stamp = PORT_OUT / "compile-inputs.txt"
    signature = compile_fingerprint(clang, opt)
    fresh = not stamp.exists() or stamp.read_text() != signature
    todo = []
    for s in srcs:
        src_path = ROOT / s
        obj_path = PORT_OUT / (s + ".o")
        source_mtime = src_path.stat().st_mtime
        if s == "platform/3ds/touch_ui.c":
            for include in ("lcd_dashboard.inc", "lcd_dialogue.inc"):
                source_mtime = max(source_mtime, src_path.with_name(include).stat().st_mtime)
        if fresh or not obj_path.exists() or obj_path.stat().st_mtime < max(source_mtime, headers_mtime, shader_mtime):
            todo.append((s, src_path, obj_path))

    t0 = time.time()
    print(f"[port] {len(srcs)} total sources, {len(todo)} to build ({jobs} workers)...", flush=True)
    failures = []

    def work(item):
        s, src_path, obj_path = item
        obj_path.parent.mkdir(parents=True, exist_ok=True)
        extra = []
        if not s.startswith("third_party/") and not s.startswith("platform/3ds/"):
            extra += ["-include", "p4pc/compat.h"]
        if s in HOT_O3_SOURCES:
            extra += []
        cmd = [clang, *common_flags, *extra, "-c", str(src_path), "-o", str(obj_path)]
        rc, stdout, stderr = run_step(cmd)
        return s, rc, stdout, stderr

    done = 0
    with ThreadPoolExecutor(max_workers=jobs) as ex:
        futs = [ex.submit(work, item) for item in todo]
        for fut in as_completed(futs):
            s, rc, stdout, stderr = fut.result()
            done += 1
            if rc != 0:
                failures.append((s, stdout + stderr))
                print(f"[port] FAIL {s}:\n{(stdout + stderr)[:600]}", flush=True)

    if failures:
        fail_log = BUILD / "port_failures.txt"
        fail_log.write_text("\n\n".join(f"=== {s} ===\n{msg}" for s, msg in failures))
        print(f"[port] {len(failures)}/{len(todo)} failures written to {fail_log}", file=sys.stderr)
        sys.exit(1)
    stamp.write_text(signature)
    print(f"[port] ALL {len(srcs)} port sources compiled in {time.time() - t0:.1f}s!", flush=True)


def stage_link(clang, opt):
    t0 = time.time()
    obj64_link = BUILD / "obj64"
    if not obj64_link.exists():
        obj64_link.symlink_to("g64")

    decomp_objs = [str(obj64_link / "units" / (u + ".o")) for u in read_units()]
    port_objs = [str(PORT_OUT / (s + ".o")) for s in get_port_sources()]
    missing = [p for p in decomp_objs + port_objs if not Path(p).is_file()]
    if missing:
        raise RuntimeError(f"missing objects; run --stage all: {missing[:5]}")
    tables_objs = [p for p in port_objs if not p.endswith("/os_3ds.c.o")]
    obj_list = GEN / "objects3ds.txt"
    obj_list.write_text("\n".join(decomp_objs + tables_objs) + "\n")

    gcc = str(DEVKITARM_BIN / "arm-none-eabi-gcc")
    libgcc = subprocess.check_output(
        [gcc, "-march=armv6k", "-mtune=mpcore", "-mfloat-abi=hard", "-print-libgcc-file-name"],
        text=True,
    ).strip()

    tables_c = GEN / "p4pc_tables3ds.c"
    rc, out, err = run_step([
        sys.executable, str(ROOT / "tools/gen_port.py"), "tables",
        "--ptr64", "--arm64",
        "--nm", str(DEVKITARM_BIN / "arm-none-eabi-nm"),
        "--objdump", str(DEVKITARM_BIN / "arm-none-eabi-objdump"),
        "--decomp", str(ROOT / "decomp"),
        "--build", str(GEN),
        "--objects-file", str(obj_list),
        "--out", str(tables_c),
        "--abi", str(ABI_JSON),
        "--host-lib", str(DK / "devkitARM/arm-none-eabi/lib/libc.a"),
        "--host-lib", str(DK / "devkitARM/arm-none-eabi/lib/libm.a"),
        "--host-lib", str(DK / "devkitARM/arm-none-eabi/lib/libsysbase.a"),
        "--host-lib", str(LIBCTRU_LIB / "libctru.a"),
        "--host-lib", str(LIBCTRU_LIB / "libcitro3d.a"),
        "--host-lib", libgcc,
        *[arg for name in ("avcodec", "swscale", "avutil")
          for arg in ("--host-lib", str(FFMPEG / f"lib/lib{name}.a"))],
        "--host-lib", str(OPENDSP / "lib/libopendsp.a"),
    ])
    if out.strip():
        print(out.strip(), flush=True)
    if rc != 0:
        sys.stderr.write(err)
        sys.exit(rc)

    extra_objs = []
    for src, obj, extra in [
        (tables_c, BUILD / "p4pc_tables3ds.o", [f"-I{ROOT / 'include'}"]),
        (ROOT / "src/loader.c", BUILD / "loader.o", [
            "-Dmain=p4pc_main", f"-I{ROOT / 'include'}", f"-I{ROOT / 'src'}",
            f"-I{ROOT / 'src/platform/files'}", f"-I{ROOT / 'platform/3ds/include'}",
            f"-I{LIBCTRU_INC}",
        ]),
        (ROOT / "platform/3ds/optional_stubs_3ds.c", BUILD / "optional_stubs_3ds.o", []),
    ]:
        rc, out, err = run_step([
            clang, *TARGET_FLAGS, f"-{opt}", "-DP4_PC=1", *extra,
            "-c", str(src), "-o", str(obj),
        ])
        if rc != 0:
            sys.stderr.write(out + err)
            sys.exit(rc)
        extra_objs.append(str(obj))

    rsp = BUILD / "link_objs.rsp"
    rsp.write_text("\n".join(decomp_objs + port_objs + extra_objs) + "\n")
    elf = BUILD / "P4PyriteCTR.elf"
    dsx = BUILD / "P4PyriteCTR.3dsx"
    rc, out, err = run_step([
        gcc, "-specs=3dsx.specs", "-march=armv6k", "-mtune=mpcore", "-mfloat-abi=hard", "-mtp=soft",
        "-Wl,--no-enum-size-warning", f"@{rsp}",
        str(FFMPEG / "lib/libavcodec.a"), str(FFMPEG / "lib/libswscale.a"),
        str(FFMPEG / "lib/libavutil.a"), str(OPENDSP / "lib/libopendsp.a"),
        f"-L{LIBCTRU_LIB}", "-lcitro3d", "-lctru", "-lm", "-o", str(elf),
    ])
    if rc != 0:
        sys.stderr.write(out + err)
        sys.exit(rc)

    smdh = BUILD / "P4PyriteCTR.smdh"
    icon = ROOT / "platform/3ds/icon.png"
    dsx_cmd = [str(TOOLS_BIN / "3dsxtool"), str(elf), str(dsx)]
    if icon.exists():
        rc, out, err = run_step([
            str(TOOLS_BIN / "smdhtool"), "--create",
            "P4PyriteCTR",
            "Persona 4 port for New Nintendo 3DS",
            "Raihwy3",
            str(icon),
            str(smdh),
        ])
        if rc != 0:
            sys.stderr.write(out + err)
            sys.exit(rc)
        dsx_cmd.append(f"--smdh={smdh}")
    rc, out, err = run_step(dsx_cmd)
    if rc != 0:
        sys.stderr.write(out + err)
        sys.exit(rc)
    print(f"[link] built {dsx} ({dsx.stat().st_size / (1024 * 1024):.2f} MiB) in {time.time() - t0:.1f}s!", flush=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stage", choices=["mirror", "abi", "decomp", "port", "link", "all"], default="all")
    ap.add_argument("--jobs", "-j", type=int, default=os.cpu_count() or 8)
    ap.add_argument("--clang", default="clang")
    ap.add_argument("--opt", default="O2")
    ap.add_argument("--limit", type=int, default=0, help="only process first N units (smoke test)")
    a = ap.parse_args()

    if a.jobs < 1:
        ap.error("--jobs must be positive")
    if a.limit and a.stage in ("all", "link"):
        ap.error("--limit cannot produce a complete game; use mirror/abi/decomp stages")
    if a.stage in ("mirror", "all"):
        signature = mirror_fingerprint()
        stamp = BUILD / "mirror-inputs.txt"
        if a.stage == "mirror" or not (GEN / "units.txt").exists() or not stamp.exists() or stamp.read_text() != signature:
            stage_mirror()
            stamp.write_text(signature)
        if a.stage == "mirror":
            return

    units = read_units()
    if a.limit > 0:
        units = units[:a.limit]

    if a.stage in ("abi", "port", "link", "all"):
        from touch_font import build_font
        build_font(BUILD / "touch_font.h")
        stage_media(a.jobs)

    if a.stage in ("abi", "all"):
        stage_abi(units, a.jobs, a.clang)
    if a.stage in ("decomp", "all"):
        stage_decomp(units, a.jobs, a.clang, a.opt)
    if a.stage in ("port", "all"):
        stage_port(a.jobs, a.clang, a.opt)
    if a.stage in ("link", "all"):
        stage_link(a.clang, a.opt)


if __name__ == "__main__":
    main()
