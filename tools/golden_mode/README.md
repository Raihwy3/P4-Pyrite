# Golden mode measurement tools (milestone 1)

Golden mode is an in-development alternative that derives data at run time from
the player's own Persona 4 Golden Steam installation; it is not yet playable.
These tools inspect local files and write metadata only (such as names, sizes,
hashes, signatures, addresses and counts). They refuse output directories
inside this repository. Some inspect executable data as file bytes; they do not
execute or unpack it.

| Tool | Reads | Writes |
|---|---|---|
| `inventory.py` | the Golden install: every loose file and CPK member, recursing through nested CPK, PAK v1/v2/v3 and AFS2 | `inventory.jsonl` (one row per object), `summary.json` |
| `provenance.py` | `SLUS_217.82`, a decomp linker map, the decomp and port symbol lists and sources | `provenance.jsonl` (one row per data1/data2 object), `provenance-summary.json`, `provenance-surviving-aliases.jsonl` |
| `sources.py` | the two outputs above, `config/game_tables.json`, the PS2 disc and the Golden install | `sources.json` (table inputs, banks, image tables, disc coverage), `disc.jsonl` |

```sh
python tools/golden_mode/inventory.py --install "<Steam>/steamapps/common/Persona 4 Golden" --out <dir>/inventory --jobs 8
python tools/golden_mode/provenance.py --elf <SLUS_217.82> --map <decomp build>/slus21782.map \
    --decomp <decomp checkout> --out <dir>/provenance
python tools/golden_mode/sources.py --inventory <dir>/inventory --provenance <dir>/provenance \
    --install "<Golden folder>" --iso <PS2 disc image> --out <dir>/sources
```

`formats.py` holds the container readers (CPK with masked @UTF, CRILAYLA, PAK families, signatures);
they mirror `src/platform/golden/golden_formats.c`. `image_table_candidates.json` is the reviewed list
of Golden name globs considered for each image-resident PS2 table; a table without a matching object
is reported missing. Provenance classes and their meaning are in `provenance.py`'s docstring.

Limits: the provenance map takes object boundaries from evidence (map, symbols, code-formed addresses,
data pointers, catalogue) and runs each object to the next boundary, so `mixed-unknown` objects can
span several real objects. Its map input is whatever build produced it; give it a current decomp
build's map for current C-ownership. Name matches in `sources.py` are candidates, not proof of
equivalent layout or content.

`formed_addresses(..., surviving_aliases=records)` preserves the historical
reference triples and separately reports data addresses and loaded-value source
addresses live at JAL/JALR or JR-RA boundaries, after their delay slots.
`call_surviving_aliases(read, gp)` exposes the same candidate stream directly.
Calls do not erase those candidates merely because the ABI allows a register
clobber; an omitted collector warns when review is required. The CLI always
writes the separate metadata-only `provenance-surviving-aliases.jsonl`.
This linear scan follows address copies/indexed bases and has no lifetime cutoff,
but is not a CFG, callee-effect, spill/alias or caller-continuation proof.
A no-op/dead-load/dead-store admission still needs complete path and target-set
closure; a value live at return requires review of every caller continuation.

Tests: `golden_mode_formats`, `golden_mode_inventory`, `golden_mode_provenance` and
`golden_mode_sources` (`tests/cmake/255-golden-mode-tools.cmake`) run on synthetic fixtures from
`tests/golden_mode_fixtures.py`; no Golden or retail bytes.

## Image typing (milestone 2)

`typing_pass.py` types every object of milestone 1's provenance map (element kind, width, stride, rows,
and the evidence for each: decomp declarations, the retail code's access widths, measured content) and
assigns the supplier a Golden-mode image builder would use: zero, decomp-c, symbols, golden-exe,
golden-archive, golden-convert or decomp-literal (GATE C), with `golden_check` on decomp literals that
game-logic code reads or that have a Golden variant. Golden leads come from an 8-byte window index matched
against the Steam `P4G.exe`'s file-backed data sections (read as plain file bytes; nothing is decrypted,
unpacked or executed) and, optionally, small Golden archive objects:

