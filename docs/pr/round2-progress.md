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

## Resume here (2026-12-03, stopped at the usage limit)

Workflow `wf_a8bfd474-b62` (5 agents) was cut off before any agent reported; nothing was verified. Its worktrees are
in the session scratch `cbd5c737-…/scratchpad/` (`native-*`, `dsp-*`, `register-*`, `sync02-*`, `m7-*`). What each left:

| Line | State | Next |
|---|---|---|
| native | snesrecomp `round2/native-region-paced` rewritten to 2 commits (`728849dd` compiled I/O + tables + prologue, `018a4160` frameless entry); combined branch `round2/native-combined` (+ #281) | check both blocking findings are fixed, run the tests, measure 01 sync + native share |
| dsp | snesrecomp `round2/dsp-voice-fidelity` still `c60fad58`; recomp `fx/dsp-sync`: PR doc renamed to 10 + diagnostics patch (WIP commits) | the remaining review findings (register-write timing, cost bench, tests), measure 01 + 04 |
| register | snesrecomp `round2/register-fidelity` squashed to 7 commits (`504cda2d`…`6356dc5c`; auto-joypad rewritten as "decide each field's read once, at its own clock"); combined `round2/develop-register` | PR doc for all rules, run the tests, confirm 01 + 04 |
| sync02 | **02 is in sync to its end** on the dev build when each run has its own folder: native, `--interpreted` and without frameless entry, all 23,756 keys (picture fades only). The 17,109 split was most likely the harness (shared exe/mod folder in the sweep). Without the register switches it parts at 20,197. Harness fix: recomp `r2glue/harness-03` `1840772` (each recomp run in a folder of its own) | confirm with a rerun after the fix |
| mode7 / 05 / 03 | recomp `r2glue/harness-03` (`1840772` + WIP); `r2glue/cgram-sub-screen` WIP in `src/soe_ppu_fixes.c` for 05's CGRAM at 2,992-3,065 (unverified) | verify the CGRAM fix on 05, run 03 once, check Mode 7 + HD Mode 7 |

Then: rebuild `round2/develop` from the fixed branches (+ #281 for the picture), regenerate `framework/snesrecomp.patch`,
sweep all replays, native share per replay, commit to recomp `develop`. Nothing is pushed.

## Log

- 2026-12-03: resumed. State recovered from the 2026-12-01 session (sweep `out/compare/dev-b`, review findings,
  four interrupted fix agents: native, dsp, register, harness-keys — harness-keys committed `4393b9c`).
