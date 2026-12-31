# 1B: The endless desert

Sand without an end: small stones, dry grass, low dunes, and an oasis with a well among bushes. In the north stand the dark gates of two temples.

**Shape.** Open ground that starts over on all four sides. Dunes rise a little. The two dark blocks in the north are the town's gate: battered walls, 76 high, open on top; the supports at their corners are the town's own ([wall-support](../../tiles/nobilia/wall-support.json)), one stone deep, here in the plane of the battered front.

**Look out for.** No border, no jump and no flat strip where the ground starts over. Each stone lies on its own row; nothing floats.

**How it is built.** `out/renderer/rooms/1b/gen.mts` writes faces for the temples in the north and for the oasis (map object 0 in state 1). The pool is a box of stone, 10 high, with a level rim; a second box is cut out of it, with
the water 3 above the ground, well below the rim. The palm hides most of its southern rim. The palm is a body ([Palms](../../../renderer/props.md#palms)). The oasis
lies in the part of the desert that goes round, the temples do not ([Endless ground](../../../renderer/world.md#endless-ground)).

<!-- facts: written from room.json by tools/renderer/rooms/pages.mts -->
| | |
|---|---|
| Biome | [desert](../../biomes.md#desert); endless |
| Walls end at | 94, 76 |
| Floors at | 0, 8 |
| Widgets | stone ×15 at 96,176; 1152,176; 128,560; 1152,560 …<br>stones before the temple ×10 at 976,64; 1052,64; 1196,64; 1148,68 … |
| Decoration | dry grass<br>oasis bushes |
<!-- end of facts -->
