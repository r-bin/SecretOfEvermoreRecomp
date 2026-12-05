# 5. MesenCE's brightness rule as an option

**Status:** **open** as [#405](https://github.com/RetroPortingToolKit/snesrecomp/pull/405), replacing #281 (opened 2026-12-05: branch `round2/brightness-rule` `4b194663` on the fork r-bin/snesrecomp, two
commits on main `11d58148`: `2e357aae` the switch, `4b194663` the shader follows it; create link:
https://github.com/RetroPortingToolKit/snesrecomp/compare/main...r-bin:snesrecomp:round2/brightness-rule?expand=1).
It answers mstan's review on https://github.com/RetroPortingToolKit/snesrecomp/pull/281 (changes requested: the HD Mode 7
GLSL path still rounds). Two ways to deliver it, owner's choice: open the new PR with the link and close #281 pointing to
it (as 09 replaces #283), or force-push `4b194663` onto #281's branch `brightness-rule-main` and post the reply below.
Independent of the other PRs: it touches only `ppu_brightness.h`, `ppu.c`, `hd_gpu.c` and two tests (5 files, +38/-4).

Branch: `brightness-rule-main` in the fork: `acb298dc` on main `e9c20732` (2026-11-10, pushed), then `1bb9ba19` (2026-11-29, local
only; the older `brightness-rule` is `53406604` on the
stack). `framework/snesrecomp.patch` on the pin `4175d146` has `acb298dc` only. That is enough for compare runs, which use the
software renderer.

## Progress

| Date | Step |
|---|---|
| 2026-11-10 | opened as a draft (`acb298dc`) |
| 2026-11-11 | ready for review |
| (before 2026-11-29) | mstan requests changes: the GLSL shader ignores the switch |
| 2026-11-29 | re-checked on main `f970cbfb`; `1bb9ba19` (shader follows the switch, GPU test under both rules) committed locally and tested; reply drafted |
| 2026-12-05 | rebased onto main `11d58148` without conflicts as `round2/brightness-rule` (`2e357aae` + `4b194663`, the same two changes); `ppu_brightness_test` and the brightness C sections pass there |
| 2026-12-05 | pushed `round2/brightness-rule` `4b194663` to the fork; `ppu_brightness_test` passes on it (clang, `run_c_tests.sh`'s command); the new test does not compile on main `11d58148` (`g_ppu_brightness_truncate` undeclared). `ppu_hd_gpu_test` not re-run on `11d58148` (needs a hand build; no commit since `f970cbfb` touches `hd_gpu.c`'s shader or the brightness code) |
| next | owner: open the new PR (link above) and close #281, or force-push onto #281 and post the reply |

## What works

The software renderers all follow the switch: optimized, compatibility, the Mode 7 line service, and the raster jobs. With `acb298dc`
alone, only HD Mode 7 above 1x on the GL backend still rounds; `1bb9ba19` closes that gap. Every brightness difference from MesenCE
goes away with the switch on. The pictures that still differ in the replays have another cause.

## The review question

Every software path uses `ppu_brightness_level`: the optimized renderer's cache, the compatibility renderer, the Mode 7 line
service and the raster jobs (`hd_jobs.c`, the CPU side of HD Mode 7). One path computes brightness itself: the composition fragment
shader in `runner/src/desktop/hd_gpu.c` (`int lv=(2*q*cfg.w+15)/30`), which draws HD Mode 7 above 1x on the GL backend. With the switch
on, that shader still rounds. A colour of 1 at brightness 10 comes out as 0 in software and 1 (8 of 255) on the GPU, so one run looks
different depending on the renderer. The reviewer asks us to pick one:

- a software-only diagnostic: say so in the header and the PR text (the PR already says "the GLSL path does not follow it"), or
- an option for every renderer: the shader follows the switch, with a test, and default rounding stays unchanged.

## Re-checked 2026-11-29

| What | Result |
|---|---|
| `acb298dc` merged onto main `f970cbfb` | merges clean; no commit since then touches `ppu_brightness.h`, the brightness code in `ppu.c`, or `hd_gpu.c` |
| `ppu_brightness_test` on that merge | `ok` |
| `ppu_hd_gpu_test` on that merge, switch off | 301 of 927,376 samples at texel edges, 660 ROI comparisons pass (as in [07](07-hd-mode7-apple-gl.md)) |
| same, switch on | **fails**: 50,803 of 927,376 samples differ (the 32-seed scene loop uses brightness 1-15): the shader rounds, the CPU side truncates |
| shader follows the switch (below), switch off / on | 301 of 927,376 both ways, 660 ROI comparisons pass, exit 0; `validate_hd_glsl.py` (glslang 16.6.0) passes every program |
| `1bb9ba19` merged onto `f970cbfb`, the test's scene loop under both rules | 303 of 1,379,760 samples at texel edges, **1,044** ROI comparisons pass, exit 0; glslang passes all four programs; `ppu_brightness_test: ok` |
| same test, shader from `f970cbfb` | **fails**: 50,805 of 1,379,760 differ: the new pass catches the old shader |
| replay 01 vs MesenCE 2.2.1 on the pin `4175d146` + patch (clean build of `011db38`), picture at every NMI | 428 of 8,592 differ with the default rule, **140** with the switch |
| replay 02, same | 1,006 of 23,756 with the default rule, **58** with the switch |

The switch still removes every brightness difference. Each frame that differs with the switch on also differs with it off, and none
of the frames that still differ is off by a brightness step. They show a different imperfection, one that appeared after `e9c20732`
([../imperfections/picture-with-equal-memory.md](../imperfections/picture-with-equal-memory.md)). In both runs of replay 01, WRAM,
VRAM, CGRAM, OAM, SRAM, ARAM and the S-DSP are identical at every NMI.

The shader change (`1bb9ba19`) is three lines in `hd_gpu.c`, an `#include "snes/ppu_brightness.h"`, and the header comment.
`ppu_hd_gpu_test` runs its 32-seed scene loop once per rule, setting `g_ppu_brightness_truncate` before each pass. Upstream has no
build rule for that test, so it was built by hand as in [07](07-hd-mode7-apple-gl.md). On the branch's own base `e9c20732` it
fails on Apple GL for the old reason that #279 fixed, so it was run on the merge with `f970cbfb`.

```diff
-  "uniform ivec2 requested,output_size;uniform int scale,sampling;out vec4 result;\n"
+  "uniform ivec2 requested,output_size;uniform int scale,sampling,brightness_truncate;out vec4 result;\n"
...
-  "int lv=(2*q*cfg.w+15)/30;outc[channel]=uint((lv<<3)|(lv>>2));}"
+  "int lv=brightness_truncate!=0?q*cfg.w/15:(2*q*cfg.w+15)/30;outc[channel]=uint((lv<<3)|(lv>>2));}"
...
   glUniform1i(glGetUniformLocation(program, "sampling"), sampling);
+  glUniform1i(glGetUniformLocation(program, "brightness_truncate"), g_ppu_brightness_truncate != 0);
```

The native plane (scale 1, non-HD lines, objects) is drawn by the
CPU and already follows the switch.

## Answer for the review (draft, not posted)

```markdown
Thanks, fair point. We'd rather the switch mean the same thing on every renderer, so the next push makes the GLSL composition
shader follow it: a `brightness_truncate` uniform set from `g_ppu_brightness_truncate`, `q*cfg.w/15` when set and
`(2*q*cfg.w+15)/30` otherwise, so the default rounding stays as it is.

Test: `ppu_hd_gpu_test` checks the shader against the CPU raster jobs, and its 32-seed scene loop covers brightness 1-15. It now
runs that loop under both rules. With the old shader the second pass fails (50,805 of 1,379,760 samples differ). With the new one
the test passes on an Apple M4, merged onto `f970cbfb`: 1,044 ROI comparisons, and 303 texel-edge samples, the same rate as before.
`validate_hd_glsl.py` passes every program.

Re-checked on main `f970cbfb`: it merges clean and `ppu_brightness_test: ok`.
```

## Next

1. With the owner's OK: `git push fork brightness-rule-main` (adds `1bb9ba19` to #281) and post the answer above. Then add the
   commit to our fork's `develop` and regenerate `framework/snesrecomp.patch`.
2. If upstream declines a parity switch: keep it in our patch and say so under [Not proposed](README.md#not-proposed).

## PR text (as first written; the opened PR adds the diff and a Merge Danger section)

```markdown
`ppu_brightness_level` rounds in the 5-bit domain, as bsnes does (81d410f2). MesenCE truncates (`SnesPpu::ApplyBrightness`:
`c * l / 15`). A port that checks its picture against MesenCE sees every fade differ by one 5-bit step, which hides any other
difference in those frames.

`g_ppu_brightness_truncate` (off by default) switches every path that uses `ppu_brightness_level` to MesenCE's rule: the optimized
renderer's cache, the compatibility renderer, the Mode 7 line service and the raster jobs. A host sets it before the first frame.
The GLSL composition shader does not follow it.

`ppu_brightness_test` checks both renderers with the switch on.

Result: two Secret of Evermore replays, compared with MesenCE 2.2.1 pixel for pixel at every NMI: 289 of 8,592 and 948 of 23,756
frames differ with the default rule, none with this one.
```

## Required

Not for sync: it changes no memory, only the picture. It is required for a picture comparison with MesenCE that can find anything else.

## Not game specific?

Yes. One integer expression, no game value.

## PR title

Brightness: MesenCE's truncating rule as an option, on every renderer

## PR text (2026-12-05, replaces #281)

````markdown
Replaces #281 (rebased onto `11d58148`, plus the review fix: the GLSL shader follows the switch).

## Summary

`ppu_brightness_level` rounds in the 5-bit domain (bsnes). MesenCE truncates (`c * l / 15`). Checked against MesenCE,
every fade differs by one 5-bit step and hides any other picture difference. New switch, off by default:

```diff
+int g_ppu_brightness_truncate = 0;          /* ppu.c; a host sets it before the first frame */
 ppu_brightness_level(c, l)                  /* optimized cache, compatibility, Mode 7 lines, raster jobs */
-  v = (2*c*l + 15) / 30
+  v = g_ppu_brightness_truncate ? c*l/15 : (2*c*l + 15) / 30
 hd_gpu.c composition shader                 /* HD Mode 7 above 1x on GL */
-  lv = (2*q*cfg.w+15)/30
+  lv = brightness_truncate != 0 ? q*cfg.w/15 : (2*q*cfg.w+15)/30   /* uniform from the switch */
```

Default rounding is unchanged on every path.

## Evidence

- `ppu_brightness_test` (no ROM): both software renderers under the truncating rule (colour 1 at brightness 10 -> 0,
  rounded 8).
  **Before (main):** the switch does not exist. **After:** `ppu_brightness_test: ok`.
- `ppu_hd_gpu_test` (Apple M4, GL; shader vs CPU raster jobs) now runs its 32-seed scene loop once per rule.
  **Before (old shader):** truncating pass fails, 50,805 of 1,379,760 samples differ.
  **After:** passes, 1,044 ROI comparisons, 303 texel-edge samples (the usual rate). `validate_hd_glsl.py` passes every program.
- Secret of Evermore replays vs MesenCE 2.2.1, picture at every NMI: with the switch every brightness difference is gone
  (replay 01: 428 of 8,592 frames differ with the default rule, 140 with the switch; the rest is another cause, fixed
  separately, after which 0).

## Merge Danger

**Door:** two-way

An opt-in global; revert is one commit pair.

**Blast Radius:** none

Off by default: every renderer computes exactly what it did. With it on, only brightness levels 1-14 change by at most one
5-bit step.
````

## Reply on #281 (if it is updated instead)

Use the "Answer for the review" above, changing the re-check line to: "Rebased onto main `11d58148`: `ppu_brightness_test: ok`."
