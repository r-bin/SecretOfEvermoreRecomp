# 3D Maps — Zero-Sampling Code Audit

> Companion to [../review.md](../review.md). Covers every `src/soe_maps3d*.c/.h` file (**48 files, 16,615 LOC**), all **3 `.inc` tables**, and all **21 `tools/renderer/**/*.mts` files**. Line numbers reflect the live checkout snapshot (`514c949+`).

---

## 1. Severity 0 / 1 — Critical Memory Safety, UB, Data Races & Crashes

| # | Severity | Location | Symbol / Path | Defect & Trigger | Concrete Fix |
|---:|---|---|---|---|---|
| 1 | **S0 (UAF)** | `src/soe_maps3d.c:498,1414,1431` | `UpdateModel()` → `ViewLevel()` → `NameRoom()` | `UpdateModel()` frees old `s_world.bg1/bg2` during `Resize` → `Release`; `ViewLevel()` calls `GameShowsHim()` → `SpriteColour()` reading dangling `s_room.bg1/bg2` before `NameRoom()` refreshes `s_room` at line 1431. | Call `NameRoom()` immediately after `UpdateModel()` (before `ViewLevel()`), or pass explicit `const M3dWorld *w` instead of reading global `s_room`. |
| 2 | **S0 (State wipe / double-measure)** | `src/soe_maps3d_world.c:55`, `src/soe_maps3d_world.c:1591` | `Release()` / `Resize()` | `memset(w, 0, sizeof *w)` wipes caller-configured `water`, `smoke`, `veil`, `bands`, `band[]`, and resets `w->measured = 0` — forcing guaranteed double `Measure()` on room-size change and stale cross-room texture reuse in `PaintHut()`/`PaintFace()` when `static read == w->measured == 1`. | Preserve caller descriptor fields across `Resize` and replace per-world `w->measured = 0` reset with a monotonic global `uint64_t g_measure_gen++`. |
| 3 | **S0 (Data race)** | `src/soe_maps3d_light.c:658,691` | `KeptAt()` / `PaneAt()` | Non-atomic multi-field reads/writes to shared `s_keep.kept` and `s_keep.window[].pane` across parallel 7 px stripes collide on tall walls and mod-512 wrapped coordinates. | Partition stripes by non-overlapping cache rows or use thread-local tile caches with atomic generation stamps; eliminate shared cache on GPU path. |
| 4 | **S0 (Stack overflow)** | `src/soe_maps3d_light.c:726` (apply loop) | `kDots = kRun * 4` (`kRun = 16`) | Fixed stack dot buffers assume `scale <= 4`; higher render scales overflow the stack arrays during lighting application. | Clamp strip batch width dynamically to `kMaxBatch / scale` or heap-allocate per-worker scratch buffers. |
| 5 | **S0 (Uninit → OOB read)** | `src/soe_maps3d_faces.c:211,224` | `M3dFacesPaint()` | `s.dot = malloc(n)` is never zeroed; uninitialized shelf-padding bytes index stack array `colour[128]` out of bounds. | Replace `malloc` with `calloc` (or `memset` padding bytes to 0) and mask/range-check `s.dot[i] & 127`. |
| 6 | **S1 (Heap over-read)** | `src/soe_maps3d_faces.c:117,184` | `M3dFaceTakes()` | `s.takes` is not grown when transitioning to a larger room with `s.faces > 0 && takes == 0`; `M3dFaceTakes()` still indexes `s.takes[i >> 2]`. | Always grow/zero `s.takes` to cover `w->w * w->h`, or guard `if (!s.takes || (i >> 2) >= s.bytes) return 0;`. |
| 7 | **S1 (NULL deref / over-read)** | `src/soe_maps3d_panel.c:85-94,118` | `M3dPanelUnder()` | Indexes `s_dot` without validating `s_panels > 0`, `s_dot != NULL`, and room-size bounds when `s_panels == 0`. | Guard `if (!s_panels || !s_dot || (size_t)at >= s_dots) return 0;`. |
| 8 | **S1 (OOB + NaN)** | `src/soe_maps3d_beam.c:31-37` | Beam mean brightness loop | `e->y1 - 40` can be negative (OOB row read); when `n == 0`, `(r+g+b)/(3*n)` produces `NaN`, bypassing `if (mean < 6)`. | Clamp `y` to `[0, h)` and guard `if (n == 0) continue;`. |
| 9 | **S1 (OOB read)** | `src/soe_maps3d.c:569` | `RecordHas()` | Missing `at + 1 < 0x300000` upper-bounds check before reading ROM/record word pair. | Add `if (at < 0 || at + 1 >= rom_size) return 0;`. |
| 10 | **S1 (OOB read/write)** | `src/soe_maps3d_world.c:1073,1261,1591,2311,2670` | `Occupy`, `GroundHuts`, `M3dWorldUpdate`, `CleanRun`, `Paint` | `Occupy()` writes negative `row` before `w->top`; `GroundHuts()` uses `at == -1`; `kMaxSide=255` reads up to 64 KB past 128 KB WRAM; `CleanRun()` indexes negative `row`; `Paint()` reads `bg2[cell + 1]` past last cell. | Clamp `row`/`cell` bounds before every table write/read; cap `cw * ch` against actual WRAM map table span. |
| 11 | **S1 (OOB / neg mod UB)** | `src/soe_maps3d_props.c:301-335` | `M3dPropsFind()` | `s_pit[-1]` underflow when `c == 0`; `any % s_flowers` can be negative (UB/OOB). | Guard `c > 0`, cast `any` to `uint32_t` before modulo, and fix `tiles2` used to hash `w->bg1` at line 301. |
| 12 | **S1 (OOB read)** | `src/soe_maps3d_block.c:99-111` | `OnTube()` | Reads past `s_swell` buffer bounds for edge coordinates. | Clamp `(x, y)` to `[0, r->w) × [0, r->h)` before indexing `s_swell`. |
| 13 | **S1 (Stack over-read)** | `src/soe_maps3d_body.c:152,198-207` | Body span builder | Fixed stack arrays `a[512]`, `b[512]`, `foot[512]`, `left[512]` over-read when span width exceeds 512 px. | Clamp span width to 512 or dynamically allocate from frame arena. |
| 14 | **S1 (Unchecked realloc)** | `src/soe_maps3d_hidden.c:44`, `src/soe_maps3d_tree.c:93` | Room buffer growth | `realloc()` assigned directly to `s_from` / `s_of` / `s_ground` without checking NULL before dereference/update. | Assign to temporary pointer, validate all allocations, fail cleanly leaving prior capacity consistent. |
| 15 | **S1 (Negative tex handle)** | `src/soe_maps3d_interior.c:234,254` | `PartTexture()` → `M3dBeginMesh()` | Passes `-1` texture handle into `M3dBeginMesh(m, -1, 0)` on missing part texture. | Guard `const int t = PartTexture(...); if (t < 0) continue;`. |
| 16 | **S1 (SIGFPE / OOB)** | `src/soe_maps3d_side.c:130-204` | `kRoughSide` builder | Potential modulo by zero (`% 0`) and negative-Y OOB indexing when building side strips. | Guard divisor `> 0` and clamp `y >= 0`. |
| 17 | **S1 (Int overflow / NaN UB)** | `src/soe_maps3d_raster.c:119-122` | `Triangle()` | Signed 32-bit fixed-point overflow UB when `du`/`dv` sit near `8000`, plus NaN-to-`int` conversion UB in `Fixed()`. | Guard with `!(fabsf(du) <= 8000.0f)` (rejects NaN too) and saturate/clamp before `int` cast. |
| 18 | **S1 (Stack risk)** | `src/soe_maps3d_smoke.c:48` | Worker plume buffer | ~72 KB per-thread stack frame risks overflow on constrained worker thread stacks. | Move buffer to heap/context scratch or `static _Thread_local` inside `M3dContext`. |