```sh
python tools/golden_mode/typing_pass.py --provenance <dir>/provenance --elf <SLUS_217.82> \
    --decomp <decomp checkout> --golden-exe "<Golden folder>/P4G.exe" \
    --inventory <dir>/inventory --install "<Golden folder>" --out <dir>/typed
```

It writes `typed.jsonl` (one row per object) and `typed-summary.json`. Kinds from content alone are
heuristics: a `struct` has a size and no element evidence, and a stride from the nonzero-byte mask can be
a multiple of the real row size. Test: `golden_mode_typing` (`tests/cmake/255-golden-mode-typing.cmake`).
## Format specs (milestone 3)

`layouts.py` measures the record layouts of Golden's table families (fclTable.bin FTD, cmpTable.bin
CTD, cmm.bin DAT, the battle TBLs and ITEMTBL) and renders the catalogue tables of the format specs in
[docs/golden_mode/specs](../../docs/golden_mode/specs/README.md):

```sh
python tools/golden_mode/layouts.py --inventory <dir>/inventory --install "<Golden folder>" --out <dir>/layouts
python tools/golden_mode/layouts.py --render <dir>/layouts/layouts.json
```

Tests: `golden_mode_layouts` (synthetic tables) and `golden_mode_specs` (every spec's sections and
synthetic vectors), in `tests/cmake/255-golden-mode-specs.cmake`.

## Image-literal ledger (milestone 6b)

`literal_inventory.py --typed <M2>/typed.jsonl --out <inventory.json>` freezes
exactly the M2 `golden_check == true` set, retaining metadata only. The committed
`l1-inventory.json` contains 1,043 objects / 249,428 bytes: data1 786 / 241,555
bytes and data2 257 / 7,873 bytes. Inside this set there are 585 executable
variant leads, 123 archive variant leads and 335 objects without a variant lead
(8 partial leads and 327 with no lead), totaling 8,960 bytes. M2's headline
586 + 128 variant count includes six objects outside `golden_check`; it is not
the L1 denominator. A heuristic lead is never binding authority.

`literal_ledger.py --inventory <inventory.json> --decisions <spec.jsonl>`
checks exact address/size coverage, one reasoned decision per object and
source/layout metadata for bound objects. `--registry-out <rows.inc>` emits
same-shape copy rows for the existing image binder; unsupported conversions
refuse rather than truncating or guessing. Missing, duplicate, unknown and
unclassified objects refuse.

Main's revised M6b acceptance permits the separate `OPEN-retain` class with a
per-object proof path. It is **not** D10c or proof of Golden balance: the PS2
value remains, must be named as `L1-open` at boot and must be resolved before
M12. The validator reports all six runtime classes separately. `golden_mode_literal_ledger`
tests synthetic decision/refusal cases and the complete immutable M2 inventory.

The M6c-1 intake is frozen at specification commit
`c8987ecc75e843c875bd1d5c3db19bc4c7d23ba7`, recorded in `l1-cut.json`.
The source author's separate provenance-only sanitation commit
`2dd82cb48cc7081971cac284dac450ff8c8e19c9` neutralizes private local paths and
reseals affected proof references without admitting later rows or changing values.
The canonical primary plus address-keyed archive supplement cover all 1,043
objects. Runtime classification is 26 bound, 585 pending-seam, 219 D10c
non-supplies and 213 OPEN-retain. A source admission alone never creates a
runtime supplier. Missing implementations retain their exact required-seam
contracts and named `pending:<owner>` blockers; D10c emits no runtime object.
Regenerate authenticated metadata and the address-complete blocker census with:

```sh
python tools/golden_mode/literal_ledger.py \
  --inventory tools/golden_mode/l1-inventory.json \
  --decisions docs/golden_mode/specs/re/l1-image-literals.jsonl \
  --supplement docs/golden_mode/specs/re/l1-image-literals-archive.jsonl \
  --bindings tools/golden_mode/l1-bindings.json \
  --registry-out src/platform/golden/golden_mode_literal_rows.inc \
  --pending-out tools/golden_mode/l1-pending.json \
  --manifest-c-out src/platform/golden/golden_mode_literal_manifest.inc \
  --identity-out src/platform/golden/golden_mode_literal_identity.h
```

