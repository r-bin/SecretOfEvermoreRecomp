# The polish round: every room to a 10

Begun on 2026-12-30 at the owner's word: *polish the game to 10/10.* This page is the state of that round. **Stopped somewhere? Go on at *Next* below.** The rules: [owner-rules.md](owner-rules.md), *The finished
room*. How agents share the work: [reviewing.md](reviewing.md), *Many rooms at once*.

**Goal.** In play and in cutscenes the game looks and feels as in 2D, with light, depth and a slight parallax. Only walkable ground is flat. Walls stand where the collision begins, all of one height, black up to the
ceiling outside. Every tile is tagged as what it is; decoration and widgets can be hidden without a trace. Tilted, a room still makes sense.

**Order.** What all rooms share, then act 0 to act 4 in the order of the room tour (`src/soe_room_tour.c`). The two openings are looked at after every act.

## Shared work

| | What | State |
|---|---|---|
| S1 | Tags from the words in [tiles/](tiles/README.md) and not from a guess: a wall's foot and stairs were told as decoration | **done** 2026-12-30 ([bones.md](../renderer/bones.md), *The parts of a room*); the shape of all rooms is unchanged. Wrong words show as `part` |
| S2 | New measures `part` and `border` in `review.mts` | **done** 2026-12-30 (`review/tiles.mts`, `review/border.mts`) |
| S3 | Decoration and widgets hidden: plain ground in its own paint, measured | **done** 2026-12-30 (rule `bare`: a grey plug is told). Left: the bed below flowers in a thicket is drawn out ([bug 6](bugs.md)) |
| S4 | Rock faces and waterfalls that lie flat in 25 rooms ([bug 171](bugs.md)), painted wall sides on top of walls (172) | **the general part done** 2026-12-30: outdoors, rock rises as high as it is drawn (`0x2F`, `0x04`), rock that fades to black falls (`0x4F`, `0x05`; new rule `ravine`). Left: rooms whose own lines hold the rock flat (`0x07` `0x13` `0x19` `0x1F` `0x40` `0x65` `0x76` `0x6B`): each needs its fixer |
| S5 | The flat pictures `0x50` `0x53` `0x61` `0x6A` in 3D | **done** 2026-12-30: faces by hand, `flat` 0.00 % in all four; small things left in the tables |
| S6 | The [library](library/README.md) of widgets and decoration | **first list done** 2026-12-30: 203 widgets, 103 kinds of decoration, each looked at in its room. What the rounds find comes on top |

## The owner's eyes

Handed to the owner on 2026-12-30; an answer goes into [owner-rules.md](owner-rules.md) and is struck off here.

| | Where | Question | What waits for it |
|---|---|---|---|
| O1 | `0x38`, `0x33` | How high is a thicket? | **Answered 2026-12-30:** it pops out clearly, brown roots are its raised edge, big leaves like sprites ([owner-rules.md](owner-rules.md)). **Repaired the same day** ([props.md](../renderer/props.md)): **second look 2026-12-30: way better.** The tiny pale flowers are decoration now that bends in the wind and lies flat when trodden on: waits for the owner |
| O2 | `0x17` | Is this a 10? | **Answered 2026-12-30:** 8 to 9; four things to the 10 (owner-rules). **Repaired 2026-12-30; second look the same day: the mesh is a 10.** Struck off |
| O3 | `0x3E`, `0x3D` | Pipes and their crossings | **Answered 2026-12-30:** crossings look awful: straight through instead of below; whole pipes hollow; the double pipe looks weird. **Repaired the same day** ([pipes.md](../renderer/pipes.md)): **second look the same day:** one object looks weird (a whole pipe between railings with square holes), ripples lie on top while one walks through a tunnel, the mirror image in a whole pipe is odd towards the south |
| O4 | `0x0A` `0x1D` `0x1E` `0x4C` `0x06` `0x0B` `0x1B` `0x4D` | Are the faults named on 2026-12-28 gone? | Too vague for the owner: asked again with pictures and one question each. **`0x0A` answered 2026-12-30:** no: stalls open like holes, poles broken, a scrap floats beside a wagon, cages and southern roofs flat, a door broken ([owner-rules.md](owner-rules.md)). Repaired; **second look the same day: perfect**, but the southern houses cannot be seen. **`0x1E`, `0x1D`, `0x4D` answered 2026-12-30:** points in owner-rules; all three repaired the same day. **`0x1E` second look: very good;** left: unseen old tiles hide the Boy under the torch and in the passage, the southern wall, light. `0x1D` and `0x4D` wait for a second look. `0x1B`: the game froze there; repaired the same day, it was the script evaluator and not the 3D maps ([bugs-and-todos.md](../bugs-and-todos.md) §2): **looked at 2026-12-30:** many false shadows, probably because the room goes round. `0x4C` `0x0B` `0x06` wait for an answer |
| O5 | `0x33`, `0x25` | Widgets hidden: does the hut go too? | **Answered 2026-12-30:** yes, all of it, with its doorway’s dark and its shadow; what stays today belongs to the hut. **Repaired the same day** ([bones.md](../renderer/bones.md)), waits for the owner |
| O6 | `0x3F` | A southern wall as high as the northern would hide a strip of lava that 2D shows. The wall, or the lava? | **Answered 2026-12-30:** the wall; walls have their authentic size always. And the floor of pipes in `0x3F` should show its rounds a little. Repair open |

## Played by the owner (acts 1 and 2, 2026-12-31)

The owner played act 1 (P1 to P15) and went on into the swamp, the volcano and Nobilia (P16 to P30) in 3D; P31 to P36 are the answers to our questions the same afternoon. Pictures: `out/renderer/polish/own1231b/` and `own1231c/`. Each point is struck off when it is repaired and somebody has looked at it.

