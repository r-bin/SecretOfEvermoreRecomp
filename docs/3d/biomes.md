# What a room must be: biomes, tags, rules

**Why.** "Does this room look right?" cannot be answered without knowing what it is. A thicket may be a heap of slopes, a castle hall must not be. So every room has a folder
([rooms/](rooms/README.md)) that says what it is, and what it is decides which rules it is held to. The owner asked for it on 2026-12-30: *a folder for every room, a written description, a biome and tags, and a list of
rules for every biome which the reviewer can validate.*

```text
rooms/<room>/README.md   words: what the place is, its shape, what to look out for      ─┐
rooms/<room>/room.json   biome, tags, walls, floors, widgets, exceptions                 ├─▶ review.mts <room>: rules kept, rules broken, questions for the eye
the body the game draws ─▶ bones.mts: angles, rims, floors, what stands free, what is open ─┘
```

- **Biome:** exactly one. What kind of place it is; it brings the rules that matter most.
- **Tags:** as many as are true. Each says one thing about the room and adds rules or takes some away: `pit` asks for upright walls round a hole, `cut-away` excuses a low southern wall.
- **Rules:** one sentence that is true of a right room. The **tool** measures it on the *bones* only ([the parts of a room](../renderer/bones.md)): no paint, no decoration, widgets counted by themselves. Where nothing can
  be measured the rule is a question for the **eye**, and `review.mts <room>` prints it.

## How to use it

| You want to | Do |
|---|---|
| know a room | read its folder, then `node tools/renderer/rooms/card.mts <room>`: 2D, skeleton, bare room with collision, two views from aside, all measures, in one picture |
| judge it | `node tools/renderer/review.mts <room>`: first the broken rules, each with where to look, then the questions for the eye, then single faults |
| see where a rule is broken in the whole game | `node tools/renderer/review.mts rules`, after a review of all rooms |
| say that a rule does not hold in one room | `except` in its `room.json`, with a reason that convinces somebody who was not there |
| say that a piece is wall and no widget, or the other way round | `parts` in its `room.json`, then `node tools/renderer/rooms/pages.mts` and `lab.mts build` |
| change a room's height or floor on purpose | `walls` and `floors` in its `room.json`, in the same commit. They say what is *right*, not what the program does today |
| add a rule, a tag, a biome | [biomes.mts](../../tools/renderer/review/biomes.mts), then `pages.mts`, then the review of all rooms: a new rule that half the rooms break is a wrong limit or a big find, look at five of them |

**A limit is no taste.** `upright` asks for 90 % and not for 100 because a stair, a torch's bracket and a rounded corner are in every room. Do not widen a limit for one room; excuse the room.

## What the words mean in the picture

| Rule broken | Looks like this in the skeleton |
|---|---|
| `upright` | red or amber surfaces where a wall should be blue: a wedge from the floor to the wall's top |
| `round` | a floor that ends in grey on one side, with no wall to be seen from there |
| `height` | walls of one room in several heights, yellow rims that jump |
| `apart` | pink lines round a widget: it was drawn into the wall |
| `there` | nothing orange where the room's folder names a gourd, a pillar, a stall |
| `relief`, `cliffs` | one grey plane where the drawing shows a cliff |
| `closed` | magenta |

## First measure, 2026-12-30

All 122 rooms the program draws in 3D. 19 break no rule (`05 09 0D 15 1A 26 2B 2F 33 36 38 39 3D 48 5C 5F 66 70 7D`), 53 one, 27 two, 23 more: `11` six, `0F` five, `69 6E 6F 72 74 77` four. A room without a broken rule is not finished:
the questions for the eye and the single faults remain. New numbers: `review.mts`, then `review.mts rules`.

