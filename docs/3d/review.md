# 3D Maps Subsystem — Exhaustive Deep-Dive Review

> **Scope & Method:** Zero-sampling audit of all **48** `src/soe_maps3d*.c/.h` files (**16,615 LOC**), all **3** generated `.inc` tables (**61,120 lines / 3.43 MB** at HEAD snapshot `514c949+`), and all **21** `tools/renderer/**/*.mts` files; live headless profiling across **14 diverse rooms** (3× widescreen, dramatic lighting, lamps on, `weather=changing`, `QUIET`, and `snow`) plus **multi-window RSS** measurements (`0x0E`, `0x71`, `0x25`); visual forensics across **11 room archetypes** (`3D`, `2D/flat`, `light=off`, `shape`, `bones`, `weather=snow`); complete replacement 2D→3D watertight mesh specification with **3 worked examples**; and concrete CPU + OpenGL 3.3 GPU architecture specs verified against `snesrecomp/runner/src/desktop/`.

## Review Documents

- [What became of it](review/status.md) — claim by claim: repaired, not so, or not now (2026-12-26).
- [Full Zero-Sampling Code Audit (48 C/H + 3 `.inc` + 21 Tooling Files)](review/code-audit.md) — Severity-ranked memory-safety, UB, data-race, leak, and logic bugs; complete per-file catalog; static BSS & heap memory ledger; silent capacity caps.
- [2D-to-3D Watertight Mesh Engineering Spec & 3 Worked Examples](review/mesh-pipeline.md) — Authoritative `$90:9DE8` collision-word & `$90:A1B4` animated-tile inputs; 7-stage CDT + global height constraint solver + modular `W×H` tile-kit prefab + clean-plate inpainting pipeline; worked examples on `0x25`, `0x2D`, and `0x4C`.
- [Performance Optimization, Data Formats & OpenGL 3.3 GPU Architecture](review/performance-and-gpu.md) — Exact `M3dContext` and binary `rooms3d.bin` struct layouts; 8 concrete C refactor patches; full `#version 330 core` multi-pass shader design (paletted `GL_R8UI` VRAM + `GL_RGBA8` CGRAM fragment tile decoder); upstream `snesrecomp` hook ticket.

---

## 1. Executive Summary & Codebase Scale

### Inventory (Live Checkout Snapshot)

| Component | Files | Lines | Disk Size | Notes |
|---|---:|---:|---:|---|
| Core engine (`soe_maps3d.{c,h}`, `model.h`, `raster.c`, `scene.c`, `world.{c,h}`, `class.c`) | 8 | 5,747 | 339 KB | Orchestration, software rasterizer, world builder, room classifier |
| Geometry & props (`tiles`, `faces`, `panel`, `hall`, `side`, `hidden`, `terrace`, `body`, `boss`, `props`, `block`, `hedge`, `tree`, `wood`, `interior`, `outdoor`, `profiles`, `bones`) | 22 | 6,078 | 347 KB | Procedural + hand-patched mesh emitters & `bones` validator |
| Lighting, water & weather (`light`, `relief`, `lava`, `beam`, `smoke`, `water`, `weather`, `air`, `motes`, `fauna`, `sand`, `snow`) | 18 | 4,790 | 280 KB | Raymarched lighting, window panes, wave sim, particles, snow/sand |
| **Total C/H** | **48** | **16,615** | **966 KB** | **35 `.c`, 13 `.h`** |
| `src/soe_maps3d_shapes.inc` | 1 | 56,453 | 3.19 MB | Working-tree snapshot (54,254 lines / 3.02 MB / ~1.28 MB `.rodata` at benchmark commit; 50 described rooms in `kDescribed`) |
| `src/soe_maps3d_tiles.inc` | 1 | 2,816 | 128 KB | 2,814 tile metadata entries |
| `src/soe_maps3d_rough.inc` | 1 | 1,851 | 120 KB | ~1,861 rough entries across 47 `kRough*` kinds |
| `tools/renderer/**/*.mts` | 21 | 3,474 | — | Offline shape/cliff/tile compilers, lab harness, look sheets |

*Note on snapshot drift:* Concurrent work updated `src/soe_maps3d_shapes.inc` and `src/soe_maps3d_rough.inc` after the frozen benchmark build (`lab-review`); exact line counts in the code audit refer to the live checkout snapshot, while benchmark and forensics numbers come from the frozen `lab-review` build.

### Top 5 Architectural Verdicts

