# P4PyriteCTR: New 3DS bring-up build

This is an experimental native port of the USA PS2 Persona 4 executable
(`SLUS_217.82`). It is **not yet qualified as playable**. The build and host
regressions pass; the new renderer still needs a visual and gameplay check in
Azahar or on a New 3DS. No frame-rate, battle-completion or save-round-trip claim
is made by the host tests.

## Build and prepare

Install devkitARM, libctru, citro3d and the devkitPro tools (including `picasso` and
`3dsxtool`), plus Clang, Python, make and an archive downloader (curl or Python). From the repository root:

```sh
P4PC_JOBS=1 python3 platform/3ds/build_3ds.py --stage all -j 4
python3 platform/3ds/check_host.py
python3 platform/3ds/prepare_sd.py '/path/to/your/Persona 4 USA.iso' /path/to/output/P4PyriteCTR
```

`P4PC_JOBS=1` keeps the mirror's contract checks serial, including in sandboxes
where Python 3.14's forkserver sockets are unavailable. The 3DS compilation still
uses the requested four workers. Subsequent builds track source/header/toolchain
and flag changes; an unchanged build reuses the mirror, ABI and object files.
The media stage builds pinned LGPL FFmpeg 7.1.1 (MPEG-2/MPEG-1 and ADX,
libavcodec/libavutil/libswscale) and the bundled BSD-licensed OpenDSP library.
The FFmpeg source archive is checksum-verified and cached under build/3ds/ffmpeg/.
The build script and OpenDSP setup are adapted from ThieviusCTR.

If using the binary ZIP instead of a source checkout, unpack it and run
`python3 prepare_sd.py '/path/to/your/Persona 4 USA.iso' /path/to/output/P4PyriteCTR`
from the unpacked folder; it uses the included executable.

Copy the prepared `P4PyriteCTR` folder to `SD:/3ds/P4PyriteCTR/`, then launch
`P4PyriteCTR.3dsx` from the Homebrew Launcher on a **New 3DS / New 2DS**.
Existing installations can rename their `P4BrassCTR` folder to `P4PyriteCTR`
to carry over the disc files, saves, and overrides together. The new build
also recognizes the old folder when the new folder has no game executable.
The folder contains:

- `P4PyriteCTR.3dsx`
- `SLUS_217.82` (extracted from your ISO, verified against the supported hash)
- `SLUS-21782.iso.0`, `.1`, ... (1 GiB parts; the last may be smaller)
- `save/` (memory-card files live under `save/mc0` and `save/mc1`)

The full ISO is about 4.4 GB and cannot be copied as one file to a FAT32 card.
The runtime also accepts an unsplit `SLUS-21782.iso` in an emulator's SD folder.
The preparation tool refuses existing game output and leaves saves alone.
Do not rename, omit or change the size of the numbered parts.

Set `P4_3DS_SSAA=1` when running the build command to try native 2×2
supersampling. It renders 3D and UI into an 800×480 target and averages samples
on the transfer to the 400×240 LCD. It uses four times the render-target memory
and increases GPU work. If the larger target cannot be allocated, the build
falls back to 400×240.

Loose replacement files go in `SD:/3ds/P4PyriteCTR/mods/` and mirror the
game's file paths. Put compatible portrait replacements in `mods/DATA/BUSTUP/`
and a compatible font at `mods/DATA/FONT/FONT0.FNT`. Files in `mods/` take
precedence over the same files in the old `override/` folder. Missing files
fall back to the disc. Restart the game after adding or removing replacements.

On a Linux host with a C compiler, you can import Golden's English dialogue
and battle voices from your Steam installation. From the repository root run

```sh
python3 platform/3ds/import_golden_voice.py "/path/to/Persona 4 Golden" /path/to/SD/3ds/P4PyriteCTR
```

Use `--language ja` for Japanese. The importer keeps the PS2 voice IDs, repacks
the ADX clips into compatible AFS banks, and installs them in `mods/DATA/SOUND/`.
Missing Golden banks fall back to the PS2 disc. Existing conflicting sound
replacements are refused. The import needs temporary space on the destination
of approximately 1.1 GiB for English voices.

Audio uses bundled OpenDSP firmware through the NDSP API; no Nintendo firmware
dump is needed. If OpenDSP initialization fails, the runtime tries standard NDSP
with your own DSP firmware, then a silent clock if neither backend opens.
Music, sound effects, voices and movie ADX audio share the 48 kHz stereo mixer.

## Controls and first check

A confirms, B cancels, X is Triangle/menu, Y is Square. L/R map to L1/R1;
ZL/ZR map to L2/R2. The Circle Pad and C-Stick map to the two PS2 sticks.
D-pad retains its usual role. Select opens Config during field movement.
Start opens the TV forecast. Press Start, B or Close forecast to dismiss it.

