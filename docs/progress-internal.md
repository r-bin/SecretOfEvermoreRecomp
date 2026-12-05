# Progress on the Local Replays

[progress.md](progress.md) reports only replays anyone can reproduce: MesenCE movies recorded from power-on with zeroed RAM, input
and settings alone, committed in `tools/compare/replays/`. This file reports the others. They start from a save state or carry
battery RAM, so they hold memory from the ROM and stay out of git (`tools/compare/replays/local/`); nobody but their owner can run
them, and no public claim or upstream PR rests on them. They matter anyway: played by hand from mid-game, they reached code the
committed replays never do, and most fixes of 2026-11-04 came from them (below).

| Replay | Starts from | Why it cannot be committed |
|---|---|---|
| `01-no-inputs-4m.evsmv` | power-on, everscript-vscode's movie format | none; superseded by the committed `01-no-inputs-1-loop.mmo` |
| `02-newgame-boy-available.evsmv` | power-on with a save file | battery RAM (`# sram:`) |
| `04-newgame-flowers.mmo` | a reset of a running console | a save state |
| `05-flowers-from-state.mmo`, `06-flowers-raptors.mmo`, `07-alchemy-boy-dog-from-state.mmo` (2026-11-10: items from the practice cheats in the state, much alchemy cast by the Boy and by the Dog) | a mid-game save state | a save state |
| `08-mode7-from-state.mmo` (2026-12-03: 2,714 polls, ~45 s, for basic Mode 7 experiments) | a mid-game save state (with battery RAM) | a save state and battery RAM |
| `03-complete-run-7h.evsmv` | power-on, 7 hours | does not stay in sync with MesenCE: never a parity or native-share test |

Measured 2026-11-04/05 unless a section says otherwise; the native share, speed and bound C sections are the measurements behind
[progress.md](progress.md) as well.

## The replays

**04 is the first recording made in MesenCE and the first with short presses.** It starts from a save state at the
reset vector, a reset of a running console with random power-on memory. The recomp takes over WRAM, SRAM, FastROM, the whole
SPC700 and S-DSP and the state of the controller ([imperfections/mmo-reset-start.md](imperfections/mmo-reset-start.md)), and then
every NMI has MesenCE's clock.

**05 starts from a MesenCE save state mid-game, taken over whole** (`src/soe_mesen_state.c`,
[imperfections/mesen-state.md](imperfections/mesen-state.md)). Every key counts from 1. 06 starts the same way.

All are WRAM-identical native and all-interpreted at every key. What the two recordings found, and 01 and 02 never reached:
the D flag on interrupts (bugs-and-todos.md §2), a frame that starts past line 0 after a long DMA
([imperfections/auto-joypad-read.md](imperfections/auto-joypad-read.md)), `$4212` at the access and its open bus
([imperfections/vblank-flag-at-access.md](imperfections/vblank-flag-at-access.md)), `$213B` bit 7
([imperfections/cgram-read-open-bus.md](imperfections/cgram-read-open-bus.md)), CGRAM and VRAM writes during rendering
([imperfections/cgram-writes-during-rendering.md](imperfections/cgram-writes-during-rendering.md),
[imperfections/vram-writes-during-rendering.md](imperfections/vram-writes-during-rendering.md)) and MesenCE's own ROM mirror
([imperfections/mesen-rom-mirror.md](imperfections/mesen-rom-mirror.md)).

Then, frames before 120 were not compared: the RNG was copied in from MesenCE at 115 (dropped on 2026-11-07: nothing needs
it any more). Native and interpreted runs of one
build have every NMI on the same master clock and WRAM identical at every key from 1 on, both replays to their end
(`tools/compare/probes/native-vs-interp.mts`).

## Picture and sound

Every RAM, the picture and the S-DSP at every key, MesenCE against the recomp (`node tools/compare/full.mts`, measured
2026-11-04). The number is the keys that differ. The native and all-interpreted builds (`--interpreted`) give the same counts in every
column, at the same keys; the last column is the native build with `--fade`.

