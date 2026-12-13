# Inspect actual object references, not source spellings or the final executable's
# merged host/game imports. LLVM tools understand every ELF/COFF/Mach-O target we build.
# macOS: the LLVM tools beside the pinned clang (ci/macos/build_deps.sh) come first, not Xcode's.
set(_p4_crt_tool_hints)
if(APPLE)
  get_filename_component(_p4_crt_tool_hints "${CMAKE_C_COMPILER}" DIRECTORY)
endif()
find_program(P4_CRT_NM NAMES llvm-nm nm HINTS ${_p4_crt_tool_hints} REQUIRED)
find_program(P4_CRT_OBJDUMP NAMES llvm-objdump objdump HINTS ${_p4_crt_tool_hints} REQUIRED)
add_custom_target(p4crt ALL)
function(p4_crt_guard profile objects definitions)
  set(object_file "${P4_GEN}/crt-${profile}-objects.txt")
  set(definition_file "${P4_GEN}/crt-${profile}-definitions.txt")
  file(GENERATE OUTPUT "${object_file}" CONTENT "$<JOIN:${objects},\n>\n")
  file(GENERATE OUTPUT "${definition_file}" CONTENT "$<JOIN:${definitions},\n>\n")
  set(stamp "${P4_GEN}/crt-${profile}.ok")
  add_custom_command(OUTPUT "${stamp}"
    BYPRODUCTS "${P4_GEN}/crt-${profile}.json" "${P4_GEN}/crt-${profile}.tsv"
    COMMAND "${P4_PYTHON}" "${CMAKE_SOURCE_DIR}/tools/crt_guard.py"
      --objects-file "${object_file}" --definitions-file "${definition_file}"
      --decomp "${P4_DECOMP}" --build "${P4_GEN}" --nm "${P4_CRT_NM}" --objdump "${P4_CRT_OBJDUMP}"
      --compile-commands "${CMAKE_BINARY_DIR}/compile_commands.json"
      --report "${P4_GEN}/crt-${profile}.json" ${ARGN}
    COMMAND "${CMAKE_COMMAND}" -E touch "${stamp}"
    DEPENDS ${objects} ${definitions} "${object_file}" "${definition_file}"
      "${CMAKE_SOURCE_DIR}/tools/crt_guard.py" "${CMAKE_SOURCE_DIR}/tools/gen_port.py"
      "${CMAKE_SOURCE_DIR}/config/host_symbols_allow.txt"
      "${CMAKE_SOURCE_DIR}/config/crt_host_adapters.json"
      "${CMAKE_SOURCE_DIR}/config/call_traps.txt"
      "${CMAKE_SOURCE_DIR}/tools/crt_flow.py" "${CMAKE_BINARY_DIR}/compile_commands.json"
      "${CMAKE_SOURCE_DIR}/config/port_symbols.txt" "${CMAKE_SOURCE_DIR}/config/port_symbols_manual.txt"
      "${CMAKE_SOURCE_DIR}/config/native_names.txt"
      "${CMAKE_SOURCE_DIR}/include/p4pc/libc_rename.h" ${P4_DECOMP_SYMBOL_FILES}
    VERBATIM COMMENT "Auditing ${profile} game CRT bindings and callers")
  add_custom_target(p4crt_${profile} DEPENDS "${stamp}")
  add_dependencies(p4crt p4crt_${profile})
  set(P4_CRT_${profile}_STAMP "${stamp}" PARENT_SCOPE)
endfunction()

# No fused multiply-add in the port's own machine code (tools/check_no_fma.py, config/no_fma.json). The EE's multiply and add are separate roundings;
# every target is compiled with -ffp-contract=off, and this inspects the objects the compiler actually produced (ELF, COFF and Mach-O, x86-64 and
# AArch64: Android and macOS arm64 included) so a dropped flag, a new target or a vendored object cannot bring a fused instruction in unseen.
# The guard fails the build; it runs after the objects exist and gates the profile's umbrella target (p4decomp64, p4decomp64w) or its tables.
function(p4_no_fma_guard profile objects)
  set(object_file "${P4_GEN}/no-fma-${profile}-objects.txt")
  file(GENERATE OUTPUT "${object_file}" CONTENT "$<JOIN:${objects},\n>\n")
  set(stamp "${P4_GEN}/no-fma-${profile}.ok")
  add_custom_command(OUTPUT "${stamp}"
    BYPRODUCTS "${P4_GEN}/no-fma-${profile}.json"
    COMMAND "${P4_PYTHON}" "${CMAKE_SOURCE_DIR}/tools/check_no_fma.py"
      --objects-file "${object_file}" --objdump "${P4_CRT_OBJDUMP}" --policy "${CMAKE_SOURCE_DIR}/config/no_fma.json"
      --summary "${P4_GEN}/no-fma-${profile}.json"
    COMMAND "${CMAKE_COMMAND}" -E touch "${stamp}"
    DEPENDS ${objects} "${object_file}" "${CMAKE_SOURCE_DIR}/tools/check_no_fma.py" "${CMAKE_SOURCE_DIR}/config/no_fma.json"
    VERBATIM COMMENT "Checking ${profile} objects for fused multiply-add")
  add_custom_target(p4nofma_${profile} DEPENDS "${stamp}")
  add_dependencies(p4crt p4nofma_${profile})
  set(P4_NOFMA_${profile}_STAMP "${stamp}" PARENT_SCOPE)
