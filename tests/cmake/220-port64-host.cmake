# Host witness factories for Linux x86_64 and Windows x64. References are declared
# in their owning areas; 290-port64-host-cases registers both ABIs after final
# source-test policy. The original i386 targets remain the nightly reference.
include("${CMAKE_SOURCE_DIR}/cmake/wine-tests.cmake")
# The renderers whose port frames the *_nvidia64 gates and their *-nvidia-rtx4080 references are qualified for: P4PC_GATE_RENDERER takes this
# '|'-separated list and a gate runs when the loaded GL_RENDERER equals one entry (src/render/p4gl_gl.c renderer_listed), else it skips (77).
# 1. the reference GPU, the owner's RTX 4080 Laptop (native WGL, driver 610.88), which captured every reference;
# 2. the Colab L4 (Linux, NVIDIA driver 580.82), for every gate whose L4 frame is byte-identical to the 4080's (evidence: the private renderer-gates notes,
#    "Qualified renderers").
# A renderer joins this list only with the same byte-for-byte evidence on the gate; any other GPU keeps skipping these gates.
set(p4Renderer4080 "NVIDIA GeForce RTX 4080 Laptop GPU/PCIe/SSE2")
set(p4QualifiedRenderers "${p4Renderer4080}|NVIDIA L4/PCIe/SSE2")
# The gates the L4 is NOT qualified for: they name the 4080 alone (p4_gate_renderer), the L4 skips them and a reference for them is captured on the PC. All of
# them still pass their limit on the L4; their L4 frame is a few pixels or 1 to 2 levels off the 4080's: the fog gates (fog_battle 328 pixels, one by 96 levels;
# near_fog 1 pixel), widescreen_battle_16_9 (421 pixels since the RpMatFX dual-texture pass) and, since the GS fog stage runs in whole steps (p4gl_atomic.c), the
# frames that carry fog or a vertex colour that the L4 rounds the other way on a few bytes. The 12 gates left (the title covers, the all-out/shuffle/cast-eyes
# widescreen frames, velvet_windows_blurry, tv_world_enter) are byte-identical on both GPUs.
set(p4FramesOnly4080
  scene_port_fog_battle_nvidia64 scene_port_near_fog_nvidia64 widescreen_battle_16_9_nvidia64
  widescreen_field_16_9_nvidia64 widescreen_dialogue_16_9_nvidia64 scene_port_tv_entrance_nvidia64 scene_port_riverbank_vignette_nvidia64
  scene_port_rain_nvidia64 scene_port_arcana_rankup_sparkles_nvidia64 scene_port_shadow_haze_nvidia64 scene_port_field_nvidia64
  scene_port_field_ctxloss_nvidia64 scene_port_sky_black_tint_nvidia64 scene_port_save_butterfly_glow_nvidia64)
function(p4_gate_renderer name out)
  if(name IN_LIST p4FramesOnly4080)
    set(${out} "${p4Renderer4080}" PARENT_SCOPE)
  else()
    set(${out} "${p4QualifiedRenderers}" PARENT_SCOPE)
  endif()
