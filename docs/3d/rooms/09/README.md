# 09: The same square in a scene

The square of 0x08 as a scene shows it: platform, moat and seated beast, without people, trees and houses, and with a pit and its rubble.

**Shape.** As 0x08. The scene never leaves the middle.

**Look out for.** It has the same body as 0x08: a moat below the paving, a platform above it.

**What changes.** Map object 3 is the beast: 0 whole, 1 to 5 eyes and first cracks, 6 to 13 it breaks from the top and light comes out, 14 the lower half of Aegis, 15 to 17 Aegis (dark, eyes, orb), 18 the pit alone, 19 to 21 a bridge of planks grows over the northern canal.
Object 0: the southern stairs break; 1 and 2: the eastern and the western bridge.

**The beast** is the [stone dog](../../../3d-models/stone-dog.md) of `0x08`, 96 further west and north, on the same throne, 24 high. Each of its pieces stays while the game still draws something at its place. The man in yellow walks down over it while it breaks: the floor of his way is
its back, state by state, so he is not hidden by it.
**Its cracks** show BG2, which is black there and in places golden light. The column of light is BG2 as well, and takes the room's light (`day` made it far too bright).

**Aegis is no sprite.** He is part of the map, and on both layers: BG1 is his body, but the slit of his eyes and the forehead round the lit orb are BG2, where BG1 is empty. Lift BG1 alone and paving shows in the middle of him. Only his masks are sprites, and their place is row 192, in the middle
of his body: one node of the room's heights is 48 high there and has no picture, so the program hangs them before him (`Hang` in `src/soe_maps3d.c`).

**The planks** lie level from bank to bank, rows 112 to 160.

<!-- facts: written from room.json by tools/renderer/rooms/pages.mts -->
| | |
|---|---|
| Biome | [town](../../biomes.md#town); water, scene, flat |
| Nearly the same room | [08](../08/README.md), as is: what is found here holds there; other tags: 0x09 is a scene, seen only once and without its columns; other walls: 0x09 shows no house |
| Floors at | 0 |
| Widgets | great seated beast at 208,144 |
| Decoration | rubble of the pit |
| Parts said by hand | widget: nobody gets to it, so the collision cannot tell |
<!-- end of facts -->
