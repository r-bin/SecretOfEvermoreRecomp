# 3D Maps Mode: Architecture, Mesh Conversion, and Performance Review

- **Date:** 2026-12-26
- **Commit reviewed:** `f66e55f` (branch `develop`, plus noted working-tree state of `src/soe_maps3d_*.inc` / `tools/renderer/`)
- **Scope:**
  - `48` C/H files (`35` `.c`, `13` `.h`), `16,615` lines under `src/soe_maps3d*`
  - `3` generated/hand-maintained data includes (`58,928` lines, `3.27 MB`):
    - `src/soe_maps3d_shapes.inc` (`54,254` lines, `3,018,886` bytes, `51` rooms: `60,608` `kPoints`, `15,344` `kDescribed`, `24,692` `kClean`, `9,153` `kFaces`, `3` `kSunny`)
    - `src/soe_maps3d_tiles.inc` (`2,816` lines, `127,909` bytes, `2,814` tile-hash entries)
    - `src/soe_maps3d_rough.inc` (`1,858` lines, `120,564` bytes, `1,861` `kRough*` entries across `47` distinct opcodes)
  - Tooling under `tools/renderer/` and documentation under `docs/3d/` and `docs/renderer/`
  - Host integration points in `src/main.c`, `CMakeLists.txt`, and upstream `snesrecomp/runner/src/desktop/`

---

## 1. Executive Summary

### What Works Exceptionally Well

Before dissecting the structural debt, it is worth stating plainly that this 3D mode already gets the hardest foundational decisions right:

1. **Zero-ROM-asset legal hygiene.** Every texture dot is decoded live from VRAM and CGRAM each frame. Palette cycles, tile animations, fades, and SNES colour math follow automatically, and git stores only geometry, hashes, and rules—no ROM bytes, ripped graphics, or screenshots.
2. **Mathematically clean 2D-compatible projection.** World point `(x, y_up, z_south)` projects to screen `(x, z - y)` (`M3dProject` in `src/soe_maps3d_raster.c`). This gives an exact regression oracle (`SOE_MAPS3D_DEPTH=flat` differs by `< 1 %` across 121+ of 127 rooms) and eliminates manual UV authoring for ortho-derived surfaces.
3. **Genuinely clever CPU lighting and water.**
   - Omnidirectional horizon-map shadows (`LookRound` in `src/soe_maps3d_light.c`: `24` lights × `512` directions × `48` rings) replace per-pixel ray marching for point lights.
   - A modulo-512px world-space static light cache (`Kept` + `Pane`), 16-pixel SIMD-friendly runs (`Apply`), checkerboard band passes (`j.odd`), and edge-preserving shadow-only blur (`Soften`).
   - A real-time 2D wave-equation water simulation (`src/soe_maps3d_water.c`) with refraction, precomputed caustic nets, shore foam, reflections, wading attenuation, and collision-driven currents.
4. **Strong QA and verification tooling.** `tools/renderer/lab.mts flat`, `lab.mts sync` (byte-identical guest-state parity), `survey.mts` (whole-game tear/jump metrics), `tour.mts` (9-viewpoint side-by-side sheets), `heights.mts`, and the `bones` skeleton view (`src/soe_maps3d_bones.c`) provide objective guardrails that most romhack/recomp renderers lack.

### Core Diagnosis

Despite strong foundations, `docs/3d/judged.md` records **0 of 122 rooms at rating 5/5** (`73` at 4, `49` at 3; `0` at 2 after recent repairs) and `docs/3d/bugs.md` tracks 130+ visual defects. The root cause is not lack of tuning effort—it is that **the renderer has outgrown its original "two 4×4px heightfield rubber sheets" model**. Three coupled bottlenecks now dominate quality, speed, and maintainability:

1. **Nine overlapping geometry systems** fight over the same pair of 2.5D heightfields (`w->low`, `w->high`), producing fragile pass-order interactions, sawtooth edges, corner warping, and ad-hoc side-wall/inpainting patches.
2. **Affine CPU software rasterization** forces `kSpan = 16` triangle subdivision across modelled geometry, burns 12–15 thread-pool barriers per frame, wastes ~90–180 MB on oversized caches, and leaves the OpenGL 3.3 context + `render_hd_surface` hook in `snesrecomp` unused.
3. **An unscalable data and authoring pipeline.** `src/soe_maps3d_shapes.inc` has reached `3.02 MB` / `54,254` lines for just 51 rooms, is linearly scanned inside hot loops, and is generated from `shape.json` / `things.json` / `gen.mts` sources kept untracked on a single machine.