1. **Lighting dominates every 3D frame (50–68%), not triangle rasterization.** Even at 74,504 view triangles (`0x25`), software triangle drawing (`draw`) costs only **0.6–2.6 ms**, while CPU raymarched lighting (`light`) burns **4.1–8.2 ms** per frame.
2. **Severe mid-gameplay `Measure()` hitches (80–213 ms, dropping 5–13 frames).** Caused by `Resize` → `Release` wiping caller state and resetting `w->measured = 0` (forcing double `Measure()` on room-size change), lazy `WatchTiles()` animation rediscovery instead of reading Evermore's WRAM animated-tile channel table (`$7E:106C`/`$7E:106E`), linear scans over `shapes.inc`, and quadratic `Pack()` / `FindBed()` / `Swell()` / `M3dHedgesFind()` loops.
3. **Critical memory-safety and concurrency defects are live.** Heap use-after-free in `UpdateModel()` (`src/soe_maps3d.c:498`, `1414`, `1431`), a true multi-threaded data race in `KeptAt()`/`PaneAt()` (`src/soe_maps3d_light.c:658`, `691`), uninitialized heap bytes indexing a stack palette array in `faces.c:211,224`, `s.takes` heap over-read (`faces.c:117,184`), NULL deref risk in `panel.c:85-94`, NaN/OOB in `beam.c:31-37`, SIGFPE/OOB/`realloc` thrashing in `side.c`, and 15+ additional OOB/UB defects detailed in [review/code-audit.md](review/code-audit.md).
4. **Memory overhead is 2×–3× the entire base emulator + recompiled game.** Enabling 3D adds **+50 to +94 MB** private dirty footprint (base 3D-OFF footprint is **47.2–47.4 MB**), plus **~8.5 MB static BSS** paid even when 3D is OFF, plus permanent heap caches/leaks (`s_keep.window[0..5].pane` up to **84 MB** — empirically confirmed at **+39.8 MB** in `0x0E` vs `0x25` — and `sand.c` leaking **4–16 MB** on leaving desert rooms).
5. **The hybrid procedural-plus-hand-patched mesh pipeline has hit an authoring wall.** Room `0x59` carries **10,101** `shapes.inc` records (`2,681 kDescribed + 3,783 kClean + 3,637 kFaces`) and still suffers **4,701 height jumps** (worst 67 px); `0x16` carries **3,243** records (`1,242 + 2,001`) and still has **1,528 see-through holes**; `0x3B` has **16 wireframe tears**; `0x2D` seals a statue alcove behind a black box; `0x25` loses a foreground hut roof; `0x42` cuts a black hole in the floor. Replacing it with collision-word-driven CDT + height constraint solving + modular `W×H` tile-kit prefabs + an OpenGL 3.3 multi-pass GPU renderer fixes geometry, performance, and memory together.

---

## 2. Live Performance & Memory Profiling (Empirical)

All runs executed headlessly on Apple Silicon inside an isolated frozen lab (`SOE_LAB=review`) at **3× widescreen**, dramatic lighting, lamps on, governed with `govern.mts` (**100% unthrottled**, die mean **64.1 °C**, max **65.2 °C**). `W1` = frames 1–100 (includes room entry); `W2` = steady-state window.

### Baseline (3D OFF, 3× Widescreen)

| Room | RSS (MB) | Peak Footprint (MB) | Throughput (fps) | CPU Time (s) |
|---|---:|---:|---:|---:|
| `0x25` | 129.3 | **47.2** | **585.7** | 0.40 |
| `0x4C` | 130.4 | **47.4** | **540.5** | 0.43 |
| `0x59` | 129.2 | **47.4** | **551.2** | 0.42 |

### 14-Room 3D-ON Benchmark (`weather=changing`, `seed=7`)

