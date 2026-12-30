# 41: The jungle at the foot of a rock

Brown paths between rows of thicket. A grey rock face with two hollows closes the north; a path climbs beside it.

**Shape.** Flat paths, soft banks, one upright rock face, and a second one on top of its middle buttress.

**Look out for.** The rock is no hill: both its cliffs are drawn 48 tall and stand upright, the lower one from the ground to the plateau, the upper one from the plateau to 96. The upper one runs out into the plateau at both ends, so its top falls to both sides and to the north. The two hollows are caves with an arch and a dark back. The leaves hang low over the paths and lie on the rock and the thickets, so little of all this shows from the path; look at it with `--canopy hidden`.

**How it is built.** `out/renderer/rooms/41/gen.mts` writes the rock and leaves the rest to the general rules. It holds four lines read off the back layer: where the plateau ends, where the upper step ends, where its cliff stands, and the arch of the caves. Behind each thicket the faces end where the sheet begins again; how high it lies there is a table in the generator (`LIES`), to be read again when the general rule for thickets changes.

<!-- facts: written from room.json by tools/renderer/rooms/pages.mts -->
| | |
|---|---|
| Biome | [jungle](../../biomes.md#jungle); canopy, cliffs, night |
| Walls end at | 48, 96 |
| Floors at | 0 |
| Widgets | gourd ×2 (full, looted) at 480,496; 208,192<br>palm ×9 at 464,144; 720,144; 112,160; 688,288 … |
| Decoration | flowers<br>leaves overhead |
<!-- end of facts -->