| | Where | What they said | State |
|---|---|---|---|
| P1 | `0x02` | the dove stays on the wall's column | **repaired** 12-31: the doves sit at the column's height (a `kRoughPlane` line), not on the ground behind it |
| P2 | `0x03` | at the end one sees the dog in the background | **repaired** 12-31: the script parks the Dog in the map's corner 1,1, and the wide picture ends there on the glass roof; whoever waits in that corner is not shown (`Nowhere`) |
| P3 | `0x46` | the enemies in the room with the bazooka look poor | open |
| P4 | everywhere | an enemy that bursts leaves a ring of smoke behind; it should not | **repaired** 12-31: *Whole sprites* showed dead enemies as inactive ones; seen in the raptors' fight (`0x5C`), before and after |
| P5 | `0x25` | too hidden now, a thicket stands before the entrance | **repaired** 12-31 from the village's side (`0x25`, 24,376): the leaves hang 26 above the way and rise, the earth goes on to the map's edge, a bright scrap is gone |
| P6 | `0x25` | way better; a weird bulge, and what stands behind the hut looks weird | **repaired** 12-31: a height had leaked into the ground, and each bank was some sixty faces with a foot each; now one sheet behind the huts 344,240, 192,352 and 880,540 and round the western hollow |
| P7 | `0x59` `0x5B` | the whirls in the sand have issues (one is cut in half) | **repaired** 12-31: an open pit is a shallow funnel in every state of its object, nothing cuts it in half; `0x5B` has no whirls |
| P8 | `0x67` | the insect's legs have holes at the bottom | **repaired** 12-31: the six legs are hollow bodies, closed down to the mud, their feet on the rock |
| P9 | `0x16` | the slide should be 3D and is broken | **repaired** 12-31: both backbones are one round body each, the back 14 above the flanks. The spine was missing because a piece of BG1 at exactly the height of the floor below it loses to that floor |
| P10 | `0x16` `0x17` | the snake of bones lies beneath the floor | **repaired** 12-31: the roots of the six snakes have the deck's level (160), not the pit's. There are none in `0x17` |
| P11 | `0x67` | the Boy clips through the insect's legs | **repaired** 12-31: one walks at 48 inside the leg, behind its hide. Open: at 1250,480 a tuft of his hair shows above the leg, where 2D hides him |
| P12 | `0x18` | the boss clips | **repaired** 12-31: a rough `Face` line lay on the boss, and the program never reads such faces again, so its upper half kept its first picture. Open: its striking arms stand about 8 dots too far out |
| P13 | `0x18` | faults in the cocoon's tiles. Eyes and mouth of the insect are windows: no complex mesh, but the teeth point a little out of the insect and towards each other | **repaired** 12-31: eyes and mouth are openings to the white day, the teeth lean out by up to 6 and towards each other, the cocoon is one round body |
| P14 | `0x52` | looks worse than in 2D | **repaired** 12-31: the camera stands where 2D has it (`FindPlain`: a whole-room `Heaven` line lets no row more of the south in), sky beside the second mountain |
| P15 | `0x69` | the plates in the floor look bad and bend the mesh behind them | **repaired** 12-31: the bank of roots behind the plate 480,480 was guessed from the cells before it and rose in lumps; it is described now and the same in every state |
| P16 | `0x65` `0x66` `0x01` | the large flowers in the swamp pop out like sprites | **repaired** 12-31 in `0x65`, where all 40 are: each stands upright in the water like a sprite. `0x66` and `0x01` have none |
| P17 | `0x65` | the mesh beneath the bridges is broken (`own1231c/swamp-bridge.png`: the ring at 736,740 with things hidden) | repaired 2026-12-31 as the owner said, first without the things: the water took its bed from the commonest floor, bark with the stumps and bright grass without them, and is mud now in every swamp; a hidden post no longer keeps its dots from the ground laid below it (dark squares); the grass below a gourd is a piece of its own (a square of it hung beside the high path at 1088,880). He has not judged it yet |
| P18 | `0x65` | the tree stump stands in the middle of its platform; the platform was built round the stump | **repaired** 12-31: all five trunks came through their ring 7 to 9 rows too far north, and the strip between showed the planks' black edge; now their front meets the planks where that is drawn |
| P19 | `0x01` | the swamp's boss is full of tile faults; what he spits glows, and so do the lantern enemies, they are a kind of fire | **repaired** 12-31: his body is drawn from all its parts, front one first, as the game does; what he spits and the lantern enemies are flames and light the ground |
| P20 | everywhere | in widescreen an enemy made of several parts ends at the edge of the old picture | **repaired** 12-31: every part of such a body is read (`SoeSpritePartsOf`), in the 3D maps and in the flat wide picture; seen on the swamp's boss |
| P21 | swamp | the camera of the scenes with the swamp's hermit is bad | open |
| P22 | everywhere | the item with the wings: the picture's fade is broken | open |
| P23 | `0x3C` | the hidden way inside the volcano cannot be seen; the hidden room is on the same level as its entrance | **repaired** 12-31, a crack in the rock at both ends; cave, mud cone, hidden way and channel lie on one level (94 below the hall; before 0, 47 and 94). **Decided by the owner (12-31):** a very subtle crack in the wall, at both ends of the way, as at the hidden passage of `0x1E`: found by who looks, not a door |
| P24 | `0x3C` `0x3B` | he clips where a way crosses another, perhaps at every crossing | **in part** 12-31: six tunnel mouths of `0x3B` show him as 2D does. Left: his shoes a little early at 656,1036, the northern end of 544. `0x3C`: he sinks behind the floor's edge at 1680,700, as in 2D |
| P25 | `0x3B` | weird mesh in front of the gourds | **repaired** 12-31, look at 540,945 |
| P26 | `0x3B` | the orange wall stands at 90 degrees | **in part** 12-31: the wall of the picture stands upright (960,478). The wide north-western way (385..463,382..487) and the two north-eastern ones still lean |
| P27 | `0x3B` | bad mesh at the western side, beside the gourd | **repaired** 12-31, look at 500,330; the sides beside the lava keep a purple tinge |
| P28 | volcano | the camera of the scenes with the volcano's boss is bad | open |
| P29 | `0x0B` | the palace is wrong: two fronts, one behind the other, where there is an upper storey | **repaired** 12-31: one house; the lower storey is closed on all sides, the upper one rises out of it, 64 further back. Walked against both sides with real walls: the Boy stays whole |
| P30 | `0x1B` | the triangles that support the wall are slim: no deeper than their one stone | **repaired** 12-31: it was the gate of the town in the desert, `0x1B`: the supports were wedges whose back came down 50 behind the front, now slabs one stone deep with a stone top. The other rooms' supports are slabs already |
| P31 | `0x3C` | a gap between the collision and the southern wall: the Boy sinks behind the jagged rim, the wall must begin where the way ends (`own1231c/3c-south-gap.png`, skeleton view, rim 49 high) | **repaired** 12-31: measured, the wall already stood on the collision line, but 48 high, and so hid the last 44 rows one can walk on (2D does too). Its edge is 18 high now and stands on that line; he is seen to the knees. Same way of building in `3B 3E`, not changed there |
| P32 | `0x35` | weird mesh in the upper left corner of the first cave (`own1231c/35-corner.png`, skeleton view) | repaired 2026-12-31: a strip of the upper lid, 2 dots wide, went on 96 rows too far and hung over the lower one as a slit; the grey teeth were the skeleton view's own fault (a lid drawn over a floor was shown as floor); he has not judged it yet |
| P33 | `0x58` | the boss's hall has **diagonal walls** between the ones at 90 degrees; the southern wall looks bad: flat grey squares, black holes between the stones (`own1231c/58-walls.png`) | repaired 2026-12-31: fronts upright, the walls between them slant as drawn, the southern wall is one plane (`leans` in `maze.mts`); he has not judged it yet |
| P34 | `0x37` | three towers, joined by slanting bridges, as the world map shows it from outside. "About 10 % there". Then: a plain blue sky box, the middle tower with the lift as the measure, straight, built from the bottom up, platforms connected | repaired 12-31: straight towers, upright ladders, four slanting bridges, one blue sky; he has not judged it yet |
| P35 | `0x0B` | the upper storey stands flush with the lower one: the ground floor copied once more on top of itself. The setback of 64 is wrong | **repaired** 12-31: one front from the paving to the roof, no terrace. Not judged again |
| P36 | `0x0B` `0x4C` | the supports beside the steps are weird: a slanting row of posts, a thin leaning strip, side walls in dark bark (`own1231c/0b-support.png`) | **repaired** 12-31: every support of Nobilia (ten rooms: `08 0A 0B 1B 3A 4C 4E 62 7B 7C`) is one upright triangle, one stone thick. The tiles carry the mesh (`docs/3d/tiles/nobilia/wall-support.json`), one tool builds it (`tools/renderer/rooms/supports.mts`). Not on it: a shorter one in `70` and single tiles of it inside other things in `5D` `37` |
| P37 | `0x35`, and every map with the tag `several` | "Don't connect the caves on the same map, use the collision to judge if they are connected" | repaired 2026-12-31: the steps of black wall from cave to cave are gone, each cave has a rim of its own. The other 21 maps were asked for their separate places and 15 of them looked at in the skeleton view: none has such a wall (not looked at: `0x0F` and `0x6F`, one place each by collision, and `0x22` `0x4B` `0x63` `0x6E`); he has not judged it yet |
| P38 | `0x0C` | tiles on top of the wall that do not belong there, the bowl on the counter is broken, vases float and throw no shadow, the beds should be bodies | repaired 2026-12-31: upright walls with the drawn rim and black beyond it, the counter is a box with the plate whole on it, six vases and four beds are bodies, an oval of shadow under each vase; judged on its own: **not yet**, the rim beside the way out is broken, the beds seem to hover, the vases touch only the edge of their shadows; second repair open |
| P39 | `0x08` | the townspeople painted into the ground should stand up like sprites; some are cut | repaired 2026-12-31: all 39 stand as whole cards with a shadow (`people.mts` finds them by their dots and paints each from a whole one); judged on its own: it works in play. The cards lean a little outwards near the picture's sides. With widgets hidden their shadows stayed: repaired after that |
| P40 | `0x1E` | the southern bench hugs the wall and does not point into the room; torches on the side walls at one height; a bench along the hidden chamber's southern wall too | repaired 2026-12-31: an L along both walls of the corner, all torches 20 to 52 above the floor. The chamber's bench is there, but the wall before it hides it from every place he can stand; judged on its own: it works; short dark dashes lie on the chamber's floor along its western wall near 467,140 |
| P41 | `0x1D` | the scene before the fight began in 2D and leapt into 3D | repaired 2026-12-31 in C: in depth from the first frame, before the painted town ([world.md](../renderer/world.md), *A painted view behind the room*). Left: black at both sides of the opening, as in 2D's wide picture; he has not judged it yet |
| P42 | `0x1C` | the columns with ram heads look bad: a cylinder with a cuboid base and top, and a flat face | repaired 2026-12-31: one builder (`column.mts`) for the ten columns, the ten feet on the balcony and the two in the basins: closed cylinder, cuboid plinth and slab, one flat face; judged on its own: the columns are right; duckweed covers the eastern basin's column and a plinth cuts the Dog's legs at 540,128, second repair open. The same column is still flat paint in `08` `0B` `37` |
| P43 | `0x1B` | the skeletons' ship leaves the Boy's footprints in the sand: it should leave a boat's track, and be a body itself | open |
| P44 | `0x4F` | the rock should be a body and look like the other rocks; the cleft beside the small ledge is torn | repaired 2026-12-31: both blunt rocks are closed bodies, the cleft has straight edges and upright walls; not judged yet |
| P45 | `0x07` | the lift's rope straight and a body; the lift a body, so its shadow is right | rope repaired 2026-12-31 (straight, round, with a shadow); the lift is a sprite and needs a body in C: open |
| P46 | `0x07` | the broken bridge should be a body | repaired 2026-12-31: slab, arches, round pillars and balusters; false shadows on the river stay until the light knows heights below 0; not judged yet |
| P47 | `0x05` | the hidden bridges glow and are transparent: bridges of magic | repaired 2026-12-31: `magic` faces (`docs/renderer/faces.md`): they shine by themselves, a shimmer runs over them, the rock shows through and takes their light; not judged yet |
| P48 | `0x2B` | the temple is a far larger cuboid that goes back all the way | repaired 2026-12-31: one closed cuboid to the northern edge; not judged yet |
| P49 | `0x2B` | the columns should be bodies | repaired 2026-12-31: round shafts, cuboid feet and plates; not judged yet |
| P50 | `0x2B` | the trees round the temple do not look good | repaired 2026-12-31: 17 whole trees with trunk and shadow; not judged yet |
| P51 | `0x2B` | the entrance has broken tiles | repaired 2026-12-31: one opening with lintel, jambs and a level floor; not judged yet |
| P52 | `0x23` `0x24` `0x28` `0x29` `0x2A` `0x2C` `0x2D` | a column ends with the brown carving, it is its top; the black block above is made up | open |
| P53 | the temple ruins | the pads lie flat on the ground, a little raised | open |
| P54 | everywhere | the game crashed at the spell that shows hidden bridges | repaired 2026-12-31: a fade of colours lost its place when a time slice ended inside it, and our C stopped the program (`docs/bugs-and-todos.md` §2) |
| P55 | the temple ruins | strange coloured strips under a hidden bridge, and its stones are dull (his pictures of the evening: `own1231f/1`) | open |
| P56 | the temple ruins | a loose tile floats at a round foot (`2`) | open |
| P57 | the temple ruins | the statue is cut where a wall stood before it: the part behind the wall can be inferred (`3`) | open |
| P58 | the temple ruins | a gap between the column and the end of the wall; there should be none (`4`) | open |
| P59 | the temple ruins | the same gap at another wall (`5`) | open |
| P60 | the temple ruins | the wall does not stand where the collision says (`6`) | open |
| P61 | the temple ruins | the parts of the barrier are not joined and should be (`7`) | open |
| P62 | the temple ruins | torches are there twice, the second ones float (`8`) | open |
| P63 | the temple ruins | walls are taken for floor: it looks like a hole in the ground (`9`) | open |
| P64 | the temple ruins | the bridge is flat and spans a ravine: one sees the temple's lower floor, and both its ends are equally high (`10`) | open |
| P65 | the temple ruins | the gate is there twice (`11`) | open |
| P66 | the temple ruins | columns seem to float (`12`) | open |
| P67 | `0x55` `0x56` `0x57` | the walls are trapezoids, wider at the bottom than at the top, straight, one shape everywhere; the maze out of one program; statues clip into the wall; walls and maps do not join (`own1231g/1`) | open |
| P68 | `0x58` | the jewel boss has a few wrong tiles and clips in and out (`own1231g/2`) | open |