endfunction()

# Undefined behaviour the matching C leaves in the mirror (public issue 20): a read of a never-assigned local, a function that
# ends without its return. clang may delete the code behind either; tools/uninit_guard.py reads the diagnostics tools/port64/unit64.py
# keeps next to every object and fails on any config/uninit_expected.txt does not explain, tools/fall_off_guard.py reads the objects'
# own code (x86-64, arm64 ELF/COFF/Mach-O) for a function that ends without a return, however it came about.
# -DP4_UB_GUARD=fail|warn (default fail; warn on macOS, whose clang no CI lane has run the guards with).
set(_p4_ub_default fail)
if(APPLE)
  set(_p4_ub_default warn)
endif()
set(P4_UB_GUARD "${_p4_ub_default}" CACHE STRING "uninitialised-read / fall-off guards: fail the build (fail) or only report (warn)")
set(_p4_ub_args)
if(P4_UB_GUARD STREQUAL "warn")
  set(_p4_ub_args --warn-only)
endif()
function(p4_ub_guard profile units_dir objects)
  set(object_file "${P4_GEN}/ub-${profile}-objects.txt")
  file(GENERATE OUTPUT "${object_file}" CONTENT "$<JOIN:${objects},\n>\n")
  set(stamp "${P4_GEN}/ub-${profile}.ok")
  add_custom_command(OUTPUT "${stamp}"
    COMMAND "${P4_PYTHON}" "${CMAKE_SOURCE_DIR}/tools/uninit_guard.py"
      --units-dir "${units_dir}" --gen "${P4_GEN}" --expected "${CMAKE_SOURCE_DIR}/config/uninit_expected.txt" ${_p4_ub_args}
    COMMAND "${P4_PYTHON}" "${CMAKE_SOURCE_DIR}/tools/fall_off_guard.py"
      --objdump "${P4_CRT_OBJDUMP}" --objects-file "${object_file}" ${_p4_ub_args}
    COMMAND "${CMAKE_COMMAND}" -E touch "${stamp}"
    DEPENDS ${objects} "${object_file}"
      "${CMAKE_SOURCE_DIR}/tools/uninit_guard.py" "${CMAKE_SOURCE_DIR}/tools/fall_off_guard.py"
      "${CMAKE_SOURCE_DIR}/config/uninit_expected.txt" "${CMAKE_SOURCE_DIR}/config/fall_off_allow.txt"
      "${CMAKE_SOURCE_DIR}/config/fall_off_noreturn.txt"
    VERBATIM COMMENT "Checking ${profile} for uninitialised reads, missing returns and bodies that fall off their end")
  add_custom_target(p4ub_${profile} DEPENDS "${stamp}")
  add_dependencies(p4crt p4ub_${profile})
  set(P4_UB_${profile}_STAMP "${stamp}" PARENT_SCOPE)
endfunction()

# Bootstrap/viewer sources belong to executable targets rather than p4port.
# Audit their actual compile-command objects after compilation and before link.
function(p4_crt_entry target definitions)
  if(APPLE)
    target_link_options(${target} PRIVATE "LINKER:-map,${P4_GEN}/crt-link-${target}.map")   # (ld64's spelling)
  else()
    target_link_options(${target} PRIVATE "LINKER:-Map,${P4_GEN}/crt-link-${target}.map")
  endif()
  add_custom_command(TARGET ${target} PRE_LINK
    COMMAND "${P4_PYTHON}" "${CMAKE_SOURCE_DIR}/tools/crt_guard.py"
      --compile-commands "${CMAKE_BINARY_DIR}/compile_commands.json" --compile-target "${target}"
      --definitions-file "${definitions}"
      --decomp "${P4_DECOMP}" --build "${P4_GEN}" --nm "${P4_CRT_NM}" --objdump "${P4_CRT_OBJDUMP}"
      --report "${P4_GEN}/crt-entry-${target}.json" ${ARGN}
    VERBATIM COMMENT "Auditing ${target} native entry CRT bindings")
  set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS
    "${CMAKE_SOURCE_DIR}/tools/crt_guard.py" "${CMAKE_SOURCE_DIR}/config/crt_host_adapters.json"
    "${CMAKE_SOURCE_DIR}/config/host_symbols_allow.txt" "${CMAKE_SOURCE_DIR}/tools/crt_flow.py"
    "${CMAKE_SOURCE_DIR}/config/call_traps.txt")
endfunction()

