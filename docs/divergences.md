# Divergences from the PS2 game

<!-- Generated from config/divergences.json by tools/divergences.py --write. Edit the JSON, not this page. -->

Where this port differs from the PS2 game **on purpose**, with the switch that selects each difference and the code that owns it. Differences that are bugs, missing features or measurement gaps are not listed here; the verification documents track those ([testing](platform/testing.md), [numeric determinism](platform/numeric_determinism.md), lockstep (private documentation)).

How to read an entry: **Game state** says whether the difference can change discrete game state (the things a PS2 save or a retail trace would show: RNG, battle numbers, story flags). Presentation-only entries (`no`) change what is drawn, heard or paced, never what the game decides. **Status** is `accepted`, `to-check` (part of the effect is not audited yet; the entry says what) or `diagnostic` (reachable only through a developer switch).

Defaults differ between a player run and a test or harness run: gates and tests run with no settings file (`scale:1`, `legacy` pacing, no mods, no packs), so every entry below is off or at the PS2 value in them unless the entry says otherwise ([settings](platform/settings.md#file-and-precedence)).

## Index

| Id | Difference | Switch | Game state | Status |
|---|---|---|---|---|
| [DIV-VIDEO-RESOLUTION](#div-video-resolution) | Render resolution above 640x448 | `video.resolution`, `P4PC_RESOLUTION` | no | accepted |
| [DIV-VIDEO-ASPECT](#div-video-aspect) | Widescreen camera (16:9 / auto / N:M) | `video.aspect`, `P4PC_ASPECT`, `video.cutscene_fov` ... | no | to-check |
| [DIV-VIDEO-MOVIE-FIT](#div-video-movie-fit) | Movie picture fit | `video.movie_fit`, `P4PC_MOVIE_FIT` | no | accepted |
| [DIV-VIDEO-DYNRES](#div-video-dynres) | Dynamic resolution | `video.dynamic`, `P4PC_DYNRES`, `P4PC_DYNRES_MS` | no | accepted |
| [DIV-VIDEO-WINDOW](#div-video-window) | Window, fullscreen, picture fit and presentation path | `video.fullscreen`, `video.width`, `video.height` ... | no | accepted |
| [DIV-VIDEO-VSYNC](#div-video-vsync) | Display vsync policy | `video.vsync`, `P4PC_VSYNC` | no | accepted |
| [DIV-VIDEO-DELTA-TIME](#div-video-delta-time) | Delta-time update above 30 Hz (field free roam) | `video.framerate`, `P4PC_FRAMERATE`, `P4PC_DT_LOG` ... | no | to-check |
| [DIV-RENDER-GLES-SEAM](#div-render-gles-seam) | RenderWare back end replaced by OpenGL ES / OpenGL | `P4PC_GL_API` | no | accepted |
| [DIV-RENDER-RAIN-HAZE](#div-render-rain-haze) | Rain haze: the GS's per-layer blend floor | always | no | to-check |
| [DIV-RENDER-THREAD](#div-render-thread) | Render thread, one frame in flight | `P4PC_RENDER_THREAD_DEPTH` | no | accepted |
| [DIV-PACING-CARRY](#div-pacing-carry) | Carry pacing on the scheduler clock | `P4PC_PACING`, `P4PC_PACE_LOG`, `P4PC_PACE_TRACE` | no | accepted |
| [DIV-PACING-PRACTICE](#div-pacing-practice) | Practice speed (p4.pace) | `p4.pace` | yes | accepted |
| [DIV-AUDIO-MIXER](#div-audio-mixer) | Native mixer instead of the SPU2 model | always | no | to-check |
| [DIV-AUDIO-LIMITER](#div-audio-limiter) | Output soft limiter | always | no | accepted |
| [DIV-AUDIO-VOLUME](#div-audio-volume) | Player volume and category gains | `audio.volume`, `P4PC_VOLUME` | no | accepted |
| [DIV-AUDIO-LATENCY](#div-audio-latency) | Audio output path (audio.latency) | `audio.latency`, `P4PC_AUDIO_LATENCY` | no | accepted |
| [DIV-INPUT-MAPPING](#div-input-mapping) | Keyboard and gamepad mapping, extra dead zone | `input.deadzone`, `input.kb.*`, `input.pad.*` ... | no | accepted |
| [DIV-INPUT-TOUCH](#div-input-touch) | Touch controls on phones | `input.touch_scroll`, `input.touch_layout` | no | accepted |
| [DIV-UI-CONFIG-ROWS](#div-ui-config-rows) | PC rows in the game's Config screen | always | no | accepted |
| [DIV-MOVIE-DECODE](#div-movie-decode) | Movies decoded by the port, not Sofdec | always | no | accepted |
| [DIV-SAVE-FOLDER-CARD](#div-save-folder-card) | Memory cards are host folders | `P4PC_SAVE_DIR` | no | accepted |
| [DIV-DISC-IN-PLACE](#div-disc-in-place) | The disc image is read in place | `game.iso`, `P4PC_ISO` | no | accepted |
| [DIV-MODS-LUAU](#div-mods-luau) | Luau mod API (opt-in packages) | `mods.enabled`, `mods.load_order`, `mods.directory` ... | yes | accepted |
| [DIV-PACKS-CONTENT](#div-packs-content) | Content packs (texture replacement) | `packs.enabled`, `packs.directory`, `P4PC_PACKS` ... | no | accepted |
| [DIV-MOD-CHALLENGE](#div-mod-challenge) | Bundled mod: Challenge modes | `mod:p4pc.challenge` | yes | accepted |
| [DIV-MOD-FUSION-ARTS](#div-mod-fusion-arts) | Bundled mod: Fusion Arts | `mod:p4pc.fusion-arts` | yes | accepted |
| [DIV-MOD-HARDMODE](#div-mod-hardmode) | Bundled mod: Hard mode | `mod:p4pc.hardmode` | yes | accepted |
| [DIV-MOD-PHYSSPLIT](#div-mod-physsplit) | Bundled mod: Physical Split | `mod:p4pc.physsplit` | yes | accepted |
| [DIV-MOD-PRACTICE](#div-mod-practice) | Bundled mod: Practice tools | `mod:p4pc.practice` | yes | accepted |
| [DIV-MOD-QOL](#div-mod-qol) | Bundled mod: Quality of life | `mod:p4pc.qol` | no | accepted |
| [DIV-MOD-RANDOMIZER](#div-mod-randomizer) | Bundled mod: Seeded randomizer | `mod:p4pc.randomizer` | yes | accepted |
| [DIV-GOLDEN-MODE](#div-golden-mode) | Golden mode (game.mode = golden) | `game.mode`, `P4PC_MODE`, `golden.hca_key` | yes | accepted |
| [DIV-HOST-SFD-KEY-GUARD](#div-host-sfd-key-guard) | SFD condition key bounds guard | always | no | accepted |
| [DIV-DIAG-PERTURBING](#div-diag-perturbing) | Developer switches that change behaviour | `P4PC_EE_ROUNDING`, `P4PC_HEAP_CHECK`, `P4PC_TRAP_CONTINUE` ... | yes | diagnostic |

## Video and presentation

### DIV-VIDEO-RESOLUTION

**Render resolution above 640x448**

- **PS2:** The GS draws a 640x448 frame.
- **Port:** The render target can be larger (native, native:N, WxH, scale:N). A player run with no setting draws at native:3 on a computer and native:2 on a phone; test and harness runs draw at scale:1, which is what the gates measure. Guest coordinates stay 640x448; UI coverage follows GS pixel cells.
- **Switch:** `video.resolution`, `P4PC_RESOLUTION`
- **Default:** player run: native:3 (computer) / native:2 (phone); gates: scale:1
- **Game state:** no, presentation only
- **How it shows:** Sharper 3D and UI edges; sampler rules are kept, so textures stay as the game filters them.
- **Status:** accepted
- **Code:** [`src/platform/config/p4cfg.c`](../src/platform/config/p4cfg.c), [`src/render/p4gl_context.c`](../src/render/p4gl_context.c), [`src/render/p4gl_readback.h`](../src/render/p4gl_readback.h)
- **Docs:** [`docs/platform/video_presentation.md`](platform/video_presentation.md)

### DIV-VIDEO-ASPECT

**Widescreen camera (16:9 / auto / N:M)**

- **PS2:** Every 3D camera has the fixed 4:3 view window.
- **Port:** With video.aspect 16:9, auto or any fixed N:M (21:9, 16:10), every perspective RenderWare camera (field, battle and event/cutscene cameras alike; camera-texture targets excepted) gets a horizontally wider view window while the vertical view is kept (Hor+). The view matrix, clip planes and bounding box are rebuilt from the wider window, so RenderWare's own culling widens with it. The interface stays 4:3 in the centre. video.cutscene_fov=wide additionally zooms event cameras the way PCSX2's widescreen patch does (docs/platform/video_presentation.md); the default (matched) keeps the Hor+ view described above.
- **Switch:** `video.aspect`, `P4PC_ASPECT`, `video.cutscene_fov`, `P4PC_CUTSCENE_FOV`
- **Default:** 4:3 (no change)
- **Game state:** no, presentation only
- **How it shows:** More of the world visible at the left and right edges; anything the game culls by its own 4:3 test (NPC, sector or effect visibility decided in game code, not in RenderWare) can pop at the screen edge. That game-side culling has not been audited (PS2PortAudit R9).
- **Status:** to-check (open: Audit game-side visibility decisions at 16:9, 21:9 and 32:9 (field sectors, NPCs, shadow/fog planes, dungeon walls).)
- **Code:** [`src/render/p4gl_camera.c`](../src/render/p4gl_camera.c), [`src/render/p4gl_context.c`](../src/render/p4gl_context.c)
- **Docs:** [`docs/platform/video_presentation.md`](platform/video_presentation.md), [`docs/renderer_port.md`](renderer_port.md)

### DIV-VIDEO-MOVIE-FIT

**Movie picture fit**

- **PS2:** Movies play at their authored picture with its letterboxing.
- **Port:** bars (default) keeps that picture; zoom fills the selected aspect uniformly with centred cropping; stretch fills non-uniformly. Decoded pixels, guest vertices and movie clocks are untouched; only the draw seam changes.
- **Switch:** `video.movie_fit`, `P4PC_MOVIE_FIT`
- **Default:** bars (no change)
- **Game state:** no, presentation only
- **How it shows:** Cropped or stretched movies when not bars.
- **Status:** accepted
- **Code:** [`src/render/p4gl_context.c`](../src/render/p4gl_context.c), [`src/movie/movie_upload.c`](../src/movie/movie_upload.c)
- **Docs:** [`docs/platform/movies.md`](platform/movies.md), [`docs/platform/video_presentation.md`](platform/video_presentation.md)

### DIV-VIDEO-DYNRES

**Dynamic resolution**

- **PS2:** Fixed 640x448 target.
- **Port:** Optional: with scale:2..8 the render scale moves between 1 and N (steps of 1/8) to keep GPU time per frame under a budget, measured by GPU timestamps on the render thread.
- **Switch:** `video.dynamic`, `P4PC_DYNRES`, `P4PC_DYNRES_MS`
- **Default:** off
- **Game state:** no, presentation only
- **How it shows:** Picture sharpness changes with scene cost.
- **Status:** accepted
- **Code:** [`src/render/p4gl_dynres.h`](../src/render/p4gl_dynres.h), [`src/render/p4gl_context.c`](../src/render/p4gl_context.c)
- **Docs:** [`docs/platform/video_presentation.md#dynamic-resolution`](platform/video_presentation.md#dynamic-resolution)

### DIV-VIDEO-WINDOW

**Window, fullscreen, picture fit and presentation path**

- **PS2:** A television signal; no window.
- **Port:** A resizable or fullscreen window (F11, Alt+Enter), a fit policy (stretch, 4:3 bars, integer multiple) and a present path (blit offscreen then fit, or draw directly) that the port chooses from the other video settings.
- **Switch:** `video.fullscreen`, `video.width`, `video.height`, `video.fit`, `video.present`, `P4PC_FULLSCREEN`, `P4PC_WINDOW_W`, `P4PC_WINDOW_H`, `P4PC_PRESENT_FIT`, `P4PC_PRESENT`
- **Default:** desktop player template: 1280x960 window, fit 4:3, present blit; no-file gates: 640x448, stretch, auto
- **Game state:** no, presentation only
- **How it shows:** Bars, scaling filters (nearest at 1:1, linear otherwise) and a window instead of a TV picture.
- **Status:** accepted
- **Code:** [`src/platform/config/p4cfg.c`](../src/platform/config/p4cfg.c), [`src/render/p4gl_context.c`](../src/render/p4gl_context.c)
- **Docs:** [`docs/platform/video_presentation.md#present-and-window`](platform/video_presentation.md#present-and-window)

### DIV-VIDEO-VSYNC

**Display vsync policy**

- **PS2:** The GS flips on the console's own vertical blank.
- **Port:** auto waits for the display's blank unless the display runs below 59 Hz; on always waits; off never waits. A 60 Hz display and the 60 Hz scheduler are not phase locked, so an occasional repeated or skipped display frame is possible; tearing is possible with vsync off.
- **Switch:** `video.vsync`, `P4PC_VSYNC`
- **Default:** auto
- **Game state:** no, presentation only
- **How it shows:** Occasional repeated frame or tearing.
- **Status:** accepted
- **Code:** [`src/platform/config/p4cfg.c`](../src/platform/config/p4cfg.c), [`src/render/p4gl_context.c`](../src/render/p4gl_context.c)
- **Docs:** [`docs/platform/video_presentation.md#pacing`](platform/video_presentation.md#pacing)

### DIV-VIDEO-DELTA-TIME

**Delta-time update above 30 Hz (field free roam)**

- **PS2:** One update every 33.3 ms (two VBLANKs); all game state advances in whole ticks.
- **Port:** With video.framerate above 30 (opt-in: every run, player or test, defaults to 30) the update runs at that rate while every task alive is one the delta-time roster knows (the field's free roam so far): continuous state (the player's step, heading turns, the camera's orbit and recovery, the animation clock, the filter blend) advances by the update's share of a tick, and everything discrete (counters, waits, animation switches, random draws, triggers, pad edges, the disc, sound and CRI services) stays on the 30 Hz tick. Held buttons and sticks are sampled every update. Any other game state (events, menus, battles, shops, loading, effects) runs the plain 30 Hz update, and at 30 the game's memory, draw calls, random draws and pad reads are those of a build without the mode.
- **Switch:** `video.framerate`, `P4PC_FRAMERATE`, `P4PC_DT_LOG`, `P4PC_DT_PROBE`
- **Default:** 30 everywhere (opt-in)
- **Game state:** no, presentation only
- **How it shows:** Smoother motion in the field at the chosen rate; NPCs and effects still step at 30 Hz in this slice; one whole-tick step of motion when the mode switches off; a mod's pad override and the lockstep tape act at the tick. Event, battle and random timing are designed to equal the PS2's at every rate and are only proven for the field walk so far.
- **Status:** to-check (open: Slice 1 covers the field free roam only: NPCs, followers, effects, events, battle and the menus still run at 30 Hz; the rate sweep proves the field walk (same distance in the same ticks at 30 and 60) and has not been run at 120 and 144 on the event, battle and RNG corpora; the audio path (no ADXM wait while the mode is on) has not been listened to on the owner's machine.)
- **Code:** [`src/platform/dt.c`](../src/platform/dt.c), [`src/platform/dt_core.c`](../src/platform/dt_core.c), [`include/p4pc/dt.h`](../include/p4pc/dt.h), [`src/platform/kernel_thread.c`](../src/platform/kernel_thread.c), [`config/mirror_fixes.txt`](../config/mirror_fixes.txt)
- **Docs:** [`docs/platform/delta_time.md`](platform/delta_time.md)

## Renderer

### DIV-RENDER-GLES-SEAM

**RenderWare back end replaced by OpenGL ES / OpenGL**

- **PS2:** RenderWare's PS2 pipeline drives the GS and VU1 microprograms.
- **Port:** The RenderWare device seam is replaced: atomics, world sectors, Im2D, Im3D and PTank draw through GLES 3.0 shaders (desktop OpenGL 3.3 core with P4PC_GL_API=gl); GS state that the game uses (alpha test with AFAIL pass, DATE, colour/depth masks, blend, frame/Z copies) is decoded into that state. No VU1 program runs.
- **Switch:** `P4PC_GL_API`
- **Default:** OpenGL ES 3.0 subset
- **Game state:** no, presentation only
- **How it shows:** Pixel differences against a PS2 capture on GPU rounding, filtering and driver behaviour; the scene gates bound them against retail captures.
- **Status:** accepted
- **Code:** [`src/render/p4gl_atomic.c`](../src/render/p4gl_atomic.c), [`src/render/p4gl_gl.c`](../src/render/p4gl_gl.c), [`src/render/p4gl_raster.c`](../src/render/p4gl_raster.c)
- **Docs:** [`docs/renderer_port.md`](renderer_port.md), [`docs/platform/video_presentation.md#present-and-window`](platform/video_presentation.md#present-and-window)

### DIV-RENDER-RAIN-HAZE

**Rain haze: the GS's per-layer blend floor**

- **PS2:** The GS computes a fragment's alpha as an integer ((texel alpha * vertex alpha) >> 7) and blends each layer into the 8-bit frame as Cd = Cd + ((Cs - Cd) * As >> 7), flooring every layer. The field rain's haze is about twenty screen-sized PTank sprites of fragment alpha 2 to 4 of 128, about seven of them over any pixel.
- **Port:** Im3D and PTank draws take the GS's fog stage and the integer fragment alpha (p4gl_im3d.c), which removed most of the rain's brightening (the port was 10 to 12 percent brighter than retail in rain, mean absolute difference 8 to 12 of 255 over the picture; now 5 to 8, the clear-weather floor is 2.5). The blend itself is the GL fixed-function blend on the 8-bit target, which rounds once per layer instead of flooring it, so a stack of faint layers still ends about 4 percent brighter than retail.
- **Switch:** none (always)
- **Default:** always (rain weather only)
- **Game state:** no, presentation only
- **How it shows:** Rain days are a little brighter than on a PS2, evenly over the 3D picture (the retail rain tone gate, scenes weather-*-w1 of the retail corpus, holds its size); clear and cloudy days are unaffected.
- **Status:** to-check (open: Exact only with framebuffer fetch (EXT_shader_framebuffer_fetch, present on Adreno and Mesa, absent on the RTX 4080's ES/core contexts): the shader would blend each layer itself with the GS's flooring. PerfSteps already adds that extension for the DATE path (the #extension placement after the header's precision lines solved there); a follow-up can reuse it for an exact Im3D/PTank blend where the extension exists and keep the fixed-function blend elsewhere.)
- **Code:** [`src/render/p4gl_im3d.c`](../src/render/p4gl_im3d.c), [`src/render/p4gl_atomic.c`](../src/render/p4gl_atomic.c)
- **Docs:** [`docs/renderer_port.md`](renderer_port.md)

### DIV-RENDER-THREAD

**Render thread, one frame in flight**

- **PS2:** The GS consumes the display list as the EE builds it.
- **Port:** The game thread records the frame's GL stream and a render thread replays it. The display is at most RENDER_THREAD_DEPTH (default 1) frames behind what the game has drawn.
- **Switch:** `P4PC_RENDER_THREAD_DEPTH`
- **Default:** depth 1
- **Game state:** no, presentation only
- **How it shows:** One extra frame of display latency at most.
- **Status:** accepted
- **Code:** [`src/render/p4gl_rt.c`](../src/render/p4gl_rt.c)
- **Docs:** [`docs/platform/render_thread.md`](platform/render_thread.md)

## Pacing and speed

### DIV-PACING-CARRY

**Carry pacing on the scheduler clock**

- **PS2:** The 60 Hz VBLANK and the game's two-wait update chain run on the console's hardware clock; a long frame costs whole ticks.
- **Port:** A player run uses P4PC_PACING=carry: the scheduler runs on a virtual clock that advances when every thread waits, and the host paces it, so a frame needing up to two ticks of host time still flips on time and a slow frame is made up by the idle time after it. The guest's sequence of VBLANK handlers, thread switches and timer callbacks equals a virtual-clock run's; only the real time between them changes. Test and harness runs use legacy. A hitch longer than three ticks moves the anchor to now instead of replaying lost time.
- **Switch:** `P4PC_PACING`, `P4PC_PACE_LOG`, `P4PC_PACE_TRACE`
- **Default:** player run: carry; test/harness: legacy
- **Game state:** no, presentation only
- **How it shows:** A frame that would drop a retail console to 15-20 fps on a slow host stays at 30 fps; audio and movie clocks stay real.
- **Status:** accepted
- **Code:** [`src/platform/kernel_thread.c`](../src/platform/kernel_thread.c), [`include/p4pc/pace.h`](../include/p4pc/pace.h)
- **Docs:** [`docs/platform/video_presentation.md#p4pc_pacing`](platform/video_presentation.md#p4pc_pacing)

### DIV-PACING-PRACTICE

**Practice speed (p4.pace)**

- **PS2:** The game runs at one speed.
- **Port:** The Luau pace service lets a mod change the scheduler's rate (quarters of normal speed); audio runs frame-driven and muted while paced.
- **Switch:** `p4.pace`
- **Default:** 4 (normal); only the practice mod requests another rate
- **Game state:** can change
- **How it shows:** The game runs faster or slower than normal.
- **Status:** accepted
- **Code:** [`include/p4pc/pace.h`](../include/p4pc/pace.h), [`src/platform/mods/lua_services.c`](../src/platform/mods/lua_services.c)
- **Docs:** [`docs/modding/lua.md`](modding/lua.md)

## Audio

### DIV-AUDIO-MIXER

**Native mixer instead of the SPU2 model**

- **PS2:** The SPU2 plays sample voices with its 4-point Gaussian interpolation and ADSR hardware; the IOP sound driver runs on the IOP.
- **Port:** The IOP sound driver is replaced at the packet level and a 64-voice SDL3 mixer (48 kHz stereo float) plays sample and stream voices. The SPU reverb network and the retail integer pitch tables are modelled; sample voices are resampled linearly, not with the SPU's Gaussian; the echo and delay effect modes' delay and feedback are not implemented (the game only sets the hall mode).
- **Switch:** none (always)
- **Default:** always
- **Game state:** no, presentation only
- **How it shows:** Slightly different high-frequency content on pitched samples.
- **Status:** to-check (open: Linear sample resampling against the SPU's 4-point Gaussian (PS2PortAudit R2): small and low risk, not yet decided.)
- **Code:** [`src/platform/sound/p4snd_mixer.c`](../src/platform/sound/p4snd_mixer.c), [`src/platform/sound/p4snd_reverb.c`](../src/platform/sound/p4snd_reverb.c)
- **Docs:** [`docs/audio.md`](audio.md)

### DIV-AUDIO-LIMITER

**Output soft limiter**

- **PS2:** The SPU2 clips a mix past full scale.
- **Port:** The output stage passes samples unchanged up to 0.9 of full scale and bends the excess smoothly into the last 10% through tanh, so the output never exceeds +-1 and no flat clipping buzz is produced. It has no state and no look-ahead.
- **Switch:** none (always)
- **Default:** always on; identity below the knee, bit for bit
- **Game state:** no, presentation only
- **How it shows:** Loud mixes sound slightly softer at peaks than a hard clip.
- **Status:** accepted
- **Code:** [`src/platform/sound/p4snd_mixer.c`](../src/platform/sound/p4snd_mixer.c), [`src/platform/sound/p4snd.h`](../src/platform/sound/p4snd.h)
- **Docs:** [`docs/audio.md`](audio.md)

### DIV-AUDIO-VOLUME

**Player volume and category gains**

- **PS2:** The game's own volume settings only.
- **Port:** audio.volume (0..100) scales the device stream after the mix; mods can set per-category gains (music, effects, voice, movie). At the defaults the product is exact. Offline test renders do not observe device volume.
- **Switch:** `audio.volume`, `P4PC_VOLUME`
- **Default:** 100
- **Game state:** no, presentation only
- **How it shows:** Quieter output at the player's choice.
- **Status:** accepted
- **Code:** [`src/platform/sound/p4snd_mixer.c`](../src/platform/sound/p4snd_mixer.c), [`src/platform/config/p4settings.c`](../src/platform/config/p4settings.c)
- **Docs:** [`docs/platform/settings.md`](platform/settings.md), [`docs/audio.md`](audio.md)

### DIV-AUDIO-LATENCY

**Audio output path (audio.latency)**

- **PS2:** The SPU2 streams to the speaker with a fixed hardware delay.
- **Port:** audio.latency picks how the device stream is delivered: normal (default; the system's own buffer, on Android AAudio without its low-latency mode), low (the fastest path the phone offers; some phones crackle) or safe (OpenSL ES with 40 ms queued ahead). The mixed samples are identical on every path; only the delay between the mix and the speaker differs, and the block size the mixer renders in does not change its output.
- **Switch:** `audio.latency`, `P4PC_AUDIO_LATENCY`
- **Default:** normal
- **Game state:** no, presentation only
- **How it shows:** A different delay between the picture and the sound at the player's choice; a phone may crackle on low.
- **Status:** accepted
- **Code:** [`src/platform/sound/p4snd_mixer.c`](../src/platform/sound/p4snd_mixer.c), [`src/platform/config/p4cfg.c`](../src/platform/config/p4cfg.c)
- **Docs:** [`docs/platform/settings.md`](platform/settings.md), [`docs/audio.md`](audio.md)

## Input

### DIV-INPUT-MAPPING

**Keyboard and gamepad mapping, extra dead zone**

- **PS2:** A DualShock 2 through libpad.
- **Port:** Keyboard keys and SDL gamepad buttons map to the PS2 buttons through input.kb.* and input.pad.*; L2/R2 can be analog triggers; an optional extra stick dead zone is applied on top of the game's own.
- **Switch:** `input.deadzone`, `input.kb.*`, `input.pad.*`, `P4PC_STICK_DEADZONE`
- **Default:** default key/button table in the player template; dead zone 0
- **Game state:** no, presentation only
- **How it shows:** Input feels different with a dead zone; the game sees the same libpad packets.
- **Status:** accepted
- **Code:** [`src/platform/pad/pad_sdl.c`](../src/platform/pad/pad_sdl.c), [`src/platform/config/p4settings.c`](../src/platform/config/p4settings.c)
- **Docs:** [`docs/platform/input.md`](platform/input.md), [`docs/platform/settings.md`](platform/settings.md)

### DIV-INPUT-TOUCH

**Touch controls on phones**

- **PS2:** No touch input.
- **Port:** Android draws an on-screen touch pad (a stick as a second source for the left stick, buttons, and a CONFIG pill) and, on mobile, swipes scroll the native menus (input.touch_scroll).
- **Switch:** `input.touch_scroll`, `input.touch_layout`
- **Default:** touch scroll on
- **Game state:** no, presentation only
- **How it shows:** On-screen controls and menu swiping on a phone.
- **Status:** accepted
- **Code:** [`src/platform/pad/pad_sdl.c`](../src/platform/pad/pad_sdl.c), [`src/platform/android/android_main.c`](../src/platform/android/android_main.c)
- **Docs:** [`docs/platform/input.md`](platform/input.md), [`docs/platform/settings.md`](platform/settings.md)

## Interface

### DIV-UI-CONFIG-ROWS

**PC rows in the game's Config screen**

- **PS2:** System > Config lists six options.
- **Port:** The six retail options are unchanged; display, volume and dead-zone rows, a Controls sub-list, rows registered by mods and the stock confirmation row follow them. The title screen's Config opens the same list.
- **Switch:** none (always)
- **Default:** always present in a player run
- **Game state:** no, presentation only
- **How it shows:** A longer Config screen with native row bars.
- **Status:** accepted
- **Code:** [`src/platform/config/p4settings.c`](../src/platform/config/p4settings.c), [`src/platform/config/p4settings_native.c`](../src/platform/config/p4settings_native.c), [`src/platform/config/native_rows_native.c`](../src/platform/config/native_rows_native.c)
- **Docs:** [`docs/platform/settings.md`](platform/settings.md)

## Movies

### DIV-MOVIE-DECODE

**Movies decoded by the port, not Sofdec**

- **PS2:** Sofdec decodes SFD movies through the IPU and its server stack.
- **Port:** The MWPLY API is replaced: the PC VFS, an SFD demuxer, an MPEG decoder and the ADX decoder produce frames and PCM. The movie audio voice drives the video clock. The normal path does not run Sofdec's ring/MPS/MPV/server stack.
- **Switch:** none (always)
- **Default:** always
- **Game state:** no, presentation only
- **How it shows:** Decoder-specific pixel and timing differences; the game sees the same MWPLY results.
- **Status:** accepted
- **Code:** [`src/movie/mwply.c`](../src/movie/mwply.c), [`src/movie/mpeg2_dec.c`](../src/movie/mpeg2_dec.c), [`src/movie/sfd_demux.c`](../src/movie/sfd_demux.c)
- **Docs:** [`docs/platform/movies.md`](platform/movies.md), [`docs/audio.md`](audio.md)

## Saves and disc

### DIV-SAVE-FOLDER-CARD

**Memory cards are host folders**

- **PS2:** A PS2 memory card on a memory card bus.
- **Port:** libmc2 is a host folder per port (mc0, mc1). Host file work completes at submission; the supported entry points are listed in the doc; Delete, Rename, GetDir and the others trap. PS2 card saves import through the importer.
- **Switch:** `P4PC_SAVE_DIR`
- **Default:** save/ beside p4pc.ini
- **Game state:** no, presentation only
- **How it shows:** Saves are ordinary folders; the game sees libmc2 results in the console's encoding.
- **Status:** accepted
- **Code:** [`src/platform/memcard/ps2_memcard.c`](../src/platform/memcard/ps2_memcard.c), [`src/platform/memcard/import_card.c`](../src/platform/memcard/import_card.c)
- **Docs:** [`docs/platform/saves_memcard.md`](platform/saves_memcard.md)

### DIV-DISC-IN-PLACE

**The disc image is read in place**

- **PS2:** The DVD drive and its seek and transfer timing.
- **Port:** The player's own disc image is read through a VFS (CVM containers, ISO9660 index, overrides and mod layers); read completions are published at the next scheduler frame. There is no install step.
- **Switch:** `game.iso`, `P4PC_ISO`
- **Default:** path from the first-run prompt
- **Game state:** no, presentation only
- **How it shows:** No disc seek delays; load timing follows the scheduler.
- **Status:** accepted
- **Code:** [`src/platform/files/vfs.c`](../src/platform/files/vfs.c), [`src/platform/files/sce_cdvd.c`](../src/platform/files/sce_cdvd.c), [`src/platform/config/p4iso.c`](../src/platform/config/p4iso.c)
- **Docs:** [`docs/platform/disc_cri.md`](platform/disc_cri.md), [`docs/platform/playing.md`](platform/playing.md)

## Mods and packs

### DIV-MODS-LUAU

**Luau mod API (opt-in packages)**

- **PS2:** No mod layer.
- **Port:** Packages selected in mods.enabled can replace files, edit tables and run Luau against capability-checked services. An empty selection keeps retail behaviour; P4PC_MODS=0 disables the selector.
- **Switch:** `mods.enabled`, `mods.load_order`, `mods.directory`, `P4PC_MODS`
- **Default:** none enabled (retail behaviour)
- **Game state:** can change
- **How it shows:** Whatever the enabled package changes.
- **Status:** accepted
- **Code:** [`src/platform/mods/lua_services.c`](../src/platform/mods/lua_services.c)
- **Docs:** [`docs/modding/README.md`](modding/README.md), [`docs/modding/files.md`](modding/files.md)

### DIV-PACKS-CONTENT

**Content packs (texture replacement)**

- **PS2:** Original textures only.
- **Port:** Packs selected in packs.enabled replace textures by a stable per-texture key; the original-only dump worker can export them. Opt-in.
- **Switch:** `packs.enabled`, `packs.directory`, `P4PC_PACKS`, `P4PC_PACK_DIR`
- **Default:** none enabled
- **Game state:** no, presentation only
- **How it shows:** Replacement artwork.
- **Status:** accepted
- **Code:** [`src/platform/p4content.c`](../src/platform/p4content.c)
- **Docs:** [`docs/platform/content_packs.md`](platform/content_packs.md)

### DIV-MOD-CHALLENGE

**Bundled mod: Challenge modes**

- **PS2:** No challenge rules.
- **Port:** Optional rules fixed at New Game (for example Ironman: a terminal battle loss locks, never deletes, the run's saves). Every rule off by default.
- **Switch:** `mod:p4pc.challenge`
- **Default:** off
- **Game state:** can change
- **How it shows:** Locked saves and changed rules when enabled.
- **Status:** accepted
- **Code:** [`mods/p4pc.challenge/main.luau`](../mods/p4pc.challenge/main.luau)
- **Docs:** [`docs/modding/README.md`](modding/README.md)

### DIV-MOD-FUSION-ARTS

**Bundled mod: Fusion Arts**

- **PS2:** No weapon fusion.
- **Port:** Adds weapon fusion to the Velvet Room once the castle is cleared (a Persona and an unequipped weapon are consumed). Off by default.
- **Switch:** `mod:p4pc.fusion-arts`
- **Default:** off
- **Game state:** can change
- **How it shows:** A new Velvet Room command and forged weapons.
- **Status:** accepted
- **Code:** [`mods/p4pc.fusion-arts/main.luau`](../mods/p4pc.fusion-arts/main.luau)
- **Docs:** [`docs/modding/README.md`](modding/README.md)

### DIV-MOD-HARDMODE

**Bundled mod: Hard mode**

- **PS2:** The original difficulty.
- **Port:** One HARD tier and three feature packages (enemy rules, boss play, party kit), armed at the next New Game and saved with the run; a loaded save keeps the rules it started with. Tuning lives in files/DATA/HARDMODE/TUNING.TXT. Off by default.
- **Switch:** `mod:p4pc.hardmode`
- **Default:** off
- **Game state:** can change
- **How it shows:** Harder battles, changed rewards and boss behaviour.
- **Status:** accepted
- **Code:** [`mods/p4pc.hardmode/main.luau`](../mods/p4pc.hardmode/main.luau)
- **Docs:** [`docs/modding/README.md`](modding/README.md)

### DIV-MOD-PHYSSPLIT

**Bundled mod: Physical Split**

- **PS2:** One Physical damage type.
- **Port:** Slash, Strike and Pierce replace Physical for weapons, skills and enemy attacks, with per-type affinities. Off by default.
- **Switch:** `mod:p4pc.physsplit`
- **Default:** off
- **Game state:** can change
- **How it shows:** Three physical damage types and new icons.
- **Status:** accepted
- **Code:** [`mods/p4pc.physsplit/mod.ini`](../mods/p4pc.physsplit/mod.ini)
- **Docs:** [`docs/modding/README.md`](modding/README.md)

### DIV-MOD-PRACTICE

**Bundled mod: Practice tools**

- **PS2:** No practice tools.
- **Port:** Warp to any field, stage a calendar day, change pace and grant passives, for practice runs. Off by default.
- **Switch:** `mod:p4pc.practice`
- **Default:** off
- **Game state:** can change
- **How it shows:** Warps, a changed date and speed when enabled.
- **Status:** accepted
- **Code:** [`mods/p4pc.practice/main.luau`](../mods/p4pc.practice/main.luau)
- **Docs:** [`docs/modding/README.md`](modding/README.md)

### DIV-MOD-QOL

**Bundled mod: Quality of life**

- **PS2:** The original menus and help text.
- **Port:** Optional UI features, such as help text that shows the game's actual numbers (power, hits, accuracy, costs). Every feature off until switched on.
- **Switch:** `mod:p4pc.qol`
- **Default:** off
- **Game state:** no, presentation only
- **How it shows:** Longer descriptions and extra menu options.
- **Status:** accepted
- **Code:** [`mods/p4pc.qol/main.luau`](../mods/p4pc.qol/main.luau)
- **Docs:** [`docs/modding/README.md`](modding/README.md)

### DIV-MOD-RANDOMIZER

**Bundled mod: Seeded randomizer**

- **PS2:** Fixed skills, items and enemies.
- **Port:** With RANDOMIZE NEW GAMES on, the next New Game generates a run from a 32-hex-digit seed; the run is saved with the game and spoiler logs are written beside the settings file. Off by default.
- **Switch:** `mod:p4pc.randomizer`
- **Default:** off
- **Game state:** can change
- **How it shows:** A randomized run.
- **Status:** accepted
- **Code:** [`mods/p4pc.randomizer/main.luau`](../mods/p4pc.randomizer/main.luau)
- **Docs:** [`docs/modding/README.md`](modding/README.md)

## Golden mode

### DIV-GOLDEN-MODE

**Golden mode (game.mode = golden)**

- **PS2:** The PS2 game.
- **Port:** A separate mode built from the player's own Persona 4 Golden (Steam) install. Where Golden's own behaviour is undefined it follows the Switch-defined result, not the Steam fault: integer divide by zero gives 0 and INT32_MIN / -1 gives INT32_MIN with an anomaly counter; an invalid f32-to-s64 conversion saturates (NaN gives 0); stack corruption and unbacked indices are rejected as malformed input. The remaining Golden deviations are recorded in the Golden documentation (a dedicated golden-deviations spec is in progress and is not linked here until it lands).
- **Switch:** `game.mode`, `P4PC_MODE`, `golden.hca_key`
- **Default:** ps2
- **Game state:** can change
- **How it shows:** Golden mechanics instead of the PS2 game's.
- **Status:** accepted
- **Code:** [`src/platform/config/game_mode.c`](../src/platform/config/game_mode.c)
- **Docs:** [`docs/golden_mode/README.md`](golden_mode/README.md)

## Host safety guards

### DIV-HOST-SFD-KEY-GUARD

**SFD condition key bounds guard**

- **PS2:** An out-of-range SFD condition key reads or writes past the 100-entry table (undefined).
- **Port:** The native getter and setter accept only unsigned keys below 100. An invalid key makes the getter write zero and return zero, and the setter return zero without stores. Valid keys behave bit for bit as before.
- **Switch:** none (always)
- **Default:** always
- **Game state:** no, presentation only
- **How it shows:** Only for undefined inputs the retail game never produces; the first refusal is logged.
- **Status:** accepted
- **Code:** [`src/platform/sfd_condition_guard.c`](../src/platform/sfd_condition_guard.c)
- **Docs:** [`docs/porting.md`](porting.md)

## Developer switches

### DIV-DIAG-PERTURBING

**Developer switches that change behaviour**

- **PS2:** n/a
- **Port:** Switches for tests and diagnosis that a player run never sets: P4PC_EE_ROUNDING=near (host rounding instead of the EE's round toward zero), P4PC_HEAP_CHECK=1 (debug headers perturb heap layout), P4PC_TRAP_CONTINUE=1 (continue after a named trap), P4PC_VIRTUAL_CLOCK and P4PC_TURBO (virtual time, no real-time pacing). Results from a run that sets one are not comparable with retail.
- **Switch:** `P4PC_EE_ROUNDING`, `P4PC_HEAP_CHECK`, `P4PC_TRAP_CONTINUE`, `P4PC_VIRTUAL_CLOCK`, `P4PC_TURBO`
- **Default:** unset
- **Game state:** can change
- **How it shows:** Different arithmetic, layout or timing from a normal run.
- **Status:** diagnostic
- **Code:** [`include/p4pc/hostmath.h`](../include/p4pc/hostmath.h), [`src/platform/config/p4cfg.c`](../src/platform/config/p4cfg.c)
- **Docs:** [`docs/platform/numeric_determinism.md`](platform/numeric_determinism.md), [`docs/platform/threads_kernel.md`](platform/threads_kernel.md)

## Adding an entry

Add the entry to `config/divergences.json` in the change that adds the switch, mod or behaviour, run `python tools/divergences.py --write`, and mark the paragraph that documents it with `<!-- divergence: DIV-... -->`. `tests/divergences_test.py` fails for a player setting, bundled mod or documented divergence the register does not have.
