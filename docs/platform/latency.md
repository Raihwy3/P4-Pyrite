# Input-to-screen latency

[Platform index](../platform.md) · [Video and presentation](video_presentation.md) · [Render thread](render_thread.md) · [Diagnostics](diagnostics.md)

The game samples the pad once per update (30 Hz), builds the frame on the game thread, hands it to the
render thread and shows it at a display blank. This page names the stages, says how to measure them
(`P4PC_LATENCY_TRACE`) and lists the presentation-side trims that shorten the path without changing
anything the game computes. Nothing here touches guest state, the guest's clock or the order of its
events; the lockstep and gate paths never see it.

## The path

| Stage | What | Stamped by the trace |
|---|---|---|
| E | an input event waits for the guest's next pad read (updates start every 33.3 ms: mean half) | not measurable (no photon clock); the pad reads' `event-state age` bounds the pump's part |
| W | pad read to the frame's handoff: the game thread's work for the update | `pad->handoff` |
| R | handoff to the swap call: the render thread's queue and its driver calls | `handoff->swap` |
| B | the swap call to its return: the wait for the display's blank, or a free slot | `swap block` |
| V | the swap's return to the blank that shows the frame | `swap->blank` |
| S | scanout (mean half a refresh to mid-screen) plus panel and compositor | not measurable |

`pad->blank` is W + R + B + V: the whole path except E and S, from the last pad read of the update to
the blank that shows its frame.

## P4PC_LATENCY_TRACE

`P4PC_LATENCY_TRACE=1` prints a summary line every 600 frames and one at exit
(`p4lat: latency (ms, mean/p50/p95/max) ...`). `P4PC_LATENCY_TRACE=<file.csv>` also writes a line per
frame: the raw stamps (host monotonic nanoseconds: pad first/last read, handoff, render-thread start,
swap call and return, frame done, blank) and the stage times in ms. A player run with diagnostics
on (`P4PC_DIAG`, the default for a player) puts the same lines in the log with each ten-second perf
window and in the exit summary (`p4diag: latency ...`). Off, every hook is a null pointer: no clock
is read and nothing is recorded.

- The stamps come from `src/platform/diag/p4latency.c`. The pad hook is in `pad_sdl.c`
  (`p4pc_pad_read_hook`), the stage hook in `p4gl_rt.c` (`p4gl_rt_stage_hook`), both installed by
  `p4lat_install` at start-up only when the trace is asked for. Frames are matched between the game
  thread and the render thread by their order; a render-thread restart (context replacement) resets
  the pairing. A run with no render thread stamps the swap on the game thread.
- The blank is reported by the platform where it can be: **Windows** reads the DWM's composition
  timing (`DwmGetCompositionTimingInfo`: the last blank and the refresh period on the QPC clock, the
  clock of `p4_os_now_ns`) and takes the first blank after the swap's return; **Android** asks EGL for
  the frame's display present time (`EGL_ANDROID_get_frame_timestamps`, a frame id taken before the
  swap, the answer a few frames later); where neither exists (Linux, macOS) the swap's return stands in
  for the blank, which is right when the swap blocks for it and says nothing when it returns early. The
  summary line says which (`blank from the platform | inferred from the swap return | mixed`).
- A frame is final three frames after it finished, so the platform's late timestamps have arrived.
- `swaps returning within 1 ms` is the queue indicator: with vsync on, a swap that keeps returning at
  once is not waiting for a blank, so frames are queued in the driver or the compositor (Q).
- `pad reads/frame` and the share of reads that found the events pumped less than 2 ms ago measure the
  pad-read throttle (`pad_sdl.c` pumps SDL's events at most every 2 ms); `event-state age` is how old
  the keyboard/gamepad state a read returns can be.

The trace has no photon clock: the screen's own latency (S) and, on a composited desktop, a possible
extra refresh of the compositor are not in it.

## Measured

Windows, the development PC (RTX 4080 Laptop GPU, a 240 Hz panel, `P4PC_HIDDEN_WINDOW=1` and the
carry pacing, as the GPU lane runs it, a walk through the town fields of the 04/17 save, native
resolution 1280x960, render thread on), 7,300 steady frames, the game at 30 updates a second
(swap interval 33.7 ms mean). Milliseconds, mean / median / 95th percentile:

| Stage | Windows, 240 Hz |
|---|---|
| pad read to handoff (W) | 2.0 / 1.7 / 3.9 |
| handoff to swap call (R) | 0.9 / 0.8 / 1.6 |
| swap call to return (B) | 4.1 / 3.7 / 8.0 |
| swap return to the blank (V) | 2.4 / 2.5 / 4.2 |
| **pad read to the blank** | **9.4 / 8.9 / 14.4** |

This machine's frame is cheap and its refresh short, so the whole of today's path from the pad read to
the blank is under 10 ms; the 16.7 ms mean wait for the next pad read (E, 30 Hz sampling) is larger than
everything the trace sees. The swap's block (B) is longer than a 240 Hz refresh (4.2 ms): it is the
driver waiting for the GPU to finish the frame, not for a blank (V is spread evenly over the refresh, as
it would not be if the swap returned at a blank). Only 5% of the swaps return within 1 ms.
