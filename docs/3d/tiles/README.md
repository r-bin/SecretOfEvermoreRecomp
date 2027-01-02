# Every tile: what it is

Each 16x16 graphic the rooms use, in our own words: what one sees, what it is made of, what it is there for, which whole it is a piece of, and **how it has to stand in the 3D room**. A room is put together
from these graphics, so what holds for a graphic holds in every room that uses it: a riveted wall is upright and a half pipe is round below wherever they are drawn.

No picture, no map and no dot of the game is in here. A graphic is named by a hash of its dots, as the running game takes it ([tiles.md](../tiles.md)), and by the number the map editor of everscript-vscode has for it.

```bash
node tools/renderer/tiles.mts 5c@192,304        # what lies at a place: words, form, what the game does with it
node tools/renderer/tiles.mts 0003a496          # one graphic
node tools/renderer/tiles.mts find pipe metal   # things whose words hold all of these
node tools/renderer/tiles.mts sheet jungle/palm # pictures of a thing's graphics, in out/
node tools/renderer/tiles.mts say 0003a496 form=wall is=ground    # corrects the words of a graphic or a thing
node tools/renderer/tiles.mts move 0003a496 cave/rock-wall        # puts a graphic, or a whole thing, into another thing
node tools/renderer/tiles.mts check             # words, names, twice, missing
```

What the map editor knows is asked there and not collected again: which graphics are in use, their layer, collision, stairs, neighbours, animations, families, and the library of map objects
(`vanilla-index.ts`, `vanilla-related.ts`, `deco-catalogue.ts`).

Which drawing has which body, and which program builds it: [meshes.md](meshes.md). All things, set by set: [index.md](index.md). It is long; `find` answers faster.

## A file

`<set>/<thing>.json` is one thing with all its graphics. What is said at the top holds for each of them; a graphic only adds what is different.

| Field | Says |
|---|---|
| `says` | what one sees, in one sentence |
| `is` | the class: [ground, canopy, fixture, decoration, sprite](../classes.md) |
| `material` | what it is made of |
| `use` | what it is there for: floor, wall, canopy, door ... |
| `form` | how it has to stand in 3D, see below. A graphic that shows two things, one above the other, has both, from the top row down: `top, wall`. One the game uses both ways, bars as a floor here and as a grille in a wall there, has both too: `level, wall` |
| `looks` | which way a face looks: `s` towards the viewer, `sw`, `e` ... Only where it is not `s` |
| `widget` | the whole it is a piece of, as people call it: palm, gourd, hut, throne |
| `with` | other things of this folder it goes with |
| `tiles` | per graphic: `says`, which piece it is; its own `is`, `material`, `use`, `form`, `looks` where they differ |
| `mesh` | **how the thing stands as a body**, where many rooms show the same one: height, reach and depth, and the graphics row by row as they are drawn. A tool finds it by these graphics in every room and builds it from this one description, so it is the same mesh everywhere. The first: [nobilia/wall-support.json](nobilia/wall-support.json), built by `tools/renderer/rooms/supports.mts`. `"kind": "slope-wall"` is a wall with a batter: `high`, `side` (how far its foot stands out) and `period` (after how many dots its courses repeat) stand with its front, [works/sewer-wall.json](works/sewer-wall.json); its flanks and its top say which `part` they are and `of` what. `tools/renderer/rooms/sloped-walls.mts` builds it in the pyramid's mazes `0x55` `0x56` `0x57` and in the sewers `0x12` `0x79`. `"kind": "model"` names a body of its own instead: `model` is its file in `tools/renderer/models/` and its page in [3d-models](../../3d-models/README.md), `poses` says which rooms build it in which pose, `not` which rooms draw a scrap of it for something else. `tiles.mts` prints it with each of these graphics, and `check` finds a room that draws the thing and is in neither. The first: [nobilia/seated-beast.json](nobilia/seated-beast.json) |
| `mesh` with `"kind": "built"` | the program in `by` builds it: `as` says what body, `in` which rooms have it. All of them, with the rooms that draw such a thing and have no body yet: **[meshes.md](meshes.md)** |
| `marks` | `ceiling`: this drawing is used for the **upper bound of a room indoors** and nothing else: the rim on top of its walls, the ledge over a door. It is level and lies as high as the walls end, never on the floor (owner, 2026-12-31). All of these together draw the room's outline: take its form from them. `review.mts` finds the ones that lie low (`ceiling`) |
| `clean` | a graphic of the same file: the same ground in full light. This one has a painted shade, and gives way to that one while there is real light, in every room that has a `shape.json` |
| from the map editor | `no`, its number there; `game`, layer, collision, movement; `beside`, what is always drawn next to it; `biomes`, `rooms`; `frames`, the other pictures of one that moves |

**Forms**

