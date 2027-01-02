# When a room is finished

**Why.** Until 2027-01-02 a room was held to two measures at once: "imperfections are fine" and "10 of 10 in the skeleton view, from every side". Nobody could finish one: after twelve days 19 of 127 rooms had
passed a fresh reviewer. The owner asked for work that is better, cheaper and easier to validate. So: **a shared body is judged once, hard, from all sides. A room is judged as it is played.**

## The three steps

| Step | Who | Good when |
|---|---|---|
| 1. **Gate** | the builder: `node tools/renderer/rooms/gate.mts <room>`, under a minute | it says `GO`: nobody falls, is hidden or loses the way, nothing of the game is missing, and with the depth off it is the 2D picture (under 1 %) |
| 2. **Play view** | a fresh `map-3d-reviewer`, with the gate's sheet: 2D left, ours right | every line below is a yes |
| 3. **Owner** | the owner, one sheet a kit, a question he can answer with yes or no for each picture | he says so. Only then `approved` in [kits.json](kits.json) |

**The play view, all yes or the room is not finished:**

1. It plays no worse than 2D: way, doors, gourds, enemies and people are seen as easily.
2. From the game's own camera nothing is torn, smeared, doubled, floating, cut off or invented.
3. The walls stand where the collision begins; whoever goes behind something is hidden, whoever stands before it is whole.
4. The same in every state of its objects (`objects.mts check <room>`) and in its recorded scenes (`scenes.mts record`).
5. Each thing that other rooms have too wears the shared body ([kits.md](kits.md)).

**What does not stop a room:** a fault only the skeleton or a tilted camera shows; `crooked`, `lean`, `middle`, `even` and other rules of shape without anything to see in the picture; a fault 2D has as well. They get a line
under *what is left* in [polish.md](polish.md), no repair. The skeleton stays the best tool to find the **cause** of what one sees.

**A shared body is held to more,** for it is seen in twenty rooms: eight sides, closed, upright, right paint on every side, *What a five looks like* in [bones.md](../renderer/bones.md). Once, at its kit's pilot.

## When to stop

- **Two rounds of repair a room.** Not finished then: keep the better of old and new ([old beside new](reviewing.md#old-beside-new-before-anything-is-merged)), write down what is left, take the next. A third round needs a new idea about the *cause*, or the owner's word.
- **The same fault in two rooms is no fault of a room.** Stop, repair the kit's program.
- **No marks out of ten.** A room is `finished` or `not: <the line above that is a no, with its place>`. Marks by whoever repaired it were wrong too often ([judged.md](judged.md)).
