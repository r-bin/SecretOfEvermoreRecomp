# 27: The bone yard

Grey cracked ground in a ring of thicket. Six curved pits are cut into it, with bones and a dark liquid inside. A great skull with tusks hangs in the north over a cave, three grey crystals stand near it.

**Shape.** One floor at 0 and pits about 56 deep with upright walls.

**Look out for.** The pits are holes: their walls are upright and closed all round. The crystals are huge bodies. The skull stands out from the bank and is as deep as it is broad, the ground between its tusks is level. Every bone touches the ground.

**How it is built.** `out/renderer/rooms/27/gen.mts` reads the pits off the drawing and writes faces: the northern wall is the painted one, the sides nobody painted repeat a straight piece of it, the bottom lies at -56 as drawn, and below it a dark sheet goes on under the southern rim. The rim is the ground's own upper layer, level with the floor. 

Each bone that lies about, on the ground and in the pits, is one leaning plane: its lowest drawn row on the ground, its other end 6 (a rib, a bone), 9 (a long skull) or 16 (a rib cage) above it. The general rules lifted each by its tile and hung some of them in the air.

The great skull is a body of two nets ([A body from one drawing](../../../renderer/faces.md#a-body-from-one-drawing)): a level top at 76, where a person of the story stands, brow, face with hollows, a round back that comes down to the bank, tusks as tubes that touch the ground where they curl. Between the tusks the way into the cave is open. What the game hides under it (light grass, squares of the cave's dark) is earth.

The rest of the room keeps the general rules.

<!-- facts: written from room.json by tools/renderer/rooms/pages.mts -->
| | |
|---|---|
| Biome | [jungle](../../biomes.md#jungle); canopy, pit, bones |
| Floors at | 0 |
| Widgets | great skull with tusks at 352,64<br>crystal ×3 at 240,128; 512,160; 384,256<br>palm at 652,432 |
| Decoration | bones on the ground<br>cracks |
| Not held to | *inclines*: what climbs here are the walls of the pits, and they must be upright; the banks round the yard are slopes |
<!-- end of facts -->
