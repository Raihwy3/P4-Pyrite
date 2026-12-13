# Field labels and the same-field reload (field-labels-and-room-reload-golden-vs-ps2.md, golden-field-labels-map.json): f007 = Dojima house, f008 = Shopping District (f008_003 = Velvet Room), the area-name lookup of both games, the PM2 field header (major, minor, map state, env state), the load-task / scene-kept rule (installed-data re-reads with P4PC_PS2_ELF, P4PC_GOLDEN_I386, P4PC_GOLDEN_DIR, P4PC_PS2_EVENT_DIR).
add_test(NAME golden_field_labels
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_field_labels_test.py")
set_tests_properties(golden_field_labels PROPERTIES LABELS "tools;port64" TIMEOUT 300)
# Event PM2 / PM3 records (event-pm2-pm3-records-golden-vs-ps2.md, golden-event-pm-records-map.json): the 60-byte timeline records, the binder, the scene builder and the node classes (installed-data re-reads with P4PC_PS2_ELF, P4PC_GOLDEN_DIR).
add_test(NAME golden_event_pm
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_event_pm_test.py")
set_tests_properties(golden_event_pm PROPERTIES LABELS "tools;port64" TIMEOUT 300)
# Dungeon floor entries and TRAEST (dungeon-floor-entries-golden-vs-ps2.md, golden-dungeon-entries-map.json): the seven constant entries into DUNGEON.BF, the field event tables, the transition effect (installed-data re-reads with P4PC_GOLDEN_DIR, P4PC_PS2_DUNGEON_BF).
add_test(NAME golden_dungeon_entries
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_dungeon_entries_test.py")
set_tests_properties(golden_dungeon_entries PROPERTIES LABELS "tools;port64" TIMEOUT 300)
# Castle bust-ups (castle-bustups-golden-vs-ps2.md, golden-castle-bustups-map.json): the F5 86 bust-up request control, the descriptor and the portraits the first dungeon's scenes ask for (installed-data re-read with P4PC_GOLDEN_DIR).
add_test(NAME golden_castle_bustups
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_castle_bustups_test.py")
set_tests_properties(golden_castle_bustups PROPERTIES LABELS "tools;port64" TIMEOUT 300)
# Field exits and the town routes (field-exits-and-town-routes-golden-vs-ps2.md, golden-field-exits-map.json): the event table entries of the Dojima house, the shopping districts and Junes with the fields each procedure leads to, and the D11 evening (installed-data re-read with P4PC_GOLDEN_DIR).
add_test(NAME golden_field_exits
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_field_exits_test.py")
set_tests_properties(golden_field_exits PROPERTIES LABELS "tools;port64" TIMEOUT 300)