---

## 2. Severity 2 — Logic, Determinism, Visual & Performance Bugs

| Area | Location | Bug / Impact | Fix |
|---|---|---|---|
| **Light ID collision** | `src/soe_maps3d_beam.c:45` vs `src/soe_maps3d_motes.c:12` | Both emit light IDs starting at **`0xB0000`**; beams overwrite firefly/mote lights and vice versa. | Reserve disjoint ID bands (e.g., `0xB0000` motes, `0xB4000` beams) via a single enum in `soe_maps3d_light.h`. |
| **Indoor storm bleed** | `src/soe_maps3d_weather.c:161-178` | `s_sky.storm` is not zeroed when `inside == 1`, leaking outdoor storm strength into cave water (`water.c:490`), indoor haze (`air.c:152`), and indoor spores (`motes.c:146`). | Force `s_sky.storm = inside ? 0 : ...` alongside `s_sky.cover`. |
| **Draw-time RNG mutation** | `src/soe_maps3d_motes.c:22-24,339` | `M3dMotesDraw()` mutates shared `s_seed` also consumed by `fauna.c`, breaking determinism across skipped/debug frames. | Pass per-particle hash or split RNG state into simulation vs render streams. |
| **Water state bleed (same-size room)** | `src/soe_maps3d_water.c:197-210` | Same-dimensions room transition skips realloc/clear, retaining stale `high`, `speed`, `z`, `drop`, `wader`, `murk`. | Key reset on `(room_id, w, h)` and zero wave arrays on every room change. |
| **Root cause of `bugs.md` #64** | `src/soe_maps3d_water.c:235` | Any animated named non-water BG1 tile positioned over water gets registered as a waterfall in `s.fall[]`, creating phantom river rings. | Require explicit waterfall tile class or spout prefab anchor instead of generic animation check. |
| **Root cause of `bugs.md` #8** | `src/soe_maps3d_smoke.c:20,139` | `Plume.burns` is stored during discovery and never read during emission — cold fire pits keep smoking. | Check `if (!p->burns) continue;` in `M3dSmokeStep()` / emission loop. |
| **Frozen animated tiles** | `src/soe_maps3d_faces.c:205-212`, `src/soe_maps3d_side.c:217` | `faces` and `side` atlases only re-read VRAM when `w->measured` changes, freezing animated tiles on those surfaces. | Refresh dirty atlas regions using WRAM `$7E:106C`/`$7E:106E` active animation mask (or decode VRAM live on GPU). |
| **Tautology bug** | `src/soe_maps3d_body.c:207` | `if (end >= y1 - 4 || end < y1)` is always true for every integer `end`. | Confirm intended upper/lower clamp condition (`&&` or range check). |
| **Wrong tile bank hash** | `src/soe_maps3d_props.c:301` | Hashes `w->bg1` tile indices using `tiles2` base offset instead of `tiles1`. | Pass `tiles1` for BG1 lookups. |
| **Hut geometry defects** | `src/soe_maps3d_outdoor.c:163-234` | `M3dHutCell` mirrored duplicate hash always returns the left cell; `M3dHutTop` clips eaves at `r=56` instead of `68`; inner doorway cylinder back-face culled. | Replace with `hut_prehistoria_6x5` prefab with two-sided/recessed doorway portal and `r=68` eaves. |
| **`bones` false tears / NaN** | `src/soe_maps3d_bones.c:63,129` | Spatial-hash weld does not probe adjacent buckets → false tears/folds across cell boundaries; unwelded zero-area triangle yields NaN normal. | Probe 3×3×3 neighbor buckets and guard `Length(n) > 1e-6f`. |
| **Per-frame `realloc` thrash** | `src/soe_maps3d_side.c:261,274,423` | `s.set` has no `cap` field: resets `s.sets = 0` each frame and calls `realloc()` on every side quad addition. | Add `int cap;` and grow geometrically (2×), never shrinking per frame. |
| **Dead `t->source` alloc** | `src/soe_maps3d_world.c:2777` area | `s_world_model` allocates `t->source` (3.4–16 MB) despite `M3dRefreshTextures` never being called on `s_world_model`; >95% of `texture[4]` unused in described rooms. | Skip `t->source` allocation for `s_world_model` and allocate texture slots lazily. |
| **5 `.c` files stuck at `-O1`** | `CMakeLists.txt:119-121` | `soe_maps3d_tiles.c`, `soe_maps3d_tree.c`, `soe_maps3d_interior.c`, `soe_maps3d_outdoor.c`, and `soe_maps3d_profiles.c` are missing from the `-O2;-fno-math-errno;-fno-trapping-math` property list. | Add all 5 files to `set_source_files_properties(...)` at `CMakeLists.txt:119-121`. |
| **Widescreen sprite blind spots** (closed 2026-12-30: [whole sprites](../../mods/whole-sprites.md)) | `src/soe_maps3d.c` + `soe_ws_sprites.c` | `SoeMaps3dBeginFrame()` ignores `g_ppu->extraObjects`; `ReadOwners()` skips asleep entities (`$3DE1`), `SoeAliveHeld`, and spawns (`$5DC3..$6183`); `s_sprites.dot[224][256]` hardcodes 256 columns. | Expose a read-only `s_prev` snapshot query from `soe_ws_sprites.h` and widen sprite buffers to `s_frame_w`. |
| **Excessive barriers** | `light.c`, `relief.c`, `water.c`, `world.c`, `raster.c` | **20–24 `M3dParallel` barriers per frame** (`light` 10, `relief` 5, `water` 8–9, `world/raster` 4). | Fuse into ≤3–4 coarse tiled barriers on CPU; move fully to GPU. |
| **Water CPU hotspots** | `src/soe_maps3d_water.c:96,310-319` | `FindBed()` is $O((cw \cdot ch)^2)$; `Scales()` decodes 3× redundantly; `Drops()` executes ~23.5k `expf()` calls/frame with 3× accelerated decay. | Single-pass `Scales()`, distance-field `FindBed()`, precomputed Gaussian LUT for `Drops()`. |
| **Quadratic & linear hotspots** | `faces.c:69`, `block.c:49`, `hedge.c:40,86`, `terrace.c:560` | `Pack()` $O(\text{faces}^2)$, `Swell()` $100\text{M+}$ ops/tube, `M3dHedgeDot()` full 256 px VRAM hash per pixel, `M3dHedgesFind()` $O(\text{cells}^2)$, `Feet()` $O(600 \cdot N \cdot L)$, `M3dShapeAlive` linear scan. | Replace with shelf-bin $O(N \log N)$ `Pack()`, spatial grids, cached per-tile hedge flags, and O(1) per-room shape index. |

