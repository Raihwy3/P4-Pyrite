add_executable(golden_composed_test golden_composed_test.c
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_composed.c")
target_include_directories(golden_composed_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_compile_definitions(golden_composed_test PRIVATE ${P4_PORT_DEFINES})
add_test(NAME golden_composed COMMAND golden_composed_test)

add_executable(golden_resource_routes_test golden_resource_routes_test.c
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_resource_routes.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_resource_selectors.c")
target_include_directories(golden_resource_routes_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_compile_definitions(golden_resource_routes_test PRIVATE ${P4_PORT_DEFINES})
add_test(NAME golden_resource_routes COMMAND golden_resource_routes_test)

add_executable(golden_resources_test golden_resources_test.c
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_resources.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_archive_source.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_resource_routes.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_resource_selectors.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_formats.c"
  "${CMAKE_SOURCE_DIR}/src/platform/content_digest.c" "${P4_OS_SRC}")
target_include_directories(golden_resources_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_compile_definitions(golden_resources_test PRIVATE ${P4_PORT_DEFINES})
target_link_libraries(golden_resources_test m)
p4_target_command(_p4_resources_runner golden_resources_test)
add_test(NAME golden_resources COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_resources_test.py"
  ${_p4_resources_runner} --driver-end)
unset(_p4_resources_runner)

get_target_property(_p4_image_config_sources config_test SOURCES)
list(REMOVE_ITEM _p4_image_config_sources config_test.c "${CMAKE_CURRENT_SOURCE_DIR}/config_test.c")
add_executable(golden_no_retail_test golden_no_retail_test.c golden_no_retail_image.c golden_no_retail_vfs.c
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_composed.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_composed_manifest.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_diag_ps2.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_debug.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_debug_runtime.c"
  "${CMAKE_SOURCE_DIR}/src/platform/config/game_mode.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_image_spans.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_image_spans_boot.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_archive_source.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_cache.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_formats.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_source.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_mode_image.c"
  "${CMAKE_SOURCE_DIR}/src/platform/content_digest.c"
  "${CMAKE_SOURCE_DIR}/src/platform/files/iso9660.c" ${P4_GUEST_TEST_SRC} ${_p4_image_config_sources})
target_include_directories(golden_no_retail_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_compile_definitions(golden_no_retail_test PRIVATE ${P4_PORT_DEFINES})
target_link_libraries(golden_no_retail_test m ${P4_SDL3_LIB})
unset(_p4_image_config_sources)
p4_ps2_exe(golden_no_retail_test)
p4_target_command(_p4_no_retail_runner golden_no_retail_test)
add_test(NAME golden_no_retail COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_no_retail_test.py"
  ${_p4_no_retail_runner} --driver-end)
unset(_p4_no_retail_runner)
set_tests_properties(golden_composed golden_resource_routes golden_resources golden_no_retail PROPERTIES TIMEOUT 60)

add_test(NAME golden_image_manifest COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_image_manifest_test.py")
set_tests_properties(golden_image_manifest PROPERTIES TIMEOUT 120 LABELS "tools;port64")

# Same real INI/SDL backend as the existing configuration fixture.
get_target_property(_p4_voice_sources config_test SOURCES)
list(REMOVE_ITEM _p4_voice_sources config_test.c "${CMAKE_CURRENT_SOURCE_DIR}/config_test.c")
add_executable(golden_voice_test golden_voice_test.c ${_p4_voice_sources}
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_resource_config.c")
target_include_directories(golden_voice_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_compile_definitions(golden_voice_test PRIVATE ${P4_PORT_DEFINES})
target_link_libraries(golden_voice_test m ${P4_SDL3_LIB})
p4_target_command(_p4_voice_runner golden_voice_test)
add_test(NAME golden_voice COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_voice_test.py"
  ${_p4_voice_runner} --driver-end)
set_tests_properties(golden_voice PROPERTIES TIMEOUT 60)
unset(_p4_voice_sources)
unset(_p4_voice_runner)

add_executable(golden_image_spans_test golden_image_spans_test.c
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_image_spans.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_archive_source.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_cache.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_formats.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_composed.c"
  "${CMAKE_SOURCE_DIR}/src/platform/content_digest.c" "${P4_OS_SRC}")
target_include_directories(golden_image_spans_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_compile_definitions(golden_image_spans_test PRIVATE ${P4_PORT_DEFINES})
target_link_libraries(golden_image_spans_test m)
p4_target_command(_p4_image_spans_runner golden_image_spans_test)
add_test(NAME golden_image_spans COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_image_spans_test.py"
  ${_p4_image_spans_runner} --driver-end)
unset(_p4_image_spans_runner)
add_test(NAME golden_l0_spans COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_l0_spans_test.py")
set_tests_properties(golden_image_spans golden_l0_spans PROPERTIES TIMEOUT 60)
set_tests_properties(golden_l0_spans PROPERTIES LABELS "tools;port64")

add_test(NAME golden_image_closure COMMAND "${P4_PYTHON}"
  "${CMAKE_SOURCE_DIR}/tools/golden_mode/image_manifest.py"
  --check-closure "${CMAKE_SOURCE_DIR}/config/golden_image_manifest.json"
  --allow-pending M6b --allow-pending L0 --allow-pending M8d2
  --allow-pending M8c3-ingame-amd --allow-pending M8g-spr
  --allow-pending M8f-res:battle-common-14A8-1490)
set_tests_properties(golden_image_closure PROPERTIES TIMEOUT 60 LABELS "tools;port64")

set(_p4_debug_fixture "${CMAKE_CURRENT_BINARY_DIR}/golden-debug")
add_custom_command(
  OUTPUT "${_p4_debug_fixture}/golden_debug_game.c" "${_p4_debug_fixture}/golden_debug_image.inc"
    "${_p4_debug_fixture}/mod_bridges.c"
  COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_debug_codegen_test.py" --emit "${_p4_debug_fixture}"
  DEPENDS golden_debug_codegen_test.py golden_l0_spans_test.py
    "${CMAKE_SOURCE_DIR}/tools/golden_mode/debug_guards.py"
    "${CMAKE_SOURCE_DIR}/tools/golden_mode/debug_policy.py"
    "${CMAKE_SOURCE_DIR}/tools/golden_mode/image_manifest.py"
    "${CMAKE_SOURCE_DIR}/tools/golden_mode/l0_spans.py"
    "${CMAKE_SOURCE_DIR}/tools/golden_mode/debug_basis.py"
    "${CMAKE_SOURCE_DIR}/tools/golden_mode/re_spec_debug.py"
    "${CMAKE_SOURCE_DIR}/tools/gen_port.py" "${CMAKE_SOURCE_DIR}/tools/mod_codegen.py"
  VERBATIM)
add_executable(golden_debug_test golden_debug_test.c
  "${_p4_debug_fixture}/golden_debug_game.c" "${_p4_debug_fixture}/golden_debug_image.inc"
  "${_p4_debug_fixture}/mod_bridges.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_debug.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_debug_runtime.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_composed.c")
target_include_directories(golden_debug_test PRIVATE "${CMAKE_SOURCE_DIR}/include" "${_p4_debug_fixture}")
target_compile_definitions(golden_debug_test PRIVATE ${P4_PORT_DEFINES})
p4_target_command(_p4_debug_runner golden_debug_test)
add_test(NAME golden_debug COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_debug_test.py"
  ${_p4_debug_runner} --driver-end)
add_test(NAME golden_debug_codegen COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_debug_codegen_test.py")
set_tests_properties(golden_debug golden_debug_codegen PROPERTIES TIMEOUT 60)
# Only the generated ABI twin belongs to a port64-only build.
set_tests_properties(golden_debug PROPERTIES LABELS "tools")
set_tests_properties(golden_debug_codegen PROPERTIES LABELS "tools;port64")
unset(_p4_debug_runner)
unset(_p4_debug_fixture)
