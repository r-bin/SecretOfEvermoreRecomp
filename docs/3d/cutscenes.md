# Every scene in which the game moves its camera

**Why.** A cutscene is where a wrong 3D camera shows most: nobody plays, everybody watches. The two openings were clean, and nobody knew about the rest, because nobody had a list. This is the list, for testing: the room,
what starts the scene, which flags it asks for, and what the 3D camera did in it beside the game's own. What a good camera is: [camera.md](../renderer/camera.md).

The scenes are found by reading the scripts of your ROM: every place where one writes the camera's goal (`$242B`, `$242D`), and every way to it from a room's own script, a step on a trigger, a press of B, or an event.
Nobody has to play up to it. A saved state in the room gets the flags, then the script is started.

| Do | Command |
|---|---|
| Find them (a second) | `node tools/renderer/cutscenes.mts find --from <everscript>` |
| Make a state of each new one, and measure how long it is | `node tools/renderer/cutscenes.mts make` |
| Record 2D and 3D camera of some, or of all (all: two minutes) | `node tools/renderer/scenes.mts record 1a-step-1 48-enter-1` |
| Look at frames: the game, 3D, skeleton | `node tools/renderer/scenes.mts look 1a-step-1 60,200` |
| A page to play one on, 2D beside 3D | `node tools/renderer/scenes.mts record 1a-step-1 --pictures film` |
| This table again | `node tools/renderer/cutscenes.mts list <record> --md` |

## What was wrong (2026-12-27)

| | First record, 95 scenes | After the camera, 117 scenes | After the rooms, 117 scenes |
|---|---|---|---|
| `jerk`: the camera's speed changes at once | 27 | 11 | 5 |
| `zoom`: it rises or sinks though nothing moves | 8 | 2 | 1 |
| `against`: it sinks while the picture climbs | 6 | 1 | 0 |
| `whip` `sway`: faster than the picture; up and down again | 0 | 2 | 4 |
| `large`: the middle of the picture above 1.25 of its size | 13 | 7 | 5 |
| `small`: below 0.86 | 4 | 11 | 7 |
| `step`: somebody's floor leaps under him | – | 72 | 25 |
| `jump`: the room itself changes in the middle of a scene | – | 22 | 7 |
| `hidden`: the game shows him, 3D does not | – | 120 | 79 |

All with the same checks, both openings included. What is left of the camera: landings over a dark depth are small because it is deep (`0x24`), a wall in the foreground is large because it is near (`0x0D` `0x2D` `0x46`).
What is left of the steps are sills of 10 to 30 pixels, over which people glide now. Of the hidden, most are people behind a pillar or a counter that really stands before them, or the white flash of an explosion.

**The camera** (`src/soe_maps3d_camera.c`):

- **It did not know where a pan goes.** It climbed with the ground below and made up what was missing at the end. Now it reads the goal and glides there in step with the picture.
- **It took a scene for one about the Boy** when he only stood at its edge, high up on his balcony (`0x1A`), or was hidden behind a wall with a foot showing.
- **It measured a deck by the ground below it** (`0x48`), a landing by the abyss round it (`0x1A`), the arena from above by its floor (`0x1D`).
- **It stood too near where nobody walks**: the theatre of `0x63` seen from the seats has no floor in the picture, and its actors stood at the edge. What is painted counts there.

