# Golden BMD banks through the PS2 message engine (message-bmd-golden-vs-ps2.md, golden-message-ps2-map.json): same MSG1 container and text grammar, the PS2 command table, the stage-A control policy, the size-preserving adapter and the adapter font's space glyph (installed-data re-reads only with P4PC_PS2_ELF, P4PC_FNT_GOLDEN/P4PC_FNT_PS2, P4PC_GOLDEN_DIR, P4PC_GOLDEN_FULL).
add_test(NAME golden_message_ps2
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_message_ps2_test.py")
set_tests_properties(golden_message_ps2 PROPERTIES LABELS "tools;port64" TIMEOUT 900)
# MOVIE_PLAY numbers (movie-numbers-golden-vs-ps2.md, golden-movie-numbers-map.json): the script number is the row of the movie table in both games, the Golden-only numbers 31..44 and the stage-A route (installed-data re-reads with P4PC_PS2_ELF, P4PC_GOLDEN_I386, P4PC_GOLDEN_DIR).
add_test(NAME golden_movie_numbers
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_movie_numbers_test.py")
set_tests_properties(golden_movie_numbers PROPERTIES LABELS "tools;port64" TIMEOUT 120)
# Bust-ups (bustup-golden-vs-ps2.md, golden-bustup-ps2-map.json): Golden's RGBA32 portraits as the PS2 loader's 8-bit PAK v1 BINs (container, TMX0, CLUT order, per-character transform, quantiser; installed-data checks with P4PC_GOLDEN_DIR and P4PC_PS2_BUSTUP).
add_test(NAME golden_bustup
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_bustup_test.py")
set_tests_properties(golden_bustup PROPERTIES LABELS "tools;port64" TIMEOUT 300)
