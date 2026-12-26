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
| Reviewed / Total | **72 / 127** |
| Fixed & verified this audit | 1 |
| Rating 5 / 4 / 3 / 2 / 1 (new strict, by Look) | 0 / 10 / 49 / 13 / 0 |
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
| 19 | `0x0E` | 2/3 | 0/392/160 | reviewed | 3 | 3 | Jagged rubble (NE/SW); E stair cheek black dashes; leaning chairs | Table cuboid ok; stair cheeks/drapes/alcoves flat | Drapes, chairs/throne, NW armour, NE chest, rubble | Gorgeous stained-glass rays; minor white core; clean lamp | Clean inside; E border wedges x>=512 | kRoughSide ok; E stair cheek dashes & dark W side | R quick-fix + needs-model |
| 20 | `0x7E` | 2/3 | 0/343/80 | reviewed | 3 | 2 | 3 acid machines detached from ceiling pipes (P2); leg seams y=352 | Machines are flat stacked cards; console/fans flat | 3 unified acid machines+pipes, grates, emitters | Bug 109 severe: machines crushed black vs acid | Detached dome exposes pipe stub; W border stripes | kRoughSide ok; narrow grey plates 1216/1376,350 | S renderer-code + R needs-model |
| 21 | `0x28` | 2/3 | 0/294/112 | reviewed | 3 | 3 | SE stair shafts float; buried upper flames (1128/1240,1112); 6/9 void | Shrines solid; SE stair twin cols stacked cards | SE stair cols/lamp niches, skull piles, E torch | Unexplained lamp ghost shadow ~1190,1240-1260 (P9) | Clean interior; 6 tour stops in off-map void | Hall ok; exterior W dark stretch; paper-thin cols | R quick-fix (hump) + needs-model |
| 22 | `0x64` | 2/3 | 0/294/22 | reviewed | 4 | 3 | Cleanest net (tall:0, max 22); orange fold SE pot ~288,200 | 4 tiny pyramids true 3D; N pillars blend in wall | SE large stone pot, N pillars, moss clump | Great lamp delta; crisp pyramid shadows; 0 ghosts | Clean interior; 1-px border streak x=0/336 | W & E cave walls heavily streaked black (no Side) | R quick-fix (kRoughSide + pot) |
| 23 | `0x71` | 2/3 | 0/200/112 | reviewed | 3 | 3 | Side stair banister sawtooth; buried barrel pyr & banner; 3/9 void | Free foyer cols crisp; banisters shear; crates crushed | Barrel pyr, crates/counter, flush pillar torches | Great fluted bays; white lamp leak in SE slit (P8) | Deep black slit beside SE crates ~910-950,1480-1560 | Fluted ok; dark flat stair/foyer slit sides | R needs-model + quick-fix |
| 24 | `0x79` | 2/3 | 0/197/48 | reviewed | 3 | 3 | Border tris slice gutters (P3/4/8); P7 turn overlap; 11 spout posts | Brick hall walls crisp; chests flat; gutter rim low | Chests, slime spouts, broken gutter grates | Clean lamps, 0 ghosts; slime paler/no scales | Black/red border tris cut gutters at x=0/1792 | Cleanest brick sides; wavy N mossy overhang | S renderer-code (borders/slime) + R quick-fix |
| 25 | `0x7A` | 2/3 | 0/197/72 | reviewed | 3 | 3 | Detached/warped slime falls (Bug 107); N rim teeth; stair seam | Gutters boxy/pinched ends; heightfield cliff sheets | Both falling slime jets as upright cards | Strong lamp; faint lit line void P1; pale blowout | Dark gap behind left slime fall | Heavy vertical UV streak E/W walls (200..272) | S renderer-code + R quick-fix/needs-model |
| 26 | `0x04` | 2/3 | 0/142/23 | reviewed | 4 | 3 | Tree-row zigzags; Boy clipped E leaves; Bug 17 bay bar gone | Well crisp 3D cylinder; N cliff slopes | E wood 6 strip bands -> cohesive 3D trees | White dual-lamp blowout (P5); blue/orange clash (P2) | Bright sand squares between E tree rows 330..384 | Stretched N cliff streaks; flat-cut E tree walls | S renderer-code + R quick-fix/needs-model |
| 27 | `0x13` | 2/3 | 0/132/48 | reviewed | 3 | 3 | Black slit W of stairs (176..190,90..215); red stair flanks | Good 48px terrace; flat bridge plane; E block flat | W gnarled tree & S canopy flattened (kRoughLevel) | Crisp lamp delta; slit heightened on stairs (P4) | Tiny gap under E block; good W/S border extend | Stretched N cliff; compressed stair/E block sides | S renderer-code + R quick-fix/needs-model |
| 28 | `0x74` | 2/3 | 0/49/96 | reviewed | 3 | 2 | 3 giant S pillars smashed flat (kRoughFlat); P7-9 void; vent warped | Upper hall solid; S columns flattened rugs | 3 giant S pillars, skull-pipe jets, round vent | Great torches P2; mist veil over skulls | Dark gap left of upper stair rail; P7-8 void edge | Stretched upper wall hides vent; no S col sides | S renderer-code + R needs-model (rough.inc:1407) |
| 29 | `0x4B` | 2/3 | 0/12/48 | reviewed | 3 | 2 | ~95% pitch black; off-room W magenta stripes; E blue shards | 96px hall walls in bones; sawtooth S edges | Switch plates could get raised carved rim | Zero lamp ON/OFF delta (real-lamp rule unmet) | W off-room magenta bands hidden by black mask | Tiny lit rock arcs ok; rest hidden in darkness | S renderer-code (dark circle/tour) + R needs-model |
| 30 | `0x22` | 3/3 | 0/8032/110 | reviewed | 2 | 2 | 5/9 black void; 8032 jumps (110px); straight cut seams (Bug 57) | Dead trees are spiked ridges; signpost flat/tilted | All dead trees, signpost, stumps, organic canopy | Blue/orange clash + ghost patch P2; Boy hidden P6 | 7/9 panels off-room magenta bands; sub-room cuts | Razor diagonal wall smear P2; severe trunk streaks | S renderer-code (wood/Bug 57) + R needs-model |
| 31 | `0x3E` | 3/3 | 0/5817/47 | reviewed | 3 | 3 | 0 holes/tears; orange ramp fins on 4 basins; flat dirt mounds | Pipes/gutters 3D cylinders; side walls sloped ramps | U-shaped floor bone rings, stair treads, hatch | Near-zero Boy/Dog lamp delta (ON≈OFF); no pipe shadows | Clean south chasm void; leaning fins over void | side-1..4 pull edge dots across diagonal ramps | M needs-model (3e/shape.json) + renderer-code |
| 32 | `0x51` | 3/3 | 0/3493/42 | reviewed | 3 | 3 | 16px stair-stepped hut walls; twisted rack bones; left hut bleed | Step-tiled walls (want smooth oval cylinder ×9) | Wooden spit/rack/stool, hearth rim rocks + smoke | Great window beam + fire glow; maroon foot; ON≈OFF lamp | Adjacent huts peek into left margin behind black | Stepped facets read as pale angled planks | M needs-model (oval cylinder×9) + renderer-code |
| 33 | `0x38` | 3/3 | 0/2317/34 | reviewed | 2 | 3 | Large magenta W border holes (x<0, P2/5/6/8); stray dirt scrap P2 | Organic maze; flat paths; extruded bush banks | Palms/fan-ferns embedded flat; purple flowers flat | Great warm Boy + cool Dog lamp delta; 0 ghosts | W widescreen hole x<0 + E dashed jumps x≈1328 | Vertical mud/leaf bank slopes slightly stretched | S renderer-code (W border void) + R needs-model |
| 34 | `0x39` | 3/3 | 0/1917/96 | reviewed | 2 | 2 | Sky y=0..372 giant flat cyan blocks (P1-5); tower crown vanished | Tower front-only (no W/E sides); castle-a/b/c sliced | Round drain well flat; arched windows unlit | Great Dog lamp on cobbles (P7); windows unlit | Tower crown gap; clean W castle extend | Tower W side missing black board; combed castle | M needs-model (39/shape.json) + S sky UV/clip |
| 35 | `0x26` | 3/3 | 0/1634/32 | reviewed | 3 | 3 | Spiky yellow gourd dome fans; S gourd square dirt apron; NW shard | 3 gourds solid domes; S gourd boxy dirt seam | Yellow forest flowers flat; layered rim foliage | Textbook warm lamp ON/OFF delta; 0 ghosts | Seamless forest border fill (no 2D black bars) | S gourd square dirt apron edge; smooth canopy | M renderer-code (gourd cap/apron) + R flowers |
| 36 | `0x1E` | 3/3 | 0/1159/68 | reviewed | 3 | 3 | Folded wing walls (70/250,110..160); 68px pillar combs; text box | Stone table crisp cuboid; front-only wing walls fold | Winged statue pillars, 3 E urn rims, skull plaques | Stunning torchlight + clean lamp delta; 0 ghosts | Pitch-black outer voids cleanly unlit (no haze) | Folded diagonal brick tris; stretched east-corner | R needs-model (1e/shape.json) + S corner close |
| 37 | `0x41` | 3/3 | 0/523/24 | reviewed | 2 | 3 | Off-room magenta bands P1-4/6; small tear P4 left edge | Cave mouth & grey stone ruins slightly flat | Central fern/palm cluster flat (detach 3D) | Subtle warm lamp delta; canopy parallax cuts Boy P5 | Widescreen magenta border holes P1-4/6 | Dark canopy sides ok; cave NE rock scrappy | S renderer-code (kCanopy Bug 9 + border void) |
| 38 | `0x21` | 3/3 | 0/466/89 | reviewed | 3 | 3 | 0 holes/tears; 89px yellow/orange jump bands cliff/lip | Waterfall/cliff & SE rocks jagged, not 90° | West black trees flat/cardy; boulders flat | P3 white/cyan waterfall blowout; P2 cave-roof leak | x=256 dark empty pool streak (Bug 57) | Stretched dark vertical bar x=256; rough lips | M renderer-code (light/water) + quick-fix |
| 39 | `0x27` | 3/3 | 0/396/34 | reviewed | 3 | 3 | 0 holes/tears (Bug 139 fixed); 34px jumps pit rims/P2 | 3 crystals crisp 3D prisms; deep 90° bone pits | Giant mammoth skull flat card; ribcages flat | Strong lamp delta, 0 ghosts; slight cyan/amber clash | Black square void W of skull (P2, ~352) | Stretched dark brown inner pit columns | M needs-model (skull) + quick-fix (P2 void) |
| 40 | `0x24` | 3/3 | 0/297/172 | reviewed | 2 | 3 | Red+magenta tear seam P6 (x<0); 0 internal hall tears | Hall walls crisp cuboids; P8/9 free col thin card | Free col cylinder, rubble mounds, pit rims | Great torches/lamp; cyan/amber clash P5; dark boxes | 5/9 tour stops void; chasm scraps in heights.png | Pitch-black divider/pillar tops & flat dark sides | M renderer-code (P6/chasm/sides) + needs-model |
| 41 | `0x30` | 3/3 | 0/294/96 | reviewed | 3 | 3 | 0 holes/tears; hammock net/R-post vanished P5; 96px red | Tables/benches crisp; cabins N walls 2-4 depths | Hammock, crate/barrel pyramids, cauldrons/pots | Great cave torches; P6 void leak; cabins dark (75%) | 5/9 tour stops void; P6 clips torches | Striped rock pier P5 (272..336); dark cabin sides | M quick-fix (hammock/N walls/pier) + needs-model |
| 42 | `0x1A` | 3/3 | 0/169/222 | reviewed | 2 | 3 | Magenta border holes P1/2/5; 222px red fans P1/2/8 | Stairs/landings crisp; giant pillars flat slabs | Giant fluted pillars -> round/octagonal 3D cols | P1-3 cyan/white blowout; P4 lights void; Dog desync | Widescreen magenta border holes P1/2/5; P4 void | Hard-edged back-wall panels; smeared P4 pillar | S renderer-code (Dog Z/fans/lamp) + needs-model |
| 43 | `0x67` | 2/4 | 0/27223/58 | reviewed | 3 | 3 | 0 holes/tears; red notch E cliff (1342,62); bug-leg jumps | Good cliffs.mts walls; blocky E alcove notch | Bug leg hollow clearance; thorns noisy (Bug 15) | Lamp leaks down plateau onto tar (1342,62); blowout | Good widescreen tar/plateau; blotches under leg | Clean cliffs; flat E notch; dark bug underside | S renderer-code (leak) + R bug leg/E notch |
| 44 | `0x7C` | 2/4 | 0/20357/200 | reviewed | 2 | 2 | Striped magenta hole NE (1610,146); massive parapet fans | Sheared buttresses (Bug 23); warped dormers; crates | Portcullis/gargoyles, 3D crates/barrels, dormers | Faint glow behind clipped wall; blue wash S wall | NE hole y<176; smeared void; lone roof tips y~945 | Smeared E wall, warped dormers, sheared ribbons | S parapets/roofs/props + R NE hole/S tips |
| 45 | `0x3C` | 2/4 | 0/16000/72 | reviewed | 3 | 4 | Scene-locked to NW chamber (8/9 repeat); 0 holes/tears | Good cave walls & pot; shallow lava rim (want 90°) | Curved 3D ribcages; varied stalagmites | Gorgeous warm lava glow; clean subtle lamp; 0 ghosts | Clean widescreen rock/void extend | Clean vertical striations; 16px stepped teeth | M needs-model (empty 3c for E channel) + pit rim |
| 46 | `0x59` | 2/4 | 0/15542/96 | reviewed | 2 | 2 | Magenta hole SW (126,1230); Boy squashed at y=2; diag plank | Crisp 3-tier cliffs; floating slatted stairs/plank | Clean pebble piles, solid carved stairs, dry grass | Lamp leaks down cliff (2,126); glare on rubble | SW hole; wrapped beige blocks W margin (x<0) | Superb main cliffs; sheared tan shard/plank | S y=2 clip/W wrap/leak + R SW corner/plank |
| 47 | `0x4E` | 2/4 | 0/9756/94 | reviewed | 4 | 4 | 0 holes/tears; razor-straight buttresses; minor Boy trench | Solid slanted buttresses, bridges & walls; hollow cart | Refine cart (2,446) & baskets (Bug 32); banners ok | Crisp atmospheric balanced light; 0 ghosts | Seamless widescreen W & E alley fills | Superb masonry on slanted flanks & soffits | Mostly clean · R cart/banner parallax |
| 48 | `0x7B` | 2/4 | 0/7530/135 | reviewed | 3 | 3 | 0 holes/tears; Boy squashed at y=2 (266,2); skewed NE crate | Great houses & flower beds; flat gargoyles | Matched 3D crates/barrels, bed flowers, E wall ivy | Electric-blue lamp leak (454,194); bleaches gargoyle | Smeared tan slope extrapolation W margin (2,62) | Clean house facades; stretched W margin & crate | S y=2 clip/leak/W smear + R NE crate/ivy |
| 49 | `0x19` | 2/4 | 0/6172/158 | reviewed | 2 | 3 | Red cliff spikes; border magenta tris P3-6; E grass seam | Hedges & bridge rails solid cuboids; jagged cliff lips | 9 purple autumn trees need unified trunk+crown | Lamp leaks thru W bridge deck (6,550, Bug 132) | Striped magenta tris past E/W borders P3-6 | Vertical comb cliff under W bridge (86,574) | S renderer-code (leak/borders) + R cliff |
| 50 | `0x0B` | 2/4 | 0/5154/100 | reviewed | 3 | 3 | 0 holes/tears; red jump strip W porch (~384,52, Bug 135) | Cols, spiked wall, portcullis & buttresses solid 3D | ok (colonnade/gate modelled; lily pads flat ok) | Clean pools/portcullis; minor hot-spot on steps | ok (widescreen extends spiked walls cleanly) | W porch side sheared dark; E outer wall stretched | R needs-model (porch/outer side walls) |
| 51 | `0x0A` | 2/4 | 0/4914/75 | reviewed | 3 | 3 | 0 holes/tears; Bug 30 fixed; SE corner comb (730,1198) | Stalls/awnings/houses cuboid; tall cages skew noisy | Tall bird cages, woven baskets, clay jug clusters | Traders under awnings too dark (Bug 31) | ok (widescreen fills W wall cleanly) | SE building corner streak; diag W gate stretch | S lighting/props + R cages/baskets/SE corner |
| 52 | `0x02` | 2/4 | 0/4191/255 | reviewed | 1 | 2 | Raw 02: upper mansion roof/dome missing (h>=255 magenta) | Gate/posts/wall/gargoyles great; wall under W trees | Dense W/E foliage flat sheet; gate bars crisp 3D | P4-5 upper facade very dark; gate bar shadows great | Huge magenta hole upper mansion (h>=255 clip) | Vertical orange/red corner seam W edge (190,446) | S height>=255 clip + check 02-scene |
| 53 | `0x08` | 2/4 | 0/4076/79 | reviewed | 3 | 4 | 0 holes/tears; tiny SW roof red cluster; calm canal | Houses, cols, walls & both canal bridges crisp 3D | 3 plaza trees are blob canopies over thin trunks | Smooth warm lamp pools; minor plaza hot-spot | ok (widescreen fills W wall cleanly) | Slight diag stretch inner E gate buttress (762,418) | R needs-model (3 trees, E gate buttress) |
| 54 | `0x1C` | 2/4 | 0/1712/121 | reviewed | 3 | 3 | 0 holes/tears; red border spikes P5/7/9; shaft notches | Balcony/cols/fountain/S walls solid (Bug 53 fixed) | Broken cart (~510,410), barrel/pot/urns, blob trees | Hard upright lamp cutoff on fountain pool (578,322) | ok (check border edges P5/7/9) | Saw-tooth notches on col shafts; NW dark smudge | S water lamp cutoff + R cart/urns/shafts |
| 55 | `0x58` | 2/4 | 0/1536/72 | reviewed | 3 | 2 | Missing golden winged scarab idol+chains (176..368,0..96) vs 2D | Walls & podiums crisp; idol missing | Restore/pop out golden winged scarab idol+chains | Cool blue Dog lamp circle on floor (P8); slivers by torches | Tiny black slivers upper exit torches (190/322,500) | Walls & podium sides clean | R needs-model (58/shape.json idol) + S lamp |
| 56 | `0x68` | 2/4 | 0/1364/235 | reviewed | 3 | 3 | 0 holes/tears; red jumps upper cave arch, lift chains & aft rail | 3D ship model great; flat crane (~250,650) & crate cards | Crane, crates/barrels, lift chain cleanup | 4-5 oversized diagonal plank shadows on sand; cyan water glare | Seamless widescreen beach fill | Ship hull & cliff sides clean | S plank shadows/water glare + R crane/chains |
| 57 | `0x4C` | 2/4 | 0/794/63 | reviewed | 4 | 4 | 0 holes/tears; Bug 120 fixed; tiny NE rim red jump (x>336,y<32) | Portcullis, way-out, buttresses & podiums solid 3D | 4 water jets & statues great | Bar/statue shadows great; blue glare portcullis + hotspot | Wall behind 4 jets whole | Buttresses & gate jambs clean | Mostly clean · R NE rim + S portcullis glare |
| 58 | `0x46` | 2/4 | 0/788/144 | reviewed | 3 | 3 | All 9 panels locked to Ruffleberg cutscene (needs empty 46) | N hall kRoughTube pipes ok; flat turbine/CRT | Turbine, CRT console (S room/corridor unchecked) | CRT glow good; N hall light balanced | Small stair-base creases (352/640,208) | Stretched metallic side walls (no kRoughSide) | R quick-fix (kRoughSide) + empty 46 re-tour |
| 59 | `0x40` | 2/4 | 0/590/105 | reviewed | 3 | 3 | 0 holes/tears/red; straight horizontal seam y=480 S gorge | Rock step 0->16 seam; straight leaf cut 224..288,112 | Trim leaves 224..288,112; smooth S gorge rock | Golden/white lamp blowout S shore; cyan water glare; rings | Clean border fills | y=480 straight horizontal rock seam | R quick-fix (y=480 step/leaves) + S glare |
| 60 | `0x7D` | 2/4 | 0/443/56 | reviewed | 3 | 4 | Standout window sunbeams; tour P6/9 hit off-map void (Bug 112 unchecked) | 10 houses crisp; stepped 3-tier chimney (1648..1712) | 3D chimney & crate/barrel volumes | Great sunbeam grids & dark-hall lamp delta; 0 ghosts | Faint void haze above N wall (y=2) | Clean house sides; stepped chimney card | R needs-model (chimney/crates) + re-tour SE |
| 61 | `0x6D` | 2/4 | 0/43/16 | reviewed | 4 | 3 | 0 holes/tears; pale tile scrap N foot (~185,220) & 2 wall patches | 176px rock shaft & flat grating over water solid | 4-part boss pops well (kRoughBody) | Water far brighter teal than 2D (Bug 131); square blue lamp tiles | Clean shaft walls | kRoughSide rock shaft clean | S water tint/lamp reflect + R N foot scraps |
| 62 | `0x17` | 2/4 | 0/0/0 | reviewed | 2 | 4 | Large striped magenta border holes (y<0, x<0, x>=464); 0 internal | 3-tier bone bridges paper-thin kRoughPlane sheets | Give bridges underside/side thickness | Clean warm Boy-lamp delta (P4-9); 0 ghosts | Widescreen void border magenta holes (P1-3/5-8) | Paper-thin bridge edges without depth | S widescreen border skirt + R bridge thickness |
| 63 | `0x4A` | 2/4 | 0/0/0 | reviewed | 4 | 3 | 0 holes/tears/jumps; horizontal room mirror seam at x=0/320 (6/9) | kRoughFlat flattens side pipes, S coils/tanks & stairs | Un-flatten side-wall pipes & S coils/tanks | Balanced Boy+Dog lamps inside room; 0 ghosts | Mirror seam past x=0 and x=320 | Flattened side pipes lack 3D sides | S narrow-room border mirror + R rough.inc |
| 64 | `0x5D` | 2/4 | 0/0/0 | reviewed | 4 | 4 | 0 holes/tears/jumps; razor-clean court walls, merlons, gates & beasts | Walls, barred gates & curved beasts crisp 3D | 4 courtyard trees/bushes suppressed flat by shape.json | Barred gate shadows & parapet occlusion great | 39 clean fills; zero holes | paint side faces clean throughout | Mostly clean · R 4 courtyard trees in 5d/shape |
| 65 | `0x70` | 3/4 | 0/8073/240 | reviewed | 2 | 3 | Striped magenta holes y<0 (P1/3/9); sawtooth arcade posts; Boy clipped P1 | Dramatic -144 bridge drop; jagged arcade posts | Clean arcade columns & roof accents | Boy lamp leaks down thru bridge deck (318,318, Bug 132) | y<0 magenta border holes; black gap clip (574,2) | Severe vertical UV smear on E palace flank (896..1072) | S y<0 skirt/bridge leak + R 70/shape.json |
| 66 | `0x69` | 3/4 | 0/7941/108 | reviewed | 3 | 4 | 0 holes/tears; orange/yellow cliff-rim jump hatching fans (P1-3/7-8) | Strong cliffs.mts stepped temple (h<=432) | Large non-cuttable border ferns/palms flat | Crisp grass tufts (0 plank shadows); rich dual-lamp light | Seamless widescreen jungle extension | Mild stretch on sloped mossy cliff flanks | R needs-model (cliffs.mts flanks + border palms) |
| 67 | `0x62` | 3/4 | 0/5815/46 | reviewed | 4 | 4 | 0 holes/tears; spine-w704 slightly clips SE hanging banner (P6) | Wagons, 3D wheels & stage crisp cuboids | Dynamic roof smoke (currently static cards) | Strong balanced lighting; 0 ghosts | Seamless widescreen fills | Mild 16px side-texture repeat on wagon flanks | Mostly clean · R spine-w704 trim in 62/shape |
| 68 | `0x3D` | 3/4 | 0/5413/48 | reviewed | 4 | 3 | 0 holes/tears; gutter end-post blurs to 48px mound (748,1176 P9); P6 slit | Straight gutters & kRoughDip crossings crisp; curved basins stepped | Smooth curved basin rims & end-post | 0 ghosts; Dog cool lamp contrasts unlit dark lava | Seamless widescreen lava/crust fill; tiny P6 corner slit | 16px stair-stepped curved basin fronts | R quick-fix (748,1176 post) + S lava/lamp |
| 69 | `0x6E` | 3/4 | 0/5307/149 | reviewed | 4 | 4 | 0 holes/tears; Bug 44 great pillar fixed; minor stair sawteeth; 3/9 void | Great pillar & hall cuboids crisp | Armours & banners pop nicely | Great torchlight & lamp delta; 0 void haze | Notched P1 door-wall edge; check 160,190 Bug 94 | Clean masonry sides; stepped south-tops (P9) | Mostly clean · follow-up look at 160,190 |
| 70 | `0x1F` | 3/4 | 0/4259/65 | reviewed | 3 | 3 | Scene-locked to x~110..480 (needs empty 1f); 6 spiky kRoughTube stumps | Platform cuboid crisp; bridge rails fragmented tooth boxes | Round rock stumps & continuous bridge rails | Scene-locked (lamps unchecked on E bank/SW corner) | Unchecked SW 0..40,320..340 (needs empty 1f) | Stepped rock stumps & smeared right river cliffs | R needs-model (stumps/rails) + empty 1f |
| 71 | `0x75` | 3/4 | 0/3630/128 | reviewed | 2 | 3 | Striped magenta W border hole (x<0 P2); Bug 15 stair brick fan; boiler red fans | Slit-window niches solid; boiler domes serrated | Smooth cylindrical boiler domes & pipes | Slit sunbeams great; mild P2 Boy+sunbeam blowout | Widescreen W border hole x<0 (38,126 P2) | Diagonal brick fan under stairs; serrated boiler sides | S W border hole/stair fan + R boilers |
| 72 | `0x11` | 3/4 | 0/3569/143 | reviewed | 3 | 3 | Scene-locked to lower/mid hall (needs empty 11); 3 red fans on S statues | Lower parapet/statues solid; lintel wires tangle | 3 mid candelabras flat on floor | Warm hearth+green flame great; Dog blue glow on void wall P5 | Upper gallery y=0..350 hidden by scene lock | Clean hall sides; P7 floor washout | R candelabras/lintel + S void glow + empty 11 |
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
| Widescreen border holes, stray dirt scraps & black wedges slicing gutters | `0x0E` `0x38` `0x4B` `0x64` `0x79` `0x7E` `0x22` | 1.Geom / 5.Holes | renderer-code | open (P0) |
| Dual-lamp exposure blowout / blue-orange split clash & weak/zero lamp delta in caverns/huts | `0x04` `0x22` `0x3E` `0x4B` `0x51` `0x74` `0x7A` | 4.Shadow | renderer-code | open (P1) |
| Front-only `shape.json` walls fold diagonally / lack side faces | `0x1E` `0x39` `0x3E` | 2.Cuboid / 6.Sides | needs-model / renderer-code | open (P1) |
| Sky backdrop UV/projection collapses into flat cyan blocks at top border | `0x39` (P1-5 + vanished crown) | 1.Geom / 5.Holes | renderer-code | open (P1) |
| Flat-card hero props over glowing liquids / detached ceiling pipes (Bug 107/109) | `0x74` `0x7A` `0x7E` | 2.Cuboid / 3.PopOut / 4.Shadow | renderer-code / needs-model | open (P1) |
| Boy sprite squashed/flattened horizontally at top border `y=2` | `0x59` `0x7B` | 1.Geom | renderer-code | open (P0) |
| Height ≥ 255 clipping erases upper mansion roof/dome in raw tour | `0x02` (P1-3 full magenta hole) | 1.Geom / 5.Holes | renderer-code | open (P0) |
| Companion (`Dog`) height/scale desync & floating over void | `0x1A` (P5/P8/P9) | 1.Geom / 4.Shadow | renderer-code | open (P1) |
| Lamp leaks down through bridges/plateaus/cave roofs & hard water cutoff | `0x19` `0x1C` `0x21` `0x59` `0x67` `0x7B` | 4.Shadow | renderer-code | open (P0) |
| Narrow-room horizontal mirroring seam at `x=0` / `x=roomW` | `0x4A` (6/9 panels) | 1.Geom / 5.Holes | renderer-code | open (P1) |
| `shape.json` suppresses `rough.inc` trees/props (`0x5D` flat trees, `0x58` missing scarab idol) | `0x58` `0x5D` | 3.PopOut | needs-model | open (P1) |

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