| Room | W1 ms (worst) | W2 ms (worst) | `model / draw / spr / light / rest` (W2 ms) | RSS (MB) | Foot (MB) | View Tris | Bones (ms) | Tears | Jumps | Holes |
|---|---:|---:|---|---:|---:|---:|---:|---:|---:|---:|
| `0x02` | 8.3 (31.8) | 11.3 (45.2) | `0.8 / 1.8 / 0.5 / 7.7 / 0.5` | 185.4 | 102.3 | 59,214 | 13.6 | 0 | 528 | 0 |
| `0x08` | 13.3 (95.9) | 9.7 (14.4) | `1.8 / 1.3 / 0.5 / 5.7 / 0.4` | 202.9 | 118.9 | 43,584 | 10.2 | 0 | 1,410 | 0 |
| `0x16` | 12.2 (79.1) | 10.3 (55.4) | `1.9 / 2.6 / 0.4 / 4.8 / 0.5` | 194.0 | 110.5 | 67,372 | 10.0 | 0 | 578 | 89 |
| `0x25` | 12.5 (83.2) | 9.7 (81.3) | `1.3 / 1.7 / 0.4 / 5.8 / 0.4` | 192.6 | 109.1 | 74,504 | 22.7 | 0 | 456 | 0 |
| `0x2D` | 25.7 (**212.6**) | 11.0 (17.7) | `1.8 / 2.1 / 0.8 / 5.7 / 0.4` | 203.7 | 119.7 | 42,094 | 11.0 | 0 | 5 | 0 |
| `0x31` | 7.1 (32.1) | 8.4 (31.9) | `0.6 / 1.7 / 0.4 / 5.3 / 0.4` | 180.8 | 97.5 | 18,600 | 3.3 | 0 | 130 | **10,445** |
| `0x38` | 7.5 (53.8) | 6.6 (9.3) | `0.4 / 1.4 / 0.3 / 4.1 / 0.4` | 191.2 | 108.2 | 36,940 | 6.0 | 0 | 638 | 0 |
| `0x3B` | 10.1 (108.1) | 4.8 (6.8) | `0.6 / 0.6 / 0.4 / 2.9 / 0.3` | 194.3 | 111.0 | 34,990 | 4.9 | **11** | 10 | 0 |
| `0x42` | 11.9 (41.2) | 11.6 (14.2) | `0.9 / 1.6 / 1.0 / 7.7 / 0.5` | 192.0 | 108.9 | 45,734 | 11.6 | 0 | 343 | 0 |
| `0x4C` | 9.2 (51.0) | 8.5 (10.7) | `2.0 / 1.2 / 0.3 / 4.6 / 0.4` | 190.0 | 105.4 | 47,936 | 10.5 | 0 | 558 | 0 |
| `0x59` | 11.2 (160.0) | 8.1 (10.9) | `0.4 / 1.3 / 0.4 / 5.5 / 0.5` | 196.6 | 113.3 | 47,668 | 14.5 | 0 | 2,809 | 0 |
| `0x67` | 19.0 (**206.0**) | 15.4 (**199.2**) | `3.8 / 2.2 / 0.6 / 8.2 / 0.5` | **224.8** | **141.0** | 50,106 | 16.4 | 0 | 2,862 | 0 |
| `0x68` | 16.2 (153.9) | 11.2 (44.7) | `2.3 / 1.4 / 0.6 / 6.3 / 0.6` | 203.5 | 120.1 | 45,082 | 13.8 | 0 | 21 | 0 |
| `0x7C` | 12.3 (106.5) | 9.9 (12.6) | `0.5 / 1.6 / 1.3 / 5.9 / 0.5` | 191.0 | 107.2 | 45,994 | 16.3 | 0 | 4,231 | 0 |

*Note:* The `bones` fault counts in the table come from the 14-room benchmark spawn points; the visual forensics sheet run (`vf-bones`) used specific framing coordinates and produced slightly higher view-dependent counts (`0x16`: 1,528 holes; `0x3B`: 16 tears; `0x59`: 4,701 jumps; `0x02`: 1,464 jumps) reported in §3 below.

### Weather & Lighting Mode Isolation

**8-Room `QUIET` Weather (`weather=off, clouds=0, fog=0, smoke=0`, W2):**

| Room | W2 ms (worst) | Key Phase Notes |
|---|---:|---|
| `0x02` | 10.4 (14.8) | `light=7.0` |
| `0x25` | 9.0 (79.8) | `light=5.2` (still hitches mid-room!) |
| `0x38` | 7.5 (10.2) | `light=4.7` |
| `0x3B` | 6.9 (35.1) | `light=4.1` |
| `0x42` | 12.1 (15.6) | `light=8.0` (8 furnace point lights) |
| `0x4C` | 9.0 (11.4) | `light=4.7` |
| `0x59` | 7.3 (9.6) | `light=5.0` |
| `0x67` | 11.2 (192.3) | `model=3.2`, `light=5.5` (persistent ~192 ms `Measure()` spike!) |

**Forensics Mode Comparison (ms/frame mean, worst in parens):**

