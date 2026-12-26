# 2D-to-3D Watertight Mesh Engineering Spec

> Companion to [../review.md](../review.md). Defines the replacement offline + runtime pipeline turning Secret of Evermore's 2D tilemaps into watertight, manifold 3D meshes with live SNES pixel-art animation, followed by 3 worked examples (`0x25`, `0x2D`, `0x4C`).

---

## 1. Why the Current Hybrid Pipeline Hits a Ceiling

Empirical profiling and visual forensics expose four structural limits in the current mix of procedural grid extrusion + hand-patched `shapes.inc` overrides:

1. **Grid extrusion cannot follow curved/diagonal SNES collision.** Stairs, rocky ledges, and lava rims become jagged 16×16 sawtooth steps (`0x25` 538 jumps, `0x3B` 16 tears).
2. **Independent mesh emitters share no vertices or global height invariant.** `terrace`, `hall`, `faces`, `panel`, `side`, `body`, `outdoor`, and `interior` emit disconnected geometry, causing **1,528 see-through holes** (`0x16`), **4,701 height jumps** (`0x59` despite 10,101 table records), and dark slits splitting doors (`0x71`).
3. **`CleanRun` erases foreground tiles without reconstructing occluded ground.** Removing a furnace column or prop leaves raw void underneath (`0x42` pitch-black rectangular floor hole).
4. **Bounding-box extrusions seal recesses and mis-clip multi-tile props.** Doorway alcoves become solid black boxes (`0x2D`), thatched hut roofs drop out (`0x25`), and single-point `SpriteDepth()` clips the Dog through pedestals (`0x4C`).

---

## 2. Authoritative SNES Engine Inputs

Instead of guessing geometry from pixel hashes alone, the compiler consumes two exact structures verified in Evermore's reconstructed engine (`<everscript-vscode>/reconstructed-c/` and `<everscript-vscode>/docs/map-format/map_collision_mechanics.md`):

### 2.1 16-Bit Map Collision Word (`$90:9DE8`)

| Bits | Name | Meaning | 3D Pipeline Use |
|---|---|---|---|
| `3..0` | `SHAPE` / `DRIFT` | When `AW=0`: 16 solid/45° diagonal/half-tile shapes (`0x0` open, `0x1` solid, `0x2..0x5` diagonals, `0x6..0x9` half-tiles, etc.). When `AW=1`: stair shear (`1–2`) or 8-way drift (`8–F`). | Exact sub-cell PSLG contours; stair slope constraints. |
| `5..4` | `PLANE` | Collision plane index (`0..3`) for multi-level walkways & underpasses. | Separates overlapping floor layers cleanly. |
| `6` | `PT` | Plane-transparent overpass marker. | Enforces bridge vertical clearance (`Δz ≥ 32 px`). |
| `11..8` | `GATE` | Entity passability gate. | Keeps decorative railings/doors distinguishable from solid cliffs. |
| `12` | `P` | Canopy depth priority (walk-behind arches/foliage). | Routes tile quads to canopy overdraw layer. |
| `13` | `AW` | Auto-walk / stair shear / drift flag. | Identifies true stairs & ramps automatically. |
| `14` | `S` | Step-on script trigger. | Marks doorways, portals, pressure plates, floor transitions. |
| `15` | `I` | B-button interact trigger. | Marks huts, chests, statues, switches, doors. |

### 2.2 Live Animated Tile Channel Table (`$90:A1B4`)

- `$7E:106C` (`ACTIVE_ANIM_CHANNELS`, `0..50`), `$7E:106E` (`ANIM_TILE_VRAM_BASE`)
- `$7E:4FE6..$5017` (`MAP_ANIM_FRAMES`), `$7E:5018..$5049` (`MAP_ANIM_TIMERS`), `$7E:504A..$507B` (`MAP_ANIM_CYCLES`; `0` = stopped, `0xFF` = infinite)
- DP `$A7..$A9`: 24-bit ROM descriptor pointer
- Exact VRAM destination for channel `ch`:
  ```c
  uint16_t slot_off = (uint16_t)((ch + anim_vram_base) << 5);
  uint16_t top = (uint16_t)((slot_off & 0x00E0u) | ((slot_off << 1) & 0xFE00u));
  uint16_t bot = (uint16_t)(top | 0x0100u);
  ```