### Wave 2 (ranks 19–36: `0x0E` `0x7E` `0x28` `0x64` `0x71` `0x79` `0x7A` `0x04` `0x13` `0x74` `0x4B` `0x22` `0x3E` `0x51` `0x38` `0x39` `0x26` `0x1E`)

- **Audited:** 18 / 18 rooms across 3D dramatic + lamps ON, 2D reference, `bones` skeleton, dramatic lamps OFF, and `heights/<r>.png` (full batch notes in gitignored `out/renderer/lab/audit-reports/batch-04..06.md`).
- **Queued `rough.inc` quick-fixes (deferred while concurrent agent edits `src/soe_maps3d_rough.inc`):**
  - `0x64`: add `kRoughSide` (e.g. `{ 0x64, kRoughSide, 192, 32, 224, 80, 0 }`) + detach SE pot `272..304,184..224`.
  - `0x0E`: calm NE rubble `368..432,192..240`; `0x28`: flatten lamp-ON ghost-shadow hump `~1184..1216,1216..1248` (P9).
  - `0x74`: shrink blanket `kRoughFlat` (`rough.inc:1407-1408`) that crushed 3 giant south fluted pillars into flat rugs.
- **High-impact systemic findings:** Widescreen off-border magenta holes & gutter-slicing wedges (`0x38`, `0x79`, `0x4B`, `0x22`) are invisible to `audit-baseline.json`. `0x39` sky backdrop collapses into flat cyan blocks at `y=0..372` and loses the clock-tower crown (plus missing W/E side faces on `"tower"`). `0x7E` Bug 109 remains severe (machines crushed pitch-black and detached from exhaust pipes). `0x22` has 8,032 jumps (110 px) with 0 `rough.inc` lines.
- **Confirmed fixed:** `0x04` Bug 17 bay bar gone; `0x13` Bug 19 bridge solid; `0x26` Bug 138 repaired; `0x7E` Bug 97 stays fixed.
- **Tour coverage caveats:** `0x28` (6/9 void), `0x71` (3/9 void), `0x74` (3/9 void), `0x22` (5/9 void), `0x4B` (all 9 ~95% pitch black — darkness mask blocks real lamp), `0x51` (`51h1.sav` not separately run).

