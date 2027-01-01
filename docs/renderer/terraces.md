# Terraces: floors on different heights without stairs

Some rooms show cliffs, ramps and plateaus, and the game has no stairs there that would say how high each floor lies ([world.md §2](world.md)). The general rule then
puts every floor on one height and lets rocks swell into hills. For such rooms a person writes down the few facts the picture tells the eye, and
`src/soe_maps3d_terrace.c` does the rest. So far: the village `0x25`, the river `0x07`, the temple on its hill `0x69` (its path only),
and by colour (below) the volcano `0x3B` and Magmar's cave `0x3F`.

## The lines

In `src/soe_maps3d_rough.inc`, in room pixels:

| Line | Says |
|---|---|
| `kRoughCliff` | the room has terraces, and its cliffs are this tall |
| `kRoughLevel` | the floor at this point lies this high |
| `kRoughRamp`, `kRoughRampEast`, `kRoughRampWest` | this rectangle climbs so many pixels to the north, east or west |
| `kRoughLow` with 0 | rubble that blocks the way and is no cliff |
| `kRoughFlat` with a height | here everything is ground, on both layers: a river's stony bank, a bridge drawn on it. `kRoughLow` lets BG1 stand up, and stones buckled |
| `kRoughPost` with a row | what BG1 draws here stands upright on that row, whatever lies behind: a post before leaves, a rope between two posts. What is wider than tall throws no shadow |
| `kRoughGrass` | how many kinds of cells are grass one can cut (any room, with or without terraces) |

## What follows from them

1. **Floors.** Each level spreads from its point over everything one can walk to, and through ramps, which are entered only at their ends.
2. **Rims.** Where BG1 hides whoever walks there, a higher floor's edge hangs over a lower one: the spreading stops, and the ground below belongs to the lower
   floor. The collision word tells: bit 12 (a character is drawn before BG1) is off, or bit 6 (open to who comes from another plane) is on.
3. **Cliffs.** The wall stands upright on the floor south of it, up to the height of the cliffs; its top goes on level. Sideways it is steep.
4. **Rocks on their own** are as tall as the cliffs. Their tops are often painted on both layers, so BG2's copy rises with BG1's.
5. **Plants** (found by their greens) are no rock: they stand on the lower floor or slope gently between two.
   The floor hidden behind a rock's rim does not hold the rock down: once it did, and pillars sagged in the middle and shaded themselves with a dark band.
6. **Unpainted sides.** The game never drew a plateau's side or back, and with depth one sees them. They get the paint of the room's largest rock front,
   mirrored (`FindFace`, `SetAside`, `FaceSides`, as in the volcano). Before, they showed the floor's paint, stretched and dark: slabs that read as holes.
   A room without such a front (`0x25`, all earth and leaves) keeps the darkened floor.
7. **What nobody reaches is rock.** Tops of rocks are often painted like walked ground. A patch that is not joined to real floor (`OnlyReached`), and weeds
   in the middle of a slope, take the height of the rock round them; counted as floors they were pits.
8. **A gap under a rim** without a line of its own lies one cliff above the next floor south of it. Is it really floor, it needs a `kRoughLevel`. The mouth of a tunnel is one: the floor before it
   goes on inside. Without its line everybody who stepped out of the five mouths of `0x69` dropped 48 pixels.
9. **Far from every floor** a rock is as high as the nearest rock whose height is known, and one cliff above a floor that goes on behind its rim.

**Give two floors with a painted cliff between them two heights**, even where one never walks from one to the other. `0x4F` had its terrace and its beach both on 0: seen from the beach that
looked right, seen from the terrace the cliff was a ridge folded into boards. With the terrace a cliff's height up (96: measured from the rim to the foot in the drawing) the general rules above build it,
and nothing had to be described. When a floor is raised, the room's other lines go with it: the number of a `kRoughFlat` is the floor's height, so an old 0 digs a pit into the terrace. The number of a
`kRoughBlock` is the block's own height over its floor and stays; raised too, it stood before the ravine as a wall of 96 pixels.

**No floor is higher than its cliff is drawn tall.** Rim row to foot row, that is the height; a floor above it would hang over its own foot, and the rules let it down in steps. The eastern ledge of `0x4F` stood at 144 over a cliff of 96 to 110 rows:
its rim lay in pieces and the rock beside it was torn. At 112, with the rim sinking to 96 where the cliff is shortest (`Flat` strips, 4 lower every 12 rows), all of it closed. A ridge that rises in one step has a back nobody painted: let it climb in strips of 4, too.

