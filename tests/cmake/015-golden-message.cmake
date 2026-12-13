set(P4_GOLDEN_MESSAGE_SOURCES
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_message.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_font.c")
add_executable(golden_message_test golden_message_test.c ${P4_GOLDEN_MESSAGE_SOURCES})
target_include_directories(golden_message_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
add_test(NAME golden_message COMMAND golden_message_test)
set_tests_properties(golden_message PROPERTIES TIMEOUT 30)
add_executable(golden_message_cli golden_message_cli.c ${P4_GOLDEN_MESSAGE_SOURCES}
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_formats.c"
  "${CMAKE_SOURCE_DIR}/src/platform/content_digest.c")
target_include_directories(golden_message_cli PRIVATE "${CMAKE_SOURCE_DIR}/include")
p4_target_command(_p4_golden_message_driver golden_message_cli)
add_test(NAME golden_message_steam COMMAND "${P4_PYTHON}"
  "${CMAKE_CURRENT_SOURCE_DIR}/golden_message_steam_test.py" ${_p4_golden_message_driver} --driver-end)
set_tests_properties(golden_message_steam PROPERTIES TIMEOUT 1800 SKIP_RETURN_CODE 77)
add_test(NAME golden_message_equality COMMAND "${P4_PYTHON}"
  "${CMAKE_CURRENT_SOURCE_DIR}/golden_message_equality_test.py" ${_p4_golden_message_driver} --driver-end)
add_test(NAME golden_message_equality_steam COMMAND "${P4_PYTHON}"
  "${CMAKE_CURRENT_SOURCE_DIR}/golden_message_equality_test.py" ${_p4_golden_message_driver} --driver-end --steam)
set_tests_properties(golden_message_equality PROPERTIES TIMEOUT 30)
set_tests_properties(golden_message_equality_steam PROPERTIES TIMEOUT 1800 SKIP_RETURN_CODE 77)
unset(_p4_golden_message_driver)
add_test(NAME golden_text_consumers COMMAND "${P4_PYTHON}"
  "${CMAKE_CURRENT_SOURCE_DIR}/golden_text_consumers_test.py")
set_tests_properties(golden_text_consumers PROPERTIES TIMEOUT 30)
add_executable(golden_message_runtime_test golden_message_runtime_test.c
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_message.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_message_runtime.c")
target_include_directories(golden_message_runtime_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
add_test(NAME golden_message_runtime COMMAND golden_message_runtime_test)
set_tests_properties(golden_message_runtime PROPERTIES TIMEOUT 30)
p4_target_command(_p4_golden_runtime_driver golden_message_runtime_test)
add_test(NAME golden_message_runtime_policy COMMAND "${P4_PYTHON}"
  "${CMAKE_CURRENT_SOURCE_DIR}/golden_message_runtime_policy_test.py" ${_p4_golden_runtime_driver} --driver-end)
set_tests_properties(golden_message_runtime_policy PROPERTIES TIMEOUT 30)
unset(_p4_golden_runtime_driver)
add_executable(golden_message_native_test golden_message_native_test.c
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_message.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_message_runtime.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_message_native.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_ps2_packs.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_domains.c")
target_include_directories(golden_message_native_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_link_libraries(golden_message_native_test m)
set_target_properties(golden_message_native_test PROPERTIES P4_HOST64_SELF_CONTAINED TRUE)
add_test(NAME golden_message_native COMMAND golden_message_native_test)
set_tests_properties(golden_message_native PROPERTIES TIMEOUT 30)
set(_p4_golden_help_fixture "${CMAKE_CURRENT_BINARY_DIR}/golden_message_consumers.c")
add_custom_command(OUTPUT "${_p4_golden_help_fixture}"
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_message_consumers_test.py" "${_p4_golden_help_fixture}"
  DEPENDS golden_message_consumers_test.py golden_message_consumers_fixture.c
    golden_icons_consumer_test.py golden_model_rows_test.py
    "${CMAKE_SOURCE_DIR}/config/mirror_fixes.txt"
    "${CMAKE_SOURCE_DIR}/decomp/src/Event/Fcl/fclMisc_inferred_002bc0b0.c"
    "${CMAKE_SOURCE_DIR}/overrides/002bc0e0.c"
    "${CMAKE_SOURCE_DIR}/overrides/002bc4b0.c"
    "${CMAKE_SOURCE_DIR}/src/platform/mods/game_skills_native.c"
    "${CMAKE_SOURCE_DIR}/src/platform/mods/game_items_text.c"
  VERBATIM)
add_executable(golden_message_consumers_test "${_p4_golden_help_fixture}"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_message.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_message_runtime.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_message_native.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_ps2_packs.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_domains.c")
target_include_directories(golden_message_consumers_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_link_libraries(golden_message_consumers_test m)
set_target_properties(golden_message_consumers_test PROPERTIES P4_HOST64_SELF_CONTAINED TRUE)
add_test(NAME golden_message_consumers COMMAND golden_message_consumers_test)
set_tests_properties(golden_message_consumers PROPERTIES TIMEOUT 30)
unset(_p4_golden_help_fixture)
