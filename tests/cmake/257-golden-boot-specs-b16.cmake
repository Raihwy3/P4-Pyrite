# Bust-up strips (bustup-strip-golden-vs-ps2.md, golden-bustup-strip-map.json): Golden's blink overlay (1024 x 256), its draw rule (200 body texels down, the 55-row table, the blink table identical to the PS2's) and the 512 x 64 PS2 strip converter (installed-data re-reads with P4PC_GOLDEN_I386, P4PC_GOLDEN_DIR, P4PC_PS2_BUSTUP).
add_test(NAME golden_bustup_strip
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_bustup_strip_test.py")
set_tests_properties(golden_bustup_strip PROPERTIES LABELS "tools;port64" TIMEOUT 300)
# Model kinds (model-kinds-golden-vs-ps2.md, golden-model-kinds-map.json): the generic model-path callback of both games is one table (kinds 0..11); the field model is kind 9, kind 4 is the memory kind, facilityp (11) is served from the persona models (installed-data re-reads with P4PC_PS2_ELF, P4PC_GOLDEN_I386, P4PC_GOLDEN_DIR).
add_test(NAME golden_model_kinds
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_model_kinds_test.py")
set_tests_properties(golden_model_kinds PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# BF procedure-table index compatibility (bf-proc-index-golden-vs-ps2.md, golden-bf-proc-index-map.json): which Golden scripts keep the procedure indices of their PS2 twins, the dungeon.bf lists and the by-name reorder adapter (installed-data re-reads with P4PC_GOLDEN_DIR, P4PC_PS2_DUNGEON_BF).
add_test(NAME golden_bf_proc_index
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_bf_proc_index_test.py")
set_tests_properties(golden_bf_proc_index PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# The first days of the calendar (first-days-calendar-golden.md, golden-first-days-calendar-map.json): the events and field jumps of the April day slots (installed-data re-read with P4PC_GOLDEN_DIR).
add_test(NAME golden_first_days_calendar
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_first_days_calendar_test.py")
set_tests_properties(golden_first_days_calendar PROPERTIES LABELS "tools;port64" TIMEOUT 120)
