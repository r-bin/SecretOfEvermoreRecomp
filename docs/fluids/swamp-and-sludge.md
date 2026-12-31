# Swamp, Quicksand, Mud & Sewer Sludge

Non-blue, non-lava hazardous and stagnant fluids across Prehistoria, Antiqua, and Gothica.

## 1. ROM Families & Representative Rooms

Measured from the US ROM:

- **Swamp bogs** — Prehistoria Swamp (`0x01`, `0x65`, `0x66`; `fam 10`, `216`, `7`, `8`). The lake of `0x40` is clear blue water, no swamp ([kinds.md](kinds.md)):
  - Dark pine-jade to murky moss-green ramp: `#002900 → #004218 → #005221 → #006329 → #007339 → #318442 → #4a9c4a`.
- **Sand pits** — room `0x59` (`fam 277`, `33`): dry sand that opens, no liquid; `0x5a` is a river:
  - Warm sandy-ochre tan ramp: `#4a4231 → #6b634a → #8c846b → #ada57b → #d6b58c`.
- **Ebon Keep & Ivor Tower Sewers** — rooms `0x12`, `0x79` (`fam 359`, `84`):
  - Olive-chartreuse sludge ramp: `#425229 → #525221 → #5a6b42 → #63845a → #6ba54a → #7bc642`.
- **Acid pools** — handled by `src/soe_maps3d_lava.c` (`M3dLavaGreen()`) and routed through `toxic_sludge` by default when Fluids is enabled.

## 2. Design Principles

1. **Keep walkways legible** — swamps sit beside dark mossy stone (`#182918`) and rotting timber; keeping the mire slightly richer emerald-teal or olive separates standing water from solid ground.
2. **Low-energy motion** — swamp water and sewer ooze creep and bubble slowly; quicksand pulls inward in soft spiral bands.
3. **Distinct mood per act** — presets cover murky green bog, gas-bubbling mire, warm drifting quicksand, balanced HD-2D ooze, and luminous sewer sludge.

## 3. Dropdown Preset Catalog (Default: `hd2d_ooze`)

| ID | Label | Axis | Grid | Description |
|---|---|---|---|---|
| `hd2d_ooze` | **HD-2D Murky Ooze *(default)*** | Remaster Sweet Spot | Half-SNES (`2×`) | Deep jade-moss bog with drifting algae filaments, subtle bank shadows, and slow gas blisters |
| `vanilla` | Vanilla | Original | Native | Leaves game swamp/quicksand/sludge tiles untouched |
| `mire` | Evermore Mire & Silt | Pure Evermore | SNES (`1×`) | Muted 6-color Prehistoria/Gothica pine-green palette with quiet Bayer-dithered scum patches |
| `bubbling_bog` | Bubbling Peat Bog | Animated SNES | SNES (`1×`) | Slow-rising marsh-gas blisters with pale moss rings over dark emerald sludge |
| `quicksand` | Desert Quicksand Swirl | Desert Variant | Half-SNES (`2×`) | Warm ochre-sand swirls pulling smoothly inward for Quicksand Field (`0x59`/`0x5a`) |
| `toxic_sludge` | Sewer & Acid Sludge | Gothica Variant | Half-SNES (`2×`) | Olive-chartreuse glowing ooze tuned for sewers (`0x79`/`0x12`) and green acid pools |