## Rooms

*Before* is the tool's count on 2026-12-30: faults A / B, broken rules of the biome. *Reviewed*, *repaired*, *works*: by an agent that did not repair it. A room **works** only when a fresh
reviewer says so. *No, 3 / 4*: does not work, shape 3 and picture 4 of 5.

### Act 0: Podunk

| Room | What it is | Before | Reviewed | Repaired | Works | What is left |
|---|---|---|---|---|---|---|
| `0x15` | The makers’ test map | 0 / 0 | – | – | – | |
| `0x61` | A still picture | – | – | 12-30, 4 / 5 by its builder | – | lab and towers told by other words than in the station |
| `0x31` | The street of the first scene | 4 / 5; square carried apart | no, 3 / 3 | 12-30 | – | bushes at the lower edge sink out of the picture (C: a crown's height per room); behind a hidden awning the wall is a hole (C) |
| `0x02` | The mansion’s front, years before | 14 / 12; square carried stands | no, 2 / 2 | 12-30 | – | bushes at the lower edge |
| `0x32` | The same street years later | 1 / 4; square stands | no, 3 / 4 | 12-30 | – | the topmost keg behind the fence lighter than in 2D |
| `0x03` | The mansion’s front, years later | 12 / 12; upright square carried | no, 2 / 2 | 12-30 | – | three of five bushes at the lower edge |

### Act 1: the jungle, the volcano

| Room | What it is | Before | Reviewed | Repaired | Works | What is left |
|---|---|---|---|---|---|---|
| `0x38` | The jungle’s maze of thickets | 2 / 14 | no, 2 / 4 | – | – | thickets and rooty banks nearly flat; weeds flat; crowns of palms |
| `0x33` | A hut in the jungle | 1 / 1 | **works**, 4 / 5 (r24) | 12-30 | – | hidden: behind the hut the thicket ends in a straight line (C). Waits for the owner |
| `0x34` | Inside the hut | – | **works**, 5 / 4 (r17) | 12-31, all four points | – | nothing. Waits for the owner (also with keys 3 and 4) |
| `0x5C` | The raptors’ clearing | 0 / 5 | **works**, 4 / 5 (r24), scene and fight played | – | – | left (C): two black lumps of bark south of the rooty bank; clover goes with the widgets instead of the decoration |
| `0x25` | The village | 13 / 32; cliffs even canopy | very close, 4 / 4 (r24); repaired since, not judged again | 12-30 | – | 12-31 (`f46`): bulge and huts repaired. Left: a thin green post in the tilted view from the west; widgets hidden: square steps at the bank's lower edge, a line of grass and a dark square where the hut stood |
| `0x51` | Inside nine huts | 12 / 39; there | no, 3 / 2 (r24) | – | – | built anew 2026-12-31 (`f41`): one hut measured and laid nine times, walls of hide 64 high all round, `flat` 0.08 %, objects whole in 25 states. Left: white crumbs below the windows of three huts (C, `PaneOf`), a dark shard east of a table when tilted. Waits for a fresh reviewer |
| `0x26` | A small clearing with three gourds | 0 / 1; canopy | **works**, 4 / 5 (r24) | 12-31 | – | left (C): a dark crescent beside the southern gourd. Waits for the owner |
| `0x5B` | Where the jungle ends in sand | 3 / 6; cliffs carried | nearly, 4 / 3 (r15); repaired since (f30) | 12-31 | – | sides are upright rock, the ledge's end is closed. Left: a small dark triangle beside that end, from 600,150 |
| `0x59` | The canyon with sand pits | 3 / 17; cliffs carried | nearly, 4 / 4 (r15); repaired since (f30) | 12-31 | – | sides are upright rock, no squares in the sand, stones behind a rock are whole. Left: soft shade stays where stones are hidden |
| `0x67` | The mire with the giant insect | 11 / 36; even carried | nearly, 4 / 4 (r15); repaired since, not judged again | 12-31 | – | 12-31 (`f44`): the legs are closed at the bottom and hide nobody. Left: the room tour enters with the flaps shut, a tuft of hair above the leg at 1250,480; wide from 930,100 the dome cuts the far eye |
| `0x16` | A field of bones above a chasm | 10 / 63; closed carried apart | no, 3 / 3; repaired since, not judged again | 12-30 | – | 12-31 (`f44`): both slides are bodies and the snakes creep on the ground. Left: thin dark slivers beside claws (690,1020; 670,1090), five holes at the northern arches, floating pieces of objects 2 3 7 14; the segments of a body of parts should be one card at the root's row (C); hidden, claws and vertebrae leave plugs |
| `0x17` | Bone galleries in three storeys | 3 / 8; apart | 8 to 9 of 10 (owner) | 12-30, all four points | – | the owner’s verdict; a dotted triangle of light in a spine’s shadow, 128..150,240..272 (C); 4060 of 4096 faces used |
| `0x18` | The lair of the great insect | 0 / 2; round apart | no, 2 / 4; repaired since, not judged again | 12-30 | – | built anew 12-31 (`f45`): no complex mesh, eyes and mouth are openings, the teeth point outwards. Left: the striking arms stand about 8 dots too far out (`Hang()` counts floor nodes, C); white lines beside the mouth when hidden; pale arcs beyond the side borders; three `meant` rows to be judged |
| `0x5A` | A ledge above a river | 0 / 0; there | no, 3 / 4 | 12-30 | – | the thickets still lie flat (as in `0x36`); the ring is a hollow cylinder (2026-12-31, `f27`) |
| `0x41` | The jungle at the foot of a rock | 0 / 4; cliffs | no, 3 / 3 | 12-30 | – | the program leaves 29 findings, most of them usual forms measured while this rock lay flat; leaves drift over the way out in the southwest |
| `0x27` | The bone yard | 0 / 14; inclines even | no, 4 / 4 | 12-31 | – | No dark strip at the southern way out any more. Waits for a fresh reviewer |
| `0x69` | The stepped rock temple in the jungle | 5 / 26; height cliffs even carried there | no, 4 / 5; repaired since, not judged again | 12-31 | – | 12-31 (`f46`): the pressure plates lie flat and leave the mesh behind them alone. Left: the wall's cast shadow on the plates; widgets hidden: a blue-grey scrap near 480,520 |
| `0x52` | Snow mountains with a crater | 0 / 6; height | yes, 4 / 5; repaired since, not judged again | – | – | 12-31 (`f47`). Left, wide: the mist west of 0 ends in a straight edge at row 163 |
| `0x50` | A still picture | – | – | 12-30, 4 / 5 by its builder | – | heads up to 5 dots off |
| `0x66` | Where the jungle ends in the swamp | 1 / 7; canopy | works, 4 / 5 (r17) | 12-31 | yes (r17) | works. Left, small: the southern thickets smear seen from 398,526; reeds darker than in 2D |
| `0x65` | The swamp’s maze of paths | 1 / 9; carried there | very close, 5 / 4 (r23), no A; repaired since, not judged again | 12-31 | – | 12-31: lilies and stumps (P16, P18). Left (B): brown slivers at 565..612,772..800 and a slit at 424..430,850..875 in widescreen, a spiky edge at the bridge's end 544,816. **P17 repaired 12-31** |
| `0x01` | Swamp: a hut on stilts and grass islets | 7 / 6; apart | works, 4 / 4 (r17) | 12-31 | yes (r17) | works; with *Depth: 2D* the hut is whole again (2026-12-31). Left: reeds darker than in 2D |
| `0x3C` | Caves of the volcano | 10 / 61; height | very close, 4 / 4 (r22); repaired since, not judged again | 12-31 | – | 12-31 (`f40`): the little cave and the hidden way lie as deep as the channel; `flat` 0.03 %. Left: 3 A `border` (he stands behind the rim as in 2D), 1 A `way` under the hall, a dark wedge and a scrap in the black above the cave, whose lava no longer lights its walls (C). The shared state `3c.sav` stands still in a scene: look with `out/renderer/polish/f33/3c-empty.sav` |
| `0x3B` | The volcano’s lake of lava | 12 / 20; carried apart | very close, 5 / 4 (r22); repaired since, not judged again | 12-31 | – | 12-31 (`f40`): the niche of the gourds, tunnel mouths, orange wall; `flat` 0.05 %, objects 0 faults in 27 states. Left: three leaning ways, 3 A `border` at tunnel mouths, purple sides beside lava; narrow lava does not glow (C, `M3dLavaFind`) |
| `0x3D` | Green pipes above the lava | 26 / 57 | **works**, 5 / 5 (r24) | 12-30 | – | the crossings are one pipe. Waits for the owner |
| `0x3E` | Four caves with pipes | 5 / 25; cliffs apart | **works**, 5 / 4 (r18) | 12-31 | – | nothing one meets; hidden: a pale strip beside the eastern arch (1228,110..150). Waits for the owner |
| `0x3F` | The pipe creature’s cave | 0 / 1; apart | very close, 4 / 4 (r24) | 12-31 | – | repaired since (`f42`): side walls are columns like the northern one, black outside, the burst hangs before the shoulder. Left: with the creature hidden the crust ends in a straight line |
| `0x36` | The first clearing, with a launch ring | 1 / 2 | no, 3 / 5 | 12-30 | – | thickets and herbs stand by themselves now; the ring is a closed cylinder (2026-12-31, `f27`); five lines of sparks to try without |

### Act 2: the sea, the city, the pyramid

| Room | What it is | Before | Reviewed | Repaired | Works | What is left |
|---|---|---|---|---|---|---|
| `0x53` | A still picture | – | – | 12-30, 4 / 4 by its builder | – | the ferns hang low; the painted mirror of the cliff lies level |
| `0x6A` | A still picture | – | – | 12-30, 4 / 4 by its builder | – | wide: a bank where 2D has a black bar |
| `0x0A` | The market | 1 / 43; upright apart | no (owner) | 12-30, all six points | – | the owner’s verdict; hidden, stalls, cages and carts go, but the awnings stay (with O5) |
| `0x08` | City square: a statue in a moat | 2 / 20; upright | – | 12-31 | – | side walls upright like the northern one. Left: buttresses end at half height |
| `0x09` | The same square in a scene | 0 / 5 | – | – | – | |
| `0x1E` | A brick holding room and a hidden chamber | 0 / 3; round | no (owner) | 12-30, all eight points | – | second round 12-30: only depth hides the Boy, torches throw shadows, the southern wall stands as high as the northern one; the owner’s verdict; review measures that wall as 0 high (it stands 64 further south than the collision); the floating slab in the upper corner was the front of the wing, missing on both sides: closed 12-31 |
| `0x1D` | The arena | 5 / 22; apart | **works**, 5 / 4 (r17) | 12-30, all points of the owner | – | all the owner asked for is there, both ends go straight on in widescreen; the broken pillar’s stump has a body of its own (`f34`). Left (B): in widescreen a dark patch with a slanting edge on the ring’s floor east of 512; hidden things go on throwing shadows (C). The fight itself nobody looked at; waits for the owner |
| `0x4C` | The gate court with six stone beasts | 2 / 11; upright carried | works, 4 / 5 (r17) | 12-31 | yes (r17) | works. The beasts cover the Boy. Left: with widgets hidden four squares of the white way among the cobbles (208..248,144..192), a bar of frieze; the open gate’s cheeks |
| `0x0B` | The palace’s front with two pools | 5 / 27; upright carried | yes, 4 / 4 (r21) | 12-31 | – | **the upper storey stands flush with the lower one, and the supports are the town’s one mesh (owner, 12-31, P35 P36: repaired, not judged again)**; the Boy is whole on the steps, up to the wall. Left (C): painted shadow of the spikes as dents when they are hidden, the northern gate half behind the southern wall, a scrap of mirror image in the pools at 160,195 and 1200,195. |
| `0x4D` | The throne room | 17 / 20; upright square height carried | no (owner) | 12-30 | – | **Third look (owner, 12-30):** the mirror image is poor (streaks), and a column’s is longer than the wall’s. **Repaired 12-30**: the hall is drawn once more upside down; waits for the owner. The lower floor does not mirror |
| `0x3A` | A court with a launch ring | 0 / 2; upright | – | 12-31 | – | side walls 90 instead of 71 degrees, a southern wall, a doorway with a lintel. The ring is a hollow cylinder (`f27`). Left: a slanting jamb shows faintly in the doorway |
| `0x0C` | An inn and a store, two houses on one map | 12 / 23; apart | – | 12-31 | – | northern walls flat, side walls upright, crates and barrels whole; review 114 -> 89. Left: white scraps under the windows, crates are cards |
| `0x1C` | A court with a colonnade and a fountain | 4 / 21 | **works**, 5 / 4 (r23) | 12-31 | yes, 4 / 4 (r14) | left (B, hidden only): crumbs on the northern wall where the baskets stood, a stain in the water of both basins |
| `0x1B` | The endless desert | 0 / 28; carried apart | – | 12-30 | – | the oasis is a box of stone with a palm (12-31), the triangular supports are one stone deep (owner, 12-31), no odd shadows. Left: whoever flies throws two shadows, the boat is cut at the old picture's edge (C) |
| `0x6B` | Autumn rocks and a waterfall, pieces of a scene | 1 / 23; cliffs | no, 1 / 4 | – | – | all rock of the west, the chasm and the fall are flat: build anew. It is the gorge from `0x2F`’s northern way out, no mere kit; its eastern half needs a state from the right scene first |
| `0x05` | Autumn undergrowth between a cliff and the sea | 3 / 21; carried | **works**, 5 / 5 (r23) | 12-31 | yes, 4 / 4 (r14) | nothing a player sees |
| `0x07` | A river between a wood and grey rock | 1 / 8; cliffs apart there | very close, 4 / 4 (r23) | 12-31 | yes, 4 / 4 (r14) | repaired since in C: the western bank is as bright as drawn, and nobody has gaps below the lift's beam. Left (B): the northern end of the eastern bank breaks into posts; a scrap of mirror image in widescreen |
| `0x4F` | A ledge above the beach | 4 / 14; even | no, 3 / 4 | 12-31 | yes, 4 / 5 (r14) | The causeway walked in full, the same dots as in 2D. Left: scraps with things hidden; cave mouths 1.4 times as wide as in 2D |
| `0x2E` | A cave with a stone face | 1 / 0; round height there | no, 4 / 5 (r25), very close | 12-31 | – | side walls look like split planks (B): their paint wants a piece at least 64 wide, `rooms/2e/gen.mts`; the same in `0x30` `0x64` |
| `0x68` | A ship before the cliff | 1 / 25; height carried | no, 4 / 4 | 12-31 | yes, 5 / 4 (r14) | The best of the coast. The cliff looks fine (owner, 12-31). Left: the high rock’s shade ends in a straight line on the beach (y 637) and takes half his light in many places; a strip of sand in the gallery with widgets hidden |
| `0x30` | Three caves and two cabins | 3 / 30; round | no, 4 / 4 (r25), very close | 12-31 | – | **A: at 744,188 beside the two pots only his hair shows**, the southern rim stands 10 to 12 too high at 700..750,186..205; side walls like planks; pots at the rims half swallowed (40,235; 560,222) |
| `0x04` | A paved place above the sea, with a launch ring | 0 / 7; height | yes, 4 / 5 (r14, ring r21) | 12-31 | yes, 3 / 5 (r14) | The bay lies below its shore. Left: one square of sand in the paving with the stone hidden |
| `0x2F` | A camp at a river in autumn | 3 / 33 | very close, 4 / 4 (r21) | 12-31 | – | left (B): the crown at 816..880,496..512 is torn, a tuft of leaves hangs at 930..945,684..708, a slab of rock lies in the sand at 5..70,321..339, four slivers of pale sand x 590..612; hidden: a plank of the grey awning at 480..544,272..288 |
| `0x06` | A great stepped pyramid in a lake | 5 / 18; height carried | very close, 5 / 5 (r23) | 12-31 | – | its A repaired since (C): the three rocks a script takes away leave level sand. Waits for the owner |
| `0x64` | A cave with four small pyramids | 0 / 7; round height there | no, 4 / 4 (r25), very close | 12-31 | – | side walls like planks (B), an open notch at 45..75,60, a scrap of rock flat at 256..272,80..96 |
| `0x55` | Pyramid: the maze with the canal | 7 / 77; upright apart there | no, 4 / 5 (r25), very close | – | – | **behind the head of every idol he vanishes** in a strip 16 to 24 wide (nine places, 1730,150 first), 2D shows his head; hopping over the canal at 360,1018 he sinks to the waist |
| `0x56` | Pyramid: the maze with the sarcophagi | 4 / 80; upright apart | no, 4 / 5 (r25), very close | – | – | **idols as in `0x55`** (1040,166 1104,166 1288,166 1352,166); both stair wells (1440,816; 32,176) half covered, with a black square at the foot |
| `0x57` | Pyramid: the maze with the round plates | 1 / 44; upright | no, 4 / 5 (r25), very close | – | – | needles of torch light through the joints of the southern wall, 590..760,860..900 in widescreen; round plates behind a southern wall half covered, and they are ways |
| `0x58` | Pyramid: the hall of the statues | 4 / 7; there | no, 4 / 4 (r25), very close | – | – | side walls without a torch look like dark grain; a black notch at the jewel when hidden. **P33 repaired 12-31:** slanting walls between the upright ones, a new southern wall |
| `0x2B` | The temple’s front | 6 / 23; carried | very close, 4 / 4 (r21); its A fault repaired since | – | – | the Boy is whole on the steps, up to the wall. Left (B): behind the door 480..576,0..20 a dark copy of the lintel and two pale slabs; plinths and great columns half as large again as in 2D; hidden: eight black lumps at the colonnade's foot, a grey board beside the door, two squares of leaves on the steps |
| `0x29` | Temple ruins: a hall round a shaft | 5 / 34; height | very close, 4 / 4 (r22); repaired since, not judged again | – | – | 12-31 (`f40`): review 107 to 23, no A; the great columns are round and 1.15 times as wide as drawn, the way out is open. Left: the glass (5 B, a face cannot add, C); at 200,470 the Dog is seen before a column's head |
| `0x23` | Temple ruins: cells with torches | 1 / 16; height apart | very close, 4 / 4 (r22); repaired since, not judged again | – | – | 12-31 (`f40`): review 45 to 15, no A; `flat` 0.00 %, objects 0 faults; both ways out are open |
| `0x24` | Temple ruins: two halves above a chasm | 12 / 68; carried apart | **works**, 5 / 4 (r22) | – | – | nothing one meets; he stands above the status bar since 2026-12-31. Left (C): chips of glass, dark squares under hidden pillars. Waits for the owner |
| `0x2C` | Temple ruins: the hall of four great columns | 2 / 8; height | no, 5 / 3 (r22), by one fault | – | – | third round 2026-12-31 (`f36`): the great columns are one round body, as wide as drawn, nobody beside them is hidden; the door is open, `flat` 0.58 %. Waits for a fresh reviewer |
| `0x2D` | Temple ruins: the great maze | 17 / 77; height apart | no, 3 / 4 (r19) | – | – | built anew 2026-12-31 (`f36`): every hall has upright walls all round, 78 columns in one piece, gate, parapets, terraces; `flat` 0.00 %. Left (B): with the gate open two capitals hide the Dog’s legs at 870,530; broken pillars hide half of the Boy at 560,560. Waits for a fresh reviewer |
| `0x28` | Temple ruins: hall of skulls | 10 / 30; there | no, 2 / 4 (r19); built anew | – | – | built anew 2026-12-31 (`f38`): a pit with four upright walls under a lid of bricks, halls on three levels with even flights, altar, pillars and columns as bodies, southern and side walls as high as the northern one (80), gates sink. Not seen by a fresh eye. Left (C): a row of dots at 640,957 |
| `0x2A` | Temple ruins: a hall with four towers in pits | 4 / 41; upright height | no, 2 / 4 (r19); built anew | – | – | built anew 2026-12-31 (`f38`): ten round columns with feet, towers with sides and backs in upright pits, walls 144 high all round, statues as bodies, level parapets. Not seen by a fresh eye. Left: the broken column at 400,512 hides his legs at 390,520; the southern rim takes the tips of his shoes at 110,628 |
| `0x4B` | Caves along an underground river | 1 / 37; round apart there | no, 3 / 4 (r23), far better than before | – | – | third round 2026-12-31 (`f43`): fronts of one height, no spikes, no ledges, no lit wedges; nobody hidden by more than 40 % any more. Left: a piece of the river glares at 528..608,368 and ruled blocks in the mirror at 950,1010 (both C); 153 faces are free. Waits for a fresh reviewer |
| `0x6D` | The bottom of the well | 0 / 4; carried apart | very close, 4 / 4 (r23), no A | – | – | left (B): black slits at the foot of the northern wall, a green patch at 74,325, the water lighter than in 2D |
| `0x35` | Five small caves | 1 / 12; round apart | no, 2 / 4 (r20) | – | – | built anew since (`f35`, two rounds): northern walls 96 high, southern and slanting rims 48 where 2D draws them with black behind, ways out as wide as drawn. Left (B): with the camera 50 rows further south a rim lies 4 to 6 dots high. Waits for a fresh reviewer |

### Act 3: the castles

| Room | What it is | Before | Reviewed | Repaired | Works | What is left |
|---|---|---|---|---|---|---|
| `0x12` | Sewers: red pipes over still water | 4 / 51; upright carried | very close, 4 / 4 (r20) | – | – | the blocks' tops are torn to a comb above the hidden ways, six caved-in holes cut off square, the strip of rivets breaks at inner corners |
| `0x13` | A clearing before the sewers | 0 / 2; apart there | no, 2 / 4 (r20); repaired | – | – | repaired 2026-12-31 (`f39`): rocks upright on three sides, one goes in below the crowns, the scaffold is a wall with a coping and leaning beams, the way below is level without it. Not seen by a fresh eye. Left (C): in the pipe his feet are 8 above its floor |
| `0x40` | A crossing between cliffs | 0 / 5; apart | no, 2 / 3 (r20) | – | – | repaired 2026-12-31 (`f39`): both shores have upright rocks with crests and peaks, closed from all sides; the fold and the bars are gone. Not seen by a fresh eye. Left (C): the mirror image of the northern rocks is stronger than in 2D |
| `0x37` | Three towers of planks, ropes and scrap in the sky | 0 / 26 to 45 a place | no, 2 / 3 (12-31, three reviewers, before the towers were straight); not judged again | 12-31 | – | built anew on the owner's word (P34). Left: a faint line across the wood at row 1856, jumps up to 19 px where a rope bends inwards, a hair of sky beside a few walls |
| `0x20` | A clearing in the dark wood | 1 / 3 | – | – | – | |
| `0x1F` | A bridge over a gorge | 0 / 17; cliffs stands | – | – | – | |
| `0x22` | The wood as a kit of pieces | 6 / 42; even | – | – | – | |
| `0x21` | A cave beside a waterfall | 1 / 4; canopy stands | – | – | – | |
| `0x6C` | A garden with a well | 11 / 5; height apart | – | – | – | |
| `0x76` | A castle garden on a cliff | 14 / 24 | – | – | – | |
| `0x7B` | A town street on two levels | 21 / 72; upright square apart | – | – | – | |
| `0x7C` | The town below the castle | 10 / 73; there | – | – | – | |
| `0x7D` | Inside the town’s houses | 12 / 95 | – | – | – | |
| `0x4E` | A long lane in the town | 12 / 34; upright apart there | – | – | – | |
| `0x62` | The fair in a walled yard | 0 / 13; upright | – | – | – | |
| `0x63` | Inside two wagons | 0 / 9; there | – | – | – | |
| `0x19` | A hedge maze on a rock | 23 / 61; upright height | – | – | – | |
| `0x1A` | A wooden stair tower at night | 14 / 76 | – | – | – | |
| `0x74` | Caves below the castle | 6 / 15; round height apart there | – | – | – | |
| `0x0D` | Castle: a stair shaft and a ruined hall | 5 / 26 | – | – | – | |
| `0x0F` | Castle: a corridor with six pillars and its chambers | 10 / 42; round upright square height stands | – | – | – | |
| `0x11` | Castle: the entrance hall on four levels | 4 / 13; round upright square height apart | – | – | – | |
| `0x10` | Castle: the council hall | 0 / 2; square | – | – | – | |
| `0x14` | A workshop above the roofs | 5 / 16; round there | – | – | – | |
| `0x39` | A castle’s roof terrace with a clock tower | 4 / 14 | – | – | – | |
| `0x0E` | Castle: the dining hall | 7 / 7; round | – | – | – | |
| `0x5D` | The castle’s forecourt | 0 / 8 | – | – | – | |
| `0x5E` | Castle: a hall on three floors | 7 / 14; round | – | – | – | |
| `0x5F` | A black maze with invisible walls | 0 / 3 | – | – | – | |
| `0x60` | A cellar | 1 / 4; round | – | – | – | |
| `0x6E` | The bright castle: stair shaft and hall | 1 / 27; round upright square height carried | – | – | – | |
| `0x6F` | The same castle hall in the dark | 1 / 22; round upright square height carried | – | – | – | |
| `0x70` | A bridge between two castles | 8 / 44; apart | – | – | – | |
| `0x71` | The bright castle: corridors and seventeen chambers | 15 / 87; square apart | – | – | – | |
| `0x72` | The bright castle: two galleries | 11 / 24; round height apart there | – | – | – | |
| `0x73` | A black maze of brick | 2 / 62; apart there | – | – | – | |
| `0x75` | A stair along a tall wall | 6 / 22; round upright square | – | – | – | |
| `0x79` | Sewers: pipes full of green slime | 7 / 42; upright | – | – | – | |
| `0x7A` | A rock ledge in the dark | 0 / 3; round apart | – | – | – | |
| `0x78` | The bright castle: the entrance hall | 7 / 11; height stands there | – | – | – | |
| `0x77` | A theatre | 1 / 16; round height apart there | – | – | – | |

### Act 4: the station

| Room | What it is | Before | Reviewed | Repaired | Works | What is left |
|---|---|---|---|---|---|---|
| `0x46` | The laboratory | 7 / 19; height carried apart there | – | – | – | |
| `0x48` | Under the dome: walkways on legs | 36 / 106; carried | – | – | – | |
| `0x44` | Station: the dark greenhouse | 3 / 24; apart stands there | – | – | – | |
| `0x00` | Station: a hall of floor hatches between two lifting beams | 3 / 19; apart there | – | – | – | |
| `0x43` | Station: the console room | 3 / 5; apart | – | – | – | |
| `0x45` | Station: the dark control room | 1 / 13; apart there | – | – | – | |
| `0x47` | Station: a dark store | 4 / 12; apart there | – | – | – | |
| `0x42` | Station: the furnace hall | 3 / 24; apart there | – | – | – | |
| `0x54` | Station: two halls with podiums | 9 / 31; apart stands there | – | – | – | |
| `0x7E` | Station: the hydroponics hall | 6 / 36; round upright there | – | – | – | |
| `0x49` | Station: the scrap yard | 4 / 24; round carried | – | – | – | |
| `0x4A` | Station: the arena of pipes | 0 / 3; round | – | – | – | |

## Log

- 2026-12-30: rules, personas, this page. Baseline: `out/renderer/review-before-polish`; openings: `out/renderer/scenes/polish0-attract`, `polish0-newgame`.
- 2026-12-30: S1, S2, S3 and the first library. Parts go by the words in tiles/; new measures `part`, `border`, `bare`. Words of `0x02` and `0x03` were swapped, of `0x56` wrong: corrected.

- 2026-12-30: rooms can be tried without a build (`SOE_MAPS3D_SHAPES`), so that several fixers work at once.
- 2026-12-30: the owner on `0x4F`: rock that fades to black is a ravine, both sides one level. Told to everybody at work; the rule for lying cliffs (S4) has to tell the two apart.
- 2026-12-30: act 0 and seven rooms of the jungle reviewed: none works yet. What they share: thickets lie flat (O1), light too dark on tall fronts and too bright on lit signs, bushes at the lower edge sink out of the picture, plugs under hidden parts take a neighbour’s window.
- 2026-12-30: thirteen more rooms (rocks, mire, volcano, pipes) reviewed: `0x52` works in the game’s frame, the others not. Shared: caves have no southern wall, side walls do not take the northern one’s pattern, bank and water on one level (`0x01` has it right), a widget takes its square of ground along.
- 2026-12-30: act 1 is reviewed but for its flat picture. The owner on `0x38`, `0x17`, `0x3D` and `0x3E`: see O1 to O3.
- 2026-12-30: `lab.mts build` had left the reconstructed C as old as the lab: `0x17` aborted at 440,545, repaired in the game since 12-28. It joins now.
- 2026-12-30: the four still pictures are 3D: a sky, a river with its cliff and trees, the title, the waterfall. Compared with 2D frame by frame in their scenes.
- 2026-12-30: S4 in: replays 01 and 02 as before, plain and in 3D; `flat` at most 0.34 % in eight rooms. The near wall of a ravine shows a strip of lit rock where 2D is black: still to be darkened.
- 2026-12-30: the bolt of the title is one line again: all sprites of that picture lie on one sheet (`Screen`).
- 2026-12-30: act 0 repaired: high windows and the cinema’s board keep their painted light, the houses at the ends of the street are whole, the mansion’s rail is one piece and its house has a back. `0x17`: teeth flat, the giant insect’s legs at the side exits, a deep gate in the north, legs of the bridges with inlets.
- 2026-12-30: the western and eastern border, all rooms: upright soft bars in a wide picture (`M3dBars`), and the ground goes on below a drifting roof of leaves (`0x41` `0x38` `0x5B` `0x36` `0x5A` `0x59` before and after; `0x1C` `0x08` `0x4D` `0x33` `0x0C` `0x1B` `0x2A` `0x3E` looked at).
- 2026-12-30: `0x0A`: the southern houses are in the picture as in 2D; all rooms with something drawn in the south show the same last row as 2D now.
- 2026-12-30: the southern border, all rooms: the picture is held up to 56 lines higher (`Follow`), so whoever leaves in the south is seen whole (`0x18` `0x5B` `0x08` `0x3A` `0x1C` `0x0B` looked at). `0x16`: both backbones are slides, level with the deck; the camera no longer dives into the depth with the Boy.
- 2026-12-30: `0x16`: the deck reaches under every cell one can walk on (rule `carried` kept, 40 wrong levels gone), teeth flat, legs in one piece, no squares of blue in the depth.
- 2026-12-30: mod *Whole sprites* (off by default): the rest of whoever the 4:3 border cuts, and in grey who is inactive; checked dot by dot against the game’s own over both openings. Without any mod: a figure is shown whole or hidden by something that really stands before it.
- 2026-12-30: rocks and swamp in: `0x59` `0x5B` `0x67` stand (rims, hollows, cracks, feelers, thickets in one piece); `0x65` `0x66` `0x01` have banks between water and grass, paths that climb to the bridges, hollow stumps, humps as closed half barrels. `flat` at most 0.02 %. All six wait for a fresh reviewer.
- 2026-12-30: `0x1B`: the map's first column is empty in every other row (the game's camera never shows it), and a wide view made black strips of it. The ground goes on from the second column now. The oasis with its well stands in every turn, as in the game.
- 2026-12-30: what is hidden leaves plain ground (`soe_maps3d_bare.c`): the room is measured once more without the thing, in a copy of the game's memory. Merged with two repairs: the endless desert was measured anew in every frame (the picture stood still), and water goes on over a hole that was cut out below a hut (`0x01`). With everything shown twelve rooms are the same dot by dot. Left: `0x22` `0x24` black blocks where dark trees stood, `0x0A` caps of the painted traders, `0x67` two pieces of thicket, `0x05` square patches, `0x1D` some flames, words of a dozen things.
- 2026-12-30: `0x27` has pits with upright walls, `0x41` a cliff of 48 with a step to 96 and two caves. `0x41` is identical in the flat picture, `0x27` differs by 0.60 % at one place (ribs beside a crystal).
- 2026-12-30: `0x1B`: the faint dark rectangle of the owner's picture was the shadow of the temple in the north: while the desert goes round, sand lies there, and the temple's faces stood in it unseen. They are left out until the last turn (`M3dEndlessTurned`).
- 2026-12-30, 22:45: the owner looked at `4D` `33` `1B` `1D` `27`: rules in [owner-rules.md](owner-rules.md), faults in the tables above.
- 2026-12-30: a torch reaches less far the more others hang near it (`0x1E`: 14 torches each lit the whole room, so nobody threw a shadow). 21 rooms with torches look different; the eight compared are all nearer to 2D now.
- 2026-12-30: to correct in the review: `floating` counts from 0, so reeds in water at -16 are told as hanging (12 in `0x66`).
- 2026-12-30, 23:30: the owner looked at the jungle and the swamp. Flowers: good, they rose too soon (now eight to twelve seconds). Swamp: eight points in [owner-rules.md](owner-rules.md), repaired in a working copy of its own (`f16`).
- 2026-12-30, 23:50: the owner looked at the rocks (`0x59` `0x5B` `0x67`: poor, walls lean and have gaps; built anew by `f17`, who also looks for the fault of all rooms: the edge of a wall is not where the collision stops the Boy), and at `0x06` `0x0B` `0x4C` (`f18`).
- 2026-12-30, 23:40: the owner looked again. `0x41` flowers: yes. `0x3D`: perfect in play, a little clipping at the whole pipe. `0x33`: close to perfect, but key 4 still takes flowers away. `0x4D`: painted shadow outside beside bright mirror inside looks odd. `0x1E`: tiles float in the upper corner beside a torch.
  **Repaired the same night:** `0x33` (leaves and flowers beside the roof stay) and `0x4D` (the daylight in the floor grows from the arches inwards).
  `0x3F`: south-eastern and south-western corner of the wall look odd. `0x3E` `0x3B` `0x3C`: a ramp where the eastern wall should be, and side walls in streaks, **in many rooms**: they shall look like the northern wall ([owner-rules.md](owner-rules.md)).
