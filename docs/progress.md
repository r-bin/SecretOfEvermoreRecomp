# Progress: Replays Against MesenCE

How much of each committed replay plays exactly as MesenCE 2.2.1 plays it, at every NMI from power-on, every byte, nothing
copied in or masked. Measured 2026-11-07 on `develop` with `framework/snesrecomp.patch`, to the end of each replay; since 2026-11-11
the build generates with upstream's region-paced code plus our resume (PR 4): sync rechecked, native 94.05 % (01) and 92.43 % (02);
since 2026-11-12 I/O accesses and jump tables stay compiled too (PR 8): 99.51 % (01) and 99.40 % (02), both still in sync (these four
figures are the tier statistic, compiled against interpreted, with instructions run as C in neither; the column below counts C as native)
(`node tools/compare/full.mts`, native and `--interpreted`, the picture with `--fade`; `tools/compare/probes/run-stats.mts --stats`). How to reproduce:
[testing.md](testing.md).

## The goals at a glance (2026-12-05)

A rating of how far each goal of [roadmap.md](roadmap.md) is reached, 0 = not started, 10 = done as the roadmap defines
it. It is a judgement from the measurements on this page and the sources named; rate again when a row's evidence changes.

| Goal | Rating | Where it stands | What is missing |
|---|---|---|---|
| **WRAM sync** (identical to MesenCE, clock for clock) | **9/10** | Replays 01 and 02 (and the local 05, 06, 07) identical at every NMI in WRAM, VRAM, CGRAM, OAM, SRAM, ARAM, S-DSP state and the picture (below) | The ENDX read on 02 from NMI 18,503 ([imperfections/dsp-endx-read.md](imperfections/dsp-endx-read.md)); the sample stream is not compared; it holds only on the framework patch |
| **100 % native** (nothing in the interpreter) | **9/10** | 99.70 % of replay 01 compiled or C, 99.51 % compiled alone ([roadmap.md](roadmap.md) §6) | 74 interpreter-only variants, the first instruction of bound routines, block moves; on plain upstream main without our PRs 41.6 % ([research/bound-c-on-main.md](research/bound-c-on-main.md)); PRs 9-12 pushed, not opened ([pr/README.md](pr/README.md)) |
| **100 % C** (every routine as readable reconstructed C) | **1/10** | 19 routines bound and proven of 1,448 recorded running (1.3 %); they run 53.7 % of replay 01's instructions, mostly the two NMI waits; the plan exists ([c-port.md](c-port.md), [todo/readable-c.md](todo/readable-c.md)) | Generated glue, C calling ROM code, bus access for C (P1), then the hot set and every subsystem |
| **The whole game proven** | **2/10** | About 9 minutes of play in sync: power-on through the attract demo, a new game to Prehistoria | Milestone checks, a full-game recording checked by events, one synced replay per act ([roadmap.md](roadmap.md) §3) |
| **Tests and CI** | **4/10** | `ctest`: tool tests, reset, save state, replays 01 and 02 against stored MesenCE runs | No CI on push; native against interpreted and the runtime tripwires not yet standing checks ([roadmap.md](roadmap.md) §4) |
| **Upstream** (our framework changes in snesrecomp) | **5/10** | PRs 1, 2, 6 and 7 merged; 3 obsolete; 4 open; 5 changes requested | PRs 5, 9, 10, 11, 12 pushed to the fork, not opened (owner's OK) |
| **Mods and player features** | **5/10** | Six mods built in (`mods/preloaded/packages/`): widescreen, adaptive HUD, convenience, practice cheats, debug overlay, combat RNG; save states | Rewind, "all mods off equals vanilla" as a test ([roadmap.md](roadmap.md) §10) |
| **First release** | **1/10** | `release.yml` and the package script exist | License and copyright not settled, never built or tested on Windows or Linux, no player README, no tag ([roadmap.md](roadmap.md) §1, §5) |

**Overall: 5/10.** The core of a recomp, a native build that plays exactly as the reference emulator, is nearly done
(sync and native share 9/10 each). The third goal, readable C, has only begun (1/10), and nothing is released or proven
beyond 9 minutes of play.

## Replays

| Replay | NMIs | WRAM, VRAM, CGRAM, OAM, SRAM | ARAM | S-DSP registers | S-DSP state | Picture, MesenCE's brightness rule | Native |
|---|---|---|---|---|---|---|---|
| `01-no-inputs-1-loop` | 8,592 | **identical at every NMI** | **identical** | **identical** | **identical** | **identical at every NMI** | 99.70 % |
| `02-new-game-to-flowers` | 23,756 | **identical at every NMI** | **identical** | **identical** | **identical** | **identical at every NMI** | not measured |

Native and all-interpreted runs give the same result in every memory and sound column (the picture with `--fade` was measured
native only).

**2026-12-03 (round 2):** the rows above are measured on main `f970cbfb` + `framework/snesrecomp.patch` = PRs 09, 10, 11 and
#281 ([pr/round2-progress.md](pr/round2-progress.md)): every memory, ARAM and the S-DSP included, identical at every NMI; the
picture with `--fade` still differs in a few frames that plain main has too. Native here is the tier statistic.

**2026-12-05:** the picture too, on every NMI of both replays (and of the local 05, 06, 07): PR 12 sends 16-bit VRAM stores
through the byte path so the raster journal sees them, and compare runs keep the hardware's sprite limits
([imperfections/picture-with-equal-memory.md](imperfections/picture-with-equal-memory.md)).

**Columns**
- **S-DSP state:** output samples, voices, envelopes, BRR buffers and echo, once per NMI; not the audio stream.
- **Picture:** the 224 rendered lines, pixel for pixel, with brightness scaled as MesenCE scales it (`--fade`; play keeps
  snesrecomp's rule, see below).
- **Native:** instructions that ran compiled or as C, not in the interpreter. 19 routines are bound to reconstructed C; 18 of
  them take their C path on these replays (`anim_start_record` falls back to compiled bytes). Per routine: `run-stats.mts --stats`.

**What differs, and why**
- **S-DSP state at NMIs 1-320** on both (fixed in our glue 2026-11-30, the columns above predate it): the boot and the
  Squaresoft logo, which plays no sound. Until a voice is first keyed on (the intro's music, loaded right after NMI 319) its
  BRR offset was 0 here and 1 on MesenCE; the glue now sets the power-on value 1
  ([imperfections/dsp-brr-offset-reset.md](imperfections/dsp-brr-offset-reset.md)).
- **S-DSP state at single NMIs later, and replay 02's ARAM and S-DSP registers from NMI 18,503:** a voice's end flag (ENDX,
  `$7C`) reads differently. At the single NMIs a clock early; on 02 from 18,503 the read is on the same clock on both sides and
  voice 7 reaches its sample end only in snesrecomp's S-DSP. Open ([imperfections/dsp-endx-read.md](imperfections/dsp-endx-read.md)). The CPU side never sees it: WRAM stays identical.
- **Picture with snesrecomp's own brightness rule:** one 5-bit step apart during fades. snesrecomp rounds as bsnes does, MesenCE
  truncates; with MesenCE's rule nothing else differs ([imperfections/fade-rounding.md](imperfections/fade-rounding.md)).

**What this proves and what not:** about 9 minutes of play, from power-on through the attract demo, and from a new game to
Prehistoria. The whole game is not proven. Earlier measurements, on the replays of 2026-11-05 (now local, outside git):
[progress-internal.md](progress-internal.md).
