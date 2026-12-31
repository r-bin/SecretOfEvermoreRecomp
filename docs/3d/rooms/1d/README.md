# 1D: The arena

A round fighting ground of scorched earth inside a burning trench. The stands with the crowd rise in the north below the palace’s balcony; a dark row of heads closes the south.

**Shape.** A flat ring, a trench round it, 32 deep everywhere, and stands that climb in steps behind it. In the south the audience sits on a flat stand level with the ring; the trench's bricks go on down behind it. In the north their stand is a ramp, one up for one back.

**Look out for.**

- The trench from the ring outwards: near fence, the glowing heap, the flames, far fence, brick wall. Each is a layer with holes, and all are painted over one another in one flat picture. The fire stands in the middle of the trench and
  goes round its corners in one smooth line; on the bricks there is no fire, only its light.
- The fire is the brightest light: fence, pillars and Boy throw their shadows away from it, onto the ring. It must not wash out the picture. There is light wherever there is fire, stronger where the tongues are high.
- The four pillars are cylinders. The owner finds them good.
- Only the heads of the audience stand up, cut out along their outline, in the south and in the north. Their seats are drawn on the same tiles and stay on the stand.
- The covered booths are pavilions: a roof with a slope, a frayed rim that hangs over, posts, and people further back before the dark. Two large ones near the wall (the left one is only half drawn), three purple tents above the
  dark beam, the lord's box on the balcony, six tiny awnings far up. What lies above the beam is only seen in the opening.
- East of the ring the map has other things. The 3D camera sees past that edge, so wall, trench, fire, ring and crowd go on straight there, 192 dots far, painted from the arena's straight middle; in the west 80 dots, where the picture fades to black.
- The front rows of heads drift faster than the ring as the camera moves (the game shifts these rows). A picture taken with the camera in the corner does not show it.
- A script raises a gate in the south trench and breaks the right pillar: `--objects 0=1,1=1` shows both. In state 1 a stump is left, drawn a cell lower on both layers and a body of its own in `arena.mts`. In state 2 the pillar is gone whole: rubble lies flat in the ring, and two iron spikes stand at the trench's rim.
- Heads, booths and fences are decoration (key 3 hides them), flames and the gate widgets (key 4); the bricks and both stands must stay whole.
- **The opening** (3283 frames) looks at the map's north, BG1, before a painted town on BG2 that scrolls at half speed (camera mode 3). Its art is 256 wide (x 128 to 384), so a wide picture has black at both sides, in 2D too.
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
