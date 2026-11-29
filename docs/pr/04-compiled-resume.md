# 4. Compiled resume on region-paced code

**Status:** open, https://github.com/RetroPortingToolKit/snesrecomp/pull/283 (2026-11-11). **2026-11-29:** answered mstan's question (does #296's narrower path keep both replays' output and speed?) with measurements, [below](#296-on-our-replays-2026-11-29): output yes, speed no; reply drafted, not posted. Upstream #296 (`fbe18e39`, merged on `main` `4175d146`) adopted the suspended-frame resume path and left out frameless entry from arbitrary interpreted addresses. Dropped from `framework/snesrecomp.patch` on 2026-11-28: on `main` `4175d146` + PR 8 (`compiled-io-main`), replay 01 and replay 02 still pass `ctest` (8/8) and MesenCE parity (replay 01: 8,592 / 8,592), with replay 01 running **57.88 % native** (36,724,412 compiled / 26,723,707 interpreted) at **383 frames/s** (22.4 s; vs 99.51 % / 471 frames/s with `#283` + PR 8). Previously from the fork's branch `aot-resume-main`: `e8c37cc1` + merge `ef46b5da` on main `80a41241` (rechecked there: replays 01 and 02 in sync native and interpreted, 94.05 % native before PR 8, pytest 638 passed). **Kind: performance
only**: no emulated state changes (identical with resume on, off and all-interpreted); more of region-paced code runs compiled.
Related open PR: [#276](https://github.com/RetroPortingToolKit/snesrecomp/pull/276) (pogoflow: region-paced code yields at H/V IRQ
latches, more stops that resume continues after); not yet run together. Depends on
nothing open: it builds on upstream's region-paced emission (#250/#251, merged). Our build runs it since 2026-11-11 (`develop-rp` in
the fork: main + this + PRs 2, 5, 7 + tier stats).

First written on our bus-exact code ([PR 3](03-bus-exact-compiled-code.md), obsolete): `aot-resume` (`246a8e6c`, `44ae0bd2`,
`09cf15ec`). Moving it onto region-paced code found three bugs that bus-exact code never hit, now fixed in the commit:

| Bug | Seen as | Fix |
|---|---|---|
| Region-paced code hands an instruction it does not model back to the interpreter at its own PC; resume sent it straight back | The reset code ran no compiled instruction at all | The interpreter runs such an instruction once before resuming there |
| The prologue's stack-window fallback (S in `$1FFB-$6004`) hands back the variant's entry, which a resumed frame has run past | `$80:8034` (`LDA #0`) ran again and again, no NMI | With a resume pending it hands back the resume point |
| A frameless frame's normal return (bound C that ran its own RTL) went on at an address read from the assumed frame | Replay 02 parted at NMI 20526: `$8C:B5E9 JML` into the bound `$80:8650`, back at `$8C:E38D`, not `$8C:ADE4` | Read the address the return popped (2 bytes: RTS, 3: RTL) |

## Required?

Not for sync: with resume off both replays stay identical to MesenCE, only mostly interpreted. It is what makes region-paced code
native, measured on main `e9c20732` + our stack, `-O1`, M4:

| Region-paced code | Replay 01 native share | Replay 02 native share | Replay 02, wall time |
|---|---|---|---|
| without resume | about 13 % (57.6 M interpreted) | — | 93 s |
| with resume | **94.05 %** | **92.43 %** | **79 s** (15 % faster end to end) |

Wall time is the whole run (PPU, APU, WRAM hashing at every NMI), so the CPU part gains more than 15 %. For comparison, our bus-exact
code with resume had 99.65 % native: region-paced code hands MMIO and some pointer modes to the interpreter.

Sync with this commit: replays 01 and 02 identical to MesenCE 2.2.1 at every NMI (WRAM, VRAM, CGRAM, OAM), native, with resume
off, and all-interpreted. `ctest` (8 tests) passes. Upstream's `pytest tests/v2 tests/test_snes_cycles.py`: 637 passed (main: 622,
plus the region tests' new stubs and `test_aot_resume.py`).

## #296 on our replays (2026-11-29)

mstan (2026-11-22) kept the suspended-frame resume in #296 and left out frameless entry (an FFV check ran 15 % slower with it),
then asked whether the narrower path keeps both Evermore replays' output and speed. Measured with the build of 2026-11-28: main
`4175d146` (which includes #296) + PR 8 (`compiled-io-main`) + tier stats, `--instruction-blocks --region-paced --aot-resume`,
`-O1`, M4, nothing else running. The #283 column is the same stack on main `80a41241` with #283 instead of #296 (2026-11-12,
[08-compiled-io.md](08-compiled-io.md)), so the bases differ.

