# 08: City square: a statue in a moat

A paved square with a raised platform in a moat. A great seated beast of stone looks down its steps from the north. Columns with ram heads line the northern edge, four round trees the east, houses the west, roofs the south.

**Shape.** The square and the platform are level, the moat lies below them. The town wall in the east is a wall with buttresses.

**Look out for.** The statue is the [stone dog](../../../3d-models/stone-dog.md), a model; this room has its measures. It lies on a solid block with leaning sides. Trees are one thing, trunk and crown. Buttresses belong to the wall. The bridges over the moat have an underside. The town wall is drawn as a slanting strip because the camera looks down; it stands upright, and stone slabs lie on its top.

**The people.** After the enter script's timer the square is full. Six walk; 39 are tiles on BG1, seven kinds, in state 1 of the map objects 0 to 9, 11 and 12, all set together, but object 4 is forgotten: the feet of an old man. Two who stand close share tiles, so the one behind is cut. Here each is a whole
upright card with a shadow (`bars`), kept at the place where he is drawn; the cells they came from show the paving. Object 14 (at 336,400) follows the flag of a dead boss, not the crowd.

<!-- facts: written from room.json by tools/renderer/rooms/pages.mts -->
| | |
|---|---|
| Biome | [town](../../biomes.md#town); water, columns, storeys |
| Nearly the same room | [09](../09/README.md), as is: what is found here holds there; other tags: 0x09 is a scene, seen only once and without its columns; other walls: 0x09 shows no house |
| Walls end at | 96, 74, 44 |
| Floors at | 0 |
| Widgets | column with a ram head ×7 at 80,0; 128,0; 176,0; 496,0 …<br>great seated beast at 320,240<br>guard ×4 at 304,16; 272,320; 400,320; 368,688<br>round tree ×3 at 592,226; 592,498; 592,674 |
| Decoration | shadows of trees |
| Parts said by hand | bone: buttresses of the town wall |
<!-- end of facts -->