---

## 3. Complete Per-File Audit Catalog (Zero Sampling)

### A. Core 3D Engine (8 Files)

| File | LOC | Role | Key Findings / Hazards |
|---|---:|---|---|
| `src/soe_maps3d.h` | 24 | Public entry points | Clean thin header; needs `M3dContext` handle & headless fallback toggle |
| `src/soe_maps3d.c` | 1,478 | Frame loop, model switch, sprite capture, debug keys | **S0 UAF** (`498, 1414, 1431`), **S1** `RecordHas` OOB (`569`), ignores `extraObjects`, hardcoded 256-col `s_sprites.dot` |
| `src/soe_maps3d_model.h` | 165 | Mesh/vertex/texture/camera structs | `texture[4]` slots mostly unused in described rooms; `M3dVertex` lacks tangent/AO |
| `src/soe_maps3d_raster.c` | 313 | Software triangle rasterizer | **S1** `Triangle()` fixed-point overflow & NaN-to-`int` UB (`119-122`); `draw` only `0.6–2.6 ms` |
| `src/soe_maps3d_scene.c` | 239 | Camera & projection helpers | Straightforward; lacks Y-flip option for GL 3.3 `g_hd_frame` FBO contract |
| `src/soe_maps3d_world.h` | 292 | World state, tile & height structs | Heavy struct owning caller flags alongside realloc'd arrays → `Release` wipe risk |
| `src/soe_maps3d_world.c` | 2,886 | Room builder, `Occupy`, `GroundHuts`, `CleanRun`, `Paint` | **S0** `Release` `memset(w,0)` (`55`); **S1** negative row/WRAM/OOB (`1073, 1261, 1591, 2311, 2670`); dead `t->source` (3.4–16 MB) |
| `src/soe_maps3d_class.c` | 341 | Room archetype classifier | Hardcoded room-ID heuristics; should become metadata in `rooms3d.bin` |