Reading this table on **frame 1** gives 100% deterministic animated-tile discovery with zero lazy `WatchTiles()` re-measures and tells the GPU which tiles animate (while the GPU shader decodes live VRAM directly so animations are free).

---

## 3. Seven-Stage Watertight Replacement Pipeline

```
ROM (BG1/BG2 tilemaps, metatiles, collision words $90:9DE8, palette/anim tables)
  │
  ▼  Stage 1: Collision-Word & Visual-Edge Contour Extraction (PSLG)
  ▼  Stage 2: Global Height-Graph Constraint Solver (z_r per region)
  ▼  Stage 3: Watertight Integer-Predicate CDT + Manifold Cliff Skirts
  ▼  Stage 4: Modular W×H Tile-Kit Prefab Instancing & Portal Carve-Outs
  ▼  Stage 5: Clean-Plate Metatile Inpainting Under Lifted Props
  ▼  Stage 6: Orthographic/Arc-Length UVs, Bent Normals & Baked AO
  ▼  Stage 7: Binary rooms3d.bin Pack + Runtime Quad Sprite Occlusion
```

### Stage 1 — Contour Extraction (PSLG)

- Extract per-plane (`0..3`) collision contours using exact 16-shape sub-cell vectorization (not marching-squares approximations that round off corners): 45° diagonal shapes `0x2..0x5` emit exact diagonal segments, half-tiles emit exact 8 px edges.
- Intersect with BG1/BG2 visual material boundaries (water shoreline, lava rim, stone/dirt seam) and simplify collinear runs strictly along integer 1 px or 8 px lattice coordinates.
- Output a **Planar Straight-Line Graph (PSLG)** where neighboring polygons share exact integer vertex IDs (zero floating-point epsilon welding bugs).

### Stage 2 — Global Height-Graph Constraint Solver

- Partition each plane into connected walkable regions (plateaus, corridors, basins) and transition edges (cliffs, walls, stairs, bridge portals).
- Solve region heights $z_r$ using bounded weighted least-squares / min-cost linear optimization:
  - **Hard equality:** $z_u = z_v$ across interior walkable seams within one region; $z = z_{\text{basin}}$ across water/lava basins.
  - **Hard slope:** $\Delta z = \pm \Delta y \cdot \tan\theta$ across `AW=1` stair-shear segments.
  - **Hard clearance:** $z_{\text{overpass}} - z_{\text{underpass}} \ge H_{\text{boy}} = 32\,\text{px}$ wherever `PT=1`.
  - **Soft priors:** visual vertical cliff-wall pixel run from BG1/BG2, room-class default height step, and explicit per-room height pins (stored in source specs, not thousands of point patches).
- Guarantees **$C^0$ height continuity everywhere** except explicitly tagged cliff/wall skirts — eliminating accidental mid-floor jumps.

### Stage 3 — Watertight CDT & Manifold Skirts

- Run exact integer-predicate **Constrained Delaunay Triangulation (CDT)** per plane with all Stage 1 contour, shoreline, and material edges locked as constraints.
- For every cliff/wall transition edge $(A, B)$ separating $z_{\text{hi}}$ and $z_{\text{lo}}$, emit a watertight vertical or battered quad strip sharing the exact vertex positions $(A_x, A_y, z_{\text{hi}})$, $(B_x, B_y, z_{\text{hi}})$ with the top cap and $(A_x, A_y, z_{\text{lo}})$, $(B_x, B_y, z_{\text{lo}})$ with the lower floor.
- **Mandatory build-time topology check (half-edge / Euler invariant):**
  - Zero open boundary edges on interior seams (kills `0x16` **1,528 holes**).
  - Zero non-manifold edges (shared by >2 faces).
  - Zero degenerate zero-area triangles (kills `bones` NaN normals).
  - Consistent CCW winding (kills `0x3B` **16 tears** & inside-out doorway walls).

### Stage 4 — Modular `W×H` Tile-Kit Prefab Schema

Replace ad-hoc C prop emitters (`outdoor.c`, `hall.c`, `interior.c`, stacked `faces.inc` boxes) with data-driven tile-kit prefabs matched by BG1/BG2 tile-signature templates:

