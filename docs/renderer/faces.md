# Faces: modelled pieces

**Why.** A room's sheets ([world.md](world.md)) and panels ([panels.md](panels.md)) can only raise what the game shows: every dot of the drawing once, at some height.
Some things need more. A house seen from beside has a wall nobody drew, a gate has a thickness, an awning hangs in front of a wall that goes on behind it, a ship's hull goes round.
Before, the program bent the one drawing round the corner: the houses of the street `0x31` ended in slanting triangles.

A **face** is one piece of a real model: four corners in space, and the place of the drawing it is painted from. Code: `src/soe_maps3d_faces.c`.

| Room | Modelled |
|---|---|
| `0x31` `0x32` the street | houses as cuboids whose ledges run round the corner, awnings as pieces of their own, pavement with a curb, the cinema's board, sign, booth and pillars |
| `0x02` `0x03` the mansion's front | the stepped wall, buttresses, gate pillars, railing, and in `0x02` the gate, bar by bar |
| `0x68` the ship before the cliff | all of it: hull, stern and rudder, cabin, railings, mast with spar and crow's nest, props and cradle |
| `0x62` the show's yard | three wagons: roof, front, sides, chassis, wheels with a tread and planks, stairs with beams, pennants from roof to roof; the stage on its frames, with poles and stairs |
| `0x08` the square | the winged statue on its throne, from the drawing itself (`relief`), with its steps; both railings of each bridge |
| `0x08` `0x0A` `0x0B` `0x3A` `0x4C` `0x4E` `0x62` the city wall | every slanting buttress as a slab square to its wall; the openings of the side gates with a jamb, a lintel and a floor; in `0x0B` the front wall with battlements and iron spikes |
| `0x5D` the ruined court | all of its walls with battlements, rims and dark inner sides, both ways out, the two stone beasts (`relief`) |
| `0x1C` the arena | the balcony over the northern side: it steps out over every pair of columns, with a carved frieze and a dark underside |
| `0x4C` before the temple | four jets of water, from their holes in the slanting walls down into the canal |

## How a face is said

In the room's `shape.json`, list `faces`; every number is a room pixel.

| Field | Meaning |
|---|---|
| `corners` | four times `[x, ground row, height]`, from the upper left one round to the lower left, **as one sees it from outside**. A point is drawn at picture row = ground row - height, so a drawn point fixes one of the two once the other is known |
| `paint` | a rectangle of the drawing. It is laid on at the size it was drawn, and repeated, mirrored each time, where the face is larger. Left out: the face shows what the game shows there |
| `moved` | `[dx, dy]`, only without a paint: the face shows what the game draws at its own place, moved by that. For the hidden half of something of which the same drawing stands elsewhere: the far buttress has the paint of its twin |
| `fit` | `"stretch"`: the paint fills the face whatever its size (edges of bars, slices of a column). `"straight"`: repeated without the mirror |
| `layers` | where the paint is: `"1"`, `"2"` or `"12"`, BG1 before BG2 |
| `takes` | the dots it is painted from leave the sheets, so the drawing is not there twice |
| `casts` | its shadow, see below; without it none |

Beside `faces`:

| Field | Meaning |
|---|---|
| `gone` | `{ layers, at }`: dots that leave the sheets without a face, because faces show the thing elsewhere (both railings, the leaves over the wall). `poly` with four points instead of `at` where it is slanted |
| `clean` with `"under": true` | the ground behind a face: this cell of BG2 is drawn like that one, but only where a face took a dot away |
| `hollow` | `{ at, h }`: above `h` nothing in there is solid for the light; what stands higher hangs in the air. The ship stands on posts, and without it lay in its own shadow down to the beach |
| `sun` | the room has a sun. The program takes a drawing with much black for a night scene and lets nothing throw a shadow; the street and the mansion are black at their edges only |

## The light

The light sees a height map ([light.md](light.md)), and a face is too thin for it. So a face says what it is:

| `casts` | For | Effect |
|---|---|---|
| `"solid"` | roofs and tops of walls | stops light down to the ground |
| `"air"` | awnings, decks, roofs on posts | stops the sun, light passes below |
| `"bars"` | gates and railings | every ray looks up the dot it goes through: a hole lets it pass, so the ground behind the gate shows its grid. At most 24 in a room |

## Writing them

Nobody types hundreds of faces. A room with faces has a small program, `out/renderer/rooms/<room>/gen.mts` (on one machine only, like all descriptions), that writes `shape.json`
with the bodies of `tools/renderer/rooms/solids.mts`: `box`, `skin` (between two lines of points), `round`, `column`. What two rooms share lies one folder up: the wall with its gate, the cinema.

**A body from the drawing itself** (`relief`): for a statue, or whatever else is no cuboid. A function says for each dot how far south its surface lies; its height follows, so every dot keeps its place in the
picture and only gets a depth. Where the depth jumps, both sides end on what stands further south, and no gap opens.

**Something people walk on** is a face too: a deck, a flight of stairs. Say it in `shapes` twice, in this order: first the floor or ramp at its height with `"stand": true` (the people), then a floor at 0 for
layer `"1"` and for `"2"` (the sheets). So the edges are straight, and the ground goes on below.

1. Measure one length that settles the depth: a ladder, a stair, the foot on the pavement. The rest follows from *row = ground row - height*.
2. Give a side the rows of its front: painted at its own size, a ledge meets itself at the corner.
3. Take the sheets' copy away (`takes`, `gone`), name the ground behind it (`clean`).
4. Look from both ends of the room, not only from the middle: a wrong depth shows only from the side.

## Traps

- **Gray places on BG1 are no paint.** The game adds BG1 as shade there; a face painted from it is gray. Paint it from `"2"`.
- **`takes` needs clean ground.** Without an `under` cell the sheet fills the hole from the cells beside it: gravel showed through the deck. If the sheet's copy
  lies in the very same place, leave `takes` out.
- **The tile table knows the drawing.** Where a thing became faces, its tiles still have an entry that lifts the sheet: say the ground there for each layer by itself.
- **BG2 has scraps behind BG1** where a wall begins or ends. The game never shows them, a face that took BG1's dots away does: name the ground with `clean`.
- **A buttress on a terrace** is no slab from the ground (`0x7C`): the program for the city wall made it wrong, so that room keeps its old ones.
- **An old description pulls the sheet.** A thing that became faces must leave `things.json` and `shapes` too. The jets still stood there as cards, and the wall behind them was torn: `nodes` that jump under a face are the sign.
- **What a face took is gone for the other modules as well:** water and trees leave such dots alone. A new module that reads the tiles asks `M3dFaceTakes` first.
- **A face thinner than a node throws no shadow by itself.** Give the body one `solid` piece just below its top.
- **Flat mode shows none of it:** with Depth *None* no face is drawn and no dot is taken, the picture is the game's.

## Limits

3072 faces a room, 24 of them with `bars`; paint 512 pixels wide, 2048 rows together. More of either is an error of `shapes.mts`. No measurable cost where a room has none; the ship, with 322,
takes 3.2 ms a frame, the street 2.6, the mansion 2.5 (3x, one game at a time, 2026-12-26). The court `0x5D`, the largest so far with 439, takes 3.3, the yard of `0x62` with 318 takes 2.6.
