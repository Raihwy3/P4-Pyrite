# Bust-up converter (src/platform/golden/golden_bustup.c, docs/golden_mode/specs/re/bustup-golden-vs-ps2.md): the C converter against the reference of tests/golden_bustup.py.
add_executable(golden_bustup_native_cli golden_bustup_native_cli.c
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_bustup.c")
set_target_properties(golden_bustup_native_cli PROPERTIES P4PC_HEADLESS_NO_GUEST_INJECTION TRUE)
target_include_directories(golden_bustup_native_cli PRIVATE "${CMAKE_SOURCE_DIR}/include" "${CMAKE_SOURCE_DIR}/src/platform/golden")
target_link_libraries(golden_bustup_native_cli m)
p4_target_command(golden_bustup_native_command golden_bustup_native_cli)
add_test(NAME golden_bustup_native COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/golden_bustup_native_test.py" ${golden_bustup_native_command})
set_tests_properties(golden_bustup_native PROPERTIES TIMEOUT 300)