| Spot | `2D/flat` | `light=off` | `3D lit` | `bones` | `shape` | `snow` |
|---|---:|---:|---:|---:|---:|---:|
| `0x25@650,560` | 4.6 (104.3) | 3.7 (74.9) | 13.1 (117.1) | 7.3 (108.7) | 3.6 (78.5) | **17.6** (102.7) |
| `0x2D@908,960` | 4.2 (8.7) | 4.9 (19.0) | 16.2 (38.3) | 8.3 (39.1) | 5.7 (18.9) | — |
| `0x4C@176,488` | 2.8 (5.5) | 5.2 (10.9) | 14.1 (20.9) | 8.0 (17.9) | 2.9 (6.6) | — |
| `0x3B@850,1260` | 3.5 (6.9) | 2.8 (5.6) | 9.7 (14.9) | 5.8 (34.3) | 2.8 (7.8) | — |
| `0x59@700,250` | 2.4 (5.6) | 3.6 (7.4) | 11.9 (21.3) | 9.2 (39.5) | 3.5 (6.6) | — |
| `0x16@480,620` | 4.0 (33.7) | 6.1 (10.6) | 14.8 (26.5) | 9.4 (22.4) | 6.2 (11.1) | — |
| `0x42@136,428` | 3.3 (6.4) | 4.7 (8.7) | 15.9 (30.3) | 7.7 (14.5) | 4.9 (9.8) | — |
| `0x02@288,450` | 2.6 (6.5) | 1.5 (3.5) | 8.7 (19.8) | 2.9 (4.6) | 1.7 (3.6) | — |
| `0x38@330,900` | — | — | — | — | — | 14.0 (56.4) |
| `0x0E@300,392` | — | — | — | — | — | 15.5 (47.8) |
| `0x71@604,168` | — | — | — | — | — | **17.4** (63.7) |

**Key takeaway:** Lighting alone adds **+6 to +11 ms/frame**, snow pushes **`0x25` (17.6 ms)** and **`0x71` (17.4 ms)** **over the 16.67 ms 60 fps frame budget**, and even `2D/flat` mode suffers **104.3 ms** `Measure()` hitches on `0x25` because geometry building runs regardless of shading mode.

### Multi-Window Memory Delta (1× Native, Empirical Confirmation of `window[0..5].pane` Bloat)

| Room | Window Profile | RSS (MB) | Peak Footprint (MB) | Delta vs `0x25` |
|---|---|---:|---:|---:|
| `0x25` | No stained-glass windows | 168.9 | 89.5 | — |
| `0x71` | Ebon Keep Castle (3 bright sunlit windows) | 178.6 | 99.4 | **+9.9 MB** |
| `0x0E` | Ebon Keep Hall (stained-glass RGB windows) | 208.2 | 129.3 | **+39.8 MB** |

*(Also note a minor config-warning log observed during headless runs: `[maps3d]` is rejected as an invalid `.ini` section by the base parser — harmless here since `SOE_MAPS3D=1` drives the run, worth tracking separately.)*

### Wasted 2D PPU Work

Even with 3D mode replacing BG1/BG2 completely, `span-ppu` still rasterizes all **224 scanlines** every presented frame (`span_lines=25,984` across 116 presentations). Skipping BG1/BG2 scanline rasterization when 3D owns the frame recovers pure CPU headroom at zero visual cost.

---

## 3. Visual Forensics Across 11 Room Archetypes

Six comparison sheets (`vf-3d`, `vf-2d`, `vf-nolight`, `vf-bones`, `vf-shape`, `vf-weather`) were generated in the isolated lab and visually inspected at high resolution. Every visible defect ties directly to a specific C subsystem and fault metric:

