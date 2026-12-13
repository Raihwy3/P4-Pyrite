#!/usr/bin/env python3
"""CRT guard preflight for the auto-init flavours: the cheap, compile-only variant.

    python tools/crt_autoinit.py --build BUILD [--modes pattern,zero] [--jobs N] [--keep DIR]

Why: `P4_AUTO_INIT=pattern|zero` (cmake/sources/050-platform-flags.cmake, clang -ftrivial-auto-var-init) turns a local array or
struct that the default flavour leaves alone into a memset/memcpy call. config/crt_host_adapters.json lists, per adapter source file,
the function that may call each C library entry point, so a new stack buffer in a listed file is "a new host symbol/caller pair in
adapter requires review" in those flavours only. A default-flavour build never sees it, and a full build of both flavours takes
several minutes; this check finds it in seconds, from the compile commands of a default build tree:

  1. take the compile command of every adapter-listed source from an x86_64 build tree's compile_commands.json (the p4port64,
     p4portee64 and executable-entry objects the native64 audit reads), exactly as CMake builds it;
  2. compile each with -ftrivial-auto-var-init=pattern and =zero into a scratch directory (nothing in the build tree changes);
  3. run tools/crt_guard.py on those objects with the build's own host libraries, `--crt-only` (a subset has no definitions, so a
     name defined in another project object is not judged) and `--skip-flow` (the AST does not depend on the initialisation mode).

Only the adapter-listed sources are compiled: the pair rule applies to nothing else (a memset in an unlisted file is a reviewed host
call in every flavour). Exit 0 green, 1 a guard rejection or a compile error (the message names the object, caller and symbol, and
the fix), 2 the build tree is unusable (infrastructure, never a verdict).
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
MODES = ("pattern", "zero")
# the CMake targets whose objects the 64-bit audits read (the native64 audit: p4port64 and p4portee64; the entry audit of the player:
# p4pc64 and p4pc_viewer64). The i386 twins, the Windows mirrors and the test-tree executables are never built in an auto-init flavour or
# audited. Earlier names win when a source is compiled by several.
TARGET_ORDER = ("p4port64", "p4portee64", "p4pc64", "p4pc_viewer64")
# like the audits (cmake/sources/350-port64-player.cmake, 020-crt.cmake), host platform code and third-party code are not game objects
EXCLUDED_PREFIXES = ("src/platform/", "third_party/")
OBJECT_RE = re.compile(r"(?:^|/)CMakeFiles/([^/]+)\.dir/(.+)\.(?:o|obj)$")
DEPENDENCY_OPTIONS = {"-MD", "-MMD", "-MP", "-MG"}
DEPENDENCY_WITH_VALUE = {"-MT", "-MF", "-MQ"}
CACHE_KEYS = ("P4_CRT_NM", "P4_CRT_OBJDUMP", "P4_LIBC_LIB64", "P4_LIBM_LIB64")


class Unusable(Exception):
    """The build tree cannot be used (no compile database, no object for any adapter source): infrastructure, not a verdict."""


def cache_values(build, keys=CACHE_KEYS):
    values = {}
    cache = Path(build) / "CMakeCache.txt"
    if cache.is_file():
        for line in cache.read_text(encoding="utf-8", errors="replace").splitlines():
            match = re.match(r"^([A-Za-z0-9_]+):[A-Z]+=(.*)$", line)
            if match and match[1] in keys and match[2] and not match[2].endswith("-NOTFOUND"):
                values[match[1]] = match[2]
    return values


def adapter_sources(policy_path):
    return list(json.loads(Path(policy_path).read_text(encoding="utf-8"))["sources"])


def command_words(entry):
    if "arguments" in entry:
        return list(entry["arguments"])
    return shlex.split(entry["command"])


def entry_object(entry):
    words = command_words(entry)
    output = entry.get("output")
    if output is None:
        if "-o" not in words:
            raise Unusable(f"compile command has no object output: {entry['file']}")
        output = words[words.index("-o") + 1]
    path = Path(output)
    return path if path.is_absolute() else Path(entry["directory"]) / path


def select_commands(entries, root, sources):
    """({source: (target, entry)}, [sources without a compile command in an audited 64-bit target]): one command per adapter-listed
    source, the first target of TARGET_ORDER that compiles it. Sources under EXCLUDED_PREFIXES are left out of both results."""
    root = Path(root).resolve()
    wanted = {source for source in sources if not source.startswith(EXCLUDED_PREFIXES)}
    found = {}
    for entry in entries:
        source = Path(entry["file"])
        if not source.is_absolute():
            source = Path(entry["directory"]) / source
        try:
            relative = source.resolve().relative_to(root).as_posix()
        except ValueError:
            continue
        if relative not in wanted:
            continue
        match = OBJECT_RE.search(entry_object(entry).as_posix())
        if not match or match[1] not in TARGET_ORDER:
            continue
        rank = TARGET_ORDER.index(match[1])
        if relative not in found or rank < found[relative][0]:
            found[relative] = (rank, match[1], entry)
    chosen = {source: (target, entry) for source, (_, target, entry) in found.items()}
    return chosen, sorted(wanted - set(chosen))


def flavour_argv(entry, mode, output):
    """The entry's own compile command with the object redirected, no dependency files and the auto-init flag added."""
    words = command_words(entry)
    result, skip = [], False
    for index, word in enumerate(words):
        if skip:
            skip = False
        elif word in DEPENDENCY_OPTIONS:
            continue
        elif word in DEPENDENCY_WITH_VALUE or word == "-o":
            skip = True
        elif re.match(r"^-M[A-Z]", word) and word not in DEPENDENCY_WITH_VALUE:
            continue
        else:
            result.append(word)
    return result + [f"-ftrivial-auto-var-init={mode}", "-o", str(output)]


