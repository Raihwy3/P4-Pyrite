# CAMP/ICON.BIN and INIT/CAMP.BIN (camp-bins-golden-vs-ps2.md, golden-camp-bins-ps2-map.json): PS2 memory-card icon model, cmpMain SPR set loader model, the two stage-a synthesizers.
add_test(NAME golden_camp_bins
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_camp_bins_test.py")
set_tests_properties(golden_camp_bins PROPERTIES LABELS "tools;port64" TIMEOUT 120)
