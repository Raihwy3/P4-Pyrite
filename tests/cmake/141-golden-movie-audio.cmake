add_executable(golden_movie_audio_test golden_movie_audio_test.c
  "${CMAKE_SOURCE_DIR}/src/platform/sound/movie_audio.c"
  "${CMAKE_SOURCE_DIR}/src/platform/sound/p4snd_mixer.c"
  "${CMAKE_SOURCE_DIR}/src/platform/sound/p4snd_reverb.c"
  "${CMAKE_SOURCE_DIR}/src/platform/config/p4cfg.c"
  "${CMAKE_SOURCE_DIR}/src/platform/config/game_mode.c" "${P4_OS_SRC}")
target_include_directories(golden_movie_audio_test PRIVATE "${CMAKE_SOURCE_DIR}/include"
  "${CMAKE_SOURCE_DIR}/src/platform/sound" "${CMAKE_SOURCE_DIR}/src/movie")
target_link_libraries(golden_movie_audio_test m ${P4_SDL3_LIB})
add_test(NAME golden_movie_audio COMMAND golden_movie_audio_test)
set_tests_properties(golden_movie_audio PROPERTIES ENVIRONMENT "P4PC_CONFIG=none;P4PC_MODE=golden")
