# What the 3D work taught

Each line cost a wrong picture or a wasted hour. Read it before changing the renderer or describing a room, and add to it when something
surprises you. Wishes of the owner are in [owner-rules.md](owner-rules.md).

## Describing rooms

- **A drawing two rooms share must be described alike.** The fire pits' basin was 14 pixels high in one room and 48 in another, a wall
  to the light. `tiles.mts` names such pairs (`same drawing:`); treetops may differ, their height is not used.
- **A drawing of one colour means nothing alone:** the bay's plain water is the black void of `0x2C`. It is water beside water only
  ([tiles.md](tiles.md)). Compare the table before and after each batch: a line that vanishes or changes is a room that got worse.
- **A shore tile is not water.** Two rooms named whole shore tiles `water`; the sea then ended in squares. Only tiles that are all water count.
- **A beach is level with its water.** A river told as 4 below its sand drew thin dark lines along every cell. Only a drawn rim makes water sunken.
- **A thing on BG2 can go on behind BG1:** the market's baskets behind awnings, the painted monster in `0x77`. The tool keeps the covered
  dots of such a thing when it is told the clean ground there (`behind` or a fill).
- **The ground behind a wall is often drawn.** Where a front wall is on BG1, BG2 goes on behind it. A wall described for both layers drags that
  ground up with it as long streaks; with `"layers": "1"` the ground stays below and is seen over the wall.
- **A crown can lie on both layers.** Nobilia's trees have their rim on BG1 and their middle on BG2. Two things with the same foot, the BG2
  one `cut: "all"`: the game puts both on one sheet and fills the ground below from the cells beside it.
- **Where the ground is far below, a tree's foot is too.** In `0x70` (courtyard at -128) a foot read off the visible crown put the tree behind the
  house it grows in front of: foot = the row where the ground at that depth would be drawn, hidden or not.
- **Where a plateau hides the ground north of it,** its rim goes on the upper sheet (`lift`) with that ground below, 8 pixels past the seam, or
  a thin tear shows.
- **Generous rectangles are safe on BG1 only.** On BG2 they take the floor with them and tear holes into the plate.
- **Regular buildings are better computed than traced.** The pyramid read off point by point looked warped; from its few measurements (inner
  outline, wall height, mitred corners) every wall came out straight.

- **A drawing's measurements check each other.** In `0x78` the walls below both landings, both flights and the hall came out on one plane, with the heights
  the stairs give. When the numbers do not meet like that, one of them was read wrongly.
- **What one climbs behind windows needs the height of the front it is painted on,** or the camera stays below (`0x39`): a ramp of 1:1 with `stand` for the
  climber, and the dark sheet a little behind it.

- **What stands over black is described, not guessed.** Bridges, stairs between pillars, cabins on legs: every rule that lets the black fall away beside a path tears the path's own rim.
  The recipe is in [panels.md](../renderer/panels.md), *Bridges and platforms over a dark depth*. Four such rooms held a quarter of all jumps in the game.
- **Large rooms are one drawing repeated: find the piece, then write a program.** `0x48` is one cabin sixteen times, `0x17` is mirrored, `0x16` uses `0x17`'s tiles. Give each cell a word (floor, face, fringe,
  teeth), let the graphics carry the words to the next room, and make the pieces from the words. A mirror axis is worth measuring: 8 pixels off, and everything on the right side is one cell wrong.
- **Name what stands, not what lies.** `0x49` looked like it needed a line per girder. One level floor for all of it and lines for three machines did more.
- **What hangs and what stands on one edge look alike in the drawing** (a fringe of webs, a row of teeth). Ask which way the tips point. Teeth described as level became a pattern on the water.

## Changing the renderer

- **A limit that drops the rest without a word costs an hour.** 605 pieces, room for 512: the last 93 were missing and looked like wrong heights. Whoever writes a table checks it
  against the limit of whoever reads it.
- **The skeleton finds the place, the paint decides.** Leaves at the height of the canopy were perfect lines and terrible paint: steep and even is still a paint pulled long. Look at both before
  keeping a number.
- **A clean net is not a good room.** `0x4F` `0x69` and `0x6B` have no hole and no tear, and a player still sees a fault at once. The survey says where to look, never that a room is done.
- **A picture repeats itself to the dot.** Same state, same places, same seed: a room a change did not touch differs by 0.0 %. `tour.mts --out before`, change, `tour.mts --against before --out after`:
  30 seconds for 26 rooms, and only what differs has to be looked at.
- **Our own flat picture is no witness.** It showed a pale line round the moss of `0x69`, and I took it for the drawing; the game has none. `lab.mts flat` in several places of a new description comes before any comparison by eye.
- **What a rule picks "from the room" changes when the room's description does.** The river of `0x5A` got a gourd for its bed as soon as its rock was described. After a new description look at the water and the light too, not only at the rock.
- **Filling holes is wrong where the hole is meant.** Speck and gap filling copied scraps of the bridges into the abyss below them. A room says how deep its dark begins (`kAbyss`).
- **Try a rule for all rooms on all rooms, and only then keep it.** The bank of leaves was right in `0x27` at the first try; 54 other outdoor rooms had to show less than 0.1 % of change before it stayed.

- **A program at a new path starts 1.7 s late:** macOS checks it again, hard link or not, and a short run takes 0.4 s. The lab gave every run a new link; now a few places keep theirs
  (`takePlace` in `tools/renderer/lab.mts`). The program changes into its own folder, so running one copy from elsewhere draws nothing: only the comparison of all rooms showed it.