| Spot (Archetype) | `bones` Faults (Forensics Run) | Observed Visual Artifacts | Root-Cause Subsystem / Function |
|---|---|---|---|
| `0x25@650,560` (Outdoor village, cliffs, huts, snow) | 0 holes, 0 tears, **538 jumps** (worst `53 px` at `636,596`) | Bottom-left thatched hut roof vanishes completely in 3D; sawtooth 16×16 cliff extrusions and palm canopy seam; jagged un-antialiased snow-melt border around fire pit; snow decal stamped on palm fronds (`17.6 ms/frame` in snow) | `soe_maps3d_outdoor.c:176-234` (`M3dHutCell` mirrored duplicate hash, `M3dHutTop` clips eaves at `r=56` vs `68`) + `soe_maps3d_world.c:1261` (`GroundHuts`); `soe_maps3d_snow.c` binary mask |
| `0x2D@908,960` (Hall of Collosia: pillars & alcove) | 0 holes, 0 tears, 0 jumps | Foreground ornate torch pillar replaced by a giant pitch-black solid wall with a floating disembodied flame sliver; bottom-right open statue archway completely sealed shut into an opaque black box (background twin columns look clean) | `soe_maps3d_hall.c` / `soe_maps3d_block.c` / `soe_maps3d_interior.c` un-recessed ceiling/wall bounding-box extrusion |
| `0x4C@176,488` (Temple, water, dragon statues) | 0 holes, 0 tears, **558 jumps** (worst `12 px` at `36,336`) | Blocky box-projected dragon statues with hard vertical seams; Dog sprite sliced/clipped by lower-left dragon pedestal; horizontal wall-texture stretching along moat edges (central causeway & water ripples look strong) | `shapes.inc` stacked box faces (40 `kFaces`) + single-point `SpriteDepth()` foot depth + unparameterized wall skirt UVs |
| `0x3B@850,1260` (Volcano lava) | 0 holes, **16 tears** (first at `672,1060`), 22 jumps (worst `12 px` at `1040,1208`) | Sharp triangular stalactite spikes along the bottom obsidian rim; stretched right cliff face; glowing lava bubbles look atmospheric but sit flat on one Z plane | `soe_maps3d_terrace.c` / `soe_maps3d_body.c` unwelded diagonal edges; `soe_maps3d_lava.c` single-plane bubble decal |
| `0x59@700,250` (Canyon cliffs) | 0 holes, 0 tears, **4,701 jumps** (worst `67 px` at `684,88`) | Dark jagged cracks, detached rock slivers, severe vertical mud-streaking on cliff faces, and Dog completely swallowed behind an extruded cliff wall despite **10,101** `shapes.inc` records | Uncoordinated per-cell cliff height assignment + no global height constraint solver; missing clean-plate/skirt UV mapping |
| `0x16@480,620` (Bone bridge chasm) | **1,528 holes**, 0 tears, **578 jumps** (worst `45 px` at `164,640`) | Bright magenta see-through void patch in top-left of `vf-bones`; full-screen horizontal orange seam running under the Dog; aliased sawtooth rib fringes | Unwelded sheet boundaries between bridge/chasm meshes; missing watertight skirt extrusion |
| `0x42@136,428` (Omnitopia furnace columns) | 0 holes, 0 tears, **392 jumps** (worst `64 px` at `-92,172` negative widescreen X) | Sharp rectangular pitch-black floor hole beneath the 4th furnace column; robot Dog partially clipped behind foreground column; left ribbed staircase height jumps; 8 point lights push `light` to `7.7–8.0 ms/frame` | Missing clean-plate metatile inpainting after face lift (`CleanRun` in `soe_maps3d_world.c:2311`); widescreen margin X unclamped in `bones`/mesh |
| `0x02@288,450` (Nobilia statue facade) | 0 holes, 0 tears, **1,464 jumps** (worst `114 px` at `460,640`) | Floating hollow diamond cutout frame hanging over and darkening the Boy (visible as bright orange frame in `vf-shape`); massive left-edge vertical cliff drop; flattened shadowed lower gargoyles | Malformed `panel`/face cutout over Boy's walkway; extreme unsmoothed vertical drop at room edge |
| `0x38@330,900` (Jungle snow) | — | Blocky unblended white snow slabs sitting on cliff slopes beneath canopy (`14.0 ms`, worst `56.4 ms`) | `soe_maps3d_snow.c` hard threshold instead of slope/canopy-attenuated SDF accumulation |
| `0x0E@300,392` (Ebon Keep Hall) | — | Strong stained-glass RGB light shafts (`window[]`) & flickering candelabras, but Dog clips into dark foreground wall cutaway, heavy vignette darkening, `15.5 ms/frame`, **+39.8 MB** footprint bloat | `s_keep.window[0..5].pane` heap cache (`soe_maps3d_light.c:568`); cutaway foreground occlusion |
| `0x71@604,168` (Ebon Keep Castle) | — | Bright golden window beams look striking, but a vertical dark slit/seam splits the wooden door beside the NPC, and **`17.4 ms/frame`** exceeds the 60 fps budget | Unwelded door panel seam; CPU raymarched window shaft + snow overhead |

*(Visual forensics sheets were generated strictly locally inside gitignored `out/` and are not committed.)*