| Form | In 3D |
|---|---|
| `level` | lies flat: a floor, a path, a rug, paint on the ground |
| `top` | level too, but raised: the top of a wall, a crate, a table, a plateau |
| `wall` | an even face, **upright, 90°** |
| `cliff` | rough rock or earth, as good as upright |
| `bank` | a slope between two heights: a river bank, a ramp |
| `stairs` | steps |
| `round` | an upright cylinder: a trunk, a column, a barrel, an urn |
| `pipe` | a cylinder that lies |
| `half pipe` | a pipe cut in half along its length, open above: round below as well |
| `ball` | round on all sides: a bush, a large fern, a boulder, a gourd |
| `dome` | the upper half of a ball: a cupola, a hut |
| `hull` | bent in one direction and steep: a ship, a capsule |
| `box` | a block of which this one graphic shows top and front |
| `card` | thin and upright: a fence, a small plant, a sign, a railing, a painted person |
| `lattice` | thin, upright, and one sees through it: bars, a wire fence, a bare scaffold |
| `pole` | a thin pole or rope that leans |
| `ladder` | upright, and one climbs it |
| `hang` | hangs over our heads with air below: leaves, an awning, an arch |
| `water` / `fall` | the surface of a liquid / liquid that falls |
| `opening` | a door, an arch, a window: one looks or walks into it |
| `hole` | a pit, or the nothing around a room |
| `shade` | a painted shadow, light, mist or spray: no body at all |
| `far` | a picture far behind everything: sky, a land deep below |

**Canopy** is what one walks beneath and is hidden by: crowns, leaves over a path, awnings, the upper half of an arch. The graphics of class `canopy` are what the key *Canopy* of the mod shows
(`src/soe_maps3d_canopy.inc`, written by `tiles.mts index`). A room's program asks the same words: `canopyOf` in `tools/renderer/rooms/canopy.mts` says cell by cell what is canopy, and the program only how high it hangs (`0x1F`). A tree's trunk is `fixture`; undergrowth that stands on shut ground and hides nobody is `ground`.
**All other classes** say what is wall, floor, decoration and widget: `src/soe_maps3d_says.inc`, written by the same call (`saysOf` in `tools/renderer/tiles/book.mts`). A wrong word here hides the wrong piece there.
In six rooms (`22 31 38 41 5b 6a`) the whole front layer drifts over the room at a pace of its own: there all of it is canopy, whatever its graphics are elsewhere, and no cell of it says anything of the ground below.

## What it is used for

- `review.mts` holds every room against it: a graphic that is a `wall` here and lies level there is a finding (`tile`), and so is a crown that is no canopy (`canopy`). [reviewing.md](../reviewing.md)
- Who models a room asks it first: `tiles.mts <room>@<x>,<y>,<w>,<h>`.
- A room's own folder says where things stand ([rooms](../rooms/README.md)); this one says what they are.
- **Wrong words are worse than none.** If a room looks right and the folder disagrees, correct the folder.

## Writing

What has no words yet comes in packages: `tiles.mts pack` draws pieces of rooms, each graphic with a code, in `out/renderer/tiles/<package>/` (the game's art: never commit it).

1. Read this page. Look at **every** `sheet-*.png`. Upper left: the piece as the game shows it. Upper right: the front layer with its codes, the back one dimmed. Lower left: the back layer alone with its codes. Both are lighter than the game where it is dark there.
   Lower right: green where one walks, red where not, `P2` another plane, `S1` stairs. Four small pieces may share a sheet.
2. `pack.md` has, per code, what the map editor knows: layer; `hides people`, `people stand before it` or, where nobody can stand, `over people`; open or shut, how often, `beside` its closest neighbours, the map object it belongs to.
3. Write `things.json` beside them: every code once, in the thing it is a piece of.

```json
{"things": [
  {"name": "woods/oak", "says": "An oak: a broad crown over the path, on a thick knotted trunk", "is": "canopy", "material": "leaves", "use": "canopy", "form": "hang", "widget": "tree",
   "with": ["woods/undergrowth"],
   "tiles": {
     "A1-A4": "leaves of the crown, upper row",
     "A9 A12": {"says": "trunk, knotted", "is": "fixture", "material": "bark", "use": "tree", "form": "round"},
     "B3": {"says": "foot of the trunk between roots", "is": "fixture", "material": "bark", "use": "tree", "form": "round"}}}
]}
```

4. `tiles.mts take <package> --try` until it finds nothing wrong, then without `--try`. Then `renew` and `index`.

Judge by the picture and the collision together (`P2`, green and red alone do not find a crown: most of a leaf roof lies over shut ground):

- A face that rises above a floor in the north of it is `wall` or `cliff`, also where it is dark. The level strip above it is `top`. Black beyond is `hole`.
- What stands on red ground and one can walk round has a body: `round`, `ball`, `box`, `card`. Paint on green ground is `level`.
- `hides people` over green is what hides somebody: canopy, or the upper part of a thing whose foot stands further south. Canopy hangs; the upper part of a column is still `round`.
- What grows on shut ground and hides nobody, a palm or a bush in a thicket, is no canopy however large its leaves are: `fixture`, `card` or `ball`.
- The layer alone says nothing: a bridge's planks lie on the front layer and `people stand before it`.
- Ground that is patched from two layers (a rounded path edge on the front layer) is `ground`, whatever layer it is on.
- One thing, one file: walls, floors and widgets apart; a machine or a statue is one file with all its pieces. A dozen to forty graphics are usual. Do not make one file for a whole room.
- Name it by what it is, not by the room. Look first whether it is there: `tiles.mts find <word>`; the same name adds to that file.
- Our own words. No names of the game's people or places beyond those the docs already use; nothing said by a character.
