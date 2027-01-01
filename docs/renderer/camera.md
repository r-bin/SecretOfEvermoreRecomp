# The camera, and scenes recorded frame by frame

**Why.** The camera is the game's own: the same place, the same framing, never turned. Depth asks for one thing the game does not have, the height at which the picture is drawn at its own size.
What lies higher looks larger, what lies lower smaller. A wrong height is a zoom nobody asked for: in the first scene of a new game the picture swung out over every roof of Podunk, and before the mansion
it sank into the doorway behind the Boy. Code: `src/soe_maps3d_camera.c`.

**The owner's rule** (2026-12-27): it zooms where the game's camera climbs or the Boy does, never because the room's shape changes below it.

## 1. How high it stands

`s = 600 / (600 - (y + z - 2 * level - cz))` is how large a dot is drawn (y height, z ground, `level` what this page is about, cz the middle of the picture; 600 is the depth *Normal*).

| The picture is about | Height |
|---|---|
| the Boy: the game's camera follows him, or a script turned it to where he stands, and he is shown | his floor, plus a half of how much higher the room is round him than under him, at most 48. In a hall his floor plus 16 (`kHall`) |
| somebody else (a script turned the camera to them) | the same with their floor, if one sees the ground they stand on |
| nobody (a scene that shows a place) | `FitsPlace`: `Climb`, the mean of what is painted there, the middle counting most, over more than a picture's height; but never more than 32 off what lies in the middle |