- 2026-12-30: `floating` in the review counts from 0; a change of it lies in `out/renderer/polish/r8-float.patch`.
- 2026-12-31, 00:17: `0x3D` clipping at the whole pipe repaired; `0x69` and `0x25` in. `0x34` `0x26` `0x5C` are as far as descriptions reach: the rest is C (gourds under leaves lie flat with them; the pictured dark on the floor of `0x34`; hidden bushes that still throw shadows).
- 2026-12-31, 00:22: oasis and great skull in; described things of the desert stand in every turn of it, and `when` ties one to a map object. The six palms of `0x25` could use the same `rooms/palms.mts`.
- 2026-12-31, 00:27: the arena's fire, lights and booths in. Open there: hidden fences still throw shadows; two spikes are missing once the right pillar is gone (a face with `when: [1, 2]`); is the middle pillar's broad shadow missed?
- 2026-12-31, 00:37: gourds under leaves are whole, with and without the canopy (`0x26` `0x38` `0x41`). Open: with widgets hidden the southern gourd of `0x26` leaves a strip of dark earth with straight sides.
- 2026-12-31, 01:21: pyramid, palace, gate court in, and round spikes in `0x55` `0x56` `0x57` `0x5F`. Three to six in a hundred more instructions a frame; the time by the clock is still to be taken on a quiet machine.
- 2026-12-31, 01:26: `0x2F` `0x04` `0x4F` `0x6B` `0x68` `0x2E` `0x30` `0x64` reviewed (r11), none works. Causes in several: caves without a southern wall (`0x2E` `0x30` `0x64`), painted shade left as slabs beside the real shadow (`0x2F` `0x04` `0x4F` `0x68` `0x30` `0x64`),
  cells of a crown left on the ground (`0x2F` `0x04` `0x6B`), water level with its bank (`0x2F` `0x04`), rock past the map’s edge in widescreen (`0x2E` `0x64` `0x59` `0x5B`: the rooms’ own side walls, an outline mends them; `0x04` was its wood, repaired). For the library: boar on the ground, dug grave, rainbow. For the owner: near the southern border the camera shows less of the north (`Follow`).
