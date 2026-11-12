# 8. Region-paced code: I/O accesses and jump tables stay compiled

**Status:** draft, not opened (2026-11-12). Kind: **performance only**, like 4: no emulated state changes; more of the
game runs compiled.

Branch: `compiled-io-main` in the fork (local, not pushed), one commit `aa2bb2ec` on main `80a41241`; on `develop` as the
merge of that branch (`compiled-io-develop`, `d8bb35c2`, is the same change on the old `develop`).

## What it changes

Region-paced emission (#250/#251) hands an instruction to the interpreter whenever it might reach an I/O register
(`mmio_guard`), whenever it is a resolved `JMP`/`JSR (abs,X)` jump table, and hands a whole body over when S is at `$1FFB`
or above at entry. The handback works (the scheduler interprets that one instruction and resumes compiled at the next,
PR 4), so it cost only native share: on Evermore 94 % of all interpreted instructions were these handbacks (replay 01:
3,357,152 of 3,562,685), mostly the SPC upload loops (`cmp $2140`), the NMI handler's register writes and the field loop.

1. **I/O stays compiled.** A guarded instruction whose body is straight-line data access runs compiled inside the window
   the interpreter opens around its own opcodes (`interp_bridge_aot_io_begin` / `_end`, `CpuAotIoBus` in `cpu_state.h`):
   the clock stays at the instruction's start, each transfer adds to `s_interp_bus_master` and tells the devices its lead
   (`bridge_note_access`), word accesses are claimed and split as `interp816_readWord` / `_writeWord` do, and the bridge
   drives the APU as for an interpreted opcode (`g_interp_apu_driving`). The instruction's clocks are charged once, at its
   end. Stack operations and 16-bit read-modify-writes keep the interpreter (a stack in the I/O window is no game's; the
   interpreter writes an RMW word high byte first).
2. **Resolved (abs,X) jump tables.** The body switches on X and reads no pointer, so the two pointer bytes (program bank,
   abs+X) are charged at their region speed; the fallback lines (index outside the table) stay unpaced.
3. **Prologue.** It falls back only when its plain reads of the paired return frame (`_entry_s + 1` to `+ _hrv`) reach the
   I/O window, not for any S at `$1FFB` and above: every stack instruction keeps its own guard.

## Why each part is needed

| Part | Without it (replay 01) | Trap found on the way |
|---|---|---|
| 1 | 2.7 M instructions interpreted | With the bridge not driving the APU, every `$4212` read added the legacy 64-clock beam step: the field grid slipped by 64 clocks at NMI 2 (the refresh point moved). Syncing the beam at the window's start is wrong too: the beam may already be ahead (a beam synced to an earlier clock rebases without moving H) |
| 2 | 0.64 M interpreted | The table read appears only on the fallback lines; counting them made every site "unmodeled" |
| 3 | about 0.19 M interpreted (`$8E:E508-E567` at the top of the stack) | — |

## Evidence

Secret of Evermore, this repository's `develop` with `framework/snesrecomp.patch` plus this commit, fresh regen, Apple M4:

| Replay | Against the stored MesenCE run | Native vs all-interpreted | Native share | Speed (with stats) |
|---|---|---|---|---|
| `01-no-inputs-1-loop` | in sync through key 8592, 144 checkpoints | identical through NMI 2000 | 94.06 % → **99.51 %** | 447 → 471 frames/s |
| `02-new-game-to-flowers` | in sync through key 23756, 396 checkpoints | not run | 92.43 % → **99.40 %** | 349 frames/s |

After `framework/snesrecomp.patch` was regenerated from the fork's `develop` (merge `288b7e88`): fresh regen, `ctest` 8/8 (both
replays, plain and widescreen).

Upstream's `tests/v2/test_region_pacing.py`, `test_region_pointers.py`, `test_instruction_block_deadline.py`,
`tests/test_timing_generation_identity.py`: 37 passed on `compiled-io-main` and on `develop`.
`test_mmio_or_unmodeled_instruction_falls_back_before_charge` lost its `lda $2140` case; the new
`test_possible_mmio_access_stays_compiled_on_the_io_bus` and the executed harness (the I/O case now runs compiled on a counting
bus) replace it.

What is left interpreted on 01 (0.49 %): the first instruction of each bound C routine reached at a deadline (about 0.2 M; a
resume entry at the HLE stub broke sync at NMI 362, because some of our hooks sit inside a routine, so that fix belongs in
our glue), `mvn`/`mvp` (about 0.07 M), `jml [$0125]` and `rti` in the NMI path, the 40,493 stack and RMW-word guard sites.

## Doubts

- Measured on one game. The I/O window reuses the interpreter's bus functions, so a device that reads interpreter state
  beyond the lead and `g_interp_apu_driving` would see a difference; none does in snesrecomp today.
- The executed fixture checks the window's contract with a counting bus, not the real bridge.

## PR title

Region-paced code: compile I/O accesses and (abs,X) jump tables with the interpreter's bus timing
