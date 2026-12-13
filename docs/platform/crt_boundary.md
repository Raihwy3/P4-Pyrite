# Game CRT boundary

[Platform index](../platform.md) · [Numeric determinism](numeric_determinism.md) · [Port compilation](../porting.md)

Game logic must not depend on host CRT differences in ordering, integer widths,
rounding, locale or hidden state. This boundary covers generated decomp units,
overrides, game-facing native code and executable address tables.

## Binding inventory

`include/p4pc/libc_rename.h` defines the generated callers' bindings. Per-build
`gen/crt-<profile>.tsv` and JSON files record compiled callers, including
address-taken references. Entry-object inventories and final link maps provide
additional executable-specific evidence. The checked-in
[caller inventory](crt_callers.tsv) summarizes the reviewed profiles.

## Fail-closed build guard

The `p4crt` target uses `tools/crt_guard.py` to inspect compiled game objects and
relocations. It rejects unknown externals, CRT rename bypasses, missing retail
implementations and unreviewed host adapter/caller pairs. Executable link checks
also cover generated tables and entry objects. Generation-only census reports
are not substitutes for object or link checks.

## Auto-initialisation flavours

`-DP4_AUTO_INIT=zero|pattern` (clang `-ftrivial-auto-var-init`) gives every local a defined start value. For a large array or
struct the compiler does that with a `memset` call that the default build never emits, so a new stack buffer inside an
adapter-listed function is, in those flavours only, a new host symbol/caller pair that `config/crt_host_adapters.json` does not
list. The caller-pair list of a source file is per C library function, so one row covers both flavours.

`tools/crt_autoinit.py --build <x86_64 build dir>` finds such a pair without building the flavours. It takes the compile command
of every adapter-listed source from the default build's `compile_commands.json`, compiles each source with both flags into a
scratch directory, and runs `tools/crt_guard.py --crt-only --skip-flow` on the objects (a partial object set has no definitions,
so only C library and host-export references are judged; the adapters' AST flow check does not depend on code generation
flags). It takes a few seconds and changes nothing in the build tree. The land check's `hostunit` shard runs it after the build
(`P4PC_CRT_AUTOINIT=0` skips it), so the shard and `tools/preflight.py` fail on the pair before any flavour build does.

## Indirect callback ABI boundary

Function pointer declarations must match the actual argument and return types.
An indirect cast can hide a host-width or calling-convention mismatch, so review
the caller and callee rather than assuming a cast changes the ABI.

## Allocator boundary and checked headers

The guest allocator uses the retail four-byte chunk and bin words on every host.
RenderWare's checked allocation wrappers retain their tracking header and
backpointer; the mapped-RAM sbrk and interrupt primitives are OS boundaries.
The normal allocation path does not use host-sized guest metadata.

## Inactive software movie decoder

Production movie playback uses the native SFD demuxer and FFmpeg. The manifest
[`config/inactive_movie_decoder.json`](../../config/inactive_movie_decoder.json)
identifies generated decoder sources and registrations removed from the mirror.
The generator checks its expected inputs rather than editing the decomp submodule.