| The owner's case | Rule | Rooms |
|---|---|---|
| **Walls that are no walls** | `upright` | `55` `56` `57`: every side wall of the three mazes is a slope of 63°. `4E`: the house sides lean by 70°. Also `03 08 0A 0B 0F 11 12 19 2A 31 3A 4C 4D 62 6E 6F 75 79 7B 7E` |
| | `square` | `02 03 0F 10 11 31 32 4D 6E 6F 71 75 7B` |
| | `height` | `04 06 0F 11 19 23 29 2A 2C 2D 2E 3C 46 4D 52 64 68 69 6C 6E 6F 72 74 77 78` |
| **Gaps, open sides** | `round` | `4A`: a wall in the north and nothing else, `35` hardly more. `49 2E 64 0E`: no southern wall. Also `0F 11 14 18 1E 30 4B 5E 60 6E 6F 72 74 75 77 7A 7E` |
| | `closed` | `16` |
| **Widgets grown into a wall** | `there`: the widget is no body at all, it is part of the wall (or `flat`) | `58` both statues and the idol, `28` eight columns, `62` three wagons and the stage, `7C` four stone beasts, `42` `46` the great machines, `63` the curtains (flat). Also `00 07 13 14 2E 44 45 47 4B 4E 51 54 55 5A 64 69 72 73 74 77 78 7E` |
| | `apart`: a body, but one piece with the wall | `00 01 07 0A 0C 11 13 16 17 18 1B 1C 1D 20 23 24 2D 31 32 35 37 3B 3E 3F 40 43 44 45 46 47 4B 4E 54 55 56 6C 6D 71 72 73 74 77 7A 7B` |
| | `stands`: larger than its red tiles, or beside them | `0F 11 1F 21 44 54 5D 65 76 78` |
| **Flat, and should not be** | `relief` | `37`: the whole tower lies on the ground |
| | `cliffs`, `inclines` | `6B`: its rocks are flat. `07 1F 3E 41 59 5B 69`: cliffs that lean more than they stand. `27` |
| Crumpled rock | `even` | `22 25 27 4F 67 69` |
| No leaves overhead | `canopy` | `20 21`: the black crowns in the corners are not above the room |

**Where one repair helps many rooms:** the side walls of `55` `56` `57` are one form, the columns of the temple ruins (`23 24 28 2D`) look alike, and the low or missing southern wall is one rule ([halls.md](../renderer/halls.md)).

**What the tool cannot tell yet.** `apart` knows the seam, not whether a thing *should* lean on the wall: a bed or a shelf along it breaks the rule until its page says `"wall": true`. Where a room's page names no place for a thing
nobody misses it. `round` takes a way out for a gap where it is wider than half a side.

<!-- tables: written from tools/renderer/review/biomes.mts by tools/renderer/rooms/pages.mts -->
## The biomes

### indoor

A room somebody built: a hollow cuboid cut into stone, open at the top. People built it.

- Rules: `closed` `round` `upright` `square` `height` `floors` `carried` `objects` `apart` `stands` `there` `thing` `doors` `bare`
- Rooms: 00 0C 0D 0E 0F 10 11 12 14 1E 23 24 28 29 2A 2C 2D 34 42 43 44 45 46 47 49 4A 4D 51 54 55 56 57 58 5E 5F 60 63 6E 6F 71 72 73 75 77 78 79 7D 7E

### cave

A hollow in the rock: closed all round like a room, but round and uneven. Nature.

- Rules: `closed` `round` `height` `floors` `even` `carried` `objects` `apart` `stands` `there` `thing` `doors` `bare`
- Rooms: 18 2E 30 35 4B 64 6D 74 7A

### volcano

Rock, crust and lava. Nature.

- Rules: `closed` `cliffs` `height` `floors` `even` `carried` `objects` `apart` `stands` `there` `thing` `lava` `doors` `bare`
- Rooms: 3B 3C 3D 3E 3F

### jungle

Flat earth between thickets below a roof of leaves. Nature.

- Rules: `closed` `inclines` `floors` `even` `carried` `objects` `apart` `stands` `there` `thing` `trees` `bare`
- Rooms: 25 26 27 33 36 38 41 5B 5C 69

### forest

Paths between trees and undergrowth, often beside rock or water. Nature.

- Rules: `closed` `relief` `inclines` `floors` `even` `carried` `objects` `apart` `stands` `there` `thing` `trees` `bare`
- Rooms: 05 07 13 1F 20 21 22 2F 6B

### swamp

Dark water, islets and planks. Nature.

- Rules: `closed` `inclines` `floors` `even` `carried` `objects` `apart` `stands` `there` `thing` `water` `bare`
- Rooms: 01 40 65 66 67

