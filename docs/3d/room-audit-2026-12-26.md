# 3D maps: 7-category full 127-room audit (2026-12-26)

Systematic audit of all **127** rooms (`0x00`..`0x7E`), ordered **worst → best** from [judged.md](judged.md) and the live baseline net survey (`123 rooms: 162 tears in 2 rooms [0x3B: 141, 0x3F: 21], 278,678 jumps, 15,832 cells ≥ 24 px`; `0x50`, `0x53`, `0x61`, `0x6A` draw nothing). Conducted with the upgraded [map-3d-tester](../../.agents/agents/map-3d-tester.md) checklist across 7 categories:

1. **Geom** — Geometry & visual defects (tears, seams, black stripes, Z-fighting, holes, ugly transitions, stretched UVs, floating fragments)
2. **Cuboid** — True 3D perspective & solid volumes (houses, walls, pillars, cliffs, stairs, crates, bridges, pedestals, sarcophagi built as real cuboids/volumes)
3. **PopOut** — Elements that should pop out in 3D (e.g. palm trees detached from background with brown trunk and green canopy glued together, trees, statues, awnings, props)
4. **Shadow** — Lighting & shadow quality (dramatic light, lamps ON vs OFF, clean grounded shadows, no ghost humps/plank shadows/leaks)
5. **Holes** — Perspective hole filling (occluded areas revealed by 3D perspective behind lifted walls/roofs/borders filled with fitting tiles)
6. **Sides** — Realistic side-face & missing-info interpolation (left/right/back faces of walls, buildings, cliffs, furniture interpolated instead of blank/black/streaked/roof-wrapped)
7. **Scope** — Systemic (`S`) vs room-specific (`R`), and effort (`quick-fix`, `needs-model`, `renderer-code`)

Status values: `pending` · `reviewed` · `fixed+verified` · `flat-ok`.
Rating scale (strict): **5** nothing to do · **4** small stains · **3** visible while playing · **2** a part is wrong · **1** worse than 2D.

## Progress summary

| Metric | Count |
|---|---:|
| Reviewed / Total | **18 / 127** |
| Fixed & verified this audit | 1 |
| Rating 5 / 4 / 3 / 2 / 1 (new strict, by Look) | 0 / 0 / 14 / 4 / 0 |
| Tiers: T1 (`After=3`) / T2 (`After=4`) / T3 (`Judge=4`) / T4 (flat/test) | 42 / 72 / 8 / 5 |

## Complete 127-room queue (worst → best)

