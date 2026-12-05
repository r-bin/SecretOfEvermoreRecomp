cmake_minimum_required(VERSION 3.20)
project(SecretOfEvermoreSNESRecomp C CXX)

set(CMAKE_C_STANDARD 11)

# Release pin for lobby matching. Release builds stamp the VERSION file so two
# peers can prove they are the same build; everything else stamps "dev".
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" _GAME_VER_RAW)
string(STRIP "${_GAME_VER_RAW}" GAME_RELEASE_VERSION)
set(SNESRECOMP_BUILD_VERSION "" CACHE STRING
    "Lobby release pin (empty = Release uses VERSION, else dev)")
if(SNESRECOMP_BUILD_VERSION STREQUAL "")
    get_property(_is_multi GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
    if(_is_multi)
        set(SNESRECOMP_BUILD_VERSION "$<IF:$<CONFIG:Release>,${GAME_RELEASE_VERSION},dev>")
    elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
        set(SNESRECOMP_BUILD_VERSION "${GAME_RELEASE_VERSION}")
    else()
        set(SNESRECOMP_BUILD_VERSION "dev")
    endif()
endif()

set(SNESRECOMP_ROOT "${CMAKE_SOURCE_DIR}/snesrecomp" CACHE PATH
    "Path to the snesrecomp checkout used by this game")
if(NOT EXISTS "${SNESRECOMP_ROOT}/runner/runner.cmake")
    message(FATAL_ERROR
        "snesrecomp submodule missing at ${SNESRECOMP_ROOT}.\n"
        "Run: git submodule update --init --recursive")
endif()
# Mod packages are part of every project, not an option. The launcher's Mods
# page, the .snesmod loader, the trusted-plugin registry and netplay's mod-set
# gate all hang off this one switch; a build without it cannot exchange mods
# with a peer that has them, and the framework says so at every lobby init.
# Must precede the include: runner.cmake reads it to add the loader sources.
set(SNESRECOMP_ENABLE_MODS ON CACHE BOOL
    "Mod package loader + trusted plugins (required for every title)" FORCE)
# Framework build options of round 2 (docs/pr/09, docs/pr/10), defaults for this title; -D overrides them.
# Frameless entry into compiled resume: this game's frame driver stops the CPU often (refresh, vblank edges), so
# without it most of the field loop runs interpreted.
set(SNESRECOMP_AOT_FRAMELESS ON CACHE BOOL "Enter compiled resume variants where no frame was recorded")
# The per-clock S-DSP in the native build: the sound driver reads ENDX and audio RAM back, and the sample-level mixer
# parts replay 01 from MesenCE at NMI 1 (S-DSP), 366 (ARAM) and 1492 (WRAM).
set(SNESRECOMP_HLE_DSP_MIX LLE CACHE STRING "DSP voice mixing of the hle and qa-stop builds (NATIVE or LLE)")
include(${SNESRECOMP_ROOT}/runner/runner.cmake)

add_executable(SecretOfEvermoreSNESRecomp
    ${SNESRECOMP_RUNNER_SOURCES}
    src/main.c
    src/host_contract.c
    src/game_rtl.c
    src/soe_frame_driver.c
    src/soe_ppu_fixes.c
    src/soe_bindings.c
    src/soe_cost.c
    src/soe_mesen_state.c
    src/soe_widescreen.c
    src/soe_ws_sprites.c
    src/soe_ws_alive.c
    src/soe_cheats.c
    src/soe_convenience.c
    src/soe_hud.c
    src/soe_debug_overlay.c
    src/soe_anim_walk.c
    src/soe_combat_rng.c
    src/gen_stubs.c
)

# Routines replaced with reconstructed C (src/soe_bindings.c, docs/game-rtl.md 4b). src/bound-c/ is an imported copy:
# everscript-vscode's reconstructed-c is the source, tools/import.mts refreshes the copy. Point SOE_RECONSTRUCTED_C
# at that folder to try C before exporting it.
set(SOE_RECONSTRUCTED_C "${CMAKE_SOURCE_DIR}/src/bound-c" CACHE PATH "Folder with the bound routines' C and include/")
set(SOE_BOUND_C 80/80859B_random_number_generator.c 8F/8FA914_update_entity_plane.c 90/909DE8_eval_tile_collision.c
    80/809685_init_entity_pool.c 8F/8FC773_entity_sprite_depth.c
    8F/8F9F05_companion_metatile_raycast_line_stepper.c 8F/8F9817_field_spare_time_loop.c
    80/80858C_wait_for_nmi.c 80/808650_vram_dma_upload_tile_block.c
    90/90A1B4_map_anim_tile_channel_tick_and_vram_stream.c 80/80960A_oam_depth_sorted_sprite_insert_node.c
    8F/8FC6C5_sprite_sorting_canopy_occlusion_and_render_depth.c 8F/8FAA51_direction_index_from_signed_byte_pair.c
    90/908124_anim_start_record.c 8F/8FA723_companion_waypoint_history_poll.c
    8E/8EE5FC_audio_master_volume_fade_tick.c 8F/8FA963_elevation_vector_shear_step.c
    8F/8FA97D_elevation_manhattan_distance_eval.c 8F/8FA999_elevation_compass_direction_resolve.c
    80/80857F_snes_install_dummy_irq_vector.c 80/808F85_vram_oam_buffer_dma_commit_on_nmi.c
    8C/8C9D41_font_shift_table.c 8C/8CA4F4_sub_8CA4F4.c
    8C/8CD224_sub_8CD224.c 8C/8CA58A_sub_8CA58A.c
    8C/8CCE86_script_queue_thread.c 8C/8CCFF4_wram_word_or_mask_at_x_plus_9.c
    8C/8CD291_sub_8CD291.c 8C/8CD79D_opcode_17_write_word_immediate.c
    8C/8CD781_sub_8CD781.c 8C/8CDC10_opcode_27_fade_out.c
    8C/8CE73A_sub_8CE73A.c 8F/8F9D86_sub_8F9D86.c
    8F/8F9D1A_sub_8F9D1A.c 8F/8FAA05_calc_8way_direction_from_coordinate_deltas.c
    8F/8FAF0E_collision_step_success_commit.c 8F/8FC0D3_dispatch_hit_reaction_and_knockback.c
    8F/8FD82F_ai_companion_evaluate_target_candidate.c 90/90817B_anim_record_init_from_script_ref.c
    8F/8FA9B1_elevation_dominant_axis_direction.c 90/908418_anim_op_sprite.c
    90/908485_anim_op_mode.c 90/90877D_anim_op_loop.c
    90/9085A8_animation_script_read_two_offset_words.c 90/908376_animation_script_store_high_pc_byte.c
    90/90842F_anim_op_sprite2.c 90/90D342_sub_90D342.c
    90/90DE7B_sub_90DE7B.c 90/90DD26_sub_90DD26.c
    8C/8C9DE7_dialogue_window_init_line_wrap_table.c 90/90CE20_oam_dynamic_sprite_palette_slot_release.c
    90/90D68F_projectile_cluster_sync_master_id.c 91/91CC15_alchemy_inventory_slots_clear.c
   
    8C/8CE00D_script_op_43_teleport.c 8C/8CDFCF_opcode_62_tile_animate.c
    8C/8CEC8E_script_entity_operand.c 8F/8FA933_spawn_eval_tile_plane_elevation.c
    8F/8FAB6E_calc_8way_direction_with_random_jitter.c 8F/8FB28D_dog_forage_random_timer_reset.c
    8F/8FB3D4_party_member_entity_state_reset.c 8F/8FAB92_companion_idle_sniff_and_scratch_random_dice_roll.c
    8F/8FB1AC_combat_hitbox_tables_and_collision_init.c 8F/8FC514_entity_go_to_sleep.c
    8F/8FC067_physical_damage_into_pending_0x76.c 8F/8FC0A5_entity_hp_add_clamped.c
    8F/8FD787_ai_companion_pick_target.c
    90/9086A9_animation_step_direction_if_flag_2000.c
    90/90A6EF_cuttable_grass_drain_pending_swaps.c
    90/90D55F_palette_family_reload_queue_process.c 91/9198EE_alchemy_all_slots_frame_tick.c
    8F/8FA47F_map_tile_collision_probe.c)
foreach(f ${SOE_BOUND_C})
    target_sources(SecretOfEvermoreSNESRecomp PRIVATE "${SOE_RECONSTRUCTED_C}/${f}")
    set_source_files_properties("${SOE_RECONSTRUCTED_C}/${f}" PROPERTIES COMPILE_DEFINITIONS SOE_COST)
endforeach()
target_include_directories(SecretOfEvermoreSNESRecomp PRIVATE "${SOE_RECONSTRUCTED_C}/include")
target_compile_definitions(SecretOfEvermoreSNESRecomp PRIVATE SOE_RECONSTRUCTED_C)
# MesenCE's brightness rule for picture compares (SOE_COMPARE_FADE) needs a framework that has the switch
# (docs/imperfections/fade-rounding.md); plain upstream main rounds as bsnes does.
file(READ "${SNESRECOMP_ROOT}/runner/src/snes/ppu_brightness.h" _soe_ppu_brightness_h)
if(_soe_ppu_brightness_h MATCHES "g_ppu_brightness_truncate")
    target_compile_definitions(SecretOfEvermoreSNESRecomp PRIVATE SOE_HAVE_BRIGHTNESS_TRUNCATE)
endif()
# A framework that reads PPU2's undriven bits from its open bus (snesrecomp branch round2/register-fidelity):
# a MesenCE state's open bus is loaded into it (docs/imperfections/mmo-reset-start.md). Plain upstream main reads those bits as 0.
file(READ "${SNESRECOMP_ROOT}/runner/src/snes/ppu.h" _soe_ppu_h)
if(_soe_ppu_h MATCHES "ppu2OpenBus")
    target_compile_definitions(SecretOfEvermoreSNESRecomp PRIVATE SOE_HAVE_PPU2_OPEN_BUS)
endif()
# The PPU and register rules src/soe_ppu_fixes.c applies from outside, each skipped when the framework has it
# (docs/pr/11-register-fidelity.md); plain upstream main has none of them.
file(READ "${SNESRECOMP_ROOT}/runner/src/snes/ppu.c" _soe_ppu_c)
file(READ "${SNESRECOMP_ROOT}/runner/src/snes/snes.c" _soe_snes_c)
foreach(_rule CGRAM_15BIT PPU2_OPEN_BUS PPU_RENDER_CGRAM_WRITES PPU_RENDER_VRAM_WRITES)
    if(_soe_ppu_c MATCHES "SNESRECOMP_${_rule}")
        target_compile_definitions(SecretOfEvermoreSNESRecomp PRIVATE SOE_FW_${_rule})
    endif()
endforeach()
if(_soe_snes_c MATCHES "SNESRECOMP_HVBJOY_OPEN_BUS")
    target_compile_definitions(SecretOfEvermoreSNESRecomp PRIVATE SOE_FW_HVBJOY_OPEN_BUS)
endif()

# Tests (docs/testing.md). compare_units needs node only; the others your own ROM: -DSOE_TEST_ROM=/path/to/rom.sfc.
enable_testing()
find_program(SOE_NODE node)
if(SOE_NODE)
    add_test(NAME compare_units COMMAND ${SOE_NODE} ${CMAKE_SOURCE_DIR}/tests/compare-units.test.mts)
    add_test(NAME import_units COMMAND ${SOE_NODE} ${CMAKE_SOURCE_DIR}/tests/import.test.mts)
endif()
set(SOE_TEST_ROM "" CACHE FILEPATH "Your own ROM, for the ROM-backed ctest tests (empty: none run)")
if(SOE_TEST_ROM)
    add_test(NAME reset_equals_boot
             COMMAND bash ${CMAKE_SOURCE_DIR}/tests/reset_equals_boot.sh
                     $<TARGET_FILE:SecretOfEvermoreSNESRecomp> ${SOE_TEST_ROM})
    set_tests_properties(reset_equals_boot PROPERTIES TIMEOUT 120)
    add_test(NAME save_state_resume
             COMMAND bash ${CMAKE_SOURCE_DIR}/tests/save_state_resume.sh
                     $<TARGET_FILE:SecretOfEvermoreSNESRecomp> ${SOE_TEST_ROM})
    set_tests_properties(save_state_resume PROPERTIES TIMEOUT 240)
    if(SOE_NODE)
        foreach(replay 01-no-inputs-1-loop 02-new-game-to-flowers)
            string(SUBSTRING ${replay} 0 2 n)
            add_test(NAME replay_${n}_recorded
                     COMMAND bash ${CMAKE_SOURCE_DIR}/tests/replay_recorded.sh
                             $<TARGET_FILE:SecretOfEvermoreSNESRecomp> ${SOE_TEST_ROM} ${replay})
            set_tests_properties(replay_${n}_recorded PROPERTIES TIMEOUT 1800)
            # The same stored MesenCE run with widescreen on (21:9), the adaptive HUD at the top and
            # the screen edges, and the debug overlay: all may change only how the frame is drawn,
            # never the game (docs/widescreen/progress.md, docs/mods/hud.md, docs/mods/debug-overlay.md).
            add_test(NAME replay_${n}_widescreen
                     COMMAND bash ${CMAKE_SOURCE_DIR}/tests/replay_recorded.sh
                             $<TARGET_FILE:SecretOfEvermoreSNESRecomp> ${SOE_TEST_ROM} ${replay})
            set_tests_properties(replay_${n}_widescreen PROPERTIES TIMEOUT 1800
                                 ENVIRONMENT "SOE_WIDESCREEN=1;SNESRECOMP_WS_EXTRA=96;SOE_HUD=1;SOE_HUD_POSITION=top;SOE_HUD_LAYOUT=edges;SOE_DEBUG_OVERLAY=1")
        endforeach()
    endif()
endif()

# ROM identity. rom_identity.txt is the one place the digests live: the build
# turns it into snesrecomp_rom_identity.h (SNESRECOMP_ROM_EXPECTED_SHA256 and
# friends) for src/main.c, and tools/regen.sh, scripts/package_release.sh and
# the release workflow read the same file. A revision bump is one edit there.
snesrecomp_rom_identity(SecretOfEvermoreSNESRecomp ${CMAKE_SOURCE_DIR}/rom_identity.txt)

# Generated recompiler output. Not committed: it is derived from a copyrighted
# ROM, so every developer regenerates it locally from their own copy -- and a
# release does not ship it either. With -DSNESRECOMP_SETUP_HOST=ON and an empty
# src/gen/, this builds the SETUP HOST instead: the same executable minus the
# recompiled code, whose only path is the launcher's Generate & rebuild wizard.
# That is what release zips contain; the player's machine produces the
# playable binary from their own ROM. Without the option an empty src/gen/ is
# still a hard error (the framework owns the message). SOE_GEN_DIR builds a variant
# that tools/regen.sh --out-dir generated elsewhere (docs/testing.md, Variants).
set(SOE_GEN_DIR ${CMAKE_SOURCE_DIR}/src/gen CACHE PATH "Generated C to build (tools/regen.sh --out-dir)")
snesrecomp_target_generated_code(SecretOfEvermoreSNESRecomp ${SOE_GEN_DIR})

# The mod catalog. This names WHERE the packages are; the framework owns the
# layout they are staged into beside the executable, and stages them on every
# build OF THE EXECUTABLE -- including the launcher's own Generate & rebuild on
# a player's machine, which builds only this target and would skip a sibling
# ALL target. mods/preloaded/packages/ holds reviewed, default-disabled
# packages; players install .snesmod archives through the launcher.
# snesrecomp/docs/MOD_PACKAGES.md.
#
# It used to be `snesrecomp_target_stage_dir(... ${CMAKE_SOURCE_DIR}/mods mods)`
# -- the destination spelled per title, which is how three ports in the same
# workspace ended up shipping an empty Mods page and nothing said so. Declaring
# it is now also enforced: a project with packages that never calls this fails
# to configure.
snesrecomp_target_mod_catalog(SecretOfEvermoreSNESRecomp ${CMAKE_SOURCE_DIR}/mods/preloaded)
# Any other directory the game reads exe-relative (a translations/ table, ...)
# is staged with snesrecomp_target_stage_dir, never with a separate ALL target.

target_include_directories(SecretOfEvermoreSNESRecomp PRIVATE
    ${SNESRECOMP_RUNNER_INCLUDE_DIRS}
    # common_rtl.c includes "config.h": the desktop key-map / Config contract
    # the framework host supplies (snesrecomp_target_desktop_host below).
    ${SNESRECOMP_ROOT}/runner/src/desktop
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/recomp
)
target_link_libraries(SecretOfEvermoreSNESRecomp PRIVATE ${SNESRECOMP_RUNNER_LIBRARIES})
target_compile_definitions(SecretOfEvermoreSNESRecomp PRIVATE
    SNES_GAME_VERSION="${SNESRECOMP_BUILD_VERSION}"
    SNES_GAME_TITLE="Secret of Evermore"
)
snesrecomp_target_sdl(SecretOfEvermoreSNESRecomp)

# The desktop host: launcher flow, ROM resolution, config.ini + [KeyMap],
# window + SDL/OpenGL presenters, audio, gamepads, the save-state browser and
# rewind filmstrip, the pacing clock, crash handlers and the post-mortem
# report. src/main.c is the shim that names this title and supplies its
# hooks; the host is the framework's and improves on a submodule pull.
# Add TIER2 once this port reads the interpreter-gap manifest after each run.
snesrecomp_target_desktop_host(SecretOfEvermoreSNESRecomp)
# rom.cfg (the ROM the wizard set this project up from; git-ignored) is
# staged beside the executable when none is there yet, so the first launch
# opens on that dump rather than asking for one.
snesrecomp_target_rom_cache(SecretOfEvermoreSNESRecomp)

# Shared Dear ImGui pre-boot launcher (ROM picker, verification, display /
# audio / input settings). Self-contained: it brings its own ImGui, GL link and
# staged assets, and defines RECOMP_LAUNCHER so src/main.c compiles its GUI path.
set(RECOMP_UI_ROOT "${CMAKE_SOURCE_DIR}/recomp-ui" CACHE PATH
    "Root directory of the recomp-ui launcher repo" FORCE)
if(NOT EXISTS "${RECOMP_UI_ROOT}/recomp_ui.cmake")
    message(FATAL_ERROR
        "recomp-ui missing at ${RECOMP_UI_ROOT}.\n"
        "Run: git submodule update --init --recursive recomp-ui")
endif()
include(${RECOMP_UI_ROOT}/recomp_ui.cmake)
# BOXART stages launcher_assets/img/boxart.tga beside the exe; the launcher
# shows assets/img/boxart.tga by default. EXISTS-guarded in recomp_ui.cmake,
# so this configures cleanly before any art is fetched.
recomp_target_launcher_ui(SecretOfEvermoreSNESRecomp CONSOLE snes
    BOXART "${CMAKE_SOURCE_DIR}/launcher_assets/img/boxart.tga")

# Generate & rebuild from inside the launcher: pick ROM -> recompile locally
# -> cmake --build -> relaunch. The implementation is the framework's; this
# project contributes no configuration (snesrecomp_codegen_host_autowire in
# src/main.c). recomp-ui/src is on the include path because the host speaks
# RecompLauncherCGameInfo.
target_sources(SecretOfEvermoreSNESRecomp PRIVATE
    ${SNESRECOMP_ROOT}/host/snesrecomp_codegen_host.c)
target_include_directories(SecretOfEvermoreSNESRecomp PRIVATE
    ${SNESRECOMP_ROOT}/host
    ${RECOMP_UI_ROOT}/src)

# Netplay is not built into this target.
# No multitap: two seats, one controller per port.
