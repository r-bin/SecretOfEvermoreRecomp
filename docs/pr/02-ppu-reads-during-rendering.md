# 2. OAM and CGRAM reads during rendering

**Status:** merged, https://github.com/RetroPortingToolKit/snesrecomp/pull/278 (2026-11-21, `80f6adfb`, "Merge reviewed #278 with current shared beam ownership"; dropped from `framework/snesrecomp.patch`). Upstream added the requested game-neutral test `tests/ppu/ppu_render_reads_test.c` in PR #296 (`fbe18e39`, co-authored). Previously opened 2026-11-10 from the fork's branch `ppu-render-reads-main`: main `e9c20732` + `d6e7b60d` (the change) + `e4001e81` (test stub). [#241](01-access-exact-timing.md), which it needs for the master-clock timeline, is merged.

## Verification on upstream `main` (`4175d146`, 2026-11-28)

- **Code audit (`e4001e81..4175d146`):** `ppu_renderOamAddress`, `ppu_renderCgramAddress`, `g_ppu_beam_hook`, `snes_ppu_beam`, and `ppu_read` cases `$38`/`$3B` in `runner/src/snes/ppu.c` and `snes.c` match our PR #278 implementation (`snes_beam_at` shares `snes_beam_at_clock` from #284).
- **Upstream unit fixture (`tests/ppu/ppu_render_reads_test.c`):** compiled and run directly on plain `main` for both `on` (`SNESRECOMP_PPU_RENDER_READS=1`) and `off` (`SNESRECOMP_PPU_RENDER_READS=0`), covering active display, forced blank, free H/V windows, subscreen-disabled vs subscreen-enabled scope, `$2138` range phase, and CPU latch/address progression (time-phase OAM is exercised end-to-end by replay 01).
- **Without our custom PR #278 patch** (`framework/snesrecomp.patch` contains zero PR #278/#279/#284 hunks):
  - Replay 01 vs MesenCE 2.2.1 (`--regions wram,vram,cgram,oam --verbose`): `in sync through counter $0100 = 8592`, 8,592 checkpoints.
  - Ablation (`SNESRECOMP_PPU_RENDER_READS=0`): `wram differ at counter $0100 = 5998` (confirms upstream's PR #278 path is active and required).
  - `native-vs-interp.mts` on replay 01: 8,592 / 8,592 NMIs and WRAM keys identical.
  - `ctest`: 8/8 passed (`compare_units`, `import_units`, `reset_equals_boot`, `save_state_resume`, `replay_01_recorded`, `replay_01_widescreen`, `replay_02_recorded`, `replay_02_widescreen`).

Branch: `ppu-render-reads` in the fork, `bc980ee9` (first written as `3b73e98c` on an older main, not published; one conflict with `mstan`'s `s_latch_snes`, resolved their way).

**Re-checked 2026-11-29** on the same pin and build (`build/SecretOfEvermoreSNESRecomp` of 2026-11-28): the upstream fixture,
linked as `tests/run_c_tests.sh` links `ppu_sprite_limit_test` (`ppu.c`, `ppu_legacy.c`, `hd_jobs.c`), passes `on` and `off`;
replay 01 is in sync through 8,592; with `SNESRECOMP_PPU_RENDER_READS=0` it parts WRAM at 5998.

## Review

`mstan` requested changes on 2026-11-20 (on `e4001e81`): define `$213B` with sub screen layers on, or document the narrower
scope; add `$2138`/`$213B` fixtures for active display and forced blank, sub screen on and off; keep the address and byte-latch
progression across consecutive reads. They answered it themselves before merging: `tests/ppu/ppu_render_reads_test.c` (#296)
covers every case asked for and states the scope ("sub-screen palette fetches are not modeled"). No reply is owed; the
review's "changes requested" state simply stays on the merged PR. Upstream's `tests/run_c_tests.sh` does not run the fixture.

The earlier to-do list (test, stub, open on #241) is done: test upstream, stub `e4001e81` merged with the PR.

## PR title

Return what the PPU fetches for OAM and CGRAM reads during rendering

## PR text

```markdown
During active display the PPU owns OAM and CGRAM. A CPU read of `$2138` or `$213B` returns the byte at the address the PPU is using at
that moment, not the CPU's address (which still advances). snesrecomp always answers with the CPU's address.

Games can see this without meaning to. Secret of Evermore seeds its RNG at reset from reads that land on line 124 and 125, so one
wrong byte changes the rest of the run.

Rules, as MesenCE 2.2.1 has them:
- OAM, H clock <= 1020: the range phase's sprite, one per two dots from the priority-rotation start.
- OAM, later: the time phase, walking this line's in-range sprites backward from dot 270, two dots per sliver.
- CGRAM: free in H clocks 0-87 and 1096-1363, on line 0, from the NMI line on and in forced blank. Otherwise the backdrop while the
  sub screen has no layer enabled.

Not modelled: CGRAM with sub screen layers on keeps the CPU's address.

Only active on the master-clock APU timeline, whose access clocks are exact, so other games keep today's reads.
`SNESRECOMP_PPU_RENDER_READS=0` turns it off.

Result: the attract replay of Secret of Evermore stays identical to MesenCE to its end, 14,305 frames, compiled and interpreted.
Turned off, it parts at frame 5998. Recipe: https://github.com/r-bin/SecretOfEvermoreRecomp/blob/<head>/docs/pr/README.md#reproduce

Doubts: the rules are checked against one game's reads only, and each `$2138` read during rendering walks the lines above the beam, which
would cost a game that polls it.

Depends on #241.
```

## Required

Each turned off alone on the committed replays (2026-11-07): the first NMI where WRAM parts. Native and interpreted alike.

| Change | Switch | Replay 01 | Replay 02 |
|---|---|---|---|
| The whole change | `SNESRECOMP_PPU_RENDER_READS=0` | 5998 | in sync |
| OAM rule alone | `ABL_RENDER_OAM` | 5998 | in sync |
| CGRAM rule alone | `ABL_RENDER_CGRAM` | 5998 | in sync |

Only the attract demo reads OAM and CGRAM during rendering (its RNG seed at NMI 5998); the new game does not.

## Not game specific?

Yes. The rules are PPU hardware, taken from MesenCE, with no Evermore address or value. The tables are the OBSEL size pairs.

Two limits: the rules are checked against one game's reads only, and the CGRAM rule covers one of its two cases. `ppu_renderOamAddress`
walks all lines above the beam on each read, which costs nothing here but would on a game that polls `$2138` during rendering.

## Good for future games?

Yes, for any game reading these registers during active display, deliberately or by accident. It needs the master-clock timeline.

## Reproduce

Replay 01. Setup: [README.md](README.md#reproduce), steps 1-6: in sync through 14424. Step 7 with `SNESRECOMP_PPU_RENDER_READS=0`:
`wram differ at counter $0100 = 5998`. The two single rules need [ablation-gates.patch](ablation-gates.patch).