| # | Room | Prev (J/A) | Base (T/J/W) | Status | Net | Look | 1.Geom | 2.Cuboid | 3.PopOut | 4.Shadow | 5.Holes | 6.Sides | 7.Scope & summary |
|---:|---|---|---|---|---:|---:|---|---|---|---|---|---|---|
| 1 | `0x14` | 1/3 | 0/618/172 | reviewed | 2 | 3 | kRoughFlat 48 flattens central study; globes skewed; flat>1% | Stairwell/desk/shelves/pipes flattened; curved walls | Globes, chandelier, lecterns, bookshelves | Clean Boy lamp (0 ghost shadows); great window rays | South void out-of-bounds clips Boy | Dark curved side walls vs fluted stone | M needs-model (rough.inc:1340) |
| 2 | `0x3B` | 2/3 | 141/441/80 | reviewed | 1 | 2 | 141 tears in 29 cliff-side cells; south orange spikes; floating L-bracket | Plateaus 90° OK; blocky south lava lip | Gourds in alcove/crust dark & flat | Cool cyan lamp clashes w/ warm lava; no bounce | Sawtooth south teeth; NE exit dip | Rim() shifts FaceSide() off cap grid (world.c:1945) | S renderer-code (world.c:1945-2009) |
| 3 | `0x0F` | 2/3 | 0/3406/78 | reviewed | 3 | 3 | 0 holes/tears; pitch-black pillar caps; workbench south cut | Walls/arches crisp; crates/workbench need depth | Banner/armors/torches great; rubble flat | Lamp leaks thru outer wall (38/970,350); dark stairwell | Black band hides N alcove flames/stairs | Jagged black caps; dark east jamb | M renderer-code + quick-fix |
| 4 | `0x2A` | 2/3 | 0/3379/112 | reviewed | 3 | 3 | 0 holes/tears; stretched orange flame streaks up back cols | Exact blocks/fire bowl crisp; pit posts stretch | N-wall niche statues flat (should detach) | 2D orange smudges remain; cool lamp whitens Dog | Clean dark pit walls | Flat black octagonal caps; cobble stretch | M renderer-code + needs-model |
| 5 | `0x78` | 2/3 | 0/3314/171 | reviewed | 2 | 3 | Border hole E gallery (442,194); 4 warped void window wedges | Stairs/hearth solid; central bay bowed | Banners/armors/gargoyles great; curtains lean | Cool lamp blows out hearth; leaks thru W wall | Void window wedges; abrupt E edge | Plumb curtains & E outer wall missing | M renderer-code + needs-model |
| 6 | `0x06` | 2/3 | 0/3022/123 | reviewed | 3 | 2 | Crack ~630,750; skewed diamond; 8/9 spots missed summit/pit | Pyramid crisp; woods are boxy hedge walls | Tree blocks need trunk+crown; verify tiny pyramids | 2 baked obelisk shadows; plank shadows; beach cone | Water paler/greyer than 2D | Flat boxy leaf-walls on forest borders | M renderer-code + needs-model |
| 7 | `0x05` | 2/3 | 0/2789/63 | reviewed | 2 | 3 | E cliff 448..768 torn (95 red px, max 63); black cliff-foot band | W cliff clean; E cliff & outcrops unmodelled | Crowns disconnected from dark trunks | Stepped tuft plank shadows (bug 13) | Dark unfilled band y=160..224 | E cliff transition smeared/torn | M quick-fix (trial y=160 too low) + renderer-code |
| 8 | `0x2B` | 2/3 | 0/1487/64 | reviewed | 2 | 3 | NW wood 0..96,16..176 crumpled (353 red px, max 64) | Temple stairs/blocks solid; wood boxy | Autumn trees need rounded crowns | Cyan lamp bleed thru E rock (1102,382); detached shadows | Thin dark slot behind x=160/830 plinths | Razor-cut border foliage at x=0/1104 | M quick-fix (rough.inc NW wood) + renderer-code |
| 9 | `0x23` | 2/3 | 0/1347/92 | reviewed | 2 | 3 | 2,503 red px in p1-p3 (max 92); warped slab 416,352..416 | Most cuboids crisp; passage-end-right twisted | Wall torches/urns clean; jambs flat | Clean lamps; crushed black front walls | Minor thin blue strip under south wall | Pitch-black jambs & gold cornice wrap | M needs-model (shape.json) + renderer-code |
| 10 | `0x6B` | 2/3 | 0/1218/51 | reviewed | 3 | 3 | Waterfall crest shards (p2); NW cliff fans (p3/5/7 2D VRAM bug) | Ravine banks/ridges pinched, not crisp cliffs | Dry shrubs/fossils flat | Good lamp; dark square pocket beside rainbow | Black void round rainbow; N edge Boy clipped | Smeared vertical ridge flanks | M quick-fix (NW cliff) + cliffs.mts + water.c |
| 11 | `0x29` | 2/3 | 0/1155/104 | reviewed | 3 | 3 | 0 mag / 0 red; tiny shrine wing tris; floor plates flat | Hall/cols/plates solid; shrine lids black | Wall statues & torches clean cards | Best light in B02; Dog shimmers behind W wall | Pitch-black chasm hides disc 545,150 | Flat black shrine/col caps need rim | M quick-fix + renderer-code (black cap rim) |
| 12 | `0x2F` | 2/3 | 0/1141/46 | reviewed | 3 | 2 | 0 mag / 0 red; N river cliff fans; jagged awning edges | kRoughTree h=64 turns woods into Lego brick cubes | Bone carts flat cards; awnings need slant roofs | Strong hearth/lamp; stepped bush shadows; still river | Boy clipped at N river edge; pits crisp | Razor-flat forest cube walls; cliff smear | S renderer-code (tree.c/water.c) + needs-model |
| 13 | `0x2D` | 2/3 | 0/989/138 | reviewed | 2 | 3 | Dividing wall cuts Boy/Dog (838,874); 138 px wall jumps | Dividing wall/pillar heads/niches need cuboids | Torches/statues/urn/green orb detach | Unexplained dark square shadow (838,874, 5 humps) | Hidden passage blind; south void OK | Near-black streaked outer & dividing walls | M needs-model + quick-fix (flatten 5 humps) |
| 14 | `0x01` | 2/3 | 0/697/38 | reviewed | 3 | 3 | Orange border jumps (x<0, max 38); balcony yellow hatching | Hut great; bridges & balcony need deck cuboids | Mossy boulders low; reeds crisp | Cyan/yellow lamp hotspots on water; plant planks | Clean water widescreen extension | Jagged balcony underside/stilts | M renderer-code (water lamp/plants) + quick-fix |
| 15 | `0x4F` | 2/3 | 0/569/53 | reviewed | 3 | 2 | Black sawtooth ravine ribbon + grey rim; Dog floats (214,62) | Ravine needs sheer 90° cliff faces; east ledge box | Blue flowers flat (should stand up) | Milky white/cyan beach bloom; sharp box shadow | Ravine rim overhang reveals black sawtooth | Stretched W ravine wall joint (192,100..140) | M needs-model (cliffs.mts) + systemic |
| 16 | `0x00` | 2/3 | 0/443/98 | reviewed | 2 | 3 | 3 px magenta tear NE wall (cell 1); red jumps max 98 | Laser pipe bases boxy (need round cylinders) | Red vents/turbines & floor sphere pop OK | Lamp leaks thru solid E wall (590,754); laser great | Minor loose grate strip south of gate | 1-px ladder grate tops; black streaked sides | M renderer-code (wall occlusion/sides) + quick-fix |
| 17 | `0x5E` | 2/3 | 0/394/96 | fixed+verified | 3 | 3 | 33 px south border tears fixed (L1700/1703 828→832, 0.00% flat) | Crate pyramid merged mound (needs 3D crates) | Stacked crates/barrel/banner/banisters detach | Lamp leaks thru solid W wall (2,702) | Stairwell pit needs dark shaft (bug 124) | Wide blank/streaked outer wall slabs | R quick-fix landed + M needs-model |
| 18 | `0x72` | 2/3 | 0/393/32 | reviewed | 3 | 3 | Black slab swallows NW corridor (318,318); clipped torch; alcove posts | Pillars/alcove corner double-posts need cuboids | Twin torches/banner/chairs/tiny trees | Lamp blowout in stained glass & pillar; toothed rims | Lifted slab hides courtyard behind it | Shadowed pillar sides near void merge black | M quick-fix (alcove posts/torch) + renderer-code |
| 19 | `0x0E` | 2/3 | 0/392/160 | pending | – | – | – | – | – | – | – | – | – |
| 20 | `0x7E` | 2/3 | 0/343/80 | pending | – | – | – | – | – | – | – | – | – |
| 21 | `0x28` | 2/3 | 0/294/112 | pending | – | – | – | – | – | – | – | – | – |
| 22 | `0x64` | 2/3 | 0/294/22 | pending | – | – | – | – | – | – | – | – | – |
| 23 | `0x71` | 2/3 | 0/200/112 | pending | – | – | – | – | – | – | – | – | – |
| 24 | `0x79` | 2/3 | 0/197/48 | pending | – | – | – | – | – | – | – | – | – |
| 25 | `0x7A` | 2/3 | 0/197/72 | pending | – | – | – | – | – | – | – | – | – |
| 26 | `0x04` | 2/3 | 0/142/23 | pending | – | – | – | – | – | – | – | – | – |
| 27 | `0x13` | 2/3 | 0/132/48 | pending | – | – | – | – | – | – | – | – | – |
| 28 | `0x74` | 2/3 | 0/49/96 | pending | – | – | – | – | – | – | – | – | – |
| 29 | `0x4B` | 2/3 | 0/12/48 | pending | – | – | – | – | – | – | – | – | – |
| 30 | `0x22` | 3/3 | 0/8032/110 | pending | – | – | – | – | – | – | – | – | – |
| 31 | `0x3E` | 3/3 | 0/5817/47 | pending | – | – | – | – | – | – | – | – | – |
| 32 | `0x51` | 3/3 | 0/3493/42 | pending | – | – | – | – | – | – | – | – | – |
| 33 | `0x38` | 3/3 | 0/2317/34 | pending | – | – | – | – | – | – | – | – | – |
| 34 | `0x39` | 3/3 | 0/1917/96 | pending | – | – | – | – | – | – | – | – | – |
| 35 | `0x26` | 3/3 | 0/1634/32 | pending | – | – | – | – | – | – | – | – | – |
| 36 | `0x1E` | 3/3 | 0/1159/68 | pending | – | – | – | – | – | – | – | – | – |
| 37 | `0x41` | 3/3 | 0/523/24 | pending | – | – | – | – | – | – | – | – | – |
| 38 | `0x21` | 3/3 | 0/466/89 | pending | – | – | – | – | – | – | – | – | – |
| 39 | `0x27` | 3/3 | 0/396/34 | pending | – | – | – | – | – | – | – | – | – |
| 40 | `0x24` | 3/3 | 0/297/172 | pending | – | – | – | – | – | – | – | – | – |
| 41 | `0x30` | 3/3 | 0/294/96 | pending | – | – | – | – | – | – | – | – | – |
| 42 | `0x1A` | 3/3 | 0/169/222 | pending | – | – | – | – | – | – | – | – | – |
| 43 | `0x67` | 2/4 | 0/27223/58 | pending | – | – | – | – | – | – | – | – | – |
| 44 | `0x7C` | 2/4 | 0/20357/200 | pending | – | – | – | – | – | – | – | – | – |
| 45 | `0x3C` | 2/4 | 0/16000/72 | pending | – | – | – | – | – | – | – | – | – |
| 46 | `0x59` | 2/4 | 0/15542/96 | pending | – | – | – | – | – | – | – | – | – |
| 47 | `0x4E` | 2/4 | 0/9756/94 | pending | – | – | – | – | – | – | – | – | – |
| 48 | `0x7B` | 2/4 | 0/7530/135 | pending | – | – | – | – | – | – | – | – | – |
| 49 | `0x19` | 2/4 | 0/6172/158 | pending | – | – | – | – | – | – | – | – | – |
| 50 | `0x0B` | 2/4 | 0/5154/100 | pending | – | – | – | – | – | – | – | – | – |
| 51 | `0x0A` | 2/4 | 0/4914/75 | pending | – | – | – | – | – | – | – | – | – |
| 52 | `0x02` | 2/4 | 0/4191/255 | pending | – | – | – | – | – | – | – | – | – |
| 53 | `0x08` | 2/4 | 0/4076/79 | pending | – | – | – | – | – | – | – | – | – |
| 54 | `0x1C` | 2/4 | 0/1712/121 | pending | – | – | – | – | – | – | – | – | – |
| 55 | `0x58` | 2/4 | 0/1536/72 | pending | – | – | – | – | – | – | – | – | – |
| 56 | `0x68` | 2/4 | 0/1364/235 | pending | – | – | – | – | – | – | – | – | – |
| 57 | `0x4C` | 2/4 | 0/794/63 | pending | – | – | – | – | – | – | – | – | – |
| 58 | `0x46` | 2/4 | 0/788/144 | pending | – | – | – | – | – | – | – | – | – |
| 59 | `0x40` | 2/4 | 0/590/105 | pending | – | – | – | – | – | – | – | – | – |
| 60 | `0x7D` | 2/4 | 0/443/56 | pending | – | – | – | – | – | – | – | – | – |
| 61 | `0x6D` | 2/4 | 0/43/16 | pending | – | – | – | – | – | – | – | – | – |
| 62 | `0x17` | 2/4 | 0/0/0 | pending | – | – | – | – | – | – | – | – | – |
| 63 | `0x4A` | 2/4 | 0/0/0 | pending | – | – | – | – | – | – | – | – | – |
| 64 | `0x5D` | 2/4 | 0/0/0 | pending | – | – | – | – | – | – | – | – | – |
| 65 | `0x70` | 3/4 | 0/8073/240 | pending | – | – | – | – | – | – | – | – | – |
| 66 | `0x69` | 3/4 | 0/7941/108 | pending | – | – | – | – | – | – | – | – | – |
| 67 | `0x62` | 3/4 | 0/5815/46 | pending | – | – | – | – | – | – | – | – | – |
| 68 | `0x3D` | 3/4 | 0/5413/48 | pending | – | – | – | – | – | – | – | – | – |
| 69 | `0x6E` | 3/4 | 0/5307/149 | pending | – | – | – | – | – | – | – | – | – |
| 70 | `0x1F` | 3/4 | 0/4259/65 | pending | – | – | – | – | – | – | – | – | – |
| 71 | `0x75` | 3/4 | 0/3630/128 | pending | – | – | – | – | – | – | – | – | – |
| 72 | `0x11` | 3/4 | 0/3569/143 | pending | – | – | – | – | – | – | – | – | – |
| 73 | `0x35` | 3/4 | 0/3245/46 | pending | – | – | – | – | – | – | – | – | – |
| 74 | `0x55` | 3/4 | 0/3230/36 | pending | – | – | – | – | – | – | – | – | – |
| 75 | `0x5B` | 3/4 | 0/3055/72 | pending | – | – | – | – | – | – | – | – | – |
| 76 | `0x03` | 3/4 | 0/2993/255 | pending | – | – | – | – | – | – | – | – | – |
| 77 | `0x4D` | 3/4 | 0/2850/60 | pending | – | – | – | – | – | – | – | – | – |
| 78 | `0x25` | 3/4 | 0/2827/69 | pending | – | – | – | – | – | – | – | – | – |
| 79 | `0x56` | 3/4 | 0/2279/36 | pending | – | – | – | – | – | – | – | – | – |
| 80 | `0x16` | 3/4 | 0/2271/90 | pending | – | – | – | – | – | – | – | – | – |
| 81 | `0x20` | 3/4 | 0/2063/48 | pending | – | – | – | – | – | – | – | – | – |
| 82 | `0x5A` | 3/4 | 0/1623/104 | pending | – | – | – | – | – | – | – | – | – |
| 83 | `0x1B` | 3/4 | 0/1574/66 | pending | – | – | – | – | – | – | – | – | – |
| 84 | `0x76` | 3/4 | 0/1119/65 | pending | – | – | – | – | – | – | – | – | – |
| 85 | `0x3A` | 3/4 | 0/1091/18 | pending | – | – | – | – | – | – | – | – | – |
| 86 | `0x18` | 3/4 | 0/1052/134 | pending | – | – | – | – | – | – | – | – | – |
| 87 | `0x54` | 3/4 | 0/1031/84 | pending | – | – | – | – | – | – | – | – | – |
| 88 | `0x66` | 3/4 | 0/1019/44 | pending | – | – | – | – | – | – | – | – | – |
| 89 | `0x07` | 3/4 | 0/1009/36 | pending | – | – | – | – | – | – | – | – | – |
| 90 | `0x73` | 3/4 | 0/784/40 | pending | – | – | – | – | – | – | – | – | – |
| 91 | `0x6F` | 3/4 | 0/686/160 | pending | – | – | – | – | – | – | – | – | – |
| 92 | `0x32` | 3/4 | 0/643/77 | pending | – | – | – | – | – | – | – | – | – |
| 93 | `0x42` | 3/4 | 0/637/64 | pending | – | – | – | – | – | – | – | – | – |
| 94 | `0x52` | 3/4 | 0/614/56 | pending | – | – | – | – | – | – | – | – | – |
| 95 | `0x49` | 3/4 | 0/518/112 | pending | – | – | – | – | – | – | – | – | – |
| 96 | `0x43` | 3/4 | 0/490/96 | pending | – | – | – | – | – | – | – | – | – |
| 97 | `0x45` | 3/4 | 0/490/96 | pending | – | – | – | – | – | – | – | – | – |
| 98 | `0x0D` | 3/4 | 0/397/128 | pending | – | – | – | – | – | – | – | – | – |
| 99 | `0x44` | 3/4 | 0/394/96 | pending | – | – | – | – | – | – | – | – | – |
| 100 | `0x10` | 3/4 | 0/392/176 | pending | – | – | – | – | – | – | – | – | – |
| 101 | `0x31` | 3/4 | 0/356/72 | pending | – | – | – | – | – | – | – | – | – |
| 102 | `0x09` | 3/4 | 0/324/48 | pending | – | – | – | – | – | – | – | – | – |
| 103 | `0x2E` | 3/4 | 0/294/128 | pending | – | – | – | – | – | – | – | – | – |
| 104 | `0x63` | 3/4 | 0/245/64 | pending | – | – | – | – | – | – | – | – | – |
| 105 | `0x77` | 3/4 | 0/245/110 | pending | – | – | – | – | – | – | – | – | – |
| 106 | `0x60` | 3/4 | 0/196/164 | pending | – | – | – | – | – | – | – | – | – |
| 107 | `0x36` | 3/4 | 0/157/29 | pending | – | – | – | – | – | – | – | – | – |
| 108 | `0x37` | 3/4 | 0/131/31 | pending | – | – | – | – | – | – | – | – | – |
| 109 | `0x5C` | 3/4 | 0/130/34 | pending | – | – | – | – | – | – | – | – | – |
| 110 | `0x12` | 3/4 | 0/100/48 | pending | – | – | – | – | – | – | – | – | – |
| 111 | `0x34` | 3/4 | 0/0/0 | pending | – | – | – | – | – | – | – | – | – |
| 112 | `0x48` | 3/4 | 0/0/0 | pending | – | – | – | – | – | – | – | – | – |
| 113 | `0x5F` | 3/4 | 0/0/0 | pending | – | – | – | – | – | – | – | – | – |
| 114 | `0x65` | 3/4 | 0/0/0 | pending | – | – | – | – | – | – | – | – | – |
| 115 | `0x3F` | 4/– | 21/226/184 | pending | – | – | – | – | – | – | – | – | – |
| 116 | `0x1D` | 4/– | 0/2786/149 | pending | – | – | – | – | – | – | – | – | – |
| 117 | `0x57` | 4/– | 0/2127/36 | pending | – | – | – | – | – | – | – | – | – |
| 118 | `0x0C` | 4/– | 0/1207/44 | pending | – | – | – | – | – | – | – | – | – |
| 119 | `0x2C` | 4/– | 0/1001/50 | pending | – | – | – | – | – | – | – | – | – |
| 120 | `0x33` | 4/– | 0/943/32 | pending | – | – | – | – | – | – | – | – | – |
| 121 | `0x6C` | 4/– | 0/74/44 | pending | – | – | – | – | – | – | – | – | – |
| 122 | `0x47` | 4/– | 0/0/0 | pending | – | – | – | – | – | – | – | – | – |
| 123 | `0x15` | 5/– | 0/0/0 | pending | – | – | – | – | – | – | – | – | – |
| 124 | `0x50` | 5/– | 0/0/0 | pending | – | – | – | – | – | – | – | – | – |
| 125 | `0x53` | 5/– | 0/0/0 | pending | – | – | – | – | – | – | – | – | – |
| 126 | `0x61` | 5/– | 0/0/0 | pending | – | – | – | – | – | – | – | – | – |
| 127 | `0x6A` | 5/– | 0/0/0 | pending | – | – | – | – | – | – | – | – | – |

