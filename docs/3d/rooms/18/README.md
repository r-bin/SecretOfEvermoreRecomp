# 18: The lair of the great insect

One stands inside the head of a dead giant insect and looks out: the two bright holes in the northern wall are its eyes, the wide bright one between and below them is its mouth. Before the mouth sits another insect, red, with ribs and white claws, whose heart beats behind the ribs. The floor is a web of grey bone that narrows to a way out in the south.

**Shape.** A floor that ends in the dark on both sides, a high wall in the north.

**Look out for.** South of the web there is depth, no wall.

- **Eyes and mouth are windows**, holes in the wall onto a white day. They have no body of their own; the light they throw is white. The soft shine under each eye is painted and stays.
- **The teeth** of the mouth are thin and stand in the wall. Each leans a little outwards into the light, the upper ones down, the lower ones up.
- **The red insect** is made of map tiles, only its arms and its heart are sprites. Its mouth and ribs open and close: they are animated tiles, and its whole picture has to follow, above the foot of the wall as well as below. Order from back to front: hide, heart, ribs, arms. An arm that strikes keeps its shoulder on the body and has its claw on the floor.
- **What it hides** (object 1): state 0 the red insect, 1 the mouth with the cocoon hanging in it, 2 the open mouth, through which one leaves. Nothing of one state may be left in another.

<!-- facts: written from room.json by tools/renderer/rooms/pages.mts -->
| | |
|---|---|
| Biome | [cave](../../biomes.md#cave); boss, bones, pit |
| Walls end at | 174, 238 |
| Floors at | 0 |
| Widgets | great insect at 128,32<br>leg of the insect ×6 at 0,176; 32,128; 64,112; 304,176 …<br>cocoon in the mouth, once the insect is dead at 176,96 |
| Decoration | patterns of the web |
<!-- end of facts -->
