# Dungeon floors (dungeon-floors-golden-vs-ps2.md, golden-dungeon-floors-ps2-map.json): the PS2 board generator model (seeded RNG, fit / place / growth / rotation, connector checks), the part instantiation, the (x, -y, -z) part-space conversion of Golden's AMD parts, the arc split, the fixed band-B boards; installed-data re-reads with P4PC_PS2_ELF, P4PC_PS2_FIELD_DIR and P4PC_GOLDEN_DIR (P4PC_GOLDEN_FULL=1 for all 85 parts).
add_test(NAME golden_dungeon_floors
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_dungeon_floors_test.py")
set_tests_properties(golden_dungeon_floors PROPERTIES LABELS "tools;port64" TIMEOUT 600)
