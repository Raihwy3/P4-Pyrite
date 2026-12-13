# Golden cue sheets and HCA audio (M8d)

## Provenance and licence gate

The cue/container readers are original project implementations from public
format facts and measurements of the owner's local Steam build 10836033.
No protected executable code, RE notes or third-party ACB/AWB implementation
is an implementation input. Game data and decoded WAVs stay on the owner PC.

Public framing references (facts only, no copied implementation):
- [CRI ACB](https://reverseengineering.wiki/index.php/Format:CRI_ACB)
- [AFS2/AWB](https://reverseengineering.wiki/index.php/Format:AFS2_(AWB))
- [HCA](https://reverseengineering.wiki/index.php/Format:HCA)
- [Cue graph](https://reverseengineering.wiki/index.php/Fact:CRI_ACB/behavior/Cue_to_waveform_chain)

Audio decoding uses the already shipped **FFmpeg 7.1.1** `libavcodec` HCA
decoder under **LGPL-2.1-or-later**, with the HCA-only alignment patch below.
Exact upstream tarball SHA-256:
`733984395e0dbbe5c046abda2dc49a5544e7e0e1e2366bba849222ae9e3a03b1`.
Review inputs are FFmpeg tag `n7.1.1`, `libavcodec/hcadec.c`,
`libavcodec/hca_data.h`, `libavformat/hca.c` (extradata protocol only),
and the upstream configure dependency declarations. The decoder uses FFmpeg's
internal CRC, floating-point DSP and transform utilities; no external library,
new vendored source or new runtime library is introduced. No decoder code is
copied into the port. It remains dynamically linked and replaceable.

The only added configure component is `--enable-decoder=hca`. Existing
`--enable-decoder=mpeg2video --enable-parser=mpegvideo
--enable-decoder=adpcm_adx`, avcodec/avutil/swscale and shared-library policy
stay intact. `--disable-everything`, avformat/device/filter/swresample,
program/network/autodetection exclusions stay intact. GPL, nonfree and version3
components stay disabled; `ffmpeg_license_test` preserves the LGPL checks and
also requires HCA in release builds. Package notices explicitly identify the
modified FFmpeg; its original source, exact recipe and patch ship together.

## Container contract

An ACB is an `@UTF` Header row whose binary cells hold nested cue, waveform,
synth and sequence tables and optionally `AwbFile`. Numeric values are big
endian. Data-cell offsets are relative to the table's data area. Reuse the
CPK UTF reader; bound each accessed binary cell independently. Cue names
index CueTable, and CueTable references a waveform, synth or sequence graph;
a waveform's ID addresses its memory or external wave bank, not a row index.
Shared waves, multi-wave cues and nested synth references are not interchangeable
with the first waveform in the file.

AFS2 has a 16-byte little-endian header, variable-width ID and offset tables,
`count + 1` offsets, alignment and a 16-bit HCA subkey. Round each start up to
alignment; the next raw offset is its end (do not round that end up). Validate
table sizes, monotonic extents, IDs and every selected payload. Older ACBs can
embed ITOC-only CPK banks; these use the existing CPK framing.

HCA tags are compared after clearing bit 7. The `fmt` chunk supplies channels,
sample rate, block count, encoder delay and terminal padding. Every block has
1024 source samples; audible duration is `(blocks * 1024 - delay - padding) /
rate`. `comp`/`dec` supply fixed block size. Loop positions are source block
indices with start delay/end padding. Bounded packet reads and header/block
CRC checks precede successful decode; unknown framing is refused explicitly.

## Private key source (owner decision D4)

The user enters `[golden] hca_key` in their own `p4pc.ini`: 1–16 hexadecimal
digits, optional `0x`. Empty or zero means **no key**. Keyed audio is refused
before opening a decoder without a user key. Malformed key settings produce
only a generic error. There is no embedded key, public-key fallback, derivation,
key CLI argument or key environment variable.

FFmpeg 7.1.1 consumes HCA header bytes followed by ten extradata bytes:
big-endian u64 user key, then big-endian u16 AWB subkey. This deliberately
does not enable libavformat or its `hca_lowkey`/`hca_highkey` options.
Generic setting getters redact the private key; the decoder uses a dedicated
numeric getter. Keys are not included in diagnostics, source fingerprints,
WAV receipts or capture settings. Lockstep config snapshots blank only the
secret value and preserve all non-secret bytes.
Numeric temporary copies are explicitly cleared after handoff. The owner's
INI, live config and FFmpeg decoder retain the key as needed; raw OS
register/stack crash dumps are not a secure-memory boundary. The redaction
contract covers structured diagnostics, crash metadata and captures, not
arbitrary process-memory access (Main's privacy ruling).

FFmpeg 7.1.1 implements cipher 0 and 56, not cipher 1. The adapter explicitly
refuses cipher 1 rather than inventing a decoder; it is absent in this install.

The mixer producer seam is `p4snd_golden_cue_start/update/done/destroy`.
The caller retains the parsed ACB/bank and pumps from its producer thread;
no HCA decode runs in the SDL mixer callback. The existing mixer/resampler,
music/effects/voice categories, output device and gain path are reused.
The seam executes the fixed-rate profile in
[`acb-sequence-playback.md`](specs/re/acb-sequence-playback.md): Type0 starts
all track/reference occurrences, relative millisecond waits accumulate, note-ons
are nonblocking, and end markers do not stop children. Nested origins, repeated
references and delayed zero-sample children retain independent lifetimes.
An empty cue completes without inventing a waveform. Output-frame delays are
applied by the existing mixer; decoding remains entirely on the producer.

`p4_golden_acb_resolve` is a topology inventory, not a playback predicate.
`p4_golden_acb_plan` emits selected occurrences, starts and a finite max-end
bound, or an explicit named refusal. It validates terminal events, payload
widths, selectors, clock ratios, optional indices and actual recursion.
Every alternative is validated; only selected notes launch. Notes are sorted
chronologically with authored order retained at equal starts.

M8d3 executes the specified parameter programs rather than recognizing a
210-byte default marker. Gain/random range, the strict probability43 gate
(including100's draw and rejection endpoint), pitch versus frequency
reservation, event-clock scale, pan/center/LFE, envelope fields, filter resets
and normalized bandpass knobs are decoded independently. Unsupported values
outside the committed measured profile refuse by name. Codecs remain
unchanged; the39 old RIFF sheets still refuse **CODEC11**.
Integer opcode71 delays hold the source until its scheduled start; they are
not a mute that consumes decoded samples. A nonintegral output-frame delay
retains the named fractional-time refusal. Opcode80's unsigned second byte
adds a separate context-priority accumulator (including255), never gain.

`p4_golden_acf_qualify` checks the two measured ACF hashes and
`p4_golden_acb_set_dry_acf` retains its original API name while attaching the
registered snapshot for both dry and DSP playback. Category6 contributes0.5,
the other measured authored category gains1. Category occupancy is per cue,
not per note. Known IDs2/8/9 retain capacities4/1/2; admission outside that
closed capacity profile requires an otherwise idle session. Dynamic
limit/steal, same-group contention and external category changes are not
guessed. Unity CRI caller/category controls and producer serialization are
explicit witness preconditions; the normal host controls still apply once.

DSP voices use independent producer-filled PCM rings and a shared-within-cue
float render path: resampling → voice bandpass → complete authored/category/
pan/envelope/send matrices → BUS1 Reverb or BUS2 Bandpass→plugin-lowpass →
post-pan links → MasterOut. BUS3..7 are unlinked, not dry copies.
Retail nonempty plans take this path, even when authored controls are neutral,
except the owner-authorized legacy dry-loop compatibility profile below.
Synthetic dry fixtures also retain their port renderer. Unlisted named buses
have no route; they do not default to
unity. Actual inherited named entries remain multiplicative, with same-source
repeated writes last-writer. The installed default bus pan matrix is applied
after each wet chain and once at MasterOut, not once per incoming edge.
The mono pan law is now the specified polynomial equal-power projection, not the
older dry port's unity duplication. Complete dirty matrices interpolate,
not their separate factors. Reverb retains the3500ms constructor budget,
five serial allpasses, nine independently damped combs, and strict ended
block clock. Filter state and denormal flushing persist over native blocks.
Stereo filters reuse one coefficient design but keep independent channel histories.
The scalar recurrence implements the specified transfer, not a claim of
bit-identical eight-sample-expanded retail evaluation.

The committed old/modern AisacTable and GraphTable schemas are parsed with
typed float cells, signed destinations and validated ordered linear points.
Coincident controls retain their step semantics. Mutable serialized cache
fields are not initial gains. Each source's scalar fields precede its
controllers in a nearest-first fold; time graphs continue while children
outlive their event program. Gain graphs multiply; angle graphs feed the
same pan law. Output/server conversion uses the qualified port quantum,
not a claim to the still-OPEN fractional retail clock.

`p4_golden_acb_seed_player` expands supplied seeds, seeds persistent ordinary
and worker player streams from the selected global stream, and never reseeds
per cue. `p4_golden_acb_set_worker` switches streams without resetting history.
Alternatively install an inclusive callback with `p4_golden_acb_set_random`.
Worker recognition belongs to the caller; no integer-thread-ID approximation
is invented. Type4 state remains per sheet/sequence row. Planning consumes
choices and parameter draws: a caller that inspects a plan must pass that
same plan to `p4snd_golden_cue_start_planned`, not plan again at launch.

Named `pending:A1-*`, `pending:A3-*`, `pending:A5-*` and `pending:A6-*`
refusals retain concurrent shared-state arbitration, dynamic category
contention, waveform-loop stop/release and modulated/fractional clocks.
DSP sessions are isolated until their effect tails drain; a second live
DSP cue is refused rather than inventing cross-cue shared-bus arbitration.
Three-dimensional playback without caller source/listener state is refused;
the specified cone/distance/orientation/Doppler laws are available as the
typed `p4_golden_spatial` kernel. Unseen schemas/types/events remain explicit
unsupported-input refusals, separately from actual spec-OPEN behavior.
The named port default **`raw-single-HCA-dsp-pending`** preserves the
pre-M8d2 baseline42351 raw single-HCA loop seam: authored DSP, scheduled
start and authored category controls are not applied; raw unity gain and the
caller's category/explicit loop selection are used. Each cue is labelled
**`fallback:raw-single-HCA-dsp-pending`**, retains **`pending:A5-loop-stop`**
and **`proven:false`**. This is not authored-DSP coverage.
The owner census pins exact fallback membership by SHA256 of compact JSON
sorted `(path, cue ID)` keys:
`ccb3e628e1f0292abd4f1eddd130faace16f3cb34a4bc9920d2663574d15cbe8`.
The census contains168 eligible single-occurrence cues; this is measured,
not a hardcoded count gate. The multi-wave BGM cue382 remains refused by
`pending:A5-loop-stop`. No cue-ID eligibility exclusions are introduced.
The owner gate requires fallback-key equality and preserves every audible
M8d2 baseline cue. Existing metadata, bank and header bounds still apply.
**M12 audio obligation:** listen in game to a sample of raw-fallback loops.
Authored DSP loop lifetime/stop support remains OPEN and is the obligation
that will lift this port default. The plan flag and runtime fallback query
expose the unproven status to callers.
DSP witness selection and tail checks require an enabled DSP occurrence;
raw-fallback loops cannot serve as evidence for authored filter coverage.


Finite duration without stateful effects remains the latest scheduled
waveform end (or later terminal event), with each waveform bounded by
`ceil(N*48000/SamplingRate)` and integer milliseconds mapping to48
frames. The last stateless native block may be shorter than256 frames.
`CueTable.Length` is never a cutoff. The labelled legacy dry-loop seam and ADX
voice routes are retained. Other retail DSP loop overrides retain the named
A5 refusal.
For non-looping HCA with no repeat/seek and authored NumSamples at least the
HCA-valid count, N is the decoder's block-count/delay/padding window. Larger
ACB counts neither loop nor synthesize silence. Already-qualified shorter
port bounds are retained separately; this does not assert their retail policy.
Stream plans now take their paired AWB so this source end is known before launch.
Owner-local witnesses include authored before/after PCM plus explicitly
labelled diagnostic BUS1/BUS2 routes through the same decoder/mixer. These
test-only route overrides never qualify an unsupported plan, claim an
authored wet route, or change shipping bus defaults.

DSP processing uses native chunks of at most256 frames behind a bounded pending
buffer, independent of the SDL caller's240-frame pulls. Finite completion
waits for voices, filter-state drain and bus callbacks, then for the emitted
pending samples. `p4snd_golden_cue_output_frames` reports that qualified port
count. This is not the unresolved exact combined retail-tail equivalence.
The release kernel clamps authored release to at least5ms; external loop-stop
policy remains refused. Decoding never runs or allocates in the mixer callback.

`golden_dsp_test` exercises independent coefficient/impulse, RNG, pan, envelope,
AISAC and Reverb-tail witnesses. The owner-only Steam driver renders before/
after DSP WAVs for available representative profiles and records measured
RMS/duration/hashes. `--dry-mix` is an explicitly labeled diagnostic baseline,
only after a complete successful plan; it is never a fallback for a refusal.

`golden_audio_headless_cli` runs the same planner, decoders, voice mixer and
DSP recurrences as an explicitly sample-driven console renderer. It has no
SDL device, pacer or GUI OS-shim dependency; its recursive mutex uses native
Windows critical sections (POSIX pthreads on proof hosts). Run the existing
owner-only Steam driver with this binary when desktop injection prevents an
ordinary SDL-linked CLI from starting. Inspect the Windows executable and its
FFmpeg DLL import tables for `user32`, `gdi32` and SDL before relying on this
headless path. This changes neither private-asset/WAV locality nor the
driver's owner-PC-only assertions, and does not configure desktop hooks.

Console initialization requires `P4PC_CONFIG=<private INI path>` or `none`.
`P4CFG_CONSOLE` retains the real shared INI/mode/key reader, but omits SDL
preference discovery, settings writes and video policy. The module's parser
and writer share private table/path/cache state and parsing helpers; the
target-only selection avoids exposing that state through a new internal ABI.
The Windows build gate also rejects every SDL-named link symbol.

The target opts into `P4PC_HEADLESS_NO_GUEST_INJECTION` so its `64`/`64w`
twins do not acquire the generic test helper's guest memory, OS shim or
`user32` dependencies. Windows links run a fail-closed CMake import-table
check for `user32`/`gdi32`/SDL; an unreadable table also fails the build.


## Installed framing census (2026-11-12)

Owner-local metadata measurement against every matching row of the M7c
inventory, with each object's SHA-256 checked before parsing, found:

| Object/table | Count |
|---|---:|
| ACB files | 630 |
| External AFS2 AWB files | 1,100 |
| Embedded AFS2 / ITOC CPK / empty banks | 589 / 39 / 2 |
| Cue rows / cue-name rows | 3,631 / 3,631 |
| Waveform rows / synth rows | 3,425 / 3,605 |
| Sequence rows / track rows | 3,592 / 3,462 |
| Cue ReferenceType 3 (sequence) / 2 (synth) | 3,592 / 39 |
| HCA waveform EncodeType 2 / other EncodeType 11 | 3,386 / 39 |
| Memory / streamed waveform rows | 2,361 / 1,064 |

Counts retain nested and installed-locale duplicates. ACB distribution:
594 in `data.cpk`, 12 each in `data_c.cpk`, `data_e.cpk`, `data_k.cpk`.
M7c's independent HCA header census measured all 3,386 as cipher 0 (clear).
No real-file key is needed or derived. Keyed refusal/supplied-key protocol
qualification therefore uses synthetic fixtures in addition to real clear
Steam decode. EncodeType 11 is not misrepresented as HCA.

An owner-local follow-up census of all 3,631 cue graphs at `42351a3d7` found
the following reference-edge counts. Repeated references are counted, not
deduplicated; this is topology, **not** a claim that all referenced waves
play simultaneously. The owner-local audio receipt retains every cue row.

| Referenced waves | Cue count |
|---|---:|
| 0 | 707 |
| 1 | 2,563 |
| 2 | 183 |
| 3 | 123 |
| 4 | 25 |
| 5 | 23 |
| 6 | 2 |
| 7 | 2 |
| 8 | 2 |
| 11 | 1 |

75 newer headers declare 96 columns; their trailing `PaddingArea`,
`StreamAwbTocWork`, `StreamAwbAfs2Header` are outside the declared row width.
516 headers declare 64 columns and 39 declare 31. The additive selected-column
UTF opener reads Header's needed cells and validates their bounds while not
accessing those unused work columns. The original strict CPK UTF opener is
unchanged. All accessed nested tables use the ordinary UTF reader.


The 1,100 external AWBs contain 51,050 bank entries: 1,064 HCA and 49,986
legacy ADX-signature entries (`80000024` in the M7c metadata inventory).
The 39 older memory-CPK waveform payloads are RIFF, not HCA. These payloads
are retained as bounded bank spans; this milestone does not mislabel them
as decoded HCA. In total the native bank census covers 53,411 entries,
including 3,386 HCA and 50,025 non-HCA spans.

A zero-file ITOC partition can still contain a valid nonempty UTF packet with
zero rows. The memory-CPK reader validates that packet against `FilesH == 0`;
it does not confuse an empty table with a missing binary cell.

## Actual Golden voice route

The explicit English `sound/adx2/en/v*.awb` voice banks contain ordinary ADX,
not HCA and not an accompanying ACB. Main's measured-format ruling requires
the voice witness to use one of these real banks; a character SE is not
relabeled as voice.

`golden_adx.c` bounds the ADX header, fixed 18-byte/channel packets and original
sample count, then incrementally feeds the existing **unchanged**
`src/movie/adx_dec.c`. The queue stays bounded and the last 32-sample packet
is trimmed to the header's sample count. Encrypted/unsupported ADX framing is
refused. No new codec or decoder implementation is introduced.
`p4snd_golden_awb_voice_start` looks up a numeric AWB ID and reuses the existing
stream voice in the voice category. Both Golden start APIs refuse PS2 before
dereferencing input buffers or creating a decoder/device.

## Cue duration and loop authority

CRI's public [waveform information contract](https://game.criware.jp/manual/native/adx2_en/latest/structCriAtomExWaveformInfoTag.html)
defines the cue waveform's `num_samples` as its total sample count. The ACB
`NumSamples` is metadata, not permission to read beyond the codec's produced
window. The paired finite-HCA proof uses HCA EOF when NumSamples is larger:
`blocks*1024-delay-padding` source frames, with no fabricated silence. This
supersedes the earlier blanket overlong-metadata refusal. The existing port
still trims separately qualified shorter bounds and does not append codec guards.
`WaveformExtensionDataTable` supplies sample-coordinate loop overrides
`[LoopStart, LoopEnd)`; absent overrides use HCA's bounded loop metadata.

Measured example, without payload: BGM cue1, bank wave30, 48kHz stereo.
ACB: 4,511,762 samples, extension loop [716,938, 4,511,762).
HCA: 4,409 blocks, encoder delay2,038, padding650, 4,512,128 available samples.
HCA's own loop metadata resolves to the same ACB interval. The extra366
decoded guard samples are not part of this cue. This is a generic
container-duration rule, not a cue-ID exception. The synthetic suite covers
shorter port bounds, larger metadata ending at finite HCA EOF, and independent ACB loop ranges.
The real music witness selects a looping stereo track longer than10s rather
than relabeling a short sound stored in the same BGM bank.

## HCA SIMD window alignment patch

`ci/ffmpeg-7.1.1-hca-window-alignment.patch` is a one-line LGPL-2.1-or-later
change to upstream `libavcodec/hca_data.h`: `DECLARE_ALIGNED(32)` on the HCA
window constant. No coefficients, arithmetic, other decoder or CPU dispatch
changes. The plain array landed at RVA0x6bdf8 (8 modulo16) in the reviewed
llvm-mingw i686 DLL. Its SIMD `vector_fmul_window` executed `movaps` on that
unaligned pointer and faulted; this is not a port stack-alignment workaround.

Every dependency recipe applies the same checked-in patch after unpacking the
pinned tarball. A byte-for-byte installed patch sentinel invalidates old cached
deps even when the decoder option list is unchanged. Shipping corresponding
sources preserve `ci/<platform>/build_deps.sh` and `ci/ffmpeg-7.1.1-hca-window-alignment.patch`
relative to each other, with notices identifying FFmpeg as modified. The
stereo HCA decode regression runs on Win32 as well as the other CPU lanes.
The fix is upstreamable; it has not been submitted upstream in this session.
