# TITLE.BIN (title-bin-golden-vs-ps2.md, golden-title-bin-ps2-map.json): the PS2 title task's by-name reads as a loader model, Golden's same-container file, the converter to the PS2 archive (blank SPR shells, AMD model members, silent ADX).
add_test(NAME golden_title_bin
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_title_bin_test.py")
set_tests_properties(golden_title_bin PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# FLD_SMAP.BIN, COMUTBL.BIN, ENEMY.BIN, DUNGEON.BIN (fld-data-task-golden-vs-ps2.md, golden-fld-data-ps2-map.json): the field data task's reads, the PAK v2 -> PS2 archive conversion and the row-layout checks.
add_test(NAME golden_fld_data
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_fld_data_test.py")
set_tests_properties(golden_fld_data PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# V490001.AFS (v490001-afs-golden-vs-ps2.md, golden-v490001-ps2-map.json): the field voice bank, the ADXF area capacity, wave id = member index evidence and the AWB -> PS2 AFS conversion.
add_test(NAME golden_v490001
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_v490001_test.py")
set_tests_properties(golden_v490001 PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# I_MINI_MAP01.SPR / FLD_MAP_01.SPR / SMAP_P.TMX (minimap-spr-golden-vs-ps2.md, golden-minimap-spr-ps2-map.json): SPR shape comparison, the pass-through check and the stage-a shell.
add_test(NAME golden_minimap_spr
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_minimap_spr_test.py")
set_tests_properties(golden_minimap_spr PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# field.bf Golden-only commands (bf-field-golden-only-commands-table.md, golden-bf-field-only-commands-map.json): exact handler models, the stage-A table entries, the play-data layout and the call-site scanner.
add_test(NAME golden_bf_field_only
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_bf_field_only_test.py")
set_tests_properties(golden_bf_field_only PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# The first stop of an unmodified boot (text-gate-t0-raw-streams.md, golden-text-gate-t0-map.json): the raw-stream admission rule that lifts pending:BMD-T0-native-font-binding for PS2-authored text once the adapter font is bound.
add_test(NAME golden_text_gate_t0
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_text_gate_t0_test.py")
set_tests_properties(golden_text_gate_t0 PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# Remaining boot-chain files (boot-chain-survey-b10.md, golden-survey-b10-ps2-map.json): classification and the exact FLD_EFFECT.BIN converter.
add_test(NAME golden_survey_b10
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_survey_b10_test.py")
set_tests_properties(golden_survey_b10 PROPERTIES LABELS "tools;port64" TIMEOUT 120)
