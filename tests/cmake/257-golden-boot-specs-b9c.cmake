# COMMUNITY.BIN and FISHING.BIN (community-bin-golden-vs-ps2.md, fishing-bin-golden-vs-ps2.md, golden-community-bin-ps2-map.json, golden-fishing-bin-ps2-map.json): rank-up and fishing archive loaders, EPL builder rules, the two Golden -> PS2 converters.
add_test(NAME golden_event_data_bins
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_event_data_bins_test.py")
set_tests_properties(golden_event_data_bins PROPERTIES LABELS "tools;port64" TIMEOUT 120)
