# Any room in 3D

How the mod [3D maps](../mods/maps3d.md) gives a shape to a room nobody made a profile for (`src/soe_maps3d_world.c`). The two
hand-made huts keep their own models ([README.md](README.md)). Light: [light.md](light.md).

## 1. What is what

Every 4x4 pixels of both layers get a class (`src/soe_maps3d_class.c`); height and light follow from it. **To see it, switch on
*3D debugging* and press 1** ([maps3d.md](../mods/maps3d.md)): lines or whole surfaces in these colours, a line every tile, a cross on
every light.

| Class | Colour | How it is recognised |
|---|---|---|
| Floor | blue | one can stand here (collision, to the pixel) |
| Stairs | yellow | collision bit 13 with drift 0, 1 or 2, on whichever layer they are drawn |
| Liquid | cyan | 6 or more connected cells whose tiles keep changing, or lava colours |
| Bush | green | blocked, and at least half of the cell's dots are leaf green |
| Wall | red | blocked, and connected to the map's edge or larger than 24 cells |
| Thing | orange | blocked, small, standing alone; or BG1 standing on such a foot |
| Nothing there | dark grey | blocked and black, or one dark colour all over the cell: around the lava cave `0x3B` it is brown |
| Decoration | purple | BG1 lying flat on walkable floor or on a liquid: a carpet, lily pads |
| Hanging | light green | BG1 with priority over walkable floor: a canopy, an arch |
| Creature | pink | small animated tiles that change little: goats, chickens, guards drawn as tiles |
| Glowing | white | small animated tiles that change a lot: flames, displays |

## 2. How high the floors lie

**The plane bits do not say it.** Measured over all rooms (2026-12-23): nearly every room uses plane 1 only, and of 453 straight
stairs 444 join plane 1 to plane 1. Planes say who can meet whom, not who is higher.

**Stairs do.** The mod walks through the room: a floor is level, straight stairs climb half a pixel per pixel up the screen (the
other half is depth), side stairs climb one pixel per pixel towards the side their drift nibble names. Their edges run at 45 degrees
through cells that are half blocked and carry no stair bit; beside side stairs such a cell counts as steps too (`Stairs`), or the flight falls to splinters. Where two ways to a floor
disagree, the first wins and a step shows. A room without stairs has one level. A patch of floor
under 32 nodes that nothing leads to (the gap behind a chest) says nothing and takes the room's usual level. The picture is drawn at its own size on the level
the Boy stands on.

**Where the game has no stairs,** a few lines per room name the floors, ramps and cliffs: [terraces.md](terraces.md).

## 3. Heights

| Class | Shape |
|---|---|
| Floor, stairs, liquid, decoration | on its level |
| Blocked, outdoors, but the same tile is walked on in three or more places | level: a beach that ends at the sea is no wall. Beside water the colours of walked ground are enough (`Trodden`). What [docs/3d/tiles/](../3d/tiles/README.md) calls a wall or a cliff is never ground, unless somebody described the room |
| Blocked, on BG2 | a wall seen from the south rises 1 px per px from its foot, up to 96 px (leaves: 40). Its other sides are steep: 3 px per px indoors, 1.5 on rocks outdoors, 1 on leaves. Between a high floor and a low one south of it: the wall that carries the high one |
| The same outdoors where the graphic says cliff or wall (`CliffAt`) | as high as it is drawn, up to 512 px: a cliff's rows are its height. Cut at 96 its upper part lay on it like a carpet (`0x2F`). So a cliff ends on lit ground. Rock that fades to black has no foot one could see: it falls, by a line (`Edge`, `Gap`: [terraces.md](terraces.md)), and both sides are one level. The review's rule `ravine` tells rock that fades and rises |
| Large black areas (`FindBehind`) | outdoors as high as the wall in front of them. Indoors level: raised they show nothing more and hide the floor behind them |
| The rim where a floor ends towards us or beside us, then black (`OpenFront`) | level with the floor. A rim's cells hold the colour of the black (`M3dRims`); a post, a candlestick or a chest on the edge has none of it and stands |
| A wall that ends over the black (`StandOverBlack`) | stands there, as on a floor |
| BG1 over blocked ground | outdoors it stands on the southern foot of that ground, up to 96 px, leaves 40, never below the ground it is painted on. Indoors it is as high as the wall behind it |
| A small BG1 drawing alone on the floor (`M3dPieces`): plant, sign, post | upright on its lowest row, all of it; a few pixels high it lies flat. Tufts of grass throw no shadow |
| BG1 in the ground's own colours beside a path (`Rim`) | level: the ragged edge of the path, no ledge |
| Indoors, blocked ground that BG2 paints like walked floor (`M3dLaid`) | floor, under a chest or a barrel: the thing stands on it. Before, the floor rose to a wedge there |
| Indoors, a BG1 drawing that ends on the floor and reaches over the wall behind (`StandOnFloor`) | upright before the wall, up to 96 px; a candlestick's arms stand with its stem |
| Leaves on the ground (`Beds`) | a thicket is a cushion up to 30 px on the bank of roots at its foot; other leaves one soft mound, at most 10 px. Ferns, weeds, gourds, flowers and fire pits stand on their own: [props.md](props.md) |
| Leaves that end in the dark of a wood (`Woods`) | one gentle bank up to 18 px: [props.md](props.md) |
| Grass one can cut | ground whose leaves rise up to 4 px: [terraces.md](terraces.md) |
| Painted animals and people | one upright flat card each: [panels.md](panels.md) |
| Hanging | 44 px above the floor |
| BG1 that scrolls at another speed than BG2 (the jungle `0x38`: 1.25 times) | one flat sheet at canopy height, moved by the difference. Over a described plateau that is higher it lies on the rock and comes down beside it, 10 px a cell (`RoofOver`): the rock swallowed it before |
| Scroll that changes down the screen (`0x52`: clouds and mist drift, the peaks stand still) | each layer's row is read with its band's scroll, the shape stays. The bands are an interrupt's list (`$90:9C3B`, pointer `$1518`): first lines, at +`$0C` BG1's scroll, at +`$18` BG2's; the first line only starts the list. The scroll registers still hold the last band's values when the frame begins |

