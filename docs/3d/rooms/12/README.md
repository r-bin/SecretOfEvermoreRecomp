# 12: Sewers: dry red pipes between stone blocks

A maze of paved ways and dry half pipes of rusty metal between blocks of stone. Barricades of planks and rubble block some of the pipes. A great closed pipe comes out of the northern wall.

**Shape.** The walls are the pyramid's: 24 high, flanks and fronts 45° (24 wide), the same graphics and the same program (`sloped-walls.mts`, its numbers from [works/sewer-wall](../../tiles/works/sewer-wall.json)). What looks like dark water between the ways is their level top, dark to the roof. The ways lie at 0, the beds of the pipes 12 below them. A half pipe fills the floor between two walls; its southern flange is the 8 dots before the next wall's foot, which 2D hides but for the corners. On the tops stands cave rock, upright, its head 96 up and lost in the dark. Where a pipe seems to have caved in, a stump of rock (72 up) stands on the wall south of it and its head hides the pipe, which goes on behind.

**Look out for.** Ways lead through the walls: a hidden way lies 10 below the floor, so that the top, which is lower than the Boy is tall, hides him. The arch has its shoulders on the back layer. Pipes are thin round shells with a riveted strip on each side; every end is joined to something. The barricades stand in the pipe and disappear when they are broken.

<!-- facts: written from room.json by tools/renderer/rooms/pages.mts -->
| | |
|---|---|
| Biome | [indoor](../../biomes.md#indoor); maze, pipes |
| Nearly the same room | [79](../79/README.md), mirrored: what is found here holds there; other tags: here the pipes are dry, there full of slime; other floors: the slime lies higher than a dry bed |
| Walls built by | `tools/renderer/rooms/sloped-walls.mts` |
| Walls end at | 24, 72, 96 |
| Floors at | 0, -12 |
| Widgets | barricade of planks and rubble ×8 (whole, broken) at 896,320; 1600,496; 896,672; 1168,768 …<br>plank door under a stone arch (shut, open), in the wall at 944,64<br>chest or crate ×2 at 1440,1184; 768,832 |
| Decoration | slime down the walls |
<!-- end of facts -->
