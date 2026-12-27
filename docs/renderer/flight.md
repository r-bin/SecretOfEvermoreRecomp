# The flights

The glider and the red ship fly over a flat picture, the SNES's Mode 7. With the mod [3D maps](../mods/maps3d.md) they fly over a landscape made from that same picture:
option *Flights over a landscape*, on by default. Steering, view, landing places and length are the game's; it knows nothing of it. To get into a flight at once, use the mod
[Flights](../mods/flights.md). Which room lies where on that world: everscript-vscode, `docs/map-format/world-map.md`.

| File | Does |
|---|---|
| `src/soe_maps3d_flight.c`, `.h` | camera, mesh, what hides what, haze, edges |
| `src/soe_maps3d_land.c` | tiles into heights, outlines, river courses |
| `src/soe_maps3d_rooms.c`, `src/soe_maps3d_cuts.c`, `.h` | any room's picture out of the player's ROM; which piece of which room every surface and every tree is painted with |
| `src/soe_maps3d_marks.c`, `src/soe_maps3d_town.c`, `src/soe_maps3d_homes.c`, `src/soe_maps3d_beasts.c`, built with `src/soe_maps3d_mason.c` | landmarks; towns and castles; Crustacia and the launching tower; the great bug and the stone dog; the shapes they are made of |
| `src/soe_maps3d_borrow.c` | the rooms' own 3D models, set up here smaller |
| `src/soe_maps3d_skin.c` | the colour of every dot of what stands on the land |
| `src/soe_maps3d_grove.c` | which country lies where; trees, bushes, boulders |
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

**Leaning into a curve:** the game shears its sky by columns and leaves the ground level. Here the whole picture leans by the same angle, **and the same way**. `$14C6` is
the lean, 0 to 30, level at 15. It grows while Up and **Left** are held and falls with Up and Right (`$80:CE35`); at 30 the table at `$80:E293` pushes the sky's left column down
by 30 rows and its right one by 1, so the horizon stands higher on the left and the machine leans left. The first two versions had the sign the wrong way round.

## The land

The map has 128 x 128 tiles of 209 kinds, and each kind means one thing, so the shape is read from the tiles, dot by dot. Nothing of the art is stored.

- **Levels.** Twelve tiles draw the cliffs: four straight ones and four corners of two tiles each. Which of its sides is the high one is written down for each (`RimOf`), so every cliff
  is closed from end to end. (Reading it from the paint, dark above and orange below, failed on the corners: their hatching runs across.) Rims are held at 9 map dots, feet and
  the open sea at 0, and everything else relaxes between them like a sheet of rubber, coarse grid first. Plateaus stay level.
- **Crustacia's cliff** is 15 high, because people live in it, and it goes on behind the ship: the map draws the ship over it.
- **Mountains** rise with the distance from their outline, broken by ridges that wander. The crater is a cone with a pit of its own.
- **Woods** are ground like any other; the trees stand on it.
- **Lakes** are level; rivers follow the ground and fall where it falls.
- **The river that has dried up** (`IsDry`). The river below the Halls of Collosia ends west of them, and from there the map has dark ground (tile `0x46`) going west, south and round the pyramid.
  It is the same river's bed: 2.6 dots deep, winding a little, floored with mud, stone along its banks, no tree in front of it. Elsewhere the same tile is a road.

The mesh is 32 pieces a side with four levels of detail that glide into each other. It is one sheet: the sea lies under all of it, so there is no hole anywhere.

## From the rooms

**The rule: the world looks as the rooms do, seen from above.** The map says where a thing is, the room says what it looks like. So nothing here is painted by us: when a flight
begins, `M3dCutsMake` decodes 28 rooms' pictures from the player's ROM and cuts a hundred pieces out of them. Git holds room numbers and coordinates only (`kPiece`).

- **Ground, rock, walls, roofs** are pieces that repeat. Each country has its own (`kSkin`), and its borders wind and fray.
- **Trees, bushes, stones, columns, the two kings on the chessboard** are cut out by the colours of their palette and stand as cards that always face us, as everything in the rooms does.
- **Whole pictures** hang over a body, so that seen from the south and above it looks as in its room: a point (x, row z, height h) of a room is painted at (x, z - h). What no
  room ever shows, a back or an underside, gets a stone or scales from the same place.
- **Models of the rooms** are borrowed where there are some: the pyramid, the ship, the Halls of Collosia, Ebon Keep's gate.
- **Colours of the day:** a piece follows the row of CGRAM it belongs to. 128 colours at `0x5555F` of the ROM are an ordinary day; what today's differ from them tints the piece.
  Rooms are drawn dark for a dark screen, so everything painted from them is lifted by one factor, `kM3dBright`.

## Trees

The map paints a wood as a green area. Here a tree stands on every fourth dot of it, of the kind its rooms have: palms and ferns in the jungle, olive ones in Antiqua, autumn leaves round Horace's
camp, plum ones in Gothica's west. A bush stands where a meadow has a green dot, a boulder where one is drawn. Nobody placed them; it is dice, and always the same.
They are cards at every distance, out to where the land ends, so **none ever appears**. The first two versions had models that turned into a roof of leaves 170 dots away, which one saw happen.