### B. Geometry & Props (22 Files)

| File | LOC | Role | Key Findings / Hazards |
|---|---:|---|---|
| `src/soe_maps3d_tiles.c` | 338 | Tile property lookup | **Missing `-O2`** in `CMakeLists.txt:119-121`; backs `tiles.inc` (2,814 entries) |
| `src/soe_maps3d_faces.h` | 34 | Described face API | Exposes `M3dFaceTakes` / `M3dFacesPaint` |
| `src/soe_maps3d_faces.c` | 305 | Face atlas & shelf packer | **S0** uninit `s.dot` → OOB `colour[128]` (`211, 224`); **S1** `s.takes` over-read (`117, 184`); $O(N^2)$ `Pack()` (`69`); frozen anim tiles |
| `src/soe_maps3d_panel.h` | 24 | Panel overlay API | Exposes `M3dPanelUnder` |
| `src/soe_maps3d_panel.c` | 223 | Vertical/slanted panels | **S1** NULL/bounds deref in `M3dPanelUnder` (`85-94, 118`); ~4 MB heap |
| `src/soe_maps3d_hall.c` | 374 | Hall walls & columns | Contributes to `0x2D` un-recessed alcove / monolith occlusion |
| `src/soe_maps3d_side.c` | 506 | Rough side-strip builder | **S1** `kRoughSide` `% 0` & neg-Y OOB (`130-204`); **per-frame `realloc`** (`261, 274, 423`); frozen anim tiles |
| `src/soe_maps3d_hidden.c` | 88 | Hidden-tile mask | **S1** unchecked `realloc` (`44`) |
| `src/soe_maps3d_terrace.c` | 700 | Cliff/terrace height & wall emitter | `Feet()` $O(600 \cdot N \cdot L)$ (`560`); unwelded diagonal edges drive `0x3B` tears |
| `src/soe_maps3d_body.c` | 332 | Solid-body span extractor | **S1** stack `a[512]`/`foot[512]` over-read (`152, 198`); tautology bug (`207`) |
| `src/soe_maps3d_boss.c` | 88 | Boss room special cases | Small hardcoded room overrides |
| `src/soe_maps3d_props.h` | 73 | Foliage/pit/flower API | Exposes `M3dPropsFind` / `M3dPropsLook` |
| `src/soe_maps3d_props.c` | 763 | Ferns, gourds, bushes, crystals, flowers, pits | **S1** `s_pit[-1]` & neg `% s_flowers` (`301-335`); hashes `w->bg1` with `tiles2` |
| `src/soe_maps3d_block.c` | 348 | Blocks, cards & tubes | **S1** `OnTube` OOB past `s_swell` (`99-111`); `Swell()` $100\text{M+}$ ops/tube (`49`) |
| `src/soe_maps3d_hedge.c` | 160 | Hedge detection & texturing | `M3dHedgesFind` $O(\text{cells}^2)$ (`40`); `M3dHedgeDot` full 256 px VRAM hash/pixel (`86`) |
| `src/soe_maps3d_tree.c` | 174 | Tree trunks & canopies | **Missing `-O2`** (`CMakeLists.txt`); **S1** unchecked `realloc` (`93`) |
| `src/soe_maps3d_wood.c` | 153 | Wooden props & fences | Clean small emitter; folds cleanly into prefab kit |
| `src/soe_maps3d_interior.c` | 278 | Interior props & recesses | **Missing `-O2`** (`CMakeLists.txt`); **S1** `M3dBeginMesh(m, -1, 0)` (`234, 254`) |
| `src/soe_maps3d_outdoor.c` | 288 | Huts & outdoor domes | **Missing `-O2`** (`CMakeLists.txt`); `M3dHutCell` mirrored duplicate hash (`163-178`); eaves clipped at `r=56` vs `68` (`185, 196`); back-face doorway |
| `src/soe_maps3d_profiles.c` | 48 | Height profile lookup | **Missing `-O2`** (`CMakeLists.txt`); trivial table helper |
| `src/soe_maps3d_bones.h` | 22 | Mesh validator API | Exposes tear/jump/hole counters |
| `src/soe_maps3d_bones.c` | 563 | Weld & topology checker | Missing 3×3×3 adjacent-bucket probe → false tears; zero-area tri NaN (`63, 129`); ~10–15 MB heap |

