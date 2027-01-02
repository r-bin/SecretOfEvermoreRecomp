---
name: rooms-3d
description: Build or repair rooms of the 3D maps mod out of shared kits, or describe one no kit covers. Use to make a room, a shared part, a batch of rooms, or to decide which comes next.
---

# Skill: rooms from kits

**A room is put together from parts, not modelled.** How kits work: [kits.md](../../../docs/3d/kits.md). When a room is finished, and when to stop: [done.md](../../../docs/3d/done.md). Read these two, then start each room with its brief; the other
pages of `docs/3d/` are for questions, not for reading through: together they are 900 KB.

## 1. What to do next

```sh
node tools/renderer/rooms/kits.mts                  # which kit, in which state
node tools/renderer/rooms/kits.mts plan <kit>       # which part most of its rooms wait for
node tools/renderer/rooms/kits.mts brief <room>     # everything to start a room with, 4 KB
SOE_LAB=<name> node tools/renderer/rooms/gate.mts <room>      # GO or not, and the sheet: 2D left, ours right
```

| The kit is | Do |
|---|---|
| `open` | its parts at its **pilot**, by persona `kit-builder`. Not one other room before a fresh reviewer passed the pilot |
| `piloted` | the rooms, three at a time: §2. Send the owner the pilot's sheet with one yes-or-no question a picture |
| `approved` | the rooms, three at a time |
| `single` | §3 |

The same fault in two rooms: back to the part. **Never repair it room by room.**

## 2. A room from its kit

1. **Take it** ([locks](../../../docs/3d/locks.md)) and run `gate.mts <room> --quick`. Is it finished as it is? Then only a reviewer, no repair.
2. **Brief.** *Shared bodies it could have today* come first, then its twin.
3. **Write** `out/renderer/rooms/<room>/gen.mts`: the kit's call, then the few things only this room has. More than some 40 lines: see kits.md, *A new room from a kit*.
4. **Try without a build:** `shapes.mts --from <everscript> --only <room> --out <file>`; `SOE_MAPS3D_SHAPES` and `SOE_MAPS3D_ROUGH` (absolute paths) load tables of your own.
5. **Gate**, repair what stops it, gate again. Compare with the room as it was ([old beside new](../../../docs/3d/reviewing.md#old-beside-new-before-anything-is-merged)): each thing that was better before is a fault.
6. **Reviewer:** a fresh `map-3d-reviewer` with the room and the sheet, no reasons. Two rounds at most.
7. **Merge** once for the batch: `shapes.mts --from <everscript>` (and `tiles.mts` only when a `things.json` changed), `lab.mts build`, the checks of skill `maps3d` §4, a row in [polish.md](../../../docs/3d/polish.md), commit by path, push, `lab.mts play`.

## 3. A room no kit covers

Two files in `out/renderer/rooms/<room>/`: `things.json` (the five [classes](../../../docs/3d/classes.md)) and `shape.json` (floors, walls, roofs: [shape language](../../../docs/3d/shape-language.md)).

1. `rooms.mts look <room> --from <everscript>`, then what the game knows: `tunnels.mts`, `objects.mts`, `tiles.mts <room>@<x>,<y>,<w>,<h>`. Give all of it to the personas.
2. `map-separator` writes the classes, a fresh `map-3d-judge` passes them (twice at most), `map-modeller` writes the shape. Furniture, gourds, jars and torches still come from the shared parts. Then §2 from step 5.

A batch of three this way costs about a quarter million tokens a room. Say so before you start many.

## 4. What it costs, and how to keep it small

Measured 2026-12-30 to 2027-01-02: 170 agents, 200,000 tokens of context at the average call, and half of the cost was reading the same context again.

- **One agent, one room or one part.** At about 40 calls write a hand-over (`out/renderer/polish/<name>-hand.md`: done, known, next step) and let a fresh one go on.
- **Hand an agent the brief and the task,** not a list of pages. What it must know and the brief does not say is missing in the brief: put it there.
- **One sheet, not ten pictures.** Every picture is read again with each later call.
- **Three rooms at a time,** and only what has passed is merged. Print the lines you need, not whole logs or tables.

## 5. Rules that hold everywhere

- **Same drawing, same body, same program, every room.** `tiles.mts <room>@<x>,<y>` prints *HAS A MESH* or *HAS A MODEL*. Nearly the same room: `rooms/kin.mts <room>`.
- **Indoors a room is a hollow box,** the southern wall as high as the northern. A walled place is two outlines: the inner one the floor, the outer one the walls' top. What marks the ceiling lies there.
- **Doors, arches, crossings and hidden ways keep their floor** from side to side: `stand` floors first, then what is over them. Tunnels are in the data ([tunnels.md](../../../docs/3d/tunnels.md)): a deck and a floor, 24 dots apart.
- **A room is all its states:** describe the ground behind a gate and under a bridge, and never hold with a `wall` what an object takes away ([objects.md](../../../docs/3d/objects.md)).
- **Half a thing in 2D is a whole one here:** the candlestick behind a southern wall has its foot. The southern wall and every house have `lift`, so the floor goes on behind.
- **Canopy** is what one walks beneath and is hidden by; it is marked once, in the book of tiles. Collision and layer are hints, the picture decides.
- **A new model** begins with a concept the owner agrees to ([3d-models](../../../docs/3d-models/README.md)). Statues stand on solid blocks, a tree is one thing, a shore is not described.

## 6. Traps

- **Never edit a `shape.json` that has a program beside it** (`out/renderer/rooms/*/gen.mts`), and ask `ls out/renderer/rooms/*.m?s` who else writes into it: `out/renderer/rooms/townwall.mts` and `out/renderer/rooms/uprightwall.mts` (Nobilia), the `mk*.mjs` (`0x39` `0x4E` `0x62` `0x6E` `0x70` `0x7B` `0x7C`), and programs in the folders `06` `08` `0b` `1c` `4c` `62`. Run them again after the room's own.
- **Without `--out` the generators write the game's table,** others' half-done rooms with it. Without all descriptions on this disk they delete rooms: `rooms.mts status` must list them all.
- **A rebuilt room drops its old lines** in `src/soe_maps3d_rough.inc`, or both apply. What stays with the general rules (`leave` in `castle.mts`) keeps its lines.
- **Measure the floor, do not assume 0:** the whole floor of `0x71` lies at 26. A wall's top is its height plus that.
- **Cliffs are not drawn by hand:** [faces.md](../../../docs/renderer/faces.md#cliffs).
- **BG1 rectangles may be generous, BG2 ones not:** they take the floor along. A plain one-coloured tile is water only beside water.
- **Numbers can rise while a room gets better, and the other way round.** The sheet decides, holes count first.
- **`go` can land elsewhere:** some rooms send the Boy on (`0x6F` to `0x6E`): `--wait 100`, or a state from play.
- **Whoever built it does not judge it.**