## Systemic findings rollup

| Theme | Rooms affected | Category | Effort | Status |
|---|---|---|---|---|
| `Rim()` shifts `FaceSide()` X off plateau cap grid (`src/soe_maps3d_world.c:1945-2009`) | `0x3B` (141 tears; likely `0x3F` 21 tears) | 1.Geom / 6.Sides | renderer-code | open (P0) |
| Boy cool blue-white lamp leaks through solid walls & clashes/blows out warm/daylight/water scenes | `0x00` `0x01` `0x06` `0x0F` `0x2A` `0x2B` `0x2D` `0x3B` `0x4F` `0x5E` `0x72` `0x78` (12/18!) | 4.Shadow | renderer-code | open (P0) |
| `kRoughTree` turns woods into boxy Lego brick walls & border slabs | `0x06` `0x2B` `0x2F` | 2.Cuboid / 3.PopOut / 6.Sides | renderer-code | open (P1) |
| Stepped full-tile plank shadows under low grass tufts & swamp plants (bug 13) | `0x01` `0x05` `0x06` `0x2F` | 4.Shadow | renderer-code | open (P1) |
| Near-black / 1-px-streaked `kRoughHall` vertical side walls & unlit black column caps | `0x00` `0x0F` `0x14` `0x23` `0x29` `0x2A` `0x2D` `0x5E` `0x72` | 6.Sides | renderer-code | open (P1) |
| Uncovered `rough.inc` cliff/wood edges & flattened study/ravines | `0x05` `0x14` `0x23` `0x2B` `0x4F` `0x6B` | 1.Geom / 2.Cuboid | quick-fix / needs-model | open (P1) |
| `0x5E` south border 4 px gap (`y=828` vs `832`) | `0x5E` (33 px tears) | 1.Geom / 5.Holes | quick-fix | **fixed+verified** |

