# Golden-only BF commands still missing for the first days (bf-first-days-golden-only-commands.md, golden-bf-first-days-map.json): the scripts of the fields 6..12, the dungeon scripts and e102_001a, the 22 missing ids with call sites, handler shapes and the proposed stage-A answers (installed-data re-scan with P4PC_GOLDEN_DIR).
add_test(NAME golden_bf_first_days
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_bf_first_days_test.py")
set_tests_properties(golden_bf_first_days PROPERTIES LABELS "tools;port64" TIMEOUT 300)
# The PS2 battle volume against Golden's files (btl-volume-golden-vs-ps2.md, golden-btl-census-map.json): class census, enemy pac containers and id sets, the ENCOUNT.TBL decoder and the 15 enemies of the first dungeon (installed-data re-reads with P4PC_PS2_BTL_DIR and P4PC_GOLDEN_DIR).
add_test(NAME golden_btl_census
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_btl_census_test.py")
set_tests_properties(golden_btl_census PROPERTIES LABELS "tools;port64" TIMEOUT 300)
