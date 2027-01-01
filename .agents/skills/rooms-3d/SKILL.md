---
name: rooms-3d
description: Describe rooms of the game for the 3D maps mod, a batch at a time, with the agents map-separator, map-modeller and map-3d-judge. Use to add a room, repair one, or go on with the next.
---

# Skill: describing rooms

A description says what each part of a room is and how high it stands. Two files per room in `out/renderer/rooms/<room>/`: `things.json` (the five classes,
[classes.md](../../../docs/3d/classes.md)) and `shape.json` (floors, walls, roofs, [shape-language.md](../../../docs/3d/shape-language.md)).
They are traced from the game's maps, so they stay on **one machine**, out of git; two generated tables carry them into the game. What a room is, in words and with coordinates, is public: `docs/3d/rooms/<room>/`
(owner, 2026-12-30). So is what each drawing is: [docs/3d/tiles/](../../../docs/3d/tiles/README.md). No picture, map or tile of the game in either.

`<everscript>` below is a built everscript-vscode checkout.

## A batch: three rooms

1. **Choose.** `node tools/renderer/rooms/rooms.mts status`, then *Next* in [progress.md](../../../docs/3d/progress.md): what the owner is
   playing first, then the rooms that explain the most tiles. Take rooms that share drawings together.
2. **Pictures.** `node tools/renderer/rooms/rooms.mts look <room ...> --from <everscript>`. It lists what other rooms already described: paste it.
   Then what the game itself knows: `node tools/renderer/tunnels.mts <room>` (who walks over whom), `objects.mts <room>` (which tiles a gate, a bridge, a wall turns into), `tiles.mts <room>@<x>,<y>,<w>,<h>` (what each
   drawing is and how it has to stand). Give all three to the personas: they need not guess what is written down.
3. **Separate.** Persona `map-separator`, one per room (large rooms alone). Give it the room, the owner's rules that apply, and the names of known things.
4. **Judge.** Persona `map-3d-judge`, always a fresh one. Fails go back to the separator with its list, twice at most.
5. **Model.** Persona `map-modeller`, then `rooms.mts build` and open `player.png` and `model-<part>.png` yourself.
6. **Tables.** In this order; read the diff: a line that vanished is a room that got worse.
   ```sh
   node tools/renderer/rooms/tiles.mts --from <everscript> --write     # also names drawings that two rooms describe differently
   node tools/renderer/rooms/shapes.mts --from <everscript>
   node tools/renderer/lab.mts build
   ```
7. **In the game.** `lab.mts go`, `look` (three to five places per room: each floor, each house from behind, each shore) and `flat`: skill `maps3d` §3-4.
   Then `node tools/renderer/passages.mts <room>`, `tunnels.mts <room>` (the Boy on top and beneath), `objects.mts check <room>` (every state of every object) and, indoors, `boxes.mts <room>`; a room of a recorded scene also `scenes.mts record`.
   Repair the description by hand where it is a few numbers; do not send an agent for them.
8. **Finish.** `rooms.mts archive <topic> <room ...>`, rows in [progress.md](../../../docs/3d/progress.md), commit the two `.inc` files with the docs,
   push, `lab.mts play`.

A batch costs about a quarter million tokens per room for all agents. Say so before starting many, and stop between batches, not inside one.

## What decides whether a room looks right

The owner drew these; the full list with places is [owner-rules.md](../../../docs/3d/owner-rules.md), the recipes with numbers are in the shape language.

- **What the place is stands in its folder,** [docs/3d/rooms/](../../../docs/3d/rooms/README.md)`<room>`: read it first, write there what you learn (then `node tools/renderer/rooms/pages.mts`). Its biome brings the rules it must keep: [biomes.md](../../../docs/3d/biomes.md).
- **Never build a shape before asking who has it.** Same tiles, same mesh, same program: [meshes.md](../../../docs/3d/tiles/meshes.md) says which drawing has which body; `tiles.mts <room>@<x>,<y>` prints *HAS A MESH* or *HAS A MODEL*.
  `tools/renderer/rooms/` has the programs: `walls.mts` (rock and stone, upright), `sloped-walls.mts` (pyramid and sewers), `castle.mts` (both castles), `furnish.mts` (furniture, any room).
