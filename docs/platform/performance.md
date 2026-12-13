# Performance and profiling

[Platform index](../platform.md) · [Numeric invariants](numeric_determinism.md)

## Optimized builds

Optimized player builds use `-O2 -g1 -fno-strict-aliasing -fwrapv -fno-omit-frame-pointer`.
`P4_OPT` changes the level (`O0` only for investigating a suspect); `P4_DEBUG_INFO`
selects debug data. Decomp RenderWare `-O4` flags are followed by `-O3`. Line tables
and frame pointers retain profiler/debugger/crash-stack usefulness.

The decomp uses `-mno-implicit-float` on the reference x86 mirror so EE 128-bit byte
copies do not become aligned `movaps` operations on 4-aligned m2c locals. Do not fix
undefined behavior by dropping optimization. Mirrored `RwMatrix` layouts and matrix-bearing
locals keep required 16-byte alignment. Misaligned quadword interpreter cases are invalid
cases, like misaligned word loads, not evidence that native unaligned typed access is safe.

x86 `p4_vu0_madd` (`src/vu0.c`) evaluates two SSE2 lanes together, preserving double
product, float truncation, double accumulator addition and final float truncation.
It is not FMA or the EE scalar adder. DAZ/FTZ, signed zero, NaN/infinity, lane masks,
vf0, broadcasts and aliases retain scalar result bits. Other CPUs keep the scalar path.
`vu0_helpers` compares 262,144 deterministic edge/full-bit-pattern cases across masks
and broadcasts on both host ABI variants.

## Player telemetry

Player runs log frame-time statistics per area, game-thread CPU time and audio underruns without any switch; see
[diagnostics](diagnostics.md). The switches below are for investigations.

## Profiling

- `P4PC_PROFILE=<hz>` samples the game thread (`src/platform/profile.c`): Linux SIGPROF
  CPU time; Windows suspends it from a sampler thread and observes wall time, including waits.
  Unset and `P4PC_PROFILE=0` both leave the sampler off; ordinary players enable
  neither the sampler nor its report writer.
- `P4PC_PROFILE_EVERY=<flips>` selects report interval. `P4PC_PROFILE_HANG=<seconds>`
  emits the last samples if no flip arrives for that interval.
  `P4PC_PROFILE_FROM=<flip>` delays starting the sampler; the Windows sampler
  owns a separate waitable timer and closes it at thread exit. Optional
  `P4PC_PROFILE_TIMESTAMPS=1` precedes each existing sample with `PROF-AT <ns>`
  and records report output as `PROF-REPORT <start_ns> <end_ns> flip <n>`.
  The ring retains the most recent2048 records (160KiB on x64 including timestamps).
  `P4PC_PROFILE_HITCH_MS=<integer milliseconds>` additionally dumps on the game
  thread after a slow flip, rather than printing while it is suspended.
  `PROF-HITCH <start_ns> <end_ns> flip <n> samples <count>` identifies that
  interval; the report's own work cannot retrigger another hitch dump.
  Each timestamp/sample pair holds the stdio lock so concurrent audio span
  records cannot split the existing sample wire format.
  At high sample rates choose a bounded burst and report outside the interval
  being diagnosed: printing samples and enumerating modules itself causes stalls.
  The original `MOD`, `PROF` and `PROF-END` records remain unchanged.
- `tools/profile_report.py boot.log symbols.txt` needs `nm -n` / `llvm-nm -n` output
  from the exact executable. Windows relocation/ASLR resolution also needs
  `--image path/to/p4pc64w.exe`. Full-width `PROF` PCs and `MOD base size name` ranges
  preserve x64 identity. Older low-word logs also need the matching image.
- A relocated Windows log without relocation input is rejected, not misattributed to the
  final symbol. Reports show self/inclusive samples, modules and the first executable caller
  recovered from library stacks (a frame-pointer-dependent heuristic, not ETW/perf attribution).
