# The first dream door and the door interaction (dream-door-and-game-over-golden-vs-ps2.md, golden-dream-door-map.json): the PS2 interaction scan, the fixed room board and the door objects, the dream door's BF path, the party wipe procedure (field.bf procedure 0), the time slot step and the Golden exit trigger positions (installed-data re-reads with P4PC_GOLDEN_DIR, P4PC_PS2_FIELD_DIR).
add_test(NAME golden_dream_door
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_dream_door_test.py")
set_tests_properties(golden_dream_door PROPERTIES LABELS "tools;port64" TIMEOUT 300)
# PM2 node payloads (event-pm2-node-payloads-golden-vs-ps2.md, golden-event-pm-payloads-map.json): the operands of the screen fade, shake, pad rumble, colour filter, noise and camera clip nodes (installed-data re-reads with P4PC_GOLDEN_DIR, P4PC_PS2_EVENT_DIR).
add_test(NAME golden_event_pm_payload
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_event_pm_payload_test.py")
set_tests_properties(golden_event_pm_payload PROPERTIES LABELS "tools;port64" TIMEOUT 300)
# The PS2 kind-1 archive reader and the Golden model PAC re-wrap (dream-door-and-game-over-golden-vs-ps2.md section 9): why the battle model pair is garbage, and the {AMD, SE} archive the PS2 expects (installed-data re-read with P4PC_GOLDEN_DIR).
add_test(NAME golden_pac_kind1
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_pac_kind1_test.py")
set_tests_properties(golden_pac_kind1 PROPERTIES LABELS "tools;port64" TIMEOUT 600)