The generated manifest carries every reason, provenance record, candidate and
proof path as metadata. The identity header pins its digest in the cache key.
Completeness tests compare both generated files against the committed specs.

The PE reader's `p4_golden_exp_image_read` reads EXP and explicitly specified
`.sdata`/`.xpdata` spans in one allowlisted executable-hash pass. Each span has
its own digest and must fit both raw and virtual section extents; executable
sections, virtual-only tails, overlapping output ranges and wrong hashes refuse.
The original EXP-only entry point remains unchanged for its existing callers.

M6c-1 adds the `spec-constant` path: binding records identify a public committed
JSON proof, its canonical LF SHA-256 and exact JSON-pointer evidence fields.
Only explicitly code-authored values become little-endian constant suppliers;
no executable instructions, NSO or private research files are runtime inputs.
The shared positive path epsilon is installed at its guest address, so both
actual direct and GP-relative readers see it. The type-3 event filter instead
uses seven fixed cells plus four live record-derived cells through the sealed
native constructor. It never reads or overwrites the legacy 48-byte partition
in Golden mode. The PS2 branch and record/reference/task ownership are retained.

The `spec-layout` path reads only an explicitly referenced, hash-pinned data
span, with bounded guest-prefix or native-bank destinations. Synthetic tests
exercise both policies and bad-proof refusal. No newly admitted semantic
layout bank is declared runtime-bound by M6c-1: their full voice/name/location
provider and consumer contracts remain pending for M6c-2 or the named owner.
`l1-pending.json` reports non-disjoint blocker counts and exact address sets
separately for the 585 pending supplies and the 219 non-supply obligations.
It is not permission to treat a Steam-span dependency as consumer closure.

The M6c-2 intake is frozen at `fbfe48967`; the generated census is authoritative
for this cut and retains explicit pending consumer and resource-route contracts.
L1 executable spans with qualified raw offsets use the M10 span reader with a
native-only plan. Its cache is isolated in `Persona4L1`; verified source bytes
still require the existing sealed M6 binder before publication. An admitted
source does not establish a consumer, lifetime, or resource-route contract.
The literal capability refuses boot while any admitted source has a pending
runtime seam; diagnostics name each blocker and return the first pending name.
`golden_exp` exercises both data sections using synthetic PE fixtures.

## Composed image manifest (M10)

`image_manifest.py` joins M2 metadata, committed symbol words, active pinned
decomp definitions, cohort-4 routes and an exact committed L0 ledger. It never
opens an ELF, disc, Steam executable, NSO or private RE notes. Supplier labels
alone do not supply bytes. The historical C map is not an initializer; only
unconditional file-scope fixed-width integer definitions with exact named
extents qualify. Symbol zeros require measured M1/M2 word coverage.

```sh
python tools/golden_mode/image_manifest.py \
  --typed <M2>/typed/typed.jsonl --fnptr config/retail_fnptr_words.txt \
  --decomp decomp \
  --routes <spec-checkout>/docs/golden_mode/specs/re/l1-image-literals.jsonl \
  --sdk-git <decomp-Git-repository> \
  --sdk-commit e76a002052a72861c05f40278d860b8e87dd179a \
  --l0-git <port-Git-repository> \
  --l0-commit 76ffcc63c54e1ae4f19197e379c90f9283a1c18c \
  --debug-basis-commit d1ad8f0c1a29e1b3830f67211badb7af2aa356ac \
  --out src/platform/golden/golden_image_manifest.inc \
  --closure config/golden_image_manifest.json
python tools/golden_mode/image_manifest.py \
  --check-closure config/golden_image_manifest.json \
  --allow-pending M6b --allow-pending L0 --allow-pending M8d2 \
  --allow-pending M8c3-ingame-amd --allow-pending M8g-spr \
  --allow-pending M8f-res:battle-common-14A8-1490
```

