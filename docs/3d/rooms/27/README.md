# 27: The bone yard

Grey cracked ground in a ring of thicket. Six curved pits are cut into it, with bones and a dark liquid inside. A great skull with tusks hangs in the north over a cave, three grey crystals stand near it.

**Shape.** One floor at 0 and pits about 56 deep with upright walls.

**Look out for.** The pits are holes: their walls are upright and closed all round. The crystals are huge bodies. The skull stands out from the bank, the ground between its tusks is level.

**How it is built.** `out/renderer/rooms/27/gen.mts` reads the pits off the drawing and writes faces: the northern wall is the painted one, the sides nobody painted repeat a straight piece of it, the bottom lies at -56 as drawn, and below it a dark sheet goes on under the southern rim. The rim is the ground's own upper layer, level with the floor. Rib cages lean up a little, the skull is a head and two tusks. The rest of the room keeps the general rules.

<!-- facts: written from room.json by tools/renderer/rooms/pages.mts -->
| | |
|---|---|
| Biome | [jungle](../../biomes.md#jungle); canopy, pit, bones |
| Floors at | 0 |
| Widgets | great skull with tusks at 352,64<br>crystal ×3 at 240,128; 512,160; 384,256<br>palm at 652,432 |
| Decoration | bones on the ground<br>cracks |
| Not held to | *inclines*: what climbs here are the walls of the pits, and they must be upright; the banks round the yard are slopes |
<!-- end of facts -->