Inside, walls and black count as endless for light: nothing shines over them, as if there were a ceiling. Outside light passes
over what is low. Which rooms lie under the open sky is a list (`kOpenSky`): no measure of the picture tells a jungle at
night from a cellar (2026-12-23, all rooms). Outside the sun shines only where the picture has next to no black in it.

Tiles that someone described ([tiles.md](../3d/tiles.md)) take their class and height from there. One exception: 48 px or taller in a room
nobody described, where the wall rule already lifts it. A shaft is one tile over and over; by its own height it started again in every cell
and pillars zigzagged.

**Past the room's border** (`Border`) nobody painted anything, and with depth one looks there. The ground goes on at its height, mirrored, and
ends 96 px further out; a layer that drifts goes on the same way (`Overhead`), and so do the crowns that stand at the border (`M3dTreesModel`): a wood ended there in an upright cut. In a wide picture it goes over into black where the 2D picture has its black bars (`M3dBars`): upright, within 56 px,
whatever stands there, for the border itself is a slanting line in perspective and left a wedge. The endless desert has no bars. Only as much of it goes on as is of one kind with the border (`OneKind`): as high, as covered, and painted or plain (`FindPlain`: a cell of one
colour but for a few dots). A short stretch goes there and back again. Before, a whole wall with its windows and torches stood outside once more (`0x75` `0x02`).
In the north a cell drawn in part on BG1 with nothing on BG2 is a tip (`Tip`): it ends at the border. Mirrored, the peaks of `0x7A` stood on their own heads.

**Painted black is nothing.** Artists drew the dark outside a cave as black tiles, and as ground it got fog, brighter than the rock beside it, and lamps lit it. A cell that is
black throughout (`kM3dPlainBlack`) gets neither.

Rooms with a shape of their own (`shape.json`) keep it; walls there still follow the older limits of 40 and 72 px where the shape says nothing.

Both layers are sheets of the picture, lifted. A lifted pixel moves along the line of sight, so through the game's own
projection every room must give the game's picture back, whatever the heights are. That is the test: `SOE_MAPS3D_DEPTH=flat`.

Ground under BG1 was often never painted. Behind a described thing the ground beside it goes on there (`Beside`). Where a lifted roof slides off such ground, a dark copy of the roof fills the hole.

**What lies below leaves and things nobody painted ground for** is borrowed from the nearest floor in the four directions (`Beneath` in `src/soe_maps3d_tiles.c`). Between a shore and dry land it is land, unless more sides are wet than dry:
below a crown beside the brook of `0x06` a square of water lay in the sand.

At which height the picture is drawn at its own size, and why it must not depend on the shape below it: [camera.md](camera.md).