### desert

Sand and rock under the open sky. Nature.

- Rules: `closed` `relief` `floors` `even` `carried` `objects` `apart` `stands` `there` `thing` `sand` `bare`
- Rooms: 06 1B 59 5A

### coast

A shore below a cliff. Nature.

- Rules: `closed` `relief` `floors` `even` `carried` `objects` `apart` `stands` `there` `thing` `water` `bare`
- Rooms: 04 4F 68

### town

Buildings, streets and courts under the open sky: full cuboids on level ground. People built it.

- Rules: `closed` `relief` `upright` `square` `floors` `carried` `objects` `apart` `stands` `there` `thing` `houses` `doors` `bare`
- Rooms: 02 03 08 09 0A 0B 1C 1D 2B 31 32 39 3A 4C 4E 5D 62 70 7B 7C

### garden

A lawn with hedges and bushes somebody keeps. People built it.

- Rules: `closed` `relief` `upright` `height` `floors` `hedges` `carried` `objects` `apart` `stands` `there` `thing` `trees` `bare`
- Rooms: 19 6C 76

### scaffold

Platforms, bridges and stairs high above the ground. People built it.

- Rules: `closed` `relief` `floors` `platforms` `carried` `objects` `apart` `there` `thing` `bare`
- Rooms: 16 17 1A 37 48

### picture

A picture for a scene, no room. Nature.

- Rules: `closed`
- Rooms: 50 52 53 61 6A

### test

The makers’ own test. Nature.

- Rules: `closed` `flat`
- Rooms: 15

## The tags

| Tag | Means | Adds | Takes away | Rooms |
|---|---|---|---|---|
| hall | one large room rather than many small ones |  |  | 23 |
| maze | many ways between blocks of the same height |  |  | 22 |
| several | several rooms on one map | `several` |  | 22 |
| garden | a garden before the house |  |  | 2 |
| hut | a round straw hut, from outside or inside |  | `square` | 5 |
| cut-away | the southern wall is cut away on purpose, to look inside |  | `height` `round` | 0 |
| stairs | floors joined by stairs or ramps | `stairs` |  | 35 |
| storeys | two floors or more, one above or beside the other | `storeys` `floors` |  | 36 |
| tower | far higher than wide |  |  | 4 |
| cliffs | rock faces | `cliffs` `height` `relief` | `inclines` | 24 |
| cave | a cave in it, or caves only |  |  | 5 |
| pit | holes, a shaft or a chasm | `pit` |  | 14 |
| canopy | leaves or crowns overhead | `canopy` |  | 19 |
| parallax | something far away that moves slower | `parallax` |  | 5 |
| endless | the map starts over at its borders | `endless` | `relief` | 1 |
| water | a river, a lake, a basin, the sea | `water` |  | 29 |
| lava | lava | `lava` |  | 5 |
| bridge | a bridge or planks one walks on | `bridge` |  | 12 |
| pipes | pipes one walks in or beside | `pipes` |  | 16 |
| columns | pillars or columns | `columns` |  | 27 |
| machines | machines, consoles, screens | `machines` |  | 13 |
| windows | windows that throw light | `windows` |  | 9 |
| beam | a lifting beam | `beam` |  | 10 |
| ring | a launch ring |  |  | 5 |
| bones | bones, ribs and skulls |  |  | 5 |
| giant | a creature as large as a house, alive or dead |  |  | 1 |
| ship | a ship |  |  | 1 |
| camp | tents and seats |  |  | 1 |
| boss | the place of one great fight | `boss` |  | 8 |
| scene | seen in a scene only: one place to stand, one view |  |  | 9 |
| dark | nearly black in 2D too | `dark` |  | 10 |
| night | by night: no sun |  |  | 11 |
| flat | flat on purpose | `flat` | `upright` `square` `height` `round` `relief` `inclines` `even` `doors` | 3 |

## The rules

