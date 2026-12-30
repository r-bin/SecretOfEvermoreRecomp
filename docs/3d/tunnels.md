# Over and under: tunnels, bridges, arches

**Why.** The game leads people over each other: a bridge with a way below it, a rock whose northern rim is painted over whoever walks behind it, a leg of the giant bug. In 2D that is a question of
who is drawn first. In 3D both must be true at once: whoever is on top needs a deck under his feet, whoever is beneath a floor and room for his head. Every tile of a room says how it is meant, so
nobody has to guess: a tunnel is found in the ROM alone, and the drawn body can be measured against it.

## What a tile says

A room is a grid of cells, 16 x 16 dots. Each has a **collision word**. These bits of it are about levels; the rules are the game's own routines, read in full (`$90:9DE8` may one enter, `$8F:A914` on
which level is one then, `$8F:C773` who is drawn first), and stand as code in [planes.mts](../../tools/renderer/review/planes.mts):

| Bits | Name | Means |
|---|---|---|
| 5 and 4 | plane, 0 to 3 | which level the cell lies on. Everybody has a level of his own, taken from the last cell that gave him one |
| 6 | pass through | open to whoever comes from **another** plane, and he keeps his own. This is a bridge, or the way below it: one cell, two people |
| 13 | always open | open whatever its form says, and whoever stands there may step on to the next lower plane from it: ropes, ladders, the ends of stairs |
| 12 | in front | what the room paints over people is painted over whoever is on the cell's own plane, too |
| 3 to 0 | form | open, shut, a slant, half a cell. It counts for people of the cell's own plane only |

- **Who enters:** the cell's plane is mine: its form decides. Another plane: shut, unless the cell passes me through. (One plane higher is open to me if the cell is *always open*; three higher, going round, if I come from such a cell.)
- **Who is on top:** of two people at one place **the one on the smaller plane number**. Plane 1 walks over plane 2. A person on a greater number than the cell's is drawn behind what the room paints over people.
- **A plane is no height.** Most rooms use plane 1 alone, at every height. Where two planes cross, their floors differ; where they do not (a rope, the rungs of a ladder, a hidden way) it is one floor and no tunnel.

## What a tunnel is

| Kind | Found by | The body needs |
|---|---|---|
| **over** | somebody gets to the place on two planes | the floor of the smaller number on top as a deck, the other's below it, 24 dots or more between them |
| **below** | one plane only, but the room is painted over whoever walks there, and the way comes out again on another side | a floor that goes through on one level, and nothing lower than 24 dots over it |

A stretch with one opening is no tunnel: the back of a wall, the foot of a tree, a cave's dark end. From the ROM alone (`tunnels.mts` without a room) there are 52 places of the first kind and 396 of the second.

**A tunnel in 2D is often none in 3D.** A picture's row is *ground row minus height*: a rock 48 high paints its northern rim 48 rows further up, over the sand behind it. In 3D that rim stands 48 further south, and whoever
walks behind it is simply behind it. Both walk on one picture row and stand 48 apart on the ground.

## In the mod

- Each plane has a floor of its own (`M3dWorldLevelOn`). On one plane the game's floor never ends at once; the sheets know one floor per place, so whoever passed beneath stood on the roof for a step. `src/soe_maps3d_tunnel.c`
  cuts each plane's floor where it tears and gives a piece that is only there because something else is painted over the place the height of the floor it is torn from.
- The game draws a person again where the room hides him, on the wrong side of a rock. Whether something hides him is asked of the body: a dot the game hides comes back unless something *higher than he stands* lies there (`Raised` in `src/soe_maps3d.c`).

## Look and measure

```sh
node tools/renderer/tunnels.mts                          # all rooms, from the ROM, two seconds
node tools/renderer/tunnels.mts <room>                   # each place, measured in the drawn body, and what is wrong with it
node tools/renderer/lab.mts look <room>@<x>,<y>,1 <room>@<x>,<y>,2      # the Boy on top, and beneath: one picture each
```

The second prints the third for each place. `review.mts <room>` holds the same as findings of the rule `tunnel`, together with `way` (the floor jumps under who walks) under the room's rule *carried*:

| It says | Usually |
|---|---|
| both stand on one level, though their floors lie apart beside it | the upper floor is missing: a bridge without a deck. Say its height with `stand`, or a line `kRoughLevel` |
| falls or leaps from … to … | the floor of that plane tears at the mouth. The two sides must meet |
| nothing carries the one on top | the deck lies at another height than the floor he walks on |
| no floor is drawn beneath | the ground ends under the bridge: it needs a floor that goes through (`floor` with `stand`, first, then the thing over it) |
| less than 24 pixels of room for a head | the thing over the way hangs too low: its foot is at the floor, or a roof is a solid block |

Someone put somewhere by hand must be told his plane and his cell: the game notes the cell in his record (+$3A) only when he walks, and draws him by it. `lab.mts look` does both.