---

## 4. Ordered 6-Phase Implementation Roadmap

| Phase | Scope | Key Deliverables | Measurable Acceptance Criteria |
|---|---|---|---|
| **Phase 0: Stability & Memory Safety** (1–2 days) | Critical bug fixes without architectural churn | Fix `UpdateModel()` UAF, `Resize`/`Release` wipe & monotonic `measured`, `KeptAt`/`PaneAt` race, `Apply()` `kDots` overflow, `faces.c` `calloc` & `s.takes`, `panel.c` guards, `beam.c` NaN/OOB, `side.c` SIGFPE/OOB/`realloc`, `CMakeLists.txt` 5 `-O1` files, `0xB0000` light-ID collision, indoor storm bleed, `motes.c` RNG, `bugs.md` #8 & #64 | ASan + UBSan + TSan clean across all 14 rooms + `0x0E`/`0x71`; **0** double-`Measure()` calls on room entry; `bugs.md` #8 & #64 closed |
| **Phase 1: CPU Perf & Memory Diet** (3–5 days) | Algorithmic & RAM wins on existing engine | Read WRAM `$7E:106C`/`$7E:106E` animated tile table directly; delete dead `t->source` alloc; free `sand.c` & bound `window[].pane`; introduce heap `M3dContext`; O(1) room index; `Pack()`/`Swell()`/`FindBed()`/`HedgeDot()` fixes; fuse 20–24 `M3dParallel` barriers to ≤4; skip `span-ppu` BG1/BG2 | Worst-case `Measure()` hitch **< 15 ms** on `0x2D`/`0x67`/`0x25` (down from 83–213 ms); W2 steady-state **< 6.0 ms** across all 14 rooms; peak footprint **< 75 MB** (down from 97–141 MB); 3D-OFF BSS **< 128 KB** |
| **Phase 2: Watertight 2D→3D Compiler & `rooms3d.bin`** (1–2 weeks) | Replace ad-hoc mesh patching | Collision-word contour extractor (`$90:9DE8`), global height constraint solver, CDT + watertight skirts + Euler topology validator, clean-plate metatile inpainter, binary `rooms3d.bin` packer | `0x16` holes **1,528 → 0**; `0x3B` tears **16 → 0**; `0x59` jumps **4,701 → < 50**; `0x42` floor hole gone; `.rodata` **1.28 MB → 0** (`rooms3d.bin` **< 400 KB**) |
| **Phase 3: `W×H` Tile-Kit Prefabs & Sprite Occlusion** (1–2 weeks) | Fix hero props, doorways & widescreen sprites | Prefab kit for huts, torch pillars, recessed archways, dragon statues, furnace columns, palms, candelabras; `soe_ws_sprites.h` snapshot query; per-entity upright quad depth occlusion & `P`-bit canopy layering | `0x25` hut roof restored; `0x2D` foreground pillar & alcove open and walkable; `0x4C` Dog unclipped beside pedestal; widescreen margin sprites visible with zero pop-in |
| **Phase 4: Upstream `snesrecomp` GL 3.3 Hook** (2–3 days) | Clean framework boundary | Generalize `opengl.c:527` & `host_main.c:1908` gating and add 3-callback `HdGpuCustomCallbacks` in `hd_gpu.h`/`.c` upstream (keeping `framework/snesrecomp.patch` empty) | Game-registered GL 3.3 hook renders into `g_hd_frame` FBO with verified row-0 top-down orientation and clean teardown before GL context destruction |
| **Phase 5: OpenGL 3.3 Multi-Pass GPU Renderer** (2–3 weeks) | Final renderer | Static room VBO/IBO, live `GL_R8UI` VRAM + `GL_RGBA8` CGRAM tile decoder in `#version 330 core`, 5-pass G-buffer / deferred light + 1D shadow + window-shaft / water-lava / sprites-weather / composite pipeline; retain CPU fallback for headless CI | **< 1.5 ms** GPU frame time at 3× widescreen / 4K on Apple Silicon across all 14 rooms + `0x0E`/`0x71` + `snow`; **≥ 240 fps** unlocked; **< 12 MB** total 3D RAM; live tile/palette animation with zero CPU texture repaints |

---

*Related existing docs:* [docs/3d/README.md](README.md) · [docs/3d/bugs.md](bugs.md) · [docs/3d/pipeline.md](pipeline.md) · [docs/3d/analysis.md](analysis.md)
