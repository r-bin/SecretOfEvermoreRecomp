# Waterfalls & Rapids in Secret of Evermore

Cascading vertical water, churning rapids, and stone fountains across Antiqua and Prehistoria.

## 1. ROM Families & Representative Rooms

- **Waterfall family (`fam 316`)** — room `0x6b` (Waterfall):
  - Cool slate-blue-to-ice-foam ramp: `#21396b → #398cbd → #4a94c6 → #52a5ce → #63adde → #73bde7 → #9cceef → #c6e7ff`.
- **Arrival waterfall (`fam 311`, `312`)** — room `0x6a`.
- **Fountain & carved cascades (`fam 253`)** — room `0x4c` (Nobilia fountain).
- **Flowing volcano-path river (`fam 308`)** — room `0x69`.
- **Palace waterworks (`fam 56`)** — room `0x0b`.

## 2. Design Principles

Unlike calm lake water, waterfalls and rapids carry **strong directional velocity**:
- In 3D maps (`soe_maps3d_water.c`), flow coordinates follow the room's current vector (`s.run`).
- Soft foam bands break rhythmically along the flow instead of repeating a rigid grid.
- Mist brightening softens the edges near cliffs and plunge pools so the stone sides stay readable.

## 3. Dropdown Preset Catalog (Default: `hd2d_mist`)

| ID | Label | Axis | Grid | Description |
|---|---|---|---|---|
| `hd2d_mist` | **HD-2D Cascade & Mist *(default)*** | Remaster Sweet Spot | Half-SNES (`2×`) | Smooth flow-advected aqua ribbons, bright seafoam spray bands, soft cliffside shadow, and floating mist specks |
| `vanilla` | Vanilla | Original | Native | Leaves game waterfall/rapids tiles untouched |
| `streaks` | Evermore Vertical Streaks | Pure Evermore | SNES (`1×`) | Exact `fam 316` cerulean-to-ice palette with crisp animated streaks and Bayer dithering |
| `foam_cascade` | Frothing Whitewater | Energetic | SNES (`1×`) | Heavier churning white-aqua crests and surging plunge-pool foam rings |
| `real_rapids` | Real Plunging Rapids | Real | Native | High-res turbulent directional-shaded ribbons of cobalt water and aerated seafoam spray |