### Wave 3 (ranks 37–54: `0x41` `0x21` `0x27` `0x24` `0x30` `0x1A` `0x67` `0x7C` `0x3C` `0x59` `0x4E` `0x7B` `0x19` `0x0B` `0x0A` `0x02` `0x08` `0x1C`)

- **Audited:** 18 / 18 rooms across 3D dramatic + lamps ON, 2D reference, `bones` skeleton, dramatic lamps OFF, and `heights/<r>.png` (full batch notes in gitignored `out/renderer/lab/audit-reports/batch-07..09.md`).
- **First 4/5 Look rooms:** `0x4E` (Net 4 / Look 4), `0x08` (Net 3 / Look 4), `0x3C` (Net 3 / Look 4, scene-locked NW chamber).
- **Critical new defects:** `0x02` raw tour loses upper mansion roof/dome (height ≥ 255 clip → full magenta hole); `0x59` & `0x7B` squash Boy horizontally at `y=2`; `0x1A` Dog height/scale desync; `0x7C` NE striped magenta hole (`1610,146`, `rough.inc` cap starts at `y=176`); `0x59` SW magenta hole (`126,1230`) + wrapped beige crenellated blocks past `x<0`; `0x30` broken hammock (`rough.inc:1585`) & 2–4 depth cabin north walls; `0x19` bridge lamp leak (`6,550`, Bug 132).
- **Confirmed fixed:** `0x21` Bug 137; `0x27` Bug 139; `0x24` Bug 136 inside halls; `0x0A` Bug 30; `0x1C` Bug 53.
- **Follow-ups:** check `02-scene`, `empty 3c` (E channel), `0x0B` Bug 41 (`916,547`, `1010,547`), and `0x24` central chasm.