---

## 2. How to Properly Turn 2D SNES Maps into 3D Meshes

### 2.1 Why Two 4×4px Heightfields Break Down on 3/4 Oblique Pixel Art

Evermore's maps are 3/4 oblique 2D art with vertical facades, overhangs, diagonal walls, rounded props, and multi-layer technical tricks. Trying to encode that as two 4px heightfields (`w->low` for BG2, `w->high` for BG1) hits four fundamental walls:

1. **Infinite-slope walls and overhangs.** A vertical east, west, or north wall has zero horizontal extent in the 2D projection, so a 4px heightfield grid turns it into stretched fans, teeth, slits, and black wedges (`bugs.md` #2, #15, #23, #44, #49, #94). Compensating for this spawned **nine separate side-wall synthesizers**:
   - `Wrapped()` (`src/soe_maps3d_world.c`)
   - `Sides()` (`src/soe_maps3d_world.c`)
   - `FaceSides()` (`src/soe_maps3d_world.c`)
   - `M3dSide()` / `M3dSideJoins()` (`src/soe_maps3d_side.c`)
   - `Seams()` (`src/soe_maps3d_world.c`, `kM3dFills` hole-filler)
   - `PitSides()` / `PitWalls()` (`src/soe_maps3d_world.c`)
   - `PipeSides()` (`src/soe_maps3d_world.c`)
   - `Blocks3d()` (`src/soe_maps3d_world.c`)
   - `M3dBacksModel()` (`src/soe_maps3d_panel.c`)

2. **Grid-aligned knots vs. diagonal and curved art.** Cliff rims, diagonal balustrades, round towers, and furniture silhouettes do not fall on 4px node lines. Averaging heights at shared corners (`M3dCornerOf`) bends straight edges into waves and cushions (`bugs.md` #32, #36, #37, #44, #130). Breaking corners when `|Δh| > kEdge` (`10`) or `kTear` (`24`) opens cracks that `Seams()` papers over. The proof is already in `docs/3d/progress.md`: moving the cliffs of `0x59` and `0x67` from heightfield sheets to explicit `faces.c` quads via `tools/renderer/rooms/cliffs.mts` dropped tears in both rooms to **0** immediately—and revealed that the unused heightfield sheet behind those faces still accounted for **42,765 invisible jumps** (`15,542` in `0x59`, `27,223` in `0x67`).

3. **Disocclusion and missing backfaces.** As measured in [analysis.md](analysis.md), `42 %` of visible BG1 dots have nothing painted behind them on BG2. Instead of solving clean-plate inpainting once in tile/metatile space, the renderer currently runs **twelve ad-hoc pixel/tile fallback paths** inside the `Paint()` inner loop (`src/soe_maps3d_world.c`):
   `Bare`/`w->beside`, `Beside`, `BelowRoof`, `FloorBelow`, `Speck`, `M3dHiddenDot`, `M3dPanelUnder`, `M3dBlockDot`, `M3dPropsBare`, `M3dTreeDot`, `M3dHedgeDot`, and `hut_bare`. When two paths disagree, the result is duplicated tabletop lids, upward petal stripes, and exposed sky squares (`bugs.md` #5, #6, #41, #61, #67, #115, #120).

4. **Pass-ordering fragility across nine competing geometry systems.** Every frame of `Measure()` and `M3dWorldModel()` negotiates between:
   1. Hand-made hut profiles (`src/soe_maps3d_interior.c`, `src/soe_maps3d_outdoor.c`, `src/soe_maps3d_profiles.c`)
   2. Tile-hash table (`src/soe_maps3d_tiles.inc`, `2,814` entries)
   3. Hand-written rough rules (`src/soe_maps3d_rough.inc`, `1,861` entries, **`47` distinct `kRough*` opcodes**)
   4. General heuristic heightfield (`Rise`, `RiseUpright`, `Carry`, `Cover`, `Beds`, `Woods`, `M3dPieces`)
   5. Room-archetype modules (`terrace.c`, `hall.c`, `body.c`, `wood.c`, `boss.c`, `hidden.c`)
   6. Prop/volume extruders (`props.c`, `hedge.c`, `block.c`, `tree.c`)
   7. Described heightfield shapes (`shapes.inc` `kDescribed`: `kFloorAt`, `kWallOn`, `kRampAlong`, `kDomeOver`, `kConeOver`)
   8. Exact cutout panels & `planes` mode (`src/soe_maps3d_panel.c`: `kPanelOn`, `kPlaneOn`, `kBackOn`, `kSideOn`)
   9. True 3D quads (`src/soe_maps3d_faces.c`: `kFaces`, `9,153` quads)

   [lessons.md](lessons.md) repeatedly documents the cost of this layering: a later rule silently overwrites an earlier room description (`0x67` bug rule erasing cliffs), a tile entry breaks a wall (`Block` vs `Card`), or an old `rough.inc` line lingers after a room gets a description (`Post` rows tearing a new deck).

### 2.2 The Target 3D Mesh Conversion Architecture

`src/soe_maps3d_faces.c` + `tools/renderer/rooms/cliffs.mts` + `tools/renderer/rooms/solids.mts` already prove the right paradigm. Rather than keeping a 4px heightfield as the primary representation and bolting 3D patches onto it, invert the architecture into **three clean mesh layers**:

```text
  Layer 0: Exact Elevation Polygons   ──▶  Triangulated flat/ramped plateaus, water planes, pit rims (with holes)
  Layer 1: Watertight Extruded Solids ──▶  Walls, cliffs, houses, bridges, stairs, arches, pillars (closed + UV-tiled sides)
  Layer 2: Separated 3D Props & Plate ──▶  Tile-kit prefabs (cylinders, boxes, cards, trees) + tile-space clean-plate fill
```

#### Layer 0 — Exact Triangulated Elevation Polygons
- Trace each contiguous floor, plateau, ramp, water basin, and pit rim as an **exact 2D polygon with holes** (generalizing `patches()` and Douglas-Peucker `cuts()` from `tools/renderer/rooms/cliffs.mts`).
- Triangulate once with earcut or constrained Delaunay instead of stamping a uniform 4×4px grid.
- **Payoff:** 10–30× fewer terrain triangles, razor-straight diagonal edges and cliff rims, zero corner-averaging warp, and no need for `Seams()`.

#### Layer 1 — Watertight Extruded Solids & Reusable Tile-Kit 3D Prefabs
- Every wall, cliff, house, bridge, staircase, pillar, and archway becomes a **closed 3D solid**: top cap + vertical/sloped side walls + explicit back/underside where camera depth can reveal it.
- Store **analytical per-face (or crease-split smooth) normals** directly on vertices, and reference a clean front-wall **material swatch rectangle** in the live room texture for hidden sides. This replaces all nine side-wall synthesizers with one UV-tiling rule.
- **Biggest untapped leverage — modular tile-kit prefabs.** [analysis.md](analysis.md) notes that `304` shared tile graphics cover `3,117` of `9,883` BG1 pieces, and entire regions reuse one tileset (Nobilia stone, Act 3 castle masonry, Act 4 space station walls, jungle flora, cave cliffs). Upgrade `tiles.inc` from `{is, stands, foot, height, shines}` to a **Tile & Multi-Tile 3D Kit** (single 16×16 and W×H pattern prefabs):
  - `cuboid` (crates, tables, counters, wall blocks, pedestals)
  - `lathe` / `cylinder` (pots, urns, barrels, columns, wells, round towers)
  - `bevel_pillar` / `arch_jamb` (temple columns, castle doorways, buttresses)
  - `cutout_card` (flowers, mushrooms, torches, painted NPCs, signs, hanging banners)
  - `tree_rig` (solid trunk cylinder + 1–2 offset canopy sheets)
  - `floor` / `ramp` / `water` / `pit` / `emitter`

  Describing one tileset once yields clean, watertight 3D geometry across 10–20 rooms instead of hand-writing per-room coordinates in `rough.inc` or 9,000 raw quads in `shapes.inc`.

#### Exploit Exact ROM/WRAM Metadata Instead of Rasterized Guesses
- **Exact collision geometry.** WRAM `$7F` collision words already encode 45° diagonal half-tiles, 8-direction stair/current drift vectors, plane transitions (bits 6/12), entity gates, and cuttable grass stamps. Extract floor contours directly from the collision tile definitions rather than sampling 4×4px nodes.
- **Global height constraint solver.** [lessons.md](lessons.md) observes that *"heights that agree with each other are the right ones."* Formalize that offline as a small constraint graph:
  - Nodes: connected walkable floor/plateau regions.
  - Edges: straight stairs (`Δy = 0.5 × run`), side stairs (`Δy = run`), ladders, and painted cliff-face heights (`foot_y - rim_y`).
  - Solve globally (BFS with cycle-consistency checks or least-squares) to assign consistent multi-level heights and automatically flag contradictory edges before anyone inspects the room visually.

#### Layer 2 — Clean-Plate Inpainting in Metatile Space
- Perform background reconstruction **offline/at room load in metatile space** (clean-tile substitution + exemplar patch matching using adjacent floor/wall metatiles), rather than pixel-level fallbacks inside `Paint()`.
- Once a prop (flower, crate, barrel, hut, NPC) is lifted into Layer 2, its footprint on Layer 0 holds coherent ground dots—eliminating upward petal stripes (`bugs.md` #6), dark hollows behind huts (`bugs.md` #5), and exposed sky squares (`bugs.md` #67).

#### Proper 3D Sprite Placement & Occlusion
`DrawSprites()` (`src/soe_maps3d.c`) currently calls `M3dProject()` **three times per visible sprite pixel**, decodes BG1/BG2 bitplanes per pixel in `SpriteColour()`, and hides sprites using magic alpha-channel slack constants (`kThingSlack = 6`, `kGroundSlack = 56`, `kRoofReach = -12` in `FillBehind`). Move to:
- **Quad-based sprites:** one upright camera-facing body quad anchored at `(x, level, feet + level)` + one flat ground-shadow quad on `level`.
- **Wall-clipping prevention:** apply a small cylinder depth-bias or camera-ray push-out along the entity's ground footprint so sprites next to cliffs and pillars are never sliced to a thin strip (`bugs.md` #4).
- **Post-3D UI/FX pass:** render damage numbers, floating icons, and screen-space indicators after the 3D scene so they are never torn across depth slopes (`bugs.md` #58).
- **Smooth canopy cutout:** replace hard occlusion of the Boy and Dog under overhead leaves (`bugs.md` #9, #123) with a soft dither/alpha halo around the player when a canopy sits between camera and feet.

---

## 3. Performance Review

Current measured headless CPU timings (`docs/renderer/speed.md`, 2026-12-25, 3× widescreen, dramatic light, lamps on) are **4.8–8.8 ms/frame on Apple M4** and **10.4–20.6 ms/frame on 2 virtual cores**, well improved over 2026-12-24 but still leaving little headroom for weaker CPUs, heavier rooms, or room-transition hitches.

### 3.1 Tier 1 — Immediate, Low-Risk CPU Wins

#### 1. Fix Missing Compiler Optimization Flags in `CMakeLists.txt`
In `CMakeLists.txt` lines 113–119, five 3D source files are **missing** from the `-O2;-fno-math-errno;-fno-trapping-math` property list:
- `src/soe_maps3d_tiles.c` (scans the 3.02 MB `shapes.inc`!)
- `src/soe_maps3d_tree.c`
- `src/soe_maps3d_interior.c`
- `src/soe_maps3d_outdoor.c`
- `src/soe_maps3d_profiles.c`

In quick builds they compile at `-O1`. Adding them—and testing `-O3` plus `restrict` qualifiers on hot pixel pointers in `raster.c`, `light.c`, `water.c`, and `world.c`—is essentially free speed.

#### 2. Index `soe_maps3d_shapes.inc` by Room (`O(1)` vs. `O(N)`)
Every lookup helper in `src/soe_maps3d_tiles.c` linearly scans the full `15,344`-entry `kDescribed`, `24,692`-entry `kClean`, or `9,153`-entry `kFaces` array. Worst case: `Alive()` in `src/soe_maps3d_world.c` calls `M3dShapeAlive()` per map cell during `FindEmitters()`:
- On an `80 × 82` room (`6,560` cells) × `15,344` entries ≈ **100 million iterations** just to test whether a cell holds a described animal/person.
- `shapes.mts` already iterates rooms in sorted order; emit a 257-entry offset index (`kDescribedAt[257]`, `kCleanAt[257]`, `kFacesAt[257]`) so every room query hits only that room's slice.

#### 3. Fix `O(N²)` Face Atlas Packing in `Pack()`
`Pack()` (`src/soe_maps3d_faces.c` lines 69–80) checks whether each face's paint rect is contained inside any earlier face via a nested loop (`k = 0..i-1`). For `0x59` canyon (~`3,600` faces), that is roughly **6.5 million containment checks** on every room measure. Sorting by `(layer, x, y)` or hashing into a coarse spatial grid reduces packing to `O(N log N)`.

#### 4. Eliminate Room-Entry and Mid-Play `Measure()` Hitches
`WatchTiles()` (`src/soe_maps3d_world.c`) discovers animated tiles lazily by diffing VRAM frame-to-frame, triggering full single-threaded `Measure()` rebuilds repeatedly on room entry (`0x25` re-measures **9 times in its first 6 seconds** per `world.md`), allocating and freeing ~12 temporary heap buffers every time.
- **Direct game-state shortcut:** Evermore's tile-animation streamer `90A1B4_map_anim_tile_channel_tick_and_vram_stream` is **already bound** in `CMakeLists.txt` (`SOE_BOUND_C`). Reading the active animation channel table directly from WRAM on room entry identifies every animated VRAM tile on **frame 1**—eliminating lazy discovery and repeated re-measurements.
- Decouple emitter/water tile updates from full geometry rebuilds, reuse persistent scratch arenas instead of `malloc`/`free` per measure, and move heavy room builds onto a background worker with double-buffered `M3dWorld` state.

#### 5. Cut Redundant VRAM Copies and ~400 MB/s Framebuffer Traffic
- **Three separate VRAM scans per frame:** `SoeMaps3dBeginFrame()` copies all `64 KB` of VRAM; `WatchTiles()` `memcmp`s and copies another `64 KB`; `Repaint()` scans `0x800` tiles and copies dirty ones again. Unify these into one dirty-tile bitmap updated once per frame.
- **Unnecessary framebuffer copy/diff in `SoeMaps3dPresent()`** (`src/soe_maps3d.c` line 1468): at 3× widescreen (`1026 × 672 × 4 = 2.76 MB`), each frame currently executes:
  1. `Shrink()`: reads `2.76 MB` (`s_window`), writes `0.31 MB` (`s_field`).
  2. `memcpy(s_after, px, ...)`: copies `0.31 MB`.
  3. `SoeMaps3dPresent()` `memcpy(s_present, s_window, ...)`: copies `2.76 MB`.
  4. Pixel-by-pixel diff of `px` vs `s_after` over `342 × 224` (`0.61 MB`).
  That is **~6.75 MB/frame (~405 MB/s at 60 fps)** of pure copy/diff traffic. Writing overlay/HUD directly onto `s_window` (or using a dirty-rect/alpha overlay buffer from the other mods) eliminates `s_present` and `s_after`.
- **Skip redundant PPU BG1/BG2 rendering:** when 3D mode replaces the field, the software PPU still renders full BG1/BG2 even though `KeepWindows()` only reads BG3.

#### 6. Reduce Thread-Pool Barrier Overhead
A single frame triggers **12–15 separate `M3dParallel()` barriers** (`Paint`, `WaterPaint`, `ProjectBand`, `DrawBand`, `Opaque`, `Places`, `ReliefRead`, `LookRound`, `Rays` even, `Rays` odd, `Soften` X, `Soften` Y, `Gather`, `Apply`, `Shrink`). On macOS Mach semaphores, waking and parking up to 7 worker threads 15 times per frame adds measurable scheduling overhead (~0.5–1.5 ms/frame under contention):
- Fuse `Opaque` into `DrawBand` / `Apply`.
- Fuse `Places` + `ReliefRead` (both read depth and sample `px`).
- Fuse `Gather` + `Apply` + `Shrink` into one pass per band (keeping `Lift`'s 1-frame-lagged scalar, which is already exponentially smoothed by `0.08`).
- In `Rays`, dispatch `kBands / 2` work items per parity instead of waking 32 bands where half immediately `return`.
- Add a brief atomic spin-wait before `SDL_SemWait()` so workers stay warm between back-to-back passes.

### 3.2 Tier 2 — Software Rasterizer & Memory Footprint Fixes

| Bottleneck | Where | Impact & Fix |
|---|---|---|
| **Unbinned band loops** | `DrawBand()` (`src/soe_maps3d_raster.c`) | Every band iterates all meshes and all `kGroup` (32-triangle) groups. Bin group indices into `band_lo..band_hi` during `M3dLookAt()` to skip >90% of loop iterations. |
| **No backface culling** | `faces.c`, `block.c`, `panel.c`, `world.c` | Nearly all calls pass `one_sided = 0`. Enable `one_sided = 1` on closed solid meshes (`faces`, `block`, `hall` backs/sides) once winding is normalized. |
| **Affine-only triangle stepping** | `Triangle()` (`src/soe_maps3d_raster.c`) | Affine stepping forces `kSpan = 16` geometry subdivision in `faces.c`, `panel.c`, `block.c`, and `world.c` (5–10× extra triangles). Switch to perspective-correct span stepping (divide `u/w, v/w, 1/w` every 16 screen pixels) and remove `kSpan` subdivision. |
| **Per-pixel sprite projection** | `DrawSprites()` (`src/soe_maps3d.c`) | Calls `M3dProject()` 3× per visible sprite pixel and decodes BG1/BG2 bitplanes per pixel. Replace with projected entity quads. |
| **Oversized window light cache (~88.1 MB)** | `s_keep.window[0..5].pane` (`src/soe_maps3d_light.c` lines 601–603) | `6 × 512 × 512 × 2 × sizeof(Pane) (28 B) = 88.1 MB` allocated and never freed, causing heavy L2/L3 cache pressure. Window beams are soft: store them at 2×2 or 4×4 map-pixel resolution (4–16× smaller) or per screen-visible tile. |
| **Static light/horizon buffers (~13.1 MB)** | `s_keep.kept` (`8.4 MB`), `s_horizon` (`4.7 MB`) | Compact `Kept` fields (`uint16_t` height, tighter packing) and allocate `s_horizon` dynamically for active lights only. |
| **Full-map water arrays (~88 MB worst case)** | `M3dWaterFind()` (`src/soe_maps3d_water.c`) | Allocates `21 bytes/pixel` (`pool`, `rim`, `beach`, `seen`, `sunk`, `shore`, `high`, `speed`, `z`, optional `run`) across the **entire room**—up to **88 MB** on a `2048×2048` map even for a small pond. Allocate simulation grids only over the water bounding box (or a viewport-sliding window, since off-screen waves already freeze). |

### 3.3 Tier 3 — Moving Rendering & Lighting to OpenGL 3.3 (The 10× Leap)

For a fanless MacBook Air and higher resolutions (3×–4K), the biggest win is moving rasterization and lighting off 8 CPU cores onto the GPU. The host infrastructure already exists in upstream `snesrecomp`:
- `SnesDesktopHostGame.render_hd_surface` (`snesrecomp/runner/src/desktop/host_main.h` lines 332–341) and `snesrecomp_opengl_set_hd_surface` (`snesrecomp/runner/src/desktop/opengl.c` lines 527–587) run on an active **OpenGL 3.3 Core** context, accept a finished `GLuint texture`, apply aspect/integer scaling/display shaders, and composite the shared OSD (`g_hd_overlay`).
- **Upstream caveat to fix cleanly:** both `snesrecomp/runner/src/desktop/opengl.c` line 527 and `host_main.c` line 1912 currently gate `render_hd_surface` on `g_config.mode7.enabled`. Per Standing Rule 2 (keep submodules upstream), file a small ticket in `docs/snesrecomp-bugs/` requesting a title-selectable hook independent of Mode 7 HD.

#### Target GPU Pipeline
1. **Upload room geometry once per room** as static VBOs/IBOs (zero `kSpan = 16` subdivision, native perspective correction, hardware Z-buffer, hardware backface culling).
2. **Upload only compact live SNES state per frame:** `64 KB` raw paletted VRAM (`R8UI` texture) + compact tilemap buffer + `1 KB` CGRAM `RGBA8` LUT. Tile animation, palette cycling, fades, and SNES colour math execute in the fragment shader—**deleting CPU `Paint()`, `M3dFacesPaint()`, and `M3dRefreshTextures()` entirely.**
3. **Run lighting, shadows, relief, window beams, water, weather, and halo in 2–3 GLSL passes** (G-buffer: albedo, depth, world pos, normal, surface ID; Lighting + shadow maps/horizon map; Post: water refraction/reflection, beams, fog, bloom/halo).
4. **Expected cost:** `< 0.5 ms` GPU time at 3×/4K on Apple Silicon vs. `4.8–20.6 ms` CPU today—keeping the CPU path intact strictly for headless tests and non-GL fallbacks.

---

## 4. Lighting, Water, Visual Quality & Open Bug Root-Cause Map

Several recurring entries in `docs/3d/bugs.md` and `docs/3d/judged.md` trace directly to architectural shortcuts rather than room-specific typos:

| Improvement | Solves / Addresses | Notes |
|---|---|---|
| **Analytical mesh normals** instead of depth-buffer finite differences (`Normals()` in `light.c`) | Slope striping/faceting, `Places()`/`Towards()` cost | With closed solids and triangulated plateaus, real vertex normals remove depth-step artifacts on cliffs and curved bodies. |
| **2-layer interval shadow heightmap** (or GPU shadow maps) | `bugs.md` #132 (balcony lamps lighting underneath), #22, #60; removes `OwnWall` / `skin = 40` / `kFaceHollow` hacks | A single `top[x,z]` heightfield cannot represent an awning, bridge, or balcony with air underneath. Storing `(floor_y, ceil_y)` intervals or rendering a GPU shadow map fixes overhanging light leaks properly. |
| **Minimum entity readability floor** | `bugs.md` #31 (black traders under awnings, dull Boy/Dog in lava) | Clamp entity ambient multiplier upward (e.g. `0.45–0.55` relative to room brightness) so gameplay actors stay legible in dramatic lighting. |
| **Unlit void mask & puzzle-safe darkness** | `bugs.md` #99 (outside-room black lit brown), #125 (lamp reveals `0x5F` hidden maze) | Treat `kM3dVoid` outside room bounds as `kM3dUnlit` unconditionally, and add a per-room flag suppressing lamp illumination in stealth/blind-maze rooms (`0x5F`). |
| **Palette/animation-gated smoke** | `bugs.md` #8 (cold fire pit smokes) | Require active flame colours or animated tiles before emitting smoke particles (`soe_maps3d_smoke.c`). |
| **Directional river flow & border clamping** | `bugs.md` #18 (still rivers), #29 (sharp mirror brightness seam), #57 (mirrored border water seams) | Support flow vectors on outdoor rivers that lack collision drift bits; feather reflection luminance continuously across mirror/open-water boundaries; clamp water UVs at map borders instead of mirroring room art. |
| **Fix frozen animations on `faces` textures** | Animated tiles/torches/water on modelled `faces` | `M3dFacesPaint()` (`src/soe_maps3d_faces.c` lines 191–201) calls `Read()` only when `s.read != w->measured`. When VRAM tiles animate without triggering a re-measure, face textures freeze. Hook `M3dFacesPaint()` to the dirty-tile tracker (or GPU paletted lookup). |
| **Widescreen sprite support** | Known limit in `docs/mods/maps3d.md` | Wire `soe_ws_sprites.c` extra sprites into `ReadSprites()`/`Owners` so actors in widescreen margins render in 3D rooms. |
| **Temporal stability / flicker QA** | Blind spot in `judged.md` (all 122 rooms rated on stills only) | Add a 60-frame camera-pan check to `tour.mts` measuring frame-to-frame luminance/edge variance and depth-fighting flicker; validate real-window dialogue, boss fights, and room transitions. |

---

## 5. Data Pipeline, Authoring & Codebase Maintainability

1. **Resolve the single-machine source-of-truth risk (`docs/3d/progress.md`).** Currently `shape.json`, `things.json`, and room `gen.mts` scripts live untracked in `out/renderer/rooms/` on one machine, while their compiled output (`src/soe_maps3d_shapes.inc`, `3.02 MB`) is committed in git. Those source specs contain geometric coordinates and dimensions—no ROM bytes or art—so they carry no stronger legal concern than `shapes.inc` and `rough.inc` already in git. Strip any unnecessary descriptive text/names if desired and version the clean declarative specs + generators under a tracked folder (e.g., `recomp/rooms3d/`), keeping only rendered PNGs and caches in `out/`.
2. **Replace `src/soe_maps3d_shapes.inc` (`3.02 MB` C text) with a binary mod asset.** Packing room shapes, clean-plate mappings, and faces into a versioned `rooms3d.bin` inside `mods/preloaded/packages/soe.enhancement.maps3d/1.0.0/` removes 54,254 lines of generated C from the compiler, enables O(1) room-indexed loading, and lets developers hot-reload **all** room descriptions without recompiling (today only `rough.inc` has `SOE_MAPS3D_ROUGH` hot-reload).
3. **Freeze and gradually retire the 47 `kRough*` opcodes.** Stop adding ad-hoc opcodes to `rough.inc` (there are already `47`: `kRoughTall` through `kRoughHeaven`). Migrate rooms incrementally to the unified Layer 0/1/2 declarative format (`floors` + `solids`/`faces` + `tile prefabs`).
4. **Replace pervasive static globals with an explicit `M3dContext` struct.** Core state (`s_world`, `s_model`, `s_paint`, `s_keep`, `s_panel`, `s_block`, `s_card`, `s` in `faces.c`/`water.c`/`side.c`) lives in file-scope statics. Grouping it into an owned context struct makes reset/teardown deterministic, enables async background room builds, and removes subtle cross-room leakage bugs.
5. **Remove silent fixed caps.** Replace hard limits (`kMaxFaces = 4096`, `kMaxTall = 2048`, `kMaxBars = 24`, `kMaxPanels = 1024`, `kMaxBlocks = 64`, `kMaxCards = 96`, `kMaxTubes = 24`, `kM3dMaxMeshes`) with dynamically grown arrays or loud runtime/build diagnostics—[lessons.md](lessons.md) already documents an hour lost when piece 513+ silently disappeared.

---

## 6. Prioritized Action Roadmap

| Phase | Action Items | Expected Impact | Effort | Verification |
|---|---|---|---|---|
| **0 — Quick Wins** | Add missing 5 `.c` files to `CMakeLists.txt` `-O2` list; emit per-room offset index for `shapes.inc`; fix `O(N²)` `Pack()` in `faces.c`; fix animated-tile `M3dFacesPaint()` staleness; fuse `M3dParallel()` passes & eliminate `s_present`/`s_after` full-frame copy/diff. | 25–50% faster CPU frame time, 5–10× faster room lookup, ~10× lower `Pack()` cost | ~1–2 days | `lab.mts flat`, `lab.mts sync`, A/B `SOE_MAPS3D_LOG=1` timings across the 8 benchmark rooms in `docs/renderer/speed.md` |
| **1 — Room Load & Memory** | Read `90A1B4` animation-channel table from WRAM on room entry; unify the 3 VRAM diff copies; shrink `s_keep.window` cache (88 MB → 5–20 MB); bound `M3dWaterFind()` to the water bbox; move `shapes.inc` to indexed `rooms3d.bin` and commit clean room specs/generators. | Eliminates 50–160 ms room-entry hitches, saves 100–160 MB RAM, enables instant hot-reload & removes bus factor | ~3–5 days | `0x25` measure count drops from 9 → 1; RSS profiling; `tests/rooms-3d.test.mts` |
| **2 — Mesh Unification** | Extract Layer 0 exact elevation polygons from collision + art contours; build global height constraint solver; upgrade `tiles.inc` to modular W×H 3D prefabs (`cuboid`, `lathe`, `cutout`, `tree`, `arch`); consolidate the 9 side-wall synthesizers into 1 UV-tiled solid rule; switch to quad-based sprites + smooth canopy cutout. | Pushes rooms from 3–4 toward 5/5; eliminates cliff/wall/pillar tears, warping, and side-wall bugs at the root | ~2–4 weeks | `survey.mts` tears → 0, real jumps sharply down, independent re-judging of all 122 rooms |
| **3 — GPU Backend** | File `snesrecomp` ticket to ungate `render_hd_surface` from `mode7.enabled`; build OpenGL 3.3 backend with static room VBOs, paletted `R8UI` VRAM + `RGBA8` CGRAM shaders, GPU shadow maps/horizon lighting, water & post passes; keep CPU path for headless CI. | ~10× faster rendering (`< 0.5 ms` GPU at 3×/4K), deletes `kSpan = 16` subdivision, huge thermal win on fanless Macs | ~2–3 weeks | GPU vs CPU visual diff across benchmark rooms + real-window frame-pacing test |
| **4 — Polish & Temporal QA** | Add 60-frame camera-pan flicker test to `tour.mts`; add entity readability floor, unlit void, `0x5F` maze flag, cold-pit smoke guard, directional river flow, and widescreen margin sprites (`soe_ws_sprites.c`). | Closes remaining visual defects and catches motion/fade regressions missed by still sheets | ~1 week | `tour.mts` temporal checks, full-game playthrough spot checks in a window |
