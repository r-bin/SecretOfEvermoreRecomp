# Water in Secret of Evermore — Analysis & Preset Guide

Water is the **most common fluid in *Secret of Evermore***, appearing across Prehistoria, Antiqua, and Gothica in coastal shores, rivers, oasis pools, fountains, palace ponds, and submerged chambers.

## 1. ROM Families & Representative Rooms

Measured from the US ROM:

- **Primary water family (`fam 31`)** — shared across outdoor water maps:
  - Deep-to-bright cerulean ramp: `#21396b → #21427b → #214a8c → #21529c → #295aa5 → #3163ad → #316bbd → #3173ce` (plus foam highlight `#5a73a5`).
- **Additional water families:** `fam 56` (Nobilia palace grounds `0x0b`), `fam 253` (Nobilia fountain `0x4c`), `fam 137` (Dark Forest save pond `0x21`), `fam 325` (Aquagoth chamber `0x6d`), `fam 308` (Volcano path river `0x69`).
- **Rooms:** `0x04`, `0x05`, `0x06`, `0x07`, `0x0b`, `0x1f`, `0x21`, `0x2f`, `0x4c`, `0x4f`, `0x53`, `0x5a`, `0x68`, `0x69`, `0x6b`, `0x6d`.

## 2. Design Principles

1. **Preserve the calm cerulean value** — sandy beaches (`#8c846b`), stone walls (`#635a52`), and dark forest banks sit cleanly beside mid-dark cerulean (`#295aa5`). Overly bright neon cyan washes out wading characters and white UI chrome.
2. **Shoreline clarity** — a crisp 1–3 px shallow turquoise band + soft foam meniscus + top-left drop shadow separates raised banks, piers, and bridges immediately.
3. **Subtle motion** — slow horizontal wave shimmer, faint refracted sunlight caustics, and low-contrast depth variation keep the water alive without turning busy behind sprites during combat.
4. **3D Living Water cooperation** — when 3D maps is active ([water.md](../renderer/water.md)), each preset blends gently over Living Water's height-field output so reflections, bed refraction, and wader ripples remain intact.

## 3. Dropdown Preset Catalog (Default: `hd2d_lake`)

| ID | Label | Axis | Grid | Description |
|---|---|---|---|---|
| `hd2d_lake` | **HD-2D Living Lake *(default)*** | Remaster Sweet Spot | Half-SNES (`2×`) | Anchored on `fam 31` `#295aa5`; blends calm teal shallows, caustics, SE bank drop-shadows, gentle white foam meniscus, and soft glint flecks with 3D maps Living Water reflections |
| `living` | 3D Maps Living Water | 3D Maps Native | Native | Keeps `soe_maps3d_water.c`'s full height-field simulation untouched in 3D maps (wave-shaded cerulean in 2D) |
| `vanilla` | Vanilla (Original Cerulean) | Original | Native | Leaves game water tiles untouched (flat in 3D maps too) |
| `vanilla_grain` | Vanilla + Subtle Pixel Grain | Pure Evermore | SNES (`1×`) | Exact `fam 31` palette with gentle animated surface variation and quiet shoreline darkening |
| `ripples` | Evermore Wind Ripples | Classic Squaresoft | SNES (`1×`) | Crisp 7-color SNES ramp with Bayer-dithered undulating wave bands and tiny animated glint pixels |
| `shore_shadows` | Shore-Shadowed Basin | Readability First | SNES (`1×`) | Serene deep cerulean interior with crisp shallow cyan shelf, gentle foam edge, and directional bank drop-shadows |
| `caustics` | Sunlit Caustic Shallows | Evermore × Real | Half-SNES (`2×`) | Warm-lit Voronoi caustic net shimmering across calm turquoise-blue water |
| `deep_cobalt` | Deep Cobalt Abyss | Moody | Half-SNES (`2×`) | Richer, darker royal-cobalt currents suited to caves, Aquagoth (`0x6d`), and Gothica night scenes |
| `real_shallows` | Real Clear Shallows | Real | Native | Softly shaded layered ripples transitioning naturally from sunlit aqua shallows near shore to deep marine blue |