- **Never build while another run of the same lab goes on.** It copies a program that is half written ("Unknown system error -88") or measures two programs in one
  go. Long comparisons get a lab of their own: `SOE_LAB=compare`, `freeze`.

- **Look once with the grid and the lamps on:** the owner plays that way. Whatever asks for `kM3dArt` vanishes under the grid; first the water
  did, then all of the weather. Exclude the *Surfaces* and skeleton views instead.
- **A comparison with oneself always passes.** The shot named `game` can hold our own picture when a frame is shown twice. Compare the frame
  dump of a run with the mod against one without. For the same reason a tool deletes old dumps first: a run that never started once "passed".
- **A shape is asked only inside its box** (`Reach` in `src/soe_maps3d_tiles.c`). `0x06` has 80 x 82 cells and 60 shapes: asked
  everywhere, each build of the model stopped the game for a second; now 0.14 s.
- **What moves is not always light.** Glints on sand and sea were taken for flames, and so was the "rested" flash of a character. A light needs
  its colours **and** a reason; when in doubt there is none.
- **BG1 can lie under BG2.** The slope seen through the pyramid's water is on BG1 without priority: it is the bed, not a cover.
- **One scroll per frame is not enough.** `0x52` changes it down the screen by an interrupt; the registers hold the last band's value.
- **The same blue can come from two palettes** in one shore tile. Count colours by palette.

- **A rule for all rooms is cheaper than all rooms.** Better wall heights and 40 lines by eye did for 90 rooms what descriptions
  would have cost millions of tokens. Describe a room when it deserves more than rough.
- **A higher wall comes through whatever hung above it.** `0x38`'s sheet of leaves hung at 44; walls of 96 pushed plants through it. No eye
  saw it, `flat` did: run it over **every** room after a change of the general rule.
- **Ask the colour before the shape.** A thin rim and a thin pillar have the same outline; only the rim is painted with the colour of the black
  beside it. That one question replaced several rules about widths.
- **Smoothing columns hides one fault and makes another.** Averaged heights turned straight walls into waves; take the height of the wall behind.
- **A tile knows its place in one thing only.** See the zigzag pillars in [world.md §3](../renderer/world.md).

- **Depth read off a drawing can be too flat.** Artists squash circles. Where a body must look round, give it its own depth and take only the paint
  from the picture; `2d` then needs the sheets instead ([huts.md](../renderer/huts.md)).
- **Compare sizes in the picture, not in the model.** Perspective enlarges what is high; a hut with the drawing's measurements looks far too tall.
- **To check hiding, count.** For each character: dots drawn, seen in 2D, seen in 3D, and what kind of dot hid the rest. Over all rooms that took
  a minute and named 20 places; most were only characters past the picture's edge, which perspective moves outward.

- **What depth uncovers was never meant to be seen.** BG2 below a canopy holds odd pieces of leaves with hard edges; they were the "torn grass" of the
  village. Look at each layer alone before blaming the heights.
- **Some drawings are no part of the ground.** No heights made the gourds and flowers right; taking them off the sheet did ([props.md](../renderer/props.md)).
- **Where everything blocks the way, ask the palette.** In the volcano lava, crust, pipes and wall are all blocked, and the general rule made hills of them.
  One material has one palette: four numbers told them apart.
- **An upright edge needs a cut, a side and a ground behind it.** Averaged corners smear the lava up the rock; a cut alone shows black beside it.
- **A pattern that turns with the current is torn to noise at a junction.** Use one pattern per axis and mix them.
- **"Outdoors" is no property of plants.** `0x36` has a roof and the same flower beds. Tie a rule to the thing it is about.
- **The planes tell rims after all.** They do not say how high a floor lies, but bits 6 and 12 of the collision word say where one walks behind an edge
  ([terraces.md](../renderer/terraces.md)).
- **Look at the animation list before searching a picture.** The mushroom and the face were in no map: the game draws them only for a part of the time.
- **A height of 0 in the middle of a rock has a source: print it.** Three plausible rules were written for the pit of `0x07` before the values showed that it was
  copied from the path behind the rim.
- **Fill from the nearest, not from the north.** A fill in reading order carried one high rim down the whole room.
- **A light on a corner counts only where the painter is told so.** Dark sides did nothing for a long time: `M3dDraw`'s `lit` was off for ordinary rooms.
- **A straight cut through a person is a rule about their feet,** no thing that stands there: a roof on the floor hid all that is 12 pixels above them and lower.

## Measuring (2026-12-24)

- **The survey names the work:** `survey.mts` measures the net of every room in half a minute. Seven rooms held more than a third of all jumps; done first, they took the game from 451,000 to 288,000.
- **Tears and jumps are two illnesses.** A tear is a floor and a wall that do not share their points (pits, `0x27`). A jump is one sheet over two heights (rock, machines). Closing halls cured tears, cutting pieces
  out cures jumps.
- **Stand where the fault is, and wait for the camera.** It follows slowly: at frame 130 it was still on its way in long rooms, and pictures "of" a place showed another. 300 is safe.
- **`flat` is the test for a description too.** Over 1 % means a piece covers another or is one row off. The picture of the difference shows which at once.
- **Start one run alone after a build,** then several: three programs that start at the same moment on a new file failed with "Unknown system error -88".
- **Look at both layers apart, with each cell's palette and whether one can stand there,** before writing a line. Nearly every wrong line came from taking BG1 for BG2.

