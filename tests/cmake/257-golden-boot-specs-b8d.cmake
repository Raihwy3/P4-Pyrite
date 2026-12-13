# NPC_DEF.DAT (npc-def-dat-golden-vs-ps2.md, golden-npc-def-ps2-map.json): row table, season/flag model variant selection, Golden's larger table.
add_test(NAME golden_npc_def
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_npc_def_test.py")
set_tests_properties(golden_npc_def PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# FONT0.FNT (font0-fnt-golden-vs-ps2.md, golden-font0-ps2-map.json): shared FNT container, PS2 slot loader/decoder model and the Golden -> PS2 font adapter.
add_test(NAME golden_font0
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_font0_test.py")
set_tests_properties(golden_font0 PROPERTIES LABELS "tools;port64" TIMEOUT 300)
# init.bin members (init-bin-members-golden-vs-ps2.md, golden-init-members-ps2-map.json): DATMSG.PAK rewrap by name, field icon EPLs, Golden-only members.
add_test(NAME golden_init_members
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_init_members_test.py")
set_tests_properties(golden_init_members PROPERTIES LABELS "tools;port64" TIMEOUT 120)
