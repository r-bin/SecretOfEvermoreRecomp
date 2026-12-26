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
| Reviewed / Total | **0 / 127** |
| Fixed & verified this audit | 0 |
| Rating 5 / 4 / 3 / 2 / 1 (new strict) | 0 / 0 / 0 / 0 / 0 |
| Tiers: T1 (`After=3`) / T2 (`After=4`) / T3 (`Judge=4`) / T4 (flat/test) | 42 / 72 / 8 / 5 |

## Complete 127-room queue (worst → best)

| # | Room | Prev (J/A) | Base (T/J/W) | Status | Net | Look | 1.Geom | 2.Cuboid | 3.PopOut | 4.Shadow | 5.Holes | 6.Sides | 7.Scope & summary |
|---:|---|---|---|---|---:|---:|---|---|---|---|---|---|---|
| 1 | `0x14` | 1/3 | 0/618/172 | pending | – | – | – | – | – | – | – | – | – |
| 2 | `0x3B` | 2/3 | 141/441/80 | pending | – | – | – | – | – | – | – | – | – |
| 3 | `0x0F` | 2/3 | 0/3406/78 | pending | – | – | – | – | – | – | – | – | – |
| 4 | `0x2A` | 2/3 | 0/3379/112 | pending | – | – | – | – | – | – | – | – | – |
| 5 | `0x78` | 2/3 | 0/3314/171 | pending | – | – | – | – | – | – | – | – | – |
| 6 | `0x06` | 2/3 | 0/3022/123 | pending | – | – | – | – | – | – | – | – | – |
| 7 | `0x05` | 2/3 | 0/2789/63 | pending | – | – | – | – | – | – | – | – | – |
| 8 | `0x2B` | 2/3 | 0/1487/64 | pending | – | – | – | – | – | – | – | – | – |
| 9 | `0x23` | 2/3 | 0/1347/92 | pending | – | – | – | – | – | – | – | – | – |
| 10 | `0x6B` | 2/3 | 0/1218/51 | pending | – | – | – | – | – | – | – | – | – |
| 11 | `0x29` | 2/3 | 0/1155/104 | pending | – | – | – | – | – | – | – | – | – |
| 12 | `0x2F` | 2/3 | 0/1141/46 | pending | – | – | – | – | – | – | – | – | – |
| 13 | `0x2D` | 2/3 | 0/989/138 | pending | – | – | – | – | – | – | – | – | – |
| 14 | `0x01` | 2/3 | 0/697/38 | pending | – | – | – | – | – | – | – | – | – |
| 15 | `0x4F` | 2/3 | 0/569/53 | pending | – | – | – | – | – | – | – | – | – |
| 16 | `0x00` | 2/3 | 0/443/98 | pending | – | – | – | – | – | – | – | – | – |
| 17 | `0x5E` | 2/3 | 0/394/96 | pending | – | – | – | – | – | – | – | – | – |
| 18 | `0x72` | 2/3 | 0/393/32 | pending | – | – | – | – | – | – | – | – | – |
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
| *(populated wave by wave)* | – | – | – | – |

## Direct fixes landed in this audit

| Wave | Commit | Scope | Rooms | Summary | Verification |
|---|---|---|---|---|---|
| *(populated wave by wave)* | – | – | – | – | – |

## Wave-by-wave detailed findings

*(Each wave of 18 rooms is appended below after multi-angle visual review of 3D lit, 2D reference, bones skeleton, and lamps-off sheets.)*
