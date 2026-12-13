# The first-registered exit tail must replace/spawn the same image after cleanup.
add_executable(restart_probe restart_probe.c "${CMAKE_SOURCE_DIR}/src/platform/os/restart.c" "${P4_OS_SRC}")
target_include_directories(restart_probe PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_link_libraries(restart_probe m)
# Python is CTest's outer command, so forward the target's emulator to its child.
get_target_property(_p4_restart_runner restart_probe CROSSCOMPILING_EMULATOR)
if(NOT _p4_restart_runner)
  unset(_p4_restart_runner)
endif()
add_test(NAME process_restart COMMAND "${P4_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/restart_test.py"
  ${_p4_restart_runner} "$<TARGET_FILE:restart_probe>")
unset(_p4_restart_runner)
set_tests_properties(process_restart PROPERTIES TIMEOUT 90)

# The game calls the retail qsort through the same libc alias as this fixture.
# Equal keys have a fixed retail permutation, independent of the host CRT.
add_executable(qsort_test qsort_test.c "${CMAKE_SOURCE_DIR}/src/platform/ee_bytes.c" ${P4_GUEST_TEST_SRC})
target_include_directories(qsort_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_link_libraries(qsort_test m)
add_test(NAME qsort_retail_order COMMAND qsort_test)
set_tests_properties(qsort_retail_order PROPERTIES SKIP_RETURN_CODE 77)

# One shared allocation-free native SHA core; no disc, renderer or package runtime.
add_executable(content_digest_test content_digest_test.c
  "${CMAKE_SOURCE_DIR}/src/platform/content_digest.c")
target_include_directories(content_digest_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
add_test(NAME content_digest COMMAND content_digest_test)
set_tests_properties(content_digest PROPERTIES TIMEOUT 30)

# The table service's battle-bank extent registry; no retail bytes/combat mocks.
add_executable(game_table_extents_test game_table_extents_test.c
  "${CMAKE_SOURCE_DIR}/src/platform/mods/game_table_extents.c" ${P4_GUEST_TEST_SRC})
target_include_directories(game_table_extents_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_compile_definitions(game_table_extents_test PRIVATE ${P4_PORT_DEFINES})
target_link_libraries(game_table_extents_test m)
add_test(NAME game_table_extents COMMAND game_table_extents_test)
set_tests_properties(game_table_extents PROPERTIES SKIP_RETURN_CODE 77)

# Session overlays of those banks (p4.tables) over synthetic guest banks.
add_executable(game_table_overlay_test game_table_overlay_test.c
  "${CMAKE_SOURCE_DIR}/src/platform/mods/game_table_overlay.c"
  "${CMAKE_SOURCE_DIR}/src/platform/mods/game_table_extents.c" ${P4_GUEST_TEST_SRC})
target_include_directories(game_table_overlay_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_compile_definitions(game_table_overlay_test PRIVATE ${P4_PORT_DEFINES})
target_link_libraries(game_table_overlay_test m)
add_test(NAME game_table_overlay COMMAND game_table_overlay_test)
set_tests_properties(game_table_overlay PROPERTIES SKIP_RETURN_CODE 77)

# The battle simulator's Zig modules link here one object each, as in p4port (cmake/sources/187-battle-sim.cmake): each module is
# its own root, so a test links exactly the modules it names. Their translated bindings reach headers by the src/platform path.
set(_p4_battle_sim_dir "${CMAKE_SOURCE_DIR}/src/platform/battle_sim")
set_source_files_properties("${_p4_battle_sim_dir}/entry.zig" "${_p4_battle_sim_dir}/prepare.zig"
  "${_p4_battle_sim_dir}/result_prompt.zig" "${_p4_battle_sim_dir}/events.zig" "${_p4_battle_sim_dir}/strategy.zig"
  "${_p4_battle_sim_dir}/live_entry.zig" "${_p4_battle_sim_dir}/policy_test_adapter.zig"
  PROPERTIES INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/src/platform")

# Canonical saves, preparation wire, extent-bounded encounter start and the
# post-battle skill-offer decline input.
add_executable(battle_sim_table_test battle_sim_table_test.c
  "${_p4_battle_sim_dir}/entry.zig"
  "${_p4_battle_sim_dir}/prepare.zig"
  "${_p4_battle_sim_dir}/result_prompt.zig"
  "${CMAKE_SOURCE_DIR}/src/platform/mods/game_table_extents.c" ${P4_GUEST_TEST_SRC})
target_include_directories(battle_sim_table_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_compile_definitions(battle_sim_table_test PRIVATE ${P4_PORT_DEFINES})
target_link_libraries(battle_sim_table_test m)
add_test(NAME battle_sim_table COMMAND battle_sim_table_test)
set_tests_properties(battle_sim_table PROPERTIES SKIP_RETURN_CODE 77)

# Policy must follow the native battle item list when item-table rows relocate it.
add_executable(battle_policy_items_test battle_policy_items_test.c)
target_include_directories(battle_policy_items_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
# It is in p4_x64, so an AArch64 build directory on an x86_64 host builds it natively, linked as
# PIE there (that directory drops -no-pie): compile it position-independent after the global -fno-pic.
if(NOT P4_WIN32)
  target_compile_options(battle_policy_items_test PRIVATE -fPIE)
endif()
add_test(NAME battle_policy_items COMMAND battle_policy_items_test)
set_tests_properties(battle_policy_items PROPERTIES LABELS port64)

# Exercise the actual affinity policy's roster decision over synthetic guest records.
add_executable(battle_policy_ratings_test battle_policy_ratings_test.c
  "${_p4_battle_sim_dir}/policy_test_adapter.zig" ${P4_GUEST_TEST_SRC})
target_include_directories(battle_policy_ratings_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_compile_definitions(battle_policy_ratings_test PRIVATE ${P4_PORT_DEFINES})
set_property(SOURCE "${_p4_battle_sim_dir}/policy_test_adapter.zig" APPEND PROPERTY COMPILE_OPTIONS
  -ffunction-sections -fdata-sections)
if(APPLE)
  target_link_options(battle_policy_ratings_test PRIVATE -Wl,-dead_strip)
else()
  target_link_options(battle_policy_ratings_test PRIVATE -Wl,--gc-sections)
endif()
target_link_libraries(battle_policy_ratings_test m)
if(P4_WIN32)
  target_link_libraries(battle_policy_ratings_test ntdll)
endif()
p4_ps2_exe(battle_policy_ratings_test)
add_test(NAME battle_policy_ratings COMMAND battle_policy_ratings_test)
set_tests_properties(battle_policy_ratings PROPERTIES SKIP_RETURN_CODE 77)

# Host C broker contracts only; synthetic packets do not qualify combat.
add_executable(battle_events_test battle_events_test.c
  "${_p4_battle_sim_dir}/events.zig")
target_include_directories(battle_events_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
add_test(NAME battle_events COMMAND battle_events_test)

# Internal execution reducer and native scalar adapters; no combat/renderer.
add_executable(battle_action_exec_test battle_action_exec_test.c
  "${CMAKE_SOURCE_DIR}/src/platform/mods/battle_action_exec.c"
  "${CMAKE_SOURCE_DIR}/src/platform/mods/battle_action_exec_native.c" ${P4_GUEST_TEST_SRC})
target_include_directories(battle_action_exec_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_compile_definitions(battle_action_exec_test PRIVATE ${P4_PORT_DEFINES})
p4_ps2_exe(battle_action_exec_test)
add_test(NAME battle_action_exec COMMAND battle_action_exec_test)
set_tests_properties(battle_action_exec PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 30)

# The strategic candidate policy's (8) decision rules over the facts policy.zig gathers.
add_executable(battle_strategy_test battle_strategy_test.c
  "${_p4_battle_sim_dir}/strategy.zig")
target_include_directories(battle_strategy_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
add_test(NAME battle_strategy COMMAND battle_strategy_test)

add_executable(battle_expert_test battle_expert_test.c
  "${_p4_battle_sim_dir}/expert.zig"
  "${_p4_battle_sim_dir}/strategy.zig")
target_include_directories(battle_expert_test PRIVATE "${CMAKE_SOURCE_DIR}/include" "${CMAKE_SOURCE_DIR}/src/platform")
add_test(NAME battle_expert COMMAND battle_expert_test)

# The test body runs on a 64-bit host only. On the Linux i386 build its main just returns the skip code and the link drops policy.zig's
# unreferenced sections, as in battle_policy_ratings_test; the 32-bit Windows link keeps them, so that build omits the test.
if(NOT P4_WIN32)
  add_executable(battle_expert_charge_zig_test battle_expert_charge_zig_test.c
    "${_p4_battle_sim_dir}/policy.zig" "${_p4_battle_sim_dir}/expert.zig"
    "${_p4_battle_sim_dir}/strategy.zig" "${CMAKE_SOURCE_DIR}/src/platform/guest.c" "${P4_OS_SRC}")
  target_include_directories(battle_expert_charge_zig_test PRIVATE "${CMAKE_SOURCE_DIR}/include" "${CMAKE_SOURCE_DIR}/src/platform")
  set_property(SOURCE "${_p4_battle_sim_dir}/policy.zig" APPEND PROPERTY COMPILE_OPTIONS -ffunction-sections -fdata-sections)
  if(APPLE)
    target_link_options(battle_expert_charge_zig_test PRIVATE -Wl,-dead_strip)
  else()
    target_link_options(battle_expert_charge_zig_test PRIVATE -Wl,--gc-sections)
  endif()
  # In p4_x64 like battle_policy_items_test: an AArch64 build directory on an x86_64 host builds it natively, linked as PIE.
  target_compile_options(battle_expert_charge_zig_test PRIVATE -fPIE)
  add_test(NAME battle_expert_charge_zig COMMAND battle_expert_charge_zig_test)
  # port64: the 64-bit twin runs the body; the i386 original only skips, so it stays out of the hostunit shard (tools/hostunit.py OMIT).
  set_tests_properties(battle_expert_charge_zig PROPERTIES SKIP_RETURN_CODE 77 LABELS port64)
endif()

add_executable(battle_observation_test battle_observation_test.c
  "${CMAKE_SOURCE_DIR}/src/platform/battle_sim/observation.c"
  "${_p4_battle_sim_dir}/expert.zig"
  "${_p4_battle_sim_dir}/strategy.zig")
target_include_directories(battle_observation_test PRIVATE "${CMAKE_SOURCE_DIR}/include" "${CMAKE_SOURCE_DIR}/src/platform")
target_compile_definitions(battle_observation_test PRIVATE BSIM_EXTERNAL_GUEST=1)
# In p4_x64 like battle_policy_items_test: an AArch64 build directory on an x86_64 host builds it natively, linked as PIE.
if(NOT P4_WIN32)
  target_compile_options(battle_observation_test PRIVATE -fPIE)
endif()
add_test(NAME battle_observation COMMAND battle_observation_test)
# port64: the 64-bit twin runs the body; the i386 original only skips, so it stays out of the hostunit shard (tools/hostunit.py OMIT).
set_tests_properties(battle_observation PROPERTIES SKIP_RETURN_CODE 77 LABELS port64)

add_executable(battle_expert_parity_test battle_expert_parity_test.c battle_expert_c_reference.c
  "${_p4_battle_sim_dir}/expert.zig" "${_p4_battle_sim_dir}/strategy.zig")
target_include_directories(battle_expert_parity_test PRIVATE "${CMAKE_SOURCE_DIR}/include" "${CMAKE_SOURCE_DIR}/src/platform")
add_test(NAME battle_expert_parity COMMAND battle_expert_parity_test)

add_executable(battle_live_entry_test battle_live_entry_test.c
  "${_p4_battle_sim_dir}/live_entry.zig")
target_include_directories(battle_live_entry_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
add_test(NAME battle_live_entry COMMAND battle_live_entry_test)
unset(_p4_battle_sim_dir)

# Original-retail collision seam decoding with synthetic memory only.
add_executable(lockstep_battle_boundary_test lockstep_battle_boundary_test.c)
target_include_directories(lockstep_battle_boundary_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
add_test(NAME lockstep_battle_boundary COMMAND lockstep_battle_boundary_test)

# Execute the actual card-restore override against a synthetic section image.
add_executable(lockstep_restore_witness_test lockstep_restore_witness_test.c
  lockstep_align_guest_header_test.c "${CMAKE_SOURCE_DIR}/src/platform/ee_bytes.c" ${P4_GUEST_TEST_SRC})
target_include_directories(lockstep_restore_witness_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_link_libraries(lockstep_restore_witness_test m)
add_test(NAME lockstep_restore_witness COMMAND lockstep_restore_witness_test)
set_tests_properties(lockstep_restore_witness PROPERTIES SKIP_RETURN_CODE 77)

set(P4_EE_DECIMAL_SOURCES
  "${CMAKE_SOURCE_DIR}/src/platform/ee_decimal.c"
  "${CMAKE_SOURCE_DIR}/src/platform/ee_dtoa.c"
  "${CMAKE_SOURCE_DIR}/src/platform/ps2_fpbit.c"
  "${CMAKE_SOURCE_DIR}/src/platform/kernel_heap.c"
  "${CMAKE_SOURCE_DIR}/src/platform/ee_heap.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/ee_heap_kernel.c")
# These fixtures exercise the production heap, not guest_test.c's bump allocator.
set(P4_EE_STDIO_GUEST_SOURCES ${P4_GUEST_TEST_SRC})
list(REMOVE_ITEM P4_EE_STDIO_GUEST_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/guest_test.c")
set(P4_EE_CRT_SOURCES
  "${CMAKE_SOURCE_DIR}/src/platform/ee_bytes.c"
  "${CMAKE_SOURCE_DIR}/src/platform/ps2_libc.c"
  "${CMAKE_SOURCE_DIR}/src/platform/ee_printf.c"
  "${CMAKE_SOURCE_DIR}/src/platform/ee_scanf.c"
  "${CMAKE_SOURCE_DIR}/src/platform/ee_strtod.c"
  "${CMAKE_SOURCE_DIR}/src/platform/ee_libm.c"
  "${CMAKE_SOURCE_DIR}/src/platform/ee_float.c"
  "${CMAKE_SOURCE_DIR}/overrides/00440bb8.c"
  ${P4_EE_DECIMAL_SOURCES})

# Test the shipping CRT seam. PE links must resolve the real libm wrapper
# dependencies even when section GC later discards their unused code.
add_executable(ps2_libc_test ps2_libc_test.c ${P4_EE_CRT_SOURCES} ${P4_EE_STDIO_GUEST_SOURCES})
target_include_directories(ps2_libc_test PRIVATE "${CMAKE_SOURCE_DIR}/include"
  "${CMAKE_SOURCE_DIR}/src/platform" "${CMAKE_SOURCE_DIR}/third_party")
target_compile_options(ps2_libc_test PRIVATE -ffunction-sections -fdata-sections)
target_link_options(ps2_libc_test PRIVATE LINKER:--gc-sections)
target_link_libraries(ps2_libc_test m)
add_test(NAME ps2_libc COMMAND ps2_libc_test)
set_tests_properties(ps2_libc PROPERTIES SKIP_RETURN_CODE 77)

set(P4_IMAGE_PS2_ADMISSION_SOURCES
  "${CMAKE_CURRENT_SOURCE_DIR}/golden_debug_ps2_loader.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_debug.c"
  "${CMAKE_SOURCE_DIR}/src/platform/golden/golden_debug_runtime.c")

# Original-ELF dtoa differential, including the original allocator and IRQ
# brackets. No native patch registrations or call hooks enter the interpreter.
add_executable(ee_decimal_oracle_test ee_decimal_oracle_test.c
  ${P4_EE_DECIMAL_SOURCES}
  "${CMAKE_SOURCE_DIR}/src/platform/ee_float.c"
  "${CMAKE_SOURCE_DIR}/src/image.c"
  "${CMAKE_SOURCE_DIR}/tools/mipsdiff/r5900.c" ${P4_EE_STDIO_GUEST_SOURCES} ${P4_IMAGE_PS2_ADMISSION_SOURCES})
target_include_directories(ee_decimal_oracle_test PRIVATE
  "${CMAKE_SOURCE_DIR}/include" "${CMAKE_SOURCE_DIR}/src/platform"
  "${CMAKE_SOURCE_DIR}/third_party" "${CMAKE_SOURCE_DIR}/tools/mipsdiff")
target_link_libraries(ee_decimal_oracle_test m)
p4_ps2_exe(ee_decimal_oracle_test)
add_test(NAME ee_decimal_retail_oracle COMMAND ee_decimal_oracle_test)
set_tests_properties(ee_decimal_retail_oracle PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)

add_executable(ee_printf_oracle_test ee_printf_oracle_test.c ${P4_EE_DECIMAL_SOURCES}
  "${CMAKE_SOURCE_DIR}/src/platform/ee_printf.c"
  "${CMAKE_SOURCE_DIR}/src/platform/ee_float.c"
  "${CMAKE_SOURCE_DIR}/src/image.c"
  "${CMAKE_SOURCE_DIR}/tools/mipsdiff/r5900.c" ${P4_EE_STDIO_GUEST_SOURCES} ${P4_IMAGE_PS2_ADMISSION_SOURCES})
target_include_directories(ee_printf_oracle_test PRIVATE
  "${CMAKE_SOURCE_DIR}/include" "${CMAKE_SOURCE_DIR}/src/platform"
  "${CMAKE_SOURCE_DIR}/third_party" "${CMAKE_SOURCE_DIR}/tools/mipsdiff")
target_link_libraries(ee_printf_oracle_test m)
add_test(NAME ee_printf_retail_oracle COMMAND ee_printf_oracle_test)
set_tests_properties(ee_printf_retail_oracle PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)

# Actual narrow call expressions, not pre-widened va_list words. The 64-bit
# factory reuses explicitly full-rewritten object twins from 220-port64-host.
add_library(printf_abi_calls OBJECT "${CMAKE_CURRENT_SOURCE_DIR}/data/ee_printf_abi_calls.c")
p4_printf_launcher(printf_abi_calls "${CMAKE_CURRENT_SOURCE_DIR}/data" none)
add_executable(ee_printf_abi_oracle_test ee_printf_abi_oracle_test.c
  $<TARGET_OBJECTS:printf_abi_calls> ${P4_EE_DECIMAL_SOURCES}
  "${CMAKE_SOURCE_DIR}/src/platform/ee_printf.c"
  "${CMAKE_SOURCE_DIR}/src/platform/ee_float.c"
  "${CMAKE_SOURCE_DIR}/src/image.c"
  "${CMAKE_SOURCE_DIR}/tools/mipsdiff/r5900.c" ${P4_EE_STDIO_GUEST_SOURCES} ${P4_IMAGE_PS2_ADMISSION_SOURCES})
target_include_directories(ee_printf_abi_oracle_test PRIVATE
  "${CMAKE_SOURCE_DIR}/include" "${CMAKE_SOURCE_DIR}/src/platform"
  "${CMAKE_SOURCE_DIR}/third_party" "${CMAKE_SOURCE_DIR}/tools/mipsdiff")
target_link_libraries(ee_printf_abi_oracle_test m)
p4_ps2_exe(ee_printf_abi_oracle_test)
add_test(NAME ee_printf_abi_retail_oracle COMMAND ee_printf_abi_oracle_test)
set_tests_properties(ee_printf_abi_retail_oracle PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)

add_executable(ee_scanf_oracle_test ee_scanf_oracle_test.c ${P4_EE_CRT_SOURCES}
  "${CMAKE_SOURCE_DIR}/src/image.c"
  "${CMAKE_SOURCE_DIR}/tools/mipsdiff/r5900.c" ${P4_EE_STDIO_GUEST_SOURCES} ${P4_IMAGE_PS2_ADMISSION_SOURCES})
target_include_directories(ee_scanf_oracle_test PRIVATE
  "${CMAKE_SOURCE_DIR}/include" "${CMAKE_SOURCE_DIR}/src/platform"
  "${CMAKE_SOURCE_DIR}/third_party" "${CMAKE_SOURCE_DIR}/tools/mipsdiff")
target_link_libraries(ee_scanf_oracle_test m)
add_test(NAME ee_scanf_retail_oracle COMMAND ee_scanf_oracle_test)
set_tests_properties(ee_scanf_retail_oracle PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)

# The retail libm cores (ee_libm.c, through the EE float launcher like the game) in the EE float mode: one hash per function over a fixed sweep, the same on
# both targets (tests/ee_libm_test.c, hashes in ee_libm_expect.h, recorded from the Linux build).
if(P4_EE_FLOAT)
  add_library(ee_libm_obj OBJECT "${CMAKE_SOURCE_DIR}/src/platform/ee_libm.c" "${CMAKE_SOURCE_DIR}/tests/ee_add_inline_fn.c")
  set_target_properties(ee_libm_obj PROPERTIES C_COMPILER_LAUNCHER "${P4_PYTHON};${CMAKE_SOURCE_DIR}/tools/ee_float_cc.py;--modes=${P4_EE_FLOAT_OPS}")
  add_executable(ee_libm_test ee_libm_test.c "${CMAKE_SOURCE_DIR}/src/platform/ee_float.c" $<TARGET_OBJECTS:ee_libm_obj>)
  target_link_libraries(ee_libm_test m)
  add_test(NAME ee_libm COMMAND ee_libm_test)
  set_tests_properties(ee_libm PROPERTIES SKIP_RETURN_CODE 77)
endif()

# The float-state check (state_dump.c, p4pc_fpu_check) restores the EE mode after a driver call changed it.
add_executable(fpu_state_test fpu_state_test.c state_dump_test_stubs.c "${CMAKE_SOURCE_DIR}/src/platform/state_dump.c" "${P4_OS_SRC}")
target_link_libraries(fpu_state_test m)
add_test(NAME fpu_state COMMAND fpu_state_test)
set_tests_properties(fpu_state PROPERTIES SKIP_RETURN_CODE 77)

# The GL call filter tracks the driver's bindings through deletes (src/render/p4gl_gl.c; an offscreen context, skipped without one).
add_executable(gl_cache_test gl_cache_test.c "${CMAKE_SOURCE_DIR}/src/render/p4gl_gl.c" "${CMAKE_SOURCE_DIR}/src/render/p4gl_rt.c" "${P4_OS_SRC}")
target_sources(gl_cache_test PRIVATE "${CMAKE_SOURCE_DIR}/src/render/p4gl_profile.c")
target_include_directories(gl_cache_test PRIVATE "${CMAKE_SOURCE_DIR}/src/render")
target_link_libraries(gl_cache_test m ${P4_SDL3_LIB})

add_executable(gpu_trace_test gpu_trace_test.c "${CMAKE_SOURCE_DIR}/src/render/p4gl_profile.c"
  "${CMAKE_SOURCE_DIR}/src/render/p4gl_gl.c" "${CMAKE_SOURCE_DIR}/src/render/p4gl_rt.c" "${P4_OS_SRC}")
target_include_directories(gpu_trace_test PRIVATE "${CMAKE_SOURCE_DIR}/src/render")
target_compile_definitions(gpu_trace_test PRIVATE SDL_GL_GetProcAddress=p4gpu_test_proc SDL_STATIC_LIB)
target_link_libraries(gpu_trace_test m ${P4_SDL3_LIB})
add_test(NAME gpu_trace COMMAND gpu_trace_test)
add_test(NAME gl_cache COMMAND gl_cache_test)
set_tests_properties(gl_cache PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl")
# The same cases with the driver calls on the render thread, and that thread's command stream against a fake driver (no context, no window).
add_test(NAME gl_cache_rt COMMAND "${CMAKE_COMMAND}" -E env P4PC_RENDER_THREAD=1 $<TARGET_FILE:gl_cache_test>)
set_tests_properties(gl_cache_rt PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl")
add_executable(render_thread_test render_thread_test.c "${CMAKE_SOURCE_DIR}/src/render/p4gl_gl.c" "${CMAKE_SOURCE_DIR}/src/render/p4gl_rt.c"
  "${CMAKE_SOURCE_DIR}/src/render/p4gl_profile.c" "${P4_OS_SRC}")
target_include_directories(render_thread_test PRIVATE "${CMAKE_SOURCE_DIR}/src/render")
target_link_libraries(render_thread_test m ${P4_SDL3_LIB})
add_test(NAME render_thread COMMAND render_thread_test)
# The window surface going away and coming back (an Android pause and resume): the binding follows the surface whatever order the events came in.
add_executable(surface_rebind_test surface_rebind_test.c)
target_include_directories(surface_rebind_test PRIVATE "${CMAKE_SOURCE_DIR}/src/render")
add_test(NAME surface_rebind COMMAND surface_rebind_test)

# When a phone's clock is held up by spinning the waits (include/p4pc/clock_hold.h).
add_executable(clock_hold_test clock_hold_test.c)
target_include_directories(clock_hold_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
add_test(NAME clock_hold COMMAND clock_hold_test)

# VU0 helper equivalence checks.
add_executable(vu0_helpers_test vu0_helpers_test.c "${CMAKE_SOURCE_DIR}/src/vu0.c" "${CMAKE_SOURCE_DIR}/src/platform/ee_float.c")
target_include_directories(vu0_helpers_test PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_link_libraries(vu0_helpers_test m)
add_test(NAME vu0_helpers COMMAND vu0_helpers_test)

# Memory-card folder shim: save round-trip under a build-dir save root.
add_executable(memcard_test memcard_test.c "${CMAKE_SOURCE_DIR}/src/platform/memcard/ps2_memcard.c" "${P4_OS_SRC}")
target_link_libraries(memcard_test m)
target_compile_definitions(memcard_test PRIVATE ${P4_PORT_DEFINES})
add_test(NAME memcard_roundtrip COMMAND memcard_test "${CMAKE_BINARY_DIR}/memcard_test_save")
add_test(NAME memcard_long_path COMMAND memcard_test "${CMAKE_BINARY_DIR}/memcard_long_path_save" --long-path)
add_test(NAME memcard_utf8 COMMAND memcard_test "${CMAKE_BINARY_DIR}/memcard_utf8_save" --utf8)

# Keyboard-to-pad: key array to snapshot to DualShock 2 packet (SDL is linked for pad_sdl.c).
add_executable(pad_keyboard_test pad_keyboard_test.c
  "${CMAKE_SOURCE_DIR}/src/platform/pad/pad_sdl.c" "${CMAKE_SOURCE_DIR}/src/platform/config/p4cfg.c" "${CMAKE_SOURCE_DIR}/src/platform/pad/walk_script.c" "${CMAKE_SOURCE_DIR}/src/platform/pad/ps2_pad.c" "${P4_OS_SRC}")
target_sources(pad_keyboard_test PRIVATE battle_sim_inactive.c)
target_link_libraries(pad_keyboard_test m ${P4_SDL3_LIB})
add_test(NAME pad_keyboard COMMAND pad_keyboard_test)

# The gamepad path on SDL virtual gamepads (layout, sticks, triggers, hotplug); skipped where the game's GL window cannot be created.
add_executable(pad_gamepad_test pad_gamepad_test.c
  "${CMAKE_SOURCE_DIR}/src/platform/pad/pad_sdl.c" "${CMAKE_SOURCE_DIR}/src/platform/config/p4cfg.c" "${CMAKE_SOURCE_DIR}/src/platform/pad/walk_script.c" "${CMAKE_SOURCE_DIR}/src/platform/pad/ps2_pad.c" "${P4_OS_SRC}")
target_sources(pad_gamepad_test PRIVATE battle_sim_inactive.c)
target_link_libraries(pad_gamepad_test m ${P4_SDL3_LIB})
target_compile_definitions(pad_gamepad_test PRIVATE ${P4_PORT_DEFINES})
add_test(NAME pad_gamepad COMMAND pad_gamepad_test)
add_test(NAME pad_gamepad_frame_clock COMMAND pad_gamepad_test --frame-clocked)
set_tests_properties(pad_gamepad pad_gamepad_frame_clock PROPERTIES SKIP_RETURN_CODE 77 LABELS gl)

add_executable(pad_isolation_test pad_isolation_test.c
  "${CMAKE_SOURCE_DIR}/src/platform/pad/pad_sdl.c" "${CMAKE_SOURCE_DIR}/src/platform/config/p4cfg.c" "${CMAKE_SOURCE_DIR}/src/platform/pad/walk_script.c" "${CMAKE_SOURCE_DIR}/src/platform/pad/ps2_pad.c" "${P4_OS_SRC}")
target_sources(pad_isolation_test PRIVATE battle_sim_inactive.c)
target_link_libraries(pad_isolation_test m ${P4_SDL3_LIB})
target_compile_definitions(pad_isolation_test PRIVATE ${P4_PORT_DEFINES})
add_test(NAME pad_isolation_script COMMAND pad_isolation_test script)
add_test(NAME pad_isolation_virtual COMMAND pad_isolation_test virtual)
set_tests_properties(pad_isolation_script pad_isolation_virtual PROPERTIES SKIP_RETURN_CODE 77 LABELS gl)

# The settings file (INI parser, environment precedence, the video policy of src/platform/config/p4cfg.h).
add_executable(config_test config_test.c "${CMAKE_SOURCE_DIR}/src/platform/config/p4cfg.c" "${P4_OS_SRC}")
target_link_libraries(config_test m ${P4_SDL3_LIB})
target_compile_definitions(config_test PRIVATE ${P4_PORT_DEFINES})
add_test(NAME config COMMAND config_test)
# Host paths that are not ASCII (a Windows profile folder with an accented name): the host-path layer, the settings file and the loose-file layer.
add_executable(utf8_path_test utf8_path_test.c "${CMAKE_SOURCE_DIR}/src/platform/config/p4cfg.c"
  "${CMAKE_SOURCE_DIR}/src/platform/files/vfs.c" "${CMAKE_SOURCE_DIR}/src/platform/files/iso9660.c" "${P4_OS_SRC}")
target_include_directories(utf8_path_test PRIVATE "${CMAKE_SOURCE_DIR}/src/platform/files")
target_link_libraries(utf8_path_test m ${P4_SDL3_LIB})
target_compile_definitions(utf8_path_test PRIVATE ${P4_PORT_DEFINES})
add_test(NAME utf8_path COMMAND utf8_path_test "${CMAKE_BINARY_DIR}/utf8_path_scratch")

# Positioned reads (p4_os_pread) and the disc I/O thread that sceCdRead's reads run on.
add_executable(io_worker_test io_worker_test.c "${CMAKE_SOURCE_DIR}/src/platform/files/io_worker.c" "${P4_OS_SRC}")
target_include_directories(io_worker_test PRIVATE "${CMAKE_SOURCE_DIR}/src/platform/files")
target_link_libraries(io_worker_test m ${P4_SDL3_LIB})
target_compile_definitions(io_worker_test PRIVATE ${P4_PORT_DEFINES})
add_test(NAME io_worker COMMAND io_worker_test "${CMAKE_BINARY_DIR}/io_worker_scratch.bin")

# The player's disc: the settings file keeps its path, the executable is found on the image (P4PC_ISO, when set).
add_executable(p4iso_test p4iso_test.c "${CMAKE_SOURCE_DIR}/src/platform/config/p4iso.c" "${CMAKE_SOURCE_DIR}/src/platform/config/p4cfg.c"
  "${CMAKE_SOURCE_DIR}/src/platform/files/iso9660.c" "${P4_OS_SRC}")
target_link_libraries(p4iso_test m ${P4_SDL3_LIB})
target_compile_definitions(p4iso_test PRIVATE ${P4_PORT_DEFINES})
add_test(NAME p4iso COMMAND p4iso_test)
# The player's diagnostics: frame statistics, the area tag, redaction, and the log a run writes (header, perf lines, summary, the clean-exit line).
add_executable(p4diag_test p4diag_test.c "${CMAKE_SOURCE_DIR}/src/platform/diag/p4diag.c" "${CMAKE_SOURCE_DIR}/src/platform/diag/p4latency.c" "${CMAKE_SOURCE_DIR}/src/platform/config/p4cfg.c"
  "${CMAKE_SOURCE_DIR}/src/platform/guest.c" "${P4_OS_SRC}")
target_link_libraries(p4diag_test m ${P4_SDL3_LIB})
target_compile_definitions(p4diag_test PRIVATE ${P4_PORT_DEFINES})
add_test(NAME p4diag COMMAND p4diag_test)
# The latency trace behind P4PC_LATENCY_TRACE: stage bookkeeping, the ring, the blank grid, the CSV.
add_executable(p4latency_test p4latency_test.c "${CMAKE_SOURCE_DIR}/src/platform/diag/p4latency.c" "${P4_OS_SRC}")
target_link_libraries(p4latency_test m ${P4_SDL3_LIB})
target_compile_definitions(p4latency_test PRIVATE ${P4_PORT_DEFINES})
add_test(NAME p4latency COMMAND p4latency_test "${CMAKE_BINARY_DIR}/p4latency_scratch.csv")
# The delta-time clock (include/p4pc/dt.h): whole ticks out of display-rate updates, no drift, no step above the pinned one, the deadline grid.
add_executable(dt_test dt_test.c "${CMAKE_SOURCE_DIR}/src/platform/dt_core.c")
target_link_libraries(dt_test m)
target_compile_definitions(dt_test PRIVATE ${P4_PORT_DEFINES})
add_test(NAME dt COMMAND dt_test)
# Crash reports (the zip, the redaction, the pending notice), the update check (versions, the release JSON, the schedule, a fake transport) and the Config SUPPORT page
# that drives both (docs/platform/diagnostics.md). None of them connects, opens a window or reads a game file.
add_executable(p4report_test p4report_test.c "${CMAKE_SOURCE_DIR}/src/platform/diag/p4report.c" "${P4_OS_SRC}")
target_link_libraries(p4report_test m ${P4_SDL3_LIB})
target_compile_definitions(p4report_test PRIVATE ${P4_PORT_DEFINES})
add_test(NAME p4report COMMAND p4report_test)
add_executable(p4update_test p4update_test.c "${CMAKE_SOURCE_DIR}/src/platform/diag/p4update.c" "${CMAKE_SOURCE_DIR}/src/platform/diag/p4update_net.c"
  "${CMAKE_SOURCE_DIR}/src/platform/config/p4cfg.c" "${P4_OS_SRC}")
target_link_libraries(p4update_test m ${P4_SDL3_LIB})
target_compile_definitions(p4update_test PRIVATE ${P4_PORT_DEFINES})
add_test(NAME p4update COMMAND p4update_test)
add_executable(support_page_test support_page_test.c "${CMAKE_SOURCE_DIR}/src/platform/config/support_page.c" "${CMAKE_SOURCE_DIR}/src/platform/diag/p4report.c"
  "${CMAKE_SOURCE_DIR}/src/platform/diag/p4update.c" "${CMAKE_SOURCE_DIR}/src/platform/diag/p4update_net.c" "${CMAKE_SOURCE_DIR}/src/platform/config/p4cfg.c" "${P4_OS_SRC}")
target_link_libraries(support_page_test m ${P4_SDL3_LIB})
target_compile_definitions(support_page_test PRIVATE ${P4_PORT_DEFINES})
add_test(NAME support_page COMMAND support_page_test)
# The game's own --help: usage on stdout, before any disc, window or settings file is opened.
if(NOT P4_WIN32)
  # This is a startup-only host test, not a GL/game gate. Register its 64-bit
  # twin explicitly so it checks the same output without entering the gate clone cohort.
  _add_test(NAME game_help COMMAND $<TARGET_FILE:p4pc> --help)
  set_tests_properties(game_help PROPERTIES TIMEOUT 20 LABELS host
    PASS_REGULAR_EXPRESSION "usage:.*--import-save FILE_OR_FOLDER \\[--slot N\\].*p4mod --help")
  if(TARGET p4pc64)
    _add_test(NAME game_help64 COMMAND $<TARGET_FILE:p4pc64> --help)
    set_tests_properties(game_help64 PROPERTIES TIMEOUT 20 LABELS "host;port64"
      PASS_REGULAR_EXPRESSION "usage:.*--import-save FILE_OR_FOLDER \\[--slot N\\].*p4mod --help")
  endif()
endif()
target_compile_definitions(pad_keyboard_test PRIVATE ${P4_PORT_DEFINES})

# File layer against the retail disc. Skipped (exit 77) unless P4PC_ISO names the image.
add_executable(files_test files_test.c "${CMAKE_SOURCE_DIR}/src/platform/files/vfs.c"
  "${CMAKE_SOURCE_DIR}/src/platform/files/iso9660.c" "${P4_OS_SRC}")
target_include_directories(files_test PRIVATE "${CMAKE_SOURCE_DIR}/src/platform/files")
add_test(NAME files_disc COMMAND files_test)
set_tests_properties(files_disc PROPERTIES SKIP_RETURN_CODE 77)
target_compile_definitions(files_test PRIVATE ${P4_PORT_DEFINES})

# Paletted native texture decode (src/render/p4gl_nativetex.c) on the textures of one disc model.
# Skipped (exit 77) unless P4PC_ISO names the image.
add_executable(native_tex_test native_tex_test.c "${CMAKE_SOURCE_DIR}/src/render/p4gl_nativetex.c"
  "${CMAKE_SOURCE_DIR}/src/platform/files/vfs.c" "${CMAKE_SOURCE_DIR}/src/platform/files/iso9660.c" "${P4_OS_SRC}")
target_include_directories(native_tex_test PRIVATE "${CMAKE_SOURCE_DIR}/src/render" "${CMAKE_SOURCE_DIR}/src/platform/files")
add_test(NAME native_tex COMMAND native_tex_test)
set_tests_properties(native_tex PROPERTIES SKIP_RETURN_CODE 77)
target_compile_definitions(native_tex_test PRIVATE ${P4_PORT_DEFINES})

# fp-bit helpers (src/platform/ps2_fpbit.c): retail __pack_f, __unpack_f, __unpack_d and
# __fpcmp_parts_d, checked against input/output pairs worked from the retail asm.
add_executable(fpbit_test fpbit_test.c "${CMAKE_SOURCE_DIR}/src/platform/ps2_fpbit.c" "${CMAKE_SOURCE_DIR}/src/platform/guest.c" "${P4_OS_SRC}")
target_include_directories(fpbit_test PRIVATE "${CMAKE_SOURCE_DIR}/include" "${CMAKE_SOURCE_DIR}/src/platform")
target_link_libraries(fpbit_test m)
add_test(NAME fpbit COMMAND fpbit_test)

# RwMatrix overrides (overrides/003df9f0.c, 003e0680.c, 003e0e20.c): orthonormalise, axis rotation
# and combine modes, with the override sources included as they are spliced into the mirror.
add_executable(matrix_override_test matrix_override_test.c)
target_include_directories(matrix_override_test PRIVATE "${CMAKE_SOURCE_DIR}/overrides")
target_link_libraries(matrix_override_test m)
add_test(NAME matrix_override COMMAND matrix_override_test)

