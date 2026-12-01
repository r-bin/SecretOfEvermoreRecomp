# Round 2: No Automatic Joypad Read in a Field Where It Was Turned On Late

**Status:** draft 2026-11-30, local branch `round2/auto-joypad-enable` in the snesrecomp clone (`a05ace43`, on main
`f970cbfb`), not pushed. It could join `round2/frame-driver-leftovers` (the same family as PR 6) if that one opens.

## Title
Skip a field's automatic joypad read when $4200 turned it on too late

## PR text
MesenCE decides 128 clocks after a field's automatic joypad read starts whether it runs
(`InternalRegisters::ProcessAutoJoypad`, step 1). If `$4200` bit 0 is off there, there is no read in that field and `$4212`
bit 0 stays 0, even when the game turns the bit on a moment later. snesrecomp's `$4212` (`SNESRECOMP_HVBJOY_EXACT`) looked only
at the bit as it is at the read, so a game that turns on NMI and the automatic read together during vblank saw the read busy
and waited in its loop where MesenCE does not.

The Snes keeps the clock of the `$4200` write that turned the read on (`autoJoyEnableClock`, outside the savestate blob; 0 means
on since before any field), and HVBJOY bit 0 is busy only if that clock is before the decision point. Test:
`tests/dma/hvbjoy_refresh_test.c` (enable 1 clock before and at the decision point).

## Which problem on main it fixes
Secret of Evermore's replay `04-newgame-flowers.mmo` starts from a reset of a running console, with FastROM already on. The game
then turns NMI and the automatic read on during line 226 of the first field. On main its NMI 1 handler loops once more at
`$80:8473` (`BIT $4212`, `BNE`): NMIs 2, 3, 4 come 12, 22, 32 clocks before MesenCE's (`tools/compare/probes/nmi-clocks.mts`),
and the interrupted address on the stack (`$7E1FF2`) differs from key 2. The power-on replays turn the read on elsewhere and
never meet it.

## Before / after (MesenCE 2.2.1, every NMI)
| Build | 04, WRAM VRAM CGRAM OAM SRAM |
|---|---|
| main + glue reset takeover + `round2/ppu-register-fidelity` | differs from key 2 (`$1FF2`) |
| the same + this branch | identical through key 2,000 (full run: see mmo-reset-start.md) |

Replay 01 (the gate) with this branch on main: see the Gate section below.

## How to reproduce
Build the glue against the branch (`SNESRECOMP_ROOT=<worktree>`, runtime only, no regen), then
`node tools/compare/probes/nmi-clocks.mts <rom> tools/compare/replays/local/04-newgame-flowers.mmo 6 <exe>` and
`node tools/compare/compare.mts mesen recomp:<exe>=<rom> --replay tools/compare/replays/local/04-newgame-flowers.mmo --regions wram,vram,cgram,oam,sram --verbose --frames 2000`.
`pytest tests/test_beam_events.py -k exact_rules` in snesrecomp: 3 passed.

## Gate
Pending: replay 01 native and interpreted with this branch.
