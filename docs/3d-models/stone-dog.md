# The stone dog

The great statue of Nobilia's market square: a greyhound that lies as a sphinx does, in a pharaoh's headcloth, on a stepped throne in the moat. Approved by the owner on 2027-01-01 as concept C, after photos of a
greyhound at rest and of the Great Sphinx. General advice: [README.md](README.md).

Code: `tools/renderer/models/stone-dog.mts`. Tiles: [seated-beast](../3d/tiles/nobilia/seated-beast.json), [seated-beast-bursting](../3d/tiles/nobilia/seated-beast-bursting.json).

## Where it is

| Place | Pose | What is special |
|---|---|---|
| `0x08`, the market square | `throne` | The original: its numbers are this room's. Middle line at x 352 |
| `0x09`, the same square in the scene with Aegis | `throne` | 96 further west and north. Map object 3: 0 whole, 1 to 5 eyes and first cracks, 6 to 13 it breaks from the top. Same body, coarser net, one set of pieces a state. A man walks down over it: the floor follows its back |
| `0x36`, the first clearing of the jungle | `folded` | Map object 2, **off at first**, state 1 once one has the Windwalker. No throne: it lies on the ground on a dark slab. 144 further west, 160 further north |
| World map, at Nobilia's square | `throne` | The faces of `0x08`, borrowed: `M3dStoneDog` in `src/soe_maps3d_beasts.c`, 12.5 dots of the room to one of the map |

No other room draws it, in any state of its objects (all 127 searched). Its base's narrow side strip alone also lies in `0x2B`, which has no dog.

## What it looks like

| Part | In the drawing | In the model |
|---|---|---|
| Pose | Chest and head to the viewer, mirrored about the middle | Lies facing south, upright neck, haunches beside the croup |
| Head | Long narrow snout, two plates on the forehead, slanted eyes | A wedge with a flat top, 8 wide at the cheeks and 4 at the nose; hollow sockets |
| Ears | Small, pointed, upright, beside the crest | Thin blades, hollow in front, tips about 97 high |
| Headcloth | Three arched bands from ear to ear, a boss in the middle, two ends on the shoulders | The same as a body, closed at the nape |
| Body | Blocks with dark joints; the chest nearly black | Deep chest, narrow waist, round thighs. Joints go on round the sides: courses 11 high, blocks 18 long |
| Forelegs | On the throne stretched out beside the stairs, paws over its edge. In the jungle the same tiles upside down | `throne`: flat on the block, wrists bent over the edge. `folded`: back under the body |
| Throne | Brick top, dark leaning sides, a flight of stairs between the paws | 24 high, foot 96 by 95, top 74 by 74; a ledge below each paw |

**Our invention**, as the game never shows it: both flanks, the back, the nape, the underside and the tail, which lies along the back edge.

Seen pieces show the live drawing, the rest plain stone from the same drawing (`STONE`). Its net is 4 dots fine at the body, 3 at the head, 2 at the ears; in `0x09` 6, 4 and 3.

## Measured

2027-01-01, from the game's angle against the drawing:

| Room | Dots of the drawing | Empty in the model | Another colour | Faces in the room |
|---|---|---|---|---|
| `0x08` | 11,456 | 31 | 478 | 2,518 |
| `0x09`, whole | 12,480 | 1,065, mostly paving beside the stairs | 691 | 11,428 of 12,288 |
| `0x36` | | | | 1,963 |

- `0x09` has room for 860 more faces. A finer net there needs fewer states with pieces of their own.
- The recorded scene of `0x09` beside the version before: in frames 1520 and 1532 the man in yellow stands on the statue; before, it hid him. Bursts that lie on it drop when the stone below them breaks.
- The review calls the dog *crumpled* in both rooms. It is round on purpose.

## To change it

Change the numbers in the model, then build the descriptions of all three rooms and the table ([pipeline.md](../3d/pipeline.md)); the world map follows by itself. Look at all four places. The camera's view must stay:
move a part along the line of sight, or change the outline (`OUTLINE`, `DIP`) together with a reason from the drawing.