### C. Lighting, Water & Weather (18 Files)

| File | LOC | Role | Key Findings / Hazards |
|---|---:|---|---|
| `src/soe_maps3d_light.h` | 87 | Lighting API & types | Needs disjoint light-ID band enum (`beam` vs `motes`) |
| `src/soe_maps3d_light.c` | 1,456 | Raymarched lighting, shadows, windows, halo | **50–68% of frame time**; **S0** `KeptAt`/`PaneAt` race (`658, 691`); **S0** `kDots` overflow; **84 MB** `window[0..5].pane` + **8 MB** `kept` + **8.8–17.7 MB** `Job`; 10 barriers/frame |
| `src/soe_maps3d_relief.c` | 86 | Per-frame normal/relief pass | 5 `M3dParallel` barriers/frame; completely replaced by baked vertex/normal/AO in GPU pipeline |
| `src/soe_maps3d_lava.h` | 22 | Lava API | Clean thin header |
| `src/soe_maps3d_lava.c` | 260 | Lava flow & bubbles | Visually strong in `0x3B`; bubbles sit flat on one Z plane |
| `src/soe_maps3d_beam.h` | 14 | Beam API | Clean thin header |
| `src/soe_maps3d_beam.c` | 151 | Window/pillar light beams | **S1** `e->y1 - 40` OOB & `n == 0` NaN (`31-37`); **ID collision `0xB0000`** (`45`) |
| `src/soe_maps3d_smoke.h` | 17 | Smoke API | Clean thin header |
| `src/soe_maps3d_smoke.c` | 205 | Fire/vent plumes | **S1** 72 KB stack frame (`48`); **`bugs.md` #8** (`burns` stored at `20, 139`, never read) |
| `src/soe_maps3d_water.h` | 37 | Water API | Clean thin header |
| `src/soe_maps3d_water.c` | 878 | Shallow-water wave sim, ripples, foam | **19–84 MB** full-map arrays; **same-size room bleed** (`197-210`); **`bugs.md` #64** (`235`); $O(N^2)$ `FindBed()` (`96`); 23.5k `expf()`/frame (`319`); 3× `Scales()` decode; 8–9 barriers |
| `src/soe_maps3d_weather.h` | 102 | Sky & weather state | Clean enum definitions |
| `src/soe_maps3d_weather.c` | 227 | Storm, rain, snow, sand state machine | **Indoor storm bleed**: `storm` not zeroed when `inside == 1` (`161-178`) |
| `src/soe_maps3d_air.c` | 280 | Fog & atmospheric haze | Inherits un-zeroed indoor `storm` (`weather.c`) |
| `src/soe_maps3d_motes.c` | 428 | Fireflies, spores, sparks | **ID collision `0xB0000`** (`12`); **draw-time `s_seed` mutation** (`22-24, 339`) |
| `src/soe_maps3d_fauna.c` | 332 | Birds, bugs, ambient creatures | Shares corrupted `s_seed` with `motes.c` |
| `src/soe_maps3d_sand.c` | 169 | Desert sand drift heightfield | **Leaks 4–16 MB** when leaving desert rooms (arrays only freed on resize, never room exit) |
| `src/soe_maps3d_snow.c` | 244 | Snow accumulation & melt | Hard binary fire-pit melt border (`0x25`); blocky cliff slabs (`0x38`); pushes `0x25`/`0x71` past `16.67 ms` |

