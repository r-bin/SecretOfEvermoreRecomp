# Reviewing a room and repairing it

**Why.** The owner found thirteen faults with a look (a palace that is a wedge, a throne that is a bent picture, stones in the air), and our own ratings had passed every one of them.
We had judged pictures from the one camera that always looks right: every fault of a shape is invisible from there. So the review asks the owner's questions, measures the body the
program really draws, and looks at it from the sides the game never shows.

**Whether a room is finished says [done.md](done.md) (2027-01-02): the gate, then the play view beside 2D.** This page explains the tools and how to find a cause. Its questions about all sides are asked of a kit's shared parts
([kits.md](kits.md)), once, at the pilot; what only they find stops no room.

```text
review.mts ──▶ map-3d-reviewer ──▶ findings ──▶ map-3d-fixer ──▶ build ──▶ review.mts --against ──▶ a fresh map-3d-reviewer: does the map work? ──▶ next map
 numbers        eyes, judgement                  one map at a time
```

## The tool

`node tools/renderer/review.mts` ([review.mts](../../tools/renderer/review.mts); its head lists all forms). All 122 rooms take under two minutes, one room a few seconds. It needs `lab.mts build` and
the lab's states; with `EVERSCRIPT` set to a checkout with a door graph it knows every door, and looks only from places one gets to.