endfunction()
if(P4_PORT64_LINK AND P4_PORT64_OBJS)
  # The NVIDIA port frames since the shaders truncate a colour as the GS does on a rounding GPU (docs/renderer_port.md 10.6a); the
  # *-nvidia-rtx4080 frames, one step dark wherever the GS writes a whole step, stay pinned.
  set(nvidiaFrame nvidia-rtx4080-trunc)

  # The renderer's reference gates on the 64-bit viewer (same scripts, limits and references as title_mad and field_mad): x86_64 measures the same
  # frames as i386 (title 1.14 %, field 1.775 %).
  if(TARGET p4pc_viewer64)
    add_test(NAME title_mad64 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/title_mad.sh" $<TARGET_FILE:p4pc_viewer64> "${CMAKE_BINARY_DIR}/64_title_mad.png")
    add_test(NAME field_mad64 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh" $<TARGET_FILE:p4pc_viewer64> "${CMAKE_BINARY_DIR}/64_field_mad.png" field:7:2 field 1.9 P4PC_DRAW_WINDOW=4)
    # the variants of the title and field gates: desktop GL 3.3 instead of ES, and a lost and recreated GL context (docs/renderer_port.md)
    add_test(NAME title_mad_gl3364 COMMAND "${CMAKE_COMMAND}" -E env P4PC_GL_API=gl sh "${CMAKE_CURRENT_SOURCE_DIR}/title_mad.sh" $<TARGET_FILE:p4pc_viewer64> "${CMAKE_BINARY_DIR}/64_title_mad_gl33.png")
    add_test(NAME title_mad_ctxloss64 COMMAND "${CMAKE_COMMAND}" -E env P4PC_TEST_CONTEXT_LOSS=200 sh "${CMAKE_CURRENT_SOURCE_DIR}/title_mad.sh" $<TARGET_FILE:p4pc_viewer64> "${CMAKE_BINARY_DIR}/64_title_mad_ctxloss.png")
    add_test(NAME field_mad_ctxloss64 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh" $<TARGET_FILE:p4pc_viewer64> "${CMAKE_BINARY_DIR}/64_field_mad_ctxloss.png" field:7:2 field 1.6 P4PC_DRAW_WINDOW=4 P4PC_TEST_CONTEXT_LOSS=300)
    set_tests_properties(title_mad_gl3364 title_mad_ctxloss64 PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;port64" TIMEOUT 300)
    set_tests_properties(field_mad_ctxloss64 PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;port64" TIMEOUT 600)
    set_tests_properties(title_mad64 PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;port64" TIMEOUT 300)
    set_tests_properties(field_mad64 PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;port64" TIMEOUT 600)
    # The ground shadow under the player (the field's shadow camera) is about 1/300 of the frame: field_mad64's whole-frame limit never saw it
    # missing. The same retail frame, judged on the box that holds the shadow (the feet of the player in the Dojima living room).
    add_test(NAME scene_retail_field_shadow64 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh" $<TARGET_FILE:p4pc_viewer64> "${CMAKE_BINARY_DIR}/64_field_shadow.png" field:7:2 field 1.9 P4PC_DRAW_WINDOW=4)
    set_tests_properties(scene_retail_field_shadow64 PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes64;port64" TIMEOUT 600
      ENVIRONMENT "P4PC_REGION_MAD=296,255,318,268,2.0")
    # The fog on the far wall of the same frame (the doorway): retail fogs mid-polygon as the GS interpolates its vertex fog in screen space; 0.79% now, 1.66% with
    # the fog taken per pixel from the depth.
    add_test(NAME scene_retail_field_fog64 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh" $<TARGET_FILE:p4pc_viewer64> "${CMAKE_BINARY_DIR}/64_field_fog.png" field:7:2 field 1.9 P4PC_DRAW_WINDOW=4)
    set_tests_properties(scene_retail_field_fog64 PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes64;port64" TIMEOUT 600
      ENVIRONMENT "P4PC_REGION_MAD=340,120,400,200,1.2")
    # The walls of the same frame carry the RpMatFX dual-texture pass (the shared wall-shadow texture over every wall, with the second UV set): without it
    # the wall band (x 100..380, y 60..250) is 1.82% from the retail frame on the RTX 4080, with it 1.04%.
    add_test(NAME scene_retail_field_wall64 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh" $<TARGET_FILE:p4pc_viewer64> "${CMAKE_BINARY_DIR}/64_field_wall.png" field:7:2 field 1.9 P4PC_DRAW_WINDOW=4)
    set_tests_properties(scene_retail_field_wall64 PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes64;port64" TIMEOUT 600
      ENVIRONMENT "P4PC_REGION_MAD=100,60,380,250,1.4")
    # The GS's fog stage and vertex colour are whole steps (p4gl_atomic.c): every lit 3D pixel of the retail frame was 2 to 3 of 255 too bright. The floor of
    # the same frame (x 200..400, y 300..400) was 0.94% from it on the RTX 4080 (0.71% on llvmpipe) and is 0.52% now (0.37%).
    add_test(NAME scene_retail_field_tone64 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh" $<TARGET_FILE:p4pc_viewer64> "${CMAKE_BINARY_DIR}/64_field_tone.png" field:7:2 field 1.9 P4PC_DRAW_WINDOW=4)
    set_tests_properties(scene_retail_field_tone64 PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes64;port64" TIMEOUT 600
      ENVIRONMENT "P4PC_REGION_MAD=200,300,400,400,0.65")
    # Viewer gates need explicit twins; the registration prelude clones only p4pc.
    add_test(NAME scene_resolution_title108064 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh" $<TARGET_FILE:p4pc_viewer64>
      "${CMAKE_BINARY_DIR}/64_resolution_title1080.png" title p4-resolution-title1080 0.5
      P4PC_RESOLUTION=1920x1080 P4PC_TITLE_FRAME=400 P4PC_DRAW_WINDOW=4)
    add_test(NAME scene_resolution_field136664 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh" $<TARGET_FILE:p4pc_viewer64>
      "${CMAKE_BINARY_DIR}/64_resolution_field1366.png" field:7:2 p4-resolution-field1366-sf-dual-ft 0.5
      P4PC_RESOLUTION=1366x768 P4PC_DRAW_WINDOW=4)
    include("${CMAKE_CURRENT_LIST_DIR}/private/scene-resolution-private.cmake" OPTIONAL)
    set_tests_properties(scene_resolution_title108064 scene_resolution_field136664
      PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;port64" TIMEOUT 600)
    add_test(NAME scene_resolution_title1366_cells64 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh" $<TARGET_FILE:p4pc_viewer64>
      "${CMAKE_BINARY_DIR}/64_resolution_title1366_cells.png" title p4-resolution-title1366-cells 0.5
      P4PC_RESOLUTION=1366x768 P4PC_TITLE_FRAME=400 P4PC_DRAW_WINDOW=4
      P4PC_WINDOW_W=1277 P4PC_WINDOW_H=954 P4PC_CAPTURE_WINDOW=1)
    add_test(NAME scene_resolution_title1277_cells64 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh" $<TARGET_FILE:p4pc_viewer64>
      "${CMAKE_BINARY_DIR}/64_resolution_title1277_cells.png" title p4-resolution-title1277-cells 0.5
      P4PC_RESOLUTION=1277x954 P4PC_TITLE_FRAME=400 P4PC_DRAW_WINDOW=4
      P4PC_WINDOW_W=1277 P4PC_WINDOW_H=954 P4PC_CAPTURE_WINDOW=1)
    set_tests_properties(scene_resolution_title1366_cells64 scene_resolution_title1277_cells64
      PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;port64" TIMEOUT 600 ENVIRONMENT "P4PC_TITLE_EDGES=1")
    p4_gate_renderer(widescreen_field_16_9_nvidia64 gateRenderer)
    add_test(NAME widescreen_field_16_9_nvidia64 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh"
      $<TARGET_FILE:p4pc_viewer64> "${CMAKE_BINARY_DIR}/64_widescreen_field_16_9_nvidia.png"
      field:7:2 port-wide-field-16-9-${nvidiaFrame}-sf-dual-ft 0.1 P4PC_ASPECT=16:9 P4PC_DRAW_WINDOW=4
      "P4PC_GATE_RENDERER=${gateRenderer}")
    set_tests_properties(widescreen_field_16_9_nvidia64 PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes64;widescreen;port64" TIMEOUT 600)
    foreach(wideRatio IN ITEMS 16-9 21-9)
      string(REPLACE "-" "_" wideName "${wideRatio}")
      if(wideRatio STREQUAL "21-9")
        set(wideMode auto)
        set(wideWidth 1680)
      else()
        set(wideMode "16:9")
        set(wideWidth 1280)
      endif()
      p4_gate_renderer(widescreen_title_cover_${wideName}_nvidia64 gateRenderer)
      add_test(NAME widescreen_title_cover_${wideName}_nvidia64 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh"
        $<TARGET_FILE:p4pc_viewer64> "${CMAKE_BINARY_DIR}/64_widescreen_title_cover_${wideName}_nvidia64.png"
        title port-wide-title-cover-${wideRatio}-${nvidiaFrame} 0.1
        P4PC_CONFIG=none P4PC_ASPECT=${wideMode} P4PC_WINDOW_W=${wideWidth} P4PC_WINDOW_H=720
        P4PC_RESOLUTION=scale:1 P4PC_PRESENT=blit P4PC_TITLE_FRAME=400 P4PC_VIRTUAL_CLOCK=1 P4PC_CAPTURE_WINDOW=1
        "P4PC_GATE_RENDERER=${gateRenderer}")
      set_tests_properties(widescreen_title_cover_${wideName}_nvidia64 PROPERTIES
        SKIP_RETURN_CODE 77 LABELS "gl;scenes64;widescreen;port64" TIMEOUT 600 ENVIRONMENT "P4PC_TITLE_EDGES=1")
    endforeach()
  endif()
  # Port frames are scoped to their qualified renderer, not compared across
  # software/hardware colour quantization with a looser limit.
  if(TARGET p4pc64)
    p4_gate_renderer(widescreen_battle_16_9_nvidia64 gateRenderer)
    add_test(NAME widescreen_battle_16_9_nvidia64 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/battle_mad.sh"
      $<TARGET_FILE:p4pc64> 532 port-wide-battle-16-9-${nvidiaFrame}-uv-sf-tv-tf-gw-pp2 0 0.1
      "cross@360:2/150,start@500:2/300" P4PC_ASPECT=16:9
      "P4PC_GATE_RENDERER=${gateRenderer}"
      P4PC_VIRTUAL_CLOCK=1 P4PC_CAPTURE_STATE=battle-menu,40,1,4000)
    set_tests_properties(widescreen_battle_16_9_nvidia64 PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes64;widescreen;port64" TIMEOUT 600)
    include("${CMAKE_CURRENT_LIST_DIR}/private/scene-dialogue-private.cmake" OPTIONAL)
    if(TEST widescreen_dialogue_16_9_nvidia64)
      # Conversation busts hang from the screen edge in the wide picture (-bu) and event cameras are framed as PCSX2's widescreen
      # patch frames them (-fv): the pinned 4080 witness moved twice (issue #12). The later entry overrides the reference the
      # private file names. -em: the RpMatFX environment-map pass draws the Velvet Room shelf glasses (issue #19).
      set_property(TEST widescreen_dialogue_16_9_nvidia64 APPEND PROPERTY ENVIRONMENT
        "P4PC_EVENT_REF=port-wide-dialogue-16-9-${nvidiaFrame}-pt-sf-ft-bu-fv-em")
    endif()
    foreach(wideRatio IN ITEMS 16-9 21-9)
      string(REPLACE "-" "_" wideName "${wideRatio}")
      string(REPLACE "-" ":" wideAspect "${wideRatio}")
      foreach(wideScene IN ITEMS allout shuffle)
        set(wideVariant full)
        # The DATE-aware reference excludes the unmasked battle-floor reflection.
        set(wideRef port-wide-shuffle-full-date-${wideRatio})
        set(wideRefTag -uv-sf-dual-ft)
        if(wideScene STREQUAL "allout")
          set(wideVariant masked)
          set(wideRef port-wide-allout-masked-${wideRatio})
          set(wideRefTag -uv-ft)
        endif()
        p4_gate_renderer(widescreen_${wideScene}_${wideVariant}_${wideName}_nvidia64 gateRenderer)
        if(wideScene STREQUAL "shuffle")
          # The Shuffle Time bars are open past the 4:3 canvas (issue #12): the pinned 4080 witness moved.
          string(APPEND wideRefTag -ob-ia)
        endif()
        add_test(NAME widescreen_${wideScene}_${wideVariant}_${wideName}_nvidia64 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/widescreen_saved_gate.sh"
          $<TARGET_FILE:p4pc64> ${wideScene} ${wideAspect} ${wideRef}-${nvidiaFrame}${wideRefTag})
        set_tests_properties(widescreen_${wideScene}_${wideVariant}_${wideName}_nvidia64 PROPERTIES
          SKIP_RETURN_CODE 77 LABELS "gl;scenes64;widescreen;port64" TIMEOUT 900
          ENVIRONMENT "P4PC_GATE_RENDERER=${gateRenderer}")
      endforeach()
      foreach(wideCutin IN ITEMS allout-intro cast-eyes)
        string(REPLACE "-" "_" wideCutinName "${wideCutin}")
        set(wideCutinRef port-wide-${wideCutin}-${wideRatio})
        set(wideCutinTag -uv-ft)
        if(wideCutin STREQUAL "cast-eyes")
          set(wideCutinRef port-wide-cast-eyes-date-${wideRatio})
          # -rl: the frame after the atomic cache rebuilds geometry an effect rewrites every frame (the cast-eyes light streaks)
          set(wideCutinTag -uv-ft-rl-pp2) # -pp2: the party portraits at Golden's size, low enough for the COMMAND spin circle
        endif()
        p4_gate_renderer(widescreen_${wideCutinName}_${wideName}_nvidia64 gateRenderer)
        add_test(NAME widescreen_${wideCutinName}_${wideName}_nvidia64 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/widescreen_saved_gate.sh"
          $<TARGET_FILE:p4pc64> ${wideCutin} ${wideAspect} ${wideCutinRef}-${nvidiaFrame}${wideCutinTag})
        set_tests_properties(widescreen_${wideCutinName}_${wideName}_nvidia64 PROPERTIES
          SKIP_RETURN_CODE 77 LABELS "gl;scenes64;widescreen;port64" TIMEOUT 900
          ENVIRONMENT "P4PC_GATE_RENDERER=${gateRenderer}")
      endforeach()
    endforeach()
    # Full-screen effects that one producer draws with ordinary 4:3 interface (issue #12): statistics on the retained
    # window capture's side margins, no reference image, so any renderer may judge them (widescreen_effect_gate.sh).
    foreach(wideEffect IN ITEMS forecast card-screen tv-tunnel battle-frame calendar)
      string(REPLACE "-" "_" wideEffectName "${wideEffect}")
      add_test(NAME widescreen_effect_${wideEffectName}_16_9_64 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/widescreen_effect_gate.sh"
        $<TARGET_FILE:p4pc64> ${wideEffect} 16:9)
      set_tests_properties(widescreen_effect_${wideEffectName}_16_9_64 PROPERTIES
        SKIP_RETURN_CODE 77 LABELS "gl;scenes64;widescreen;port64" TIMEOUT 900)
    endforeach()
    # The event-scene camera (video.cutscene_fov): the field of view an event camera gets in the wide picture, judged from the
    # run's own log (no picture compared): PCSX2's widescreen zoom at 16:9, the same width at 21:9 and 32:9, untouched for `wide`.
    foreach(sceneFov IN ITEMS 16:9 21:9 32:9 wide)
      string(REPLACE ":" "_" sceneFovName "${sceneFov}")
      add_test(NAME widescreen_scene_fov_${sceneFovName}_64 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/widescreen_scene_fov_gate.sh"
        $<TARGET_FILE:p4pc64> ${sceneFov})
      set_tests_properties(widescreen_scene_fov_${sceneFovName}_64 PROPERTIES
        SKIP_RETURN_CODE 77 LABELS "gl;scenes64;widescreen;port64" TIMEOUT 900)
    endforeach()
    # The battle TV frame is one frame, not stretched to the target: the same check at 21:9 (the frame stays centred there).
    add_test(NAME widescreen_effect_battle_frame_21_9_64 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/widescreen_effect_gate.sh"
      $<TARGET_FILE:p4pc64> battle-frame 21:9)
    set_tests_properties(widescreen_effect_battle_frame_21_9_64 PROPERTIES
      SKIP_RETURN_CODE 77 LABELS "gl;scenes64;widescreen;port64" TIMEOUT 900)
  endif()

  # The field rain's columns against the wide view (widescreen audit): guest RAM of the rainy 04/16 street, no picture judged (widescreen_rain_gate.sh).
  foreach(wideRain IN ITEMS 4:3 16:9 21:9)
    string(REPLACE ":" "_" wideRainName "${wideRain}")
    add_test(NAME widescreen_rain_${wideRainName}_64 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/widescreen_rain_gate.sh" $<TARGET_FILE:p4pc64> ${wideRain})
    set_tests_properties(widescreen_rain_${wideRainName}_64 PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes64;widescreen;port64" TIMEOUT 900)
  endforeach()

  # Historical retail frames retain their independent bounds. These tighter
  # port witnesses catch regressions hidden by animation/retail residuals,
  # including ATST NEVER + ZB_ONLY silently discarding the fog TV's depth mask.
  # Never compare hardware/software quantization by widening a shared limit.
  function(p4_port_frame_properties name timeout)
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/save/${name}")
    set(frameLabels "gl;scenes64;port64")
    if(timeout GREATER 1200)
      list(APPEND frameLabels slow)
    endif()
    set(frameRenderer "${portFrameRenderer}")
    if(name IN_LIST p4FramesOnly4080)
      set(frameRenderer "${p4Renderer4080}")
    endif()
    set_tests_properties(${name} PROPERTIES SKIP_RETURN_CODE 77
      LABELS "${frameLabels}" TIMEOUT ${timeout}
      ENVIRONMENT "P4PC_VIRTUAL_CLOCK=1;P4PC_ASPECT=4:3;P4PC_RESOLUTION=scale:1;P4PC_GATE_RENDERER=${frameRenderer};P4PC_SAVE_DIR=${CMAKE_BINARY_DIR}/save/${name};${ARGN}")
  endfunction()

  include("${CMAKE_CURRENT_LIST_DIR}/private/scene-event-definition-private.cmake" OPTIONAL)

  # These frames contain materials the game animates through RpMatFX UV transforms; their references were captured
  # after the renderer applied those transforms, under a new name (the earlier ones show the frozen texture).
  function(p4_port_viewer_frame name mode reference)
    set(frameTest scene_port_${name}_${portFrameBackend}64)
    set(refSuffix "")
    if(reference STREQUAL "sky-black-tint")
      set(refSuffix -uv-sf-dual-ft)
    elseif(reference STREQUAL "save-butterfly-glow")
      # The location-name banner text is clipped by the Z-only mask quads (no longer drawn past the banner box); -zm.
      set(refSuffix -uv-sf-dual-ft-zm-ia)
    elseif(reference STREQUAL "field")
      set(refSuffix -sf-dual-ft)
    endif()
    add_test(NAME ${frameTest} COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh"
      $<TARGET_FILE:p4pc_viewer64> "${CMAKE_BINARY_DIR}/${frameTest}.png"
      ${mode} port-scene-${reference}-${portFrameRef}${refSuffix} 0.05 ${ARGN})
    p4_port_frame_properties(${frameTest} 600)
  endfunction()

  # The NVIDIA tests cover the retired llvmpipe-qualified port-frame scenes.
  set(portFrameBackend nvidia)
  set(portFrameRenderer "${p4QualifiedRenderers}")
  set(portFrameRef ${nvidiaFrame})
  if(TARGET p4pc64)
    set(frameTest scene_port_fog_battle_${portFrameBackend}64)
    add_test(NAME ${frameTest} COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/battle_mad.sh"
      $<TARGET_FILE:p4pc64> 532 port-scene-fog-battle-${portFrameRef}-uv-sf 1700 0.05
      "cross@360:2/150,start@500:2/300")
    p4_port_frame_properties(${frameTest} 300)
    set(frameTest scene_port_tv_entrance_${portFrameBackend}64)
    add_test(NAME ${frameTest} COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/systems_gate.sh"
      $<TARGET_FILE:p4pc64> entrance 0.05 port-scene-tv-entrance-${portFrameRef}-uv-sf-ft-ia-fr)
    p4_port_frame_properties(${frameTest} 1200)
    include("${CMAKE_CURRENT_LIST_DIR}/private/scene-event-calls-private.cmake" OPTIONAL)
  endif()
  if(TARGET p4pc_viewer64)
    p4_port_viewer_frame(field field:7:2 field P4PC_DRAW_WINDOW=4)
    p4_port_viewer_frame(field_ctxloss field:7:2 field P4PC_DRAW_WINDOW=4 P4PC_TEST_CONTEXT_LOSS=300)
    include("${CMAKE_CURRENT_LIST_DIR}/private/scene-viewer-private.cmake" OPTIONAL)
  endif()

  # ovdiff (retail interpreter against the native, docs/override_diff.md) on the 64-bit objects: the same verdicts as i386 are the M4 criterion.
  # Not on macOS: it is a Linux harness (personality(), /proc, the ucontext register file, GNU ld's --wrap), which macOS has none of.
  if(NOT P4_APPLE)
    add_executable(ovdiff64 "${CMAKE_SOURCE_DIR}/tools/mipsdiff/ovdiff.c" "${CMAKE_SOURCE_DIR}/tools/mipsdiff/r5900.c" "${P4_TABLES64}" ${P4_OBJS64})
    target_include_directories(ovdiff64 PRIVATE "${CMAKE_SOURCE_DIR}/include" "${CMAKE_SOURCE_DIR}/tools/mipsdiff")
    target_compile_options(ovdiff64 PRIVATE ${P4_X64_FLAGS} -fno-builtin -Wno-unused)
    target_compile_definitions(ovdiff64 PRIVATE ${P4_PORT_DEFINES})
    target_link_options(ovdiff64 PRIVATE ${P4_X64_LINK_FLAGS} LINKER:--wrap=func_0043f810 LINKER:--wrap=func_0043f9c8)
    target_link_libraries(ovdiff64 m ${P4_SDL3_LIB64} ${P4_FFMPEG_LIBS64})
    add_dependencies(ovdiff64 p4decomp64)
    add_test(NAME ovdiff_subset64 COMMAND ovdiff64 -n 40 env "@${CMAKE_SOURCE_DIR}/tests/ovdiff_subset.txt")
    set_tests_properties(ovdiff_subset64 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 900 WORKING_DIRECTORY "${CMAKE_BINARY_DIR}" LABELS port64
      ENVIRONMENT "P4_MIPSDIFF_DIR=${CMAKE_SOURCE_DIR}/tools/mipsdiff")
  endif()
  # ---- The host tests that are not the game: a 64-bit twin of every one of them.
  # A host test is an executable built from port sources (and, for some, the rewritten mirror), run by one test or several (arguments, environment). Its twin
  # is the same sources compiled for the selected ABI, with the same arguments,
  # environment and limits. Guest-addressed storage belongs to the guest block.
  # Generated tables and mirror objects use the selected ABI; other object
  # libraries are rebuilt with their original compiler launcher.
  # This Linux x64-only witness includes guest.c to reach its private cursor.
  # The 64 suffix keeps the host-twin factory from adding guest.c a second time
  # or copying Linux link flags into a Windows twin.
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT CMAKE_CROSSCOMPILING)
    add_executable(guest_fn_handle_bounds_test64 guest_fn_handle_bounds_test.c)
    target_include_directories(guest_fn_handle_bounds_test64 PRIVATE "${CMAKE_SOURCE_DIR}/include")
    target_compile_options(guest_fn_handle_bounds_test64 PRIVATE ${P4_X64_FLAGS} -ffunction-sections -fdata-sections)
    target_link_options(guest_fn_handle_bounds_test64 PRIVATE ${P4_X64_LINK_FLAGS} -Wl,--gc-sections)
    add_test(NAME guest_fn_handle_bounds64 COMMAND guest_fn_handle_bounds_test64)
    set_tests_properties(guest_fn_handle_bounds64 PROPERTIES LABELS "port64")
    set_property(GLOBAL APPEND PROPERTY P4_HOST64_EXES guest_fn_handle_bounds_test64)
  endif()
  # A narrow-only launcher must never be cloned into a 64-bit caller witness.
  foreach(printf_suffix IN ITEMS 64 64w)
    if(printf_suffix STREQUAL "64w")
      if(NOT TARGET p4decomp64w)
        continue()
      endif()
      set(printf_flags ${P4W_FLAGS})
    else()
      set(printf_flags ${P4_X64_FLAGS})
    endif()
    set(printf_source "${CMAKE_CURRENT_SOURCE_DIR}/data/ee_printf_abi_calls.c")
    set(printf_generated "${CMAKE_CURRENT_BINARY_DIR}/ee_printf_abi_calls${printf_suffix}.i")
    add_custom_command(OUTPUT "${printf_generated}"
      COMMAND "${P4_PYTHON}" "${CMAKE_SOURCE_DIR}/tools/port64/printf_rewrite.py"
        --full --clang "${CMAKE_C_COMPILER}" --root "${CMAKE_CURRENT_SOURCE_DIR}/data"
        --out "${printf_generated}" "${printf_source}" -- ${printf_flags}
      DEPENDS "${printf_source}" "${CMAKE_SOURCE_DIR}/tools/port64/printf_rewrite.py"
        "${CMAKE_SOURCE_DIR}/tools/port64/gptr_rewrite.py"
      VERBATIM COMMAND_EXPAND_LISTS)
    set_source_files_properties("${printf_generated}" PROPERTIES GENERATED TRUE LANGUAGE C)
    add_library(printf_abi_calls${printf_suffix} OBJECT "${printf_generated}")
    target_compile_options(printf_abi_calls${printf_suffix} PRIVATE ${printf_flags})
  endforeach()

  function(p4_host64_exe exe suffix)
    if(suffix STREQUAL "64w")
      set(flags ${P4W_FLAGS})
      set(linkflags ${P4W_LINK_FLAGS} -Wl,--stack=8388608)
      set(tables "${P4W_TABLES}")
      set(objects ${P4W_OBJS})
      set(decomp p4decomp64w)
      set(os_src "${CMAKE_SOURCE_DIR}/src/platform/os/os_win32.c")
      set(sdl "${P4W_SDL3}")
      set(avcodec "${P4W_AVCODEC}")
      set(avutil "${P4W_AVUTIL}")
      set(swscale "${P4W_SWSCALE}")
      set(exes_property P4_HOST64W_EXES)
    else()
      set(flags ${P4_X64_FLAGS})
      set(linkflags ${P4_X64_LINK_FLAGS})
      set(tables "${P4_TABLES64}")
      set(objects ${P4_OBJS64})
      set(decomp p4decomp64)
      set(os_src "${P4_OS_SRC}")
      set(sdl "${P4_SDL3_LIB64}")
      set(avcodec "${P4_AVCODEC_LIB64}")
      set(avutil "${P4_AVUTIL_LIB64}")
      set(swscale "${P4_SWSCALE_LIB64}")
      set(exes_property P4_HOST64_EXES)
    endif()
    if(TARGET ${exe}${suffix})
      set_property(GLOBAL APPEND PROPERTY ${exes_property} ${exe}${suffix})
      return()
    endif()
    get_target_property(srcs ${exe} SOURCES)
    get_target_property(incs ${exe} INCLUDE_DIRECTORIES)
    get_target_property(defs ${exe} COMPILE_DEFINITIONS)
    get_target_property(opts ${exe} COMPILE_OPTIONS)
    get_target_property(linkopts ${exe} LINK_OPTIONS)
    get_target_property(libs ${exe} LINK_LIBRARIES)
    get_target_property(no_guest_injection ${exe} P4PC_HEADLESS_NO_GUEST_INJECTION)
    get_target_property(self_contained ${exe} P4_HOST64_SELF_CONTAINED)
    if(P4_APPLE AND linkopts)
      # ld64's spelling of section garbage collection (GNU ld's --wrap has none: p4_host64_tests does not clone those tests on macOS)
      list(TRANSFORM linkopts REPLACE "^(LINKER:|-Wl,)--gc-sections$" "-Wl,-dead_strip")
    endif()
    set(mirror FALSE)
    set(src64)
    foreach(s IN LISTS srcs)
      if(s MATCHES "p4pc_tables" OR s MATCHES "TARGET_OBJECTS:p4(decomp|port|portee)>")
        set(mirror TRUE)
      elseif(s MATCHES "^[$]<TARGET_OBJECTS:([^>]+)>$")
        set(obj "${CMAKE_MATCH_1}")
        if(NOT TARGET ${obj}${suffix})
          get_target_property(msrcs ${obj} SOURCES)
          get_target_property(mincs ${obj} INCLUDE_DIRECTORIES)
          get_target_property(mdefs ${obj} COMPILE_DEFINITIONS)
          get_target_property(mopts ${obj} COMPILE_OPTIONS)
          get_target_property(launcher ${obj} C_COMPILER_LAUNCHER)
          get_target_property(mdir ${obj} SOURCE_DIR)
          set(object_srcs)
          foreach(ms IN LISTS msrcs)
            if(NOT IS_ABSOLUTE "${ms}")
              set(ms "${mdir}/${ms}")
            endif()
            if(suffix STREQUAL "64w")
              string(REGEX REPLACE "os/os_posix\\.c$" "os/os_win32.c" ms "${ms}")
            endif()
            list(APPEND object_srcs "${ms}")
          endforeach()
          add_library(${obj}${suffix} OBJECT ${object_srcs})
          if(mopts)
            target_compile_options(${obj}${suffix} PRIVATE ${mopts})
          endif()
          target_compile_options(${obj}${suffix} PRIVATE ${flags})
          target_compile_definitions(${obj}${suffix} PRIVATE ${P4_PORT_DEFINES})
          if(mdefs)
            target_compile_definitions(${obj}${suffix} PRIVATE ${mdefs})
          endif()
          if(mincs)
            if(suffix STREQUAL "64w")
              list(FILTER mincs EXCLUDE REGEX "^/usr/")
            endif()
            target_include_directories(${obj}${suffix} PRIVATE ${mincs})
          endif()
          if(suffix STREQUAL "64w")
            target_include_directories(${obj}${suffix} SYSTEM PRIVATE "${P4_WIN64_PREFIX}/include")
          endif()
          if(launcher)
            set_target_properties(${obj}${suffix} PROPERTIES C_COMPILER_LAUNCHER "${launcher}")
          endif()
        endif()
        list(APPEND src64 $<TARGET_OBJECTS:${obj}${suffix}>)
      elseif(s MATCHES "TARGET_OBJECTS")
        message(FATAL_ERROR "tests: ${exe} has an unrecognised object source ${s}")
      else()
        if(NOT IS_ABSOLUTE "${s}")
          get_target_property(sdir ${exe} SOURCE_DIR)
          set(s "${sdir}/${s}")
        endif()
        if(suffix STREQUAL "64w")
          string(REGEX REPLACE "os/os_posix\\.c$" "os/os_win32.c" s "${s}")
        endif()
        list(APPEND src64 "${s}")
      endif()
    endforeach()
    # Boundary fixtures own their guest predicates and need no VM/OS injection.
    if(NOT mirror AND NOT no_guest_injection AND NOT self_contained)
      foreach(extra "${CMAKE_SOURCE_DIR}/src/platform/guest.c" "${os_src}")
        if(NOT extra IN_LIST src64)
          list(APPEND src64 "${extra}")
        endif()
      endforeach()
    endif()
    if(mirror)
      add_executable(${exe}${suffix} ${src64} "${tables}" ${objects})
      target_compile_options(${exe}${suffix} PRIVATE -fno-builtin)
      add_dependencies(${exe}${suffix} ${decomp})
    else()
      add_executable(${exe}${suffix} ${src64})
    endif()
    if(opts)
      target_compile_options(${exe}${suffix} PRIVATE ${opts})
    endif()
    target_compile_options(${exe}${suffix} PRIVATE ${flags}
      -Werror=pointer-to-int-cast -Werror=int-to-pointer-cast -Werror=int-conversion
      -Werror=void-pointer-to-int-cast -Werror=int-to-void-pointer-cast)
    if(incs)
      if(suffix STREQUAL "64w")
        list(FILTER incs EXCLUDE REGEX "^/usr/")
      endif()
      target_include_directories(${exe}${suffix} PRIVATE ${incs})
    endif()
    target_compile_definitions(${exe}${suffix} PRIVATE ${P4_PORT_DEFINES})
    if(defs)
      target_compile_definitions(${exe}${suffix} PRIVATE ${defs})
    endif()
    target_link_options(${exe}${suffix} PRIVATE ${linkflags})
    if(linkopts)
      target_link_options(${exe}${suffix} PRIVATE ${linkopts})
    endif()
    set(libs64 m)
    foreach(l IN LISTS libs)
      if(l STREQUAL "${P4_SDL3_LIB}")
        list(APPEND libs64 ${sdl})
      elseif(l STREQUAL "${P4_AVCODEC_LIB}")
        list(APPEND libs64 ${avcodec})
      elseif(l STREQUAL "${P4_SWSCALE_LIB}")
        list(APPEND libs64 ${swscale})
      elseif(l STREQUAL "${P4_AVUTIL_LIB}")
        list(APPEND libs64 ${avutil})
      elseif(suffix STREQUAL "64w" AND l MATCHES "^(pthread|dl|rt)$")
        # Win32 code uses kernel32 and winpthread, not the POSIX import libraries.
      elseif(NOT l STREQUAL "m" AND NOT l MATCHES "NOTFOUND")
        list(APPEND libs64 ${l})
      endif()
    endforeach()
    if(mirror)
      list(APPEND libs64 ${sdl} ${avcodec} ${swscale} ${avutil})
    endif()
    list(REMOVE_DUPLICATES libs64)
    target_link_libraries(${exe}${suffix} ${libs64})
    if(suffix STREQUAL "64w")
      target_include_directories(${exe}${suffix} SYSTEM PRIVATE "${P4_WIN64_PREFIX}/include")
      target_link_libraries(${exe}${suffix} -Wl,-Bstatic winpthread -Wl,-Bdynamic kernel32)
      if(NOT no_guest_injection)
        target_link_libraries(${exe}${suffix} user32)
      else()
        set(import_guard "${CMAKE_SOURCE_DIR}/cmake/check-headless-imports.cmake")
        add_custom_command(TARGET ${exe}${suffix} POST_BUILD
          COMMAND "${CMAKE_COMMAND}" "-DOBJDUMP=${P4W_OBJDUMP}" "-DNM=${P4W_NM}"
            "-DBINARY=$<TARGET_FILE:${exe}${suffix}>" -P "${import_guard}"
          VERBATIM COMMENT "Checking headless Windows audio imports")
        set_property(TARGET ${exe}${suffix} APPEND PROPERTY LINK_DEPENDS "${import_guard}")
      endif()
      set_target_properties(${exe}${suffix} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${P4W_OUT}" SUFFIX ".exe")
      add_dependencies(${exe}${suffix} p4pc64w_dlls)
    endif()
    set_property(GLOBAL APPEND PROPERTY ${exes_property} ${exe}${suffix})
  endfunction()

  # The retail override tests: the override sources are compiled by the test as they are, against stubs and against memory (symbols or absolute symbols at the retail
  # globals) the test defines. On a 64-bit host the shipped override is rewritten (unit64.py build --src: guest-memory globals, 32-bit guest pointers, the register ABI),
  # so the twin rewrites the same source and links the object with the same test, whose guest-reachable data sits in guest memory (tests/guest_test.h).
  #   p4_ovr_test64(<exe> <test source> OVERRIDES <addr>... [FLAGS <flag>...] [SOURCES <source>...])    builds <exe>64 and <exe>64w
  function(p4_ovr_test64 exe testsrc)
    cmake_parse_arguments(O "" "" "OVERRIDES;FLAGS;SOURCES" ${ARGN})
    if(NOT TARGET ${exe})
      return()
    endif()
    set(flagargs --cflag=-include "--cflag=${CMAKE_CURRENT_SOURCE_DIR}/override_test_types.h")
    foreach(f IN LISTS O_FLAGS)
      list(APPEND flagargs "--cflag=${f}")
    endforeach()
    foreach(suffix IN ITEMS 64 64w)
      if(suffix STREQUAL "64w")
        if(NOT TARGET p4pc64w)
          continue()
        endif()
        set(flags ${P4W_FLAGS})
        set(linkflags ${P4W_LINK_FLAGS})
        set(targetflags --target=${P4W_TRIPLE} -m64)
        set(opt "${P4_PORT64W_OPT}")
        set(launcher ${P4_PORT64W_LAUNCHER})
        set(exes_property P4_HOST64W_EXES)
        set(guestsrcs ${P4_GUEST_TEST_SRC})
        list(TRANSFORM guestsrcs REPLACE "os/os_posix\\.c$" "os/os_win32.c")
      else()
        set(flags ${P4_X64_FLAGS})
        set(linkflags ${P4_X64_LINK_FLAGS})
        set(targetflags ${P4_X64_TARGET_FLAGS})
        set(opt "${P4_PORT64_OPT}")
        set(launcher ${P4_PORT64_LAUNCHER})
        set(exes_property P4_HOST64_EXES)
        set(guestsrcs ${P4_GUEST_TEST_SRC})
      endif()
      string(JOIN " " target_string ${targetflags})
      # The Android build's rewriter environment (080-port64-profile.cmake): position independent objects and the i686 layout oracle of the NDK.
      set(extra_env)
      if(P4_ANDROID64 AND suffix STREQUAL "64")
        set(extra_env P4_PORT64_PIC=1 "P4_PORT32_TARGET=--target=${P4_X32_TRIPLE}")
      endif()
      set(objs)
      foreach(addr IN LISTS O_OVERRIDES)
        set(o "${CMAKE_CURRENT_BINARY_DIR}/ovr${suffix}/${exe}/${addr}.o")
        add_custom_command(OUTPUT "${o}"
          COMMAND "${CMAKE_COMMAND}" -E env "P4_PORT64_TARGET=${target_string}" ${extra_env}
                  "${P4_PYTHON}" -W ignore "${CMAKE_SOURCE_DIR}/tools/port64/unit64.py" build
                  --gen "${P4_GEN}" --root "${CMAKE_SOURCE_DIR}" --decomp "${P4_DECOMP}" --src "${CMAKE_SOURCE_DIR}/overrides/${addr}.c"
                  --out "${o}" --clang "${CMAKE_C_COMPILER}" --opt "${opt}" --check ${launcher} ${flagargs}
          DEPFILE "${o}.d"
          DEPENDS "${CMAKE_SOURCE_DIR}/overrides/${addr}.c" "${CMAKE_CURRENT_SOURCE_DIR}/override_test_types.h"
                  ${P4_PORT64_TOOLS} JOB_POOL port64 VERBATIM)
        list(APPEND objs "${o}")
      endforeach()
      set(srcs "${CMAKE_CURRENT_SOURCE_DIR}/${testsrc}" ${O_SOURCES})
      if(P4_EE_FLOAT AND launcher)
        list(APPEND srcs "${CMAKE_SOURCE_DIR}/src/platform/ee_float.c")
      endif()
      add_executable(${exe}${suffix} ${srcs} ${objs} ${guestsrcs})
      target_compile_options(${exe}${suffix} PRIVATE ${flags}
        -Werror=pointer-to-int-cast -Werror=int-to-pointer-cast -Werror=int-conversion
        -Werror=void-pointer-to-int-cast -Werror=int-to-void-pointer-cast)
      target_compile_definitions(${exe}${suffix} PRIVATE ${P4_PORT_DEFINES})
      target_include_directories(${exe}${suffix} PRIVATE "${CMAKE_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}")
      target_link_options(${exe}${suffix} PRIVATE ${linkflags})
      target_link_libraries(${exe}${suffix} m)
      if(suffix STREQUAL "64w")
        target_link_libraries(${exe}${suffix} kernel32 user32)
        set_target_properties(${exe}${suffix} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${P4W_OUT}" SUFFIX ".exe")
        add_dependencies(${exe}${suffix} p4pc64w_dlls)
      endif()
      set_property(GLOBAL APPEND PROPERTY ${exes_property} ${exe}${suffix})
    endforeach()
  endfunction()
  p4_ovr_test64(qsort_test qsort_test.c OVERRIDES 00440bb8
    SOURCES "${CMAKE_SOURCE_DIR}/src/platform/ee_bytes.c")
  p4_ovr_test64(spline_test spline_test.c OVERRIDES 003b9a40)
  # Fusion Forecast text tags: <R1>/<P2>/<R2> each read their own replacement (overrides/002b32d0.c).
  p4_ovr_test64(fcl_expand_tags_test fcl_expand_tags_test.c OVERRIDES 002b32d0)
  p4_ovr_test64(lockstep_restore_witness_test lockstep_restore_witness_test.c OVERRIDES 0010e710
    FLAGS -include "${CMAKE_CURRENT_SOURCE_DIR}/lockstep_restore_witness_prelude.h"
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/lockstep_align_guest_header_test.c"
      "${CMAKE_SOURCE_DIR}/src/platform/ee_bytes.c")
  p4_ovr_test64(bmp_test bmp_test.c OVERRIDES 003d8c00)
  p4_ovr_test64(promoted_leaf_test promoted_leaf_test.c OVERRIDES 001f5680 00396e80 003cc250 003d5710 003b5fb0 003b6390 003b6420 003b64c0
    003b4230 003b65d0 003b6540 003d0790 003cbf30 003ce840 0039a910 003a2770 003a5180
    003b4ab0 003b4c10 003b4ff0 003b5650 003b5ac0 003b5bf0 003b6020 003b61e0)
  p4_ovr_test64(palquant_test palquant_test.c OVERRIDES 003f07d0 003f0610 003eff30 003f0110 003f0510 003f0c10 003f0de0
    003f02d0 003f03f0 003f1030 003f1240 003f13b0 003f1520 003f1600 003f1700 003f17e0 003f1ce0
    FLAGS -I "${CMAKE_SOURCE_DIR}/decomp/include" -I "${CMAKE_CURRENT_SOURCE_DIR}" -include "${CMAKE_CURRENT_SOURCE_DIR}/palquant_prelude.h")
  p4_ovr_test64(rtanim_test rtanim_test.c OVERRIDES 00415ad0 004165a0 00415bc0 00417310 00416e10 003d5840 003d59d0 003d5bc0 003dcc70
    SOURCES "${CMAKE_SOURCE_DIR}/src/platform/rw_rtanim_record.c"
      "${CMAKE_SOURCE_DIR}/src/platform/ee_bytes.c"
      "${CMAKE_SOURCE_DIR}/src/platform/ee_libm.c" "${CMAKE_SOURCE_DIR}/src/platform/ee_float.c")
  p4_ovr_test64(matrix_override_test matrix_override_test.c OVERRIDES 003df9f0 003e0e20 003e0680
    FLAGS -include "${CMAKE_CURRENT_SOURCE_DIR}/matrix_override_prelude.h")
  p4_ovr_test64(rxheap_test rxheap_test.c OVERRIDES 00415070 00414ef0 00414930 00414820 00414e10 00414a30 00414b50 00414c10
    SOURCES "${CMAKE_SOURCE_DIR}/src/platform/rx_heap_realloc.c")

  set(P4_HOST64_SKIP "")
  if(P4_PORT64_ARCH STREQUAL "aarch64" OR P4_ANDROID_ARM64)
    list(APPEND P4_HOST64_SKIP fpu_state)       # (checks the x86 MXCSR/x87 state restore of state_dump.c: SSE intrinsics)
  endif()
  # Called after every reference fixture and final source-test policy exists,
  # including late tool and lockstep tests. Both architectures use the same cases.
  function(p4_host64_tests suffix)
    set(skip ${P4_HOST64_SKIP})
    if(suffix STREQUAL "64w")
      list(REMOVE_ITEM skip fpu_state)
    endif()
    get_property(P4_CMD_TESTS GLOBAL PROPERTY P4_CMD_TESTS)
    foreach(tn IN LISTS P4_CMD_TESTS)
      if(tn IN_LIST skip OR tn MATCHES "64(w)?$" OR tn MATCHES "^port64_")
        continue()
      endif()
      get_property(cmd GLOBAL PROPERTY P4_CMD_${tn})
      set(exe)
      foreach(w IN LISTS cmd)
        if(TARGET "${w}")
          set(exe "${w}")
          break()
        elseif(w MATCHES "^[$]<TARGET_FILE:([A-Za-z0-9_]+)>$")
          set(exe "${CMAKE_MATCH_1}")
          break()
        endif()
      endforeach()
      if(NOT exe OR exe MATCHES "64(w)?$" OR exe STREQUAL "p4pc" OR exe STREQUAL "p4pc_viewer")
        continue()
      endif()
      # ovdiff has no Win32 variant: its interpreter harness is POSIX-only.
      if(suffix STREQUAL "64w" AND exe STREQUAL "ovdiff")
        continue()
      endif()
      # macOS: ld64 has no --wrap. The tests that intercept calls with it (ovdiff, the CRI file-system and SFD callback adapters) check
      # port code that is the same on every target; Linux and Windows run them.
      if(P4_APPLE)
        get_target_property(exe_linkopts ${exe} LINK_OPTIONS)
        if(exe_linkopts MATCHES "--wrap=")
          continue()
        endif()
      endif()
      get_target_property(etype ${exe} TYPE)
      if(NOT etype STREQUAL "EXECUTABLE")
        continue()
      endif()
      p4_host64_exe(${exe} ${suffix})
      if(TEST ${tn}${suffix})
        continue()
      endif()
      if(suffix STREQUAL "64w" AND NOT P4_WINE64)
        continue()
      endif()
      set(cmd64)
      if(suffix STREQUAL "64w")
        list(APPEND cmd64 "${CMAKE_COMMAND}" -E env WINEDEBUG=-all
          "WINEPREFIX=${CMAKE_CURRENT_BINARY_DIR}/wine64prefix")
      endif()
      foreach(w IN LISTS cmd)
        if(w STREQUAL "${exe}" OR w STREQUAL "$<TARGET_FILE:${exe}>")
          if(suffix STREQUAL "64w")
            list(APPEND cmd64 "${P4_WINE64}" "$<TARGET_FILE:${exe}${suffix}>")
          elseif(w STREQUAL "${exe}")
            list(APPEND cmd64 ${exe}${suffix})
          else()
            list(APPEND cmd64 "$<TARGET_FILE:${exe}${suffix}>")
          endif()
        elseif(w MATCHES "^[$]<TARGET_FILE:([A-Za-z0-9_]+)>$")
          set(other "${CMAKE_MATCH_1}")
          if(TARGET "${other}")
            get_target_property(other_type "${other}" TYPE)
          else()
            set(other_type "")
          endif()
          if(other_type STREQUAL "EXECUTABLE")
            p4_host64_exe(${other} ${suffix})
            add_dependencies(${exe}${suffix} ${other}${suffix})
            if(suffix STREQUAL "64w")
              list(APPEND cmd64 "${P4_WINE64}" "$<TARGET_FILE:${other}${suffix}>")
            else()
              list(APPEND cmd64 "$<TARGET_FILE:${other}${suffix}>")
            endif()
          else()
            list(APPEND cmd64 "${w}")
          endif()
        elseif(w MATCHES "^${CMAKE_BINARY_DIR}/${suffix}_")
          list(APPEND cmd64 "${w}")
        elseif(w MATCHES "^${CMAKE_BINARY_DIR}/([^/]+)$")
          list(APPEND cmd64 "${CMAKE_BINARY_DIR}/${suffix}_${CMAKE_MATCH_1}")
        else()
          list(APPEND cmd64 "${w}")
        endif()
      endforeach()
      add_test(NAME ${tn}${suffix} COMMAND ${cmd64})
      if(suffix STREQUAL "64w")
        set(lab port64win)
        set_tests_properties(${tn}${suffix} PROPERTIES FIXTURES_REQUIRED wine64_ready)
      else()
        set(lab port64)
      endif()
      get_test_property(${tn} LABELS olab)
      if(olab MATCHES "(^|;)gl(;|$)")
        list(APPEND lab gl)
      endif()
      if(olab MATCHES "(^|;)slow(;|$)" OR tn MATCHES "^(ovdiff_dblcores|movie_task_opening|movie_task_p4ct001)$")
        list(APPEND lab slow)
      endif()
      set(work "${CMAKE_CURRENT_BINARY_DIR}/host${suffix}/${tn}")
      file(MAKE_DIRECTORY "${work}")
      set_tests_properties(${tn}${suffix} PROPERTIES LABELS "${lab}" WORKING_DIRECTORY "${work}")
      foreach(prop SKIP_RETURN_CODE TIMEOUT WORKING_DIRECTORY RUN_SERIAL RESOURCE_LOCK)
        get_test_property(${tn} ${prop} pv)
        if(pv)
          set_tests_properties(${tn}${suffix} PROPERTIES ${prop} "${pv}")
        endif()
      endforeach()
      if(suffix STREQUAL "64w")
        p4_wine_scale_timeouts(${tn}${suffix})
      endif()
      get_test_property(${tn} ENVIRONMENT oenv)
      set(env64)
      if(oenv)
        foreach(e IN LISTS oenv)
          if(NOT e MATCHES "^P4PC_SAVE_DIR=")
            list(APPEND env64 "${e}")
          endif()
        endforeach()
      endif()
      file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/save/${tn}${suffix}")
      list(APPEND env64 "P4PC_SAVE_DIR=${CMAKE_BINARY_DIR}/save/${tn}${suffix}")
      set_tests_properties(${tn}${suffix} PROPERTIES ENVIRONMENT "${env64}")
    endforeach()
  endfunction()

endif()