| Rule | How the room should be | Asked by |
|---|---|---|
| `closed` | No gap: nowhere does one look through a wall or between two pieces of the room. | the tool |
| `round` | The room is closed all round: where the floor ends there is a wall, a drop, a door or a thing, in the south as well. | the tool |
| `upright` | Walls stand at 90°, all of them. No wedge, no slope that leads from the floor up to the wall’s top. | the tool |
| `square` | Walls look north, east, south or west, and meet in corners of 90°. | the tool |
| `height` | All walls end at one height, or at the few its page names. | the tool |
| `floors` | One walks on the floors its page names, and each of them is there. | the tool |
| `relief` | The room is not flat: where the picture shows a cliff, a wall or a house, something rises. | the tool |
| `flat` | It is flat on purpose. | the tool |
| `inclines` | Nature has mostly slopes: a bank, a thicket and a heap rise softly. | the tool |
| `cliffs` | A cliff is a cliff: mostly upright, flat on top, equally high all along; it may lean, it is no ramp. | the tool |
| `even` | A rock face is even: no crumpled paper, no saw teeth, no comb at the rim. | the tool |
| `canopy` | Leaves hang above people’s heads, on a layer of their own that moves on its own; below them the ground goes on. | the tool |
| `carried` | Whoever walks is carried: on top of a bridge or a rock and below it, each on his own level, and nowhere does the floor jump. | the tool |
| `objects` | What a script or a hand changes, a gourd, a door, a bridge, a wall that breaks, leaves the room whole: in every state, at once and for whoever comes back. | the tool |
| `apart` | A widget is a body of its own: it touches the wall at most, it is not one piece with it. | the tool |
| `stands` | A widget stands on ground nobody can walk on: it is as large as its red tiles, and its foot is on the floor. | the tool |
| `there` | Every widget its page names is there, as a body of its own. | the tool |
| `bare` | Without decoration and widgets the room is still whole: plain floor and plain walls, nothing torn. | the eye |
| `doors` | A door, an arch and a hidden way are openings one looks into, and the floor goes through them on one level. | the eye |
| `thing` | Every gourd, pot, chest, pillar and torch looks like its kind in every other room. | the eye |
| `houses` | A house is a cuboid with a roof: front, back and both sides, in one line with its neighbours. Who stands behind it is hidden by it. | the eye |
| `hedges` | A hedge is a full cube, rather higher than drawn: nobody may think one can step over it. | the eye |
| `trees` | A tree is one thing, trunk and crown together, with a foot on the ground. A wood ends in leaves, never in a straight line. | the eye |
| `water` | Water is one even level below its bank, and a wall beside it goes on below the surface. | the eye |
| `lava` | Lava and its crust are one level. Pools are small pits, nearly full, with upright edges. | the eye |
| `sand` | Sand is open and rises in low dunes. Stones lie on it, nothing floats. | the eye |
| `endless` | The ground has no end: no border, no jump and no flat strip where it starts over. | the eye |
| `platforms` | A platform has a rim, a side and something that carries it. Below it lies nothing but the depth. | the eye |
| `stairs` | A flight of stairs is one even slope that meets both its floors, with a side and a banister. | the eye |
| `storeys` | Who falls from an upper floor falls: the room below goes on under its edge, and light falls down, not up. | the eye |
| `pit` | A pit is a hole with upright walls, closed all round, in a floor that stays level up to its rim. | the eye |
| `pipes` | A pipe is round, a half pipe a thin round shell with a riveted strip on each side. Every end is joined to something. | the eye |
| `columns` | A column is round, whole from foot to capital, and free of the wall behind it. | the eye |
| `machines` | A machine is a body off the wall. A screen or a lamp is a light while it is on. | the eye |
| `windows` | Light falls through a window in the shape of its panes, and all windows of a wall throw it on one level. | the eye |
| `beam` | A lifting beam is light that stands free, no part of the wall behind it. | the eye |
| `bridge` | A bridge has a floor, an underside and posts or arches, and one looks through below it. | the eye |
| `parallax` | What is far away stands behind the room and moves slower: sky, clouds, the town below. | the eye |
| `several` | Each room of the map is whole by itself. The collision says which places are one room: where nobody can walk from one to the other, no wall and no lid joins them, only the level black ground of the map lies between. | the eye |
| `boss` | The creature stands out from the room in several depths, and the ground one fights on is clear. | the eye |
| `dark` | It is as dark as in 2D and no darker: one still sees where a wall stands. | the eye |
<!-- end of tables -->