**The rooms and the people** ([world.md](../renderer/world.md#who-hides-whom), [terraces.md](../renderer/terraces.md#storeys-and-shafts-halls-without-cliffs)):

- **A room was measured anew in the middle of a scene** whenever a script opened or shut a way, and its floors fell or rose. Now only what is painted anew, or a way that opens, counts.
- **Halls lay in one another**: `0x24` and `0x2D` had the gallery and the hall below it on one height, so who fell down the shaft changed floors at once, and the camera with him. They have storeys now.
- **Whoever stood in a cave mouth, a hole in a wall or a doorway was a shadow**, or gone. Whom the game shows before a piece of picture stands before it.
- **Doorways** lifted people onto the house they came out of (`0x62`, the porch of `0x01`), and five tunnel mouths of `0x69` lay a cliff too high.
- **Actors behind the curtain** were seen through its slit. Somebody new comes into view when the game shows the first dot of him.

## Limits

- A scene started by itself has the flags its script asks for and nothing else of the story: people who would be there can be missing. Two stop the game long after their scene (`3f-event-1`, `25-enter-2`).
- "Did not start": the flags are right as far as the scripts tell, but the scene waits for something else (somebody in the room, a place he has to stand on). `31` and the pans of `0x18` and `0x46` that are missing here play in `newgame` and `attract`.
- Whoever waits reads: B for four frames, every forty. A question gets its first answer.
- `0x22` is left out: the maze moves its camera at every corner. The flights are no rooms: [flight.md](../renderer/flight.md).

## The list

"Needs": `$22EB&$20` is a bit that must be set, "not" one that must not; `$2356 = 3` a whole byte. "Camera moves": how many of the scene's goals came in the record.
"Clean": none of the checks of the camera found anything. "Flat": the picture is the game's own there, or too short to judge.

| Scene | Room | Starts when | Needs | Frames | Camera moves | The 3D camera |
|---|---|---|---|---|---|---|
| 01-event-1 | `0x01` | somebody there dies | not $22E8&$02 | 2225 | 2 of 2 | clean |
| 01-step-1 | `0x01` | he steps on 248,312 | not $22E8&$02 | 420 | 1 of 1 | clean |
| 02-enter-1 | `0x02` | he comes in | – | 4202 | 3 of 3 | clean |
| 03-enter-1 | `0x03` | he comes in | $22F1&$40 | 1381 | 1 of 1 | clean |
| 03-enter-2 | `0x03` | he comes in | $22EB&$20, not $22F1&$40, $238D = 0, $238E = 0 | 2044 | 8 of 8 | clean |
| 05-event-1 | `0x05` | somebody there dies | $22D8&$40, $22D8&$80, not $22D9&$01, not $22D9&$08, not $22D9&$20 | – | 0 of 1 | did not start |
| 05-step-1 | `0x05` | he steps on 616,608 | $22D8&$40, $22D8&$80, not $22D9&$08 | 2884 | 1 of 1 | clean |
| 08-enter-1 | `0x08` | he comes in | $225D&$08, not $225F&$20, $22D9&$08, $22EB&$20, not $22F1&$40, $22F2&$01, $238D = 0, $238E = 0 | 729 | 1 of 5 | clean |
| 09-event-1 | `0x09` | somebody there dies | $22EB&$20, $238D = 0, $238E = 0 | 4202 | 2 of 2 | clean |
| 09-enter-1 | `0x09` | he comes in | $22EB&$20, $238D = 0, $238E = 0 | 2262 | 6 of 6 | clean |
| 0a-press-1 | `0x0A` | B at 456,1096 | not $225D&$08 | 4202 | 1 of 2 | clean |
| 0b-enter-1 | `0x0B` | he comes in | not $22DC&$08, $22EB&$20, $234B = 80, $238D = 0, $238E = 0 | 300 | 1 of 1 | clean |
| 0d-enter-1 | `0x0D` | he comes in | not $22DC&$08, not $22DF&$40, $22EB&$20, not $22EC&$20, not $22F5&$04, $238D = 0, $238E = 0 | 2524 | 1 of 1 | large |
| 0d-enter-2 | `0x0D` | he comes in | not $22DC&$08, $22EB&$20, $22EC&$20, not $22F5&$04, $238D = 0, $238E = 0 | 680 | 2 of 2 | clean |
| 10-enter-1 | `0x10` | he comes in | $22EB&$04, $22EB&$20 | 392 | 1 of 1 | clean |
| 11-enter-1 | `0x11` | he comes in | not $22DC&$08, $22EB&$20, $22F1&$40, $22F2&$01 | 1307 | 1 of 1 | clean |
| 11-enter-2 | `0x11` | he comes in | not $22DC&$08, not $22DF&$40, $22EB&$20, $22F1&$40, not $22F2&$01 | 1307 | 2 of 6 | clean |
| 14-enter-1 | `0x14` | he comes in | not $225D&$02, $22DC&$08, $22EB&$20, not $22EE&$01, $22EF&$08, $2356 = 2, $238D = 0, $238E = 0 | – | 0 of 2 | did not start |
| 14-enter-2 | `0x14` | he comes in | not $22DC&$08, $22EB&$20, $22EF&$08, $2356 = 3 | 4202 | 1 of 1 | clean |
| 18-press-1 | `0x18` | B at 192,128 | $2260&$10, not $22E9&$08 | 1159 | 1 of 1 | clean |
| 18-step-1 | `0x18` | he steps on 184,464 | not $2260&$08, not $2260&$10 | 705 | 2 of 2 | clean |
| 18-step-2 | `0x18` | he steps on 184,464 | $2260&$08, $2260&$10, $22DC&$08, not $22E8&$40, not $22E8&$80 | 815 | 2 of 2 | clean |
| 18-event-1 | `0x18` | somebody there dies | not $2260&$10, not $22DC&$08, $22EB&$08, $22EB&$20, $286B = 2, $286C = 0, $286D = 2, $286E = 0 | 1271 | 1 of 2 | clean |
| 18-enter-1 | `0x18` | he comes in | $2260&$10, not $22DC&$08, $22EB&$04, $22EB&$08, $22EB&$20 | 663 | 1 of 1 | clean |
| 19-step-1 | `0x19` | he steps on 392,560 | not $22E6&$01 | 340 | 1 of 1 | clean |
| 19-event-1 | `0x19` | somebody there dies | not $22E6&$01 | – | 0 of 1 | did not start |
| 19-enter-1 | `0x19` | he comes in | $225D&$02, $22DC&$08, $22E6&$01, not $22EB&$04, $22EB&$20, $22F9&$10, $238D = 0, $238E = 0 | 272 | 1 of 1 | clean |
| 1a-step-1 | `0x1A` | he steps on 568,832 | not $22E7&$20 | 328 | 1 of 1 | whip |
| 1b-step-1 | `0x1B` | he steps on 552,1152 | $2261&$01, not $2834&$08, $2847 = 1 | 975 | 1 of 1 | clean |
| 1b-step-2 | `0x1B` | he steps on 552,448 | $2261&$01, not $2834&$08, $2847 = 1 | 830 | 1 of 1 | clean |
| 1c-event-1 | `0x1C` | somebody there is spoken to | not $225D&$08, not $22D9&$08, $22DF&$08, not $22DF&$10, $22EB&$20 | – | 0 of 1 | did not start |
| 1c-event-2 | `0x1C` | somebody there is spoken to | not $225D&$08, not $22D9&$08, $22DF&$08, not $22DF&$10, $22EB&$20, $252D = 1 | 1121 | 1 of 1 | clean |
| 1d-enter-1 | `0x1D` | he comes in | $2360 = 2 | 3283 | 5 of 6 | small, jerk; in depth from its first frame since 12-31 |
| 1e-step-1 | `0x1E` | he steps on 160,64 | – | 947 | 1 of 1 | clean |
| 1f-enter-1 | `0x1F` | he comes in | not $22DF&$01, $22EB&$20, not $22EE&$01, $238D = 0, $238E = 0 | 623 | 2 of 2 | clean |
| 24-step-1 | `0x24` | he steps on 456,712 | – | 373 | 1 of 1 | sway |
| 24-press-1 | `0x24` | B at 600,560 | not $22E7&$08, not $2834&$01 | 337 | 2 of 2 | small |
| 25-event-1 | `0x25` | somebody there is spoken to | not $228B&$01, $22DC&$08, not $22EB&$08, $22EB&$20, not $22EC&$20, not $22F1&$40, not $22F2&$01, $238D = 0, $238E = 0 | 1614 | 1 of 1 | clean |
| 25-step-1 | `0x25` | he steps on 552,680 | not $228B&$01 | 1812 | 1 of 1 | clean |
| 25-enter-1 | `0x25` | he comes in | not $22EB&$08, not $22F1&$40, $22F2&$01 | 1059 | 1 of 1 | clean |
| 25-enter-2 | `0x25` | he comes in | not $22EB&$08, $22F1&$40 | 2471 | 1 of 1 | clean |
| 26-enter-1 | `0x26` | he comes in | not $2260&$10, $22EB&$20, $238D = 0, $238E = 0 | 277 | 1 of 1 | clean |
| 27-step-1 | `0x27` | he steps on 312,360 | not $225F&$04, not $2834&$20 | 738 | 1 of 1 | clean |
| 27-event-1 | `0x27` | somebody there dies | not $225F&$04, not $2834&$20, $2839 = 4, $283A = 0 | 2821 | 1 of 3 | clean |
| 28-step-1 | `0x28` | he steps on 368,1048 | $2834&$08, $2836&$04, not $2838&$02 | 378 | 1 of 1 | clean |
| 29-enter-1 | `0x29` | he comes in | $22F3&$80 | 169 | 1 of 1 | clean |
| 29-step-1 | `0x29` | he steps on 496,280 | – | 276 | 1 of 1 | clean |
| 29-step-2 | `0x29` | he steps on 336,296 | not $22E7&$04, not $2834&$04 | 439 | 1 of 1 | clean |
| 2d-step-1 | `0x2D` | he steps on 232,584 | not $2834&$08, not $2834&$10 | 240 | 1 of 1 | large, whip |
| 2d-step-2 | `0x2D` | he steps on 272,584 | – | 335 | 1 of 1 | sway |
| 2f-enter-1 | `0x2F` | he comes in | not $22D8&$80, $22D9&$08, $22EB&$20, $22ED&$80, not $22EE&$01, $238D = 0, $238E = 0 | 4202 | 1 of 1 | clean |
| 2f-step-1 | `0x2F` | he steps on 472,304 | not $22D8&$40, not $22D9&$01, not $22ED&$80 | 4202 | 1 of 1 | clean |
| 2f-event-1 | `0x2F` | somebody there is spoken to | $2259&$20, $225B&$10, not $22D8&$40, not $22D8&$80, not $22D9&$01, $22ED&$80, not $2834&$01 | 4202 | 1 of 1 | clean |
| 30-event-1 | `0x30` | somebody there is spoken to | $22EB&$20, $234C = 1 | – | 0 of 1 | did not start |
| 31-enter-1 | `0x31` | he comes in | $22EA&$04, not $22EB&$02, not $22EB&$04, not $22F1&$40 | – | 0 of 2 | did not start |
| 32-enter-1 | `0x32` | he comes in | not $22F1&$40, $238D = 0, $238E = 0 | 1404 | 2 of 2 | clean |
| 32-enter-2 | `0x32` | he comes in | $22F1&$40 | 1491 | 3 of 3 | clean |
| 37-step-1 | `0x37` | he steps on 656,264 | not $22DD&$02, not $2834&$01 | – | 0 of 3 | did not start |
| 37-enter-1 | `0x37` | he comes in | $22EB&$20, $22F2&$01 | 791 | 3 of 3 | clean |
| 38-enter-1 | `0x38` | he comes in | not $22AB&$40, not $22EB&$02, not $22EB&$04, not $22F1&$40, $238D = 0, $238E = 0 | 1840 | 2 of 2 | clean |
| 39-enter-1 | `0x39` | he comes in | not $22E5&$08, not $22EB&$08, $22EB&$20, not $22F1&$40, $2356 = 3, $237B = 5, $237C = 0, $238D = 0, $238E = 0 | 1059 | 2 of 2 | clean |
| 39-enter-2 | `0x39` | he comes in | $22E5&$08, $22EB&$08, $22EB&$20, $2355 = 1, $2356 = 1, $237D = 4, $237E = 0, $238D = 1 | – | 0 of 2 | did not start |
| 3e-step-1 | `0x3E` | he steps on 1232,200 | not $225F&$08, not $22EE&$04 | 764 | 2 of 2 | clean |
| 3e-step-2 | `0x3E` | he steps on 1360,296 | not $225F&$08 | 300 | 2 of 2 | clean |
| 3f-enter-1 | `0x3F` | he comes in | not $2260&$20, not $2260&$40, not $22EB&$04, $22EB&$20, $238D = 0, $238E = 0 | 1991 | 3 of 3 | clean |
| 3f-event-1 | `0x3F` | somebody there dies | $2260&$20, not $2260&$40, not $22EB&$04, $22EB&$20, $238D = 0, $238E = 0 | 1124 | 1 of 1 | clean |
| 3f-enter-2 | `0x3F` | he comes in | $22EB&$04, $22EB&$20 | 680 | 1 of 1 | clean |
| 43-press-1 | `0x43` | B at 408,232 | $22EB&$08, not $22F9&$02, not $2834&$01 | – | 0 of 1 | did not start |
| 46-enter-1 | `0x46` | he comes in | $225D&$02, not $2287&$20, $22EB&$20, $22EC&$20, not $22EE&$01, not $22F1&$40, not $22F2&$01, $238D = 0, $238E = 0 | 4202 | 2 of 8 | clean |
| 46-press-1 | `0x46` | B at 544,208 | $22EC&$20 | 4202 | 1 of 1 | small, large |
| 46-event-1 | `0x46` | somebody there dies | $22EC&$20 | 4202 | 1 of 2 | small |
| 46-press-2 | `0x46` | B at 496,160 | not $22EC&$20 | 689 | 1 of 1 | clean |
| 46-enter-2 | `0x46` | he comes in | $225D&$02, not $2287&$20, $22EB&$20, not $22EC&$20, not $22EE&$01, not $22F1&$40, not $22F2&$01, not $22F9&$10, $238D = 0, $238E = 0, $238F = 0, $2390 = 0 | 347 | 1 of 1 | clean |
| 46-enter-3 | `0x46` | he comes in | $225D&$02, not $2287&$20, $22EB&$20, not $22EC&$20, not $22EE&$01, not $22F1&$40, not $22F2&$01, $22F9&$10, $238D = 0, $238E = 0 | 1101 | 1 of 1 | clean |
| 46-enter-4 | `0x46` | he comes in | not $225D&$02, not $2287&$20, $22EB&$20, $22F1&$40, not $22F1&$80, not $22F2&$01, $238D = 0, $238E = 0 | 4202 | 4 of 4 | large |
| 46-enter-5 | `0x46` | he comes in | not $225D&$02, not $2287&$20, $22EB&$20, not $22EC&$20, not $22EE&$01, $22F2&$01, not $22F9&$10, $238D = 0, $238E = 0 | 3898 | 1 of 12 | clean |
| 48-enter-1 | `0x48` | he comes in | not $2264&$20, $22EB&$20, $22F8&$02, not $22F9&$20, $238D = 0, $238E = 0 | 513 | 2 of 2 | jerk |
| 49-enter-1 | `0x49` | he comes in | $22EB&$20, not $22EE&$01, $22F8&$02, $238D = 0, $238E = 0 | 1282 | 2 of 2 | clean |
| 4a-press-1 | `0x4A` | B at 272,152 | $2867 = 0, $2868 = 0 | – | 0 of 1 | did not start |
| 4a-enter-1 | `0x4A` | he comes in | $22F1&$40 | 4202 | 3 of 3 | clean |
| 4d-enter-1 | `0x4D` | he comes in | $225F&$20, not $22DC&$08, $22EB&$20, $238D = 0, $238E = 0 | 1381 | 2 of 2 | clean |
| 4d-enter-2 | `0x4D` | he comes in | not $225F&$20, not $22DC&$08, $22EB&$20, $238D = 0, $238E = 0 | 1425 | 3 of 3 | clean |
| 4f-step-1 | `0x4F` | he steps on 216,584 | – | 319 | 1 of 1 | clean |
| 4f-step-2 | `0x4F` | he steps on 104,360 | – | 329 | 1 of 1 | clean |
| 54-enter-1 | `0x54` | he comes in | $22EB&$04, $22EB&$20, $238D = 0, $238E = 0 | 686 | 1 of 1 | clean |
| 55-step-1 | `0x55` | he steps on 1248,592 | not $22E0&$20 | 285 | 1 of 1 | clean |
| 57-step-1 | `0x57` | he steps on 864,640 | not $22E2&$80, $22E3&$01, $2839 = 0, $283A = 0 | – | 0 of 1 | did not start |
| 57-step-2 | `0x57` | he steps on 1040,456 | not $22E3&$20 | 1340 | 1 of 1 | clean |
| 58-step-1 | `0x58` | he steps on 272,312 | not $22D8&$40, not $2834&$80 | 467 | 1 of 1 | clean |
| 59-step-1 | `0x59` | he steps on 328,944 | $237F = 1 | 441 | 1 of 1 | clean |
| 59-step-2 | `0x59` | he steps on 328,944 | $237F = 0, $2380 = 0 | 438 | 1 of 1 | clean |
| 5b-enter-1 | `0x5B` | he comes in | $22EB&$20, $22F2&$01 | 717 | 1 of 2 | clean |
| 5e-step-1 | `0x5E` | he steps on 176,216 | not $22DD&$01, not $2834&$01 | 564 | 1 of 1 | clean |
| 61-enter-1 | `0x61` | he comes in | not $22EB&$02 | – | 0 of 2 | did not start |
| 62-step-1 | `0x62` | he steps on 328,288 | not $2834&$01 | 2131 | 1 of 1 | jerk, zoom |
| 62-event-1 | `0x62` | somebody there is spoken to | not $22DC&$01, $22EB&$20, not $22F5&$20, $252F = 1 | 1611 | 1 of 1 | clean |
| 63-enter-1 | `0x63` | he comes in | not $22DC&$01, $22EB&$20, not $22F2&$01, $234B = 1, $238D = 0, $238E = 0 | 4202 | 4 of 4 | clean |
| 63-enter-2 | `0x63` | he comes in | $22EB&$20, $22F2&$01 | 1087 | 1 of 1 | clean |
| 65-event-1 | `0x65` | somebody there dies | not $22B2&$04, $22EB&$20 | 28 | 1 of 1 | flat |
| 65-event-2 | `0x65` | somebody there dies | not $22B2&$08, $22EB&$20 | 28 | 1 of 1 | flat |
| 65-event-3 | `0x65` | somebody there dies | not $22B2&$10, $22EB&$20 | 28 | 1 of 1 | flat |
| 65-event-4 | `0x65` | somebody there dies | not $22B2&$20, $22EB&$20 | 28 | 2 of 2 | flat |
| 65-event-5 | `0x65` | somebody there dies | not $22B2&$40, $22EB&$20 | 28 | 1 of 1 | flat |
| 68-enter-1 | `0x68` | he comes in | not $22E9&$10, $22EB&$20, $22ED&$08, $238D = 0, $238E = 0 | 1109 | 1 of 1 | clean |
| 69-step-1 | `0x69` | he steps on 560,392 | – | 925 | 1 of 1 | jerk |
| 69-step-2 | `0x69` | he steps on 544,280 | – | 1376 | 1 of 1 | clean |
| 69-step-3 | `0x69` | he steps on 608,184 | – | 276 | 1 of 1 | clean |
| 69-step-4 | `0x69` | he steps on 592,72 | – | 1417 | 1 of 1 | clean |
| 69-step-5 | `0x69` | he steps on 496,152 | – | 351 | 1 of 1 | clean |
| 69-step-6 | `0x69` | he steps on 416,296 | – | 1515 | 1 of 1 | clean |
| 69-step-7 | `0x69` | he steps on 336,424 | – | 1275 | 1 of 1 | clean |
| 69-step-8 | `0x69` | he steps on 384,440 | – | 161 | 1 of 1 | clean |
| 69-step-9 | `0x69` | he steps on 760,200 | – | 293 | 1 of 1 | clean |
| 69-enter-1 | `0x69` | he comes in | not $225A&$20, $22EB&$20, $22EF&$40, not $22F1&$40, $238D = 0, $238E = 0 | 4202 | 1 of 1 | clean |
| 6c-enter-1 | `0x6C` | he comes in | $22EB&$20, $22ED&$08, not $22EE&$01, $238D = 0, $238E = 0 | 3319 | 1 of 1 | clean |
| 6c-press-1 | `0x6C` | B at 272,408 | not $22E0&$01, $2469 = 1 | – | 0 of 1 | did not start |
| 6d-event-1 | `0x6D` | somebody there dies | $22EB&$20, $238D = 0, $238E = 0, $2863 = 0, $2864 = 0 | 2110 | 3 of 3 | small |
| 6f-enter-1 | `0x6F` | he comes in | not $22DE&$10, not $22E5&$40, $22EB&$20, not $22EE&$01, $234B = 137, $238D = 0, $238E = 0 | 1580 | 1 of 1 | clean |
| 70-enter-1 | `0x70` | he comes in | $22EB&$20, $22EF&$08, $22F4&$02, $238D = 0, $238E = 0 | 1264 | 1 of 1 | clean |
| 77-enter-1 | `0x77` | he comes in | not $22DC&$08, $22DD&$02, $22EB&$20, $238D = 0, $238E = 0 | 601 | 2 of 3 | clean |
