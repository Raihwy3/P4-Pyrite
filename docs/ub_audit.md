# Undefined behaviour in the mirrored PS2 sources

The decomp's matching C was written for MWCC, which compiled a read of a never-assigned local to a harmless register or stack
load. clang treats such a read as undefined and is entitled to delete or arbitrarily fold every path that depends on it. Public
issue 20 was the extreme case: `shdPersonaEnterCloseState` reads three locals that are never assigned (filler that steers the PS2
register allocator), clang -O2 deleted the whole body, the function ended without a `ret`, and the Velvet Room Compendium's L1
page switch ran into the next function and crashed.

This page records what was audited after that fix, what is checked on every build now, and how to deal with a new hit.

## What fails the build

Both checks run over the mirrored (`mirror64`, `mirror64w`) objects of every profile, so they cover x86-64 Linux, x86-64
Windows, Android arm64 and macOS builds alike (`cmake/sources/020-crt.cmake`, `p4_ub_guard`; the target `p4ub_<profile>`).

* `tools/uninit_guard.py`. `tools/port64/unit64.py` compiles every unit with `-Wuninitialized -Wsometimes-uninitialized
  -Wreturn-type` and keeps the diagnostics beside the object (`<unit>.64.o.uninitialized`; they are not echoed). The guard names each
  one by (unit, variable, warning) and fails on any that `config/uninit_expected.txt` does not explain. The current list has no
  uninitialised read in it, only missing returns whose results nobody reads (each row says why).
