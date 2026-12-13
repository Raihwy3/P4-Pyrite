# L1 cohort 3A1: positive save-section trace retirement

**`005e45c0`:1 D10c /32 PS2 B**, runtime **pending-seam**. Its sole identified old literal user is `10e710`. The complete card is [l1-cohort-3A1-save-trace-proof.json](l1-cohort-3A1-save-trace-proof.json).

## The full reader, not a name-cache-tail guess

Old `10e710` is positively paired with ordinary Steam **`3d5090`** and NSO **`274320`** through the complete variable-length section protocol: four-byte tag, terminators`-1`/`2000`, four-byte length, payload dispatch, cursor advance`8+length`, and final restored-name cache update. Steam dispatches actual converter`3d53a0`; NSO inlines the expanded version/size-dependent converter. No payload-layout compatibility is inferred.

The old loop prints `extract data ID = %08X` **before** checking the tag, including terminators. Both complete native loops instead directly perform the terminator/length/dispatch sequence. Steam `3d517d..3d51aa` supplies exact ordinary instruction evidence; the source/card records the complete native reader bounds and hashes. This proves a particular output operation retired, **not** that savedata or all Golden logging disappeared.

Earlier closest-match candidate`3dce94` was a boot/name-initialization fragment, not the parser. The active name cache had already been proved independently; only finding the complete tag-loop/cursor/converter/control-flow correspondence closes this diagnostic. Steam's actual tail jumps `19e5d0`; NSO calls `111850`, consistent with the separate [active name-format proof](l1-cohort-3A1-name-format.md). `%s %s` must remain active.

## Preserve real header/error/conversion behavior

Native code sums the first50 header bytes and compares with the u16 at+`32` (hex). Matching headers start sections at+`34`; mismatches use+`20`. Steam also has a real mismatched-header notification. None of those behaviors or checksums may be weakened/removed because an unrelated per-tag printf was retired.

Required seams cover old`10e710` and every translated/inlined/native alias: use the actual qualified native section reader/converter and restored-name provider, retiring **only** the explicit old per-tag trace. Keep the old partition inactive. No empty parser, constant success, guessed payload layout/default, new bounds policy or replacement logging is authorized. Whole save-version/encoding/runtime compatibility remains pending. Runtime must not depend on NSO/private caches.

Executed:

`"<git-install>/bin/bash.exe" -c 'export PATH=/usr/bin:/bin:$PATH; <python>/python.exe <scratch>/GoldenRE-notes/l1/l1c3A1_save_trace_proof.py'`

Observed:`DECIDED_D10c1/32B; REAL_SAVE_TAG_LOOP_PAIRED_STEAM_NSO; TERMINATORS_LENGTH_CURSOR_NAME_CONTINUATION; CHECKSUM_AND_NATIVE_ERRORS_RETAINED`. One new Romwright pair returned0. Ordinary Steam reader was examined separately from worker output. Canonical/archive/triage were updated together and all foreign raw lines preserved byte-for-byte. No shared totals, old3A/A2 proofs, build/test/CI/runtime/game execution or `.arch` decoding changed/ran.
