# What became of the review

Every claim of [the review](../review.md) was held against the code, and the program walked through all 127 rooms with address and undefined-behaviour checks on (three places a room, rooms of
different size one after the other). 2026-12-26. "Not so" means: looked at, and it cannot happen or is meant.

## Was right, repaired

| Claim | What was done |
|---|---|
| Use after free when a room of another size comes (`NameRoom`) | the room is named before anybody asks for it. The only fault the checks found by themselves |
| Every room measured twice on entering, and again for each flame seen moving for the first time: stutters | once now. What is animated is read from the game's own list when one enters (`ReadChannels`), and what the caller chose survives a new size. A room costs 17 to 73 ms once, before up to six times that |
| Uninitialized memory (named for `faces.c`, where it was harmless) | the true case was elsewhere: the first measuring asked where BG1 draws before that was known (`ReadRough`), and the second one hid it. Measured twice in a row, all 123 rooms now give the same dots in every field |
| Edges: `M3dPanelUnder`, `RecordHas`, `CleanRun`, `s_pit[c - 1]`, the mean of an empty beam, rooms larger than the grid's bank, memory that was not there (`hidden.c`, `tree.c`) | guarded |
| `side.c` asked for memory with every side it drew, `terrace.c` looked for hidden cells once per cell | grows in steps; reckoned once |
| Two kinds of light with the same numbers; an outdoor storm heard inside | numbers of their own; only under open sky |
| Animated tiles frozen on faces | read again when their graphics change |
| Waves go with one into the next room of the same size | the water begins anew in each room |
| Memory nobody reads: 4 bytes a dot beside every painted texture, 14 MB for each window of the room before | gone; freed on leaving |
| Five files at `-O1` | `-O2` like the others |
| Condition that is always true in `body.c` | removed, same picture |

## Not so

| Claim | Why |
|---|---|
| Data race in `KeptAt` and `PaneAt` | every second band is lit first, so two bands that share a slot never run together |
| Arrays that overflow above scale 4 | the scale ends at 4 |
| `Occupy`, `GroundHuts`, `% 0` in `side.c`, spans above 512 in `body.c`, texture -1, the smoke's stack | no room comes near them, and -1 is handled where it arrives |
| Cold fire pits smoke | the owner's wish |
| A named tile over water makes phantom rings | a fall needs a name since bug 64 |

## Not now

Drawing on the graphics card, one file of rooms instead of tables, another mesh from the ground up: each would replace what works. They stay described in the review for whoever wants them.
Its two largest prices are true all the same: light is half of every frame, and the framework is not ours to change.
