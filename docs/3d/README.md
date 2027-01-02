# Rooms in 3D: every room, described once

The mod [3D maps](../mods/maps3d.md) guesses a room's shape while it runs, from collision and layers. A guess cannot know that a grey
rectangle is a wall and the one beside it a crate. Here every room gets a **description**: what is ground, canopy, fixture, decoration or
a painted character, what lies behind each of them, and how high the ground is. Agents write it by looking at the room, a tool turns it into heights, another agent judges the result.

**Where the work stands: [progress.md](progress.md).** To work on it, use the skills: `rooms-3d` (`.agents/skills/rooms-3d/SKILL.md`) builds rooms from kits, `maps3d`
(`.agents/skills/maps3d/SKILL.md`) changes the mod and tests it in the game.

## What happens to a room

```text
 on the desk   room from the ROM ─▶ agents and people describe it ─▶ things.json, shape.json ─▶ two generated tables (src/soe_maps3d_*.inc)
                                                                                                    │
 in the game   room from WRAM and VRAM ─▶ described? the table : a general guess ─▶ heights ─▶ light, water ─▶ the game's picture in 3D
```

The game's own dots are the paint, read anew each frame; nothing of the art is stored. A room nobody described still becomes 3D, by the guess.

| Page | Answers |
|---|---|
| [kits.md](kits.md) | **How rooms are made:** the shared parts of each place, which to build next, a 4 KB brief for each room |
| [done.md](done.md) | **When a room is finished,** the gate, the play view, when to stop |
| [analysis.md](analysis.md) | Why this way: what the ROM gives, what it does not, what was measured |
| [classes.md](classes.md) | **The five classes** and how to tell them apart; why the layers cannot be trusted. The core of it all |
| [shape-language.md](shape-language.md) | How a room is written down: things, plate, shapes. The reference for whoever describes a room |
| [pipeline.md](pipeline.md) | The three agents, the tool, the files, when a room is done, how to go on after a break. For rooms no kit covers |
| [tiles.md](tiles.md) | How the descriptions reach the running game: a table by tile graphic |
| [tiles/](tiles/README.md) | **What every drawing is:** contents, material, use, the whole it belongs to, and how it has to stand in 3D: wall, half pipe, canopy. Asked with `tools/renderer/tiles.mts` |
| [library/](library/README.md) | **Every widget and every decoration:** description, colour, form, size, the collision it should have, what is left when it is hidden |
| [3d-models](../3d-models/README.md) | **Statues and figures modelled as bodies:** how to make one, and a page for each. Look here before you build a thing anew |
| [polish.md](polish.md) | **The round through all rooms**, begun 2026-12-30: which rooms work, what comes next |
| [departures.md](departures.md) | **What we show that the game does not draw:** added counters, floors that mirror, pipes that cross. A row for each |
| [objects.md](objects.md) | **What changes in a room:** gates, bridges, walls that break. Every state is another room; how to look at them |
| [tunnels.md](tunnels.md) | **Over and under:** what each tile says about levels, how a tunnel is found in the ROM, what the body needs there |
| [reviewing.md](reviewing.md) | **Finding and repairing faults:** the tool that measures the drawn body, the reviewer, the fixer, and when a map works |
| [rooms/](rooms/README.md) | **One folder per room:** what the place is, in words; biome, tags, walls, floors and widgets as data |
| [biomes.md](biomes.md) | What a room of its kind must be: the rules of each biome and tag, which of them the tool measures, and which rooms break them |
| [locks.md](locks.md) | **Before you work on a map:** take it, so that nobody else does the same one; how several share one |
| [owner-rules.md](owner-rules.md) | What the owner wants to see, and where each rule lives |
| [bugs.md](bugs.md) | What a tester found wrong, room by room, and which rooms were tested |
| [cutscenes.md](cutscenes.md) | Every scene in which the game moves its camera: room, what it needs, what the 3D camera did in it |
| [judged.md](judged.md) | Every room beside the game's own picture: its rating and what is left in it |
| [room-audit-2026-12-26.md](room-audit-2026-12-26.md) | Full 127-room 7-category audit (worst → best): geometry, cuboids, pop-outs, shadows, holes, sides, scope |
| [heights/](heights/README.md) | How high every room lies, one small map each, and the spots that look wrong. `tools/renderer/heights.mts` draws them |
| [lessons.md](lessons.md) | What went wrong before, so that it does not again |

What runs in the game: [the mod, its options and checks](../mods/maps3d.md), [the general rule](../renderer/world.md), [light](../renderer/light.md),
[water](../renderer/water.md), [the flights](../renderer/flight.md), [the camera and recorded scenes](../renderer/camera.md), [the prototype](../renderer/README.md).
