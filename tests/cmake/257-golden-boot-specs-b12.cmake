# Field route verdicts (field-env-cmr-p01-pm-golden-vs-ps2.md, golden-field-env-cmr-pm-map.json): the ENV/CMR/P00/P01 reference converters and the PM1/PM2/PM3 validator.
add_test(NAME golden_field_convert
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_field_convert_test.py")
set_tests_properties(golden_field_convert PROPERTIES LABELS "tools;port64" TIMEOUT 300)
# BGM by audio content (bgm-content-fingerprint-golden-vs-ps2.md, golden-bgm-content-map.json): the reference fingerprint on synthetic audio and the committed PS2 track -> Golden cue map (owner-data re-measure only with P4PC_BGM_PS2_DIR/P4PC_BGM_GOLDEN_DIR).
add_test(NAME golden_bgm_content
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_bgm_content_test.py")
set_tests_properties(golden_bgm_content PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# The eight title models (title-models-golden-vs-ps2.md, golden-title-models-ps2-map.json): Golden's one 20-frame motion is the PS2 animation id 2, helper node 100 is absent in Golden (and in the PS2 Teddie model).
add_test(NAME golden_title_models
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_title_models_test.py")
set_tests_properties(golden_title_models PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# Quiz/channel BF family and the unentered commands 140/4166/12359/12365, and the four unreached files (bf-quiz-channel-and-unentered-commands.md, golden-bf-quiz-unentered-map.json, unreached-files-golden-vs-ps2.md).
add_test(NAME golden_bf_quiz_unentered
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_bf_quiz_unentered_test.py")
set_tests_properties(golden_bf_quiz_unentered PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# Field objects (field-object-metadata-golden-vs-ps2.md, golden-field-objects-map.json): Golden keeps the per-object metadata in the P3FieldPos bone names of the field model; reference decoder, placement, model-archive, movie-number rules and the 1,003 committed object rows (installed-data re-read with P4PC_GOLDEN_DIR).
add_test(NAME golden_field_objects
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_field_objects_test.py")
set_tests_properties(golden_field_objects PROPERTIES LABELS "tools;port64" TIMEOUT 600)