### D. Generated `.inc` Data Tables (3 Files)

| File | Lines | Disk Size | Contents & Issue |
|---|---:|---:|---|
| `src/soe_maps3d_shapes.inc` | 56,453 | 3.19 MB | `kPoints`, `kDescribed` (50 rooms), `kClean` (30 rooms), `kSunny`, `kFaces` (20 rooms); ~1.28 MB `.rodata`, linear scans |
| `src/soe_maps3d_tiles.inc` | 2,816 | 128 KB | 2,814 tile metadata rows |
| `src/soe_maps3d_rough.inc` | 1,851 | 120 KB | ~1,861 rough entries across 47 `kRough*` kinds |

### E. Renderer Tooling (`tools/renderer/**/*.mts` — 21 Files)

| File | LOC | Role | Key Findings / Hazards |
|---|---:|---|---|
| `tools/renderer/decoder.mts` | 22 | Minimal tile decoder | Clean helper |
| `tools/renderer/heights.mts` | 155 | Height-sheet visualizer | Writes `docs/3d/heights/*.png` |
| `tools/renderer/lab.mts` | 324 | Isolated build/run harness | Header-change tracking gap, unbounded `cc` fan-out, PID lock race (`138-141`), 256 px `flat()` width assumption, Dog `x-20` unsigned wrap |
| `tools/renderer/mesh.mts` | 220 | TS mesh prototype | Superseded by CDT spec |
| `tools/renderer/outdoor.mts` | 165 | Outdoor prop generator | Mirrors C hut assumptions |
| `tools/renderer/profiles.mts` | 70 | Room height profiles | Static profile dump |
| `tools/renderer/raster.mts` | 88 | TS software rasterizer | Debug-only helper |
| `tools/renderer/render.mts` | 60 | Offline render driver | Thin CLI |
| `tools/renderer/scene.mts` | 99 | Scene setup helper | Thin CLI |
| `tools/renderer/shots.mts` | 82 | Batch screenshot runner | **`process.env` mutation race** across concurrent `Promise.all` workers (`62`) |
| `tools/renderer/survey.mts` | 171 | Room survey metrics | Useful baseline collector |
| `tools/renderer/tour.mts` | 107 | Multi-room look-sheet tour | Depends on `lab.mts` |
| `tools/renderer/rooms/cliffs.mts` | 343 | Cliff contour & `settle()` | `settle()` (`172`) wraps east/west rows across map boundary |
| `tools/renderer/rooms/draw.mts` | 149 | Room debug renderer | Clean helper |
| `tools/renderer/rooms/facts.mts` | 107 | Extracted room facts | Omits authoritative `$90:9DE8` sub-cell shapes |
| `tools/renderer/rooms/room.mts` | 119 | Room loader | Reads ROM directly |
| `tools/renderer/rooms/rooms.mts` | 203 | Curated room definitions | Hand-authored per-room specs; does not scale past ~50 rooms |
| `tools/renderer/rooms/shape.mts` | 371 | Shape primitives | Emits disconnected boxes/ramps without shared-vertex topology |
| `tools/renderer/rooms/shapes.mts` | 231 | `shapes.inc` emitter | `kMaxPanels=1024` overcount (`200-202`), missing `kMaxCorners=128` check, silently drops `>512 px` faces (`189`), omits `everscript-vscode` from hash, slanted `planes` `foot[0][1]` break |
| `tools/renderer/rooms/solids.mts` | 56 | Solid box helper | `box()` (`15`) drops `casts` / `takes` flags from all 4 side faces |
| `tools/renderer/rooms/tiles.mts` | 70 | `tiles.inc` emitter | Clean generator |

