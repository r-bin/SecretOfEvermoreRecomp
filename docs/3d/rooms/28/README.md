# 28: Temple ruins: hall of skulls

One comes down a rope in a high shaft in the north. A short corridor leads south into a maze of small halls with columns and torches. In the west lies a wide hall whose brick floor breaks away over a pit; in the east stands an altar with skulls behind bars, and in the south-east wide stairs lead down.

**Shape.** Boxes on three levels. The long hall in the west, the hall with the brick floor and the southern hall lie at 0; the halls in the middle and in the east, with the altar, at 32; the corridor below the rope at 48. Walls stand 80 over the floor beside them, so they end at 80, 112 and 128; only the shaft with the rope goes up to 368. All three flights use the same tile, 8 rows to a step, and all three climb 32. The game's collision says nothing of levels here: 32 was found from the flights (32, 64 and 96 rows long) and from the halls in the middle and in the east, which are joined on the level behind the gate.

**Look out for.**
- The bricks between x 320 and 880 are a lid of 15 pieces (objects 17 to 31). Below lies a pit with upright walls and a black bottom, 80 deep.
- A hidden way leads out of the long hall westwards, in the dark, into a small chamber of rock with a jar. 2D shows whoever walks there all the time, on plain black: so there is black ground, no wall.
- Two free pieces of wall with a torch stand in the middle hall; the skulls sit in the altar behind its bars, sunk into it.
- The torches beside the last columns of the great stairs hang on their niches, once.
- The heads at the northern end of a wall are low posts, 22 high, on the first ground one cannot enter: their shafts are lost in the black, and a tall wall there would stand beside its own collision. A low step of the wall joins them to it.
- Five gates (objects 2, 3, 14, 15, 16) sink into the floor in steps of 16.

<!-- facts: written from room.json by tools/renderer/rooms/pages.mts -->
| | |
|---|---|
| Biome | [indoor](../../biomes.md#indoor); maze, columns, stairs, storeys, pit |
| Walls end at | 80, 112, 128, 368 |
| Floors at | 0, 32, 48 |
| Widgets | free piece of wall with a torch ×2 at 512,624; 656,624<br>column ×6 at 1120,480; 1184,480; 1072,704; 1072,928 …<br>column in the row ×6 at 304,752; 352,752; 400,752; 448,752 …<br>column at the corridor ×4 at 864,720; 960,720; 960,848; 1280,928<br>altar with skulls behind bars at 1152,816<br>stele at 944,384<br>column on the stairs ×2 at 1136,1040; 1216,1040 |
| Decoration | torches<br>rope<br>cracks |
<!-- end of facts -->