The default lower screen uses the original prompt, cursor and stacked Load
Game, New Game and Config sprites from the disc. Tap a command or use the
D-pad and A. B returns to the prompt.

Enable **Config → UI → Violet Title** for the animated stars and triangular
touch layout. New Game is on the left, Load Game on the right and Config
below. Both styles use the original logo. The choice persists in
`violet-title.cfg` and takes effect when the title menu next opens.

Config → UI → Pyrite UI is on by default. Turn it off to restore the PS2
field HUD lettering, dialogue box, animations and text positions. The
touchscreen history and reply controls work in both styles. Both HUDs
use the original animated stripes, blue gradient and weather sprites.
The choice is saved in `pyrite-ui.cfg` and is independent of Violet Title.
The game controls when weather and the room name appear.

In town, the lower screen shows the protagonist, date, money, playtime,
social stats and six upcoming days of weather. Two symbols on a day show
a change in weather from left to right. Tap the forecast to open the TV
forecast, even when the story locks the menu. In dungeon fields the level
and equipped Persona return. Tap the graph for Status or the Persona strip
for Persona when the menu is available. SELECT opens Config. In Config,
tap ON or OFF directly, or tap the option name to toggle it. In the
X menu, the D-pad and touchscreen share the highlighted command and help text.
Hold a row to preview it, then lift to open it. S.Link appears when unlocked.
Quest opens the quest log through System, so Back from the log returns to
System. Use the arrows to adjust values and choose Confirm at
the Config root to apply changes. Slide off a button before lifting to cancel.
Use the physical controls inside submenus without a touch panel.

Config uses the game's own menu and groups options into Graphics, Controls,
UI and Gameplay. Dialogue Smoothing is in Graphics.
Tap a choice row on the lower screen to select and confirm it. Tap the lower
screen when the orange advance ring appears.

In battle, tap an available command while the command wheel is open.
Grey commands are unavailable. In battle lists, read the entries on top and
tap Previous, Next, Confirm or Back below. Use the physical controls for
target selection.

1. Check that the title is visible and responds to A, B and the D-pad.
2. Start a new game and advance dialogue; FMVs should play with sound; Start retains the game's normal skip behavior.
3. Check that characters and scenery appear and that movement/camera input works.
4. Check an early battle, then save at a save point. Restart and load that save.
5. Retain `p4pyrite.log` and `p4pyrite_out.log` from the app folder if anything fails.

The bottom screen stays black during videos. The test build stops at
unimplemented retail calls so the log identifies the first blocker.

## Current implementation and limits

The PICA backend draws UI/textures, atomic meshes, Im3D effects and particles.
The default mesh renderer submits triangle arrays. In loaded fields, eligible
static materials keep their prepared vertices in GPU memory and project them
on PICA. Large static triangle lists skip groups entirely outside the viewport.
Both screens render at native resolution on a normal launch. Hold L to compare
against the CPU-only mesh path or R to try compact 16-bit indices in loaded fields.
The title and loading screens use arrays in every mode. CPU skinning remains
in the shared mesh cache, with its invariant-data fast path enabled. The
renderer keeps perspective W, applies material colour, basic lighting/fog,
texture transforms, blending, depth and alpha tests, and preserves submission
order when recycling its vertex buffer. Texture uploads use Morton tiles and
support clipped partial updates. Both mesh and UI UVs convert the game's
top-down V to PICA coordinates, including padded textures. Always-pass depth
tests retain their depth writes. UI, meshes and effects all consume the GS
blend factors, including additive flares, reverse subtraction and fixed alpha;
the framebuffer receives source alpha. The shader is built from source.

Retail persona/enemy limits and model IDs, fusion iteration and compendium
addresses retain their upstream defaults when desktop expansion systems are
disabled. The earlier zero-return stubs caused null compendium writes.

SFD movies use the existing program-stream demuxer and synchronized movie player
with real MPEG video and ADX audio decoders. On 3DS, MPEG-2 decodes at half
resolution (normally 320x224), while the guest retains its original dimensions.
A CPU converter writes BT.601 RGB565 directly in PICA tile order, and a background
reader prefetches the SFD. Hardware Y2R conversion is not implemented yet. Movie auto-skip is disabled. Playback speed
and DSP output still need checking in Azahar Plus and on hardware.