- 2026-12-31, 01:34: below a wood there is dark ground instead of a carpet of leaves (`0x04` `0x2F` `0x06` `0x76`). The launch ring looks right from the front in all five rooms; from the side it has a second rim: a body of its own, by its graphics, is still to be made.
- 2026-12-31, 01:46: side and southern walls like the northern one in: `0x3E` `0x3B` `0x3C` `0x3F` `0x1E` `0x3A` `0x08` `0x0C`. All wait for a fresh reviewer. `StripSides` was suspected of the smear in 23 other rooms: counted in all 127, it draws in `0x3B` only (three pieces of 2 to 11 rows), so those rooms need a look each.
- 2026-12-31, 01:59: `0x27` works for a fresh reviewer. The desert's odd shadows are gone (`0x1B`), and painted shade on sand gives way to the real shadow in seven rooms (`clean` in the tile library). Swamp (`f16`) handed over, comes next.
- 2026-12-31, 02:12: swamp in: `0x65` `0x66` `0x01`. The flowers of the swamp stood 16 below the grass they grow in (land drawn on both layers), so only their tips showed; and the last two rows and columns of every lit picture were a little darker since 2026-12-25: both gone.
- 2026-12-31, 02:27: rocks in: `0x59` `0x5B` `0x67` (`rooms/plateaus.mts` builds them). With Depth *None* the light knows faces too, in every room. `node tools/renderer/ledges.mts` measures strips nobody reaches before a southern wall: 27,692 dots in all rooms, 23,000 of them in three halls on purpose; outdoors `0x06` `0x65` `0x6C` `0x3B` `0x0A` are left. A flyer throws one shadow.
- 2026-12-31, 02:41: `lab.mts sync` at `4748198`: replays 01 and 02 in step, plain and in widescreen with 3D. With depth everybody awake is drawn whole, no mod needed (the ferry of `0x1B`).
- 2026-12-31, 03:05: two faults of the light in all rooms ([light.md](../renderer/light.md)): rock lay in the shadow of its own lip, grass at a flower's foot looked down. The reviewer's reports on `0x65` `0x66` `0x01` `0x3E` are in: what is left there is shapes, not light.
- 2026-12-31, 03:25: act 2: `0x2F` `0x04` `0x4F` `0x68` in. One described shape anywhere put shelves into a cliff nobody described (`Trodden`), and `clean` counts below crowns now; all 127 rooms compared, only these four changed.
  Reviewer (`r13`): `0x3E` and `0x01` work, `0x66` works in 4:3 (wide: the grass at the eastern way out ends in a slant), `0x65` close (three posts with a flat double, notches, two rails too long), `0x3B` one hole beside the north-western arch, `0x3C` not
  (ravine and small caves: walls behind the painted rim, mud cones torn into the wall). Causes of several rooms: `clean` takes a shadow away in cells, not as one area (`0x65` `0x3E`); an open corner where a side wall meets black steps of the northern one (`0x3E` `0x3C`);
  a wall that begins at the next black cell instead of the painted rim (`0x3B` `0x3C`). Sent on to fixers. For the library, once no room is in work: dug grave with finds, handcart with bones, boar on the ground (all `0x2F`).