| Replay | Output vs MesenCE 2.2.1 (WRAM, VRAM, CGRAM, OAM, every NMI) | Native share, #296 → #283 | Speed, #296 → #283 |
|---|---|---|---|
| `01-no-inputs-1-loop` (8,592 NMIs) | in sync through 8,592 (2026-11-28) | **57.88 %** → 99.51 % | **392** frames/s (21.9 s) → 471 |
| `02-new-game-to-flowers` (23,756 NMIs) | in sync through 23,756, 23,756 checkpoints | **55.51 %** → 99.40 % | **318** frames/s (74.6 s) → 349 |

So #296 keeps the output and loses speed: about 17 % on replay 01 and 9 % on replay 02. With #296, the interpreted instructions
are spread over many entry points in banks `$8F` and `$80` (the largest, `$80:C289`, is 1.34 %): addresses where a slice stopped
after the frame that would have resumed there had already returned, or where no frame was recorded. Frameless entry is what
covers these. Commands:
```sh
node tools/compare/compare.mts mesen recomp <rom> --replay tools/compare/replays/02-new-game-to-flowers.mmo --regions wram,vram,cgram,oam --verbose
node tools/compare/probes/run-stats.mts <rom> tools/compare/replays/02-new-game-to-flowers.mmo --stats   # native share
node tools/compare/probes/run-stats.mts <rom> tools/compare/replays/02-new-game-to-flowers.mmo           # speed
```
Not done: an A/B on the same base (frameless entry ported onto `4175d146`), and a #296 run without resume as a baseline (#296
has no run-time switch; it needs a regen without `--aot-resume`).

