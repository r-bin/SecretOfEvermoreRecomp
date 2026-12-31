# Fluids in Secret of Evermore & the Fluids Mod

How *Secret of Evermore* draws liquids and hazard surfaces across its 127 rooms, and how the standalone **Fluids** mod (`soe.enhancement.fluids`, [docs/mods/fluids.md](../mods/fluids.md)) lets you choose the look of every fluid category in the launcher dropdowns — both natively inside **3D maps** ([light.md](../renderer/light.md), [water.md](../renderer/water.md)) and standalone in **2D / Widescreen**.

| Read | For |
|---|---|
| **[kinds.md](kinds.md)** | every kind of liquid: rooms, tiles, properties, creatures, weather and cold. Counted from the tiles; **it wins where a table below or in the four preset guides says otherwise** |
| **[target.md](target.md)** | marks for what we have, faults, how a 10 looks, order of work, **what we learned (§7): read it before touching a liquid** |
| [water](water.md), [falls](waterfalls-and-rapids.md), [lava](lava.md), [swamp](swamp-and-sludge.md) | the presets of the mod as they are |

## 1. How Evermore Encodes Fluids

Evermore does not have a dedicated "water" or "lava" engine layer. Every fluid surface is built from three standard SNES systems:

1. **Tile families & sub-palettes** — each room selects up to 7 tile families mapped to CGRAM sub-palettes 1–7 (BG palette slots `$10–$7F`). Because each fluid uses a distinctive, tightly constrained color ramp, a frame-level classifier can isolate fluid pixels reliably per room.
2. **Animated tiles** — 95 of 127 vanilla rooms animate tiles by swapping graphics in a VRAM slot on a timer (water ripples, lava bubbles, waterfall foam, sewer ooze).
3. **CGRAM palette cycling** — shifts palette entries inside sub-palettes during V-Blank to create slow glowing/flowing motion.
4. **Wading (unused in vanilla)** — collision nibble `0x0400` splits sprite priority per OAM chunk so legs render behind priority-1 water tiles.

## 2. Fluid Categories & Room Census

Measured from the US ROM:

| Category | Priority | Dominant Tile Families | Representative Rooms | Doc |
|---|---|---|---|---|
| **Water** | Highest (most occurrences) | `31`, `56`, `137`, `253`, `308`, `325` | `0x04`, `0x05`, `0x06`, `0x07`, `0x0b`, `0x1f`, `0x21`, `0x2f`, `0x40`, `0x4b`, `0x4c`, `0x4f`, `0x53`, `0x55`, `0x5a`, `0x68`, `0x6b`, `0x6d` | [water.md](water.md) |
| **Lava** | High (iconic Volcano Core) | `198`, `200`, `208` | `0x3b`, `0x3c`, `0x3d`, `0x3f`, `0x52` | [lava.md](lava.md) |
| **Waterfalls & Rapids** | Medium | `316`, `311`, `312`, `253`, `308` | `0x6b`, `0x6a`, `0x4c`, `0x21`, `0x53`, `0x0b` | [waterfalls-and-rapids.md](waterfalls-and-rapids.md) |
| **Swamp / Mud / Quicksand / Sludge** | Medium | `10`, `216`, `8`, `277`, `359`, `84` | `0x65`, `0x66`, `0x01` (swamp), `0x59` (sand pits, no liquid), `0x12`, `0x79` (slime) | [swamp-and-sludge.md](swamp-and-sludge.md) |

## 3. Architecture in SecretOfEvermoreRecomp

- **Preloaded package** — `mods/preloaded/packages/soe.enhancement.fluids/1.0.0/manifest.toml` defines the dropdown options for Lava (default `v20`), Water (default `hd2d_lake`), Waterfalls & rapids (default `hd2d_mist`), Swamp/quicksand/sludge (default `hd2d_ooze`), plus *Shoreline shadows & foam* and *Animate fluids*.
- **Pure C11 shaders** — `src/soe_fluids_shaders.c` + `.h` implement every preset with zero framework or WRAM dependencies, tested by `tests/fluids_shaders_test.c`.
- **Trusted presentation plugin** — `src/soe_fluids.c` + `.h` (`soe.fluids`) read launcher options and `SOE_FLUIDS*` environment overrides, and provide `SoeFluidsEndFrame` for 2D/Widescreen frames when 3D maps is off.
- **3D maps integration** — `src/soe_maps3d_lava.c` paints full-RGB lava surfaces with shore/NW-overhang distance fields while keeping `M3dLavaHeat` ambient lighting on surrounding basalt; `src/soe_maps3d_light.c` stops multiplying lava by the legacy `1.2 + rings` glow formula unless *3D Maps Classic Glow* is selected; `src/soe_maps3d_water.c` blends each water/waterfall/swamp style with Living Water's reflections, bed refraction, and wader ripples.
