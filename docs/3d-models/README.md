# 3D models: things built as bodies of their own

Most of a room's 3D comes from its tiles: a wall is upright, a floor lies. Some things are too round for that: a statue, a beast, a figure. They are **modelled**: one body, worked out once from the drawing,
and used in every room that draws it. This folder has a page for each, and below what we learned making them.

| Model | What | Code | Used in |
|---|---|---|---|
| [stone-dog](stone-dog.md) | The great stone dog of Nobilia, a greyhound that lies as a sphinx does | `tools/renderer/models/stone-dog.mts` | `0x08` `0x09` `0x36`, the world map |
| [furniture](furniture.md) | Bookcase, table, chair, throne, crate, barrel, banner; small things that stand up as little pictures | `tools/renderer/models/furniture.mts` | [meshes.md](../3d/tiles/meshes.md) says where, and where not yet |

**You found a thing that may have a model?** Ask its tiles: `node tools/renderer/tiles.mts <room>@<x>,<y>` prints *HAS A MODEL* with the code, the page and the poses. `tiles.mts check` finds a room that draws such a
thing and does not say it builds the model.

## Before you build

1. **Find out what it is.** Lay a photo of the real thing beside the drawing. The first body of the dog came from guesses at single tiles and looked like a frog. *Greyhound and sphinx* gave the pose, the long neck, the
   snout and the headcloth at once.
2. **Look at the whole drawing, without the room.** Cut it out at a large scale. Mark the outline, the joints of the stone, the dark hollows, the middle line. Note where it is mirrored.
3. **Find every place that draws it.** Search all rooms **and every state of their map objects**: the jungle's statue is an object that is off until late in the game, and a search of the plain rooms misses it.
4. **Show a concept and wait.** Pictures from the game's angle, from both sides, from behind and above, and the net alone. Changing a concept takes minutes, changing three rooms takes hours.

## What the drawing says, and what it leaves open

The game's camera looks down at 45°: a point at row `y`, `z` high, is drawn in picture row `y - z`. So the drawing fixes two of three numbers. **One is free: how far along the line of sight a point lies.**
Anatomy settles it, not the picture.

- Moving a part along the line of sight (as much south as up) never changes the game's view. Use it to give the body its right depth.
- Only the game's angle can be compared with the game. All other sides are our invention: say so on the model's page, and judge them by eye.
- A flat picture of the front, pushed back, looks right from the game's angle and wrong from everywhere else. Turn it before you believe it.

## How a model is made

`tools/renderer/models/sculpt.mts` has the tools, a model file has the numbers.

| Step | How | Why |
|---|---|---|
| Body | Balls and limbs, joined with soft seams (`ball`, `limb`, `join`, `cut`): a function that says how far a point is from the surface | Muscles flow into each other; a part is moved by changing one number |
| Outline | Trimmed along the line of sight to the drawing's outline | Exactly as large as drawn: nothing sticks out, nothing is missing |
| Net | `pieces`: four-cornered pieces of a few dots, finer at the head than at the body | The room's table has whole numbers only, and at most 12,288 faces a room |
| Corners | Of the eight whole points round a corner, the one nearest to the surface | Plain rounding crumples the skin |
| Paint, seen | `look` finds what the game's camera sees. Those pieces show the drawing at their own place | It is the game's own paint, alive: cracks, light and colour changes come by themselves |
| Paint, unseen | Plain stone and joints of the same drawing, the joints continued round the body | A mirrored or stretched front on the back is seen at once |
| Edge | A piece seen too flatly counts as unseen; behind the outline lies a rim of plain stone | Otherwise paint is drawn out to streaks, and the outline has holes |

## Using a model in a room

- **The same drawing at another place** is the same model, moved (`by`). Take the distance from the tiles, not by eye.
- **Another pose is another shape of the same model**, not another model. The jungle draws the dog without its throne and with folded forelegs: head, neck and trunk are shared.
- **A thing that breaks:** the same body in each state, and each piece stays as long as the game still draws something at its place. Every state needs its own pieces, so use a coarser net.
- **Who walks over it** needs a floor as high as the body, state by state; otherwise he walks inside it.
- **Take away what the tiles made** (`gone`), and say what lies under it (`clean`), or the old picture lies on the ground beside the model.
- **On the world map** the room's own faces are borrowed (`M3dBorrow`, `M3dLoanFaces` in `src/soe_maps3d_borrow.c`). Do not build a small one by hand: the two drift apart.
- **Link the tiles:** `mesh` in the thing's file, see [tiles/README.md](../3d/tiles/README.md).

## Checking

1. From the game's angle beside the drawing, dot by dot. 2. From all sides, painted. 3. The net alone: one closed body, no holes, no spikes. 4. In the running game from several places, as its light is not the
tools' light. 5. Every state of its object, and the recorded scenes it is in, with the old version beside it. 6. `review.mts`, `heights.mts --compare`, `passages.mts`. The review calls every round body *crumpled*,
since it expects even planes: look, then decide.

## A new model

Code in `tools/renderer/models/<name>.mts`, a page here with the same name, `mesh` in the files of its tiles, a row in the table above. No picture of it in git: they hold the game's art and stay in `out/`.