- `P4PC_PROFILE_SPANS=1` adds native `PROF-SPAN` records for physical VFS reads,
  synchronous reads, asynchronous submit/completion/wait boundaries, public EE
  allocator calls, audio mixing/RPC/ADX decoder calls, and Windows sleep calls.
  Fields are start/end monotonic nanoseconds, thread identity (Windows TID;
  POSIX pthread token), operation, requested count, result, detail and context
  (the rest of the line). Counts/details are operation-specific: heap calloc
  retains count/element-size separately; physical disc detail is byte offset.
  The accepted ADXF partition state-machine body remains untouched: its physical
  reads are observable through VFS, but ADXF-specific submit/completion spans
  are not emitted.
  `PROF-EXTENT <disc_offset> <size> <canonical_key>` dumps the already-built
  immutable disc index once; raw-sector reads can intersect several extents and
  must not be guessed to belong to one file. Physical read spans exclude the
  existing provenance observer, which still sees the same bytes in the same order.
  Absolute `P4PC_PROFILE_SPANS_FROM_NS`/`P4PC_PROFILE_SPANS_UNTIL_NS` bound logging.
  `P4PC_PROFILE_SPANS_SLOW_US=<microseconds>` suppresses shorter heap, audio/mixer
  and sleep output records (1000 is a useful low-volume diagnostic setting).
  Calls are still timed; physical reads and async submit/completion/wait records
  remain complete, irrespective of this threshold. The default0 retains all
  records. This avoids hundreds of synchronous stderr writes during one effect's
  allocation burst; such full-output diagnostic stalls are not shipping hitches.
  Disabled span hooks read no clock, format no records, and resolve no paths.
  Enabled logging is diagnostic overhead, not an unprofiled speed measurement.
- `P4PC_GLSTATS=1` reports driver calls and swap time every 1000 frames (it runs the driver on the game thread; see
  [render thread](render_thread.md)).
- `P4PC_PACE_TRACE=<csv path>` records paced scheduler-return intervals and main
  host-thread CPU accounting as `flip,timestamp_ns,period_ns,thread_cpu_ns,thread_cpu_delta_ns`,
  using the same observer as `P4PC_PACE_LOG`. CPU-accounting failure is `UINT64_MAX`,
  not zero; Windows accounting resolution is coarser than its nanosecond units.
  It is disabled under virtual time. Buffered output flushes every 60 intervals;
  forced termination can lose the final partial buffer. This measures scheduler
  cadence, not display scanout. The game normally presents at **30 Hz** on the
  60 Hz scheduler: use **>40 ms** for hitches, not the legacy logger's >20 ms count.
- `P4PC_PACING=carry|legacy` chooses how a real-time run paces the game's 60 Hz tick ([video presentation](video_presentation.md#pacing)): `carry`
  (the player default) runs the scheduler on virtual time and paces it from the host clock, so a frame that needs up to two ticks of CPU still
  flips every two ticks; `legacy` counts the host clock itself, and a frame over one tick (16.7 ms) of CPU work drops to 3-4 ticks. `P4PC_PACE_LOG=1` adds
  the carried time's sleeps, resyncs and lateness to its 600-flip line. `P4PC_KT_WHY=1` prints every wait of the game thread over 0.4 ms per flip, with
  the call chain and the waker of a sleep.
  The wait for a tick sleeps to `KT_SPIN_NS` (50 us; 300 us on macOS) before it and spins the rest with the CPU's pause hint (it used to spin 300 us of an empty loop at each of
  the 60 ticks a second); `P4PC_SPIN_US=<0..2000>` sets the tail (0 sleeps all the way) and `P4PC_PACE_LOG=1` adds how late the sleeps woke and how long the spin took.
  The carried clock repays a tick served late out of the next sleep, so the cadence does not depend on the tail.
