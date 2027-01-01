# Furniture

Bookcase, table, chair, throne, crate, barrel (upright or lying) and banner, as bodies with a depth of their own. In 2D they are a few flat tiles; laid on the floor or stood up as one card they look like paper from every
side but the game's.

| | |
|---|---|
| **Bodies** | `tools/renderer/models/furniture.mts`: pure, knows no room and reads no ROM |
| **Who places them** | `tools/renderer/rooms/furnish.mts` finds them by their tiles in any room, and gives faces, what to clear and the clean floor below for the room's `shape.json` |
| **Which tile is which** | `mesh` in `docs/3d/tiles/`, all at once in [meshes.md](../3d/tiles/meshes.md), with the rooms that have them and those that still show cards |

## Sizes

A dot at row `v` of the drawing that is `z` high lies `v + z` south: the drawing gives every size.

| Body | Size |
|---|---|
| Crate | stands corner forward, 32 wide, 16 deep, 16 high |
| Barrel | 16 wide, 15 high, round; on its side it is a cylinder of radius 7 |
| Table | 16 high; with a cloth its sides are closed, without one it has legs and one sees the floor below |
| Chair | seat 8 high, back up to 24; a throne 32. Which way it looks is said by the tile |
| Bookcase | 16 high for each row of books, 16 deep |
| Banner | hangs a little before its wall, in folds |

## Small things are little pictures that stand

A bowl, a flask, a stone, a book (owner, 2026-12-31): too small for a body, and painted on the table they vanish from the side. `popUp` cuts them out of the drawing and stands them up; the table or floor below gets a clean piece of itself.
A large pile of rubble is a low mound (`heap`).

## What 2D hides is seen in 3D

Where a southern wall stands before a candlestick or a suit of armour, the game draws the upper half only. It is the **same widget** as the whole one (owner, 2026-12-31). `WHOLE` in `furnish.mts` says how many rows a whole one
has; the missing ones come from a whole one of the same room. This needs the floor to go on below it, so only rooms built by `castle.mts` do it yet.

## What went wrong

- **Floors are not at 0.** All of `0x71` lies at 26, the raised chambers of `0x72` at 18: furniture sank and the floor tore. Measure the level first.
- **Take the old card away.** A `kRoughCard` or `kRoughBlock` line of the same thing in `src/soe_maps3d_rough.inc` makes it stand there twice.
- **A dark corner is not a table.** At `0x71` 1568,496 the same tile is something else: say `leave`.
