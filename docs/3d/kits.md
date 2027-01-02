# Kits: rooms are put together, not modelled

**Why.** 127 rooms are made of some 6,300 drawings, and 40 rooms hold 90 % of all cells. Still we had written over a hundred programs for single rooms, and the barrel's shared body stood in 4 rooms while 12 others went without. Each room repeated the
mistakes of the one before. A **kit** is the set of parts of one place in the game: its walls, stairs, doors, columns, furniture. A part is found by its drawing, built by one program, judged once. A room then is a short list
of what is special about it, and a repair in the kit is a repair in every room.

```text
 kit's parts ──▶ one pilot room ──▶ fresh reviewer ──▶ owner sees one sheet ──▶ its other rooms, three at a time ──▶ gate, reviewer
      ▲                                                                                     │
      └──────────────────── the same fault in two rooms goes back into the part ◀───────────┘
```

## What there is

[kits.json](kits.json) puts every room into exactly one kit, with its programs, its pilot and its state. Ask the tool, do not read the folders:

| Call | Gives |
|---|---|
| `node tools/renderer/rooms/kits.mts` | all kits: state, pilot, rooms, how many of its parts are shared |
| `node tools/renderer/rooms/kits.mts plan [kit]` | **what to build next:** the drawings without a shared body, by how many rooms wait for them |
| `node tools/renderer/rooms/kits.mts brief <room>` | **the page to start a room with** (4 KB): what it is, which bodies it can have today, what the owner said of it, our lessons. It stands in for reading `owner-rules.md`, `lessons.md` and `polish.md` |
| `node tools/renderer/rooms/gate.mts <room>` | whether it may go to a reviewer, and the sheet 2D beside ours |

**State:** `open`, no room of it has passed yet: build the pilot, nothing else. `piloted`, a fresh reviewer passed the pilot: its rooms may follow. `approved`, the owner saw it.

## A new room from a kit

1. `kits.mts brief <room>`. Has it a twin that works? Same program, mirrored or moved; stop here if that is all.
2. Its program is `out/renderer/rooms/<room>/gen.mts` and should look like this:
   ```ts
   const d = openDecoder(), made = castle(d, { room: '60', high: 96, paint: …, black: … });   // the kit: floor, walls, doors, columns
   const things = furnish(d, planOf(d, 0x60));                                                // parts found by their drawing
   made.faces = [...made.faces!, ...things.faces];                                            // `gone` and `clean` the same way; then only what this room alone has
   ```
3. `shapes.mts --only <room> --out <file>` and `gate.mts <room>` with `SOE_MAPS3D_SHAPES=<file>`. No build.
4. **More than about 40 lines of its own?** Then something of it belongs in the kit: a part that is missing, or a choice the kit's program does not offer yet. Put it there, and look at the kit's pilot again.
   Coordinates of one room that correct what the kit made (`filter(f => !/^wall-240/…)`) are the sign: the kit read the drawing wrongly, and will in the next room too.

## A new part

Persona `kit-builder`. One part at a time, from the top of `kits.mts plan`:

1. Look at the drawing in three rooms that have it, and in the owner's rules (`grep` its name). Is it in some room's own `gen.mts` already, and good? Take it from there.
2. Write it as a function that **finds the thing by its tiles** (`namer`, `entries`, as in `tools/renderer/rooms/furnish.mts`) and gives back `faces`, `gone`, `clean`. No room number, no coordinates of a room: then it is ours and goes into git.
   Parameters for what differs from room to room: height, paint of the sides, a direction.
3. Prove it on the pilot from eight sides (`review.mts show <room> whole`): here the skeleton decides ([done.md](done.md)).
4. Register it: `mesh` with `"kind": "built"`, `by`, `as`, `in` in the thing's file under [tiles/](tiles/README.md), then `tiles.mts index`. From then on `brief` offers it to every room. **A part nobody can find is a part somebody builds again.**
5. A test with a made-up room for what it computes (`tests/rooms-3d.test.mts`), and one line in the kit's table of traps, if it had one.

## Bringing old programs in

Under `local` in kits.json stand programs several rooms share that are not in git: on one disk, lost with it, unknown to everyone else. When you touch one, move it to `tools/renderer/rooms/`, leave a room's coordinates in that room's
`gen.mts`, and move its name to `programs`. What traces a map dot by dot stays out of git ([what may be published](progress.md)).

## Order

1. **Castle** first: most rooms, and the owner has just settled how its walls, columns and doors look. Wall, column group, stairs with railing and lamp are its four parts that most rooms wait for.
2. Then the kits that are `piloted`, by how many rooms they have: cave, rock, nobilia, temple, jungle, swamp.
3. Then `open` ones: station (13 rooms rebuilt in one go before any of them worked, none passed), wood, slopes, podunk, ebon.
4. `single` last: no kit helps them.

Before a kit begins, its rooms go through `gate.mts --quick` once: some are finished already ([done.md](done.md)), and nobody has to touch them.
