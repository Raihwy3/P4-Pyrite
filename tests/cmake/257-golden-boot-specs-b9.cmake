# PS_MODEL.BIN (ps-model-bin-golden-vs-ps2.md, golden-ps-model-ps2-map.json): persona model parameter table, PS2 loader model, Golden's cmbroot.arc member and the Golden -> PS2 converter.
add_test(NAME golden_ps_model
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_ps_model_test.py")
set_tests_properties(golden_ps_model PROPERTIES LABELS "tools;port64" TIMEOUT 120)