| Replay | Keys | WRAM, VRAM, CGRAM, OAM, SRAM | ARAM | S-DSP registers | S-DSP state | Picture | Picture, fades by MesenCE's rule |
|---|---|---|---|---|---|---|---|
| `01-no-inputs-4m` | 14,305 | **0** | **0** | **0** | 211 | 638 | **0** |
| `02-newgame-boy-available` | 17,829 | **0** | 1 | **0** | 236 | 501 | **0** |
| `04-newgame-flowers.mmo` | 25,804 | **0** | **0** | 1 | 2 | 1,708 | **0** |
| `05-flowers-from-state.mmo` | 8,434 | **0** | **0** | **0** | **0** | 1,446 | 1 |
| `06-flowers-raptors.mmo` | 4,683 | **0** | **0** | **0** | **0** | 112 | **0** |
| `07-alchemy-boy-dog-from-state.mmo` (2026-11-10) | 4,446 | **0** | **0** | **0** | 3 (10, 71, 105: voice 6 sample buffer) | not measured | 3 (4283, 4290, 4291; open) |

What the differences are:
- **Picture:** rounding below full brightness, up to 8 of 255 ([fade-rounding.md](imperfections/fade-rounding.md)). The one key
  left is a brightness write during a frame (same file).
- **S-DSP state, keys 120-320 of 01 and 02 (201 keys each):** a voice's BRR offset before its first key-on, harmless
  ([dsp-brr-offset-reset.md](imperfections/dsp-brr-offset-reset.md)).
- **The other 48 keys of S-DSP state, the ARAM key and the S-DSP register key:** single keys around a voice's start or end, the
  next key matching again ([dsp-endx-read.md](imperfections/dsp-endx-read.md)). Open.

The S-DSP state holds the output samples, voices, envelopes, BRR buffers and echo, once per key: MesenCE's Lua gives no sample
stream, so the audio itself is not compared, and how the open keys sound is not measured. The checks were tested by
breaking them: no sprites fails the picture alone, the per-sample S-DSP fails ARAM, the S-DSP and then WRAM
(`tools/compare/README.md`).

## Native share

How much of a replay runs without the interpreter: instructions per tier over the whole run (snesrecomp
`SNESRECOMP_TIER_STATS=1`, glue `SOE_HLE_STATS=1`; `tools/compare/probes/run-stats.mts --stats`, measured
2026-11-04 on the current build, without the RNG copy). The goal is 100 %.

Instructions run as C count in no tier, so the total is an all-interpreted run's (`--mode interp`, the same path); C is what
the native build's tiers leave of it. Calls is the share of calls to the bound routines that took the C path; a raycast that hands over to compiled code between steps counts as ROM here, though its steps so far ran as C.

| Replay | Total | Compiled | Interpreted | As C | Native (compiled + C) | C | Calls in C |
|---|---|---|---|---|---|---|---|
| `01-no-inputs-4m` | 210,107,833 | 96,938,309 | 292,169 | 112,877,355 | **99.86 %** | 53.72 % | 99.7 % |
| `02-newgame-boy-available` | 260,809,086 | 164,353,139 | 116,319 | 96,339,628 | **99.96 %** | 36.94 % | 94.6 % |
| `04-newgame-flowers.mmo` | 376,947,079 | 254,073,258 | 159,107 | 122,714,714 | **99.96 %** | 32.55 % | 94.5 % |
| `05-flowers-from-state.mmo` | 126,651,642 | 106,857,320 | 35,227 | 19,759,095 | **99.97 %** | 15.60 % | 94.6 % |
| `06-flowers-raptors.mmo` | 68,341,150 | 61,436,488 | 16,501 | 6,888,161 | **99.98 %** | 10.08 % | 95.1 % |

History, 2026-11-03, before the C bindings, on 01 and 02: resume 16.3 and 21.7 %, exclusions 72.3 and 62.6 %, NMI compiled 97.2
and 96.7 %, traps 99.56 and 99.75 %, seed widths and tables 99.97 and 99.99 %.

