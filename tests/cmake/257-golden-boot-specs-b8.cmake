# EVENT/ICON.BIN (event-icon-bin-golden-vs-ps2.md, golden-event-icon-ps2-map.json): name lookup, EPL builder rules and the PAK v2 -> PS2 archive conversion with the three model stand-ins.
add_test(NAME golden_event_icon
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_event_icon_test.py")
set_tests_properties(golden_event_icon PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# BTLPANEL.BIN / BTLPNLOP.BIN (btlpanel-bin-golden-vs-ps2.md, golden-btlpanel-ps2-map.json): panel task, SPR loader model, the stage-A shell archive and the actor-panel adapter.
add_test(NAME golden_btlpanel
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_btlpanel_test.py")
set_tests_properties(golden_btlpanel PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# BTLEFF.BIN (btleff-bin-golden-vs-ps2.md, golden-btleff-ps2-map.json): effect table by index, BED400 slots, builder rules and the pruning conversion.
add_test(NAME golden_btleff
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_btleff_test.py")
set_tests_properties(golden_btleff PROPERTIES LABELS "tools;port64" TIMEOUT 120)
