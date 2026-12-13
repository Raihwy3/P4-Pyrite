# Golden battle effects: M8f-1

M8f-1 is the authorized decoder/structural-qualification part, not the M8f-2 renderer.
Source authority is the 26 committed `specs/re/m8f-*.md` documents at
`6c6c7f95c5985825809157cceacafbdab4a205ed`, including the localized HFLC
correction and primitive-dispatch supplement (not a renderer closure). The integration base merges M10 + M8c2
(`09a4b821d`) with M8d2 (`1bb739aa2`); no combined landing tip was available.

## Implemented wire profile

`p4_golden_effect_parse` takes an explicit grammar: BED400, untagged EPL, EP,
AMD/CHNK attached effects, TRCK, P2A, TLP0 or HFLC. It performs a bounded validation
pass before allocating one immutable byte owner and one graph allocation. Root,
bank, slot, part, descriptor, primary/adjunct, stream/frame, image, AMD member,
name and EDGE nodes retain their wire spans and unknown/padding/suffix bytes.
Offsets are native source offsets, never guest addresses or serialized pointers.
The owner must outlive every borrowed view. `p4_golden_effect_free` retires it;
it does not manage GPU work or live playback instances.

BED has two physical 32-slot banks and separate live prefixes. FE slots are not
dereferenced; FF may only reference an earlier, available slot. FD/native pointer
forms refuse. EPL bit0 clone takes precedence over bit1 sharing; references name
earlier wire parts, not shared mutable primitives. EP offsets are descriptor-relative,
EPL descriptor offsets root-relative and BED resource offsets BED-relative.
Nested EP/EPL/AMD graphs have depth and operation budgets. P2A validates stream,
group, paired, scalar and texture indices without guessing embedded image sizes.
TLP consumes only its counted images; retained suffixes never create more frames.
TRCK retains exact stream/member tails, defaults and signed helper projections.
AMD E0/E2, E1/E3, ADDMOT and EDGE keep distinct tags, copied-child bounds, groups,
flags, raw names and suffixes. Descending attached-EPL helper ranges are retained,
not expanded/rejected. EDGE projections expose both native converted triples.
HFLC retains all buckets/names, including complete 24-byte-zero blank slots in any bucket;
lookup uses the native leading-zero-adjusted raw-digest `strcmp` semantics and first
wire match, not full-digest equality. The caller computes the digest over exact raw
bytes; this decoder does not invent generic image/cache/HD precedence.

The decoder preserves primary parameter bytes; it does not execute primitive,
filter, shader, animation, RNG, audio or playback callbacks. GMO/legacy model
adjuncts remain bounded model spans for the existing M8c owner. Raw texture adjuncts
are likewise for M8a; parsing them is not texture installation. PB/PIB0 refuses
`pending:M8f-O06`; the exact eight-byte dummy refuses `pending:M8f-O07` rather than
becoming an empty formation. Unknown versions, invalid framing, pointer markers,
forward references and out-of-bounds spans are errors with path/offset diagnostics.

## Admission stays closed

There is no decoder registration, formation-handle construction, shared common49
publication, readiness mutation or cast-route lifting in M8f-1. The actual shared
`p4_game_skill_effect` cast seam refuses Golden mode with
`pending:M8f-res:skill-cast (M8f-O03/O04/O05/O06)` before either legacy BED or SE
filename construction. Its PS2 branch is unchanged. The composed provider's existing
`M8f-res:battle-common-14A8-1490` obligation remains unchanged.

Every pinned W01..W18 card is **not rendered**. `golden_effect_cli --witnesses`
reports named OPEN refusals tied to each card; the witness test joins those statuses
to exact paths/hashes from the committed tables. O03 (primitive/backend) and O06
(legacy/EDGE/remaining qualification) are conservative admission gates on all cards;
O04 (P2A/filter composition) and O05 (image-owner/protected lookup qualification)
additionally remain on W01..W16. These are an unqualified admission matrix, not a
claim that every OPEN family occurs in every root. No partial, proxy, fallback or
blank PNG is generated or accepted. M8f-2 must refine each card against real
resources after the writer closes the substantive semantics and then exercise
real transformed units, independent clocks, audio/message followers and ownership.

## CPU qualification

- `golden_effect_test`: synthetic normal/malformed/truncation/recursion/sharing,
  ownership, version, helper, suffix, EDGE and HFLC comparison vectors.
- `game_skills_native`: actual cast-seam Golden refusals and unchanged PS2 scalar
  selection, alongside its pre-existing native lifecycle tests.
- `golden_effect_witnesses`: all 18 pinned identities and truthful named refusal
  statuses; no rendered/decode-complete claim from this structural test.
- `golden_effect_census`: optional owner-local hash-checked install stream through
  the production C decoder. Set `P4PC_GOLDEN_STEAM`, `P4PC_GOLDEN_INVENTORY` and
  optionally `P4PC_GOLDEN_EFFECT_OUT` (metadata receipt). It checks 4400 core roots /
  881 identities, the committed recursive core totals and 1121 combined AMD members.
  Game bytes remain on the owner PC and are never written to receipts or sent to CI.

No third-party decoder or new dependency was added. These clean-room framing
routines use the project's license. Standard four-scope CPU proofs and packaging /
PS2 isolation still apply; tests alone do not qualify rendering or lift P4.