## Storeys and shafts: halls without cliffs

A hall can have storeys the picture shows and no stairs join: the gallery of `0x24` over its chasm, `0x2D` over the hall below. Two lines say it (`Storeys`, `CutShafts`, `ShaftLevels` in `src/soe_maps3d_class.c`):

| Line | Says |
|---|---|
| `kRoughLevel` in a room without `kRoughCliff` | the whole place this point belongs to (all one walks to from there) lies so high. The point must be walkable |
| `kRoughGap` with a height | the shaft between two storeys. It parts them, though the game leaves the way down open for whoever falls. Its first row is floor still: a wall beside the shaft stands on that, not in the depth |

Who falls down a shaft sinks along its wall, row by row, instead of dropping a storey in one frame.

## By colour: the volcano

In a volcano nearly everything blocks the way: lava, its hardened crust, pipes, walls. Walking says little there, but each material has a palette of its
own. A line whose last number `colours` is set (bit 0: palette 0) speaks only of cells painted with these palettes:

| Line | Says |
|---|---|
| `kRoughLow` with 0 | this is level ground: lava, crust, pipes |
| `kRoughLow` with 1, in a room with cliffs | the same, and what BG1 paints in these colours is that ground's own rim: no wall, no mouth of a tunnel, no notch. Black that BG2 has there is where the ground ends (`kPlainFloor`). `0x3C` |
| `kRoughRock` | this is the top of a rock, as high as the cliffs; ramps and `kRoughLevel` rectangles say where it is not |
| `kRoughTall` | walls of these colours may go up so far: the wall at the back |
| `kRoughThing` | this stands upright by itself, its foot in the row the number names: Magmar |
| `kRoughPipe` | pipes one walks on: round, their middle so high over the ground, which goes on below them ([pipes.md](pipes.md#a-floor-of-pipes)) |
| `kRoughFoot` | the part of a `Thing` in this rectangle has its foot in this row; what lies between two such parts bends from one to the other: Magmar's legs |
| `kRoughRampNorthWest`, `kRoughRampNorthEast` | a path that climbs from the rectangle's opposite corner to the north-western or north-eastern one |
| `kRoughPlane` | who is on this collision plane walks so high, whatever rock lies over them; on a ramp only where the tile is open to both planes. Colours 0: who is on no plane (a script carries him) |
| `kRoughShade` | what BG1 paints in this one colour is a shadow on the ground. It is left out while the light throws its own |
| `kRoughRock` with a number | what is raised is only so thick: gutters, not walls. The ground goes on below (`Below`) |
| `kRoughLow` with more than 0, with cliffs more than 1 | a pit with upright edges, so deep: the lava pools of `0x3C`, full to 4 pixels below the rim |

| `kRoughPit` | a pit so deep whose northern wall is painted, in any room: BG2 has the wall and the floor in these colours, BG1 the rim over them. The wall stands on the rim's line, column by column (`WallDepth`); its western and eastern sides get the same paint (`PitWalls`). Whether a side is needed is asked where the ground lies above that piece of floor, one pit's depth further north in the drawing: asked in the same row, diagonal rims grew spikes |
| `kRoughCut` | a hole someone dug: an outline turned by 45 degrees between its northern and its southern corner, so deep, with walls of 90° (`M3dDug`). `0x2F` |
| `kRoughEdge` | a piece of the rim of a ravine, from west to east. South of it the wall falls one pixel per row into the dark, at most so deep, from the height of the floor behind the rim; that floor goes on up to the rim. On our side of the dark the ground is level again (`M3dRavine`); where a crown or grass hides the dark, it ends as in the nearest column of the line that shows it. `0x4F` |
| `kRoughRide` | a point of the way of a lift: in this row it hangs so high ([props.md](props.md#rides)) |
| `kRoughGap` | the same where the depth is painted nearly black and no colour tells its end: rectangles from north to south, each going on from what lies north of it. The wall falls at most so deep; 0 is a ledge down there (`M3dGaps`). `0x24` `0x29` `0x2D` |

All other colours are wall: upright from the ground south of it, up to the rock above it. `M3dPaints` reads the colours, `M3dPaintSheets` makes the heights.
Such a room has edges of 90°: its sheets are cut where neighbours differ by more than 10 pixels, the rock gets dark sides (`Sides`), and the ground goes
on behind it (`Under`), or one would look past its edge into nothing. `node tools/renderer/rooms/facts.mts <room>` lists a room's palettes.

Where BG2 is drawn before BG1 (its cell has the priority bit, BG1's has not), what BG1 paints there is only a light on what stands before it and says nothing
about its material: the bursts on the creature of `0x3F`. Read as rock or ground they tore its head open (`through` in `PaintNodes`).

What is round is painted round, so the paint gives the form of pipes and things: dark is their edge, the brightest line their middle (`Round`).
Walls that run north and south show the front of the largest wall in the room, mirrored (`FindFace`, `FaceSides`): the game never shows them.

**Tunnels.** The game keeps a plane for everyone (+$18 of the entity, bits 4 and 5), and a tile open to both planes leaves it as it was: that is how a bridge
and the tunnel below share a place. In the swamp `0x65` the wooden walkways are plane 1 and the grass below plane 2, long ladders included. In `0x3B` plane 1 is the rock's top and plane 2 the crust, so the Boy is drawn under the rock or on it (`M3dWorldLevelOn`), and a
lamp he carries through a tunnel lights nothing above it (`M3dLight.roof`). How such places are found in the ROM, what the body needs there and how it is measured: [tunnels.md](../3d/tunnels.md). The black mouths belong to the wall they are painted on, not to the floor (`M3dPaints`):
black tiles of BG1, or walkable ground between two walls where a character is drawn behind BG1. As floor they were black shafts between brown fronts.

A front painted too short for its rock is filled up with rock to the ground (`FaceSides`).

**The southern wall** (2026-12-30; the owner: walls always have their authentic size). `0x3B` `0x3C` `0x3F` had none: the black south of the floor was told as ground (`Low`), so a painted rim lay flat before a floor that
broke off. That rim is the *top* of the southern wall, as in a hall. So it is a `Rock` line in the wall's colours, as high as the wall at the back (a `kRoughLevel` rectangle where the room's cliffs are lower than that wall),
and everything beyond it is black at that height. Row = ground row - height, so the flat picture does not change, and nobody is hidden: a wall 72 high stands 72 rows further south than its paint.

- **What is seen now was never painted:** the ground between the old rim and the foot of the wall. It goes on from where BG2 itself ends (`Under`): rows folded there and back, of the same palette only, or a row of lava lay on the crust.
- **Side walls** are painted as a thin line, 4 to 12 wide, with black beside it. That is a wall's top as well: it stands up to 60 and has two upright sides (`Strip`, `StripSides`). Its top takes the paint of what lies outside
  (`Outside`), found as the room's commonest plain colour (`kM3dOutsideNode`): in `0x3F` that is a dim brown, not black.
- A way out in the south stays as low as its floor: a `Rock` line of its own before the others (`0x3B` 976..1024).

**A side follows the painted rim** (`Rim`, 2026-12-25). The artists drew a slope in steps of a few dots, and the net has a knot every four: each step's side stood behind the rim like the tooth of a
saw, brown against the lava. Now a side runs along the last dots that are painted rock (`solid`, 16 bits a node), row by row across the nodes and evened out over ten rows each way; where the rim ends it stays
where it is. In a room told by colour nothing of the rock is an animal, whatever other room's tile it shares (`Creatures`): the corner of a plateau had been cut out as an upright card, and lava shone through the slit.

## Bare rock

Grey rock on both layers, where neither walking nor a wall's colour of its own tells the plateau from its front: `0x59`, `0x5A`, `0x67` and the temple of `0x69`, whose moss keeps these rules. Its tops and cliffs are read off the paint and built from faces,
see [faces.md](faces.md#cliffs); in `0x59` `0x67` and the south-east of `0x5B` as [closed bodies on a ground plan](faces.md#closed-bodies-on-a-ground-plan). The rule of the first days (`soe_maps3d_stone.c`, light and dark nodes of 4 dots) is gone.

## Behind a rim

**Why.** The owner (2026-12-30): walking up, one does not stop where one sees the rock begin, "in most rooms". The game draws a rock south of the way so that its rim lies right behind him. In space the rim stands 48 high, and near the lower edge of the
picture one looks down steeper than the 45 degrees it was drawn for: behind an upright back a strip of ground opens that nobody can reach, 10 to 17 rows of it.

**The rule: the back is a slope**, from the line where he stops up to the rim, 45 degrees at most. It lies in the line of sight of the drawing, so the flat picture does not change, and it is painted with the rock's own top. Upright is a back only where nobody ever stands behind it.
The slopes of the general rules have always done this: the sheet climbs from the last free node to the rim. The strips were where a rock had been built from faces with an upright back.

| `node tools/renderer/ledges.mts` | strips in the south, before | after | walls in the north that begin late, after |
|---|---|---|---|
| `0x59` | 2460 of 3524 pixels | 228 of 3172 | 300 of 2704 (was 244) |
| `0x5B` | 420 of 1592 | 32 of 1600 | 236 of 1392 (was 236) |
| `0x67` | 384 of 2156 | 248 of 2024 | 148 of 2180 (was 136) |
| all 126 rooms | 30448 of 139844 | 27692 | 14264 of 136000 (was 14196) |

It counts, for every place where the way ends at something higher, the rows of ground too much one sees with him at the lower edge of the picture, the farthest the camera leaves him (more than 4 rows are a fault); and the walls north of him that begin more than 16 rows after the line where he stops.

**Not indoors.** 23,000 of what is left are halls (`0x12` `0x79` `0x48` first): the inner side of the southern wall. A room is a box (owner), and as a slope that wall would lean into it. What one sees there is floor before a wall, as in any room one looks into from above.
Left outdoors: `0x06` (its pyramid), `0x65`, `0x6C`, `0x3B`, `0x0A` (walls of houses and stalls).

## Grass one can cut

It blocks the way until it is cut, and so it became a hill. It is ground: only its leaves rise, up to 4 pixels. The cells are known by their place in the
room's list of cell kinds, where those of the grass come first. Rooms: `0x05` `0x07` `0x36` `0x38` `0x41` `0x5B` `0x69`.

## A new room

1. Look at the whole room (`tools/renderer/rooms/rooms.mts look`), decide which grounds are one floor and how tall the cliffs are in tiles.
2. Write the lines, build, and look with the grid on ([maps3d.md](../mods/maps3d.md)): a floor of the wrong height shows as a slope or a dark wall.
3. A floor that swallows its neighbour has a gap in its rim: put a ramp there, or name the neighbour's level.
4. A path that winds up a hill: add up the painted walls, 48 rows are one cliff. `0x69` has 0, 48, 96 and 144 for its path and 192 to 424 for the temple; where
   two steps meet in one wall it is painted twice as tall. Name every stretch of the path, not only the first.
5. A ramp beside a bank goes down in the same rows as the bank does. The one of `0x69` began 45 rows further south, and the difference stood there as a post.

## Taken for rock, and is none

- A rock's top is painted on both layers in the same palette. Earth under dark leaves is no such top (`M3dTerraceRims`).
- The game's painted shade (`Shade`) has an edge of the two colours before its own. The near edge belongs to the metal, its wall begins there;
  the far edge is shade (`M3dPaints`).
- Ground that goes on behind something raised (`Under`) ends where the ground is painted again, or one row is stretched over it as ribs.

## Known faults

- `0x25` (2026-12-29): four-tier layout (`0` / `32` / `48` / `80`) with horizontal ramp H1 (`kRoughRampWest 628,512,680,600,32`), pure-BG2 dirt swatch `[596,462,24,28]`, smoothed V1 ramp nodes (`0` V1 steps), per-side non-inversion quad check, second upper-plateau BFS clamped to `<= 80` (`0` tears), and `w->meant` bit `64` darkening hidden non-walkable BG2 beneath lifted canopy. Minor follow-ups: bright vanilla BG2 rim leaves at the south-east border (tour panel 7) and sharp `0 <-> 32` cliff lip at `570,542`.
- `0x07`: a thin dark hook on the sand at 390,390 and short ones at the bank; the rope sags a little beside the tuft at 345,48.
- `0x59` and `0x67` are in [judged.md](../3d/judged.md) and on their pages in [rooms/](../3d/rooms/README.md).