## Heights, found with the maps (2026-12-24)

- **A map of the heights shows in a second what twenty pictures of a room hide.** Look at it before and after a change.
- **A picture of the wrong plane shows a wrong room.** `look` and `tour` put the Boy on the collision plane of the place itself; where two ways cross, say it (`17@232,400,2` is the path below the bridge). Before, he
  kept the plane of the door he came by and shimmered through the bridge he should have stood on.
- **Ask the game's data before the paint.** Tunnels: the collision plane of each character says who is above and who below; the walkable cells drawn behind BG1 are the mouths.
- **The same colour can mean two things on two layers.** Lava round islands lies on BG1, tunnels' black too: a rule that reads BG2 only leaves squares.
- **A painted shadow can be one single colour.** In `0x3D` it is one index of the palette, so it can be told from the pipes dot by dot.
- **Compare `flat` with nothing else set.** Widescreen or lamps in the shell gave 80 to 97 % in every room.
- **About one start in a hundred of the headless program hung** before its first line of output, in any room; 456 starts later it had not come back. Cause unknown:
  `heights.mts` stops such a run after 8 s and starts it once more.
- **Storeys above each other need no true heights.** In the stair tower of `0x6E` the picture says 64 a landing; with that every landing floats far before the wall
  below it, and depth tears them apart. A landing that is as high as the face painted below it (48, 72, 96, 128) ends exactly on the next floor: nothing tears, and the flat picture is the same.
- **A line that guesses for the whole room (`Hall`) goes when the room gets a description:** it went on hanging the north wall's pennants on the sides.
- **A town house in its true height covers whoever stands beside it.** Lower floor upright, upper floor 16 further back, the roof an eighth of a dot
  a row, dormers leaning at 0.6. Straight edges matter, the true height does not.
- **Shapes on a lifted roof are lifted too, and follow the painted outline.** Roof and dormer share one sheet: a later shape without `lift` takes the
  lift from the dots below it, and a rectangle round a dormer bends the roof beside it.
- **Describe the wall behind a lifted house.** The guess loses it, and from the terrace above one sees the gap.
- **A light beam that runs down at a slant is the top of a slab square to the wall**, and what is below it its face: read the plane off its foot (`0x4E`: 64 wide, 96 high,
  every 128 rows). Split it where it leaves the wall: over the wall `lift`, over the floor none. The same for a rope from wall to wall.

## Net, light and speed (2026-12-25)

- **Compare dot by dot before you call a faster program the same.** Build the old one into a lab of its own (`SOE_LAB=base`, `lab.mts freeze`), run both with one seed, subtract. By eye three
  mistakes had looked right: a light that lagged two frames, a wall one dot off, a cloud's edge.
- **Look at the options the program is built with first.** The lab had compiled the mod with `-O1` for weeks, and the CMake default gave the renderer no more than the rest. Two options were a tenth of a frame.
- **Close a seam only where one looks into nothing.** As real walls the joining pieces hid the floors that halls show beneath their walls. Drawn last, into holes only, they cannot be wrong (`kM3dFills`).
- **A fault that looks like a hole may be a wrong name.** An orange thread in the volcano's rock was no crack: another room calls that corner tile an animal, so it stood upright and lava shone past it. Ask what covers
  the dot (which triangle, which texture) before you search the net.
- **The wolf in two halves:** his back has the same two tiles as the HUD's faces (`$080`, `$082`). Whoever recognises a sprite by its tile must first ask whose sprite record drew it.
- **A comment left open in `soe_maps3d_rough.inc` swallows the lines after it.** Two blocks of `0x7D` were missing in the game, but there when tried with `SOE_MAPS3D_ROUGH`, which reads line by line. `tests/rooms-3d.test.mts` looks for it.
- **An outline evened out over 20 rows looks right, one that follows every dot does not:** painted slopes are little stairs, and each step throws a tooth.
- **Lines beat code for one room, code beats lines from the third room on.** Seven testers wrote 300 lines in three hours; what they called "no line can cure" was nine causes in the code, and each cured several rooms.

## A room's number and its map change at different times

While a room changes, the number in WRAM is the new room's and the map may still be the one before, often a smaller one. Whatever takes rectangles from the room's lines (`soe_maps3d_rough.inc`) must
cut them to the map in hand. Four places did not (`M3dBlocksStand`, `M3dPosts`, `M3dGaps`, `Shells`) and wrote behind their arrays: replay 01 with 3D on crashed in the middle of a scene, at a place that had
nothing to do with it. Found by a build with `-fsanitize=address`; then the lines of all rooms were laid over the maps of eight, so that no fifth place is left. **After a new kind of line do both again.**

## Working with agents

- **A tester needs about two minutes and 40,000 tokens a room** (six to twelve places, paint and skeleton): two of them rated 9 rooms in ten minutes. The 57 rooms without a rating would take four testers half an hour.
- **Give each tester a lab of its own** (`SOE_LAB=va`, `lab.mts freeze`), or the next build changes the program under it in the middle of a room.
- **A tester who names the cause and one line to try is worth more than one who describes.** Ask for places in map pixels and for the line in `src/soe_maps3d_rough.inc`; they are guesses all the same until tried.