### Wave 4 (ranks 55–72: `0x58` `0x68` `0x4C` `0x46` `0x40` `0x7D` `0x6D` `0x17` `0x4A` `0x5D` `0x70` `0x69` `0x62` `0x3D` `0x6E` `0x1F` `0x75` `0x11`)

- **Audited:** 18 / 18 rooms across 3D dramatic + lamps ON, 2D reference, `bones` skeleton, dramatic lamps OFF, and `heights/<r>.png` (full batch notes in gitignored `out/renderer/lab/audit-reports/batch-10..12.md`).
- **New 4/5 Look rooms (+7, total 10):** `0x4C` (4/4), `0x5D` (4/4), `0x62` (4/4), `0x6E` (4/4), `0x7D` (3/4), `0x69` (3/4), `0x17` (2/4 — border holes only).
- **Notable defects caught:** `0x58` golden winged scarab idol & chains missing in 3D (`176..368,0..96`); `0x5D` 4 courtyard trees flattened by `shape.json`; `0x70` bridge deck lamp leak (`318,318`, Bug 132), `y<0` magenta holes, and smeared E palace flank (`896..1072`); `0x17` & `0x75` widescreen border magenta holes; `0x4A` horizontal room-mirror seam at `x=0/320`; `0x40` `y=480` horizontal gorge seam; `0x6D` bright teal water + square blue reflections under grating (Bug 131).
- **Confirmed fixed:** `0x4C` Bug 120; `0x6E` Bug 44 great central pillar.
- **Scene-locked / partial coverage caveats:** `0x46` (Ruffleberg cutscene), `0x1F` (dialog lock), `0x11` (dialog lock hiding upper gallery) need `empty` re-tours; `0x7D` SE chambers & `0x6E` `160,190` need targeted follow-up looks.