```ts
export interface PrefabDef {
  id: string;                          // e.g. "hut_prehistoria_6x5"
  footprintTiles: [number, number];    // [W, H] in 16px metatiles
  matchPattern: {
    layer: 'bg1' | 'bg2' | 'both';
    tiles: Array<[dx: number, dy: number, tileHash: number, mirror?: boolean]>;
  };
  anchor: 'bottom_center' | 'base_plane';
  parts: Array<{
    kind: 'cylinder' | 'arch' | 'box' | 'dome' | 'billboard_cutout' | 'skirt';
    localBounds: [number, number, number, number, number, number]; // x0,y0,z0,x1,y1,z1
    uvSourceRect: [number, number, number, number];                // px in matched tile block
    twoSided?: boolean;
    canopy?: boolean;                  // emits to P-bit canopy overdraw pass
  }>;
  carveouts?: Array<{                  // real open doorways / alcoves
    x0: number; y0: number; z0: number;
    x1: number; y1: number; z1: number;
  }>;
  castsShadow: boolean;
  receivesShadow: boolean;
  lightEmitters?: Array<{
    kind: 'torch' | 'window' | 'glow' | 'fire';
    offset: [number, number, number];
    rgb: [number, number, number];
    radius: number;
  }>;
}
```

### Stage 5 — Clean-Plate Metatile Inpainting

Whenever Stage 4 lifts a multi-tile prefab (hut, column, dragon statue, tree) off the base tilemap, reconstruct the occluded ground tile(s) underneath deterministically:

1. **Priority 1 — Layer reveal:** If the prop lived on BG1 and BG2 holds an opaque non-void tile, reveal BG2 directly.
2. **Priority 2 — Walkable neighbor mode:** Propagate the most frequent walkable floor metatile from the 4-connected neighborhood constrained by matching collision `PLANE` and `SHAPE`.
3. **Priority 3 — Explicit patch table:** Compact per-room `(tx, ty, replacement_metatile)` override list for rare irregular floors.

Replaces **24,726 `kClean` records** with **< 500 patch ops** and eliminates `0x42`'s black floor cutout.

### Stage 6 — Continuous UVs, Bent Normals & Baked AO

- **Floors & plateaus:** Top-down orthographic UVs mapped directly to live SNES VRAM tile IDs, 3-bit palette indices, H/V flip bits, and BG layer bit — preserving 100% of original pixel art and live palette/tile animations with zero CPU texture repaints.
- **Cliffs & walls:** Arc-length parameterized skirt UVs $(s, z)$ repeating source 2D cliff-band rows vertically so tall drops never mud-streak (`0x59`, `0x3B`).
- **Offline normals & AO:** Compute Sobel height-hint normals from the 2D art plus per-vertex hemisphere ambient occlusion (`uint8_t ao`) and bent normal packed into the 32-byte GPU vertex — replacing the entire 5-pass per-frame CPU `relief.c` convolution.

### Stage 7 — Sprite Quad Occlusion & Widescreen Margin Integration

- Replace `s_sprites.dot[224][256]` and single-point `SpriteDepth()` with per-OAM-cluster upright world-space quads (optionally tilted to match the 3D pitch) anchored at `(foot_x, foot_y, ground_z)` from Stage 2's height field.
- Apply small negative polygon depth-bias strictly against the supporting floor/pedestal plane so characters never clip horizontally into adjacent pedestals (`0x4C`).
- Render `P`-bit canopy parts in a separate depth-tested overdraw pass so characters walk cleanly *behind* arches and palm fronds (`0x25`, `0x2D`).
- Consume `soe_ws_sprites.h`'s read-only `s_prev` snapshot (plus `g_ppu->extraObjects` and asleep/spawn WRAM tables `$3DE1`, `$5DC3..$6183`) so widescreen side-margin entities appear in 3D without pop-in.

---

## 4. Three Worked Examples on Hard Rooms

### Worked Example A — Room `0x25` (Prehistoria Village: Cliffs, Huts, Palms, Fire Pit, Snow)

