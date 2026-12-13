# Renderer regression gate: p4pc_viewer title (frame 400, the settled title screen) against the PCSX2 frame, mean
# absolute difference over RGB, failing above 2.0% (the frame measures 1.27%). The reference is a raw RGB file in
# refs/ beside the retail image (tools/png_to_rgb.py), never committed; skipped (exit 77) without P4PC_ISO,
# P4PC_ELF or the reference.
add_test(NAME title_mad COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/title_mad.sh" $<TARGET_FILE:p4pc_viewer> "${CMAKE_BINARY_DIR}/title_mad.png")
set_tests_properties(title_mad PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 300)
# Five fresh title->LOAD GAME boots; require the restored field/date.
add_test(NAME title_load COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/title_load_gate.sh" $<TARGET_FILE:p4pc>)
set_tests_properties(title_load PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 900)
# The title gate on desktop OpenGL 3.3 core, so that path keeps its gate when the default is the ES one.
add_test(NAME title_mad_gl33 COMMAND "${CMAKE_COMMAND}" -E env P4PC_GL_API=gl sh "${CMAKE_CURRENT_SOURCE_DIR}/title_mad.sh" $<TARGET_FILE:p4pc_viewer> "${CMAKE_BINARY_DIR}/title_mad_gl33.png")
set_tests_properties(title_mad_gl33 PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 300)
# Context loss: the GL context is replaced mid-run (P4PC_TEST_CONTEXT_LOSS=N, src/render/p4gl_context.c context_recover: what Android does when the
# system takes the GPU away) and the frame must still match its reference: every texture uploaded again from its raster's shadow, the programs, buffers
# and framebuffers rebuilt, the state caches reset. The title is 2D (im2d, sprites); the field adds models (atomic cache), im3d and render targets.
add_test(NAME title_mad_ctxloss COMMAND "${CMAKE_COMMAND}" -E env P4PC_TEST_CONTEXT_LOSS=200 sh "${CMAKE_CURRENT_SOURCE_DIR}/title_mad.sh" $<TARGET_FILE:p4pc_viewer> "${CMAKE_BINARY_DIR}/title_mad_ctxloss.png")
set_tests_properties(title_mad_ctxloss PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 300)
add_test(NAME field_mad_ctxloss COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh" $<TARGET_FILE:p4pc_viewer> "${CMAKE_BINARY_DIR}/field_mad_ctxloss.png" field:7:2 field 1.6 P4PC_DRAW_WINDOW=4 P4PC_TEST_CONTEXT_LOSS=300)
set_tests_properties(field_mad_ctxloss PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 600)

# The Dojima living room through the game's own field task (p4pc_viewer field:7:2, 600 frames) against the PCSX2 frame
# field.png, failing above 1.6% (the frame measures 1.49% on llvmpipe, 1.50% on NVIDIA and the Android emulator). Reference refs/field.rgb, as for title_mad (tests/scene_mad.sh).
add_test(NAME field_mad COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh" $<TARGET_FILE:p4pc_viewer> "${CMAKE_BINARY_DIR}/field_mad.png" field:7:2 field 1.6 P4PC_DRAW_WINDOW=4)
set_tests_properties(field_mad PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 600)
# The battle boot gate retains its established intro-state/nonblank witness.
# Skipped (exit 77) without P4PC_ISO and P4PC_ELF.
add_test(NAME battle_menu COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/battle_gate.sh" $<TARGET_FILE:p4pc> 20 420)
set_tests_properties(battle_menu PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 300)
# Shuffle Time, every pattern and variant (tests/shuffle_gate.sh, src/platform/shuffle_harness.c): the harness battle ends in Shuffle Time with
# P4PC_SHUFFLE's pattern and variant, drawn by the game's own selection from rewritten roll tables, and the shuffle task must run its sequence
# to the end. `first` is the player's first Shuffle Time with the pattern's tutorial. The 64-bit twins guard the null-offset rule
# (docs/port64.md): patterns 3 and 4 faulted there on BtlShuffleContext fields past 64 KB.
foreach(shufflePattern 0 1 2 3 4)
  set(shuffleVariants first 0 1 2)
  if(shufflePattern EQUAL 3)
    list(APPEND shuffleVariants 3)
  endif()
  foreach(shuffleVariant IN LISTS shuffleVariants)
    add_test(NAME shuffle_gate_${shufflePattern}_${shuffleVariant} COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/shuffle_gate.sh" $<TARGET_FILE:p4pc>
      ${shufflePattern}:${shuffleVariant})
    set_tests_properties(shuffle_gate_${shufflePattern}_${shuffleVariant} PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 600)
  endforeach()
endforeach()
# The Arcana Chance (public issue 19): the Persona card of pattern 0 turns into the Devil's Arcana card, which the game then spins upright or reversed
# by a rotation quaternion built from an axis and an angle (func_003dc740). The generated mirror called it with the mode and the angle swapped in
# the units that declare the mode first, so the quaternion was never built and the card stayed flat; the gate fails when the card never turns.
add_test(NAME shuffle_gate_arcana COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/shuffle_gate.sh" $<TARGET_FILE:p4pc> 0:0)
set_tests_properties(shuffle_gate_arcana PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 600 ENVIRONMENT "P4PC_SHUFFLE_ARCANA=15")
# The same Shuffle Time, forced by P4PC_POKE instead of the harness's own table rewrite (src/platform/battle_harness.c, the port's twin of retail's savestate
# patch / the retail hook's `--poke`): the items are the comparison tooling's (chance 100 percent, the pattern and variant weights of every decade, the flags), the gate only
# watches (`:poke`). They steer the game's own rolls to the same pattern and variant in the port and in retail, which is what the retail-vs-port Shuffle Time scenes
# rely on.
set(pokeShuffle_0_1 "0x00763aa0:6464646464,0x0064e610:6400000000640000000064000000006400000000640000000064000000006400000000640000000064000000006400000000,0x0064e650:006400006400006400006400006400006400006400006400006400006400,0x0079b450|=0x00030000")
set(pokeShuffle_3_3 "0x00763aa0:6464646464,0x0064e610:0000006400000000640000000064000000006400000000640000000064000000006400000000640000000064000000006400,0x0064e670:00000064000000640000006400000064000000640000006400000064000000640000006400000064,0x0079b450|=0x00050000")
set(pokeShuffle_4_2 "0x00763aa0:6464646464,0x0064e610:0000000064000000006400000000640000000064000000006400000000640000000064000000006400000000640000000064,0x0064e6a0:000064000064000064000064000064000064000064000064000064000064,0x0079b450|=0x00090000")
foreach(pokeCase 0_1 3_3 4_2)
  string(REPLACE "_" ":" pokeSpec "${pokeCase}")
  add_test(NAME shuffle_gate_poke_${pokeCase} COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/shuffle_gate.sh" $<TARGET_FILE:p4pc> ${pokeSpec}:poke)
  set_tests_properties(shuffle_gate_poke_${pokeCase} PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 600
    ENVIRONMENT "P4PC_POKE=${pokeShuffle_${pokeCase}}")
endforeach()
# Shuffle Time card glow (public issue 18, tests/shuffle_card_gate.sh): the draw log of the card phase shows the card panel's additive layers
# at the game's partial, animated alpha (peak 152 of 255), not at full strength, which is how the retail card frame reads (Slime art luma 88, port 91).
add_test(NAME shuffle_card_gate COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/shuffle_card_gate.sh" $<TARGET_FILE:p4pc> 0:first)
# TIMEOUT 1500, and 1400 for the game inside tests/shuffle_card_gate.sh: the gate's draw log over the whole card phase takes 150-300 s on an idle RTX 4080
# (median 248 s over the last 20 land checks) and ran into the old 600 s twice in land check 5848, where a busy PC made every gate 4-8x slower (453 s in 5850).
set_tests_properties(shuffle_card_gate PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1500)
# The command menu of the Shadow Yosuke fight (encounter 512, the corpus battle-floor-a savestate's stage f222) against the PCSX2 frame: the same
# stage, hero and menu; the boss's pose and the film grain differ. refs/p4-battle-floor-a.rgb beside the retail image. The presses end at flip 1200 so
# the menu stays up; the virtual clock makes the frame repeat.
# (14.24 on i386 and 14.23 on x86_64 on llvmpipe. Until the bool-return pass of tools/gen_port.py the i386 build ran the boss's first action 31 frames early:
# btlFormationHasEntry left false in AL with a pointer above it and a packet's wait condition read it as true.)
add_test(NAME scene_battle_floor_a COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/battle_mad.sh" $<TARGET_FILE:p4pc> 512 p4-battle-floor-a 1400 14.4 "cross@360:6,cross@420:6,cross@480:6,cross@540:6,cross@600:6,cross@660:6,cross@720:6,cross@780:6,cross@840:6,cross@900:6,cross@960:6,cross@1020:6,cross@1080:6,cross@1140:6,cross@1200:6" P4PC_VIRTUAL_CLOCK=1)
set_tests_properties(scene_battle_floor_a PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 300)
# The first command menu of the fog-dream tutorial battle (encounter 532, field 222; the Start presses skip the introduction's dialogue)
# against the retail GS frame (the PCSX2 software-GS screenshot of the retail dump, stretched to 640x448: refs/p4-fogbattle.rgb).
# The stage floor is a BSP world sector (drawn through the atomic path since the sector draw), the haze and fog passes, the
# feedback noise and the TV outline's Z-only draws (AFAIL = ZB_ONLY) that confine the additive speckle and the menu bar all show
# in it. What differs: the TV outline's animation phase and the COMMAND ring's angle (the port reaches the menu at another frame).
add_test(NAME scene_fog_battle COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/battle_mad.sh" $<TARGET_FILE:p4pc> 532 p4-fogbattle 1700 3.9 "cross@360:2/150,start@500:2/300" "P4PC_VIRTUAL_CLOCK=1")
set_tests_properties(scene_fog_battle PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 300)
# The camp menu (P4PC_START_MENU=7:2, src/platform/menu_harness.c): the field's Triangle trigger opens it and Skill, Item, Equip,
# Persona, Status, S.Link and System each draw a lit frame. Skipped (exit 77) without P4PC_ISO and P4PC_ELF.
add_test(NAME camp_menu COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/menu_gate.sh" $<TARGET_FILE:p4pc>)
set_tests_properties(camp_menu PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 600)
# A lit readback is not capture evidence when its PNG cannot be written.
add_test(NAME camp_menu_write_failure COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/menu_gate.sh" $<TARGET_FILE:p4pc> --expect-write-failure)
set_tests_properties(camp_menu_write_failure PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 600)
# The save and load screens (src/platform/menu_harness.c, tests/save_gate.sh): a save made through the game's own save UI into the memory card
# folder reloads through its load UI to the same game state, and the folder has the retail layout. Skipped (exit 77) without P4PC_ISO and P4PC_ELF.
add_test(NAME save_load COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/save_gate.sh" $<TARGET_FILE:p4pc>)
set_tests_properties(save_load PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 600)
# Retail saves (downloaded, converted by tools/ps2save.py, kept beside the disc in <retail dir>/saves and never committed) load through the title's LOAD GAME
# into their fields, and the state the port builds for saving matches the retail file but for play-time counters (tests/retail_save_gate.sh).
add_test(NAME retail_save_load COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/retail_save_gate.sh" $<TARGET_FILE:p4pc>)
set_tests_properties(retail_save_load PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1200)
# Game systems off the story path, from the level-99 Apollo save (saves/card_apollo beside the disc, never committed): the Velvet Room's fusion list and
# compendium and the Marukyu Striptease floor menu, reached through the title's LOAD GAME, Goho-M out of the final dungeon, the TV-world Entrance, its Velvet Room door and Rise's navigator, then Teddie's shops (Daidara, Shiroku)
# (tests/systems_gate.sh, tools/systems/*.txt). refs/systems_<scenario>.rgb beside the retail image (`systems_gate.sh --make-ref`).
# Rooms the story path does not show first (tests/fields_gate.sh): started through the menu harness, each must load (the school roof and the shrine
# have textures the native texture decoder once refused).
add_test(NAME fields_load COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/fields_gate.sh" $<TARGET_FILE:p4pc>)
set_tests_properties(fields_load PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1500)
add_test(NAME systems_velvet_fusion COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/systems_gate.sh" $<TARGET_FILE:p4pc> fusion)
set_tests_properties(systems_velvet_fusion PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1200)
add_test(NAME systems_velvet_compendium COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/systems_gate.sh" $<TARGET_FILE:p4pc> compendium)
set_tests_properties(systems_velvet_compendium PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1200)
# The Compendium's Persona pages (public issue 20: L1 to the description page crashed the game): five Personas, each opened, flipped to its description
# page and back with L1/R1, its skill info opened and closed. No reference image: the whole walk must run and the game survive.
add_test(NAME systems_velvet_compendium_pages COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/systems_gate.sh" $<TARGET_FILE:p4pc> compendium_pages)
set_tests_properties(systems_velvet_compendium_pages PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1200)
# The same page's description side (L1 on Pixie): the frame must show the name plate, the dark text box with the description and the Persona model (an untextured
# translucent panel that wrote Z once left the page empty). The viewer judges it (tests/compendium_desc_check.py); retail-measured limits.
add_test(NAME systems_velvet_compendium_desc COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/systems_gate.sh" $<TARGET_FILE:p4pc> compendium_desc)
set_tests_properties(systems_velvet_compendium_desc PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1200)
# The Velvet Room's command menu: the highlighted row ends in a flourish (the alpha-test regression of the description page dropped it with every other
# untextured translucent panel that wrote Z; tests/velvet_menu_check.py).
add_test(NAME systems_velvet_menu COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/systems_gate.sh" $<TARGET_FILE:p4pc> velvet_menu)
set_tests_properties(systems_velvet_menu PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1200)
# A registered native page flow hosted by the Velvet fusion task's own title-mode Config child (mod-witness lane).
add_test(NAME settings_host_velvet COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/settings_host_velvet_gate.sh" $<TARGET_FILE:p4pc>
  "${CMAKE_BINARY_DIR}/settings_host_velvet")
set_tests_properties(settings_host_velvet PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1500)
add_test(NAME systems_club_floor_menu COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/systems_gate.sh" $<TARGET_FILE:p4pc> club)
set_tests_properties(systems_club_floor_menu PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1200)
# Fixed generated-floor seeds preserve the regression references when asynchronous read ordering changes load duration.
# The minimap reference's GS sampler/colour correction was checked against retail at this same seed (renderer_port.md 11.1).
add_test(NAME systems_minimap COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/systems_gate.sh" $<TARGET_FILE:p4pc> minimap 0.7)
set_tests_properties(systems_minimap PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1200 ENVIRONMENT "P4PC_BOARD_SEED=0x17de")
# One generated floor per dungeon through the real entry (Rise's navigator): Void Quest and Heaven (the club's is systems_minimap).
add_test(NAME systems_game_1f COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/systems_gate.sh" $<TARGET_FILE:p4pc> game1f)
set_tests_properties(systems_game_1f PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1200 ENVIRONMENT "P4PC_BOARD_SEED=0x16bc")
add_test(NAME systems_heaven_1f COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/systems_gate.sh" $<TARGET_FILE:p4pc> heaven1f)
set_tests_properties(systems_heaven_1f PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1200 ENVIRONMENT "P4PC_BOARD_SEED=0x1699")
add_test(NAME systems_shop_daidara COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/systems_gate.sh" $<TARGET_FILE:p4pc> daidara 6.0 systems_daidara-sf)
set_tests_properties(systems_shop_daidara PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1200)
add_test(NAME systems_shop_shiroku COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/systems_gate.sh" $<TARGET_FILE:p4pc> shiroku)
set_tests_properties(systems_shop_shiroku PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1200)
# Retail GS audit scenes: material samplers and screen-affine Gouraud alpha on the Entrance haze.
add_test(NAME scene_tv_entrance COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/systems_gate.sh" $<TARGET_FILE:p4pc> entrance 3.8)
set_tests_properties(scene_tv_entrance PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1200)
add_test(NAME scene_marukyu_seats COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/systems_gate.sh" $<TARGET_FILE:p4pc> seats 3.0)
set_tests_properties(scene_marukyu_seats PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1200)

# A real field walk driven through SDL, including short rim travel and 1 kHz cross-axis jitter.
add_test(NAME pad_field_run COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/pad_field_gate.sh" $<TARGET_FILE:p4pc>)
set_tests_properties(pad_field_run PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1500)
# Captured full-game RNG/floor oracles are only present in private builds.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/rng_gate.sh")
  add_test(NAME rng_boot COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/rng_gate.sh" $<TARGET_FILE:p4pc> boot)
  set_tests_properties(rng_boot PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 900 ENVIRONMENT "P4PC_GATE_NAME=rng_boot")
  add_test(NAME rng_floor COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/rng_gate.sh" $<TARGET_FILE:p4pc> floor)
  set_tests_properties(rng_floor PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 1800 ENVIRONMENT "P4PC_GATE_NAME=rng_floor")
endif()

# Widescreen port-frame coverage runs on the NVIDIA 64-bit twins in
# 220-port64-host.cmake; the llvmpipe-only i386/64-bit copies are retired.


# Physical-resolution regression goldens. These references contain the exact
# target dimensions, so accidentally rendering1x and merely presenting larger
# fails both the reference-size contract and the image comparison.
add_test(NAME scene_resolution_title1080 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh" $<TARGET_FILE:p4pc_viewer>
  "${CMAKE_BINARY_DIR}/resolution_title1080.png" title p4-resolution-title1080 0.5
  P4PC_RESOLUTION=1920x1080 P4PC_TITLE_FRAME=400 P4PC_DRAW_WINDOW=4)
set_tests_properties(scene_resolution_title1080 PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 600)
add_test(NAME scene_resolution_title1366_cells COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh" $<TARGET_FILE:p4pc_viewer>
  "${CMAKE_BINARY_DIR}/resolution_title1366_cells.png" title p4-resolution-title1366-cells 0.5
  P4PC_RESOLUTION=1366x768 P4PC_TITLE_FRAME=400 P4PC_DRAW_WINDOW=4
  P4PC_WINDOW_W=1277 P4PC_WINDOW_H=954 P4PC_CAPTURE_WINDOW=1)
add_test(NAME scene_resolution_title1277_cells COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh" $<TARGET_FILE:p4pc_viewer>
  "${CMAKE_BINARY_DIR}/resolution_title1277_cells.png" title p4-resolution-title1277-cells 0.5
  P4PC_RESOLUTION=1277x954 P4PC_TITLE_FRAME=400 P4PC_DRAW_WINDOW=4
  P4PC_WINDOW_W=1277 P4PC_WINDOW_H=954 P4PC_CAPTURE_WINDOW=1)
set_tests_properties(scene_resolution_title1366_cells scene_resolution_title1277_cells
  PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 600 ENVIRONMENT "P4PC_TITLE_EDGES=1")
add_test(NAME scene_resolution_field1366 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/scene_mad.sh" $<TARGET_FILE:p4pc_viewer>
  "${CMAKE_BINARY_DIR}/resolution_field1366.png" field:7:2 p4-resolution-field1366-sf-dual-ft 0.5
  P4PC_RESOLUTION=1366x768 P4PC_DRAW_WINDOW=4)
set_tests_properties(scene_resolution_field1366 PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 600)
add_test(NAME scene_resolution_fog4k COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/battle_mad.sh" $<TARGET_FILE:p4pc>
  532 p4-resolution-fog4k-uv-sf 1700 0.5 "cross@360:2/150,start@500:2/300"
  P4PC_RESOLUTION=3840x2160 P4PC_VIRTUAL_CLOCK=1)
set_tests_properties(scene_resolution_fog4k PROPERTIES SKIP_RETURN_CODE 77 LABELS "gl;scenes" TIMEOUT 300 ENVIRONMENT "P4PC_FOG_SEAM=1")