SDK input is committed explicit `.word` assembly data, never instructions.
`l0_spans.py` joins the complete sealed source census and admits only the
whole-span raw source contract. OPEN candidates, partial spans, differing
layouts and pointer conversions are not memcpy suppliers. Structural/code/
removal entries retain `pending:L0` and their actual `required_seams` until
the specified native consumers/converters qualify. Source-domain identities,
raw offsets, complete extents and hashes are emitted as metadata;
Steam-derived payloads are not. Exact repeated source intervals share a single
packed cache payload. `source_category` preserves the census origin; admitted
objects additionally carry `runtime_source` and `steam_source`.

`DEBUG-UNREACHABLE` is the only exclusion class (`DEBUG` is rejected). The
shared `re_spec_debug.py` validator checks exact committed proof/dependency
hashes, complete caller/dispatch graphs, known readers and full extents.
Validated exclusions retain census/proof metadata as `excluded-never-executed`,
but emit no image object, payload, zero supplier or cache target. They are
counted separately, never as supplied bytes. Other real suppliers may not cover
an actual excluded admission through a larger window. Descriptor stride is
dispatch geometry, never an invented data-allocation extent.
Golden pointer-fixup plan construction likewise omits excluded words before
forming a pointer or reading them; the shared PS2 fixup table is unchanged.

The mandatory global control certificate loads all six sealed owner proofs
and both common censuses from proof tree `76ffcc63`, independently of selected
L0 rows. Its later publication does not upgrade that data pin or the frozen L1
cut. Exact proof/certificate text and hashes are retained as metadata so build
tools can replay validation offline, without Git or game files. Every wholly
admission-covered M2 object is omitted from image/providers/dependency closure;
its audit identity and source-class census remain unchanged. Partial real
suppliers refuse instead of slicing or filling. `debug_basis.py` validates this
basis before either image emission or mandatory entry-guard generation.

`debug_policy.py` emits immutable deny ranges, every ordinary closure node
(including nested launcher registration), and only the validated original
sequence namespace. `debug_guards.py` injects mandatory guards after mod-hook
instrumentation, before either the body or optional hook/bypass can run.
Direct/native/callback/computed/inlined entries therefore share admission.
Descriptor contexts are not function PCs; shared dispatchers, state witnesses
and unrelated Golden IDs are not blanket-disabled. A compiled guard census
must exactly match image policy before ingestion or Golden dispatch. The three
stable refusals are `golden-debug-exclusion-contract-invalid`,
`golden-debug-exclusion-row-access` and `golden-debug-exclusion-dispatch`.
Original PS2 mode bypasses these Golden-only guards.

Guest TUs include only scalar `golden_debug_entry.h`; native policy records
stay outside the guest layout census, just like the mod entry/bridge split.

At runtime `golden_image_spans.c` verifies each complete loose-file/terminal-
member domain and every span before atomic user-cache publication. Warm
reads recheck compiled span hashes. The independent SDL `Persona4Image`
preference identity prevents the existing cohort-pruning cache backend from
evicting M6's table cache. Neither path is a distributable image payload.

`--check-closure` prints every exact missing code-referenced object. It fails
unless each is one of the explicitly allowed named milestone dependencies;
omitting the allowances remains a strict failure. Allowed pending objects
are not ready, zero-filled substitutes, or permission to boot. Production
boot still refuses until actual sources and native owning seams qualify.
Synthetic `golden_image_spans` and `golden_l0_spans` tests cover cold/warm
verification, cross-block spans, nested CPK/BIN identity, stale/missing input,
partial/range refusal, a forged generic cache index, and exact image bytes.

The native `golden_debug` driver is an ordinary host test. Its automatically
cloned `golden_debug64`/`golden_debug64w` variants run in the corresponding ABI
scopes; only the Python-only `golden_debug_codegen` also carries `port64`.
This avoids selecting an unbuilt narrow driver during a port64-only build.