- 2026-12-31, 03:13: `0x1C` `0x07` `0x05` in. Fixers at work: swamp (`f25`), volcano (`f26`), caves (`f23`), `0x0B` `0x4C` `0x06` `0x1D` `0x26` `0x27` (`f24`). Finished rooms are staged with `out/renderer/polish/stage-rooms.py`, which tests them in a clean copy.
- 2026-12-31, 03:38: `0x2E` `0x30` `0x64` `0x34` in. Hidden things leave the right ground: neighbours count (`0x05`), leaves close over a gap (`0x07`), a described `clean` ground stays. **The rule of last night that a block's paint stays on its own layer without depth lost benches that have no mesh in front (`0x30`)**:
  it holds only where there is one. Since then `lab.mts flat` ran over all 127 rooms: 112 at 0.5 % or less, the largest (`0x4B` `0x16` `0x52` `0x6C`, 2 to 4 %) are edges of tree cards, stalactites and the lamp's soft circle.
- 2026-12-31, 03:58: reviewed by a fresh eye (`r14`): `0x04` and `0x4F` work (picture 5 of 5), `0x2F` needs one more round (a statue twice as tall as drawn, the bent fire ring, a strip of leaves cut off its crown). Repaired in C from it, for all rooms: a single tree throws a round shadow instead of a slab;
  ground borrowed for below a crown is the one in the light; indoors the picture is held up half as far at the southern border, so columns and machines keep their tops (`0x64` `0x46` `0x42`, eight rooms looked at beside 2D); faces out of doors no longer share their light (`0x1C`). The replays passed at `61132fd`.