- `P4PC_CPU_MASK=<hex>` (Android) keeps every thread of the process on the CPUs of the mask, to see how the game runs on fewer or slower cores:
  `f` is cpu0-3, the four little cores of a Snapdragon 865; `33` is two little and two mid cores. A watcher re-applies it every 200 ms; the
  start-up line in `boot.log` says how many threads it set and how many the kernel refused. Without root this is the only way: `adb shell`
  or `run-as` `taskset` on the app is refused by SELinux. It changes the CPUs only, not the GPU or its driver.
- `P4PC_GPU_TRACE=<csv path>` enables native ARB timer-query timestamps on desktop
  GL or EXT disjoint-timer-query timestamps on GLES/ANGLE. Four preallocated banks
  impose at least two frames of result latency. Results are fetched only after
  the bank's final query is available; a busy ring drops a sample rather than
  stalling. Disjoint timers, context loss, unsupported capabilities, marker
  overflow and pending teardown samples have explicit non-`ok` receipts.
  A process-exit handler records pending/incomplete tails without any GL calls,
  so exit ordering cannot introduce a GPU wait or query a destroyed context.
  The deterministic host fixture sets its environment through `p4_os_setenv` so
  Windows DLL and executable CRT environments cannot diverge; Linux large-file
  `fopen64` adapters retain the same exact reviewed tracing callers as `fopen`.
  Frame timestamps surround submitted GPU work and end **before** the display swap;
  scene, framebuffer feedback/post-effects, UI, movie and present segments sum
  to the frame interval. This is GPU timeline elapsed time, not active/busy time.
- `P4PC_GL_HITCH_TRACE=<csv path>` records shader-compile/link, upload, draw,
  buffer allocation/orphaning, clear/copy/blit, readback/flush/error-query,
  timer-query submission/poll/result and display-swap **API wall elapsed** times
  in the SDL performance-counter time base. These are not thread CPU time or
  GPU execution durations; driver work may be deferred.
  Compile/link and texture-upload events retain every call.
  Other potentially blocking API rows are emitted at >=1ms to avoid millions
  of CSV writes for fast timestamp polls/draws. GL statistics retain call counts.
  The existing GL-statistics function-pointer wrappers carry these opt-in hooks;
  ordinary unobserved draws retain their original entry points.
  Shader creation remains lazy and uses the driver's normal cache; there is no
  application program-binary cache or startup prewarm. The cold-NVIDIA study
  found compile stalls only before the first ready field, during startup/title
  and loading, not in the measured town/dungeon/battle/event/Velvet gameplay.

Do not use an intrusive Windows sampled run as the unprofiled speed measurement.
The same profiler works with `p4pc_viewer`.

## Draw-call savings that keep the picture identical

The translation to GL is measured by the records a frame sends to the driver (`P4PC_RENDER_THREAD_STATS=1` prints them per frame) and, on a phone, by the time the render
thread needs for them. Each saving below has an environment switch (`=0` restores the old behaviour, for A/B captures and for diagnosing a driver) and changes no pixel.

