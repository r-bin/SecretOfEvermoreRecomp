# Round 2: perfect sync and ~100 % native

Goal (owner, 2026-11-30, restated 2026-12-03): the recomp plays every replay exactly as MesenCE does — **every memory
identical at every NMI** (WRAM, VRAM, CGRAM, OAM, SRAM, ARAM, S-DSP registers and state) — with **~100 % of
instructions native** (compiled, or bound C). On upstream snesrecomp `main` where possible; what main cannot do goes
into as few `round2/*` PR branches as possible. Mode 7 and HD Mode 7 are checked too.

This file is the running log. Newest state first in each table; details stay in the PR docs and imperfection files.

## Where things are

| What | Where |
|---|---|
| snesrecomp PR branches (local, not pushed) | `round2/native-region-paced`, `round2/dsp-voice-fidelity`, `round2/register-fidelity`, plus the open `round2/brightness-rule` (#281) |
| Combined framework | snesrecomp `round2/develop` = `origin/main` `f970cbfb` + the PR branches |
| Recomp glue | branch `integrate` (merges the six `r2glue/*` branches); built with `SNESRECOMP_ROOT=<round2/develop worktree>` into `build-dev` |
| PR texts | [README.md](README.md): [09](09-native-region-paced.md) native-region-paced, [10](10-sdsp-sync.md) S-DSP sync, [11](11-register-fidelity.md) register fidelity, [05](05-brightness-rule.md) brightness (#281) |

## PR set

| Branch | What | Needed for | State |
|---|---|---|---|
| `round2/native-region-paced` | compiled I/O, (abs,X) jump tables, top-of-stack prologue; opt-in frameless entry | native share (main alone: ~38-42 % compiled, ~70 % with C) | review 2026-12-01: 2 blocking, fixes in progress |
| `round2/dsp-voice-fidelity` | BRR offset 1 after reset; SPC700 RAM accesses meet the S-DSP on their own cycle | ARAM, S-DSP registers and state | review: should-fix (reads, register writes, cost); fixes in progress |
| `round2/register-fidelity` | PPU/CPU register rules (15-bit CGRAM, PPU2/$4212 open bus, DMA beam per byte, CGRAM/VRAM write rules) + late auto-joypad enable | WRAM/VRAM/CGRAM on 04 (reset start) and later | review: should-fix (docs, tests, reset of the enable clock); fixups in progress |
| `round2/brightness-rule` (#281) | MesenCE's truncating brightness as an option | the picture only (fades) | open upstream, shader fix done |

## Sync on the combined build (`build-dev`, native)

Run 2026-12-01 (`compare.mts --full --picture --sound`, every key). "—" = identical at every NMI.

| Replay | NMIs | WRAM/VRAM/CGRAM/OAM/SRAM | ARAM, S-DSP, sound | Picture | Native |
|---|---|---|---|---|---|
| 01-no-inputs-4m | 14,424 | — | — | fades only (no #281 in build) | ? |
| 01-no-inputs-1-loop | 8,592 | — | — | fades only | ? |
| 02-new-game-to-flowers | 23,756 | **WRAM parts at 17,109** (regression: was identical) | parts at 17,111 | fades + after 17,109 | ? |
| 04-newgame-flowers | 25,923 | — | — | fades only | ? |
| 05-flowers-from-state | 8,434 | CGRAM 2,992-3,065 (Mode 7 flight start) | — | fades | ? |
| 06-flowers-raptors | 4,683 | — | — | fades | ? |
| 07-alchemy-boy-dog-from-state | 4,446 | — | — | 3 keys | ? |
| 03-intro-to-thrax-dies-at-magmar | 75,966 | not run: harness error "mods: plan rejected: cannot publish mod state" | | | |

Mode 7 / HD Mode 7: passed on plain main 2026-12-01 (02 flight NMIs 19,534-20,199, 05 2,992-3,657); to recheck on
the final combined build.

## Open work

1. Finish the review fixes on the three PR branches (2026-12-01 review, interrupted).
2. 02-new-game-to-flowers: find which branch parts WRAM at 17,109 and fix it.
3. 05: CGRAM 2,992-3,065 at the Mode 7 flight start.
4. 03: harness mod-staging error, then a full run.
5. Native share per replay on the combined build.
6. Mode 7 + HD Mode 7 on the final build.
7. Rebuild `round2/develop`, regenerate `framework/snesrecomp.patch`, sweep, commit to recomp `develop`.

## State (2026-12-03, evening): PRs prepared, final test next

| Branch | Head | Tests (ROM-free, 2026-12-03) | PR text |
|---|---|---|---|
| `round2/native-region-paced` | `728849dd` + `018a4160` (squashed, review fixed) | pytest 58 passed; interp816 89/89, bridge 572/572, frameless 11/11 + 9/9 | [09](09-native-region-paced.md) |
| `round2/dsp-voice-fidelity` | `f19bdb21`, `0165a0f5`, `c60fad58` | pytest 3 passed; both S-DSP C sections PASS; bench no slower than main | [10](10-sdsp-sync.md) (replay 01 row pending) |
| `round2/register-fidelity` | 7 commits, `504cda2d`..`6356dc5c` | pytest 24 passed; register fidelity, beam events, DMA beam PASS | [11](11-register-fidelity.md) |
| `round2/brightness-rule` (#281) | `4dada827` | (2026-11-29) GPU test under both rules | [05](05-brightness-rule.md) |

`round2/develop` rebuilt from these four (`1156f02a`, old one `backup/round2-develop-2026-12-01`); recomp
`framework/snesrecomp.patch` regenerated from it (`baee68a`). `integrate` also has the harness fix for replay 03
(`r2glue/harness-03`). On macOS `run_c_tests.sh` stops at the `recomp-net` lobby section on main too (not ours).

Not merged yet: `r2glue/cgram-sub-screen` (glue workaround for 05's CGRAM at 2,992-3,065, unverified).

Next: full sweep on `build-dev` (all replays, every region incl. picture), native share per replay, 05 with and
without the CGRAM workaround, 03 once, Mode 7 + HD Mode 7; then fill the result tables and commit to recomp `develop`.

## Log

- 2026-12-03: resumed. State recovered from the 2026-12-01 session (sweep `out/compare/dev-b`, review findings,
  four interrupted fix agents: native, dsp, register, harness-keys — harness-keys committed `4393b9c`).