- **Nearly the same room, the same description.** `node tools/renderer/rooms/kin.mts <room>` finds its twin; `twin` and `mesh` in both `room.json` say so, and `pages.mts` tells where they differ without a reason.
- **Marks of the ceiling** (`"marks": "ceiling"` in the tile folder) are level and as high as the walls end. Their outline is the room's form.
- **Half a thing in 2D is a whole one in 3D:** the candlestick behind a southern wall has its foot here.
- **The skeleton decides whether a room is a 5,** not the paint: [bones.md](../../../docs/renderer/bones.md), *What a five looks like here*.
- **Indoors a room is a hollow box:** the southern wall is as high as the northern one, though 2D shows only a strip of it. `boxes.mts` measures it ([halls.md](../../../docs/renderer/halls.md)).
- **Doors, arches, crossings and hidden ways keep their floor** from one side to the other: `stand` floors first, then what is over them. `passages.mts` finds the ones that do not.
- **A room is all its states.** A stamp turns tiles into others and the room is made of tiles: describe the ground behind a gate and under a bridge as well, and never say with a wall of `shape.json` alone what an object can take away ([objects.md](../../../docs/3d/objects.md)).
- **Tunnels are in the data,** not in the eye: plane and *pass through* of each cell ([tunnels.md](../../../docs/3d/tunnels.md)). Over: a deck and a floor below it, 24 dots apart. Below: one level floor from mouth to mouth.
- **Statues and furniture have models;** a new one begins with a concept the owner agrees to ([3d-models](../../../docs/3d-models/README.md)).
- **Canopy** is what one walks beneath and is hidden by. Look with `--canopy hidden`, then `marked`: what is gone or turquoise must be exactly that, and the ground beneath it whole.
- **A walled place is two outlines:** the inner one is the floor, the outer one the walls' top. Side walls are trapezoids between them.
- **The southern wall and every house have `lift`,** so the floor goes on behind and whoever stands there is hidden.
- **Statues stand on solid blocks** (`deep`, `lid`), pits and wells are cylinders from one ellipse, a tree is one thing.
- **A shore is not described.** Only tiles that are all water are `water`; the game finds the shore dot by dot.
- **The same drawing gets the same description** in every room, or the table drops it.
- **The layer proves nothing.** Collision and layer are hints; the picture decides.

## Traps

- **A room of cliffs** (light tops, dark fronts) is not drawn by hand: `tools/renderer/rooms/cliffs.mts` reads it off the paint, see [faces.md](../../../docs/renderer/faces.md#cliffs).
- **Never edit a `shape.json` that has a generator beside it** (`ls out/renderer/rooms/*/gen.mts`, about half of all rooms by now): a program writes it. Change the program, run it, then the tables.
  Others write only their part of it and may run again at any time: `out/renderer/rooms/townwall.mts` (the buttresses and gates of `0x08` `0x0A` `0x0B` `0x3A` `0x4C` `0x4E` `0x62`; run it after any of these rooms' own programs; with a room as argument it writes that room only; the side walls that stand upright come from `out/renderer/rooms/uprightwall.mts`, also for `4c/court.mts`), the `mk*.mjs` scripts in `out/renderer/rooms/` (`0x39` `0x4E` `0x62` `0x6E` `0x70` `0x7B` `0x7C`), and in the rooms' folders `06/pyramid.mts`, `08/bodies.mts`, `0b/palace.mts`, `1c/balcony.mts`, `4c/jets.mts`, `4c/court.mts`, `62/wagons.mts`.
- **When only `shape.json` (or its generator) changed, run `shapes.mts` alone** — skip `tiles.mts` unless `things.json` changed, or it pulls in unrelated newly described rooms.
- **Regenerating the tables without all descriptions deletes rooms** from the game. `status` must list every room the progress page lists.
- **Measure the floor, do not assume 0:** the whole floor of `0x71` lies at 26. A wall's top is its height plus that.
- **Try without a build:** `shapes.mts --only <room>` writes a table of its own; `SOE_MAPS3D_SHAPES` and `SOE_MAPS3D_ROUGH` (absolute paths) load it. Merge only after [old beside new](../../../docs/3d/reviewing.md#old-beside-new-before-anything-is-merged).
- **Part of a room stays with the general rules** (`leave` in `castle.mts`): then its lines in `src/soe_maps3d_rough.inc` must stay too, and the piece ends exactly at the walls.
- **BG1 rectangles may be generous, BG2 ones not:** they take the floor along and leave holes.
- **A plain one-coloured tile** is water here and the void there; it counts as water only beside water.
- **An agent calls its own work done.** Both failures of the pilot were found by the judge, most later ones in the game.
- **`go` can land elsewhere:** some rooms' enter scripts send the Boy on (`0x6F` to `0x6E`). `--wait 100` stops before that, but the picture may still
  fade; otherwise use a save state from play.
