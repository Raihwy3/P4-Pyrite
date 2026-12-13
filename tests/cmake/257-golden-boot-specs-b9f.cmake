# LOGO.BIN (logo-bin-golden-vs-ps2.md, golden-logo-bin-ps2-map.json): the PS2 logo archive and by-name texture upload model, Golden's renamed logo set, the transparent stand-in synthesizer.
add_test(NAME golden_logo_bin
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_logo_bin_test.py")
set_tests_properties(golden_logo_bin PROPERTIES LABELS "tools;port64" TIMEOUT 120)