---

## 4. Memory Ledger & Silent Capacity Caps

### Static BSS (~8.5 MB, Paid Even When 3D Is OFF)

Across the 48 C/H files, file-scope `static` arrays (`s_sprites.dot[224][256]`, `body[kMaxSide * kMaxSide]`, `s_panel[]`, `s_corner[]`, `s_card[]`, `s_mask[]`, `s_plume[]`, etc.) reserve roughly **~8.5 MB of static BSS** at process start even if the player never enables 3D maps. Consolidating all mutable state into a single heap-allocated `M3dContext` drops 3D-OFF BSS to **< 64 bytes** (one pointer).

### Dynamic Heap Allocations & Permanent Leaks (3D ON)

| Subsystem | Allocation | Typical / Worst Size | Lifecycle |
|---|---|---:|---|
| `light.c` | `s_keep.window[0..5].pane` | **14–84 MB** (6 × 14 MB) | Retained; `0x0E` confirmed **+39.8 MB** footprint vs `0x25` |
| `light.c` | `s_keep.kept` | **8 MB** | Retained permanently |
| `light.c` | `Job` worker scratch | **8.8–17.7 MB** | Retained across frames |
| `water.c` | Full-map wave/bed arrays (`high`, `speed`, `z`, `pool`, `rim`, `beach`, `seen`, `sunk`, `shore`) | **19–84 MB** | Never freed on leaving water room |
| `sand.c` | `high`, `sand`, `awake` | **4–16 MB** | **Permanent leak** on leaving desert room |
| `bones.c` | Spatial-hash & weld tables | **10–15 MB** | Retained across validator runs |
| `world.c` | Dead `t->source` in `s_world_model` | **3.4–16 MB** | Never read (`M3dRefreshTextures` unused on `s_world_model`) |
| `panel.c` | `s_dot` full-room mask | **~4 MB** | Retained |
| `faces.c` | `s.dot` atlas + `s.takes` | **~2 MB** | Retained |
| `side.c` | `s.set` quad array | **~1.3 MB** | Per-frame `realloc()` thrash |

