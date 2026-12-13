target_sources(p4port PRIVATE
  src/platform/config/p4cfg.c
  src/platform/config/game_mode.c
  src/platform/config/p4iso.c
  src/platform/dt.c
  src/platform/dt_core.c
  src/platform/diag/p4diag.c
  src/platform/diag/p4latency.c
  src/platform/diag/p4latency_install.c
  src/platform/diag/p4report.c
  src/platform/diag/p4update.c
  src/platform/diag/p4update_net.c
  src/platform/pad/ps2_pad.c
  src/platform/pad/pad_sdl.c
  src/platform/pad/walk_script.c
  src/platform/nav_probe.c
  src/platform/gport.c
)
