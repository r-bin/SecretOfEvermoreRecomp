# 11. PPU and CPU register fidelity

**Status:** draft, not opened (2026-12-03). Branch `round2/register-fidelity` in the local snesrecomp clone, seven commits
on main `11d58148` (12 files, +616/-32; rebased 2026-12-05 from `f970cbfb` without conflicts or changes, old tip
`round2-f970/register-fidelity`), not pushed. Kind: **sync** (CPU-side memories). It replaces the drafts
`round2/ppu-register-fidelity` (six PPU/register rules, review of 2026-12-01) and `round2/auto-joypad-enable` (the old
`round2-auto-joypad-enable.md`): the owner wants few PRs, and every commit is a register rule the hardware documents.

| Commit | Rule | Switch (`=0` turns it off) | Default |
|---|---|---|---|
| `9530fe45` | CGRAM stores 15 bits: bit 7 of a colour's high byte is not kept | `SNESRECOMP_CGRAM_15BIT` | on |
| `815b2df7` | PPU2's undriven bits (`$213B` bit 7 of the high byte, `$213C`/`$213D` high bits 1-7, `$213F` bit 5) read PPU2's open bus | `SNESRECOMP_PPU2_OPEN_BUS` | on |
| `61264cff` | `$4212` bits 1-5 read the CPU's open bus | `SNESRECOMP_HVBJOY_OPEN_BUS` (`=1` opts other hosts in) | on with the master-clock APU timeline only |
| `25dfdcf7` | The PPU sees the beam of each byte of a timed general DMA (start wait + 40-clock DRAM refreshes crossed) | `SNESRECOMP_DMA_BEAM` | master-clock timeline |
| `f0341d52` | A `$2122` write during rendering lands on the colour the PPU fetches (backdrop case only) | `SNESRECOMP_PPU_RENDER_CGRAM_WRITES` | beam hook |
| `e32247f0` | `$2118`/`$2119` writes outside vblank and forced blank are dropped; the address still advances | `SNESRECOMP_PPU_RENDER_VRAM_WRITES` | beam hook |
| `0d83bd0a` | A field's automatic joypad read is decided once, 128 clocks after its start: turned on later, the field has no read and `$4212` bit 0 stays 0 | part of `SNESRECOMP_HVBJOY_EXACT` | master-clock timeline |

Every rule that depends on the beam is gated like PR 6's rules (master-clock APU timeline / `g_ppu_beam_hook`), so
frame-model ports keep today's behaviour; replayed raster writes keep their effect.

## Which problem on main it fixes

- **Replay 04 (reset start):** the game turns NMI and the automatic read on together during line 226 of the first field. On
  main `$4212` bit 0 reads busy in that field, NMI 1's handler waits one more pass at `$80:8473`, NMIs 2-4 come 12, 22, 32
  clocks early and WRAM differs from key 2 (`$1FF2`, the interrupted address on the stack). With `0d83bd0a` it is identical.
- **The PPU rules** were done by our glue from outside, for DMA only (`src/soe_ppu_fixes.c`); a framework that has them does
  them for CPU accesses too, and the glue steps aside (`SOE_FW_*`, detected by `CMakeLists.txt`). Imperfection files:
  [cgram-read-open-bus.md](../imperfections/cgram-read-open-bus.md),
  [cgram-writes-during-rendering.md](../imperfections/cgram-writes-during-rendering.md),
  [vram-writes-during-rendering.md](../imperfections/vram-writes-during-rendering.md),
  [vblank-flag-at-access.md](../imperfections/vblank-flag-at-access.md),
  [mmo-reset-start.md](../imperfections/mmo-reset-start.md).

## Hardware references

fullsnes (CGRAM 15 bits; "PPU2 open bus"; `$4212` bits 1-5 not used; VRAM only in vblank / forced blank; 40-clock DRAM
refresh near H 538) and anomie's `regs.txt` / timing notes (open bus bits, CGRAM access during rendering, automatic read
start at about H 32.5-95.5 of line 225). Two numbers are not given to the clock by any document and were checked against
MesenCE 2.2.1: the automatic read's busy flag rising 128 clocks before the decision with a 4352-clock length (anomie: 4224),
and that a DMA byte exactly at a refresh slot's boundary waits too. The commit messages say so.

## Tests, no ROM needed (snesrecomp root)

```sh
pytest tests/test_beam_events.py          # 24 passed (incl. -k register_fidelity, dma_beam_refresh, exact_rules)
CC=cc bash tests/run_c_tests.sh           # "register fidelity PASS" (every switch on, then each off), dma_beam_refresh,
                                          # beam events, hvbjoy_refresh
```

`tests/ppu/ppu_register_fidelity_test.c` sets each switch explicitly; `hvbjoy_refresh_test.c` covers the busy flag and the
read on both sides of the decision point, the `$4200` write's clock and its reset on rebase (`SnesInit`, `RtlReset`,
snapshot loads and rollbacks forget `autoJoyEnableClock`); `dma_beam_refresh_test.c` runs a 16-byte DMA across line 10's
refresh point, on and off. On macOS `run_c_tests.sh` also stops on main (sha256 link, `recomp-net` lobby section), see
[09-native-region-paced.md](09-native-region-paced.md).

## Review findings answered (2026-12-01)

- *`$4212` open bus on for every host:* now only with the master-clock timeline, whose code keeps the CPU's open bus per
  access; other hosts opt in.
- *`autoJoyEnableClock` never reset:* `snes_rebase_master_clock` forgets it on init, reset, snapshot load and rollback.
- *Title vs scope of the late-enable rule; `$4218`-`$421F`:* the commit now decides the whole read once (latch, shift
  counters, multitap words, busy flag); with two plain pads `$4218`-`$421F` still answer the live pad, as `joypad.c` keeps it.
- *Auto-joypad is not a PPU rule; separate draft:* folded into this one PR on purpose (owner: few PRs), doc here.
- *Refresh constant fitted to one emulator:* derived from the 8-clock slot grid; the one tie measured on MesenCE is named.
- *No test for the DMA beam; test not forcing its switch; tests not in `run_c_tests.sh`:* added.
- *Only one rule documented; no hardware references; reproduction needs the game:* this file.
- *Nits:* `ppu2OpenBus` stays out of the savestate on purpose (a bus latch the next read refills; in the rollback residue).

## Doubts

- The CGRAM-write rule is partial: with a sub screen layer on it still writes the CPU's address (a TODO in `ppu.c`).
  Replay 05's Mode 7 fade (keys 2,992-3,065) is such a case; our glue covers that DMA itself (branch `r2glue/cgram-sub-screen`,
  unverified as of 2026-12-03).
- Measured on one game.

## PR title

PPU and CPU register fidelity: 15-bit CGRAM, open-bus bits, render-time CGRAM/VRAM writes, DMA beam, late auto-joypad enable
