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
- **Ground below** a pipe was often never painted: BG2 has water there, metal of another pipe, one black colour, or a square of lava in the middle of the crust, for in the game nobody sees it. From the
  side one does. So what is no ground is taken from the nearest shown cell (`Leftover`): below a pipe that hangs from ground lower than it, beside one in the floor from the floor, never from rock. What is
  ground stays as the artist painted it, his shadows too; only below one that hangs, and where the game shows nothing of it, it must also have the colours of the nearest shown ground, for there lay the
  squares of lava.
- **The sides of a mouth** are on BG2, before the water that runs in, and BG1 has nothing there. They are metal, not the ground below.

## A whole pipe is a tube

It is a shell round its whole length (`Whole`) with a ring at each open end, and it is **hollow** (`Hollow`): behind the ring the trough goes on with its water, with a vault over it as wide as the trough, so
that the metal is as thick as the painted ring. The owner's reason: *one can see the Boy passing*. The game paints a mouth black, so the inside borrows the paint of the half pipe that runs into it, less and
less lit over 32 dots (`Dusk`), and ends in black 48 dots in. A disc of black right behind the ring, as it was before, cut off whoever stood in the mouth.

The Boy inside is hidden by what the *game* says, not by the shell: his dots are drawn where 2D shows him, and the pipes' dots count as ground for him. So a mouth never cuts him, whatever the camera does.
The other way round as well: elsewhere someone the game hides is shown when he stands on something high, for with depth he is no longer behind what hid him. Where a whole pipe is painted that is wrong
(`M3dGutterHides`): the legs of whoever left one northwards lay over its round back.

**Two side by side** (`0x3E`, three times) lie 32 dots apart, so a whole pipe is 16 wide to each side of its middle: they touch and leave no gap. The game paints the southern one over the lower part of the
northern one. Read by its row, that part got the other one's top: a flat strip with a black line. So there (`Twin`) the northern one repeats what lies above, in the shade, and between them is no flange.

## Every end is joined to something

| End | What happens |
|---|---|
| a whole pipe begins | the half pipe runs into its ring, and on inside it |
| a basin | its rim is open there, and water falls from the end |
| the room's edge | it runs on 96 dots, with its own last paint folded there and back |
| rock or wall higher than the flange | it goes on two cells into it, dimming |
| broken off in the floor | a closed end |

**Where two cross** there is no room for a real answer: both are painted at one height, and a whole pipe below the half pipe would have to bend. It did (an inverted siphon, 2026-12-28), and the owner
called it awful: the bend is nowhere in the game's picture. His rule: *cheat, and go straight through the half pipe*. So the whole pipe runs on at its own height as far as the half pipe, is not there inside
it, and goes on behind it (`Tube.cut`); the half pipe stays whole. Three things make it look right:

- **The cut leans** (`CutAt`). A whole pipe rises 17 above the flange it meets. Cut off upright it would lie over the water on one side and show a hole on the other. So its upper half ends on the
  plane through the eye and the flange's edge: from there it goes straight on below the flange, as painted. The eye moves, so these few triangles are made anew for each picture (`M3dGuttersAim`).
  The lower half ends at the trough's round outside.
- **The paint** goes from edge to edge however far the cut leans. South of the half pipe the game first paints that one's front, 8 dots, which are skipped. North of it the whole pipe is on BG2, below the
  flange on BG1.
- **Whoever wades through** is hidden inside the whole pipe and seen in the half pipe, by the game's own rule.

Looking for the other end steps over the flange of the pipe it goes through: there the whole one is painted on BG2, and stopping at it left two stubs and a flat slab between them (`FindTubes`).

## Out of a wall

The great pipes of `0x12`, `0x79` and `0x74` come out of a wall, and one can walk into some of them. The whole half is painted on the wall and over its top, a short trough goes on before it, and a rounded lip ends it
(`FromWalls`, known by the `lip` tile). The wall behind is made whole from the cells beside it. The pipe hangs 32 to 48 above the floor: as high as its painting reaches down the wall. A wet one pours
(`M3dPipeFall`). Whoever walks in climbs a short invisible way to its bed instead of leaping 24 dots.
Its ring stands so close before the wall that there is no room for its inside: one looked through the ring at stone. So whatever lies behind the wall is pushed towards the eye onto a plane 4 before it, a dot
nearer for each dot higher, which looks the same from the south (`BeforeWall`). A wet one is dark 10 dots sooner, for the game shows its water before black there.
A pipe with others joined to it belongs to a net and comes out of no wall: one in `0x3D` that runs into a basin has the same lip, and was raised to 80, with a wall of water at its junction.

## Walking in one

The game knows only rows of the picture. The near side of a pipe that runs east is hidden behind its flange, so between two rows lies its whole depth: whoever walked out sprang up 12 dots. In a bed the way
therefore climbs early, four dots a node, to whatever one may walk on beside it (`Ramps`); it is a little above the metal there and never below it.

## The dark in a mouth

Every tube ends in real black, 48 dots in, or before that at a crossing or halfway to its other mouth. Its paint is a black square below the pipes' own sheet (`kM3dPipeDark`), because the light asks for
the paint only: a disc of rust with a dark corner value was black in the review's pictures and bright rust in the game. The sheet covers a window that moves over large rooms; what an older window left is
cleared, or fine lines of old paint show in a black fade. The vertices carry the dusk before it, and the pipes' mesh says so (`M3dMesh.lit`): elsewhere indoors these values are left to the lamps.

The first cell south of a mouth is painted dark in the game, as the shade of a pipe that was drawn as a black hole. With a hollow pipe it is a black bar across the water, so that piece reads its paint from
where the dark ends (`Bed.clean`).

## Basins

A rim with round corners as wide as a flange, a wall down to the rock outside, a wall down into the dark inside, and falling water below each wet end. Where a pipe passes the rim there is none.

## Checks

`node tools/renderer/review.mts <room ...>`: for a named form the height that counts as floor is its flange, and its paint is compared by the mean colour of 8x8 dots, for a curve moves single dots by one.
`review.mts show <room> <x,y,w,h>` shows it from the sides. What to look for: a seam between two cells, a mouth one can see past, a pipe that floats above its floor.

**The reviewer was right.** It said of eight places in `0x3D` that a whole pipe "lies level here"; I took that for a dive below a crossing and wrote an exception. It was the slab named above. A finding that
needs an exception in the tool is looked at from the side first.

Known and left: `0x7A`'s slime falls over the terrace in steps; one that runs east is 11 dots less high than painted.
