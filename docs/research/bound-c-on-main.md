# Bound C on plain snesrecomp main (2026-11-30)

Can bound C raise the native share on plain upstream main (f970cbfb, no framework patch)? What is the ceiling?
Measured on replay 01 (8,592 NMIs). "Native" here is (compiled + C) / all instructions. The C count is the ROM
instructions the cost walk (`src/soe_cost.c`) walked for the C path: those are the instructions the C ran instead.
Tier counts need snesrecomp's `round2/tier-stats` (tooling, never a PR); the measuring build is main + frameless
entry (off unless `SNESRECOMP_AOT_FRAMELESS=1`) + tier stats.

## Results

| Build | compiled | interpreted | as C | tier native | (compiled + C) / all |
|---|---|---|---|---|---|
| main, glue before | 24.16 M | 39.29 M | 61.22 M | 38.08 % | 68.5 % |
| main, glue after (this note) | 26.28 M | 36.89 M | 61.49 M | 41.60 % | 70.4 % |
| main + frameless entry, glue before | 56.37 M | 3.56 M | 64.73 M | 94.05 % | 97.1 % |
| main + frameless entry, glue after | 56.39 M | 3.53 M | 64.73 M | 94.10 % | 97.2 % |

Most of the C count is the two NMI waits (`wait_for_nmi` 4.47 M passes, `field_spare_time_loop` 0.73 M passes): the
game spins there, so the share with C flatters. The tier column is the honest measure of the compiled code.

Sync gate on the plain-main build (glue after): replay 01, regions wram, vram, cgram, oam, sram, identical at all
8,592 keys native and `--interpreted`. `SOE_HLE_MUTATE=1` differs at key 4, so the replay still catches a wrong C.

## (a) Why bound routines' instructions still run interpreted

Three causes, the first two fixed in the glue:

1. **A helper's yield lost every frame above it.** A generated hle stub clears its own recomp-stack slot
   (`cpu_take_tailcall_return_context(NULL, NULL)`). Main's compiled resume (#296) rebuilds the abandoned frames
   by walking those slots from the yielding one (`aot_resume_walk`), and stops at the first empty slot. So when a
   helper yielded (a deadline at the entry, or the fallback that runs the first instruction and yields at `body`),
   no frame was recorded: the routine's caller and all frames above it ran interpreted to the next slice.
   Fix (`own_frame` in `src/soe_bindings.c`): before a yield the helper gives its slot the frame a generated
   prologue would have recorded, only when the machine proves which: a JSL (JSR) to this routine left the return
   frame at S + 1 and the caller said so (`host_return_valid`), or, for an hle point inside a routine (loop heads,
   the JSLs of `per_frame_field_tick`, the spawn step), the frame below the stub is the one that tail-transferred
   to it and the swallowed tail context still names it. Replay 01: 46,038 yields with a call frame, 17,872 with a
   tail frame, 17,593 without (left as before). `SOE_HLE_FRAMES=0` turns it off.
2. **A deadline at an hle point resumes interpreted.** An hle point has no compiled resume case, so the scheduler
   interprets from it, and the frame record for it is consumed at the first instruction. Most such deadlines were
   DRAM refresh stops that the C passes had just crossed (`fits()` allows that). The first instruction is
   registers and WRAM only, so it may cross a refresh stop as the C does: the helper runs it and yields at `body`,
   which has a resume case (27,939 times on replay 01). `SOE_HLE_FIRST_ACROSS=0` turns it off.
3. **Not fixable in the glue: frames lost elsewhere.** A record holds one exact PC. After a compiled instruction
   hands back to the interpreter (MMIO, the multiplier, a pointer it cannot preview) or a slice stops after the
   resumed frame returned, the rest of that routine and its callers run interpreted. Frameless entry (round2,
   `SNESRECOMP_AOT_FRAMELESS=1`) enters compiled code at any instruction and closes this: 41.6 % to 94.1 %.
   Yields that land exactly on an hle point (the spare-time loop head `$8F:9821`, `$80:858F`) stay interpreted on
   main for the rest of the field: about 3.5 M instructions on replay 01.

## (b) Interpreted hot spots that have reconstructed C

`SOE_PC_COUNTS=<file> SOE_PC_COUNTS_INTERP=1` (with `SOE_BANK_STATS=1`) counts only interpreted instructions per PC.
Grouped by routine (everscript's ROM map), replay 01 on main before the fix: 37.6 M interpreted, 13.5 M (21 % of
all instructions) in routines that have a reconstructed C file. The biggest:

| Routine | Interpreted | C | Bindable on main? |
|---|---|---|---|
| `field_spare_time_loop` | 3.54 M | bound | Already bound; interpreted after a deadline at its loop head (cause 3) |
| `sub_8FA463`..`sub_8FA47F` (map_tile_collision_probe) | 3.03 M | `8F/8FA47F_map_tile_collision_probe.c` | Not yet: the multiplier through `IO8`, no `SOE_AT` marks; interpreted after the multiplier hand-back |
| `apu_wait_ready_timeout` | 1.93 M | `8C/8C81D4_...` | No: APU port I/O |
| `memory_block_copy_indirect_words` | 0.75 M | `90/90D34C_...` | Candidate: marks, no calls; reads the multiplier through `ABS16(r, 0x4202/0x4216)`, which `soe_bus` does not route (aborts) |
| `spc700_ipl_bootloader_handshake_block` | 0.61 M | `8C/8C805C_...` | No: APU port I/O |
| `vram_tile_lru_queues_reset` | 0.26 M | `80/808F8C_...` | No marks |
| `script_entity_operand` | 0.25 M | `8C/8CEC8E_...` | Calls asm (`soe_call`) |
| `anim_record_check_script_ref_matches` | 0.19 M | `90/908139_...` | Calls asm, no marks |

No new routine was bound in this round. The two with the most interpreted code are interpreted because of the
multiplier hand-back inside them; their C would need the multiplier routed to the hardware registers (as
`soe_multiply` does for the raycast) and the probe also needs marks, which is a change in everscript-vscode's
`reconstructed-c/` (never edited here). Binding only helps where a routine is entered by a call: code that runs
interpreted because a resume landed in its middle never reaches the helper.

## (c) Ceiling

- **Main alone:** about 41.6 % compiled tier (70 % with C) on replay 01 after this fix. Binding the two multiplier
  routines would add at most about 3.8 M instructions (6 % of all) as C. Everything else that stays interpreted
  needs a framework change (cause 3).
- **Main + frameless entry (the native-share PR):** 94.1 % compiled tier, 97.2 % with C. The rest is mostly APU
  port loops (`$8C:81C6`/`$8C:81C9`, the SPC upload) and the NMI handler's I/O, which compiled I/O (old PR 8)
  covered: that gave 99.5 % before.

## How to reproduce

```
SNESRECOMP_ROOT=<snesrecomp at round2/frameless-entry-measure>  # main + frameless (off) + tier stats
node tools/compare/probes/run-stats.mts <rom> tools/compare/replays/01-no-inputs-1-loop.mmo --exe <exe> --stats
SOE_HLE_FRAMES=0 SOE_HLE_FIRST_ACROSS=0 ...   # the glue before
SNESRECOMP_AOT_FRAMELESS=1 ...                 # with frameless entry
SOE_BANK_STATS=1 SOE_PC_COUNTS=<file> SOE_PC_COUNTS_INTERP=1 ...   # interpreted instructions per PC
```
