# 9. S-DSP state in sync: voice power-on, shared audio RAM at the access cycle

**Status:** draft, not opened (2026-11-30). Branch `round2/dsp-voice-fidelity` in the local snesrecomp clone, three
commits on main `f970cbfb`, not pushed. Kind: **sync** (the S-DSP side only; WRAM, VRAM, CGRAM, OAM and SRAM were already
identical on main).

| Commit | What |
|---|---|
| `39445be1` | Start each S-DSP voice with BRR offset 1 after reset |
| `eb9b4dfe` | Meet the S-DSP at the access cycle on every SPC700 RAM access |
| `bbdb176e` | Land SPC700 writes on the S-SMP's cycle, not the core's access number |

## Which problem on main it fixes
On plain main, with our glue, MesenCE 2.2.1 and the recomp differ in the S-DSP's state (`compare --sound`), and on some
replays in audio RAM and the S-DSP registers. The CPU side never sees it. Two causes:

1. **BRR offset at power-on** ([../imperfections/dsp-brr-offset-reset.md](../imperfections/dsp-brr-offset-reset.md)):
   every voice holds 0 until its first key-on, a reference S-DSP 1. Keys 1-320 of every replay from power-on. Our glue
   now sets the power-on value itself, so main is in sync here without the PR; the commit makes the glue's lines
   unnecessary.
2. **Audio RAM shared at the wrong clock** ([../imperfections/dsp-endx-read.md](../imperfections/dsp-endx-read.md)): the
   SPC700 core runs an opcode whole at its first clock. Plain RAM accesses did not run the per-clock S-DSP to their cycle
   (only `$F3` and the timers did), and a write after an S-SMP idle cycle took the core's access number, a cycle or two
   early. The S-DSP then decoded BRR bytes the S-SMP had not stored yet, and the driver's ENDX reads saw a sample end that
   had not happened on MesenCE. Not fixable from the glue: it is inside `spc.c` and `apu.c`.

## PR text

> **Title:** S-DSP: voices start with BRR offset 1; SPC700 RAM accesses meet the per-clock S-DSP on their own cycle
>
> The per-clock S-DSP (`dsp_clock.c`) is stepped beside the SPC700 core, which runs an opcode whole at its first clock.
> Accesses to `$F3` and the timers already bring the S-DSP to the access's own cycle first (`apu_dspTo`). This does the same
> for plain audio RAM, which the S-DSP also reads (BRR samples, the directory, the echo buffer) and writes (echo):
>
> - `apu_cpuRead` / `apu_cpuWrite` run the S-DSP to `accessCycle` before a RAM access.
> - `spc_write` maps a write to the S-SMP's cycle (`spc_hwWriteCycle`), as `spc_hwCycle` does for some reads. The core has
>   no idle cycles, so a write after one was early: PUSH, CALL, PCALL, TCALL, BRK, the indexed and indirect stores,
>   read-modify-writes on dp+X and (X),(Y), TSET1/TCLR1, MOV1 m.b,C, and INCW/DECW's low byte (written before the high
>   byte is read).
> - `dsp_clockReset` gives each voice BRR offset 1, the value key-on sets, which a reference S-DSP holds from power-on.
>
> Tests: `tests/audio/apu_ram_dsp_timing_test.c` (six stores against the S-DSP's echo read at every cycle of the opcode, and
> an S-DSP echo write against an SPC700 read; also in `run_c_tests.sh`), `tests/audio/dsp_clock_voice_test.c` (the voice
> after reset). Measured on Secret of Evermore against MesenCE 2.2.1: audio RAM, S-DSP registers and S-DSP state identical
> at every NMI on all replays we have from power-on (before: up to 81 keys of ARAM and hundreds of keys of S-DSP state).

## Before and after
Native, MesenCE 2.2.1, compared at every NMI (`--verbose --keep-going`). "Before" is plain main `f970cbfb` without our
glue's BRR fix (2026-11-29, `out/compare/main-native/`). "After" is the branch with our glue (`r2glue/dsp-voice-fidelity`).

| Replay | Region | Before | After |
|---|---|---|---|
| 01-no-inputs-1-loop (8,592) | ARAM, S-DSP registers | identical | identical |
| | `sound` | 325 keys: 1-320, 2671, 2746, 2786, 2815, 3105 | identical |
| | WRAM, VRAM, CGRAM, OAM, SRAM | identical | identical |
| 02-new-game-to-flowers (23,756) | ARAM | 81 keys from 18504 | identical |
| | S-DSP registers | 77 keys from 18503 | identical |
| | `sound` | 579 keys from 1 | identical |
| | WRAM, VRAM, CGRAM, OAM, SRAM | identical | identical |
| 02-newgame-boy-available, local (to 6,400) | ARAM | 5990 | identical |
| | `sound` | 1-320, 653, 703, 1019, ... | identical |
| 03-intro-to-thrax-dies-at-magmar (to 1,700) | ARAM, S-DSP registers | from 1040 / 1039 | identical |
| | `sound` | 1-320, 769, 977, 1026, 1038-1055, ... | identical |

Steps on the way: with only `eb9b4dfe`, replay 01 was identical to 3,200 and 02's ARAM and S-DSP registers to the end;
02's `sound` still differed at 19547-19549 (voice 0's samples during a `MOV [dp]+Y,A` sample upload), which `bbdb176e`
fixes.

Not every key was compared in the runs the heat governor paused: 01 compared 8,586 of 8,592 keys, 02 23,751 of 23,756,
02-boy 6,396 of 6,400 (a key one side lacks is skipped; runs it did not pause compared every key). Which side drops them
is not known.

Upstream tests on the branch: `pytest tests/test_dsp_clock_voice.py tests/test_dsp_clock_snapshot.py
tests/test_apu_ram_dsp_timing.py tests/test_dsp_capture.py tests/test_audio_producer_pacing.py tests/v2 -k "apu or spc or
dsp or audio"` 27 passed; `tests/audio/apu_native_test.c` (both executors), `apu_port_guest_time_test.c`,
`spc_div_addw_test.c` pass.

## How to reproduce
1. snesrecomp worktree on `round2/dsp-voice-fidelity`; this repository on `r2glue/dsp-voice-fidelity`; build against it
   (runtime only: no regen needed).
2. `node tools/compare/compare.mts mesen recomp:build/SecretOfEvermoreSNESRecomp=<rom> --replay
   tools/compare/replays/02-new-game-to-flowers.mmo --regions wram,aram,dsp,sound --verbose --keep-going`.
3. To see the timing per access: apply [09-sdsp-diagnostics.patch](09-sdsp-diagnostics.patch) to the framework, rebuild,
   and run `tools/compare/probes/aram-steps.mts` (writes to audio RAM) or `DSP_STEPS=1 tools/compare/probes/dsp-reads.mts`
   (`$F3` accesses) at a key: both print the S-DSP step each access meets, MesenCE minus recomp, by opcode.

## Doubts
- Reads after an S-SMP idle cycle (for example `MOV A,!abs+X`) still take the core's access number. No replay shows a
  difference from it, and every `$F3` read probed met the same S-DSP step on both sides.
- The write cycles of PCALL, TCALL, BRK, the (X),(Y) operations, TSET1/TCLR1 and MOV1 m.b,C come from the S-SMP's
  documented cycle order; Evermore's driver does not use them in the windows probed, so only the C test checks them.
- Measured on one game.
