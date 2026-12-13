# L1 cohort 3A2: sequence callback views

**2 PROVEN / 8 PS2 bytes:** `005dcc64` (start view), `005dcc68` (query view).

These are **interior fields of one complete sequence registry**, not independent four-byte code pointers. They close the two small source views beside already-qualified destroy view `005dcc6c`; no other owner's row or proof was changed.

The existing `l1-sequence-presentation-proof.json` proves the complete logical PS2 **31 × 80** registry and Golden **22 × 96** successor through provider/getter/count/request/pending-update lifecycle and an independent debug-menu callback anchor. Its immutable content hash is pinned in `l1-cohort-3A2-sequence-callback-views-proof.json`.

| View | PS2 field offset / width | Golden field offset / width |
|---|---|---|
| start | 68 / 4 | 72 / 8 |
| query | 72 / 4 | 80 / 8 |
| destroy | 76 / 4 | 88 / 8 |

Actual complete Steam `.xpdata` registry **`b15ca0`, 2,112 bytes** was extracted and hash-qualified against that proof (`5f4f8f9cbd7a83d6b4467af43ed49cac01b890c42319d9a56736ee0bc747ad32`). Ordinary provider `464bc0` fixes the base/count. NSO provider `277ef0`, getter `2de7f0`, request `2de840`, pending updater `2de6c0` and count getter `2dea00` independently establish the phase/stride roles. The pending old consumer `102780` is not assumed to be a shadow subsystem merely because of its inferred source filename.

Bind **one complete semantic registry resource** and normalize each selected entry/phase into a qualified native callable adapter. Names and ordinals are not a PS2-to-Golden ID map; 31 entries become 22 with changed order/additions/removals. No absent-index fallback or old callback retention is authorized. Do not write x64/NSO addresses into four-byte guest words or preserve old 80-byte stride.

All existing registry seams remain mandatory: caller/controller-identity ID mapping, actual callable implementations, query==1 destruction contract, complete getters/counts/request/pending/inlined/native views, new work layout, floating delay/time source and payload lifetime. Golden delayed requests allocate/copy even size zero; PS2's integer-delay/conditional allocation behavior is not the Golden implementation.

Status remains **pending-seam**. This adds source qualification for the two owned phase views, not runtime acceptance, cross-ISA pointer compatibility or a runtime NSO/private-cache dependency.