### Silent Capacity Caps

| Cap / Limit | Location | Behavior When Exceeded |
|---|---|---|
| `kMaxPanels = 1024` | `tools/renderer/rooms/shapes.mts:200` / `panel.c` | Build error (overcounted vs actual C limit) |
| `kMaxCorners = 128` | `panel.c` (missing check in `shapes.mts`) | Silent runtime truncation |
| `faces > 512 px` | `tools/renderer/rooms/shapes.mts:189` | **Silently dropped** (`return []`) |
| `kMaxFaces = 4096`, `kMaxBars = 24` | `tools/renderer/rooms/shapes.mts:200` | Cap per room |
| `kDots = kRun * 4 = 64` | `soe_maps3d_light.c` | **Stack overflow** for `scale > 4` |
| `kMaxSide = 255` | `soe_maps3d_world.c:27` | Reads up to 64 KB past 128 KB WRAM |
| `kPanesKept = 6` | `soe_maps3d_light.c:553` | Evicts/re-allocates panes beyond 6 windows |
| `kKept = 512` | `soe_maps3d_light.c:553` | Wraps mod 512, causing cache collisions on large rooms |
| `a[512]` / `foot[512]` | `soe_maps3d_body.c:152,198` | Stack over-read beyond 512 px span |
| `s_sprites.dot[224][256]` | `soe_maps3d.c` | Drops widescreen side-margin sprites (`> 256` px) |
