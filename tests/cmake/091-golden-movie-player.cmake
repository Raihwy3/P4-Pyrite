add_executable(golden_movie_player_test golden_movie_player_test.c guest_test.c
  "${CMAKE_SOURCE_DIR}/src/platform/gport.c" "${CMAKE_SOURCE_DIR}/src/platform/guest.c"
  "${CMAKE_SOURCE_DIR}/src/movie/mwply.c"
  "${CMAKE_SOURCE_DIR}/src/platform/files/vfs.c"
  "${CMAKE_SOURCE_DIR}/src/platform/files/iso9660.c"
  ${P4_GOLDEN_MOVIE_TEST_SOURCES} "${P4_OS_SRC}" $<TARGET_OBJECTS:p4movie>)
target_include_directories(golden_movie_player_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}"
  "${CMAKE_SOURCE_DIR}/include" "${CMAKE_SOURCE_DIR}/src/movie"
  "${CMAKE_SOURCE_DIR}/src/platform/files" "${P4_FFMPEG_INC}")
target_compile_definitions(golden_movie_player_test PRIVATE ${P4_PORT_DEFINES})
target_link_libraries(golden_movie_player_test ${P4_SDL3_LIB} ${P4_FFMPEG_LIBS} m)
p4_target_command(golden_movie_player_command golden_movie_player_test)
add_test(NAME golden_movie_player COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_movie_player_test.py" ${golden_movie_player_command})
set_tests_properties(golden_movie_player PROPERTIES TIMEOUT 120)

# The movie player against a hardware decoder that fails in every way a real one can: tests/golden_hwvideo_fake.c is golden_hwvideo.c's interface on top of
# libavcodec with injected faults. Every case must end with libavcodec's pictures, in order, and the pictures handed out must stay valid.
set(P4_HWVIDEO_PLAYER_SOURCES ${P4_GOLDEN_MOVIE_TEST_SOURCES})
list(FILTER P4_HWVIDEO_PLAYER_SOURCES EXCLUDE REGEX "golden_hwvideo[.]c$")
add_executable(golden_hwvideo_player_test golden_hwvideo_player_test.c golden_hwvideo_fake.c
  "${CMAKE_SOURCE_DIR}/src/platform/files/vfs.c" "${CMAKE_SOURCE_DIR}/src/platform/files/iso9660.c"
  ${P4_HWVIDEO_PLAYER_SOURCES} "${P4_OS_SRC}" $<TARGET_OBJECTS:p4movie>)
target_include_directories(golden_hwvideo_player_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}/include" "${CMAKE_SOURCE_DIR}/src/movie"
  "${CMAKE_SOURCE_DIR}/src/platform/files" "${P4_FFMPEG_INC}")
target_compile_definitions(golden_hwvideo_player_test PRIVATE ${P4_PORT_DEFINES})
target_link_libraries(golden_hwvideo_player_test ${P4_SDL3_LIB} ${P4_FFMPEG_LIBS} m)
add_test(NAME golden_hwvideo_player COMMAND golden_hwvideo_player_test)
set_tests_properties(golden_hwvideo_player PROPERTIES ENVIRONMENT "P4PC_CONFIG=none;P4PC_MODE=golden" TIMEOUT 120)
if(ANDROID)
  set_property(TEST golden_hwvideo_player APPEND PROPERTY LABELS port64)
endif()