- 2026-12-31, 04:19: six rooms of the coast work for a fresh eye (`r14`): `0x04` `0x4F` `0x68` `0x1C` `0x07` `0x05`; `0x2F` nearly. The caves `0x2E` `0x30` `0x64` do not (`r15`): **bare floor goes on past the line that stops him, for near the map’s southern edge the camera draws the rim of a wall 94 high some 15 dots further south than it is drawn, out of the picture.
  The rule for every southern wall: whoever stands at that line sees the rim where 2D draws it** (docs/renderer/halls.md). `0x0B` `0x4C` `0x06` `0x1D` `0x26` `0x27` in (`f24`), `0x34` repaired. In C, for all rooms: leaves hide nobody whom the game shows (`kM3dIsCrown`), open ground below a crown keeps its light, the ground past the map’s edge keeps out of holes.
- 2026-12-31, 04:37: replays 01 and 02 pass at `a0e6d4b`, plain and in 3D. Reviewed: `0x59` `0x5B` `0x67` nearly (`r15`), `0x55` `0x56` `0x57` `0x58` `0x2B` no (`r16`); **the three mazes are one description, and all their side walls are ramps**. At work: mazes and `0x58` (`f29`), caves (`f28`), `0x2F` and one stone ring for all rooms (`f27`).
  Out of doors shade takes a third as much light from people as from the ground ([light.md](../renderer/light.md)).