## Landmarks

Found by the tiles they are drawn with. The map says where a thing is and how big; each was compared with its room.

| Landmark | What the game shows, and what stands here |
|---|---|
| The great bug | Bugmuck `0x67`. A body of plates 890 dots long, round from side to side to the heights of the room's own model ([giants.md](giants.md)), the room's picture laid over it. Six legs as thick as a room, thorns round the knees, horns, jaws. Its head points north, as on the map |
| The stone dog | Nobilia's square `0x08`: a dog leaning forward on a throne, steps before it, the canal round it. A whole body from every side, its front the room's picture |
| The launching tower | Beside Ebon Keep's fire pit `0x39`: **no clock**, but the station the ship starts to Omnitopia from. A shaft of columns on a foot of its own beyond a wooden bridge, and high up the ringed mouth of the tube |
| Crustacia | `0x68`. **Nobody lives on the ground:** three doorways under tiled roofs on ledges in the cliff, ladders between them; the ship on its cradle, barrels and crates below. Two of them are drawn on the map; tile `0x77` is the ship's foot and no house |
| Gomi's tower | `0x37`: three towers of everything he found, storey on storey, tied with rope. The third shares its tile (`0x05`) with the stone dog |
| Pyramid | `0x06`: three terraces with stairs and porches, the room's own model; its north side is bricks |
| Halls of Collosia | `0x2B`: flights of steps, columns and carriers; cut off by the cliff behind them |
| Chessboard | `0x19`: ivory and ebony squares under grass, a hedge, and in two corners the two who play, on thrones. The room has no other pieces, so there are none |
| Castles | Ivor Tower pale with orange roofs, Ebon Keep dark, its gate with gargoyles |
| Towns | the six little roofs of the map are huts (`0x25`), stalls and flat houses (`0x0A`), pale houses, timbered ones (`0x7B`), cloths on poles (`0x2F`) |
| Arena, palace, well, bridge | `0x1D`, `0x0B`, `0x6C`, stone |

## Colours, grain

What the map paints still counts: it says which piece lies where, and part of its own colour lies over each. The evening skies of the last flights and every
fade come by themselves with CGRAM. Far away everything is read from smaller copies of itself: what flickers in the game holds still.

Five grey patterns made at the start (earth, sand, rock, thatch, plaster) say where outlines fray, how dunes lie, how lava and foam move.

Not every dot is worked out. First every second row; in the rows between, a dot takes the mean of those above and below if they show the same thing and are alike, open sea and plain sky always. Within a row the same holds for every second dot. Where neighbours differ, the dot is worked out: detail costs what it needs. At speed they may differ more.

## Light

All rays to the sun run the same way, so **one walk over the whole world traces all of them**: it carries along how high the shadow is, lets it sink with the ray and lifts it over what
stands there. Afterwards any place at any height knows its light by one look. The world is no ball with a night side; what one sees are the drop shadows of mountains, castles,
trees, drifting clouds and the machine. What lies between higher things gets less light from the sky (`M3dShadeOpen`).

*Drawn* (the default) has the sun in the north-west, as the map is painted. The other hours are the rooms' own: a low sun with long shadows, stars, a moon, lit windows.

## Water

- **The sea** has the ripples of the rooms' water in the map's blue, with a long swell far out; near the shore the waves turn to it, rise, break and run up the beach. It mirrors the sky at a flat angle and glitters in the sun.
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

The game's own picture of clouds, 512 dots around (tiles of 16 x 16), four dots for each step of the heading, so it goes round twice in a full turn. It is shown dot for dot, as crisp as the machine before it.
The band of haze over the horizon, 64 sprites in the game, keeps its colours.

## The machines

They are the game's own sprites with all they do: flapping wings, exhaust, today's palette. **Nothing the game draws as a sprite is modelled or drawn anew**
([owner rules](../3d/owner-rules.md)). Their picture lies on a body that bulges with the distance from its outline; it turns and rolls with the steering, is lit by the world's
sun and hour, and throws a shadow: in the view from above in its own outline. The jets and the embers shine by themselves. Whoever else is in the air stays flat.

No squares: the drawing is doubled twice, and where two neighbours of a dot are the same and the other two are not, the corner between them becomes theirs. That makes slanted
lines smooth and invents no colour. The little map stays as it is, at the edge of a wide picture, its sheet added to what is behind it as in the game.

## Known limits

- The land is built and the rooms are decoded when the first flight begins: one frame of 0.2 to 0.35 s, in the dark before the picture fades in.
- A picture takes 5 to 6 ms at 1194 x 672 on a MacBook Air (M-series, no fan) with other programs running. Is it more than 9 for a while, neighbouring dots may differ more before each is worked out (`took`).
- A machine is seen from behind only: turned further than a few degrees it would show that it has no other side.
- Heights are guesses. Whoever knows better writes it down: the ground's in `src/soe_maps3d_land.c`, *what a tile is*; a building's in its file above.
- A tree is a card: from straight above one would see that it has no depth. The game's flights never look down that steeply.
