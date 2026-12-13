# No retail input: bounded containers, FFmpeg packets, existing mixer, mode isolation.
set(golden_audio_sources golden_audio_cli.c
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_formats.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_awb.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_acb.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_dsp.c"
  "${CMAKE_SOURCE_DIR}/src/platform/content_digest.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_hca_header.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_hca.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_adx.c"
  "${CMAKE_SOURCE_DIR}/src/movie/adx_dec.c"
  "${CMAKE_SOURCE_DIR}/src/platform/sound/p4snd_golden.c"
  "${CMAKE_SOURCE_DIR}/src/platform/sound/p4snd_mixer.c"
  "${CMAKE_SOURCE_DIR}/src/platform/sound/p4snd_reverb.c"
  "${CMAKE_SOURCE_DIR}/src/platform/config/p4cfg.c"
  "${CMAKE_SOURCE_DIR}/src/platform/config/game_mode.c")
add_executable(golden_audio_cli ${golden_audio_sources} "${P4_OS_SRC}")
target_include_directories(golden_audio_cli PRIVATE "${CMAKE_SOURCE_DIR}/include"
  "${CMAKE_SOURCE_DIR}/src/platform/sound" "${P4_FFMPEG_INC}")
target_link_libraries(golden_audio_cli ${P4_SDL3_LIB} ${P4_AVCODEC_LIB} ${P4_AVUTIL_LIB} m)
p4_target_command(golden_audio_command golden_audio_cli)
add_test(NAME golden_audio COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_audio_test.py" ${golden_audio_command})
set_tests_properties(golden_audio PROPERTIES TIMEOUT 120)
add_test(NAME golden_audio_steam COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_audio_steam_test.py" ${golden_audio_command})
set_tests_properties(golden_audio_steam PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1800)
# Same decoder, planner and sample-rendering core, without SDL/device/GUI OS glue.
add_executable(golden_audio_headless_cli ${golden_audio_sources})
set_target_properties(golden_audio_headless_cli PROPERTIES P4PC_HEADLESS_NO_GUEST_INJECTION TRUE)
target_compile_definitions(golden_audio_headless_cli PRIVATE P4SND_HEADLESS=1 P4CFG_CONSOLE=1 _GNU_SOURCE=1)
target_include_directories(golden_audio_headless_cli PRIVATE "${CMAKE_SOURCE_DIR}/include"
  "${CMAKE_SOURCE_DIR}/src/platform/sound" "${P4_FFMPEG_INC}")
target_link_libraries(golden_audio_headless_cli ${P4_AVCODEC_LIB} ${P4_AVUTIL_LIB} m)
p4_target_command(golden_audio_headless_command golden_audio_headless_cli)
add_test(NAME golden_audio_headless COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_audio_test.py" ${golden_audio_headless_command})
set_tests_properties(golden_audio_headless PROPERTIES TIMEOUT 120)
add_test(NAME golden_audio_headless_config COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_audio_headless_test.py" ${golden_audio_headless_command})
set_tests_properties(golden_audio_headless_config PROPERTIES TIMEOUT 120)
# BGM route (src/platform/golden/golden_bgm.c): cue sheet -> HCA -> PS2 ADX, synthetic fixtures only.
add_executable(golden_bgm_route_test golden_bgm_route_test.c
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_bgm.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_ps2_packs.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_formats.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_awb.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_acb.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_dsp.c"
  "${CMAKE_SOURCE_DIR}/src/platform/content_digest.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_hca_header.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_hca.c"
  "${CMAKE_SOURCE_DIR}/src/platform/config/p4cfg.c"
  "${CMAKE_SOURCE_DIR}/src/platform/config/game_mode.c")
set_target_properties(golden_bgm_route_test PROPERTIES P4PC_HEADLESS_NO_GUEST_INJECTION TRUE)
target_compile_definitions(golden_bgm_route_test PRIVATE P4CFG_CONSOLE=1 _GNU_SOURCE=1)
target_include_directories(golden_bgm_route_test PRIVATE "${CMAKE_SOURCE_DIR}/include" "${CMAKE_SOURCE_DIR}/src/platform/golden" "${P4_FFMPEG_INC}")
target_link_libraries(golden_bgm_route_test ${P4_AVCODEC_LIB} ${P4_AVUTIL_LIB} m)
p4_target_command(golden_bgm_route_command golden_bgm_route_test)
add_test(NAME golden_bgm_route COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_bgm_route_test.py" ${golden_bgm_route_command})
set_tests_properties(golden_bgm_route PROPERTIES TIMEOUT 120)
if(WIN32)
  set(import_guard "${CMAKE_SOURCE_DIR}/cmake/check-headless-imports.cmake")
  add_custom_command(TARGET golden_audio_headless_cli POST_BUILD
    COMMAND "${CMAKE_COMMAND}" "-DOBJDUMP=${P4_CRT_OBJDUMP}" "-DNM=${P4_CRT_NM}"
      "-DBINARY=$<TARGET_FILE:golden_audio_headless_cli>" -P "${import_guard}"
    VERBATIM COMMENT "Checking headless Windows audio imports")
  set_property(TARGET golden_audio_headless_cli APPEND PROPERTY LINK_DEPENDS "${import_guard}")
endif()
add_executable(golden_dsp_test golden_dsp_test.c
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_dsp.c")
target_include_directories(golden_dsp_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_link_libraries(golden_dsp_test m)
add_test(NAME golden_dsp COMMAND golden_dsp_test)