## Direct fixes landed in this audit

| Wave | Commit | Scope | Rooms | Summary | Verification |
|---|---|---|---|---|---|
| W1 | pending | R (quick-fix) | `0x5E` | Extend `src/soe_maps3d_rough.inc` lines 1700 & 1703 from `y=828` → `832` | `SOE_MAPS3D_ROUGH` trial: 33 px magenta tears eliminated; `flat` `0.00 %`; `rooms-3d.test.mts` pass (rebuild deferred while concurrent C edits finish) |

## Wave-by-wave detailed findings

### Wave 1 (ranks 1–18: `0x14` `0x3B` `0x0F` `0x2A` `0x78` `0x06` `0x05` `0x2B` `0x23` `0x6B` `0x29` `0x2F` `0x2D` `0x01` `0x4F` `0x00` `0x5E` `0x72`)

- **Audited:** 18 / 18 rooms across 3D dramatic + lamps ON, 2D reference, `bones` skeleton, dramatic lamps OFF, and `heights/<r>.png` (full batch notes preserved locally in gitignored `out/renderer/lab/audit-reports/batch-01..03.md`).
- **Fixed & verified:** `0x5E` south border 33 px magenta tears (`rough.inc` L1700 & L1703 `y=828` → `832`).
- **Tried & reverted:** `0x05` candidate `kRoughFlat 448,0,768,160,80` + `kRoughFace 448,160,768,224` pushed the cliff rim too low (`y=160`), flattening upper rock face and crushing lower cliff black; needs exact painted rim rows from the map editor.
- **Top systemic discovery:** `0x3B` has 141 internal magenta tears across 29 cliff-side cells because `Rim()` in `src/soe_maps3d_world.c:1945-2009` shifts `FaceSide()` X independently of the un-shifted 4 px plateau cap grid (and likely explains `0x3F`s remaining 21 tears too).
- **Save-state & tour caveats:** `0x6B` east half (p3/p5/p7) has corrupted VRAM tiles in both 2D and 3D (needs clean save state). `0x06` 9-place tour missed the pyramid summit, tiny pyramids, and east cave pit (queue targeted `lab.mts look` close-ups).