- **Current defects:** Vanished bottom-left thatched hut roof (`outdoor.c:176-234`); 538 height jumps (worst **53 px** at `636,596`) along sawtooth cliff rims; jagged fire-pit snow-melt border; snow stamped onto palm fronds; `17.6 ms/frame` in snow.
- **Stage 1–2 (Contours + Height Graph):** Extract exact 45° diagonal cliff contours from `$90:9DE8` → 4 connected plateaus solved with zero interior jumps (upper village `z = +48`, mid terrace `z = +24`, lower clearing `z = 0`, hut interiors recessed at `z = 0` with `I`/`S` portal edges).
- **Stage 3 (Skirts):** Battered cliff skirts share top/bottom vertices with exact arc-length cliff-band UVs → eliminates the `53 px` cliff seam and sawtooth steps.
- **Stage 4–5 (Prefabs + Clean Plate):**
  - Match `hut_prehistoria_6x5` (fixing the duplicate mirrored hash in `M3dHutCell`), emit full `r = 68` eaves dome (fixing `r = 56` clip), carve a real two-sided doorway portal using the `I`/`S` trigger footprint, and inpaint bare dirt underneath.
  - Match `palm_tree_3x4`: curved trunk cylinder + `canopy: true` frond billboards (`P`-bit), excluding fronds from ground snow accumulation.
- **Stage 6–7 (Snow SDF + Fire Pit):** Drive fire-pit snow melt from a smooth radial SDF around the fire emitter's `(x, y, radius)` in Pass 2 fragment shader rather than a binary CPU bitmap.

### Worked Example B — Room `0x2D` (Hall of Collosia: Torch Pillars & Open Statue Alcove)

- **Current defects:** Foreground ornate torch pillar collapses into a giant pitch-black wall with a floating flame sliver; bottom-right open statue archway is sealed shut behind a solid black box.
- **Stage 1–2 (Contours + Height Graph):** Keep upper/lower hall floors strictly coplanar (`z = 0`), tag elevated wall tops at `z = +96`, and preserve the `I`/`S` walkable recess under the bottom-right statue archway on `PLANE 0` rather than merging it into the wall cap.
- **Stage 3–4 (Prefabs + Carve-Outs):**
  - `pillar_collosia_2x6`: cylindrical shaft + bevelled square capital + 2 attached `torch` light emitters anchored directly to the bracket offsets (eliminating the floating flame sliver and black monolith).
  - `archway_recess_4x4`: applies an explicit `carveouts[]` opening through the wall skirt and places two-sided interior jambs so the statue inside stays visible, lit, and walkable.
- **Stage 5 (Clean Plate):** Reveal tiled hall floor beneath the lifted pillar base and archway threshold; offset the dark ceiling cornice cleanly behind the archway plane.

### Worked Example C — Room `0x4C` (Temple: Raised Causeway, 4 Dragon Statues, Sunken Water Moat)

- **Current defects:** 33 `kDescribed` + 40 `kFaces` stacked box projections give blocky dragon statues with hard vertical seams; Dog sprite sliced/clipped by lower-left dragon pedestal; horizontal wall-texture stretching along moat edges (558 jumps, worst `12 px` at `36,336`).
- **Stage 1–2 (Contours + Height Graph):** Clean 3-level height graph: moat bed `z = -24` (flat basin), water surface `z = -8` (flat translucent plane), central raised causeway `z = 0`, flanking temple walls `z = +64`.
- **Stage 3 (Skirts + Water):** Moat walls drop vertically from `z = 0` to `z = -24` with arc-length stone-block UVs (zero stretching); continuous single water quad spans the entire moat for GPU planar reflection & Gerstner ripples.
- **Stage 4–5 (Prefabs + Clean Plate):**
  - `dragon_statue_pedestal_3x4`: bevelled solid stone pedestal (`z = 0..+24`) topped with an alpha-tested sculpted multi-plane dragon silhouette (preserving exact 2D sprite detail without vertical box seams); clean-plate causeway/moat tiles underneath.
  - Explicit spout `waterfall` emitters attached to the wall drain tiles replace the heuristic `water.c:235` rule that triggered `bugs.md` #64.
- **Stage 7 (Sprite Occlusion):** Anchor the Dog as a world-space upright quad at `(foot_x, foot_y, z = 0)` with pedestal depth-margin separation so walking beside the lower-left dragon pedestal never slices the Dog in half.
