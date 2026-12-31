# What changes in a room: its objects

**Why.** A gourd is opened, a gate goes up, a bridge comes down, a wall breaks, a rock sinks into the lava. For the game each of these is a **map object**: it has states, and to go from one to the next it puts other
tiles into the room's grid. The 3D room is made of those tiles, so every state is another room, and we had only ever looked at the first one. A wall that broke stayed as a hump with the floor's paint on it.

1748 objects lie in 110 of the 127 rooms: 1146 change the picture, 678 the ways, and many both. Together they have about 2300 states that differ from the first.

## How the game does it

An object has a list of states; between two of them lies a **stamp**, a rectangle of tiles of which some are turned into others. The same stamp leads there and back. Collision and picture belong to one tile, so both change at once.
In WRAM each object has a byte in three lists: `$7E107E` the state wanted, `$7E10CE` the state shown, `$7E111E` how long to wait. Once a frame the shown one goes one step towards the wanted one (`$90:A36D`). How the ROM holds it:
`<everscript>/docs/map-format/map_objects.md`.

## In the mod

`src/soe_maps3d_objects.c` reads the same lists: `w->changed` marks each cell that is not what it was in the first state, `M3dCleared` whether somebody walks there now.

| Rule | Why |
|---|---|
| Where one walks now, a line that says "an upright front stands here" (`kRoughFace`) and a shape's wall no longer hold | whoever wrote them saw the first state. The broken wall of `0x05` kept its height |
| What BG1 paints on such a place and not over people is the new ground | it counted as the top of the rock beside it (`0x4F`) |
| A thing of a description is gone where other tiles lie now, one walks over them, and no book of tiles calls them a thing (`M3dShapeRoom`) | the sand under the rocks of `0x06` is drawn over people, so the rule above left three blocks of sand standing |
| A script that shuts a way in an unchanged picture changes no shape, neither for whoever sees it nor for whoever comes in later: the shape goes by the way of the first state (`collision`), the debug view by the true one (`ways`) | what is shut and painted like a floor was taken for a raised thing. In `0x04` the paving stood up in folds, 77 high, for everybody who came back |
| How high the floors lie is reckoned on the ways of the first state, whatever is open now; what opened since lies as high as the floor it is walked to from (`M3dLevels`, `w->first`) | an open gate joins two places, and one of them rose or sank for whoever came back: half of `0x71` by 26, the shaft of `0x0D` by 60, away from lines and shapes that were written for the first state |
| A cell whose way shuts beside a cell with a new picture shuts too | a way that shuts behind somebody without a new picture is ignored on purpose, or rock would grow out of a floor. A portcullis does both at once: held back in half of its cells, it pulled the wall down 32 (`0x1E`) |
| A gourd, a pot, a chest is a body of its own in every state | a look nobody named is a piece of ground: name it ([props.md](../renderer/props.md)) |

## Look and measure

```sh
node tools/renderer/objects.mts <room>                   # every object and state: where, how many tiles, does it open or shut a way. From the ROM, at once
node tools/renderer/objects.mts check <room>             # brings the running game into every state and measures the body: 5 to 60 seconds
node tools/renderer/review.mts show <room> <x,y,w,h> --objects 12=1       # before and after: 2D, 3D, from the side. Judge by this
node tools/renderer/lab.mts look <room>@<x>,<y> --objects 12=1,13=2       # in the game's own light, the Boy beside it
```

`review.mts <room>` looks at the most important states by itself (those that open a way, and the last ones; `--objects 0` leaves it, `--objects 99` takes all). States far enough apart are changed in one run. Of each it takes three bodies: *before*, *right after* (somebody
stands in the room and sees it change), and *for whoever comes in later* (measured anew). Findings of the rule `object`:

| It says | Usually |
|---|---|
| new with it, …: a hole, a float, a fall, a smear | the new tiles have no shape, or a hand-made shape holds the old one |
| it opens a way, and a body … still stands on … of it | a description, a face or a traced body of the old wall |
| it opens a way, and no floor is drawn there | the ground was never described behind it |
| … high for whoever sees it change, … for whoever comes in later | the mod keeps something from before: the update in `M3dWorldUpdate`, a place's height (`KeepPlaces`). That all of a room lies higher does not count: nobody sees it |
| the room changes its shape … away from it | a general rule counts something over the whole room, or a floor lost its way to the rest |

**What counts as a way that opens:** a cell that was shut and is open now, by its own word, where somebody gets to. A coil that sinks in deep water changes the picture only.

**The game moves it back.** Some objects are held by a script of the room (a lamp that blinks, a boss). The check says so and does not judge them.

**Before you write a description,** list the objects of the room. What stands in a stamp's rectangle is said by a thing or a tile, never by a wall of `shape.json` alone; a bridge that comes down needs its floor in both states.