Framebuffer feedback, camera textures/shadow maps, destination-alpha
and exact PS2 blend/alpha-failure behavior remain incomplete. Lighting/fog and
line rasterization are approximations. Azahar Plus measurements of the previous
GPU-mesh build reached about 16 FPS in the menu and 8–10 FPS in some animated
sections; this remains below a playable target. Renderer logs include indexed
GPU mesh counts, GPU time, GPU-wait time, texture-upload time, mesh preparation,
cache lookup/build, skinning, and scheduler sleep time. Cache and skin times are
subsets of mesh time; these are elapsed times, not hardware CPU utilization.
The audio mixer now tries New 3DS core 2, then the system core with a 30% time
allocation, then the default core. Startup logs record the selected core, and
separate audio timings report mixing cost. The effect on FPS still needs a
matching emulator/hardware run. Wall time is no longer reported as CPU busy time.
Frame submission flushes dirty buffer ranges instead of the entire linear heap,
and the guest VBlank scheduler supplies frame pacing without an extra C3D wait.
Replaced/deleted GPU mesh buffers are retained until the next GPU completion. Optional desktop mod/Golden/save
import systems remain disabled; ordinary retail memory-card files are used.

Run `python3 platform/3ds/check_media.py --iso /path/to/your/Persona4.iso`
for the movie decoder and mixer tests (host FFmpeg development libraries needed).
The retail test checks all 480 frames of P4CT019.SFD and its complete non-silent
48 kHz stereo ADX stream. These checks do not prove physical DSP output.

The host checks execute production geometry, texture/submission and split-disc
code under AddressSanitizer and UndefinedBehaviorSanitizer. They cover material
transforms, invalid indices, texture patch clipping, fan expansion, vertex-buffer
recycling, GS blend decoding through the actual GL shim to GPU submission,
optional-feature flag storage, save-slot names, reads crossing 4 GiB,
and SD preparation validation. Disc regressions also cover the startup size
probe closing its stream before the ELF load and VFS mount, including stdio
reusing a stream address for an unrelated file. A recording GPU
mock checks submitted data and queued GPU-buffer lifetimes; it does not emulate
PICA rasterization. The shader arithmetic test executes the actual shader text
against production CPU transforms over 960 vertices, covering lighting, zero
normals, fog, UV transforms, second UVs and environment maps. It does not model
PICA float24 rounding. LeakSanitizer
is disabled because this execution sandbox does not support its process tracing.

For an emulator check outside this sandbox:

```sh
python3 platform/3ds/probe_3ds.py --wait 60 --screenshot
```

Populate `build/3ds/probe/data/azaharplus-emu/sdmc/3ds/P4PyriteCTR/` with your
prepared game files first. The probe launches an isolated New 3DS Azahar profile.
It fails on Xvfb/emulator startup failure and removes old logs/screenshots before
a run; a stale screenshot is never reported as a successful boot. For an existing
X display, add `--existing-display --display :0`.

The optional scheduler-size hook preserves the retail 128 KiB buffer. Its earlier
zero-return stub produced an undersized allocation; the monthly script copy then
overwrote CDVD request nodes and left New Game on the loading screen. The actual
mirrored scheduler init/copy states pass with the April script from the split disc
(109,456 bytes), retaining adjacent request memory. Run
`python3 platform/3ds/check_newgame.py --iso /path/to/SLUS-21782.iso` after building
the mirror/ABI manifest to repeat that check. This does not qualify the subsequent
gameplay or movie sequence. Heap checking remains opt-in (`P4PC_HEAP_CHECK=1`).
The kernel's separate script/message pool also retains its retail 0x62000-byte
extent; a zero-return stub previously left its 500 metadata records and live
messages outside the allocated block, producing repeated `malloc error` output.
The same isolated check runs the real pool allocator through script/message
allocations, release and reuse, and verifies adjacent memory. Retail allocation
sizes for item UI and battle action work are retained by their size hooks too.
Native movie logs record the source path and periodic frame/audio progress so a
black screen can be distinguished from a stalled player in subsequent runs.

When linear GPU memory runs out, mesh and texture allocations can reclaim cached
mesh storage into CPU RAM. Queued GPU readers finish before the old storage is
released; those meshes retain the CPU draw path and their original vertex data.
Texture allocations retry after reclamation and log a remaining failure. Backend
checks cover protected buffers, pending readers, fallback vertex contents and an
injected texture allocation failure. This does not yet verify the colored-strip
corruption reported in the April 11 station scene.

Skinning preserves aligned loads, unit-weight shortcuts and safe in-place VBO
updates. Pose reuse checks matrix, vertex, normal, weight, index and static
attribute bytes, so edits at unchanged source addresses invalidate it. Host
checks compare fast skinning against the reference, stress guest allocation,
and verify streaming-buffer recycling. Direct VFP math shortcuts in the VU0/RW
helpers trade some PS2 floating-point edge behavior for speed; their whole-game
visual and behavioral equivalence is not established by these checks.

`dist/P4BrassCTR-video-recovery.3dsx` was made by removing the startup
instruction that forces heap checking on.
All other bytes match the preserved newer executable. Normal source startup
also leaves heap checking opt-in. The reported overwrite remains unresolved;
this recovery has not yet been boot-tested in Azahar Plus. It includes the
user build's video changes, rather than the older menu-tested fallback.
