# 3D maps: every room judged, 2026-12-25

Four agents, each with a quarter of the rooms, compared every room from nine places with the game's own picture of the same frame (`node tools/renderer/tour.mts`: 2D on
the left, 3D on the right) and did not know what had been repaired. After them five agents went through the rooms once more, worst first, and rated their own rooms again.

- **Judge** is the independent, strict rating **before** that last round: 5 nothing to do, 4 only seen when looked for, 3 faults one sees while playing, 2 one of them spoils a place, 1 worse than 2D.
  It is the rating of the worst place, not of the whole room.
- **After** is the rating by the one who repaired the room. Nobody else has looked at it since. A dash: the last round did not reach the room, or it was good enough.
- Still pictures only. Nobody has played these rooms in a window; flicker and movement were not judged.

| Rating | 5 | 4 | 3 | 2 | 1 |
|---|---|---|---|---|---|
| Judge, 122 rooms | 0 | 8 | 63 | 50 | 1 |
| with the repairers' own ratings where there is one, 2026-12-28 | 1 | 121 | 0 | 0 | 0 |

**2026-12-26:** a full 7-category independent audit of all **127 / 127** rooms (`0x00`..`0x7E`, worst → best on frozen snapshot `f2ab58d`) is complete in [room-audit-2026-12-26.md](room-audit-2026-12-26.md) — strict Look histogram: **5:** 5 (`0x15` test map + 4 flat pictures), **4:** 20, **3:** 87, **2:** 15, **1:** 0; strict Net histogram: **5:** 5, **4:** 23, **3:** 68, **2:** 28, **1:** 3.

**One room is a 5:** `0x17`, by its repairer's eye; the owner gives it 8 to 9 of 10 (2026-12-30, [owner-rules.md](owner-rules.md)). Not judged: `0x15` (a test map); `0x50` `0x53` `0x61` `0x6A`, 3D since 2026-12-30, wait for a fresh reviewer.

**2026-12-27: the owner judges a 5 by the skeleton** ([what it must show](../renderer/bones.md)). The ratings below come from painted pictures and were not given again.

## What to do next

1. The owner played on 2026-12-28 and named seven faults in four rooms the repairers had called a 4: `0x0A` `0x1D` `0x1E` `0x4C`. Their own eyes are too kind. All seven are repaired, and the owner has not seen it yet. Look for the same kind of fault in other rooms before trusting a 4:
   things on both layers that are torn along their tiles, walls that end in slants, a figure one stands in the middle of. First: the northern wall of `0x7B` behind the stalls ripples (stand at 310,490 and 470,500).
