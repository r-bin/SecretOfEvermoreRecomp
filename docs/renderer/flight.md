# The flights

The glider and the red ship fly over a flat picture, the SNES's Mode 7. With the mod [3D maps](../mods/maps3d.md) they fly over a landscape made from that same picture:
option *Flights over a landscape*, on by default. Steering, view, landing places and length are the game's; it knows nothing of it. To get into a flight at once, use the mod
[Flights](../mods/flights.md). Which room lies where on that world: everscript-vscode, `docs/map-format/world-map.md`.

| File | Does |
|---|---|
| `src/soe_maps3d_flight.c`, `.h` | camera, mesh, what hides what, haze, edges |
| `src/soe_maps3d_land.c` | tiles into heights, outlines, river courses |
| `src/soe_maps3d_marks.c`, `src/soe_maps3d_town.c`, built with `src/soe_maps3d_mason.c` | landmarks; what people built; the shapes they are made of |
| `src/soe_maps3d_grove.c` | trees, bushes, boulders |
| `src/soe_maps3d_shade.c` | who sees the sun, how open a place is |
| `src/soe_maps3d_ground.c`, `src/soe_maps3d_sea.c`, `src/soe_maps3d_grain.c` | the colour of every dot: land, water, and patterns finer than the map |
| `src/soe_maps3d_sky.c`, `src/soe_maps3d_fire.c`, `src/soe_maps3d_gale.c` | sky and haze; flames, smoke, clouds; what flies past |
| `src/soe_maps3d_craft.c` | the game's sprites: the machines, their shadow, the little map |

`SOE_MAPS3D_FLIGHTS=plane` draws our camera's view of the bare map: the check that it is the game's.

## The camera

The game has two views. From above it turns and scales the whole map; there the matrix registers say everything. Behind the wings every line of the screen has its own
scale, and the engine's numbers give a plain perspective without any pitch:

- height above the ground 9972 / step map dots (`$B9`, 33 when high and 23 when low), its level at row 60 + line - 2304 / step (`$14B8`),
- focal length: the rows from that level to the map's centre, 183 at rest,
- heading: `$BB`, 256 to a turn. The picture on the screen is a field behind `$BB`, so it is read from the matrix.

So whatever lies at height 0 is drawn exactly where the game draws it. The game's horizon is no horizon: its plane stops where a band of haze begins, some 420 to
520 map dots away. Here the ground sinks with the fourth power of the distance so that it ends just there; nearby that is nothing, and the mountains behind come up from below.

**Never into the mesh:** the game flies 23 to 33 dots high, and mountains and keeps are higher than that. The camera stays 13 dots above whatever is below and a little
ahead of it, with a soft start, so it climbs over a ridge instead of through it. Over low land it is exactly the game's (`Lifted`).

**Leaning into a curve:** the game shears its sky by columns and leaves the ground level. Here the whole picture leans by the same angle.

## The land

The map has 128 x 128 tiles of 209 kinds, and each kind means one thing, so the shape is read from the tiles, dot by dot. Nothing of the art is stored.

- **Levels.** A cliff is painted dark at its rim and orange at its foot. Rims are held at 11 map dots, feet and the open sea at 0, and everything else relaxes between them
  like a sheet of rubber, coarse grid first. Plateaus stay level, and where a cliff ends its ground becomes a slope.
- **Mountains** rise with the distance from their outline, broken by ridges that wander. The crater is a cone with a pit of its own.
- **Woods** are ground like any other; the trees stand on it.
- **Lakes** are level; rivers follow the ground and fall where it falls.

The mesh is 32 pieces a side with four levels of detail that glide into each other. It is one sheet: the sea lies under all of it, so there is no hole anywhere.

## Trees

The map paints a wood as a green area. Here a tree stands on every fourth dot of it: broad ones in the jungle, pines in the north, palms by the water, a bush where a meadow has a
green dot, a boulder where one is drawn. Nobody placed them; it is dice, and always the same. Each is a small model of a few lumps, turned, stretched and tinted a little
differently, and stirs in the wind. Farther than some 170 dots the wood becomes a roof on the mesh with leaves drawn on it, and the trees shrink into that.

## Landmarks

Found by the tiles they are drawn with. **The drawing says where a thing is, how big, which way it lies and in which colours; what it looks like close by, and every height, is ours.**

- **What people built:** the map uses the same six little roofs for the jungle's huts, the houses below the castles and the market of Nobilia. Here each country builds in
  its own way: round thatched huts, houses with gables, booths under striped canvas, tents.