5,642 routine variants: 5,568 compiled, 74 interpreter-only. The last step needed no framework
change: the seeds had given `$8C:EA43` an exit width the CDL never saw at a call site, and one jump table 98
garbage entries (`docs/bugs-and-todos.md`, "408 interpreter-only variants"); `I_NMI` is compiled.

**Compiled resume** (PR 4, generated with `SNESRECOMP_AOT_RESUME=1`, which our `tools/regen.sh`
sets). Before it, each CPU slice (it ends at every line's refresh point) left the code it stopped in to the
interpreter, and that code and its callers stayed interpreted until the next call bounced. Now every instruction of a
compiled variant is also an entry (a switch in its prologue, `g_aot_resume_table` in `dispatch_v2.c`), and the
scheduler goes back into compiled code two ways:
- **Suspended frames.** An exit from compiled code to the scheduler (the deadline, a transfer out of a variant's CFG,
  a deadline inside an interpreted callee) records each compiled frame it abandons: the S it continues at, its entry
  S and return frame. When the run reaches a record's S, the frame goes on compiled at the instruction it is at, and
  its RTS/RTL returns to the scheduler as a bounced call's does.
- **No frame known** (code reached by a jump, the reset code's main loop): compiled code is entered as a frame one
  below the current S, so its first return above that hands back to the scheduler at the popped address.

Which tier runs an instruction does not change the run, because bus-exact code keeps the interpreter's timing. Making
it so took four fixes in snesrecomp (`docs/bugs-and-todos.md` §2): the beam synced when compiled code returns to the
scheduler and before it reads PPU, joypad and `$42xx` registers; a word's second byte charged at its own address; the
operand's last byte on the data bus before an access (open bus, which `$2137` reads); resume off under the
interpreter levers (`SNESRECOMP_LLE_BOUNCE=0`, the target file). Variants with an RTI get no resume entries.
`SNESRECOMP_AOT_RESUME=0` at run time turns resume off, `=2` keeps only suspended frames.

What still runs interpreted (0.07-0.08 %):
- **First instructions of bound routines** (about 82,000 on 01, 144,000 on 02): calls that reach a bound entry at a
  deadline; no compiled code exists there (Bound C below).
- **Single steps around the NMI** (about 30,000 instructions per replay, scattered over whatever runs at NMI time:
  `$8C:C9DC`-`$8C:CBD3` in `load_a_16_16_map_graphic_through_3_id` during lag frames, `$8F:9821`). Not a missing
  variant: the resume entries exist for the live widths (M1X0) and calls arrive at compiled M0X0 entries. While a
  late NMI is possible the frame driver stops after every instruction: 1,001,871 single-step slices on 01 and
  1,353,505 on 02 (about 70 per frame; glue `SOE_BANK_STATS=1`), nearly all of which run compiled. About 3 % run
  interpreted, most likely where the compiled prologue yields at once to the one-clock deadline and the scheduler
  makes the step itself (not traced inside snesrecomp; on reading the code this looks wrong, since the scheduler stops
  at the same check, so the cause is open). 0.01 % of all instructions; the steps themselves are
  needed for MesenCE's NMI timing ([imperfections/late-nmi.md](imperfections/late-nmi.md)).
- **Interpreter-only variants** (74, 11 in the banks the game runs): the menu and alchemy dispatchers
  `$8E:9EBE`-`$8E:AD3D` call handlers through `jsr (abs,x)` that never return normally (the CDL knows: the seeds
  carry "never returned normally" comments), and snesrecomp's `noreturn_jsr` / `terminal_jsr` only take a direct
  `JSR`; `$91:B7FA` / `$91:BB72` dispatch through an array of 16-byte records (`jsr ($AE33,x)`), which the
  `idx:X` form cannot describe. Neither runs in the two replays.
- Code the CDL library never recorded.

## Speed

Emulated frames per second, uncapped (the scripted run does not wait for vsync), headless, Apple Silicon, to the
end of each replay (`tools/compare/probes/run-stats.mts --mode <mode>`; 60.1 frames/s is real
time). Measured 2026-11-03 on the build above; 04 and 05 on 2026-11-04.

| Replay | Native | Native, no compiled resume | All interpreted |
|---|---|---|---|
| `01-no-inputs-4m` | **500** (8.3x) | 304 (5.1x) | 280 (4.7x) |
| `02-newgame-boy-available` | **390** (6.5x) | 259 (4.3x) | 234 (3.9x) |
| `04-newgame-flowers.mmo` | **382** (6.4x), with the C bindings | not measured | not measured |
| `05-flowers-from-state.mmo` | **368** (6.1x), with the C bindings | not measured | not measured |
| `06-flowers-raptors.mmo` | **409** (6.8x), with the C bindings | not measured | not measured |

Where the time goes (macOS `sample`, 10 s of the native run on 01, the main thread): about half in the PPU's
per-pixel renderer (`ppu_resolve_pixel`, `ppu_draw_whole_line_legacy`; our glue keeps the legacy renderer for BG
mode 4, bugs-and-todos.md §3.1), the per-clock S-DSP 5-8 % (`SNESRECOMP_DSP_PER_CLOCK=0`, not MesenCE-exact, runs 524 instead of
500), the compiled code and the interpreter a few percent each. One `getenv` on every interpreter entry
(`_interp_run_core`, `SNESRECOMP_WLOG_STATE`) costs about 1 %. Compiled code is therefore not what limits speed:
the renderer is. Every mode is several times faster than real time.

## Banks that run

Instructions per bank over both replays (glue `SOE_BANK_STATS=1`, `run-stats.mts --stats`): all in `$80` and
`$8C`-`$91`, except one per NMI in `$00` (the native NMI vector's `JML` stub) and the reset's first five. The
copies snesrecomp compiles for the other mirrors (`$0x`, `$1x`, `$4x`, `$5x`, `$Cx`, `$Dx`: 233 of the 317 files in
`src/gen`) never ran (bugs-and-todos.md §3.7).

| Replay | `$80` | `$8C` | `$8D` | `$8E` | `$8F` | `$90` | `$91` |
|---|---|---|---|---|---|---|---|
| 01 | 20.6 % | 10.1 % | 0.04 % | 0.40 % | 53.1 % | 14.8 % | 1.03 % |
| 02 | 15.8 % | 7.1 % | 0.01 % | 0.36 % | 57.2 % | 18.5 % | 1.13 % |
| 04 | 24.6 % | 9.4 % | 0.03 % | 0.51 % | 55.1 % | 9.2 % | 1.13 % |

## Bound C

Routines that run as everscript-vscode's reconstructed C instead of compiled ROM code ([game-rtl.md](game-rtl.md)
§4b). A binding counts as proven when replay 01 stays WRAM-identical to MesenCE at every key with it, its C
path ran often, and a corrupted C path (`SOE_HLE_MUTATE=1`) is caught.

| Routine | 01: C / ROM bytes | 02: C / ROM bytes | Sync with MesenCE | Control |
|---|---|---|---|---|
| `$80:859B` `random_number_generator` | 34,242 / 1,580 | 65,224 / 2,936 | to 14424 and 17948 | caught at key 360 |
| `$8F:A914` `update_entity_plane` | 836,249 / 36,210 | 1,334,680 / 57,748 | to 14424 and 17948 | caught at key 577 |
| `$90:9DE8` `eval_tile_collision` | 1,043,298 / 45,971 | 1,990,217 / 87,636 | to 14424 and 17948 | caught at key 363 |
| `$80:9685` `init_entity_pool` | 11,790 / 504 | 16,428 / 720 | to 14424 and 17948 | caught at key 322 |
| `$8F:C773` `entity_sprite_depth` | 44,812 / 1,978 | 62,870 / 2,715 | to 14424 and 17948 | caught at key 363 |
| `$8F:9F05` `companion_metatile_raycast_line_stepper` | 35,835 / 7,905 | 107,402 / 16,156 | to 14424 | caught at key 363 |
| `$8F:9821` `field_spare_time_loop`, a pass | 2,000,829 / 17,752 | not measured | to 14424 | caught at key 363 |
| `$80:858F` `wait_for_nmi`, a pass | 6,729,928 / 5,378 | not measured | to 14424 | caught at NMI 2 |
| `$80:8650` `vram_dma_upload_tile_block` | 55,319 / 807 | not measured | to 14424 | caught at key 362 |
| `$90:A1B4` `map_anim_tile_channel_tick_and_vram_stream` | 11,734 / 553 | not measured | to 14424 | caught at key 364 |
| `$80:960A` `oam_depth_sorted_sprite_insert_node` | 47,953 / 2 | not measured | to 14424 | caught at key 384 |
| `$8F:C6C5` `sprite_sorting_canopy_occlusion_and_render_depth` | 44,903 / 1,887 | not measured | to 14424 | caught at key 363 |
| `$8F:AA51` `direction_index_from_signed_byte_pair` | 123,247 / 5,463 | not measured | to 14424 | caught at key 363 |
| `$8F:A723` `companion_waypoint_history_poll` | 19,788 / 378 | not measured | to 14424 | caught at key 322 |
| `$80:857F` `snes_install_dummy_irq_vector` | 17 / 10 | not measured | to 8592 | not run |
| `$80:8F85` `vram_oam_buffer_dma_commit_on_nmi` | 7,797 / 113 | not measured | to 8592 | not run |
| `$8C:9D41` `font_shift_left_4` | 4,279 / 115 | not measured | to 8592 | not run |
| `$8C:A4F4` `sub_8CA4F4` | 33 / 0 | not measured | to 8592 | not run |
| `$8C:D224` `sub_8CD224` | 50 / 0 | not measured | to 8592 | not run |
| `$8C:A58A` `sub_8CA58A` | 402 / 10 | not measured | to 8592 | not run |
| `$8C:CE86` `script_queue_thread` | 12 / 1 | not measured | to 8592 | not run |
| `$8C:CFF4` `wram_word_or_mask_at_x_plus_9` | 22 / 1 | not measured | to 8592 | not run |
| `$8C:D291` `sub_8CD291` | 23 / 1 | not measured | to 8592 | not run |
| `$8C:D79D` `script_op_17_write_word_immediate` | 4 / 0 | not measured | to 8592 | not run |
| `$8C:D781` `sub_8CD781` | 18 / 0 | not measured | to 8592 | not run |
| `$8C:DC10` `script_op_27_fade_out` | 18 / 0 | not measured | to 8592 | not run |
| `$8C:E73A` `sub_8CE73A` | 18 / 0 | not measured | to 8592 | not run |
| `$8F:9D86` `sub_8F9D86` | 366 / 5 | not measured | to 8592 | not run |
| `$8F:9D1A` `sub_8F9D1A` | 728 / 4 | not measured | to 8592 | not run |
| `$8F:AA05` `calc_8way_direction_from_coordinate_deltas` | 2 / 0 | not measured | to 8592 | not run |
| `$8F:AF0E` `collision_step_success_commit` | 329 / 5 | not measured | to 8592 | not run |
| `$8F:C0D3` `dispatch_hit_reaction_and_knockback` | 3 / 0 | not measured | to 8592 | not run |
| `$8F:D82F` `ai_companion_evaluate_target_candidate` | 1,173 / 44 | not measured | to 8592 | not run |
| `$90:817B` `anim_record_init_from_script_ref` | 61 / 5 | not measured | to 8592 | not run |
| `$8F:A9B1` `elevation_dominant_axis_direction` | 11,566 / 585 | not measured | to 8592 | not run |
| `$90:8418` `anim_op_sprite` | 2,728 / 122 | not measured | to 8592 | not run |
| `$90:8485` `anim_op_mode` | 253 / 11 | not measured | to 8592 | not run |
| `$90:877D` `anim_op_loop` | 1,577 / 83 | not measured | to 8592 | not run |
| `$90:85A8` `animation_script_read_two_offset_words` | 138 / 7 | not measured | to 8592 | not run |
| `$90:8376` `animation_script_store_high_pc_byte` | 2,523 / 57 | not measured | to 8592 | not run |
| `$90:842F` `anim_op_sprite2` | 887 / 40 | not measured | to 8592 | not run |
| `$90:D342` `sub_90D342` | 58 / 2 | not measured | to 8592 | not run |
| `$90:DE7B` `sub_90DE7B` | 612 / 12 | not measured | to 8592 | not run |
| `$90:DD26` `sub_90DD26` | 602 / 22 | not measured | to 8592 | not run |
| `$8C:9DE7` `dialogue_window_init_line_wrap_table` | 4 / 0 | not measured | to 8592 | not run |
| `$90:CE20` `oam_dynamic_sprite_palette_slot_release` | 21 / 3 | not measured | to 8592 | not run |
| `$90:D68F` `projectile_cluster_sync_master_id` | 0 / 2 | not measured | bound, unproven: 01 never admits it | not run |
| `$91:CC15` `alchemy_inventory_slots_clear` | 0 / 4 | not measured | bound, unproven: 01 never admits it | not run |
| `$8C:E00D` `script_op_43_teleport` | 0 / 8 | not measured | bound, unproven as C to the end: all 272 runs left to the ROM at a call | not run |
| `$8C:DFCF` `activate_background_tile_animation` | 0 / 0 | not measured | bound, unproven as C to the end: all 6 runs left to the ROM at a call | not run |
| `$8C:EC8E` `script_entity_operand` | 50 / 8 | not measured | to 8592; 55 runs left to the ROM at a call | not run |
| `$8F:A933` `spawn_eval_tile_plane_elevation` | 56 / 2 | not measured | to 8592; 44 runs left to the ROM at a call | not run |
| `$8F:AB6E` `calc_8way_direction_with_random_jitter` | 0 / 0 | not measured | bound, unproven as C to the end: all 2 runs left to the ROM at a call | not run |
| `$8F:B28D` `dog_forage_random_timer_reset` | 2 / 0 | not measured | to 8592; 2 runs left to the ROM at a call | not run |
| `$8F:B3D4` `party_member_entity_state_reset` | 7 / 1 | not measured | to 8592; 6 runs left to the ROM at a call | not run |
| `$8F:AB92` `companion_idle_sniff_and_scratch_random_dice_roll` | 132 / 2 | not measured | to 8592; 3 runs left to the ROM at a call | not run |
| `$8F:B1AC` `combat_hitbox_tables_and_collision_init` | 0 / 4 | not measured | bound, unproven as C to the end: 01 never admits it | not run |
| `$8F:C514` `entity_go_to_sleep` | 3 / 2 | not measured | to 8592; 16 runs left to the ROM at a call | not run |
| `$8F:C067` `physical_damage_into_pending_0x76` | 0 / 0 | not measured | bound, unproven as C to the end: all 3 runs left to the ROM at a call | not run |
| `$8F:C0A5` `entity_hp_add_clamped` | 0 / 0 | not measured | bound, unproven as C to the end: all 4 runs left to the ROM at a call | not run |
| `$8F:D787` `ai_companion_pick_target` | 26 / 11 | not measured | to 8592; 287 runs left to the ROM at a call | not run |
| `$90:86A9` `animation_step_direction_if_flag_2000` | 15,548 / 668 | not measured | to 8592; 753 runs left to the ROM at a call | not run |
| `$90:A6EF` `cuttable_grass_drain_pending_swaps` | 6,883 / 326 | not measured | to 8592 | not run |
| `$90:D55F` `palette_family_reload_queue_process` | 5,759 / 292 | not measured | to 8592; 1,158 runs left to the ROM at a call | not run |
| `$91:98EE` `alchemy_all_slots_frame_tick` | 6,919 / 290 | not measured | to 8592 | not run |
| `$8F:A463` `sub_8FA463` | 15,890 / 610 | not measured | to 8592 | not run |
| `$8F:A468` `sub_8FA468` | 284 / 15 | not measured | to 8592 | not run |
| `$8F:A471` `sub_8FA471` | 2,970 / 106 | not measured | to 8592 | not run |
| `$8F:A476` `sub_8FA476` | 1,895 / 66 | not measured | to 8592 | not run |
| `$8F:A47F` `sub_8FA47F` | 1,538 / 205 | not measured | to 8592 | not run |

Measured 2026-11-03 and, for the last seven rows, 2026-11-04/2026-11-05 (`run-stats.mts --stats`, `compare.mts --backend mesen,recomp --verbose`). `A` is dead after those two, so their control corrupts a WRAM result instead; `init_entity_pool` also leaves the bytes its `PHB` and `PEA` wrote below S, which G1 does not check and the replays do. The C path runs only
when the routine ends before the next stop that is not a DRAM refresh, with no IRQ possible (96 % of calls). The rest
run the ROM bytes compiled from the second instruction (`body=`, [game-rtl.md](game-rtl.md) §4b), which took the RNG's
interpreted instructions from 35,139 to 1,525 on 01. Each call that reaches its entry at a deadline, mostly in
the late-NMI single steps, still interprets that one first instruction. That one instruction per such call is now the largest interpreted item (about 82,000 on 01,
144,000 on 02). Instructions run as C count in neither tier: compiled fell from 209.1 M to 190.0 M on 01.


**Leaf bindings (2026-12-05).** The last 34 rows are bound through one generic helper (`hle_leaf`, the `SOE_LEAVES` table in
`src/soe_bindings.c`; [game-rtl.md](game-rtl.md) §4b), with brief proof only: each alone and all together keep replay 01 in
sync with the stored MesenCE run (`tests/replay_recorded.sh`, to key 8592), and `SOE_HLE_STATS=1` shows the C path ran. The
mutation control was not run per routine, and the count of the "ROM bytes" column is the interpreted fallback (no `first`
instruction yet). Candidates were every G1-VALID file whose asm has no push, pull, call, jump or block move and no `$21xx`,
`$42xx` or `$43xx` operand. Left out after a try, with the result: desync on 01 when bound alone: `spc700_stream_advance_bank_pointer`
(key 360), `sub_8CD44A` (420), `elevation_ramp_plane_project` (4080), `sub_8FAB0B` (3300), `sub_8FC7C4` (4620),
`elevation_plane_transition_gate` (3960), `animation_script_branch_if_elevation_threshold` (4020), `camera_deadzone_window_filter`
(2580), `animation_script_inc_duration_if_above_e96` (3900); abort (exit 134): `multipart_child_free_primary`,
`waypoint_node_release`, `anim_op_reset`, `anim_op_clear_stamina`, `sub_8E9B16`, `sound_or_event_queue_init`,
`projectile_entity_slot_link_init`, `alchemy_projectile_slot_array_clear`. In sync but never admitted on 01 (dropped):
`joypad_acknowledge_or_clear_buttons`, `ring_menu_load_icon_palette_attributes`, `animation_script_write_frame_duration`,
`animation_script_write_offset_82_byte`, `animation_script_loop_counter_branch`, `screen_shake_init_light_profile`,
`screen_shake_sync_window_coordinates` (7,228 calls, all with DB outside WRAM), `screen_shake_init_medium_profile`, three
`projectile_cluster_set_*`.


**Calls, pushes and I/O (2026-12-05).** The last 22 rows use the same helper with what it gained: C that calls ROM code
(`soe_call_rtl/rts`), pushes registers and reaches I/O registers (`soe_io_*`). See [game-rtl.md](game-rtl.md) §4b. Same brief
proof (alone and together in sync on 01, C path counted). "Left to the ROM at a call" counts runs whose callee yielded at the slice's
deadline: the ROM code finished them from behind the call, which the sync covers. Six of the rows never reach their end in C on 01
and stay "unproven". Left out after a try: `script_op_0c_set_flag` and `sub_8CD807` (key 420 and 3600: the script VM runs the opcode
a second time after the hand-over, not understood yet), `companion_dog_sniff_and_forage_timer_tick` (3 dead-stack bytes at
`$1FDD-$1FDF` from NMI 1710), `reload_families_when_a_script_changes_map_palett` and `entities_active_list_dirty_refresh` (desync
without the DB gate, never admitted with it).

## What it took

**In snesrecomp** (branches `spc-access-cycles`, `ppu-render-reads`, `aot-bus-exact` and `aot-resume`, each on the one before;
without them interpreted parts at 319 and native at NMI 1):

| Change | Why | Details |
|---|---|---|
| SPC700 port accesses on their own cycle, APU on the master clock | sound-driver handshakes took one poll more or less | [apu-port-handshake.md](imperfections/apu-port-handshake.md), [port-word-writes.md](imperfections/port-word-writes.md) |
| S-DSP per clock, SPC timers on their cycle | the driver reads ENDX/ENVX in tight loops | [dsp-timing.md](imperfections/dsp-timing.md) |
| DMA start/end alignment | NMI recognition after `$420B` | [dma-overhead.md](imperfections/dma-overhead.md) |
| H/V latch (`$2137`, `$213C/D`) and OAM/CGRAM reads during rendering | the attract demo's RNG seed reads them with the display on | [hv-counter-latch.md](imperfections/hv-counter-latch.md) |
| Bus-exact compiled code (`SNESRECOMP_EXACT_BUS=1`, which our `tools/regen.sh` sets) | compiled code was billed at code speed and checked the deadline once per block | [compiled-cycle-charges.md](imperfections/compiled-cycle-charges.md) |
| Compiled resume (`aot-resume`, `SNESRECOMP_AOT_RESUME=1`) | native share; with it, the beam, word-access and open-bus fixes | above, `docs/bugs-and-todos.md` §2 |
| Compiled RTI goes on at the popped PC under the scheduler; no `$4212` polling tick for bus-exact code | the NMI handler compiled | `docs/bugs-and-todos.md` §2 |

**In our frame driver** (`src/soe_frame_driver.c`): late NMI, NMI recognition, interrupt cost, DRAM refresh at
MesenCE's positions (also inside the NMI handler), the auto-joypad busy window, the short scanline and the beam
alignment after a long DMA ([imperfections/README.md](imperfections/README.md) has one file each).

**Still open:** the snesrecomp changes are not upstream yet ([upstream-access-timing.md](research/upstream-access-timing.md));
native share below 100 % (the list above: interpreter-only variants).

## How to measure

Here, with the recomp built ([testing.md](testing.md)):

```sh
node tools/compare/compare.mts mesen recomp <rom> \
  --replay tools/compare/replays/<replay>.mmo --regions wram --verbose --keep-going
```

That is the native column (`.mmo` or `.evsmv`; `SOE_MMO_FRESH=1` for a movie's lockstep run); the native share is `tools/compare/probes/tier-stats.mts <rom> <replay> <to>`. Headless
with no display or audio device (a locked Mac: the GL swap blocks, CoreAudio fails), run them with
`SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=disk SDL_AUDIO_DISK_OUTPUT_FILE=/dev/null`; the instruction counts are the
same as with real devices. For the interpreted one, run it with the environment from
`tools/compare/probes/interp.mts` (`allInterpretedEnv`). MesenCE's testrunner stops after 100 s of wall time unless
told otherwise; `tools/compare/mesen.mts` passes `--timeout=3600` since 2026-11-03 (earlier measurements of 01 ended
between keys 10,100 and 11,000 for that reason). History and lessons: [replay-sync.md](research/replay-sync.md),
[mesence-parity-lessons.md](research/mesence-parity-lessons.md).
