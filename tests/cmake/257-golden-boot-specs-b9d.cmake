# FILTER.FLD (filter-fld-golden-vs-ps2.md, golden-filter-fld-ps2-map.json): PS2 field screen-filter table model and the validating Golden pass-through.
add_test(NAME golden_filter_fld
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_filter_fld_test.py")
set_tests_properties(golden_filter_fld PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# ITEMTBL.BIN (itemtbl-bin-golden-vs-ps2.md, golden-itemtbl-ps2-map.json): unclamped boot copy over the static item table, Golden's two-section file, the section-0 cut converter.
add_test(NAME golden_itemtbl_file
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_itemtbl_file_test.py")
set_tests_properties(golden_itemtbl_file PROPERTIES LABELS "tools;port64" TIMEOUT 120)