def object_path(scratch, mode, target, source):
    """Where CMake would put the object (the guard recognises native sources by this layout)."""
    return Path(scratch) / mode / "CMakeFiles" / f"{target}.dir" / (source + ".o")


def compile_one(job):
    argv, directory, output, label = job
    output.parent.mkdir(parents=True, exist_ok=True)
    result = subprocess.run(argv, cwd=directory, capture_output=True, text=True)
    return label, result.returncode, (result.stdout + result.stderr)[-2500:]


def guard_argv(python, build, scratch, mode, objects, tools, host_libs, decomp, root, policy):
    listing = Path(scratch) / mode / "objects.txt"
    listing.write_text("\n".join(map(str, objects)) + "\n", encoding="utf-8")
    argv = [python, str(ROOT / "tools/crt_guard.py"), "--objects-file", str(listing), "--decomp", str(decomp),
            "--build", str(Path(build) / "gen"), "--nm", tools["nm"], "--objdump", tools["objdump"],
            "--report", str(Path(scratch) / mode / "crt.json"), "--source-root", str(root),
            "--adapter-policy", str(policy), "--crt-only", "--skip-flow"]
    for lib in host_libs:
        argv += ["--host-lib", lib]
    return argv


def check(build, modes=MODES, jobs=None, keep=None, decomp=None, say=print, root=ROOT, policy=None):
    """0 green, 1 rejected; raises Unusable."""
    started = time.monotonic()
    build = Path(build).resolve()
    database = build / "compile_commands.json"
    if not database.is_file():
        raise Unusable(f"{database} is missing: configure the build tree first (CMAKE_EXPORT_COMPILE_COMMANDS)")
    entries = json.loads(database.read_text(encoding="utf-8"))
    root = Path(root).resolve()
    policy = Path(policy or root / "config/crt_host_adapters.json")
    sources = adapter_sources(policy)
    chosen, missing = select_commands(entries, root, sources)
    if not chosen:
        raise Unusable("no adapter-listed source has a 64-bit compile command in " + str(database))
    cache = cache_values(build)
    tools = {"nm": cache.get("P4_CRT_NM") or shutil.which("llvm-nm") or "llvm-nm",
             "objdump": cache.get("P4_CRT_OBJDUMP") or shutil.which("llvm-objdump") or "llvm-objdump"}
    host_libs = [cache[key] for key in ("P4_LIBC_LIB64", "P4_LIBM_LIB64") if key in cache]
    decomp = Path(decomp or os.environ.get("P4_DECOMP") or root / "decomp")
    scratch = Path(keep) if keep else Path(tempfile.mkdtemp(prefix="crt-autoinit-"))
    scratch.mkdir(parents=True, exist_ok=True)
    jobs = jobs or min(8, os.cpu_count() or 2)
    try:
        work, objects = [], {mode: [] for mode in modes}
        for source, (target, entry) in sorted(chosen.items()):
            for mode in modes:
                output = object_path(scratch, mode, target, source)
                objects[mode].append(output)
                work.append((flavour_argv(entry, mode, output), entry["directory"], output, f"{source} (auto-init={mode})"))
        with ThreadPoolExecutor(max_workers=jobs) as pool:
            results = list(pool.map(compile_one, work))
        compile_seconds = time.monotonic() - started
        failures = [(label, text) for label, code, text in results if code]
        if failures:
            for label, text in failures:
                say(f"crt-autoinit: compile of {label} failed:\n{text}")
            return 1
        rc, outputs = 0, []
        guards = [(mode, subprocess.Popen(guard_argv(sys.executable, build, scratch, mode, objects[mode], tools, host_libs, decomp, root, policy),
                                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)) for mode in modes]
        for mode, process in guards:
            text, _ = process.communicate()
            outputs.append((mode, process.returncode, text))
        for mode, code, text in outputs:
            if code:
                rc = 1
                say(f"crt-autoinit: auto-init={mode}: the CRT guard rejected the game objects:\n{text.rstrip()}")
        if rc:
            say("crt-autoinit: FIX: the auto-init flavours (P4_AUTO_INIT=zero|pattern) emit memset/memcpy for stack arrays and "
                "structs that the default build leaves alone; add the caller named above to the matching C library entry in "
                "config/crt_host_adapters.json (the caller-pair list is per source file, so one row covers zero and pattern), "
                "then re-run `python tools/crt_autoinit.py --build <build dir>`.")
        else:
            rows = sum(len(json.loads((scratch / mode / "crt.json").read_text(encoding="utf-8"))["references"]) for mode in modes)
            say("crt-autoinit: green: %d adapter sources x %s, %d caller/binding rows checked (%.0fs, %.0fs compiling%s)" % (
                len(chosen), "+".join(modes), rows, time.monotonic() - started, compile_seconds,
                "; no 64-bit compile command for: " + ", ".join(missing) if missing else ""))
        return rc
    finally:
        if not keep:
            shutil.rmtree(scratch, ignore_errors=True)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--build", required=True, type=Path, help="a configured x86_64 build tree (P4_PORT64=ON)")
    parser.add_argument("--modes", default=",".join(MODES))
    parser.add_argument("--jobs", type=int)
    parser.add_argument("--keep", type=Path, help="keep the objects and reports in this directory")
    parser.add_argument("--decomp", type=Path)
    parser.add_argument("--policy", type=Path, help="the adapter policy (default: config/crt_host_adapters.json)")
    args = parser.parse_args(argv)
    modes = [mode for mode in args.modes.split(",") if mode]
    if not modes or any(mode not in MODES for mode in modes):
        parser.error("--modes takes pattern and/or zero")
    try:
        return check(args.build, modes, args.jobs, args.keep, args.decomp, policy=args.policy)
    except Unusable as error:
        print(f"crt-autoinit: unavailable: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
