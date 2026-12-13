# Golden-only BF commands of the day scheduler, dungeon.bf and the PS2-named event scripts (bf-scheduler-golden-only-commands-table.md, golden-bf-scheduler-commands-map.json): exact handler models, the stage-A table entries, the difficulty applier of mode_init and the call-site scanner.
add_test(NAME golden_bf_scheduler
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_bf_scheduler_test.py")
set_tests_properties(golden_bf_scheduler PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# Movie tables (movies-golden-vs-ps2.md, golden-movies-ps2-map.json): PS2 and Golden movie id tables, the id shift between them, durations by frame count, and what replaces P4CTOP2.
add_test(NAME golden_movies
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_movies_test.py")
set_tests_properties(golden_movies PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# BGM (bgm-golden-vs-ps2.md, golden-bgm-ps2-map.json): the PS2 BGM:NN.ADX tracks against Golden's snd00_bgm cue sheet by length: classes, the cue -> wave table, equal-length aliases.
add_test(NAME golden_bgm
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_bgm_test.py")
set_tests_properties(golden_bgm PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# field/pack/fdNNN_NNN.arc (field-pack-golden-vs-ps2.md, golden-field-pack-ps2-map.json): the Golden per-floor packs against the PS2 Fnnn_mmm.P00 packs, member tallies and the route design.
add_test(NAME golden_field_pack
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_field_pack_test.py")
set_tests_properties(golden_field_pack PROPERTIES LABELS "tools;port64" TIMEOUT 120)