- 2026-12-31, 04:46: the swamp's second round in (`0x65` `0x66` `0x01`, `f25`). Reviewed: `0x29` and `0x23` no, though `0x23` is near (`r16`).
- 2026-12-31, 04:58: a reed stops light only with the tuft at its foot ([light.md](../renderer/light.md)). All 127 rooms compared: people in shade are brighter (`0x02` `0x32` `0x52` and others), nothing else moved. At work: a fresh look at `0x65` `0x66` `0x01` `0x0B` `0x4C` `0x06` `0x1D` `0x34` (`r17`).
- 2026-12-31, 05:07: `0x07` and `0x1C` second round in (`f20`), one line of `0x24` repaired. Out of doors the shift at the southern border counts two thirds ([camera.md](../renderer/camera.md)). `r16` is done: `0x23` `0x24` `0x29` `0x2B` `0x55` to `0x58` do not work yet.
- 2026-12-31, 05:15: the volcano's caves second round in (`0x3B` `0x3C` `0x3E`, `f26`). The temple halls `0x24` `0x23` `0x29` are at work (`f31`). Tried and taken back: more lamp light on what faces us; the gourds beside the fire of `0x2E` stayed brown.
- 2026-12-31, 05:22: `0x05` second round in (`f20`). At work: `0x2B` (`f32`), a fresh look at `0x05` `0x07` `0x1C` `0x3B` `0x3C` `0x3E` (`r18`).
- 2026-12-31, 05:56: the temple’s front `0x2B` in (`f32`): `gen.mts` writes the room, 16 rough lines gone. A round tree is a crown drawn whole, leaves go on past the border. The helpers go on after a pause: `0x2F` and the stone ring, caves, mazes, rocks, temple halls; reviews of `0x06` `0x1D` `0x34` (`r17`) and `0x05` `0x07` `0x1C` `0x3B` `0x3C` `0x3E` (`r18`).
- 2026-12-31, 06:05: reviews of the finished rooms (`r17`): `0x66` `0x4C` `0x01` work, `0x65` `0x06` are very close, `0x0B` had one fault. Repaired in C for all rooms: what stands beside somebody no longer covers him, water is not lent to dry land, a drowned pyramid throws no shadow, a hut over water with *Depth: 2D*. All 127 rooms compared at three places: `0x0F` `0x16` `0x1D` `0x70` changed, all for the better.
- 2026-12-31, 06:22: the palace `0x0B`: the court between its two bodies is paved, what is hidden there leaves plain ground (a thing's own face goes with it, behind spikes the floor was always seen: both rules looked at in 35 rooms, nothing else changed). Reviews `r17` `r18`: `0x1D` `0x34` `0x07` `0x3E` work, `0x05` `0x1C` are very close, `0x3C` does not work yet (the burning channel, narrow ways).
- 2026-12-31, 06:38: the launch ring is one body for seven rooms, `0x2F` second round (`f27`). A face shows through what the game mixes (the stones of `0x05`, the walls of `0x30` `0x64` have 2D's grey), a river's bed is floor with nothing painted before it. All 127 rooms compared at three places. Replays 01 and 02 stay in sync at `108e2a3`, plain and in 3D. At work: `0x3C` `0x3B` (`f33`), the last faults of `0x1C` `0x05` `0x65` `0x06` `0x07` `0x1D` (`f34`), a fresh look at `0x2B` `0x0B` `0x2F` (`r21`).
- 2026-12-31, 06:49: the caves `0x2E` `0x30` `0x64` (`f28`) and the mazes `0x55` `0x56` `0x57` (`f29`) are in. A torch that hangs elsewhere than drawn takes its lamp along (C). The cabins of `0x30` are 64 high, as drawn: the owner's rule of the authentic size goes before one height for all. Merging has a tool of its own: `out/renderer/polish/merge-table.py <table> <rooms in work>` keeps those rooms as they are in git.
- 2026-12-31, 07:08: reviews of the first rooms of act 3 (`r20`) and of the temple ruins (`r19`): the sewers `0x12` and the well `0x6D` are very close, nine others do not work yet; most lack side and southern walls and get them from the generators of the caves and mazes. Repaired in C for all rooms: who stands right at a wall is whole up to the last step (`0x0B` `0x2B`, seen in `0x2A` `0x2C` `0x2D` `0x5D` too), and what is hidden throws no shadow and gives no light. 99 rooms compared at three places (`00` to `64`; the disk was full), the other 28 later the same morning. At work: `0x4B` `0x35` `0x6D` (`f35`), `0x2C` `0x2D` (`f36`), rocks (`f30`), temple halls (`f31`), volcano (`f33`), leftovers of six rooms (`f34`).
- 2026-12-31, 07:49: the hall of the statues `0x58` built anew (`f29`), rocks with upright sides in `0x59` `0x5B` `0x67` (`f30`). In C for all rooms: water in caves takes the lamp's light, ground named by a description lies under hidden things without a band, clouds and bursts hang in one piece ([world.md](../renderer/world.md)). All 127 rooms compared at three places, 45 of them with their things hidden too. `rooms/tiles.mts` writes only with `--write`: called by mistake for the tile book it had put an unchecked table into the shared build for four minutes, and the torches of `0x71` went out.
- 2026-12-31, 07:52: the hall of the four great columns `0x2C` (`f36`): door, side walls, boulder, torch.
- 2026-12-31, 08:16: the temple halls `0x23` `0x24` `0x29` have walls all round, columns, statues and fire blocks with bodies (`f31`); the lists of widgets and decoration are complete for what the books of tiles name (`f37`). In C for all rooms: named ground also lies where a widget stood on the front layer alone, but not behind a face that stays ([bones.md](../renderer/bones.md)). All described rooms compared with their things hidden: gone are the dark patches of `0x2B` and the planks in the sea of `0x07`.
- 2026-12-31, 08:19: the volcano's caves `0x3C` and `0x3B` third round in (`f33`): the burning channel is one deep bed under the hall, southern rims and narrow ways are 48 high so that nobody is hidden. For the owner: side walls as high as the northern one, or nobody hidden in a way 48 wide; both together do not work.
- 2026-12-31, 08:37: the lists of widgets and decoration decide what the two switches hide ([library](library/README.md)): 53 things such as chests, gourds, beds, tables and candlesticks went with *Decoration* or fell apart where nobody gets to them. All 127 rooms compared as they are (nothing changed), with widgets hidden (25 changed) and with decoration hidden (44). Left: under the hidden tables of `0x0E` and `0x6F` the floor has black squares.
- 2026-12-31, 08:56: the last faults of six reviewed rooms (`0x1C` `0x05` `0x65` `0x06` `0x07` `0x1D`, `f34`) and two rebuilt caves (`0x4B` `0x6D`, `f35`) are in; `lab.mts flat` as before in all eight, five tests pass. Replays 01 and 02 stay in step, plain and in widescreen with 3D (run on `0c9e4c1`). For C from both: a floor under the light of upright faces outdoors, `NothingBefore` and crowns high above, `Unpainted` beside water on the front layer, `clean` cells that take the paint of water but not its nature.
- 2026-12-31, 09:21: owner: in the Oglin tunnel the Boy has a torch that shows as much as 2D’s circle: done ([light.md](../renderer/light.md), *Torch in the dark*). In C for all rooms: upright faces keep half of their light in the shade, all but black stays black beside a lamp, his feet stay above the status bar, a tile of the water’s own colour is water, a hidden bridge leaves the river. All 127 rooms compared with and without, as they are and with widgets hidden; `dark.mts` 0 of 16 rooms darker, `flat` as before. Fresh review `r22`: `0x24` works, `0x23` `0x29` `0x3B` `0x3C` very close, `0x2C` one fault. **Owner wants a build to play acts 1 and 2.**
- 2026-12-31, 09:22: the five small caves (`0x35`, `f35`, second round) are in: `flat` 0.05 %, objects whole in 13 states. At work: `0x28` `0x2A` (`f38`), `0x2C` `0x2D` (`f36`), `0x23` `0x29` `0x3C` `0x3B` (`f40`), `0x13` `0x40` (`f39`).
- 2026-12-31, 09:38: the hall of skulls (`0x28`, `f38`) and the clearing before the sewers (`0x13`, `f39`) are in, `flat` 0.00 % in both. At work: `0x2A` (`f38`), `0x2C` `0x2D` (`f36`), `0x23` `0x29` `0x3C` `0x3B` (`f40`), `0x40` (`f39`); reviews of the coast and the river’s caves (`r23`) and of act 1 (`r24`). The owner plays: everything runs at low priority, long runs wait.
- 2026-12-31, 09:51: reviews `r23` and `r24` are done: of the 14 rooms two do not work, the insides of the village huts (`0x51`, `f41`) and the river’s caves (`0x4B`, `f43`: slanting walls). In C for all rooms: what a script takes away takes its body along, also where the new ground is drawn over people (the rocks of `0x06`); ground that climbs is as bright as level ground (`0x65`).
- 2026-12-31, 09:58: the crossing between cliffs (`0x40`, `f39`) is in, `flat` 0.00 %. At work: `0x4B` `0x35` (`f43`), `0x25` `0x3F` (`f42`), `0x51` (`f41`), `0x23` `0x29` `0x3C` `0x3B` (`f40`), `0x2A` (`f38`), `0x2C` `0x2D` (`f36`); a fresh look at act 2: `0x2E` `0x30` `0x64` `0x55` to `0x58` (`r25`).
- 2026-12-31, 10:06: in C for all rooms: whoever stands behind somebody else is whole where one sees past him (`DrawCovered`, the lift of `0x07`).
- 2026-12-31, 10:25: the hall with the great columns and the pits (`0x2A`, `f38`) is in, and the light beside the stairs of `0x28` is whole; `flat` 0.00 % in both.
- 2026-12-31, 10:34: the village (`0x25`) and the pipe creature’s cave (`0x3F`) are in (`f42`), `flat` 0.03 % and 0.00 %.
- 2026-12-31, 11:30: the insides of the nine huts (`0x51`, `f41`), the two temple halls `0x2C` `0x2D` (`f36`) and the river’s caves (`0x4B`, `f43`) are in; the reviews of act 2 (`r25`) stand in the rows: seven rooms very close, one A in `0x30`. The owner went on into act 2 and named 15 more points (P16 to P30). **The owner winds the round down for today:** no new helpers, what runs is finished and merged.
- 2026-12-31, 11:55: the swamp's boss is drawn whole and glows, the insect's lair, the village's huts, the plates of `0x69`, the summit's camera (`e8b8ddf`); replays 01 and 02 in step on it, plain and in 3D. Then the palace as one house, the insect's legs and slides, slim supports (`b8be9bf`).
- 2026-12-31, 12:15: lilies and stumps of the swamp (`9c05858`).
- 2026-12-31, 12:40: the last hand-over (`f40`): the volcano's caves `0x3C` `0x3B` and the temple halls `0x23` `0x29`. No helper runs any more.
- 2026-12-31, evening: the owner's answers P17, P23, P31 to P37 are done, last the three towers of `0x37`. The round rests again, on his word.

## Next

The round rests since the evening of 2026-12-31, wound down by the owner. Start here:

1. **The owner's open points**, in the table *Played by the owner*. What is known:
   - P3 (`0x46`): the fight is in recording 02, about frames 18000 to 19200; enemies of record `$CA20` rise from the red hatches at 576,235 and 416,235. Play the recording from its start with the pictures at 18300 to 19400.
   - P21: at frame 60 of the scene `01-event-1` the hermit stands about 20 rows higher than in 2D, and his mirror image floats in the water though he stands on his porch: `FindFigures` and `M3dWaterFigures` should skip whoever stands on something high.
   - P22 (wings), P28 (volcano's boss): not looked at; no recorded scene is listed for `0x3B` or `0x3C`.
2. **A fresh reviewer** for every row that says *not judged again*, then act 2 by the reviews `r25` (seven rooms very close, one A in `0x30` at 744,188), then acts 3 and 4.
3. **In C, for several rooms:** what lies below the floor is lit as if at height 0 (`soe_maps3d_light.c`, suspected: the cave of `0x3C`); a described thing always stands on 0, also in a sunken cave; water should not glare in `SpreadWater` (`0x4B`, 528..608,368); a room's `clean` list should be asked before `hut_bare` lays ground; in a `partly` room a thing of the canopy should not take back a height a shape gives; `Hang()` should ask faces; `kRoughFace` over animated tiles may tear elsewhere as it did in `0x18`; a face may only add, never take away (glass of `0x24` `0x29`).
4. **In the generators:** cells lent from cells an object changes: `0x06` (120, object 9), `0x0C` (3), `0x55` (1). `shapes.mts` should refuse such lenders and words it does not know. `0x17` may hold equal heights as `0x67` did.
5. **Side walls that still lean:** `7B` `7E` `6E` `6F` `62` `12` `4E` `79` `19` `0A` `75` `0F` `11` `4C` `4D`. **That smear:** `22` `7C` `67` `3D` `70` `19` `7B` `69` `6E` `6F` `5B` `59` `1F` `7D` `25` `12` `20` `05` `79` `4F` `35` `0F` `66` `29`.
6. **Answered by the owner on 12-31:** all are repaired and wait for his eye. The newest is P34, Gomi's three towers (`0x37`).
7. **Small ones seen on the way:** a broken crown of the western wall in `7B` at x 64; grey squares and black holes in `58` with *Depth: 2D* and widgets hidden; leaves that float in the swamp; a narrow dark side in `65` at 412,830; hole dots in the far north-western corner of `35` in widescreen.

How: a room's table is merged alone (`rooms/shapes.mts --out`, then `merge-only.py`), staged with `stage-rooms.py`. Reports, hand-overs and small tools lie in `out/renderer/polish/` on the machine the round ran on.