**What mstan asks:** not whether something broke (nothing did: output stays identical, and #296 is faster than no resume), but
whether Evermore still needs the broader path, after it cost FFV 15 %. Our answer so far: yes, 9-17 % speed and ~42 points of
native share, but measured on two different bases.

**Plan (2026-11-29, decided):** start fresh from main, do not rebase #283. `aot-resume-main` sits on `80a41241` and its resume
code is what #296 rewrote (mirror identity, alternate content, save/load), so a rebase would mostly be conflict resolution
against code that is already upstream. Instead:
1. New fork branch from current upstream main: only frameless entry on top of #296, opt-in at run time, off by default, so FFV
   keeps #296's behaviour; same mirror rule as #296 (`dispatch_has_rom_mirror`), with the fixture mstan asked for on 2026-11-20
   (a valid ROM mirror and a non-mirrored pair).
2. Same-base A/B on replays 01 and 02: #296 alone vs #296 + frameless entry (output vs MesenCE, native share, frames/s), plus
   resume off as a baseline.
3. Put that branch under #283 (force-push `aot-resume-main`, owner's OK; keeps the thread mstan kept open), rewrite the PR
   text for the smaller change, and post one reply with the same-base numbers instead of the draft below.


## Answer for mstan (draft, not posted; superseded by step 3 of the plan once the same-base numbers exist)

```markdown
Thanks for landing the suspended-frame part in #296. I ran both Evermore replays on main `4175d146` (with #296), plus our
compiled-I/O change and tier counters, generated with `--instruction-blocks --region-paced --aot-resume`:

| Replay | Output vs MesenCE 2.2.1 | Native share #296 / #283 | Speed #296 / #283 |
|---|---|---|---|
| 01 (8,592 NMIs) | identical at every NMI | 57.9 % / 99.5 % | 392 / 471 frames/s |
| 02 (23,756 NMIs) | identical at every NMI | 55.5 % / 99.4 % | 318 / 349 frames/s |

WRAM, VRAM, CGRAM and OAM were compared at every NMI, with nothing masked. So the narrower path keeps the output, but on
Evermore it is 9-17 % slower than with frameless entry: about 45 % of the instructions are still interpreted, spread over many
addresses where a slice stopped after the resuming frame was gone. The #283 numbers come from main `80a41241`, so the bases
differ.

Evermore gains from frameless entry and your FFV check loses from it, so it fits as an opt-in. I'd be glad to rebase only that
part onto main behind its own switch, off by default. Would that work for you, or would you rather close #283?
```

## PR title

Compiled resume on region-paced code (generate --aot-resume)

## PR text

As posted on #283.

````markdown
## Summary

With `--instruction-blocks --region-paced`, compiled code checks the master-clock deadline before every instruction, so a CPU
slice can stop at any instruction. The scheduler then interprets the rest of the routine, and its callers after its return,
until the next call bounces. A host that slices often (DRAM refresh points, vblank edges, single steps around NMI enables)
ends up mostly interpreted: about 13 % of Secret of Evermore's instructions ran compiled.

`--aot-resume` gives each region-paced variant a resume switch, so code a slice stopped in goes on compiled:

```diff
 deadline reached in compiled code
   unwind to the scheduler
+  record each abandoned frame (S, entry S, return contract)
 scheduler at PC
-  interpret until the next call bounces
+  frame recorded at this S?  re-enter that variant at PC (cpu_dispatch_resume_paired)
+  no frame known?            enter as a frame one below S; its RTS/RTL hands back the popped PC
```

Off by default; the flag is part of the generation identity only when on (existing recipe digests do not change).
`SNESRECOMP_AOT_RESUME=0` at run time turns it off, `=2` keeps suspended frames only.

What keeps the tiers alike:
- An instruction compiled code hands back in place (unmodeled, MMIO, a pointer it cannot preview) runs once in the
  interpreter before resuming there again.
- The prologue's stack-window fallback hands back the resume point, not the variant's entry.
- A frameless frame's normal return (a bound routine that ran its own RTS/RTL) goes on at the address it popped.
- A compiled RTI goes on at the popped PC while the scheduler owns the run, so interrupt handlers resume too.
- The JSL envelope restores PB after a normal return even with an unwind pending.
- Each region-paced instruction that stays compiled reports itself to `g_interp_bridge_pc_hook` (`cpu_aot_insn_begin`),
  as the interpreter does.
- The beam is synced before compiled code reads PPU, joypad and `$42xx` registers.

Related: #276 adds yields at H/V IRQ latches to region-paced code; each such stop would otherwise hand the rest of the
routine to the interpreter, so the two complement each other. The compiled RTI here also covers what #251's Secret of Mana
run needed as a test-only addition (resumable interrupt handlers).

## Evidence

Secret of Evermore (USA), two MesenCE 2.2.1 movies from power-on (8,592 and 23,756 NMIs), WRAM, VRAM, CGRAM and OAM
compared at every NMI, nothing copied or masked, on main `80a41241`:

- **Before** (`--instruction-blocks --region-paced`): both replays identical; about 13 % of instructions compiled; the
  second replay runs in 93 s.
  **After** (`--aot-resume` added): both replays identical; 94.05 % / 92.43 % compiled; the second replay runs in 79 s
  (15 % faster end to end, PPU and APU included). Also identical with resume off at run time and all-interpreted.

`pytest tests/v2 tests/test_snes_cycles.py`: 638 passed. New: `tests/v2/test_aot_resume.py` (a resume entry per instruction,
off by default, needs region pacing, the fallback hands back the resume point, the resume table keeps the longest variant,
the flag check). The region-pacing harness gets stubs for the two resume helpers and `cpu_aot_insn_begin`.

Recipe: https://github.com/r-bin/SecretOfEvermoreRecomp/blob/<head>/docs/pr/README.md#reproduce

## Merge Danger

**Door:** two-way. Opt-in at generation; off at run time with `SNESRECOMP_AOT_RESUME=0`.

**Blast Radius:** small for projects that do not pass `--aot-resume`. Two changes reach everyone using region pacing or the
bridge: region-paced instructions now call `cpu_aot_insn_begin` (a hook call, no timing change), and the beam is synced
before compiled register reads.

Who gains: projects that pass `--region-paced` and whose host stops the CPU often (per-line slices, single steps around
interrupts, IRQ-latch yields as in #276). With `beam_frame_driver`'s few stops per field the gain is small; without region
pacing nothing changes.

Limits: measured on one game; the speed gain is one replay's wall time. Not yet run together with #276. Frameless entries
assume a frame one below S; a routine that returns from such an entry in an unusual way goes back to the interpreter at
the popped PC.
````

## Reproduce

Setup: [README.md](README.md#reproduce), steps 1-6 (`tools/regen.sh` generates with `--instruction-blocks --region-paced --aot-resume`).
Native share, and resume off at run time:
```sh
node tools/compare/probes/tier-stats.mts <rom> tools/compare/replays/01-no-inputs-1-loop.mmo 8592
SNESRECOMP_AOT_RESUME=0 node tools/compare/probes/tier-stats.mts <rom> tools/compare/replays/01-no-inputs-1-loop.mmo 8592
```
Expected: `94.05 % native`; with resume off the same run, mostly interpreted.