- **Testers who also repair** (`SOE_MAPS3D_ROUGH`, no build) took five to eight minutes and 40,000 tokens a room: 60 rooms with seven agents, three at a time. Ask for the rating before and after, the net's numbers, and
  what no line could cure. Merge by hand: their copies of the table grow apart.
- **The judge earns its place:** both failures of the pilot were real and had been called done by the separator.
- **Agents see little in a large picture.** They missed a magnifier; `zoom` is one ([pipeline.md](pipeline.md)).
- **Cost:** 12 agents and 1.5 million tokens for six rooms (16 parts of at most 40 x 30 cells). All 116 rooms have 480 parts, so not every
  room can be looked at this way for the same effort.
- **Most of it is not needed.** Rooms share tiles. Chosen by how many new cells each room explains, 24 more rooms after the pilot cover 83 % of
  all cells of the game, 40 rooms 90 %. In that order: `04 77 2c 3f 4a 58 70 3e 5a 01 23 20 52 44 6c 03 34 6f 17 79 5d 07 64`.
- **Heights that agree with each other are the right ones** (`0x68`): the length of each ladder gave the height of its ledge, and with those numbers the ship's keel, the scaffold and the cliff fell into place without a
  correction. Before, all of it lay at 0 and every repair moved the fault elsewhere.
- **A room that gets a description loses its lines in `soe_maps3d_rough.inc`.** Both apply, and the old `Post` rows raised strips of the new deck.
- **Only different rooms can be toured at the same time:** a run's folder is named after its room.
- **`tiles.mts` would now change more than one asks for:** it takes in the rooms described since it last ran (36 became 40). Look at that change by itself before it is committed.
- **A lit thing on a lifted wall is a `panel`, not an entry of `things.json`:** as a thing it stayed behind the wall.
- **After the second wrong guess, print what the rule decides for that one cell.** The dark squares of `0x71` took three guesses and three builds; one line written to a file showed that the floor was right all along and another rule painted over it.
- **What a guess left behind goes out again** once the real cause is found, or the next reader takes it for a rule with a reason.
- **A house needs a side, not a better slope.** Three rounds had bent the street's fronts round the corner (`ramp`, `Side`, mirrored paint); as cuboids of [faces](../renderer/faces.md) they were right
  at once. The same goes for all that goes round or has a back: a hull, a gate, an awning before a wall.
- **Look from both ends of a room.** The street was rated 3 from its middle; the owner stood at its end and saw triangles.
- **No shadow anywhere in an outdoor room: the program takes it for night.** Its rule counts black nodes; the mansion and the street needed `sun`.
- **Let the story's scene play, too.** Four rounds had looked at `0x03` with the Boy in it; the scene itself was black for its last third. One picture every 60 frames shows that in ten seconds.
- **A state from the story has the story's people and masks in it.** To judge a room's shape, make an empty one (`lab.mts empty`).
- **Where can one walk? Ask the game's collision, not `heights.mts`:** our own lines mark what they cover as floor. Five arches of `0x7D` were nearly closed for good.
- **A wall that breaks beside a thing: name the wall behind it as a `Block` and the thing as a `Card`.** Ground under a card counts as floor, so the card alone tears the wall.
- **`flat` above 1 %: run it with the committed code before looking for the fault in your own.**
- **A rail or rope ends at the next wall top, not where its last post is painted.** Too short, its last span slants down to the floor (some 40 of them in `0x55` and `0x56`).
- **`flat` finds lifted paint that nobody sees in the game.** A cell of BG2 that BG1 covers must stay down: in `0x16` 162 such cells hung in the openings and cut through the great root (5.2 % at one place, now 0.7).
  A picture of the two flat frames with their difference beside them names the cells at once.
- **A state in which the game itself stops is a bad state, not a fault of the renderer** (`0x16`: a sprite with a broken animation). Make an empty one.
- **Cloth at the border of the picture hangs in the foreground.** Beyond its outline the game is black, on both layers: a curtain, no wall. Upright at the southern end of the hall it leaned out of the picture, for its top is
  near the camera; drawn back a little to the north and to the middle (`0x4D`, `throne.mts`) it stands where the game shows it, and the room goes on behind it. Its folds need `"fit": "stretch"`: bent, they are longer than their paint.