A room stays the game's flat picture when BG1 or BG2 is off, in Mode 7, and where §4 says so. The one exception is a dark cave (`0x4B`):
there BG1 is no picture but the darkness, subtracted from BG2 around the Boy. The mod builds the room from BG2 and lays that darkness
over the finished picture.

## Who hides whom

In 2D the game's layers hide a character. With depth, things stand elsewhere in the picture, so what is **seen** at a dot decides, not the
layers (`FillBehind` in `src/soe_maps3d.c`). Each dot of the finished picture carries its kind in its alpha (`M3dAs`) until the characters are drawn:

| Kind | Hides a character who is |
|---|---|
| Thing: a body of known shape (hut, a hand-made room's furniture) | more than 6 px behind it |
| Front: a [face](faces.md) with a dot of priority, so the game draws it over people | more than 2 px behind it, with its own edge (below) |
| Roof: dots with priority on either layer, unless colour math lets one see through | behind it, or up to 12 px in front: these are guessed heights, and the game means them to cover |
| Ground: everything else | more than 56 px behind it in a described room, never where the ground is a guess |
| Another character | behind them |

**Whom the game shows stands before what the game painted him over.** If the dot that covers him here is the very piece of picture the game drew him on, within 8 room pixels, our shape has that piece too near:
the mouth of a cave, a hole in a wall, a doorway. He is drawn. In the middle of the window the camera looks along the game's own lines, so there that holds for every wall; toward the edges
it holds only for a wall just before him, and what really stands before him hides him. Before, people stood as shadows in every cave mouth, and anybody but the Boy and the Dog was gone.

**A drawing that became a face hides nobody by itself** (2026-12-30). The strip along a southern wall is drawn over people. As a face it is the edge of a wall that stands further back, and the Boy was still cut off where the
strip had been: nothing visible stood there (`0x1E`, below the southern torches and at both ends of the hidden passage). Now, where faces show all that covers him in the game (`M3dFaceHas`, `FacesHide`), the game's picture is not asked any more and only depth decides:
he is whole until a body really stands before him, and then hidden along its straight edge. Such a body is painted with *Front* dots, and there the rule of the same piece does not hold: the game never shows anybody before it.
Whom the game draws over everything (highest priority) is judged as before. In a passage inside a wall the Boy does not shimmer, nor for half a second after it: the game hides most of him, and one knows where he went (`inside` in `Shimmer`).

**Leaves hide nobody whom the game shows** (2026-12-31, `kM3dIsCrown`, `kM3dIsLeaf`): a crown is up to 140 high and slid over whoever stands beside it, so he was cut in two (`0x06`). Every other body hides him
as soon as it is seen more than 8 pixels off. Whom the game itself hides below leaves stays hidden.

**Whoever stands behind somebody else is whole behind him** (2026-12-31, `Cover`, `DrawCovered`). The game's sprite picture keeps the first sprite at each dot. With depth the nearer one stands elsewhere in the picture, and where one sees past him
the other had a gap: below the beam of the lift in `0x07` the Boy had no hair. The dots a nearer one (4 rows further south or more) covers are kept beside the picture and drawn last, with the same question what stands before them.

**What stands beside somebody does not cover him** (2026-12-31, `NothingBefore`). Whatever is tall leans outwards in the picture, away from the middle: 100 high and 60 beside the middle is 20 to the side. So the front of the palace

**A cloud is one thing and hangs in one piece** (2026-12-31, `JoinLoose`, `Floats` in `src/soe_maps3d.c`). A dot above its owner's feet stands upright, one below them is a shadow and lies on the ground. That is wrong for what has no feet, and it tore every cloud and burst in two halves. Two rules:
- *Loose pieces that touch are one thing* (at most eight slots apart in OAM, the same palette, not the HUD's): they get one owner, the nearest of all their pieces. Each used to look for the nearest feet by itself, so of the six sprites of a storm's cloud three were flat on the screen and three lay beside the Dog.
- *A third or more below the feet is no shadow.* Such a thing stands upright on its lowest row: loose pieces always, a figure of the game only when it throws no shadow and is at most 48 high (the stings that burst in `0x6D`). It does not wade either. The body of a great beast may lie.
lay over the Boy on its steps (`0x0B` 1008,200), though he stood before nothing and nothing before him. Who is seen in the game and has, in his own column, nothing higher than 12 above his floor
for 112 to the south, is drawn whole. Each of his dots asks 6 and 12 nearer to his middle: he goes right up to that wall, and with 6 to either side the last ten steps before it, just where one stops, still lay below it (`0x0B` 999,206; `0x2B` 903,170). Behind a statue, a wall or a beast something does stand there, and the rules above hold.

A figure that hangs on a wall (the winged idol of `0x58`) has its place on top of it and its picture below: `Hang` in `src/soe_maps3d.c` stands it upright just before what it is drawn over.
So does whom a scene throws into the middle of a wall (more than 48 px of it above his floor) while the game shows him whole: the Boy before the house front of `0x32`.
Sprites of the highest priority treat roofs like ground (birds). Where nothing was built, the game's picture decides. A sprite of the two
lowest priorities stays hidden where the game hides it.

**The Boy and the Dog are never lost.** Where something else hides a dot of theirs that the game shows, it shimmers through what stands before it, three parts of eight. A wall that
rises in 3D swallowed them where the flat picture shows them whole, and one no longer knew where one was. Only while less than about a sixth of them can be seen (`Shimmer`, 2026-12-28): behind a post or a
statue's neck one knows where they are, and there they shone through the stone. Behind what hides them in the game too they stay hidden.
**Nor do they shimmer through a statue when nothing at all of them is left to see** (2026-12-31, `SeenPast`): what one sees past on both sides, 24 pixels left and right of him over half of his height, is a narrow thing. He is behind
it and nowhere else, and comes out on either side. The beasts of `0x4C` let his face and hat through exactly where they covered him best. Behind a long wall he shimmers as before.

Only the picture is concerned: where one can walk is the game's own collision, untouched.

## 4. What the rule cannot know

`src/soe_maps3d_rough.inc` is one hand-written line per fact: a room or a rectangle in it, a kind, a number of pixels. It is far
cheaper than a real description. Such a line never changes a room that has a shape, except for its light (`Shine` `Window` `Slit` `Beam`).

| Kind | Meaning |
|---|---|
| `Tall` | walls go up to that many pixels instead of 96, cliffs outdoors too |
| `Drop` | what blocks the way is a hole: it falls that deep below the floor's edge |
| `Flat` | level ground at that height, whatever blocks the way. With `colours`: only where BG1 has these palettes (the gutters of `0x79`, floors between the blocks of a `Hall`) |
| `Low` | it lies that far below the floor: a swamp. With `colours`: only what has these palettes, a pit with upright edges ([terraces.md](terraces.md)) |
| `Face` | the whole rectangle is one upright front, its foot at the lower edge: a street of houses, a sky |
| `Hall` | rooms cut into one block of stone this deep: upright sides, hidden passages inside the wall ([halls.md](halls.md)) |
| `Slab` | in a hall a floor that floats: no sides, and the floor below goes on under it from its southern edge, in its shadow. How high: a `Flat` line or its stairs say so ([halls.md](halls.md)) |
| `Sky` | everything beyond the floors is far below, and floors have one level: towers drawn from the front |
| `Sparks` | everything lies level, whatever blocks the way, and bright yellow marks shine: the makers' test map. With a rectangle only that place, and no marks; a thicket in it rises all the same |
| `Window` | panes with daylight behind them; `v`: how far its beam goes into the room on each pixel down, in hundredths, 1000 more for clear air ([light.md](light.md)) |
| `Slit` | a castle's slit: the box of its niche, from the upper end of the opening to the front edge of the sill; the opening is in the middle, four dots wide; `colours`: how many rows the sill has; `v` as for a window ([light.md](light.md)) |
| `Lit` | no place but a floor tile that is painted lit below windows: its BG2 word (graphic, palette << 10), the word of the plain tile, and between which rows of the room (0, 0: everywhere) ([light.md](light.md)) |
| `Well` | a round opening in the ceiling: the place on the floor right below it |
| `Shine` `Beam` `Acid` `Blaze` | a lamp, display or heater; a lifting beam; a lake that glows green; ground that burns: the dark beside it (`v`), or with `colours` its lamps and how bright they are (`v`) ([light.md](light.md)). `Shine` with `colours` set says the opposite: nothing shines in this rectangle (the white claws and bubbles of `0x16` were taken for lamps), and what moves in it is no pool (the fans of `0x46`) |
| `Tree` | a tree in its palette, upright; with a number a wood in rows, below 0 a part of a crown's outline ([props.md](props.md)) |
| `Block` `Card` `Tube` `Ball` | a cuboid, an upright cutout, a round pipe, a globe ([props.md](props.md)) |
| `Rod` | only the shadow of something thin or round that is made of faces ([props.md](props.md)) |
| `Body` `Grate` | a part of a creature that rises from the water, a grating level above it ([props.md](props.md)) |
| `Shade` | the number of a dot (palette × 16 + colour) that is painted shade and nothing else: one plain grey on BG1 beside trees and rocks. It is left out, the room has shadows of its own; as a surface it was a grey plate. Inside a `Card` only the ring round the thing goes, for a body may use the same grey |
| `Picture` | left as the game draws it: no floor to stand a room on (a skyline, a waterfall) |
| `Heaven` | painted sky or a painted far country (over a whole room also that of `day` faces, [faces.md](faces.md)): it keeps its brightness, no lamp lights it, no shadow falls on it. Only the light: its shape other lines say. In a room of `Sky` whatever is light blue or white between the towers is that by itself. Of BG2 alone; with 1 as its number of BG1 too (`0x52`). Past the border the room goes on mirrored, and its sky with it |

**Trying a line** needs no build: `SOE_MAPS3D_ROUGH=<file>` reads a copy of `src/soe_maps3d_rough.inc` when the program starts, instead of the lines it was built with. Several people can try lines with one program.

**What forty rooms taught about lines** (2026-12-25, seven testers):

- The two that cured most: a `Face` over a whole front (temple, giant insect, pyramid, low rocks), and `Flat` for banks, planks and floors with fringed edges.
- `Flat` does not hold down small things: gravel, rails and stones rise again after it (`M3dPieces`). `Sparks` with a rectangle does, for it is applied last.
- `Flat` with a height lifts the blocked ground beside it as well. Look at the neighbours.
- The southern rim of a cave or hall stood as a stair with floor behind it: one `Flat` over everything south of the floor (`0x2E` `0x30` `0x5E` `0x60` `0x63` `0x64`), across the whole width, or stripes appear.
- The black outside may count as floor and then fights with the floor that goes on beneath the walls, in black squares: `Flat` at -2 (`0x00`).
- `Gap` with a number below 0 raises the painted top of a wall one can walk up to, without making it floor: battlements (`0x5D`).
- `Tree` with every palette of the drawing below the leaves in `colours`, or a scrap of it is taken for the plain ground behind the tree: a brown square (`0x6B`).
- Leaves some other room describes beat `Drop` and `Flat`. `Gap` presses BG2 down, `Post` with a row far in the north BG1 (the wood at the foot of `0x19`).
- A `Card` with a number up to 8 is drawn 2 pixels thick (6 gave candlesticks and chairs a comb on their upper edge), one with 9 or more has no thickness.
- A torch on a free block needs a `Block` of its own before the block's line, or its flame is lost.

`Giant`, `Shell`, `Leg`, `Limb` and `Tar` are in [giants.md](giants.md), those of a room with terraces in [terraces.md](terraces.md).

**The side of a house** nobody painted gets the clean front stone nearest to that corner: no door, no drain, no roof. Where a stall hides
it, the best front of the room does (`CleanRun`, `FindFront`). **Under an awning** BG2 shows the paving, not a copy of the cloth (`BelowRoof`).

## When a room is measured again

Finding all heights takes several frames ([speed.md](speed.md), 6). It happens when the room's grid or collision changes, and when one of its graphics is seen to move
for the first time, because then it may be a flame or water. Only graphics that the room's two maps show count (`WatchTiles`): the watch once took in the
characters' graphics too, and Bugmuck was measured 53 times in its first 400 frames. Late finds are gathered: a graphic somebody named (water, a flame) for 12 frames, one that merely moves for 12, 24, 48 and then 96 (`kGather`, `kPatience`), for each
measuring is a frame that comes late. `0x25` was measured 13 times in its first six seconds, now 9 times.

**Measured again, the room keeps what nobody saw change.** The game opens and shuts tiles without painting anything: the way of someone a script moves, a gate behind him. Taken at its word, floors fell,
walls became floor and halls changed their storey in the middle of a scene. So where the picture is the same, the collision word of the last measuring stays, unless the new one opens a way, or shuts one beside a cell
that was painted anew (a portcullis: [objects.md](../3d/objects.md)) (`M3dWorldUpdate`), and a place keeps the height most of its floor had (`KeepPlaces`). Both end when an eighth of the room is painted anew. `SOE_MAPS3D_LOG=1` says why a room was measured.

**People glide to a new floor**, 5 pixels a frame (`Stand` in `src/soe_maps3d.c`): over a sill the shape has and the picture has not, and when a room is measured under them. Whoever moved
24 pixels in one frame was put there and does not glide.

**What nobody sees can wait.** A script may change cells far away while someone walks. The room is measured again only when a changed cell comes within 48 pixels of the picture
(`later` in `M3dWorldUpdate`), and then once for all of them. Cells that are level floor already are not asked at all when a script opens them.

**The room on the screen, or not yet?** While a room is loaded, WRAM has the new map and VRAM still the old picture. The mod draws a room only when at least 90 % of the cells on screen are those of
its map (`GridIsShown`). Once shown, and until the screen goes dark, 40 % are enough: scripts repaint parts of a room in another order than the picture follows.

## A painted view behind the room

The word `$241F` is the game's camera mode; in mode 3 (the opening of the arena `0x1D`) BG2 goes at half BG1's speed: a town painted far behind. The room is BG1's there, so it follows BG1's scroll, and `far_x`, `far_y` say how far BG2 is ahead of it; the sheet of BG2 is painted with that added.
Until 2026-12-31 this mode was left to the flat picture and the room leapt into depth when the mode ended (frame 619 of the scene, now 109, the first of the fade-in). Three things belong together: the scroll; the test whether WRAM's grid is on screen, which takes two empty cells for equal whatever their
words say (two rows of them kept it at 86 %, 90 are asked); and the camera, which does not come near the Boy, who waits elsewhere (`Film.boy`). Checked with `scenes.mts record 1d-enter-1` and both openings: the camera falls steadily, nothing new found.

## Endless ground

**Why.** The desert `0x1B` has no end: whoever walks towards a border comes out at the other one. The game does it with a screen teleport of 1024 pixels in the middle of a step, a command only this
room uses. In 3D the ground was gone after the first one, and the black beyond the map could be seen before it.

**What the game does.** The step-on triggers lie at rows 33 and 103 and at columns 4 and 77. The map holds enough of the desert twice that the picture is the same after the jump: the copies lie 64 cells apart
from west to east, but only **63 rows from north to south, while the jump is 64**, and the game does not paint the screen again. So for a while up to a fifth of the cells on screen are not those of the map, and
the rule above took the room for one not loaded yet. `$22FC` counts the turns to the north: at 17 the borders let one through, and the real north with the pyramids follows; walking south at 0 leads out.
`$22FD` counts east and west.

**What the mod does** (`src/soe_maps3d_endless.c`, a line `Endless` in `soe_maps3d_rough.inc`). It builds a world 104 cells wide out of the map's own pieces, periodic in both directions, without the black
round it (`M3dEndlessCell`). Until the 17th turn the pieces with the pyramids are plain desert like the rest. `GoRound` moves everything that has a place by the same 1024 pixels in the frame of the jump: the camera's
glide, the lights, the footprints (`M3dSandMoved`). One walks for minutes and sees no seam.

**What a room's `shape.json` says goes round, too** (`M3dEndlessPlaces`). A description is written once, in the map's own coordinates. Whatever has its foot south of the line's first row (480) lies in the part that
repeats: it is placed at every whole number of turns that touches the world, up to nine times, faces, shapes, `gone` and `clean` alike. What has its foot north of it (the temples) is there once, and only
once the map has its real north. The copies share one paint. Before, a face stood at its one place or, while the ground went round, not at all: the oasis could not be a body.

## How much is drawn

Only the part of the net round the picture is drawn. Who stands high sees further, so this part grows with the camera's height, north and to both sides (`s_level` in `src/soe_maps3d.c`); from the pyramid's top the corners
were black before.

## Known faults

- Heights are a guess: a pit no line of §4 names rises like a wall, a table is a block, stairs are a ramp, curtains are wavy.
- Classes are a guess too: dark hedges can count as wall, a statue as half thing, half hanging. Floors reached only by a door or a
  jump lie at level 0. Things are not yet objects with a name (stool, candle, carpet): that is what [descriptions](../3d/README.md) are for.
- Castle walls with several storeys above each other (`0x6E`) bulge at the sides; torches there lean.
- Slopes are made of 4 px squares and look faceted where light grazes them.
- Rooms nobody described were looked at in one or two places each, not from end to end.

To look at one room: `node tools/renderer/lab.mts look <room>` (skill `maps3d`). To look at many: `node tools/renderer/shots.mts --rom <rom>` starts the game from checkpoints of a movie and writes the
game's picture beside the mod's to `out/renderer/shots/`.