- **Castles, palace, temples, arena:** the outline on the map with storeys, battlements, roofs, windows (lit at night) and, for the arena, rows of seats.
- **The rest:** town walls and towers, the pyramid, the board on its rock (its pieces are ours, the map has none), the well, the bridge, the statue, the ship in the cliff,
  the great bug in its tar.

## Colours, grain

A dot's colour is the game's map in today's CGRAM, and level ground in the sun has exactly that colour. So the evening skies of the last flights and every
fade come by themselves. Far away the map is read from smaller copies of itself: what flickers in the game holds still.

A dot of the map is as wide as a tree, so near the camera it needs something in it. Ten grey patterns made at the start (earth, sand, rock, blocks, paving, shingles,
planks, thatch, leaves, plaster) make its colour lighter or darker and give it a slope for the light. Outlines between two kinds of ground run smoothly, frayed by the pattern.

Not every dot is worked out. First every second row; in the rows between, a dot takes the mean of those above and below if they show the same thing and are alike, open sea and plain sky always. Within a row the same holds for every second dot. Where neighbours differ, the dot is worked out: detail costs what it needs. At speed they may differ more.

## Light

All rays to the sun run the same way, so **one walk over the whole world traces all of them**: it carries along how high the shadow is, lets it sink with the ray and lifts it over what
stands there. Afterwards any place at any height knows its light by one look. The world is no ball with a night side; what one sees are the drop shadows of mountains, castles,
trees, drifting clouds and the machine. What lies between higher things gets less light from the sky (`M3dShadeOpen`).

*Drawn* (the default) has the sun in the north-west, as the map is painted. The other hours are the rooms' own: a low sun with long shadows, stars, a moon, lit windows.

## Water

- **The sea** is the game's blue with a long swell far out; near the shore the waves turn to it, rise, break and run up the beach. It mirrors the sky at a flat angle and glitters in the sun.
- **Rivers** run where the drawing has them go, from the hills to the sea: the course is found once, by the way to the mouth, and ripples and threads of foam go along with it,
  faster and white where it falls. Lakes lie still.
- **The bog** is black, slow and thick, with bubbles that swell and burst.

## Weather and speed

The weather and the hour are the mod's options for the rooms ([maps3d.md](../mods/maps3d.md)); which weather can come depends on the country below, and between two countries it eases over. With *Light* off there is none.

- Rain, snow, blown sand and the motes of plain air are points of the world. Each is drawn as the way it went, seen from us, since the last picture: so **speed shows by itself**.
- Below, now and then: whirls of dust and sand that rolls over the desert, mist over the swamp. Small clouds at our height go by.
- Snow lies where it is level, in the north; with the option *snow* everywhere. Rain makes the ground dark.

## Fires

The game marks its five landing places with four yellow dots. Here they burn, each within a ring of stones, and a thread of smoke stands over them that one can steer by from far away. The crater smokes too, over a pool of lava that shines by itself.

## The sky

The game's own picture of clouds, 512 dots around (tiles of 16 x 16), four dots for each step of the heading, so it goes round twice in a full turn. The colours it lacked are strewn as dots; they become the shade they meant.
The band of haze over the horizon, 64 sprites in the game, keeps its colours.

## The machines

They are the game's own sprites with all they do: flapping wings, exhaust, today's palette. **Nothing the game draws as a sprite is modelled or drawn anew**
([owner rules](../3d/owner-rules.md)). Their picture lies on a body that bulges with the distance from its outline; it turns and rolls with the steering, is lit by the world's
sun and hour, and throws a shadow: in the view from above in its own outline. The jets and the embers shine by themselves. Whoever else is in the air stays flat.

No squares: the drawing is doubled twice, and where two neighbours of a dot are the same and the other two are not, the corner between them becomes theirs. That makes slanted
lines smooth and invents no colour. The little map stays as it is, at the edge of a wide picture, its sheet added to what is behind it as in the game.

## Known limits

- The land is built when the first flight begins: one frame of about 0.3 s, in the dark before the picture fades in.
- A picture takes 10 to 12.5 ms at 1194 x 672 on a MacBook Air (M-series, no fan) with other programs running. Is it more than 9 for a while, neighbouring dots may differ more before each is worked out (`took`).
- A machine is seen from behind only: turned further than a few degrees it would show that it has no other side.
- Heights and forms are guesses from a small drawing. Whoever knows better writes it down: the ground's in `src/soe_maps3d_land.c`, *what a tile is*; a building's in `src/soe_maps3d_town.c` or `src/soe_maps3d_marks.c`.
