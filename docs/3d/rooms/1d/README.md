# 1D: The arena

A round fighting ground of scorched earth inside a burning trench. The stands with the crowd rise in the north below the palace’s balcony; a dark row of heads closes the south.

**Shape.** A flat ring, a trench round it, 32 deep everywhere, and stands that climb in steps behind it. In the south the audience sits on a flat stand level with the ring; the trench's bricks go on down behind it.

**Look out for.**

- The trench from the ring outwards: near fence, low flames, far fence, high flames, brick wall. Each is a layer with holes, and all are painted over one another in one flat picture.
- The fire is the brightest light: fence, pillars and Boy throw their shadows away from it, onto the ring. It must not wash out the picture.
- The four pillars are cylinders. The owner finds them good.
- In the south only the heads stand up, cut out along their outline. Their seats are drawn on the same tiles and stay on the stand.
- The front rows of heads drift faster than the ring as the camera moves (the game shifts these rows). A picture taken with the camera in the corner does not show it.
- A script raises a gate in the south trench and breaks the right pillar: `--objects 0=1,1=1` shows both.
- Heads and fences are decoration (key 3 hides them), flames and the gate widgets (key 4); the bricks and the stand must stay.
- How it is built: `out/renderer/rooms/1d/arena.mts` (on one machine only) writes `shape.json`; each face there says its part.

<!-- facts: written from room.json by tools/renderer/rooms/pages.mts -->
| | |
|---|---|
| Biome | [town](../../biomes.md#town); pit, columns, boss |
| Walls end at | 298, 40 |
| Floors at | 0 |
| Widgets | pillar in the trench ×5 at 76,452; 416,452; 63,518; 239,518 …<br>torch bowls at 412,726 |
| Decoration | banners<br>cracks in the ground<br>heads of the crowd |
<!-- end of facts -->
