# Original synthetic USM vectors and optional owner-local corpus qualification.
add_executable(golden_movie_cli golden_movie_cli.c ${P4_PNG_SOURCES}
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_usm.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_movie.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_hwvideo.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_vp9.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_formats.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_hca_header.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_hca.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_adx.c"
  "${CMAKE_SOURCE_DIR}/src/movie/adx_dec.c"
  "${CMAKE_SOURCE_DIR}/src/platform/config/p4cfg.c"
  "${CMAKE_SOURCE_DIR}/src/platform/config/game_mode.c" "${P4_OS_SRC}")
target_include_directories(golden_movie_cli PRIVATE "${CMAKE_SOURCE_DIR}/include"
  "${CMAKE_SOURCE_DIR}/src/movie" "${CMAKE_SOURCE_DIR}/src/viewer" "${P4_FFMPEG_INC}")
target_link_libraries(golden_movie_cli ${P4_SDL3_LIB} ${P4_FFMPEG_LIBS} m)
p4_target_command(golden_movie_command golden_movie_cli)
add_test(NAME golden_movie COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_movie_test.py" ${golden_movie_command})
set_tests_properties(golden_movie PROPERTIES TIMEOUT 120)
add_test(NAME golden_movie_steam COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_movie_steam_test.py" ${golden_movie_command})
set_tests_properties(golden_movie_steam PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1800)

# Hardware VP9 decode (Android MediaCodec) against libavcodec: the embedded synthetic streams, byte for byte where a hardware decoder exists; the VP9 header's
# colour configuration against libavcodec's everywhere.
add_executable(golden_hwvideo_test golden_hwvideo_test.c "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_hwvideo.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_vp9.c")
target_include_directories(golden_hwvideo_test PRIVATE "${CMAKE_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}" "${P4_FFMPEG_INC}")
target_link_libraries(golden_hwvideo_test ${P4_FFMPEG_LIBS} m)
if(ANDROID)
  target_link_libraries(golden_hwvideo_test dl log)
endif()
add_test(NAME golden_hwvideo COMMAND golden_hwvideo_test)
set_tests_properties(golden_hwvideo PROPERTIES TIMEOUT 120)
# The x86_64 builds run the "64" clone of every host test (tests/cmake/220-port64-host.cmake), which carries the label; this one is the phone's own build.
if(ANDROID)
  set_property(TEST golden_hwvideo APPEND PROPERTY LABELS port64)
endif()