- **A sheet sunk out of sight below faces is no floor.** At -250 it drew the scene's camera down, and the throne room was shown 1.4 times its size (`Sunk` in `soe_maps3d_camera.c`).
- **What moves is taken for a thing before the back wall.** The torches of `0x4D` bent their pillar until the wall's own card named them.
- **An outermost column with holes in it was never meant to be seen** (`0x1B` `0x7C`). The room ends one column earlier, and its ground goes on from there.
- **A line tried from a file must read as the built one does:** a kind missing in the reader's list of names turned every later kind into its neighbour. The build checks that list now.
- **A pipe that comes down a wall and then lies on the ground is no `Tube`:** a few `Flat` lines, each a step lower, keep it in one piece (`0x54`).
- **`flat` against the game in several places, right after a room is described.** Our own flat picture is no witness. In `0x5B` it was the game's that showed a whole crown swallowed by the new plateau (1.62 % at one place, now 0.02).
- **`clean` on BG2 does nothing by itself.** It says what lies under a dot that is taken away: a face or a `gone` entry has to take it first.
- **Steam, lava and water move: compare the same frame with 2D before calling a dark bar a fault** (`0x73`).
- **A picture repeats itself but for a sparkle of a dozen dots** (0.1 %). Is it more, or elsewhere in a second run, look; is it that, the change did not do it.
- **Before calling something a fault, read what the page of that module says about it.** The cold pits' smoke stood in two lists as a fault; the game paints it, and [smoke.md](../renderer/smoke.md) said so.
- **One thing wrong in a room full of general rules: describe only that thing** (`partly`, [faces.md](../renderer/faces.md#described-in-part)). The village's huts, palms and bushes were right already.
- **When the heights are right and the picture is not, ask the finished model:** list every triangle whose paint lies at that place, with its mesh. The spikes of `0x3B` had been put down to the two sheets for days; it was a third thing, a card.
- **What moves is not always alive.** Upper-layer paint that moves became an upright card like a painted animal; in the volcano it is the lava's glow on rock, crust and pipes. One list of all such cards in all rooms showed the 60 wrong ones at once.
- **`tour.mts` sorts its places from north to south:** the first picture need not be the first place named.
- **Write the check for the mistake you just found.** One outline in `0x59` ran below a cliff's foot; ten lines that list every such place found four more in the same room, all of them known for weeks as "small slits".
- **A cliff that is right from below and folded from above has the same height on both ends.** Look at the room's `kRoughLevel` lines before describing anything: four numbers cured `0x4F`, where a model of the whole front had been planned.
- **Never look at a room from one floor only.** `0x4F` was rated by views from its beach and its path; the fault showed from the terrace's rim.
- **"The light does not work" can mean too many lights.** Fourteen torches that reach everywhere are an even glow, and a shadow takes away a fourteenth. Turn single lamps off before looking for a fault in the rays (`0x1E`).
- **The strip along the south is the edge of a wall, not its foot.** Set the wall as far back as it is high, and its edge falls on the drawing by itself; every step, kerb or half wall in the strip's place looks like a mistake (`0x1E`).
- **A cut in the picture where the measured heights are right comes from something that stands before it:** a block, a card or a face. `kRoughBlock` hid the ravine's rim, not the ravine's own rule.
- **What the camera does is a number for every frame, not an impression.** Nobody could say why the first scene of a new game felt wrong; a track of its height beside the game's own camera said it at once: it followed every roof below it.
- **A check that finds nothing has only looked for what it knows.** The scene recorder called both scenes clean while the wall over the laboratory's machine sprang back 128 pixels in the middle of the dialogue. The still pictures showed it, and only then did the recorder learn to ask (`jump`).
- **Two scenes without a finding say nothing about the other rooms.** After the last check of the scenes a tour of all 119 rooms, before and after side by side (`tour.mts --against`), still showed two faults of the new rules:
  the camera inside a wall of `0x17`, and a hole of `0x12` cut in two. When the camera changes every dot differs, so rank the rooms by their changed height maps and look.
- **What starts to move changes its class.** Fans that turn, lamps that blink were taken for a pool, so for floor, and the wall lost its foot. Look at a room before and after every switch, door and machine.
- **The owner sees the thing, we see the tiles.** A podium with a front below its rim became a block; it is a plate that floats. When a shape is a guess, ask what the thing *is* before asking how high.
- **A description in general words loses to the tile table.** Said for BG1 alone (`"layers": "1"`) it wins: the gate's bars of `0x02`, and the ornament mirrored in its glass front, which hung there as a hole for days.
- **The Mac goes to sleep in the middle of a long run,** and the run looks as if it hung: `caffeinate -i` before it.

## 127-room audit and Wave 1–2 fixes (2026-12-26–27)

### Renderer and geometry

- **Weld sloped-wall corners by 4-neighbor adjacency.** Shifting `FaceSide()` X independently of the 4 px plateau cap caused all 162 remaining tears in the game (`0x3B`: 141, `0x3F`: 21); `CornerOf()` in `src/soe_maps3d_world.c` welding `edges` corners by `<= kEdge` adjacency brought tears to **0** across every room.
- **Keep tall visible walls in front of the camera plane.** `ViewLevel(distance)` in `src/soe_maps3d.c` keeps visible `s_world.low` at `depth >= distance * 0.5f`; without it, tall storeys (`0x02`/`0x03` upper mansion, balcony, dome) clipped away in tours even though cutscenes passed.
- **Check bulk below the anchor for hanging sprites.** `Hang()` in `src/soe_maps3d.c` must allow chains above `o->y` (`y1 - o->y > o->y - y0`) so hanging sprites like `0x58`'s winged scarab idol stay in front of the wall instead of sinking behind it.
- **Keep intact BG2 behind lifted BG1 panels.** `Paint()` in `src/soe_maps3d_world.c` preserves `bg2_ground` behind lifted `layers: "1"` panels, curing `0x58`'s upper exit-torch black holes.
- **Skip explicit `kRoughFace` ramps when carrying heights.** `Carry()` in `src/soe_maps3d_world.c` was overriding explicit `kRoughFace` ramps on `0x05`; skipping them cut jumps `2681 → 1366` (−49%) and tall cells `103 → 56`.
- **Block out-of-bounds, void, and black-node carrier lamps.** `CarrierBlocked()` in `src/soe_maps3d_light.c` stops void/closed-wall leaks (`0x0F`, `0x78`, `0x19`), and `s_light[i].roof` must include `w->crown`.
- **Do not crush indoor south faces with directional `turn` and heavy AO.** In `Form()` (`src/soe_maps3d_light.c`), cancelling the indoor south-face `turn` penalty (−22%) and softening vertical `rim` AO (`0.055 → 0.01925`) lifted `0x7E`'s acid machines and indoor halls without flattening relief.
- **Skip transparent BG2 void (`0xa800`) when filling behind halls.** `Empty2()` in `M3dHallBehind()` (`src/soe_maps3d_hall.c`) removed all 1,096 pitch-black floor cutout pixels behind `0x42`'s heaters.
- **Fold hidden lower shafts on stacked columns.** `ColumnLimit()` + `ColumnFold()` + guarded `kPastShaft` in `src/soe_maps3d_props.c` stopped orange flame curtains from stretching down `0x2A`'s columns.
- **Do not return 0 from `M3dFacesTall()` when only `kFaceUnseen` faces exist.** Returning `0` dropped `gone` cuts in `src/soe_maps3d_faces.c` (`0x7C`).
- **The words of a drawing do not say whether rock rises or falls.** `coast/streaked-rock` is a cliff in one room and the far side of a ravine in `0x4F` and `0x05`, where it stood as a wall with a plateau behind it. The paint tells: darker row by row down to black is a ravine, both sides on one level (owner, 2026-12-30).
- **Stop ravines on pure-black void, never on mixed rim nodes.** In `M3dRavine()` (`src/soe_maps3d_terrace.c`), stopping at `dark && !none` pulls mixed grass+abyss rim nodes (`none` in `1..15`) down into sawtooth brown teeth, while covering the gap with `kRoughBlock` (`0x4F`) cuts a razor-straight black bar and pale grey shelf. Pre-scanning for pure-black void (`none == 16`) with a `dark && !none` fallback stops one pure-black node north of the scalloped rim.

### Room modelling and `rough.inc`

- **Detached glued BG1 `faces` beat `kRoughPost` for palms and upright props.** Replacing `0x25`'s six `kRoughPost` palms with upright BG1 `faces` (`takes: true`, `casts: "bars"`) kept opaque BG2 behind every frond, removed the 70 px bank-corner tangle (`worst 69 → 53 px`, `tall 90 → 87`), added real ray-traced frond shadows, improved `flat` (`0.29% → 0.17%`), and left eastern hut foliage untouched.
- **Match standalone pillar heights to their painted cliff drop, not the surrounding plateau.** In `0x59/gen.mts`, both `alone` pillars have ~24 px painted cliffs; setting them to `HIGH` (`96`) forced a 24–30 px hovering overhang above their shadow. Lowering them to `PATH + 24` (`72`) seats them 90° vertical on `PATH`.
- **Palette-filtered `kRoughTree` safely spans water that uses another palette, but must skip pits.** In `0x06`, adding `{ 0x06, kRoughTree, 0, 0, 1280, 192, 64, 1 << 7 }` left the river water untouched while eliminating both northern blue water streaks, the P2 sand ribbon, the P1 red wedge, and four `y = -96..16` jump clusters (`jumps 2746 → 2162`, `tall 212 → 132`); the east `kRoughTree` still had to split around `pit` (`1136..1232, 896..1008`).
- **Verify against 2D before blaming 3D for border clipping or dark shapes.** Bug 153 at `y=2` (`0x59`, `0x1B`, `0x7B`) is caused by the 2D PPU clipping everything above the Boy's jeans/shoes (`sy = 0..5`) while `DrawSprites()` lays `row >= feet` shoe pixels flat; downgrade to `(C)` rather than changing `feet` globally. Likewise, `0x06`'s two vertical black obelisk shadows on the terrace match 2D identically.

### Tooling and agent workflow

- **`tour.mts` has no `--nolamp` flag.** Passing it treats it as a room name; use env vars (`SOE_MAPS3D_LAMPS=0`, `SOE_MAPS3D_LIGHT=off`, `SOE_MAPS3D_RELIEF=0`).
- **Always unset display/lighting env vars for `lab.mts flat`:** `SOE_WIDESCREEN`, `SNESRECOMP_WS_EXTRA`, `SOE_HUD`, `SOE_MAPS3D_LIGHT`, and `SOE_MAPS3D_LAMPS`.
- **Skip `tiles.mts` when only `shape.json` / `gen.mts` changed.** Run `tools/renderer/rooms/shapes.mts` alone so unrelated described rooms are not pulled into `soe_maps3d_tiles.inc`.
- **Verify tile layers (BG1 vs BG2) from ROM/VRAM, not by eye.** An earlier visual read thought `0x78`'s four leaning brown curtains sat on BG2; VRAM showed them on BG1 (`kRoughCard v=1` with clean BG2 stone columns behind them).
- **Split parallel audits from sequential fixes.** Parallel subagents work great for read-only room audits (127/127 rooms), whereas single-agent sequential execution is far more reliable for fixes sharing `src/soe_maps3d_rough.inc`, `src/soe_maps3d_shapes.inc`, `CHANGELOG.md`, and docs — avoiding worktree merge conflicts, permission timeouts, and stale errored subagents.

## Tunnels, objects, tiles (2026-12-30)

- **We had only ever looked at the first state of a room.** 1146 objects change the picture: a gate, a bridge, a wall that breaks. The body is made of tiles, and lines written for the first state (`kRoughFace`, a `wall` of
  `shape.json`) held a wall that was gone. Ask the ROM what can change before you describe a room ([objects.md](objects.md)).
- **What the game knows need not be guessed.** Who walks over whom stands in the collision word of every tile. We had marked bridges by eye, and 112 places where a floor jumped under somebody vanished once each level had a floor of its own ([tunnels.md](tunnels.md)).
- **A level is no height,** and the smaller number is on top. Two levels on a rope or a ladder are one floor.
- **The front layer is no canopy.** 2799 graphics lie on it, 754 hide somebody who stands there: the collision word's bit 12 and level decide, not the layer. And a leaf roof lies mostly over shut ground, so collision alone does not find it either: a
  person or an agent has to look at the drawing. That is what [tiles/](tiles/README.md) is for.
- **A front layer may lie over other cells at every step.** In the jungle it scrolls 1.25 times as fast as the ground. Read cell by cell, as in every other room, its leaves seemed to lie on the path (234 places in `0x38`), and only scraps of them were marked. The body says so now (`drifts`), and the checks leave that layer out.
- **A guess outlives its reason.** Before every graphic had words, the program took for canopy what hangs in the air. That marked 16,000 pieces of the house roofs in `0x7B`, and missed the inside of the crowns in `0x1C`, which lies on the back layer.
  With all 6,325 graphics described the guess went. When the truth is there, look for what stood in for it.
- **Zero is a choice.** The lowest floor of a room is its zero, and which one that is depended on what was open. Heights somebody wrote by hand hold only as long as zero stays: so the floors are always reckoned as the room is at first.
- **Ask the map editor.** The first version of the tile tool collected all graphics itself, with a second list of what lies beside what. The editor of everscript-vscode has both, with animations, object states and widgets; the owner said so.
- **A crown is a piece of its palm.** When leaves became a part of their own, the reviewer missed the palms: what is drawn as a body counts for the widget it sits on (`crown` in `tools/renderer/review/bones.mts`).
- **A rule that did not exist finds what everybody had passed.** The four great stumps of `0x65` lay flat in the bog through every audit; the tunnel check found them, because whoever walks behind one had no floor.
- **Look at one of each kind before you list a hundred.** The rule that holds a body against the words said "floor stands upright" in 21 rooms. Ten pictures showed three causes that were no faults: a statue before the floor, a railing one sees it
  through, a drawing used as a floor here and in a wall there. The rule measures a drawing's own dots now, and a drawing may have two forms. What is left are planters and ledges that really are painted on a wall.
- **A change is judged by what it opens, not by what it touches.** Coils that sink in deep water "opened a way" where nobody wades: the cell was shut before and after.

## The polish round (from 2026-12-30)

- **A guess about what a thing *is* stays a guess, however good its threshold.** Wall, widget and decoration were told apart by bumps in the net and by collision; the foot of a wall and the lowest step of the mansion's stairs (`0x02`) came out as
  decoration. The words for every graphic were there already: only the canopy asked for them.
- **The first look at a cutscene is the 2D one.** The two openings had "nothing found" in the tool and still held a bush that is gone, a gate full of loose dots, a wall with a purple foot. Put 2D, 3D and skeleton beside each other and go through
  the 2D picture thing by thing.
- **After a change that touches every picture look at places in the middle of tall rooms, not only at the place it was made for** (2026-12-30). The shift at the southern border was right at ten borders and turned every tall room black elsewhere: it asked for the place of a row behind the camera.
  `tools/renderer/dark.mts` asks that now.

## Rebuilding indoor rooms as cuboids (2027-01-01, Act 4)

- **A lid or south wall goes at the rim's row plus its height.** A black lid at z = H drawn at the rim's own row projects H rows north and paints over the southern floor and whoever stands there (`0x47`, `0x4A`). Put the foot at rim + H, as `halls.md` says, and lay floor under it.
- **Check a swatch's alpha before using it.** `[0,0,16,16]` on BG2 is transparent in several rooms, and a transparent wall rim shows as a purple slit from above (`0x46`). Pick a cell that is opaque on the layer you name.
- **`Border()` mirrors up to 96 px inward from the map's edge** where the floor is uniform, so furnaces, beams and scraps of a hollow room show up outside its lid. Mark the outer margin `hole: true` and lay a flat floor pad inside (`0x42`, `0x47`, `0x4A`).
- **Faces wider than 512 px are skipped without a word** (`kM3dFacesWide`), and a room's paint may not exceed 4096 rows (`kMaxTall`). One bad `shape.json` stops `shapes.mts --out` for every fixer, so run it right after each `gen.mts`.
- **Do not make a console taller than what stands behind it.** Boxes of z = 48 hid the robots' faces in `0x47`; z = 16 left them whole.
- **Look at the live tour beside 2D before merging.** Numbers passed in rooms whose lab was clearly worse than 2D (`0x46`); `scenes.mts record newgame` found a camera fault there afterwards.

## Castles and sewers (2027-01-02, Act 3)

- **Close the walls first, furnish later.** Tables and candlesticks made the pictures look finished while 28 holes stood open between the walls.
- **Never move the corners of a wall one by one.** Where two chambers share a narrow strip of black, the upper one's southern wall moves as a whole and its side walls end there. Each corner by itself turned straight walls into fans and blades.
- **A stair railing is no wall.** It stands on the steps and belongs to the floor's outline, or the stairs get a southern wall in the middle of the hall (`rails` in `castle.mts`).
- **Pieces side by side with different feet need a flank between them** up to the one behind, or one looks through (the rock columns in `sewers.mts`).
- **A strip of walkable dots along a wall's foot is its border, no hidden way.** As one it sank the floor there.
- **Score and eye can disagree both ways.** Dining halls built whole scored better and had lost the glass of their windows; sloped walls score worse and are right.
- **Stairs and their landing are one piece.** `leave` in `castle.mts` had cut the landing away and kept the ramp: a step of 31 under whoever came up.
- **A rebuilt room drops its old lines in `src/soe_maps3d_rough.inc`.** `kRoughHall` and `kRoughFlat` were written for the old walls: in the trial of `0x72` they lifted whole galleries to 18 and opened steps at every door.
- **`0x72` by `castle.mts` measured better (166 to 154, no hole, no jump) and plays worse:** its southern walls stand as black blocks over the floor, and the side door hides the Boy. Look at `lab.mts look`, at doors and at the southern edge, before believing the total.
- **That was settled by reading the back layer** (`blocks.mts`): in castle rooms it holds the whole floor as rectangles. The slanted black at the southern corners is the top of the wall and lies on the front layer alone, so a southern wall is one straight wall with a lid that climbs along the line of sight to the next wall behind.
- **What stands out of a wall is no part of it.** Plain stone is the default wall, columns are the exception; a balcony, its thicket, a trough's tree and a vent each have a depth of their own. A door in a side wall looks and works like one in a back wall: arch, pillars, and the open leaf at the jamb where the game draws it.
- **Clip a wall's piece where something cuts it, never drop it.** Every dropped piece was a gap beside a door or a bay.
- **Floor under furniture comes from the floor beside it.** Behind tables the back layer is empty or has the wrong paving, and a black strip or a cut carpet shows from any other camera.
- **The lid of a southern wall begins 14 rows past the drawn edge** (`LIP` in `blocks.mts`): one walks up to 12 rows over it, and stood in the black to his waist.
- **Light painted on the floor is no thing.** Where the back layer shows a beam, the front layer holds the paving, and the program took the pair for something 26 high: bookcases sank into it. `kRoughFlat` at 0 for these cells.
- **A landing is as wide as its floor, not as its stairs**, and a door's vault ends where the floor of the next chamber ends, or it comes up through it.
- **Foot of a railing, free in the room, is no rock.** The outline walled it 160 high (`0x0E`): a wall of a few dots that stands alone is a mistake, look for it in the plan.
- **One game draws on four cores.** Several agents with one worker each were a load of 16: `SOE_LAB_GATE=2` lets so many games run at once, whoever starts them.
- **The rims say how high a wall is.** A rim drawn at row r belongs to a wall whose foot lies at row r + height. In the castles that gives 120 for every side wall and column group and 80 for the cross walls between chambers, and with these heights all rims, door frames and notches fall on the tops they belong to. Lids then show the drawing itself and need no paint (`hall.mts`). Lowering the dividing walls to 70 (`0x72`, second version) kept the Boy in view and broke every top; the owner wants them tall.
- **A column's head is a slice through it.** The steps and curves at the top of a wall group are its outline on the ground, and it keeps that form down to the foot: pull the outline upright (`GROUP` in `hall.mts`). The black contour at a room's southern end is the same outline seen from behind, 120 rows north of where it stands.
- **Measure every copy.** Of twenty-four equal-looking column groups in `0x72` two end 16 rows further south; a stone patch hung in that corner until each was read off the drawing.
- **What a wall cuts off in 2D goes on behind it.** Tips of leaves over a southern wall are whole trees before it: build them from the same tree elsewhere in the room, the crown where the tips are drawn.
- **A wall that runs north to south wears the whole northern wall.** From above it is squeezed to a third, so its own drawing stretched out becomes fibres. The northern wall's stones, laid on in one piece at their own size, give the same masonry (`sides()` in `hall.mts`). A wall put together stone by stone looked invented, and the owner turned it down (`0x62`, `0x72`).
- **A new face lies well before the slope the drawing itself makes.** The sheet is sampled by whole dots: 0.4 in front of it was enough on one side of the room and not on the other, where the old pattern came through in patches. 1.6 is enough.
- **All lids of one strip of rock lie on one line of sight.** Lids that each began at their own wall ended in teeth (`over` in `blocks.mts`).
- **What moves leaves a gap behind.** A wall on a landing moves south by its height, so every dot stays in place, and one looked in between it and the wall behind. It needs a side at either end and a lid (`close-` in `castle.mts`).
- **An open chest takes the back layer with it.** Two cells of wall and two of floor are empty in its second state (`behind-`).
- **A passage under an arch is one trench with a bridge over it.** As two rooms with a wall between them its mouths were black boxes. The back layer shows it: paving all the way but for one row of cells under the arch.
- **Paint for a narrow side comes from the middle of its source.** The edge of a tile is its dark joint, and stretched over a side it reads as a slit.
- **Steps drawn at a slant to the side are as high as their slant:** one dot up for each dot to the west (`0x71`).
- **Water behind a rock must not mirror that rock.** The mirrored dots end in straight edges where the rock's cells end (`0x40`).
- **A lid shows the row as far north as it is high, and so may show what stands there.** A crate or a shaft appeared a second time on the floor behind a wall; such a lid is plain dark (`0x72`).
- **Look at a room in the wide picture too.** Past the border the sheet is mirrored: rock may run on there, a bridge, an islet or a reed gets a twin (`0x40`).