**On a pan it glides** (`Glide`). The game knows where its camera goes: a script writes the goal into `$242B` `$242D`, or it is where the one it follows (`$0F42`) is inside its dead zone again
(`$240F` to `$2416`, the room's box at `$23E9`). More than 24 pixels to go is a way of its own, and both ends are known: the height goes from the one to the other in step with the picture, softly at each end.

| On a way | Reason |
|---|---|
| It climbs only until the goal is within 24 of its own size | a twelfth too large nobody sees, a zoom everybody |
| What lies between moves it only where it is more than 24 off the curve | a flight over a roof is no zoom; along a street the camera waits for the tower at its end |
| When the goal moves, the curve is planned anew from where it is, with the slope it has | no corner |
| At most 2 pixels of height for each of the picture | a goal that changes at the last moment made it leap |
| A cliff on the way is climbed softly: the rate changes over 16 frames, and slows within 20 pixels of the goal (`kLag`, `kSoften`) | the camera stood, then rose at full speed with the edge of the cliff |
| Drawn scroll and camera (`$BF` `$C1`) more than 8 apart, less the quake at `$C5` | the arena from above scrolls at half speed: there it only follows |

**At his heels** (less than 24 to go) and while the picture stands still:

| Detail | Reason |
|---|---|
| The mean reaches 120 pixels up and down and 144 to the sides, with soft ends | no single ledge, awning or door moves it; along a house it climbs as evenly as the picture does |
| In a hall only floors one can walk on count | the picture swayed whenever it passed a wall |
| His floor follows through a spring without overshoot (`kSpring`) | he goes up stairs, the picture glides |
| His floor is held while he is hidden and the game's camera stands still | behind a door lies a floor that means nothing |
| What is painted anew near him is no new place (`PaintedNear`) | a door that opened beside him counted as a cut to another room |
| Fewer than 64 dots of him are nobody, 32 of anybody else (`GameShows`) | a foot beside the wall he is behind held the camera at his floor |
| From him to nobody only after 12 frames (`kGone`), and then along the way the picture goes (`kTurn` 20 pixels), not by the clock | a door shut behind him made the camera jump; a still picture must not zoom at all |
| A place left to make up is spread over the way: at most 0.4 pixels of height for each pixel the picture moves (`kMakeUp`) | the same |
| Only when more than 40 pixels are missing to *his* height does it come by the clock too, softly, 2 pixels a frame at most (`kFar`, `kFast`) | a long way over an abyss that ended at him left the picture 216 pixels below him, inside a wall (`0x17`; `0x48` and `0x70` alike) |
| Border follow (`Follow`) turns only sideways; at the southern border the picture is *shifted* up instead (`over_y`, up to 56 lines): towards where 2D shows the room's last row, gradually over the last 64 pixels of scrolling, and always so far that the Boy's feet stay 30 lines above the lower edge, before the status bar and not behind it, unless 2D has them lower, too (`kFoot`; 6 until 2026-12-31: at the southern walls of `0x2C` and `0x24` the bar covered half of him) | shifting `c->z` near the southern border tilted the perspective of tall south walls while walking up and down; without any shift what is near was larger and fell out of the picture: the roofs in the south of `0x0A`, and of whoever left there only the hair (`0x18` `0x5B` `0x08`). The shift moves the finished picture, angle and perspective stay. Where the south is black (`south` in `src/soe_maps3d_world.h`: `0x1E` `0x3C` `0x4D`) only the feet count, or the north would lose rows for more black. Indoors it counts half: the last rows are the rim of the southern wall, and the north paid for them with the tops of its columns (`0x64`). Outdoors it counts two thirds: whole, the picture of `0x1C` stood 43 lines too high and whoever one spoke to lost his head at its upper edge; at half the southern roofs of `0x0A` were a single line |
| While a script holds the camera, whoever 2D leaves outside its picture counts less from the picture's edge on, and 24 pixels past it no more | in `0x09` the Boy's feet lie 24 below the picture: shifted up for him, it lost the statue's head, its eyes and the first bursts |

**A white flash is a white picture** (`BurnOut` in `src/soe_maps3d.c`). Where every colour of the room has turned to white, the game shows one white sheet and swaps the room behind it (the laboratory of 1995 for that of the flashback).
With shading one saw the room as a chalk model, and the swap. On the way there nothing shines by its own bright dots any more (`white` in `M3dLighting`): the ornament on the mansion's roof stood in a glaring box.

## 2. Recording a scene

`node tools/renderer/scenes.mts record attract newgame` plays both openings headless in about 40 seconds (without a name: every scene there is, two minutes) and writes down, for **every frame**, the camera's height, how large the middle is drawn, the game's own camera, and for everybody in the picture:
place, plane, the floor he stands on here, where he is drawn, how many of his dots the game shows and how many we do.

| Scene | Rooms |
|---|---|
| `attract`: power on, touch nothing | `0x18` `0x0A` `0x19` `0x1A` `0x10` `0x54` |
| `newgame`: New Game, both names, until the player can walk in the laboratory | `0x31` `0x02` `0x32` `0x03` `0x46` |

It judges the camera against the game's:

| Finding | Means |
|---|---|
| `zoom` | it rises or sinks 2 pixels and more in a quarter of a second though the game's camera does not climb, nor the Boy |
| `against` | it sinks while the picture climbs, or the other way round |
| `jerk` | within four frames it takes up or loses more than half its speed, where the game's does not |
| `sway` | on one way it rises and sinks again |
| `whip` | it rises or sinks faster than the picture moves |
| `large` `small` | whom the picture is about is drawn above 1.25 or below 0.86 of his size |
| `hidden` | the game shows somebody, we do not, for a quarter of a second or more |
| `step` | somebody rises or sinks at once although he walks on |
| `jump` | walls or floors in the picture stand elsewhere from one frame to the next, though the game paints the same there: a rule read something that moves, or a door that opens |

**A finding of none is no picture seen.** The first version knew neither `jump` nor the white flash, called both scenes clean, and the wall over the machine still sprang back 128 pixels in the middle of the dialogue. So look, too:
`--pictures stills` puts the game, ours and the skeleton of evenly spread frames side by side (three minutes), `look <scene> <frame,frame>` any frames in ten seconds. `NN-<room>.png` charts the heights over time.

**All other scenes of the game,** 120 of them, are found and started by a tool: [the list](../3d/cutscenes.md). **A scene from a replay:** a row in `SCENES` of the tool: a replay (`tools/compare/replays/`), frames for saved states just before each new room, further cuts that only split long rooms among processes, the end. Then `record <scene> --states`.

## 3. The two scenes, before and after (2026-12-27)

| | Before | After |
|---|---|---|
| Findings in both scenes, by the checks of that day but `jump` | 44 | 0 |
| Findings of `jump` when that check was new | 6 | 0 |
| Camera over Podunk, `0x31` | swinging between 4 and 26 | 19 all along |
| Mansion `0x03`, from the lawn to the roof | through the hole of the door | 0 to 356, one even climb |

What it took besides the camera: the mansion's doorway and the pillars the pigeons sit on got floors; the laboratory's podium became a plate that floats, with its stairs ([halls.md](halls.md)); its machine, whose fans and lamps were taken
for a pool once they moved; the frame of a door that stepped 16 pixels forward while it stood open; the reflection of the ornament in the mansion's glass, which stood on the lawn as a hole in the wall.

## 4. Limits

- After a saved state is loaded a frame's number can be up to twenty off the replay's: `look` may show the game and us a few frames apart.
- Seen as numbers and still pictures, 4:3. Nobody has watched the scenes run in a window yet but the owner.