2. The other rooms with cliffs (`0x07` `0x5C` and more): their sides are still slopes and their rims combs. `0x25` `0x59` `0x5A` `0x5B` `0x67` `0x69` have theirs from
   [`cliffs.mts`](../renderer/faces.md#cliffs) now, which reads them off the paint. What a sheet cannot do at all (slanting wall ends, wagons, balconies) is modelled as faces too.
3. `0x3E`: the lower half of both jets (faces cured the same in `0x4C`); `0x39`: the clock tower has no western side.
4. The light: since 2026-12-26 a picture is lifted where its walls make it darker than the ground (`Lift`, [light.md](../renderer/light.md)). Measured in one place of every room against 2D, the darkest are
   `0x30` `0x72` (75 %), `0x2A` (78 %), `0x0F` (81 %); before, sixteen rooms lay below 80 %, the lowest at 63.

**Where the work of 2026-12-26 stopped.** Done that day: the Tinker's things `0x14`, three storeys in `0x17`, castle slits, windows and painted light, the canyon `0x59` and `0x67`, the terrace of `0x4F`. In this order it would go on:

- `0x4F`: what its row names. Its net has 880 jumps. The ledge's height is settled (2026-12-28).
- `0x24`: black rectangles on the floor beneath pillars and torches, about 40 to 100 px left and right of the Boy at the fourth place of its tour. Not seen any more in the three places of the tour with floor in view (2026-12-28; [the floor nobody saw](../renderer/halls.md)).
- Cliffs that are still slopes with combs at the rim: `0x07` `0x5C` `0x24` `0x29` `0x2E`. First ask whether the levels are said rightly ([terraces.md](../renderer/terraces.md)); only then `cliffs.mts`.
- `0x71`: the edge round the stairs in the southern chambers.
- `0x59` left: small slits at the ends of steep rims, the ground behind the plateau's back from 700,250, a light wedge of sand near 40,1060. `0x67` left: thin grey slivers near 110,245, a dark wedge near 240,340.
- The sun: seen in every room under the open sky (2026-12-28). Without one are only `0x1D` `0x25` `0x26` `0x33` `0x38` `0x41` `0x5C`, all painted as night ([light.md](../renderer/light.md)).
- Nothing hidden in the light either: every room's brightness against 2D, three places each: 0.90 in the middle, the darkest `0x72` 0.71 and `0x54` 0.72, both for the black mass of their walls.
- **0 tears left across `0x3B` (141→0) and `0x3F` (21→0)** (fixed 2026-12-26 in `CornerOf()`, `src/soe_maps3d_world.c`). `0x4B` looks nearly black in the story: that is the game's own circle of darkness round the Boy.

## Rooms

Coordinates are room pixels. "(code)" and "(shape)" say where the cause was found.

| Room | Judge | After | What is left |
|---|---|---|---|
| `0x00` | 2 | 4 | The loose square of floor in the black is gone (2026-12-28). Grating walls hide the Boy half at 350,770 |
| `0x01` | 2 | 4 | Looked at again, no fault worth work (2026-12-28). The porch is level up to its rail, whoever comes out of the door stands on it (2026-12-27). Steps at both ends of the balcony, 155,140 and 275,140, and a thin slot along its rail; yellow and blue patch (bug 132) not touched |
| `0x02` | 2 | 4 | The wall, its railing and the gate are models, the gate throws the shadow of its bars; the house's rails lie on it; its front 69 to 98 % as bright as 2D in the story's scene (it was 49 to 85). Left: scraps of leaves in the black beside the house's western corner, 130 to 150,480 to 530. The ornament on the roof and its reflection in the glass are whole, the pigeons sit on the pillars (2026-12-27) |
| `0x03` | 3 | 4 | In the scene the camera climbs to the balcony with the picture (it stayed below, and all was black); front, rails, garden and gate looked at. The Boy walks up the steps and into the house on one floor, the camera does not follow him in (2026-12-27) |
| `0x04` | 2 | 4 | No plates of painted shade on the sand, no crown that ends square (2026-12-28). Left: only what one looks for |
| `0x05` | 2 | 4 | `Carry()` skips explicit `kRoughFace` ramps (`src/soe_maps3d_world.c`), west rim aligned `160→144`, east cliff extended `448..768` at `y=144,z=80` (2026-12-26): jumps 2681→1366, tall 103→56, worst 63→38 px, `flat` 0.00% |
| `0x06` | 2 | 4 | **The owner (2026-12-28): a pyramid has a very predictable shape, and ours was full of errors.** Built anew the same day from faces: two steps and a top with even slopes, stairs cut into them, porches on columns, barred gates, the well with treads, cracks that end in the dark, and all 22 small pyramids after one model. Wide picture and skeleton agree. Left: small blue scraps at the water's northern shore; the crowns of the big trees bulge |
| `0x07` | 3 | 4 | Nothing noted: both posts are round with their caps again, the rope is whole |
| `0x08` | 2 | 4 | Gates, statue, steps and both bridges are models, looked at from both ends of the square. Since 2027-01-01 the statue is the [stone dog](../3d-models/stone-dog.md), its concept approved by the owner. The far side of the buttresses has the paint of their twins |
| `0x09` | 3 | 4 | In the scene of the pit: its rubble lies flat, the sphinx has a head and no pillar (2026-12-27); since 2027-01-01 it is the [stone dog](../3d-models/stone-dog.md). Decks still dark |
| `0x0A` | 2 | 4 | **The owner (2026-12-28): carts very broken, hair and hats apart from their heads, a stone over a head, the hen belongs on top of its tub.** Repaired the same day, looked at from 18 places: carts, cages, tubs, pots and traders are [cutouts](../renderer/faces.md#cutouts). All gates and buttresses are models, looked at along both walls |
| `0x0B` | 2 | 4 | **The owner (2026-12-28): the palace should be a cuboid, but is a triangle.** Now it is one: front, both sides and the roof's edge upright and equally high, buttresses and spikes on them. Front wall with battlements and spikes, buttresses and porches are models. A fresh reviewer (2026-12-28): **does not work yet**, [bug 162](bugs.md) |
| `0x0C` | 4 | – | Side wall's rim kinks at its southern end (inn room only, the others never came into view). Its three windows throw rays and a patch of light in the shape of their arches; the painted shafts on the wall are gone (2026-12-26) |
| `0x0D` | 3 | 4 | The heaps of rubble and the great pillars stand upright. One red square of carpet beside the armours' heads at the great pillars (one sheet cannot hold armour and pillar at the same dot) |
| `0x0E` | 2 | 4 | Looked at again, no fault worth work (2026-12-28). Black dashes along the stairs' edge 480,150 to 200; chairs behind the table lean a little |
| `0x0F` | 2 | 4 | Void/closed-wall carrier lamp leaks cured by `CarrierBlocked()` (`src/soe_maps3d_light.c`, 2026-12-26, `flat` 0.00%); its slits lie in niches of their own depth and throw one slim streak (2026-12-26). Black pillar tops match 2D |
| `0x10` | 3 | 4 | Middle window bleached. The windows throw their colours down the hall (2026-12-26) |
| `0x11` | 3 | 4 | Nothing noted: the green flame and the hood are right again |
| `0x12` | 3 | 4 | The northern door is an archway one walks through. A faint second line of its arch lies in the passage. Its pipes are round, and the great one comes out of the wall (2026-12-28) |
| `0x13` | 2 | 4 | The black slits west of the stairs are closed: grass that lay a cliff too low, rock without a front (2026-12-28). It has a sun now. The short pipe runs into the rock |
| `0x14` | 1 | 4 | Pipes, three globes, both flying machines, telescope, stove, crate and barrel stand free of the wall and throw shadows; shelves are level boards (2026-12-26). The two openings let in white light, the lit tiles below them are gone. Seen from twelve places: stairs, railings, table and book stand whole. Side walls near black; `flat` 0.69 % at 218,106 |
| `0x16` | 3 | 4 | No paint hangs in the openings any more, the great root is whole; `flat` 0.00 to 0.71 % in eight places (5.2 before). A few dark scraps low in the depth, 480 to 560,700 |
| `0x17` | 2 | 5 | Three storeys (2026-12-26): one path runs beneath the other two, spines cross above the galleries, with shadows; ribs droop, arches hang. Seen from fifteen places on both collision planes. The Boy is seen in all exits, also at 462,554 |
| `0x18` | 3 | 4 | The foot of the second red leg is drawn out a little, 64 and 320,185 |
| `0x19` | 2 | 4 | Hedges are whole, the squares in the lawn gone, railings of the western bridge modelled. Left: a strip of grass against the rock beyond the eastern hedge, 1200,290 |
| `0x1A` | 3 | 4 | Looked at again, no fault worth work (2026-12-28). Hard-edged panels of the back wall |
| `0x1B` | 3 | 4 | **The owner (2026-12-28): south of Nobilia the 3D is gone, the whole decoration floats, the dunes could rise, the stones need models.** Repaired the same day: the ground goes round without an end, each stone lies on its own row, rocks are bodies, dunes have relief; walked over all four borders. The pyramids' feet in the north are models too: leaning walls with copings, a door in the flank, the causeway between piers. Left: one late frame (65 to 100 ms) where a script changes the ground near the Boy |
| `0x1C` | 2 | 4 | The balcony is a model that steps out over the columns; no shelf, no open beam. The cart in the south is whole, its load lies in it (2026-12-28). The lamp's light on the pool still ends at an upright line |
| `0x1D` | 4 | 4 | **The owner (2026-12-28): some pillars are still broken; their fire could have a body and shine brightly.** Repaired the same day: four whole round pillars, rows of living flames in the trench, their light over the whole ring. Left: a black corner beyond the map's edge from 432,740. A fresh reviewer (2026-12-28): **does not work yet**, [bug 161](bugs.md) |
| `0x1E` | 3 | 4 | **The owner (2026-12-28): triangles instead of proper walls, and a secret passage inside the wall.** Repaired the same day, looked at from 20 places: brick up to the ceiling, the passage inside it, statues and torches in one piece. Left: from the wing one can guess the passage, dimly |
| `0x1F` | 3 | 4 | Who leaps onto the huts stands on them (2026-12-27). Rays of grass in the south-western corner, 0 to 40,320 to 340 |
| `0x20` | 3 | 4 | Looked at again beside 2D: burnt patches gone, the wood's black bushes are the game's own. In the north the wood ends on the grass in a straight line |
| `0x21` | 3 | 4 | The streaks in the lake were the mirror image of the empty column past the border (2026-12-28). Left: small teeth along the cave's upper edge |
| `0x22` | 3 | 4 | Looked at again, no fault worth work (2026-12-28). Sheet only, no try: the wood's own code shapes trunk 240,20 (a trunk without a foot is a ridge) and the cuts at the pieces' edges; mist over the path 80 to 150 |
| `0x23` | 2 | 4 | All 18 remaining north/east/corridor walls lifted with `behind: true` void fill and `east-2` closed (`deep: 16`, 2026-12-26): jumps 1347→62, tall 124→0, worst 92→13 px, `flat` 0.00% |
| `0x24` | 3 | 4 | Two storeys and the shaft between them; no spikes at the chasm's edge any more (2026-12-27). Left: columns at 512 to 560,528 to 608 have feet a step before the shaft (as cards they tore the torch between them) |
| `0x25` | 3 | 4 | All banks from faces, also behind the huts; all 6 palms converted from `kRoughPost` to detached glued BG1 `faces` (`takes: true`, `casts: 'bars'`) casting ray-traced frond shadows with intact BG2 behind them and zero hut foliage shift (2026-12-27, worst jump `69→53 px`, tall `90→87`, `flat` `0.17%`, 0 tears, `5.3 ms/f`). Left: minor bush tuft at `610,690` |
| `0x26` | 3 | 4 | The brown box behind the lower gourd is gone, in every room with a gourd on BG2 (2026-12-28). A leaf tip lies over the western gourd, as in the flat picture |
| `0x27` | 3 | 4 | The great skull is a body, the ground below its tusks level, no black squares beside it (2026-12-27). Left: dark bar 416,545 to 600 is the pit's eastern wall, painted black |
| `0x28` | 2 | 4 | Built anew 2026-12-31 ([polish.md](polish.md)): the mark is of the old room |
| `0x29` | 2 | 4 | The pale disc in the chasm is gone (2026-12-28). Left: ledge 112 to 192,144 to 216 dim and ragged |
| `0x2A` | 2 | 4 | Built anew 2026-12-31 ([polish.md](polish.md)): the mark is of the old room |
| `0x2B` | 2 | 4 | NW autumn wood `0..96,16..224` now `kRoughTree` and `ground-west` widened to `x=0` under `pillar-slab-32-277` (no black plank, 2026-12-27): jumps 1487→888 (−40%), tall 91→22 (−76%), `flat` 0.00%. Left: P6 `1102,382` glare under `LAMPS=on`, border crowns `0`/`1104`, black strip `830,0..200` |
| `0x2C` | 4 | – | Rubble beside the floor plate repeated three times in a row, 200 to 260,260; small black shreds at the great columns' feet |
| `0x2D` | 2 | 4 | Looked at again, no fault worth work (2026-12-28). Three storeys and two shafts, so who falls from the galleries falls (2026-12-27). Striped brown patches below the rims further north, 384 to 416,1184 to 1210 and 830 to 870,1184; the walls between the halls are streaked; small black squares beside the heads at 160, 336 and 912 |
| `0x2E` | 3 | 4 | Western side wall 48 to 64,0 to 100 smeared upright |
| `0x2F` | 2 | 4 | Rows of the wood end in leaves, no straight lines any more, above or below. Left: a scrap of leaves at 816,590; rocks in the north 590 to 690,0 to 100 stretched |
| `0x30` | 3 | 4 | Crates, barrels and jars stand before one straight wall, no spikes (2026-12-28). Left: pier of rock 272 to 336,140 to 240 striped |
| `0x31` | 3 | 4 | Houses are cuboids with ledges that run round the corner, awnings hang free, the pavement has a curb; both ends, the middle and the cinema looked at |
| `0x32` | 3 | 4 | The same houses; the lot beside the cinema is a scene behind a real fence; six places looked at. Hard step where the lamps' light ends on both pillars |
| `0x33` | 4 | – | Leaves in the south-western corner pulled into slanting streaks, 15 to 90,150 to 230 |
| `0x34` | 3 | 4 | No line: Boy at 134,286 seen down to the waist now, cured in the code (2D: to the knees); one place looked at |
| `0x35` | 3 | 4 | Hide on its frame leans to one side, 505 and 880,140; walls elsewhere still in two halves 12 px apart, no slit seen |
| `0x36` | 3 | 4 | Purple flower 232,344 with a few upright stripes; mirrored rows of small leaf tips past the western border, x below 0,150 to 230 (code: border) |
| `0x37` | 3 | 4 | Hard square edges of light on the leaves, 540,1850 (code: light on leaves far below); column 703,1420 to 1500 upright now |
| `0x38` | 3 | 4 | Looked at again, no fault worth work (2026-12-28). Upper slopes of bushes drawn out into stripes, 330 to 390,900 to 940; dark leaves hide more than in 2D. Seen in an empty copy, 3 places |
| `0x39` | 3 | 4 | Sky shaft above tower closed (`kRoughHeaven`), tower W/E/back/stepped crown modelled, `castle-a/b/c` lifted with sides (2026-12-27): jumps 1917→1240, tall 198→122, worst 96→56 px, `flat` 0.00%. In the scene before the rocket the tower stands before the sky |
| `0x3A` | 3 | 4 | The western doorway has a jamb, a lintel and a floor |
| `0x3B` | 2 | 4 | No orange spikes any more: shore and crust had been taken for painted animals and stood up as cards. Seen from twelve places. Left: a thin line of lava beside the plateau at 930,900 (its side ends a step early) |
| `0x3C` | 2 | 4 | Walls beside the lava channel lie back as slopes and step where the front begins, 1632 to 1664,500 to 600 and 1712,500 to 600; tops of the walls end in steps against the black. Seen in an empty copy of the room (the scene holds the camera), 11 places |
| `0x3D` | 3 | 4 | All pipes are round troughs, joined everywhere; closed ones dive below eight crossings (2026-12-28). Left: rock between 528 and 744, 276 and 722 is crumpled |
| `0x3E` | 3 | 4 | The ground under falling water has one colour, no torn scraps (2026-12-28). Left: a foe at 1295,150 cut by the side of the wall. Its pipes lie in the floor as round troughs (2026-12-28) |
| `0x3F` | 4 | – | Lava glares, girl and pipes burnt orange by it; little black hooks hang over the shore at 45,145 |
| `0x40` | 2 | 4 | Leaves behind the middle peaks end in a straight upper edge, 224 to 288,112 (seen from the south); water veils the feet of the rocks; rings at 123,374 and 274,339 (code) |
| `0x41` | 3 | 4 | Looked at again, no fault worth work (2026-12-28). No line possible, not looked at anew: the dark leaves hang at one height for the whole room (kCanopy) and hide by parallax what 2D shows, pod's lid 488,163, gourd 492,519; stepped light streak 680,450 to 520 |
| `0x42` | 3 | 4 | `Empty2()` in `M3dHallBehind()` skips empty BG2 void (`0xa800`), eliminating all 1,096 pitch-black floor cutout pixels behind heaters (2026-12-27, `flat` 0.00%); minor 4 px NE pipe elbows remain |
| `0x43` | 3 | 4 | No line: pipe at 730,130 cured in the code, seen; dark bent bands in the paint of both side walls, 16 and 768,130 to 280 (code: side paint) |
| `0x44` | 3 | 4 | Loose rim west of the way out, 480 to 544,224 to 232; other halls seen at 230,446 only |
| `0x45` | 3 | 4 | A faint upright edge in the light at 160,300 to 440, seen from 104,404 |
| `0x46` | 2 | 4 | The podium floats, with stairs of its own; the machine over it is one straight front, asleep, awake and in the flashback; the door's frame stays where it is when it opens (2026-12-27). Left: small marks beside the consoles in the skeleton. The bushes end in a straight cut at 352,700 to 816 and have combed right edges; lift hall and corridor in the north not looked at |
| `0x47` | 4 | – | Pitch-black cut-outs and one blue-lit box in the southern consoles, 614,559 and 772,571; hardly seen in the dark |
| `0x48` | 3 | 4 | The plates at 0 and 1760,384 (the program takes 24 blocks a room); thin dashed white lines beside some legs, 620,380 and 1130,1060; the same in the shape: the outline of a leg must not hold the plate of the leg behind it |
| `0x49` | 3 | 4 | Black wedge east of the first machine, 336 to 345,350 to 390; two black slots between pipes at 730,460 |
| `0x4A` | 2 | 4 | A thin black seam where the room is mirrored past its border, x 0 and x 320; walls lie level there, no depth |
| `0x4B` | 2 | 4 | The lake's shore is level: some 200 low walls stood along it. The slot beside the block is closed; shade as painted (2026-12-28). Left: seen from the way one side is still flat |
| `0x4C` | 2 | 4 | **The owner (2026-12-28): the walls below the water have holes, the snake statues do not hide the whole Boy.** Repaired the same day: the side walls are pieces down to below the surface, the statues round bodies on their plinths before him, steps go down to the water. The walls' paint is stretched three times, as it is drawn that narrow. Buttresses, gate and jets are models |
| `0x4D` | 3 | 4 | **The owner (2026-12-28): the throne needs a model, and outdoors behind it is a balcony, which should have depth.** Repaired the same day: throne of seat, arms and back; three arches as thick as the wall, behind each a balcony with a railing, and the town lies below it in daylight. Both scenes looked at: nobody is cut by the throne |
| `0x4E` | 2 | 4 | All slanting wall ends are models, looked at from six places; its four carts are whole (2026-12-28) |
| `0x4F` | 2 | 4 | The eastern ledge is whole: its height is now what its cliff is drawn tall, its rim and the ridge beside it no longer lie in steps (2026-12-28, jumps 1111→880). Terrace 96 above the beach. Ravine near-rim straight black bar and pale grey band (`200..448,140`) fixed by tightening `M3dRavine()` to stop 1 pure-black node north of the scalloped rim and removing obsolete `kRoughBlock` lines (2026-12-27, `flat` 0.00%, 0 tears, `3.4 ms/f`). Left: flat blue flowers (Bug 6), shoreline rings (Bug 64) |
| `0x51` | 3 | 4 | A hall now: upright walls of one height, no planks, no slashes, no scratch (2026-12-28). Left: a thin dark line in both northern corners |
| `0x52` | 3 | 4 | The mountain round the pot is one piece from faces, back wall, flanks and teeth; no hovering blocks, no slabs in the sky. One view only, the scene holds the camera |
| `0x54` | 3 | 4 | The six pipes beside the stairs come down the wall, bend and lie on the ground in one piece; the tube's foot is whole |
| `0x55` | 3 | 4 | (shape) every rail reaches the next wall top, so no span lies slanting. Not looked at again: the lamps' gold on the canal |
| `0x56` | 3 | 4 | (shape) rails as in `0x55`; the one at 1408,250 no longer lifts the corner of the bronze plate |
| `0x57` | 4 | – | Torch beside the free-standing gate hangs loose in the air, 1080,714; short gap in the rail at the gate's roof, 990,430 |
| `0x58` | 2 | 4 | Idol+chains hang before `upper-north` even near north wall (`Hang()` fixed 2026-12-26), way out is whole with its four torches, and upper exit-torch black holes are gone (`Paint()` keeps intact `bg2_ground`, `flat` 0.00%) |
| `0x59` | 2 | 4 | All cliffs, rims, sides and the arch from faces, three levels; both 24 px `alone` pillars lowered `96→72` (`PATH+24`) to eliminate backward overhang over their shadow (2026-12-27, `flat` 0.02%). SW hole, floating plank, W wrap & cyan glare gone on HEAD; Bug 153 verified as `y=2` PPU clip + `row >= feet`. Left: Dog sliver at `86,574`/`126,1230` (Bug 4), 2 tiny red W-border streaks in `bones` |
| `0x5A` | 3 | 4 | All rocks from faces, three levels, read off the paint; the river goes on behind the ledge and its bed is sand. Seen from all sides of the ledge. Left: the front rock's northern rim is broken into two or three pieces, 0 to 45,190 to 205 |
| `0x5B` | 3 | 4 | All cliffs from faces: plateau, ledge and the path that climbs to it from both ends. The leaves lie on the plateau where it is high. The "burnt patches" are the game's own dapples. Left: a small dark step beside the ferns on the ledge |
| `0x5C` | 3 | 4 | Looked at again beside 2D: the earth path is soft, no squares |
| `0x5D` | 2 | 4 | The whole court is a model: walls, battlements, both ways out, the stone beasts, and both 8 px northern planters with centered trees and stray BG1 tile `4d42` removed (2026-12-26, `flat` 0.00%) |
| `0x5E` | 2 | 4 | The great stairs climb, with whole banisters, and there is masonry below the balcony; the black on both sides has one height (2026-12-28) |
| `0x5F` | 3 | 4 | Looked at again beside 2D: no steps of light on the black |
| `0x60` | 3 | 4 | (code) candlesticks stand on the floor and light the wall without an edge; the slit behind the barrels is closed |
| `0x62` | 3 | 4 | Wagons, stage and pennants are models, looked at from all sides; who comes out of a wagon stands in its door (2026-12-27) |
| `0x63` | 3 | 4 | The side walls end at the room's corner, no spears; the scene from the seats shows the whole stage (2026-12-27) |
| `0x64` | 2 | 4 | No pole beside the wall, the pot stands by itself, no plates of shade (2026-12-28). Left: its painted shadow stays as a dark blot on its western side |
| `0x65` | 3 | 4 | Looked at again beside 2D: the water is even; a little paler than in 2D |
| `0x66` | 3 | 4 | Looked at again beside 2D: southern slope and leaves whole; a few leaves streaked at 480,360 |
| `0x67` | 2 | 4 | All cliffs from faces, three levels, the bug as before. The mud is one level, and thickets, weeds, bones and stones stand on it whole; they hung in shreds or lay in square pits (2026-12-26). Seen from 20 places, all of the room: the state is an empty one now, the old one stopped the game after a teleport. Bones and weeds on the rock lay on squares of other paint; gone. Left: thin grey slivers in the cliffs' inner corners near 110,245, a dark wedge at the cliff near 240,340 |
| `0x68` | 2 | 4 | The whole ship is a model; looked at from the deck, the beach, both cliffs, the yard and the crow's nest. The lift's chain is bent when one stands inside the western cliff |
| `0x69` | 3 | 4 | The stepped temple from faces, its levels as tall as its cliffs are painted; the moss beside it as before. No post any more at 620,690: the path goes down where its bank does. Seen from 20 places; `flat` 0.00 to 0.19 % in five. The mouths of its tunnels are level with the floor before them (2026-12-27). Left: a small dark spike in the moss near 215,600 |
| `0x6B` | 2 | 4 | The brown square under the western crown is gone (2026-12-28) |
| `0x6C` | 4 | – | A square of paler grass stands up at 200 to 215,195 to 210 |
| `0x6D` | 2 | 4 | Boss whole from three places; its shell is one trunk, no water between the parts |
| `0x6E` | 3 | 4 | As `0x0D` |
| `0x6F` | 3 | 4 | Torches hang at the walls with their flames, candlesticks stand. Left: the curtain in the north-west corner hangs in strips, 40,120. Three stained windows cast their colours on the steps and the floor (2026-12-26) |
| `0x70` | 3 | 4 | Looked at again beside 2D: tower and battlement whole |
| `0x71` | 2 | 4 | Crate, shelf and table stand by themselves, the walls beside both stairs have the stairs' foot (2026-12-28). Left: in the southern chambers the edge round a flight of stairs still stands up as a wall |
| `0x72` | 2 | 4 | The floor goes on behind the pillars and under their heads, the slits before their crowns are closed, walls go on over side doors (2026-12-28). Tops of the corridor pillars stand at their height, no scraps of carpet under the torches. The tall windows throw their panes' colours on the carpet (2026-12-26) |
| `0x73` | 3 | 4 | Nothing changed: the bars, the torn pipe and the glow are the steam over the gratings, as in 2D. Left: the sides of the recesses beside the gratings are black |
| `0x74` | 2 | 4 | Behind the great pillars path and rock go on, no black shape on the ground (2026-12-28). All 3 giant south fluted pillars restored as curved 3D fluted columns (`74/shape.json`, `partly: true`), Bug 107 skull-pipe jets arced with `clean under: true`, and upper stair rail notch/trench closed (2026-12-27, `flat` 0.00%); P7–9 void stops & `Jet UL` remain |
| `0x75` | 3 | 4 | Its three slits lie in niches and throw a slim streak on each landing, where it was painted (2026-12-26). Looked at again beside 2D: the round ends and the halos of the pipes are in the game's own drawing |
| `0x76` | 3 | 4 | All trees are whole, also the three before the castle; no squares of hedge under them. A tip of leaves hangs by itself at 330,330 when seen from the north |
| `0x77` | 3 | 4 | Looked at again in an empty copy: the curtains hang whole |
| `0x78` | 2 | 4 | 4 brown curtains hung plumb (`kRoughCard v=1`), `gallery`/`north` extended `0..496`, 6 south-void flame cells placed on `lower-front` (2026-12-27): jumps 3449→1241 (−64%), tall 148→97, worst 171→97 px, `flat` 0.00%; west-wall leak cured by `CarrierBlocked()` |
| `0x79` | 2 | 4 | Looked at again, no fault worth work (2026-12-28). Looked at again: slime is slime, paler than in 2D and without its scales; the room is 75 % as bright; the Boy stands in it to the waist. Pipes as in `0x12` |
| `0x7A` | 2 | 4 | The rock in the east is level with the paths, as the top of a cliff that falls into the dark; the cliff between the paths stands on its own foot, the slime falls over it in one piece, the peaks no longer stand on their heads past the border (2026-12-28, jumps 245→50). Looked at again: fall and slab right. Slime paler than in 2D. The pipes are round, their slime runs over the edge (2026-12-28) |
| `0x7B` | 2 | 4 | Crate at 48 to 72,325 split along its edge; ivy in the east lies flat, 1560,500 |
| `0x7C` | 2 | 4 | NE hole (`1610,146`), N gate fans (`318,190`), E 132 px cliff (`1614,830`), and all 9 floating S roof tips (`y=928..960`) fixed via `mk7c.mjs`, `rough.inc`, and `M3dFacesTall()` guard (2026-12-27): jumps 20357→14169 (−30%), tall 1117→567 (−49%), worst 200→119 px, `flat` 0.00%. Left: stair rail feet `1530,600` & `490,430`, dormers |
| `0x7D` | 2 | 4 | Ten houses line by line (`Block`, `Card`): walls whole behind crates, beds and candlesticks, tables and desks stand, one walks through the five arches between the houses. Left: what stands before a southern wall is cut off at its foot, as it is drawn (620,176). Each window's light has its grid and falls where the game had painted it, level along a wall, and through the two balcony doors too (2026-12-26) |
| `0x7E` | 2 | 4 | The three laser gates are light that hangs in the way, the machines beside them stand on the floor, its three halls have their own height (2026-12-28). Left: a black outline, one dot wide, on the floor before a block. Indoor south-facing relief/AO crush fixed (`Form()` in `src/soe_maps3d_light.c`, 2026-12-27, `flat` 0.00%): all 3 acid machines gleam metallic grey-blue; exhaust pipe `335,160` & narrow plates `1216/1376,350` still `needs-model` |