* `tools/fall_off_guard.py` reads the objects' own code and fails on a function that
  * ends in something that can fall through (x86-64: not `ret`/`jmp`/`ud2`/`hlt`/`call`; AArch64: `b.cond`, `cbz` and the like),
  * consists of one trap behind its prologue (what Apple clang leaves for a deleted body: `brk #1`),
  * ends in a call, has no way out and the callee is not a known noreturn function (a body deleted down to its last call; the
    callee comes from the object's relocation, `config/fall_off_noreturn.txt` adds more names), or
  * (ELF) has a symbol of size 0 in a text section: the NDK clang emits no instruction at all for a deleted body, so
    `objdump -d` shows only the next function.

  The last two rules judge compiled C and run on object files; the shipped executables are also read by the `fall_off_guard64` /
  `fall_off_guard64w` tests with the first two only (a linked executable holds libc and Zig runtime stubs, size-0 assembler aliases and
  the port's own noreturn helpers). `config/fall_off_allow.txt` names the functions the guard does not judge: `DCT_AcInit` only (below).

`tests/fall_off_guard_test.py` and `tests/uninit_guard_test.py` build the issue-20 shape and its initialised twin; the first also
compiles for `aarch64-linux-android`, `aarch64-linux-gnu` and `arm64-apple-macos`, including a Mach-O jump table in `__text`.

### A new hit

An uninitialised read is fixed in the mirror, not in the PS2 source: add a `config/mirror_fixes.txt` row that initialises the local at
its declaration (`[host UB] ...`, the reason names the function and the variable), or edit the override when the function is one of
`overrides/`. Zero is the right value when the PS2 value was filler. When the PS2 left a meaningful value in the register, reproduce
that value instead and say so in the row. List a site in `config/uninit_expected.txt` only when it is proven harmless, with the
reason. `tools/uninit_guard.py --units-dir <gen>/obj64/units --gen <gen> --expected /dev/null --list` prints the current sites.

## The audit

Built from the mirror with clang 23 (x86-64, `-O2`, the EE float rewrite), 1206 units, 10,646 functions.

| step | before | after |
|---|---|---|
| `-Wuninitialized` / `-Wsometimes-uninitialized` sites | 57 in 29 units | 0 |
| `-Wreturn-type` sites | 12 (+1 bare `return;`) | 0 unexplained (1 fixed, 12 listed with the reason nobody reads the result) |
| static analyzer (`tools/uninit_analyze.py`) reports | 131 in 68 units | 65 in 37 unit/checker pairs (reviewed baseline) |

The front-end sites and the analyzer's named scalar locals were fixed with `[host UB]` rows (zero at the declaration) and, for
`overrides/00235520.c` and `overrides/00245030.c` (the port-authored `datCalc` and `datScript` bodies), by editing the override.
Several of the functions carry a comment in the decomp that retail leaves the value unwritten on that path (for example
`shdPersonaDrawSlidingPanels`: `f20`, `f21`; `btlPanelCursorDraw*`: `alpha`; the Persona acquisition backdrop's `f25`). Their values on
the PS2 were whatever the previous computation left in the register and cannot be reproduced from the C; the port now reads zero
there instead of an arbitrary value. The entry that carries these rows is checked by the GPU scene and logic receipts like any
other change to the mirror.

### Why a code comparison is only a hint

Building the mirror twice, once as shipped and once with `-ftrivial-auto-var-init=zero`, and comparing the code per function finds
no function whose body is deleted (`fall_off_guard` over both builds finds exactly `shdPersonaEnterCloseState` before the fix and
nothing after), but it also reports about 140 functions whose callee or branch counts differ in either direction. Those are mostly
tail merging and inlining decisions that the extra zero stores tip (for example `btlPanelCursorDrawA` repeats the same
`btlUnitGaugeClear` block four times and the two builds merge a different number of copies); the differing set did not shrink when
the uninitialised reads that the compilers report were fixed. Use the compiler diagnostics and the analyzer, not the code
comparison, to decide whether a function reads uninitialised memory.

### `-Wconditional-uninitialized`

Not enabled: it reports 140 more sites, most of them the ordinary `if (a) x = ...; if (b) use(x);` pair the compiler cannot correlate
(`btlEPL.c` `scale`, `bameshop.c` `index1..3`, ...). The list is advisory; build with
`-DP4_AUTO_INIT=zero` and add the flag to `UNINIT_WARNINGS` in `tools/port64/unit64.py` to regenerate it.

### The analyzer

`tools/uninit_analyze.py --build <build dir>` runs `clang --analyze` with the `core.uninitialized.*`,
`core.UndefinedBinaryOperatorResult` and `core.CallAndMessage` (uninitialised argument) checkers over every unit of the i386 mirror.
It follows paths through calls and loops, so it finds what the front end cannot, and it reports many reads of array elements and
struct members that the matching C fills through a loop or a helper (`ranks[j]`, `scores`, `ctrl[3]` of `eff_after.c`, the
`pscModelDraw` light quads, ...). The reviewed counts are in `config/uninit_analyzer_baseline.txt`; `--check` fails when a unit
reports more than its row. It is not a build step (it takes two minutes on ten cores and has these false positives); run it
before a milestone and after importing a batch of matches.

### Missing return values

`-Wreturn-type` found 12 functions that end without `return` (plus the bare `return;` below). In C (unlike C++) that hands the caller an
undefined value rather than deleting the code, and eleven of them are packet init/destroy callbacks, Sofdec table slots, a
switch default no caller reaches, or functions whose callers discard the result (each is listed with its reason in
`config/uninit_expected.txt`). One was real:
`btlUnitMoveToUnitPacketUpdate` ends in `btlUnitMovePacketUpdate(packet);` and the packet dispatcher tests the update callback's
result (`!= 0` means finished). On the PS2 the callee's result stays in v0 and is returned; the mirror now returns it explicitly.
`itfMesListSetColor` (`itfMesManager.c`) has a bare `return;` in a non-void function: clang 23 reports it as `-Wreturn-mismatch`, which the
mirror build turns off, the NDK clang as `-Wreturn-type`, so the row is listed (its only caller discards the result).

### `DCT_AcInit`

The CRI mpv decoder's table builder (`dct_ac.c`) addresses its pool through asm-emitted PS2 pointers (`bss`, `ip`, `fp`), so the
matching C stores through null and clang drops the body behind the first store; the function ends in a call to the cosine helper.
Nothing calls it (the port plays movies through FFmpeg; breakpoints never hit through boot, the opening movies and the Compendium
walks). It is the only function `fall_off_guard` is told not to judge.

### Other classes

* Out-of-bounds reads of stack arrays (which MWCC tolerated): the stack-layout scanner (`-DP4_STACK_SCAN`, `tools/stack_scan.py`,
  its own change).
* Float-to-integer conversions of NaN or out-of-range values (the EE saturates, the host does not): the FP trap (`P4PC_FPTRAP`,
  its own change).
* Not covered by any of these: reads through pointers that alias uninitialised heap or stack memory, and arrays or structs partly
  written and read through another path; the analyzer reports are the only lead for them.
