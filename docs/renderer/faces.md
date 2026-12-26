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

## How a face is said

In the room's `shape.json`, list `faces`; every number is a room pixel.

| Field | Meaning |
|---|---|
| `corners` | four times `[x, ground row, height]`, from the upper left one round to the lower left, **as one sees it from outside**. A point is drawn at picture row = ground row - height, so a drawn point fixes one of the two once the other is known |
| `paint` | a rectangle of the drawing. It is laid on at the size it was drawn, and repeated, mirrored each time, where the face is larger. Left out: the face shows what the game shows there |
| `fit` | `"stretch"`: the paint fills the face whatever its size (edges of bars, slices of a column). `"straight"`: repeated without the mirror |
| `layers` | where the paint is: `"1"`, `"2"` or `"12"`, BG1 before BG2 |
| `takes` | the dots it is painted from leave the sheets, so the drawing is not there twice |
| `casts` | its shadow, see below; without it none |

Beside `faces`:

| Field | Meaning |
|---|---|
| `gone` | `{ layers, at }`: dots that leave the sheets without a face, because faces show the thing elsewhere (both railings, the leaves over the wall) |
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

1. Measure one length that settles the depth: a ladder, a stair, the foot on the pavement. The rest follows from *row = ground row - height*.
2. Give a side the rows of its front: painted at its own size, a ledge meets itself at the corner.
3. Take the sheets' copy away (`takes`, `gone`), name the ground behind it (`clean`).
4. Look from both ends of the room, not only from the middle: a wrong depth shows only from the side.

## Traps

- **Gray places on BG1 are no paint.** The game adds BG1 as shade there; a face painted from it is gray. Paint it from `"2"`.
- **`takes` needs clean ground.** Without an `under` cell the sheet fills the hole from the cells beside it: gravel showed through the deck. If the sheet's copy
  lies in the very same place, leave `takes` out.
- **A face thinner than a node throws no shadow by itself.** Give the body one `solid` piece just below its top.
- **Flat mode shows none of it:** with Depth *None* no face is drawn and no dot is taken, the picture is the game's.

## Limits

3072 faces a room, 24 of them with `bars`; paint 512 pixels wide, 2048 rows together. More of either is an error of `shapes.mts`. No measurable cost where a room has none; the ship, with 322,
takes 3.2 ms a frame, the street 2.6, the mansion 2.5 (3x, one game at a time, 2026-12-26).
