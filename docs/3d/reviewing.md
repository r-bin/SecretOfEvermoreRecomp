# Reviewing a room and repairing it

**Why.** The owner found thirteen faults with a look (a palace that is a wedge, a throne that is a bent picture, stones in the air), and our own ratings had passed every one of them.
We had judged pictures from the one camera that always looks right: every fault of a shape is invisible from there. So the review asks the owner's questions, measures the body the
program really draws, and looks at it from the sides the game never shows.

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
| `review.mts <room ...>` | each fault of these: rule, place in the game's picture, the spot to see it from, numbers |
| `review.mts <room ...> --against <folder>` | what a change repaired and what it broke; the folder is a copy of `out/renderer/review` from before |
| `review.mts rules` | which rule of the biomes is broken in which rooms, after a run over all of them |
| `rooms/card.mts <room>` | the whole room in one picture: 2D, skeleton, bare with collision, bare from aside; its measures above |
| `review.mts show <room> whole` | the room from eight sides. **Look at this first:** what is a box, and what only looks like one, is plain at once |
| `review.mts show <room> <n ...>` or `x,y,w,h` | finding n: the game's picture, the view of somebody who stands there, four sides |
| `review.mts is <room@x,y,w,h> <form> "<name>" "<what it is>"` | names the drawings there: from now on they have this form in every room |
| `review.mts meant <room> <rule> <x,y,w,h> "<why>"` | looked at and right as it is. It is not told again, so the reason must convince somebody who was not there |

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
| Does something hang in the air? | `float`: dot by dot, is there ground under its foot | a crown has a trunk, a lamp a wall, a bridge two ends |
| Should this have a body? | `flat` (one cannot walk there, and it lies in the floor), `card` (large, alone, thin as paper) | a throne, a statue, a machine: yes. People and animals: no, they are flat on purpose |
| Is it still the game's picture? | `gone` (other colour or missing), `covered` | the 2D picture beside it: same mood, same things, nothing invented |
| Does it hold from every side? | `smear` (paint drawn out), `hole` | the four sides: shards, fans, streaks, needles |
| Walk through it | all of the above are measured from each place one gets to | start where the finding says, then the doors, the ways behind walls |
| Do the shadows make sense? | `shadow` (light stopped where nothing stands), `unlit` | lead each shadow back to what throws it |
| Is the same drawing the same thing everywhere? | `form`: what it is in most rooms, or what its name says | would somebody who saw it in the other room recognise it? |

Severity: **A** one sees while playing, **B** one sees when looking at the place, **C** a remark, listed with `--all`. A rule is a question, not a verdict: `lean` is right for a roof, `way` for a room where nobody
walks. Whoever says so writes it down with `meant`; whoever cannot give a reason repairs it.

## A drawing has one form

[forms.json](../../tools/renderer/review/forms.json) gives names to drawings: a half pipe is a round trough in every room that has one. The table holds hashes of graphics (as [tiles.md](tiles.md) does), a form
and one sentence. Forms: `level`, `upright`, `round` (its height changes across it), `trough`, `slope`, `box`. Some names carry more: `bed` (the middle cells of a half pipe), `lip` (its rounded end), `corners` (of a basin). Of a named
form the flange counts as the floor, and its paint is compared by the mean colour of 8x8 dots, for it lies on a curve. A `trough` is made by the mod itself, in every room that draws one
(`src/soe_maps3d_gutter.c`, from the generated `src/soe_maps3d_forms.inc`); the others are only checked. A named drawing that is something else anywhere is a fault, one unnamed that differs from
seven rooms out of ten is a question. Repairs belong where all rooms get them: `src/soe_maps3d_tiles.c` or a general rule, not one room's description.

## A finding that can be repaired

`0x59 A crooked at 640,276,48,61, seen from 546,250: the cliff's eastern end is crumpled between 22 and 96; it should stand upright, 48 high, like the piece west of it.`
Room, severity, rule, place, where to stand, what is there in numbers, **what should be there**. "Looks odd" and "check the wall" are not findings.

## Traps

- **The game's camera forgives everything.** A fault of shape is seen from the side or measured, never in the usual picture.
- **Numbers do not see meaning.** The old throne had no finding at all: it was even, closed and in its place, only it was no throne. The eight sides are not optional.
- **A repair moves faults.** `--against` a copy from before, always, and in the other rooms when a shared rule changed.
- **An exception hides faults.** Before the tool learns to be silent about something, look at the place from the side. Eight "false alarms" at crossings were pipes that ended in the air ([pipes.md](../renderer/pipes.md)).
- **The review's pictures have no light.** What is dark by a corner's value there is bright in the game. Look once in the running game (`lab.mts look`), too.
- **Whoever built it does not judge it.** The fixer never says that a map works; a fresh reviewer does.
