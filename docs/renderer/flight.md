# The flights

The glider and the red ship fly over a flat picture, the SNES's Mode 7. With the mod [3D maps](../mods/maps3d.md) they fly over a landscape made from that same picture:
option *Flights over a landscape*, on by default. Steering, view, landing places and length are the game's; it knows nothing of it. To get into a flight at once, use the mod
[Flights](../mods/flights.md). Which room lies where on that world: everscript-vscode, `docs/map-format/world-map.md`.

| File | Does |
|---|---|
| `src/soe_maps3d_flight.c`, `.h` | camera, mesh, what hides what, haze |
| `src/soe_maps3d_land.c` | tiles into heights, sun and shadow |
| `src/soe_maps3d_marks.c` | castles, walls, arena, bug and the other landmarks |
| `src/soe_maps3d_ground.c` | the colour of every dot: land, water, stone |
| `src/soe_maps3d_sky.c`, `src/soe_maps3d_fire.c`, `src/soe_maps3d_craft.c` | the sky with its haze; flames and smoke; the machines and the little map |

`SOE_MAPS3D_FLIGHTS=plane` draws our camera's view of the bare map: the check that it is the game's.

## The camera

The game has two views. From above it turns and scales the whole map; there the matrix registers say everything. Behind the wings every line of the screen has its own
scale, and the engine's numbers give a plain perspective without any pitch:

- height above the ground 9972 / step map dots (`$B9`, 33 when high and 23 when low), its level at row 60 + line - 2304 / step (`$14B8`),
- focal length: the rows from that level to the map's centre, 183 at rest,
- heading: `$BB`, 256 to a turn. The picture on the screen is a field behind `$BB`, so it is read from the matrix.

So whatever lies at height 0 is drawn exactly where the game draws it. The game's horizon is no horizon: its plane stops where a band of haze begins, some 420 to
520 map dots away. Here the ground sinks with the fourth power of the distance so that it ends just there; nearby that is nothing, and the mountains behind come up from below.

**Leaning into a curve:** the game shears its sky by columns and leaves the ground level. Here the whole picture leans by the same angle.

## The land

The map has 128 x 128 tiles of 209 kinds, and each kind means one thing, so the shape is read from the tiles, dot by dot. Nothing of the art is stored.

- **Levels.** A cliff is painted dark at its rim and orange at its foot. Rims are held at 11 map dots, feet and the open sea at 0, and everything else relaxes between them
  like a sheet of rubber, coarse grid first. Plateaus stay level, and where a cliff ends its ground becomes a slope.
- **Mountains** rise with the distance from their outline, broken by ridges that wander. The crater is a cone with a pit of its own.
- **Woods** are a canopy with crowns, dunes and boulders as they are painted, huts and stalls rise from their outline as roofs do.
- **Lakes** are level; rivers follow the ground and fall where it falls.

The mesh is 32 pieces a side with four levels of detail that glide into each other. Heights shrink when the machine sinks low, so that it never flies through a tower.

## Landmarks

Found by the tiles they are drawn with: town walls with battlements, round and square towers, the two keeps, temples and palace, the arena with rows of
seats, the pyramid, the board on its rock, the well, the bridge, the bug in its tar with legs and horns. They are drawn from above on the map, so that
picture is their roof and their walls take one of its colours. All heights are ours. They stand higher than the map's scale allows, as they would on a painted map.

## Colours

A dot's colour is the game's map in today's CGRAM, and level ground in the sun has exactly that colour. So the evening skies of the last flights and every
fade come by themselves. Sun from the north-west, as the map is painted; shadows and dark corners once for the whole world. Far away the map is read from smaller copies of itself: what flickers in the game holds still.

**Water:** the sea is the game's blue without its dots, with long waves that catch the sun, the sky at a flat angle, and foam at the shore and where a river falls. Tar shines.

## Fires

The game marks its five landing places with four yellow dots. Here they burn, each within a ring of stones, and a thread of smoke stands over them that one can steer by from far away. The crater smokes too.

## The sky

The game's own picture of clouds, 512 dots around (tiles of 16 x 16), four dots for each step of the heading, so it goes round twice in a full turn. The colours it lacked are strewn as dots; they become the shade they meant.
The band of haze over the horizon, 64 sprites in the game, keeps its colours.

## The machines

They are the game's own sprites with all they do: flapping wings, exhaust, today's palette. Their picture lies on a body that bulges with the distance from its outline. It turns
and rolls with the steering, is lit by the world's sun and throws a shadow: in the view from above in its own outline. The little map stays flat, at the edge of a wide picture, its sheet added to what is behind it as in the game.

## Known limits

- The land is built when the first flight begins: one frame of about 0.3 s, in the dark before the picture fades in.
- A machine is seen from behind only: turned further than a few degrees it would show that it has no other side.
- Heights and forms are guesses from a small drawing. Whoever knows better writes it down: the ground's in `src/soe_maps3d_land.c`, *what a tile is*; a building's in `src/soe_maps3d_marks.c`.