| Call | Gives |
|---|---|
| `review.mts` | all rooms, the worst first; renews what is *usual* for each drawing |
| `review.mts <room ...>` | each fault of these: rule, place in the game's picture, the spot to see it from, numbers. Also what the room's most important objects change (`--objects 0`: not, `--objects 99`: every state) |
| `review.mts <room ...> --against <folder>` | what a change repaired and what it broke; the folder is a copy of `out/renderer/review` from before |
| `review.mts rules` | which rule of the biomes is broken in which rooms, after a run over all of them |
| `rooms/card.mts <room>` | the whole room in one picture: 2D, skeleton, bare with collision, bare from aside; its measures above |
| `review.mts show <room> whole` | the room from eight sides. **Look at this first:** what is a box, and what only looks like one, is plain at once |
| `review.mts show <room> <n ...>` or `x,y,w,h` | finding n: the game's picture, the view of somebody who stands there, four sides |
| `review.mts show <room> <x,y,w,h> --objects 12=1` | a place before and after object 12 goes into state 1: the broken wall, the open gate, the bridge that came down |
| `ledges.mts [room ...]` | where one stops before a rock and still sees ground beyond the line, and where a wall begins later than one stops ([terraces.md](../renderer/terraces.md#behind-a-rim)) |
| `objects.mts <room>`, `objects.mts check <room>` | what can change in a room, from the ROM; then each state in the running game ([objects.md](objects.md)) |
| `tunnels.mts <room>` | where one walks over somebody or below something, and whether the body carries both ([tunnels.md](tunnels.md)) |
| `tiles.mts <room>@<x>,<y>,<w>,<h>` | what each drawing there is, and how it has to stand ([tiles/](tiles/README.md)) |
| `review.mts is <room@x,y,w,h> <form> "<name>" "<what it is>"` | names the drawings there: from now on they have this form in every room |
| `review.mts meant <room> <rule> <x,y,w,h> "<why>"` | looked at and right as it is. It is not told again, so the reason must convince somebody who was not there |

`border` knows two faults: somebody stands on the mesh of a wall (what one sees at his feet belongs to a wall of the back layer, which never hides anybody), and a strip of floor between the end of the way and the wall (16 pixels
and more, in the south 24: there one stops 8 before everything). Rooms only scripts walk through have no collision at their houses; there it is a remark.

The program hands its triangles over through a pipe (`SOE_MAPS3D_MODEL=<file>`, at frame `SOE_MAPS3D_MODEL_FRAME`; 60 MB for a large room, nothing of it lands on the disk).
**Two grids:** the map's nodes go by the rows of the *picture*, for that is what the game's collision knows; a plan goes by the *ground*. A floor 48 high lies 48 further south in the plan.
Comparing the two without that shift gives nonsense in every room that has storeys.

## First: what is it, and what must such a room be?

Every room has a folder, [rooms/](rooms/README.md)`<room>`: what the place is, its shape, what to look out for. Its **biome** and **tags** bring rules ([biomes.md](biomes.md)): a room indoors is closed all round, its walls
stand at 90° and end at one height; a wood rises in slopes; a gourd is a body of its own. `review.mts <room>` measures them on the bare bones and prints them first:

```text
58   44  indoors        floor 0, walls 96 high  A 4  B 5  C 4  breaks there
  BREAKS there    Every widget its page names is there, as a body of its own.
                  crouching statue with a fire bowl at 174,95: part of the wall; ...
  holds: closed round upright square height floors apart stands
  look yourself: bare. ...
```

A broken rule weighs as much as an A: it is about the room, a finding about a spot. *Look yourself* are the rules no number answers. A rule that is wrong for one room gets `except` in its `room.json`, with the reason.

## The owner's questions

| Question | Measured by | What the eye has to add |
|---|---|---|
| Indoors or outdoors? | the first line of a room says it (`kOpenSky` in `src/soe_maps3d_world.c`) | is that true for this place? A balcony, a yard, a window |
| What should be a cuboid: palace, house, wagon, crate, wall, podium? | `crooked` (a wall in crumbs), `lean` (an even slope) | `show whole`: does each building look like one from the southeast *and* the west? A wedge that is even is only found by eye |
| Indoors: a hollow box cut into stone, two heights and nothing between? | `middle`, `south` | what stands between is furniture, or a fault |
| Is the floor level, all of it the same? | `floor`, `way` (it jumps under who walks) | stairs, galleries and pits are exceptions; name them |
| Does something hang in the air? | `float`: dot by dot, is there ground under its foot. A frond that bows out of its own thicket is none, and what [tiles/](tiles/README.md) calls a thicket is no rock and no wall: it is left out of `crooked` and `middle` too. What stands in water has its foot on the water; a path seen between the planks of a bridge is floor | a crown has a trunk, a lamp a wall, a bridge two ends |
| Should this have a body? | `flat` (one cannot walk there, and it lies in the floor), `card` (large, alone, thin as paper) | a throne, a statue, a machine: yes. People and animals: no, they are flat on purpose |
| Is it still the game's picture? | `gone` (other colour or missing), `covered` | the 2D picture beside it: same mood, same things, nothing invented |
| Is what 2D cuts off whole here? | – | a candlestick or armour behind a southern wall is drawn as its upper half: here it stands on its feet |
| Does it hold from every side? | `smear` (paint drawn out), `hole` | the four sides: shards, fans, streaks, needles |
| Walk through it | all of the above are measured from each place one gets to | start where the finding says, then the doors, the ways behind walls |
| Does it carry whoever walks on top, and leave room for whoever walks beneath? | `tunnel`: each place where the game's own levels cross, with a deck, a floor below it and 24 dots for a head | the Boy on both levels: `look <room>@x,y,1` and `,2` |
| Is it still whole when a gate opens, a bridge falls, a gourd is taken? | `object`: every state against the one before, at once and for whoever comes in later | `show … --objects`: did the wall really go, is there ground where it stood? |
| Is what hangs over us the canopy, all of it and nothing else? | `canopy`: leaves that lie on the way beneath them; pieces the program misses, or takes for canopy against the words in [tiles/](tiles/README.md) | `look … --canopy hidden`, then `marked`: what is gone or turquoise is what the program takes for canopy |
| Is it what the drawing is? | `tile`: a wall that lies, a floor that stands, a half pipe that is flat, against the words in [tiles/](tiles/README.md) | which of the two is wrong, the body or the words? Correct that one |
| Do the shadows make sense? | `shadow` (light stopped where nothing stands), `unlit` | lead each shadow back to what throws it |
| Do the marks of the ceiling lie at the ceiling? | `ceiling`: drawings with `"marks": "ceiling"` in [tiles/](tiles/README.md) that lie lower than three quarters of the walls | a rim on the floor is the top of a southern wall that is missing; a ledge over a door lies flat on the wall, over the door's middle |
| Is the same drawing the same thing everywhere? | `form`: what it is in most rooms, or what its name says | would somebody who saw it in the other room recognise it? |
| Is each piece tagged as what it is? | `part`: a wall, a floor or stairs taken for decoration or a widget, or the other way round, against [tiles/](tiles/README.md) | look at the purple and the orange of the skeleton: would somebody call that a decoration? |
| Does the wall stand where the way ends? | `border`: somebody walks on the mesh of a wall, or a strip lies between the end of the way and the wall's foot, in the south above all | the Boy pushed against each wall (`look <room>@x,y`), and `--collision on`: green up to the white line, red behind it |
| Does rock rise, or does it fall? | `ravine`: its paint gets darker row by row down to black, and yet it stands above the ground beside it. It should fall: a ravine or a pit, and the ground on both sides is one level | a ravine built as a wall with a plateau is an `A`, and so is a cliff that lies flat. The same drawing serves both: only what lies at the face's foot tells, black or lit ground |
| Is only the walkable ground flat? | `flat`, `tile` | each flat thing on red ground: what is it, and how thick would it be? |
| Is the room right without its decoration, and without its widgets? | `bare`: the place where each thing stood against the level ground around it: another colour or a dark spot, a straight edge along the map's squares between two tiles that lie side by side nowhere else in the room, a stump that still stands, a floor that rose or sank, a grey plug | `look <room> --decoration hidden --widgets hidden`: as if nothing had ever stood there. On water water, on earth earth, no shadow of a thing that is gone; walls and thickets, which the number leaves out, go on without a square edge |
| Is there black up to the ceiling outside an indoor room, and one height for its walls? | `middle`, `south`, `height` | `show <room> whole`: a room cut into a block of stone, a hut a cylinder cut into it |

Severity: **A** one sees while playing, **B** one sees when looking at the place, **C** a remark, listed with `--all`. A rule is a question, not a verdict: `lean` is right for a roof, `way` for a room where nobody
walks. Whoever says so writes it down with `meant`; whoever cannot give a reason repairs it.

## Beside the game's picture

**The room is there to be played, and the 2D game is what it is measured by** (owner, 2026-12-30). A shape may be right and the room still worse than before. Whoever reviews says of each place, 2D and 3D side by
side: does one find the way as fast, see enemies, doors, gourds and people as well, read the picture as easily? A bush that covers the way, a wall that hides a door, a dark corner that was light, a camera that shows less
of what lies ahead: faults, `A` when they cost the player something. Only then comes what 3D adds: depth, light, a little parallax. A room that adds nothing is a finding too: name the thing that should rise.

**The two openings are the yardstick,** for everybody sees them first: power on and wait (`attract`: `0x18` `0x0A` `0x19` `0x1A` `0x10` `0x54`), and New Game (`0x31` `0x02` `0x32` `0x03` `0x46`).
`scenes.mts record <scene> --pictures stills` puts 2D, 3D and skeleton side by side. New Game takes most of two minutes in one piece; as three calls at the same time, `--frames 1640-5860`, `5860-10820`, `10820-17600`,
each with `SOE_LAB_JOBS=2` and an `--out` of its own, less than one.

## Three things a still picture hides

1. **The room after something happened.** We looked at every room as one enters it for the first time. 1748 objects can change tiles, and the body is made of tiles. `objects.mts <room>` first: what is there to change?
2. **The way under the way.** The camera shows whoever is on top. `tunnels.mts <room>` names both, by the levels the game keeps for every tile; a tunnel is no matter of opinion.
3. **What lies below the leaves.** `--canopy hidden` (key right of 0 in the game). Holes and torn ground below a crown count: the light, the Boy and the skeleton all meet them.

## A drawing has one form

What each drawing *is* stands in [tiles/](tiles/README.md), one file a thing, in words, for every drawing of the game; `review.mts` holds the body to it. The table below is the smaller one of drawings the *mod builds* by name.

[forms.json](../../tools/renderer/review/forms.json) gives names to drawings: a half pipe is a round trough in every room that has one. The table holds hashes of graphics (as [tiles.md](tiles.md) does), a form
and one sentence. Forms: `level`, `upright`, `round` (its height changes across it), `trough`, `slope`, `box`. Some names carry more: `bed` (the middle cells of a half pipe), `lip` (its rounded end), `corners` (of a basin). Of a named
form the flange counts as the floor, and its paint is compared by the mean colour of 8x8 dots, for it lies on a curve. A `trough` is made by the mod itself, in every room that draws one
(`src/soe_maps3d_gutter.c`, from the generated `src/soe_maps3d_forms.inc`); the others are only checked. A named drawing that is something else anywhere is a fault, one unnamed that differs from
seven rooms out of ten is a question. Repairs belong where all rooms get them: `src/soe_maps3d_tiles.c` or a general rule, not one room's description.

## A finding that can be repaired

`0x59 A crooked at 640,276,48,61, seen from 546,250: the cliff's eastern end is crumpled between 22 and 96; it should stand upright, 48 high, like the piece west of it.`
Room, severity, rule, place, where to stand, what is there in numbers, **what should be there**. "Looks odd" and "check the wall" are not findings.

## Many rooms at once

The round through all rooms ([polish.md](polish.md)) works so, and stops at any time without loss:

- **Shared causes first.** What the tool finds in ten rooms is one repair in the C code or in a table, by one agent, before anybody looks at the ten.
- **Reviewers run side by side,** two to four rooms each, one frozen lab for all of them (`SOE_LAB=<name>`; two never the same room), `SOE_LAB_JOBS=2`. A reviewer gives a report back and writes nothing into the docs.
- **Fixers of rooms need no build and no worktree.** Each has rooms nobody else has, edits their `shape.json` (or its generator), and tries them with tables of their own:
  `rooms/shapes.mts --from <everscript> --out out/renderer/polish/<name>.inc`, a copy of `src/soe_maps3d_rough.inc`, and `SOE_MAPS3D_SHAPES=<the one> SOE_MAPS3D_ROUGH=<the other>` for `look`, `review.mts` and all other tools, with one frozen lab.
  They never write `src/*.inc`: they hand back which lines of rough.inc their rooms need, and whoever sent them builds the tables once, for all. **One** agent at a time changes the C code.
- **One hand writes the pages** ([polish.md](polish.md), [judged.md](judged.md), [bugs.md](bugs.md)): the one that sent the others.
- **State on disk after each batch.** A row of the table, a commit, then the next batch. The disk is small: a lab of 350 MB goes when its batch is done, its pictures into the archive first.

## Traps

- **The game's camera forgives everything.** A fault of shape is seen from the side or measured, never in the usual picture.
- **Numbers do not see meaning.** The old throne had no finding at all: it was even, closed and in its place, only it was no throne. The eight sides are not optional.
- **A repair moves faults.** `--against` a copy from before, always, and in the other rooms when a shared rule changed.
- **An exception hides faults.** Before the tool learns to be silent about something, look at the place from the side. Eight "false alarms" at crossings were pipes that ended in the air ([pipes.md](../renderer/pipes.md)).
- **The review's pictures have no light.** What is dark by a corner's value there is bright in the game. Look once in the running game (`lab.mts look`), too.
- **A script moves things back.** Some objects are held by the room itself (a lamp that blinks, a boss): the check says so and does not judge them.
- **The words can be wrong, too.** A `tile` finding is a contradiction, not a verdict. It measures a drawing by its own dots: a statue before it, or a railing one sees it through, does not count. Look at the drawing (`tiles.mts sheet <thing>`), then correct the body or the file, and say which.
- **Whoever built it does not judge it.** The fixer never says that a map works; a fresh reviewer does.

## Old beside new, before anything is merged

A room built anew is not better because it is new: in act 4 three rebuilt rooms were worse than what they replaced and went back (2027-01-01).

1. Keep the old table (`git show HEAD:src/soe_maps3d_shapes.inc`) and a copy of `out/renderer/review`.
2. Look at the same five places in 2D, old and new. Each thing that was better before is a fault of the new one.
3. `review.mts <room> --against <folder>`: explain every new finding, or repair it. **Numbers can mislead:** walls with a batter are low on purpose, and the estimate of the room's height takes the rocks in `0x12` and `0x79` for walls
   (48, then 96), so their totals rose from 122 to 220 and 205 while the rooms got better. The pyramid's `0x55`, with the same walls, has 197.
4. The rule `hole` counts first: no more than before, whatever the total says. The total misleads the other way too: built whole, the dining halls scored better and had lost the glass of their windows.
5. Only then merge that one room.
