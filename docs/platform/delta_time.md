# Delta time

[Platform index](../platform.md) · [Video and presentation](video_presentation.md#pacing) · [Latency](latency.md) · [Threads and kernel](threads_kernel.md)

The PS2 game updates once per tick, 1/30 s. The delta-time mode runs the update at the display rate (`video.framerate`, 30 to 144, opt-in: the default is 30) for the parts of the game that are converted, the way Persona 4 Golden does. Everything not converted keeps the PS2's 30 Hz tick, and with the mode off (`video.framerate = 30`, every test, gate, capture and the lockstep) nothing changes: the game's memory, its draw calls, its random draws and its pad reads are identical to a build without the mode.

## The rule

| Kind of state | Written | Why |
|---|---|---|
| Continuous float state (a position, a camera angle, an animation time, a blend, a slide) | `x = x + v * p4_dt;` (two statements, never fused) | `v * 1.0f` is `v` bit for bit, so the pinned game does not change |
| Discrete state (an integer counter, a wait, a one-shot action, an animation switch, a random draw, a trigger) | stays on the tick: it runs when `p4_dt_ticks != 0`, a counter does `c += p4_dt_ticks` | event timing, battle timing and the random stream are those of the PS2 at every frame rate |

`p4_dt` (`include/p4pc/dt.h`) is how many ticks of float state this update advances: 1.0f while the mode is off, 0.5f at 60, 0.25f at 120, 0.2083f at 144, at most 1.0f whatever the frame took (a slow frame is the PS2's own step and the game runs slow, it never takes a larger one). `p4_dt_ticks` is 0 or 1: the whole 30 Hz ticks this update crosses, from an integer accumulator (`src/platform/dt_core.c`, in units of 1/3e9 s, so a rate never drifts against the tick: `tests/dt_test.c` runs an hour of 144 updates a second and counts exactly 108,000 ticks).

Golden writes `t += dt * 0.5` on float copies of its counters and runs unconverted per-frame integers fast; this port keeps the integers as integers (the guest's memory must stay identical to the PS2's at 30) and runs them on the tick.

## The update loop

One update is one `kwlnRunFrame`. In the mode an update is a **tick update** (a tick was crossed: everything the PS2 does per update runs) or a **sub-tick update** (nothing discrete runs):

| | tick update | sub-tick update |
|---|---|---|
| per-tick services: disc requests, sprite loads, sound decode, memory-card wake, the request poll, the CRI server chain, the frame counters | run | skipped |
| the pad | read (`scePadRead`), edges and auto-repeat cooked, as the PS2 | not read by the game; a task sees the **live** pad: the master record with the current held buttons and sticks, no new edges, so a press is seen exactly once, at the tick |
| tasks | all of them | only the converted ones (`p4dt_task_runs_sub`, the roster in `src/platform/dt.c`); the others wait for the tick |
| task age, start and close delays | count ticks | do not count |
| the flip | waits for the next deadline of the display-rate grid | the same |

The mode is on for an update only while **every task alive is on the roster** and the field is running; one unknown task (a menu, a battle, a shop, an event) and the update is a plain 30 Hz one, exactly as without the mode. That is the safety net of the staged conversion: a state of the game that is not converted cannot run fast or lose its drawing, it runs as it always did. `P4PC_DT_LOG=1` prints the first task that kept the mode off, `P4PC_DT_CONT` / `P4PC_DT_OK` (`;`-separated task names) and `P4PC_DT_ANY=1` are experiments.

The ordering table is rebuilt every update, so every task that draws must run on every update: the converted set contains all the drawing tasks of the state, converted by the rule above. A task that only holds state (a loader, a state machine) is on the roster as `OK` and runs on the tick.

## Pacing

The update's own flip (`RASTERSHOWRASTER`, `src/render/p4gl_camera.c`) waits for the next deadline of a fixed grid `origin + n / rate` on the scheduler's time instead of the next 60 Hz tick (`p4pc_dt_flip`, `src/platform/kernel_thread.c`); the carried clock turns it into host time as it does the ticks (`P4PC_PACING=carry`, `video_presentation.md`), so a virtual clock run is exact and a real run keeps the rate. A deadline more than three periods behind restarts the grid; the carried clock keeps its own limit (50 ms late, then it restarts from now, as at 30 Hz), so a frame that is a few milliseconds late is made up by the next waits and no scheduler time is lost: the CRI server passes and the audio's stream producers run on that clock, and a shorter limit (half an update was tried first) dropped a few milliseconds at every late wait, which at 120 and 144 updates a second was about one audible stream gap every two seconds (measured on the PC, 144 gaps in 7 minutes against 4 with the limit left alone). The step of an update is its measured time, so a catch-up burst of short updates loses nothing either. `P4PC_DT_SLACK_MS=<ms>` sets the limit for an experiment. `dt` is the time between the starts of two updates on the clock the run keeps (the scheduler's on a virtual clock, the host's otherwise). The VBLANK interrupts, the CRI server passes and the audio stay on the 60 Hz scheduler clock; the update no longer sleeps on `ADXM_WaitVsync` while the mode is on, its flip paces it. Android asks the compositor for the rate while the mode is on (`ANativeWindow_setFrameRate`), 30 Hz otherwise.

## What is converted (slice 1: the field's free roam)

The roster in `src/platform/dt.c` holds the tasks of a free-roam field (the player, the collision world, the camera, the scene draw, the HUD tasks that draw every update, the fade/loading/effect tasks that are idle there). Converted sites are `[delta time]` rows of `config/mirror_fixes.txt`; each is identical at `p4_dt == 1.0f`:

| Site | Conversion |
|---|---|
| `FldEvent_StepMoveToward` (player step) -> `FldFrameTask_StartMoveDt` | the per-tick step (6 or the stick curve) moves the player `p4_dt` of it each update; the odometer, the walk/run switch, the idle and stop counters and the animation dispatch stay on the tick |
| `FldEvent_MoverUpdate` (`rotate pc`, heading turns over 2 or more ticks) | rotates `stepAngle * p4_dt` each update, ends on the tick count and snaps to the exact orientation, as before |
| `FldFrameTask_Update` (collision) | the followers' position history (every 5 ticks) and the ambient trigger on the tick; the ground snap is a stateless full snap each update (scaling it, as Golden does, leaves a 25 % lag at 60) |
| `mdlAdvanceLayer`, `mdlAdvanceAnimControl`, `mdlAdvanceModel` | the animation clock, the cross-fade and the material clock advance `p4_dt` of a tick; attachment delays and the sound motion state count ticks |
| `FldColorCrossfadeStep`, `FldPanel2dUpdate` | the filter blend advances `p4_dt`; the panel's slide-in and text swap count ticks (it draws every update) |

NPCs, followers, enemies and the effects (EPL, rain, snow) are not converted yet: their tasks run on the tick (an NPC walks at the right speed in 30 Hz steps) and an effect that plays turns the mode off. The camera follow is a stateless chase and needs no conversion. Next slices: `DeltaTime-SLICES.md` in the project notes (field NPC/AI/effects, events, battle, menus and UI, Golden mode).

## Configuration and diagnostics

- `video.framerate` / `P4PC_FRAMERATE`: 30 to 144 (30 is off). Left out: 30 (off) in every run: 60, 90, 120 and 144 are opt-in (the setting, the environment variable or the Config row) until the phone, audio and pacing checks and the remaining slices are done. The Config page has a **Frame rate** row (30, 60, 90, 120, 144) that takes effect at the next update.
- `P4PC_DT_LOG=1`: when the mode turns on and off, and the first task of each kind that kept it off. `P4PC_DT_PROBE=<n>`: every n flips, for each task, how many ordering-table nodes and GL records one of its updates makes (how the roster was measured).
- Walk scripts: set `P4PC_WALK_GAME=1` so that the walker counts game ticks, not flips; `tools/dt_walk_compare.py` compares two runs of one walk at its command boundaries (the same press of 80 ticks ends at the same place at 30 and 60; a walker that steers on the player's facing sees the smooth sub-tick turns of the mode and may take a different route).
- Tests: `dt` (the clock: exact ticks at 30, 60, 90, 120, 144, 31 and 75, no drift over an hour at 144, no step above a tick, the deadline grid). The conversions are covered by the 30 receipts (the mode is off, the game's memory and draw calls are unchanged) and by the rate sweep of the field walk on the virtual clock.

## Limits (slice 1)

- The mode switches off, for as long as the state lasts, whenever a task that is not on the roster is alive (an event, a message window, a menu, a battle, a shop, a loading screen, a camera rotation, an effect): the update is then the plain 30 Hz one with `dt = 1.0f`, so the first update after a switch moves the player a whole tick.
- The live pad of a sub-tick update is the physical pad; a mod's pad override and the lockstep tape act at the tick.
- Audio, movies and the CRI server stay on the 60 Hz scheduler clock and the tick; the update no longer sleeps in `ADXM_WaitVsync` while the mode is on.
