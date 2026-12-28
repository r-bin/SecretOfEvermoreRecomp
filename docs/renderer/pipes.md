# Pipes and basins

**Why.** The sewers, the castle's cellar and the volcano carry water in half pipes. The mod made boxes of them, floors, or steps, another thing in every room, with gaps where two met. The owner's picture of
one: a pipe cut in half along its length, round below as well, as thin as sheet metal, with a flat riveted strip on each side, *so that two halves could be screwed together*. "It is not a cuboid", and it
carries water, *so there can be no gaps*. A drawing is the same thing in every room, so this is one shape for the whole game, and no room is named in the code.

Code: `src/soe_maps3d_gutter.c` (pipes), `src/soe_maps3d_basin.c` (basins and falling water). Rooms: `0x3D` (green, high over lava), `0x3E` (green, in the floor), `0x12`, `0x79` (rusty, in the floor),
`0x74`, `0x7A`, `0x13` (short pieces). `0x75`'s giant pipes are bodies of their own ([giants.md](giants.md)).

## What is a pipe

By its drawing: [forms.json](../../tools/renderer/review/forms.json) lists the tiles as hashes, and `node tools/renderer/review.mts is ...` adds to it and writes the C table `src/soe_maps3d_forms.inc`.

| Property | Means |
|---|---|
| `half pipe`, all tiles | flanges and bed, three cells wide |
| of these `bed` | the middle cell. Beds that touch are the pipe's middle line; which sides go on says whether it is straight, a bend, a crossing or an end |
| of these `lip` | the rounded end of one that comes out of a wall |
| `whole pipe` | two halves screwed together |
| `basin`, `corners` | the ring round a black hole; its corners say how large it is |

A new room with these drawings needs nothing. A new *drawing* of a pipe needs `is`; an unknown tile in the middle of a pipe shows as a gap.

## The shape

In dots, from the corner of its three by three cells. One that runs east is drawn narrower than one that runs north.

| | North-south | East-west |
|---|---|---|
| Middle | 24 east | 20 south |
| Half its width inside the flanges | 16 | 12 |
| Flange | 8 wide, level | 8 wide, level |
| Depth | 14, the water 9.5 below the flange | the same |
| Metal | 2 thick: the outside is round as well | the same |

- **Every piece from the two profiles.** Straight, bend, crossing and end take, in each quarter, the profile of the arm that goes there; at a crossing the deeper one, so one trough is cut into the other.
- **Height.** All cells of one connected pipe have one height. Over a drop of more than 20 it hangs, with the ground going on below. In the floor its flange is level with the *floor one walks on beside it*,
  counted over the whole pipe. (Counting any neighbour took the foot of the wall for the floor.)
- **In the floor** a strip of the floor's own paint, from as high as the floor lies there, closes the seam at the flange and round an open end (`Strip`), and the outer edge goes down as deep as the pipe: no light comes through from below.
- **Paint** is the game's own dots, read where the shape says they lie (row = ground row - height). The bed's far side is steep and gets few rows; that is the game's perspective, not a fault.
- **Water** is on BG2 and the metal over it half transparent (colour math), so a wet bed has both. Water is told by its priority: BG2 with it, over BG1 without (`WaterIn`).
  Whatever else lies on BG2 behind a pipe is the floor: taken for water, it ran out of `0x12`'s great pipe as a sheet of paving.
- **Ground below** a hanging pipe was never painted, or shows water: it is taken from the nearest cell of the same ground (`Leftover`).

## Every end is joined to something

| End | What happens |
|---|---|
| a whole pipe begins | the half pipe runs into its ring; the ring is dark behind |
| a basin | its rim is open there, and water falls from the end |
| the room's edge | it runs on 96 dots, with its own last paint folded there and back |
| rock or wall higher than the flange | it goes on two cells into it, dimming |
| broken off in the floor | a closed end |

**Where two cross** (nobody had a good answer; this is what engineers build, an inverted siphon): the lower one is a closed whole pipe. It bends down before the other, passes below it with 12 dots of air, and comes
up again behind it. So neither has a gap, and the water could really flow. The game draws the lower one as if both were at one height, so beside a crossing its picture and ours differ by the bend.
The search for the other end steps over the flange of the upper pipe: there the lower one is painted on BG2, and stopping at it left two stubs and a flat slab between them (`FindTubes`).

## Out of a wall

The great pipes of `0x12`, `0x79` and `0x74` come out of a wall, and one can walk into some of them. The whole half is painted on the wall and over its top, a short trough goes on before it, and a rounded lip ends it
(`FromWalls`, known by the `lip` tile). The wall behind is made whole from the cells beside it. The pipe hangs 32 to 48 above the floor: as high as its painting reaches down the wall. A wet one pours
(`M3dPipeFall`). Whoever walks in climbs a short invisible way to its bed instead of leaping 24 dots.

## Walking in one

The game knows only rows of the picture. The near side of a pipe that runs east is hidden behind its flange, so between two rows lies its whole depth: whoever walked out sprang up 12 dots. In a bed the way
therefore climbs early, four dots a node, to whatever one may walk on beside it (`Ramps`); it is a little above the metal there and never below it.

## The dark in a mouth

A disc of real black closes the depth of every mouth. Its paint is a black square below the pipes' own sheet (`kM3dPipeDark`), because the light asks for the paint only: a disc of rust with a dark corner value was
black in the review's pictures and bright rust in the game. The sheet covers a window that moves over large rooms; what an older window left is cleared, or fine lines of old paint show in a black fade.

## Basins

A rim with round corners as wide as a flange, a wall down to the rock outside, a wall down into the dark inside, and falling water below each wet end. Where a pipe passes the rim there is none.

## Checks

`node tools/renderer/review.mts <room ...>`: for a named form the height that counts as floor is its flange, and its paint is compared by the mean colour of 8x8 dots, for a curve moves single dots by one.
`review.mts show <room> <x,y,w,h>` shows it from the sides. What to look for: a seam between two cells, a mouth one can see past, a pipe that floats above its floor.

**The reviewer was right.** It said of eight places in `0x3D` that a whole pipe "lies level here"; I took that for a dive below a crossing and wrote an exception. It was the slab named above. A finding that
needs an exception in the tool is looked at from the side first.

Known and left: `0x7A`'s slime falls over the terrace in steps; one that runs east is 11 dots less high than painted.