- **Alpha-test pass culling** (`P4PC_PASSCULL`). The game's models use the GS alpha test with the failure mode "write the colour, skip the depth write", which the port draws
  as two draws: fragments that pass the test, then fragments that fail it. The fragment alpha is the product of the vertex, material and texture alpha, and each factor is
  interpolated or filtered, so the product stays inside the product of the ranges (the port keeps the smallest and largest alpha of each material's triangles, of each
  skinned mesh per upload, and of each plain texture it uploads). With a margin above the fragment shader's float error, a draw whose fragments cannot all pass skips the
  first pass and one whose fragments cannot fail skips the second (`src/render/p4gl_passcull.h`, tested against the shader's comparison by `alpha_pass_cull`). Textures
  with padding, border addressing, frame and camera textures and authored or movie uploads are treated as unknown, so they keep both passes. In a crowded street (North
  Shopping District, a phone with an Adreno 650) 394 of the 790 model draws per frame were such second passes: 313 of them were dropped, draws per frame fell from 992 to
  679 and the records sent to the driver from 6481 to 5075, with identical captures at three frames.

- **The same pass culling for UI and effect draws** (`P4PC_PASSCULL`). Immediate-mode (Im2D) sprites and Im3D/PTank effects use the same failure mode, and a typical HUD
  sprite uses ATST NEVER: its first draw discards every fragment and its second draws all of them. A NEVER draw now issues only the second draw with the alpha function
  switched off (it cannot discard anything), which also removes the two uniform calls that inverted the test around it. Im2D draws whose vertex and texture alpha bounds decide
  the test get the same treatment as model draws (plain triangles only; AA lines, rectangle-cell transport, frame or camera textures, border addressing and textures with an
  unknown alpha range keep both draws). North Shopping District on the phone (Adreno 650): the ~100 HUD quads of the frame went from 4 records per quad (two draws, two
  uniform calls) to 1 draw.

- **One vertex array per cached mesh** (`P4PC_ATOMIC_VAO`). A model's cached vertex and index buffers and its four attribute pointers are set up once in a vertex array
  object, and a draw binds that one object instead of two buffers and four pointers (six records became one). A freed cache entry hands its vertex array to the next entry
  built; the GL table has no `glDeleteVertexArrays`, and every reuse rebinds both buffers and all four pointers. North Shopping on the phone: 5075 records per frame
  became 3947 (the render thread's measured busy time 12.5 to 11.2 ms), with identical captures.

- **One uniform call per model draw** (packed per-draw values). A model draw used to set about a dozen uniforms (matrices, light directions and colours, fog, the
  alpha test, the material colour and flags), each a recorded call. The atomic shaders now read all of them from one array of 20 `vec4` (`uD`), written by one
  `glUniform4fv` when the values differ from what the program holds. The shader code is unchanged (macros name the array's parts) and every value is the same float, so the
  pixels are the same bytes; integers and flags travel as small exact floats.

- **Merged draw runs** (render thread, `P4PC_RT_MERGE`). Runs of three or more "upload four vertices, draw the strip" pairs (HUD sprites, text) become one upload and one draw
  in the render thread's executor, with the last pair left alone (see `render_thread.md`). The picture is unchanged: the primitives keep their order and the joins between strips
  are zero-area triangles. Per frame on the phone: the castle floor has 5 runs and 258 driver calls saved, North Shopping District 100 saved and the school classroom 106.

- **Program binary cache** (`P4PC_PROGCACHE`). Every program (the model and UI shaders, movie conversion, the present blit) is built through `p4gl_gl_build_program`. When the
  context supports program binaries (OpenGL ES 3.0 and desktop GL 4.1 and later; the probe line shows `program_binary=1`, and the context must report at least one binary
  format), the linked binary is written to `<preferences>/shadercache/<driver>-<key>.bin` and a later run loads it instead of compiling and linking. The key is a 128-bit hash
  of the driver's `GL_VERSION | GL_RENDERER | GL_VENDOR` and every piece of source text of both stages, so a driver update or a changed shader finds no file; a file carries its
  key, format code, length and a hash of the binary and is refused when any of them does not match (a corrupt binary is never given to a driver). A binary the driver
  rejects is deleted and the program built from source. Files of other drivers are removed at start, and a folder with more than 96 files of this driver is emptied. The
  log shows `p4gl: <name> program loaded from the binary cache` for each program that came from the cache.

- **Mid-game hitches** (render thread round trips, `src/render/p4gl_im2d.c`, `p4gl_readback.c`, `p4gl_rt.c`). A call that returns something waits for the render thread, and
  the first of them waits for everything recorded before it. (1) A program's uniform locations are looked up in one round trip (`p4gl_gl_uniform_locations`: 18 for an Im2D
  variant, one wait instead of 18). (2) The Im2D variants a presentation mode can need (clipped canvas for a non-4:3 aspect, rect cells for a target that is not the native
  cells; up to 8 programs with the destination-alpha and line forms) are built together when the first UI draw of the mode runs, at boot, and no longer the first time a draw needs
  one in the middle of play (`P4PC_IM2D_PREWARM=0` leaves them lazy; the programs, and so the pixels, are the same). (3) The dynamic-resolution resize records the new target
  and the copy into it and never waits: the size limits and framebuffer bindings come from the render thread's shadow, the completeness check and GL error flag are asked of the
  render thread in order with the commands and read one frame later (`p4gl_rt_target_check_queue`), and a target that turns out unusable is replaced by the previous size and
  dynamic resolution switched off (`P4PC_DYNRES_SYNC=1` resizes with the waiting calls as before).

- **One fragment program per model draw state** (`P4PC_ATOMIC_VARIANTS`, on by default; `=0` builds the one program with every branch). The model fragment shader branched at run time
  on the date test, the portrait-mask UV, the texture, the border addressing, the alpha test, the viewer light and the fog, all of them the same for every fragment of a draw. The
  shader is now compiled per combination of those seven (defines `A_DATE`..`A_FOG`, 0 or 1; the source text is shared and the pieces go to the compiler separately; a program is built the
  first time a draw needs it and the binary cache keeps it; a frame uses a handful of the 128), and each program holds the values it was sent last. The GPU runs fewer instructions and
  uses fewer registers, so more fragments are in flight. Galaxy S20+ (Adreno 650), the Shopping District and the camp menu flat out at the same GPU clock: `scale:4` 82 to 99 frames
  per second (12.2 to 10.1 ms); the captures at `scale:2` (4:3, 16:9, 20:9, 960x720) are bit-identical to the single program's. The same walk with the fog, the lighting, the alpha test or the
  texture switched off in the shader (a measurement build) is within 4% of the full shader or slower: the model path's cost was the branches' registers, not any one stage's arithmetic.

- **Startup probe cache** (`P4PC_GLPROBE_CACHE=0` turns it off; also off with `P4PC_PROGCACHE=0`). Three probes run when a GL context is made, and again whenever Android replaces the
  context after a pause: the window's sRGB encoding (four `glReadPixels` on the default framebuffer), the colour output's rounding and the quad edge rule (two small draws into a 4x4
  target, one `glReadPixels` each, two shader programs compiled from source). Their answers belong to the driver, so the first start on a driver writes them to
  `<preferences>/shadercache/<driver>-probes.bin` (the program cache's folder and file container; keyed on the driver strings, the context kind and the probes' shader text) and later
  starts read the file and skip the draws and readbacks (the context still gets `GL_FRAMEBUFFER_SRGB` switched off where the window needs it). The probes free the GL objects they make.
  Nothing is stored when a probe was forced by `P4PC_OUTPUT_ROUNDING` / `P4PC_WINDOW_SRGB`, in a CI or gate run (`P4PC_CI_*`, `P4PC_GATE_RENDERER`: a gate measures what it judges),
  on a software renderer (llvmpipe's rounding follows the thread's MXCSR), or when a probe did not complete. The log's `p4gl: startup probes measured|from the cache in N us` line
  gives the time. On Android the app's cached `SLUS_217.82` is likewise kept between starts (`P4PC_ELF_CACHE=0` copies it every time): `SLUS_217.82.id` next to it holds the disc
  image's size and modification time, its primary volume descriptor, the executable's place and a hash of 18 sampled blocks of it; a start that finds the same identity and a cached
  file of the recorded size skips the copy.

- **Where a field frame's GPU time goes at an enhanced resolution** (Galaxy S20+, Adreno 650, the Shopping District, flat out: the GPU is 100% busy at 587 MHz at every scale,
  2.8 / 5.8 / 18.9 ms per frame at `scale:1` / `scale:2` / `scale:4`, about 3.7 ms per megapixel of picture on top of a fixed 1.7 ms). Left out one class of work at a time at `scale:4`
  (a build with probe switches, same walk; 2560x1792, the pixel-bound end): every Im2D draw -9.0 ms (the HUD's ~100 small draws -4.8, the one full-screen draw that blends the last
  presented frame in -3.3), every 3D draw -8.3 ms, depth test off +2.4 ms; blending off, the destination-alpha copies (they are on the 256x256 shadow target), the draw-raster copy and the
  present blit each cost 0.4 ms or less. The camp menu costs 15% more than the field, the Skill screen 21% less: a menu is not the expensive part. One cheap thing was found: the rect-cell
  fragment shader of the scaled UI wrote `gl_FragDepth` and divided integers in every fragment, which keeps a mobile GPU from rejecting by depth early. A rectangle of one depth (all
  of the UI's) now uses a program without the depth write (the vertex shader's depth is the same value, so the pixels are the same), and the cell index is a float division
  corrected by its remainder (`tests/cell_index_test.c` runs it against the integer division for every pixel of every target size): +6% fps in the field at 4x, +14% on the Skill
  screen at 2x. Copying the presented frame into the display raster at every present (a whole-target blit) was measured too: with a double-buffered target instead of the copy the
  field gains 2 to 4% (and the mirrored sampling differs by one level in 3% of the pixels), which does not pay for the change.

- **Rect cells with the coverage in the geometry** (`P4PC_IM2D_EXACT`, on by default; `=0` keeps the cell shader's per-fragment test for A/B captures; `P4PC_IM2D_CELLSTATS=1` logs the rectangles
  of the cell draws by kind and class). At a target that is not the native cell grid (every `scale:2` and higher, `native:N`, a window smaller than the cap) each UI rectangle is drawn
  as one instance whose fragments used to test, one by one, whether the cell of their pixel lies in the rectangle (`discard`, so no early depth rejection). That set of pixels is a
  rectangle for every ratio: pixel `p` is in a cell `>= c` exactly when `p >= e(c)`, `e(c) = ceil((2*c*size - native) / (2*native))` (`tests/cell_index_test.c` runs the theorem for
  every cell edge of every target size, and the shader's float steps against the integer ones with the division perturbed by a few ulp). The exact programs draw the quad on those
  pixel edges (no tie, no tie bias), so no fragment has a coverage test or a cell index to compute to be accepted, and they are cut to what a draw needs: one colour for the
  rectangle (no colour weights), untextured / textured / frame or camera copy (sampled at the pixel, as before), no alpha test when the draw has none (nothing discards, so the GPU
  rejects by depth first), and, for a target that is a whole multiple of the cells, the cell of a pixel as `floor(p / k)`. A rectangle of one depth uses them (all of the UI's); a clipped
  canvas (widescreen) uses them for the rectangles that lie inside the clip and keeps the per-fragment test for the rest; a rectangle of a varying depth keeps the cell shader.
  Pixel-identical to the cell shader on the S20+ at 4:3, 16:9 and 20:9 at `scale:2`, and at 960x720 (a 1.5x fractional ratio): 0 differing pixels in four frames of the field and the camp
  menu each. A hardware-interpolated variant for frame copies was tried and dropped: it differs by one level in 0.1% of the pixels. Galaxy S20+ (Adreno 650), the Shopping District and the
  camp menu flat out, frames per second at the same GPU clock (the clock falls to 305 MHz when the phone is hot, so runs are compared at 587 MHz): `scale:4` 4:3 53 to 80 (the whole
  of the 6.1 ms the cell path cost over the plain path), `scale:2` 4:3 181 to 243, 16:9 149 to 186, 20:9 127 to 173; at `scale:1` the target is the native grid at every aspect (853x448 for
  16:9) and the cell path is not used, and a 16:9 picture costs the same as 4:3 (300 against 306 flips/s). Of the area the cell draws cover in the field and the menus (counted by
  `P4PC_IM2D_CELLSTATS`): 36% one colour untextured, 23% frame copies (the afterimage), 9% nearest-sampled one-colour sprites, 32% other (linear sprites, gradients).

- **Area loads** (`src/render/p4gl_raster.c`, `src/platform/files/`). A raster's pixels are converted to RGBA8 with one loop per format, a 16 or 256 entry lookup table of the
  CLUT made once per texture, and the alpha range the pass culling keeps is taken in the same pass (it was a second scan of the converted image): the bytes and the range
  are identical. `iso_read_at` reads the disc image with a positioned read (`p4_os_pread`: `pread`, `ReadFile` with an offset on Windows) instead of `fseeko` and `fread` on the
  shared stream, whose every seek dropped stdio's read-ahead. A `sceCdRead` of the mounted image is read on a thread of its own (`io_worker.c`) into a staging buffer while the
  game thread goes on, and the bytes are copied into the guest's buffer when the read's frame-boundary alarm fires, the moment the synchronous read's bytes were published
  too, so guest memory never changes asynchronously (a break copies them first, as the synchronous read had already). `P4PC_IO_WORKER=0` reads on the game thread as before.

- **Dynamic resolution** (`video.dynamic`, `P4PC_DYNRES`; optional, off by default, changes nothing unless asked for). At an enhanced resolution the render scale follows the
  GPU's time per frame (render thread timestamps) between 1 and the setting's N; see `video_presentation.md`. Nothing at the default 640x448 scale.

- **Game-thread renderer cleanups** (`src/render/p4gl_atomic.c`, `p4gl_im2d.c`, `p4gl_gl.c`; none changes a pixel or a byte of guest state). The cache of built
  meshes is found through a hash of (vertex array, triangle array, vertex count) instead of a scan of all 512 entries on every draw (the round-robin slot a new mesh is built
  into, and so what is evicted, is unchanged). A skinned upload no longer blends normals for a geometry that has none (the vertex's normal is zero; no shader reads it),
  and keeps each mesh's texture coordinates and colours, which a pose does not change, beside the entry, copied per vertex instead of recomputed, while the prelit and
  texture-coordinate bytes they came from are unchanged (compared on every upload, so a game that rewrites its prelit colours is noticed): `P4PC_SKIN_FAST=0` computes
  everything every frame as before. The blend of a skinned vertex is done four floats at a time (`src/render/p4gl_skin.h`: x, y, z are the lanes of one SSE2/NEON vector,
  the same multiplies and adds in the same order as the scalar expression, no fused multiply-add, so every lane is the scalar result's bits in the EE float mode and in round-to-nearest;
  `skin_simd` compares the two kernels bit for bit on random matrices, weights and vertices): `P4PC_SKIN_SIMD=0` runs the scalar kernel. The Im2D bounding box and colour are computed only for a draw that is logged (`p4gl_drawlog_wanted`), and the recorded fixed-function state
  (blend, depth, cull, masks, enables) is compared with the driver's only after something recorded it.

## GL state and draw windows

`src/render/p4gl_gl.c` filters redundant program/uniform/texture/sampler/buffer/VAO/viewport
state and defers fixed-function blend/depth/cull/mask/enables until a draw, clear or copy.
`P4PC_GLCACHE=0` disables this host optimization for diagnosis.
`P4PC_OFFSCREEN=1` renders to an FBO without swapping a window; it is not guaranteed
pixel-identical to a window's framebuffer and must not silently replace a gate's policy.
Virtual-clock/turbo runs set swap interval zero and limit window pumping to once per 2 ms.

`P4PC_TURBO=1` enables virtual time without draw suppression. `P4PC_TURBO=2` also drops
clear/draw calls outside capture windows. Uploads, blits and state updates still execute;
repeated display-raster feedback copies are skipped while drawing is off.
`P4PC_TURBO_WINDOW` controls pre-capture flips; menu `shot:` requests use
`P4PC_DRAW_WINDOW`. Preserve each gate's registered window: feedback-heavy scenes may
need every frame, and changing a window can alter captured pixels even with identical logic.

Undrawn flips bypass port-only Atomic/Im2D/Im3D preparation: CPU skinning, transient
vertex/index uploads, material uniforms and destination-alpha copies. Guest animation,
callbacks, texture upload and render-target lifetimes continue, as do kernel/audio clocks.
The next drawn flip builds geometry from live state; no guest work is cached/skipped.
Explicit `P4PC_DRAW_LOG`, `P4PC_DRAW_UPTO`, `P4PC_DRAW_SKIP`, `P4PC_GS_LOG`,
`P4PC_GS_SKIP` or `P4PC_GLSTATS` retains full submission even on undrawn flips, preserving
diagnostic numbering/statistics. `render_smoke` covers input preservation and deferred
transient uploads followed by correct drawn output.

## Audio and virtual time

On virtual time (`P4PC_VIRTUAL_CLOCK` or turbo), `p4snd_open` uses offline mixing with no
audio device or pacing thread. The kernel calls `p4snd_virtual_tick` (installed by
`p4pc_platform_init` as `p4pc_vblank_period_hook`) once per VBLANK period that passes, each for its
fractional share of `48000 * 1001 / 60000` samples, not once per flip: a 30 fps update spans two
periods and hears both, as the SPU2 does.
Inaudible reverb is skipped. Guest sequencers,
stream consumers and movie audio pumps therefore advance independently of host throughput.
A real-time dummy consumer is not equivalent: the game observes audio time.
Interactive play retains the real-time device. See [audio](../audio.md) and
[movie scheduling](movies.md) for the shared clock contract.

## Android scheduling

The game thread, the display and the thermal state on a phone (`src/platform/android/android_main.c`, driven from each flip by `p4pc_flip_observer`; every piece is looked up at run time and has a switch):
  the game thread runs at nice -4 (`P4PC_GAME_NICE=<nice>|normal`); the window gets a 30 Hz frame-rate hint, seamless changes only (`P4PC_FRAME_RATE_HINT=0|<Hz>`); with `P4PC_ADPF=1` the game and
  render threads join a performance hint session (ADPF, API 33; off by default: the S20+ reports `HAL Support: false` and refuses sessions) that is told each flip's work (`P4PC_ADPF_TARGET_MS`, default 25); the thermal status (API 30) is
  logged when it changes and, with `P4PC_THERMAL_DYNRES=1` and `video.dynamic` on, lowers the dynamic resolution's GPU budget (`p4gl_dynres_thermal`). None of it touches game state.

### Clock hold (a phone that is slow until it is touched)

A flip passes one 60 Hz tick when the game thread's work for it is longer than 16.7 ms, and the game then takes three ticks for the frame, not two. A phone's frequency governor picks the CPU clock from
how busy the core looked in the last few milliseconds, and the game thread sleeps for the part of each frame it does not need: a core that was busy 45 % of the time is given the clock for 45 %, the work
takes longer, and the flip lands nearer the tick. Touching the screen makes the system raise the clock for a moment (touch boost), so a player saw full speed only while turning the on-screen pad
(public issue #14). `include/p4pc/clock_hold.h` watches the work of each flip (`p4pc_flip_observer`): when a tenth of the last two seconds' flips took more than 10 ms, `p4pc_clock_hold` is set and the
frame waits in `src/platform/kernel_thread.c` (only those of up to 40 ms) are spun instead of slept, so the core is busy all the time and gets the clock the work needs. A spinning core costs
battery and heat, so the hold lasts as long as the need was seen: a cluster of heavy flips (an area load, a battle start) is held for three seconds after its last heavy flip; heavy flips that come back
within thirty seconds of the hold's end, or that keep coming through its first three seconds, prove a slow clock and the hold lasts ten seconds past the last of them, as before. A phone whose flips take 4
to 8 ms never starts it. `P4PC_CLOCK_HOLD=0` turns it off, `=1` holds always. The log says `clock hold on/off` when it changes and, every ten seconds,
`cores flip N: game cpuX at M MHz mean (lowest, max); render ...`, which shows whether the game and render threads sat on a slow core at a low clock.
