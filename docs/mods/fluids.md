# Fluids

Choose the look of lava (default **V20: Painterly HD-2D Volcanic Lake**), water, waterfalls & rapids, and swamp / quicksand / sludge from launcher dropdowns. Package `soe.enhancement.fluids`, one feature (`fluids`, group Display), off by default. Presentation only (plugin `soe.fluids`): reads WRAM and PPU registers and writes nothing to guest state.

Detailed palette measurements, Round 1 vs. Round 2 lava analysis, and preset descriptions live in [docs/fluids/](../fluids/README.md).

## Features and options

| Option | Type | Default | Choices / Notes |
|---|---|---|---|
| **Lava** (`lava`) | choice | `v20` | `v20` (*V20: Painterly HD-2D Volcanic Lake*), `vanilla`, `classic_glow` (legacy 3D maps glow), `v11`–`v19`, `v01`, `v03`, `v05`, `v08`, `v09`. See [lava.md](../fluids/lava.md). |
| **Water** (`water`) | choice | `hd2d_lake` | `hd2d_lake`, `living` (3D maps Living Water unmodified), `vanilla`, `vanilla_grain`, `ripples`, `shore_shadows`, `caustics`, `deep_cobalt`, `real_shallows`. See [water.md](../fluids/water.md). |
| **Waterfalls & rapids** (`waterfall`) | choice | `hd2d_mist` | `hd2d_mist`, `vanilla`, `streaks`, `foam_cascade`, `real_rapids`. See [waterfalls-and-rapids.md](../fluids/waterfalls-and-rapids.md). |
| **Swamp, quicksand & sludge** (`swamp`) | choice | `hd2d_ooze` | `hd2d_ooze`, `vanilla`, `mire`, `bubbling_bog`, `quicksand`, `toxic_sludge`. See [swamp-and-sludge.md](../fluids/swamp-and-sludge.md). |
| **Shoreline shadows & foam** (`shoreline`) | boolean | `true` | Directional top-left overhang shadows, meniscus edges, and coastal foam near rock/banks. |
| **Animate fluids** (`animate`) | boolean | `true` | Advances convection, ripples, bubbles, and cascade motion every frame; off freezes at phase `0`. |

## How it works

- **In 3D maps**:
  - `src/soe_maps3d_lava.c` classifies BG1+BG2 vs BG2-only lava, computes shore & directional top-left overhang distance maps once per room, and paints full-RGB lava/acid via `M3dLavaPaint` (called from `src/soe_maps3d_world.c`). `src/soe_maps3d_light.c` keeps `lit = {1, 1, 1}` on fluid-painted lava pixels instead of applying the legacy `1.2 + rings` glow multiplier, while `M3dLavaHeat` still warms surrounding basalt rocks. Choosing `classic_glow` restores the legacy scalar glow.
  - `src/soe_maps3d_water.c` classifies clear water, fast currents/rapids, swamp/murk, and tar, and blends the selected preset over Living Water's height-field output so reflections, bed refraction, and wader ripples remain intact.
- **Standalone in 2D / Widescreen**:
  - `SoeFluidsEndFrame` (`src/soe_fluids.c`, called from `src/main.c` right after `SoeMaps3dEndFrame`) skips any frame drawn by 3D maps (`SoeMaps3dDrewFrame()`), otherwise classifies fluid pixels in room-gated 2D field frames (protecting the bottom HUD when not captured by Adaptive HUD), computes screen-space shore & top-left overhang distances, and shades in world coordinates (`cam_x + x`, `cam_y + y`).
- **Shaders**: pure C11 in `src/soe_fluids_shaders.c` + `.h` with zero framework or WRAM dependencies.
- **Environment overrides** (win over the launcher for tests and headless runs):
  `SOE_FLUIDS=0|1`, `SOE_FLUIDS_LAVA`, `SOE_FLUIDS_WATER`, `SOE_FLUIDS_WATERFALL`, `SOE_FLUIDS_SWAMP`, `SOE_FLUIDS_SHORELINE=0|1`, `SOE_FLUIDS_ANIMATE=0|1`.

## MesenCE counterpart

None, and none possible: MesenCE cannot swap per-pixel procedural shaders into the rendered field.

## Checks

| Date | Check | Result |
|---|---|---|
| 2026-12-31 | `ctest` non-ROM unit suite (14/14 including `fluids_shaders`, `fluids_units`, `maps3d_options`, `whole_sprites_units`, `ai_context`), `.snesmod` pack + zip check | passed (`fluids_shaders`: 17 lava, 9 water, 5 waterfall, 6 swamp; `v20` mean RGB `189,99,39`; `maps3d_weather` excluded due to pre-existing `_M3dEndlessOf` link issue) |
| 2026-12-31 | Headless visual verification (`0x3f`, `0x3b`, `0x07`) — 3D baseline vs `v20` vs `v18`, standalone 2D `v20` (after fixing `kCameraMode = 0x241F`), water `hd2d_lake` vs `deep_cobalt` | passed; exact room IDs, `$7E0B19` advancing identically (`46367->46427`, `46286->46346`), `0x3b` frame time `5.2 ms` baseline / `7.3 ms` `v20`, clean visual inspection of all captures |
