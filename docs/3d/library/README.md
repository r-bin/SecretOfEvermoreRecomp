# The library: every widget and every decoration

What stands in the game's rooms, one entry per *thing*, whatever room it is in: what it looks like, its colour, form and height in 3D, and the collision it should have. For whoever builds a room, repairs one or
makes a new one (owner, 2026-12-30).

| Page | Lists |
|---|---|
| [widgets.md](widgets.md) | what stands in a room and stops one: gourds, chests, tables, statues, columns, doors one opens, painted people |
| [decoration.md](decoration.md) | what adorns a room and stops nobody, or may be left out: hides on the floor, flowers, cracks, pennants |

Both are written by `node tools/renderer/library.mts` from three sources. Change the source, never the page.

| Source | Says |
|---|---|
| [tiles/](../tiles/README.md) | which graphics a thing is made of, material, form, what the game does with them, the rooms |
| [rooms/](../rooms/README.md) | where one stands, and its states |
| `widgets.json`, `decoration.json` here | what only an eye knows: colour, height, recommended collision, what stays when it is hidden, how it differs from its likes |

An entry, by the thing's name in `tiles/`; `also` names other things of `tiles/` that are pieces of the same whole, a palm's crown and its trunk:

```json
"common/gourd": {"name": "Gourd", "colour": "warm yellow, darker between the ribs; green leaves", "size": [32, 32, 24], "form": "ball",
  "collision": "solid", "covers": "its lower tile row; one walks behind the upper one", "states": ["full", "looted"], "hidden": "the ground of the room", "note": "never grows into a wall, looks the same in every room"}
```

- **colour**: in words, as one would tell a friend. No palettes and no measured values of the game's art in here.
- **size**: wide, deep, high in pixels, the body in 3D, not the drawing. A tile is 16.
- **collision**: `solid` (nobody walks through any of it), `foot` (only where it touches the ground; one walks behind and is hidden), `passable` (one walks over or through it), `hangs` (one walks beneath it), `wall` (set into a wall, which stops one).
- **hidden**: what one sees where it was. Of a tuft in the sand that is sand: only the grass is the thing.
- **What the game does and what we recommend can differ.** Where a chair can be walked through in the game, say so in `note`: the mod changes no collision, a new room should.
- **The program reads the collision of the widgets.** What is `solid` or `foot` there stands in every room as a widget, whole, also in a corner nobody gets to; after a change `node tools/renderer/tiles.mts index` and a build. Decoration on neither list becomes what the collision of its place says.

`node tools/renderer/library.mts missing [set]` names things of `tiles/` nobody has described yet. A thing found while reviewing a room goes in at once.
