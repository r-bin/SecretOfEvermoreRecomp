# Halls: rooms stamped into stone

**Why.** Many rooms of act 2 are cut out of one block of brick (the owner's picture of them): the stone goes up to the ceiling everywhere, only the rooms and passages
are missing, with upright sides and all nearly equally deep. The drawing shows only the walls that face us. The rest is black, and black says
nothing about a height, so the general rule made slopes and lost the hidden passages.

A line `Hall` in `src/soe_maps3d_rough.inc` names the area and the depth. Rooms: `0x24` (64 px), `0x29` and `0x2D` (104 px); the castle of act 3 `0x6E` `0x71` `0x72`, its cellars `0x73`, its houses `0x7D` (112 px), until 2027-01-01 the sewer `0x79` and the pipe maze `0x12`, now built by `sloped-walls.mts` (gutters and pipes are floors by `Flat` with colours; nothing that hangs down from the wall lifts them); the station of act 4
`0x00` `0x42` to `0x47` `0x49` (112 px) `0x54` `0x7E`. Since 2026-12-24 also the caves, castles, towers and huts `0x0E` `0x10` `0x14` `0x1E` (its northern door only; the rest is described) `0x2E` `0x30` `0x4A` `0x4B` `0x51` `0x5D` `0x5E` `0x5F` `0x60` `0x63` `0x64` `0x6F` `0x74` `0x77` `0x7A`.
One line made these rooms upright that were cloths before. **Not for** `0x07` `0x1A` (described instead: [panels.md](panels.md)) `0x25` `0x33` `0x35` `0x36` `0x59` `0x65` `0x68` `0x6B` `0x75`: there black is an abyss, or the wall is rock under open sky. Code: `src/soe_maps3d_hall.c`.

| Rule | Reason |
|---|---|
| Whatever is no floor and hangs together with at least 64 black nodes is stone, as high as the block | a pillar or an urn in the room is no part of it |
| The edge of the map counts as black | a wall that runs along it has none beside it, and leaned |
| Top and front stand on the same floor, the one before the wall | where the floor behind lies higher, the top jutted out over its own front, and each column got a side: saw teeth |
| A wall that runs north to south is painted as a thin line: that is the edge of the top (`Edges`) | taken for a wall that faces us it stood far in the south and left a black wedge |
| The block is a closed body, each column a profile over the depth ([sides.md](sides.md)) | sides compared row by row left slits and saw teeth |
| A small thing before a wall (up to 16 nodes wide, 8 deep: a bed, a pot, a chest) stays on the floor and does not move the wall above it (`Proud`), in a corner of the room too, and with a bucket of up to 5 nodes before the bed | the painted column goes up from its foot, so a slab of wall with half a window stood forward over every bed |
| A slim free thing on the upper layer (at most 5 nodes wide, at least 6 tall: a candlestick) keeps its own upright height, and the wall goes on behind it (`Slim`) | pressed onto the wall it bent where the floor ends, and its flame burned inside the wall (`0x60` `0x64` `0x6F`) |
| An open doorway does not end that search (`Doorway`) | the frame of a door stood 16 pixels further forward the moment the door opened (`0x46` `0x54`) |
| Nor does a gate, a `Card` at most one cell deep with floor behind it (`Open`) | the machines beside the laser gates of `0x7E` lost their lowest 16 rows |
| A machine with a display or heater in it (`Shine`) is one upright piece on one foot, whichever layer has its parts and however wide (`Machines`) | its screens were torn in two |
| What moves in or beside such a machine is no pool (`Machine` in `src/soe_maps3d_world.c`) | fans and pictures move, and moving things of that size were taken for water one can walk on. A machine without a display gets a `Shine` line that shines nothing (`colours` 1): in `0x46` the wall sprang back 128 pixels once its fans turned |
| A floor of fewer than 80 nodes is none | flames move, so their tile was taken for floor and cut holes into the stone |
| A pillar is one piece on one foot | several heights on one sheet buckle |
| A pillar's foot that BG1 covers, with floor one walks under on both sides, is floor (`HiddenFeet`) | nobody sees it; as stone it was a tooth between two gaps under the wall's top (`0x28`, before its shape was described) |
| A hidden passage is a floor like any other | one walks inside the wall, between two upright sides |
| The chasms between the halls are pieces of `Gap` ([terraces.md](terraces.md)), laid after the stone | no colour says where they end |
| South of a floor the ground goes on dark (`M3dHallGaps`) | otherwise one looks through a slit into nothing |
| Where the picture is black between that floor and the wall, it stays black there, and behind the wall too (`kM3dBlackNode`) | carpets and flagstones lay in the dark a second time, before every door sill of `0x71` |
| BG1 over a floor nobody sees, black itself or with one plain colour of BG2 below it, belongs to the block's top when raised stone lies south of it (`Crowns`) | the black above a pillar lay on the floor as a torn sheet (`0x71` `0x72`), a grating lay there a second time (`0x7E`). It is as high as the front right below it, not as the hall: a lower pillar had a slit before its head (`0x72`) |
| A side door leads through a wall that runs north to south: it is not that column's foot, the black top goes on over it (`TopGoesOn`), and the wall stands on its own floor, not on the way's (`sill`) | the wall broke off above every such door (`0x14` `0x71` `0x72` `0x77`). A short piece, less than half as high as the hall, is a parapet and ends there |
| A `Block` as high as the hall is a piece of its wall: no light gets over it, and south of a floor that floor goes on in front of it, too | the black of its top lay on the ground a second time, a grey plate in the light of the windows (`0x7D`) |
| Its `colours` is a doorway: so many rows from its foot are open wherever BG1 has no arch, and the painted floor stays on the ground (`0x7D`, 48 rows; the northern door of `0x12`, 64). The block is exactly as wide as the way | solid, it hid whoever walked from one house into the next |
| The wall's top beside a doorway in the south is drawn half over ground one can walk: a `Flat` as high as the hall holds that half up, too (`0x63`) | the rim fell to the floor there, and both side walls ran on as wooden spears |
| The water's edge is no wall (`Shores`): a blocked patch of at most 100 nodes, nothing drawn over it, water on one side and dry floor on the other, is as level as both | the game blocks a strip there so that nobody steps in: 200 low walls along the lake of `0x4B` |
| One blocked node in the middle of a floor is floor (`Specks`); one or two columns whose foot lies further south than that of both neighbours take theirs (`Splinter`) | the collision's rounding at a slant: a pole as high as the wall in `0x64` |
| Behind a slanted edge of the floor that BG1 covers, BG2's floor goes on (`FloorGoesOn`) | stone began in the middle of the floor there, with teeth along the edge |
| Stairs the collision does not know are a `Ramp` line, in a hall too: the steps climb that many pixels to the north, whoever walks on them climbs, the rails beside them go along (`M3dFlightRail`) | the great stairs of `0x5E` were a painted floor between two leaning boards |
| A `Gap` with a number above 0 is the wall below a balcony: it falls that far, then lies level; rubble on BG1 lies down there too | black, or thorns (`0x5E`) |
| What BG1 draws on a wall that is not the block's top shares its corners with BG2 (`Corner` in `src/soe_maps3d_world.c`) | a slit as thin as a dot at the border of a cell, floor shining through the rock of `0x7A` |
| With open floor on both sides, at most three cells away, a pillar stands free: there the floor goes on behind it, not the black | dark strips on the carpet of `0x71` |

## A room is a box

**The owner's rule** (2026-12-27): a room indoors is a cuboid, hollow. Its southern wall is **as high as its northern one**. The drawing shows it as a narrow strip, 16 to 32 pixels, because the artists looked down over it very steeply:
that strip is the wall's *top*, not a low front. Built as it is drawn, the room has a kerb in the south.

| Rule | Reason |
|---|---|
| The black round a room is often open to the collision though no way leads there. Black without a painted floor and without a cell that is stepped on is nowhere (`Nowhere`): it takes the room's usual level, and what borders on it is full height | taken for a floor it made the southern wall a front that rises 32 pixels out of the black |
| A hidden passage is black too, but leads to a floor or a door: it stays a way | |
| What BG1 paints over a way through a wall, a hatch, an arch, is one front with the wall on both its sides (`OverWays`) | measured from the way's own floor it stood back by as much as the hatch is deep |
| Two floors that a stepped-on cell joins are one place for the levels (`Doors` in `src/soe_maps3d_class.c`), but a thing that stands across an edge joins nothing | a plant over the podium's edge drew the whole laboratory up to it, and its stairs went 18, 2, 16 |
| A plate that floats is a `Slab` line: no sides, nothing holds it up, the floor below goes on in its shadow. Only its stairs touch the ground | the podium of `0x46`; the owner: "a free floating platform with stairs leading up to it" |

`node tools/renderer/boxes.mts` measures it: every indoor room's southern side against its northern wall. 2026-12-27: 67 rooms, 11 without a low side. Halls are nearly right by the rules above. **The worst are no halls yet:** the pyramid's maze `0x55` `0x56` (strip 4 for a wall of 94),
the wood of `0x48`, then `0x0F` `0x2A` `0x78` `0x6E` `0x0C` `0x11` `0x75` `0x57` `0x3E` `0x1E` `0x39` `0x23` `0x2C` `0x34` `0x17` `0x18`. Halls with places left: `0x4B` `0x71` `0x24` `0x12` `0x7D` `0x2D` `0x47` `0x30` `0x79` `0x0D` `0x29`. `0x35` `0x36` are clearings: no boxes. The caves of the volcano `0x3B` `0x3C` `0x3F` got their southern walls by [terraces.md](terraces.md) (*The southern wall*), `0x3E` in its `shape.json` (2026-12-30).
A way out, a balcony, a counter or a pit in the south is no fault. `0x51` got a torn rim of its floor from a `Hall` line at first; since the floor goes on behind a slanted edge (below) that line alone was enough. Try one again where it failed before.

**A floor full of things that block the way** (`0x49`: girders, pipes, machines). Do not name what lies on the ground. One `Flat` line makes the whole floor level, whatever blocks the way, and
only what really stands gets a line after it: three machines as `Block`, their pipes as `Tube` with the pipes' palettes, the lifting beam as `Beam`. 28 lines, and its jumps went from 19,661 to 523.
Later lines win, so the order is hall, floor, bodies.

**A room of faces with one door of the hall** (`0x1E`). Its wings, bench and hidden way are more than the rule can read, so the whole room is described (`shape.json`), 80 high as it is drawn, and the hall keeps only the door, which has two states.
A side wall is painted with the northern wall's own paint, dot for dot along the wall and twice as high (its lit lower half over the whole height): from above one sees it squeezed to a third, and rows of the drawn size run together into fibres. **Its southern wall is as high
as the northern one** and stands where a wall must stand whose top, 80 high, is drawn on the painted strip: 80 further south than the strip. So the strip is the wall's edge again, drawn where 2D draws it, black from there to the ceiling, and
its niches have side walls. Between the row where the way ends and the wall's foot one sees 64 pixels of floor that 2D hides, with the statues, jars and benches whole. A step in the drawing's place (until 2026-12-30) kept that floor hidden, but was a kerb
before a block, in two shades of black. **A hidden way inside a hall shows who walks there**, because the black top counts as ground (`FillBehind` in `src/soe_maps3d.c`); in `0x1E` that top is
faces and hides them as in 2D. Other halls with such a way are not looked up yet.

**The southern rim is seen where it is drawn.** Its top lies `high` rows north of its foot, so in a straight view the rim is right with the foot `high` rows south of the drawn rim. But what is H high
is drawn 600 / (600 - H) times as large, away from the middle of the picture. In the middle of a map that is nothing, for he stands near the middle; at the map's southern edge the camera stands still,
and the rim of a wall 94 high slides 15 to 20 dots south, out of the picture: floor goes on past the line that stops him (`0x2E` `0x30` `0x64`, 2026-12-31). So the foot moves north by (R - c) * H /
600, R the rim's drawn row, c the row in the middle of the picture when he stands there. Never the whole wall onto the collision's line: it would hide him. Test: the same place in 3D and with *Depth:
2D*, both with the collision shown.
That is the rough reckoning. The exact one (`seen` and `follows` in `out/renderer/rooms/walls.mts`; `0x2E` `0x30` `0x64`): the hall's level, 16, counts double, and x moves as y does. With `far = 600 - 2 (H - 16)` and v the row below the picture's middle, `p = v * far / (600 + v)`:
the foot stands at `c + p + H`, and at `x' = cx + (x - cx) * (far - p) / 600`. For H 94 that is up to 24 rows north and 25 dots inwards. The camera follows only when he is 56 beside its middle, 56 below it or 8 above it, so where the picture scrolls the rim is made for the mean, 24 above him.
He himself lies 8 to 16 dots lower against the room at the southern border than in 2D (the picture as a whole is shifted up there, him and the rim alike): a rim exactly on its row would hide more of him, so it goes up to 6 dots along with him.
One lid of black covers all that is no floor, cut along the walls' own upper edges: laid tile by tile it left needles, notches and slits.

**Furniture before a wall.** A crate, a shelf or a barrel is drawn into the wall's column, so the wall came forward to its front, in a spike as high as the room. Two lines: a `Card` in the thing's palette over the thing, and a
`Face` over the wall from its top down to *its own* foot row, behind the thing (`M3dBlockFace`). A table: a `Block`, and the `Face` above it. Never a `Block` in the middle of a wall: it flattens the wall and slants what stands beside it (`0x71`). `0x30` has eight of them.

**Rock is not always a wall** (`0x7A`). Where the drawing ends in the dark south or east of a path, that rock is the top of a cliff that falls away: lay it `Flat` at the path's height. As a wall it stood 72 high beside the path and its rim fell onto it in pieces. A cliff *between* two paths
is a `Flat` for its top and a `Face` for each piece of its front, 4 to 16 wide, each down to its own foot row. Row plus height must never shrink from north to south, or the sheet folds back and shows a line of what lies below. What falls over the edge, water or slime, belongs into the same `Face`.

**Behind a free pillar** BG2 often holds the wall it was copied from. The game never shows it; in 3D the pillar's top leans away and it would lie on the floor. `M3dHallBehind`
paints what BG1 hides wholly, and no open floor of the room has, like the nearest open floor (`beside`, as in described rooms), and also fills walkable non-black raised BG1 cover over empty BG2 void (`Empty2`) so south-wall gaps extend real floor instead of a black strip (`0x46`). Its marks are cleared for every room
(`M3dShapeRoom`): once a hall read those of the room before it, and black squares showed in the floor, but only when one came from the right room.

**The floor nobody saw** (`soe_maps3d_hidden.c`). A column hides the ground at its place, and the artists left it black there: in 3D a shaft beside every head. What is black, hidden by BG1
and up to three cells from open floor gets that floor. The nearest one in its row counts, or that of the row north or south of it if it is nearer there: beside a torch the next open floor in the row was a carpet (`0x72`).
**Free** (`M3dHiddenFree`) is such ground where the floor goes on north *and* south of the column within 14 cells, and the 8 pixels beside a wall's foot: there the rules that keep black black do not hold. Else a pillar stood on a black patch with a toothed edge.
Is there a floor painted under a column's head after all, it stays, but only if the same tile is an open floor within three cells: BG2 also keeps scraps of battlements there (`0x71`). A head on the ground's own layer hangs at the wall's top: a piece of floor is laid below it. A head whose foot row is
stone stands on the block's edge: it is a pillar seen from behind.

**The paint of the sides:** [sides.md](sides.md).
