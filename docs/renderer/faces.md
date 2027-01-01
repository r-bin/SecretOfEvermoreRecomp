# Faces: modelled pieces

**Why.** A room's sheets ([world.md](world.md)) and panels ([panels.md](panels.md)) can only raise what the game shows: every dot of the drawing once, at some height.
Some things need more. A house seen from beside has a wall nobody drew, a gate has a thickness, an awning hangs in front of a wall that goes on behind it, a ship's hull goes round.
Before, the program bent the one drawing round the corner: the houses of the street `0x31` ended in slanting triangles.

A **face** is one piece of a real model: four corners in space, and the place of the drawing it is painted from. Code: `src/soe_maps3d_faces.c`.

| Room | Modelled |
|---|---|
| `0x31` `0x32` the street | houses as cuboids whose ledges run round the corner, awnings as pieces of their own, pavement with a curb, the cinema's board, sign, booth and pillars |
| `0x31` | the last house at each end of the street, whole with roof and flank |
| `0x32` the lot beside the cinema | wire, posts and boards of the fence; behind it crates, kegs and barrels, all painted from the one whole crate, keg and barrel of the drawing (`moved`) |
| `0x02` `0x03` the mansion's front | the stepped wall, buttresses, gate pillars, railing, and in `0x02` the gate, bar by bar |
| `0x68` the ship before the cliff | all of it: hull, stern and rudder, cabin, railings, mast with spar and crow's nest, props and cradle |
| `0x62` the show's yard | three wagons: roof, front, sides, chassis, wheels with a tread and planks, stairs with beams, pennants from roof to roof; the stage on its frames, with poles and stairs |
| `0x08` `0x09` `0x36` | the great stone dog, one model in two poses ([stone-dog.md](../3d-models/stone-dog.md)), with its throne and steps |
| `0x08` the square | both railings of each bridge |
| `0x08` `0x0A` `0x0B` `0x3A` `0x4C` `0x4E` `0x62` the city wall | every slanting buttress as a slab square to its wall; the openings of the side gates with a jamb, a lintel and a floor; in `0x0B` the front wall with battlements and iron spikes |
| `0x5D` the ruined court | all of its walls with battlements, rims and dark inner sides, both ways out, the two stone beasts (`relief`) |
| `0x1C` the arena | the balcony over the northern side: it steps out over every pair of columns, with a carved frieze and a dark underside |
| `0x17` the bone galleries | the bridges' legs, the giant insect's own legs at the ways out in the east and west, and the gate in the north, 40 deep: reliefs whose dots all keep their place in the picture |
| `0x4C` before the temple | four jets of water, from their holes in the slanting walls down into the canal; those walls down to below the surface; the six statues, round, on their plinths, and the base each stands on in the water |
| `0x0A` the market | five handcarts, the wicker cages, tubs, urns and pots, and the painted traders: see [Cutouts](#cutouts) |
| `0x1C` the arena | the cart at its southern edge, with its load |
| `0x1D` the ring | four round pillars; the burning trench: near fence, a curtain of flames along its middle, far fence, brick wall ([light.md](light.md)); a flat stand in the south and a ramp in the north from which only the heads rise; the covered booths among them as pavilions, with a hipped roof, a frayed rim, posts, and the people on a floor cut into the ramp |
| `0x1E` the holding room | all of it but the northern door: walls, bench, table, statues, jars, the step in the south, the hidden way with a top over it |
| `0x19` the chess board | both railings of the western bridge |
| `0x59` the canyon | every rock as a closed body: top, rim, walls, back, and the arch: see [Closed bodies](#closed-bodies-on-a-ground-plan) |
| `0x52` the volcano's top | the mountain round the pot as one `relief`: back wall, flanks, teeth, and the cells it hides painted with lava and rock |
| `0x5B` the jungle's edge | in the north plateau 96, ledge 48, and the path that climbs to it from both ends ([Cliffs](#cliffs)); in the south-east the canyon's rocks as closed bodies |
| `0x25` the village | its earth banks, also the pieces hidden behind the huts; everything else stays with the general rules ([Described in part](#described-in-part)) |
| `0x65` `0x66` `0x01` the swamp | the banks below the grass, the sedge on them ([Blades](#blades)), planks and posts of the bridges, and in `0x65` the four hollow stumps with their ring of planks and round roots |
| `0x1B` the endless desert | the temples in the north; the oasis: its pool is a box of stone with a box cut out of it for the water, its palm a trunk and seven leaves ([Palms](props.md#palms)). Both go round with the ground ([Endless ground](world.md#endless-ground)) |
| `0x27` the bone yard | the pits as holes, the great skull as a body of [two nets](#a-body-from-one-drawing), every bone that lies about |
| `0x67` Bugmuck | its plateaus as closed bodies; the bug, the tar and the mud stay with their own rules ([giants.md](giants.md)) |

## How a face is said

In the room's `shape.json`, list `faces`; every number is a room pixel.

| Field | Meaning |
|---|---|
| `corners` | four times `[x, ground row, height]`, from the upper left one round to the lower left, **as one sees it from outside**. A point is drawn at picture row = ground row - height, so a drawn point fixes one of the two once the other is known |
| `paint` | a rectangle of the drawing. It is laid on at the size it was drawn, and repeated, mirrored each time, where the face is larger. Left out: the face shows what the game shows there |
| `moved` | `[dx, dy]`, only without a paint: the face shows what the game draws at its own place, moved by that. For the hidden half of something of which the same drawing stands elsewhere: the far buttress has the paint of its twin |
| `fit` | `"stretch"`: the paint fills the face whatever its size (edges of bars, slices of a column). `"straight"`: repeated without the mirror |
| `layers` | where the paint is: `"1"`, `"2"` or `"12"`, BG1 before BG2 |
| `takes` | the dots it is painted from leave the sheets, so the drawing is not there twice |
| `casts` | its shadow, see below; without it none |
| `air` | up to five dots of the drawing whose colour is air in this paint. For what is painted on one layer with its background: flames before bricks, heads before their seats (`0x1D`). The outline is the drawing's own, and living tiles stay alive: the paint is read again whenever they change. With `layers` `"12"` BG1's dots count only where BG2's are not air: iron behind a fire shines dark through the flames, and only through them |
| `blades` | a row of blades, see [Blades](#blades): it shows what the game shows there, so it has no `paint` |
| `magic` | a magical thing: it shines by itself with a halo, a shimmer runs over it, the drawing behind it is faintly seen through it, and it lights what is near (the bridges the Revealer shows). `shapes.mts` says it by itself of every face that is painted mostly with those bridges' stones (graphics 622 623 627 628 632 633 639 640 on BG2, in the state of an object the face is there for: so the stones' faces need `when`): rooms `0x05` `0x06` `0x24` `0x29` `0x2D`. It prints how many of the stones no face shows |
| `dim` | it takes less of the lamps' light than others, because its drawing is lit already: the bricks behind a fire |
| `part` | `"bone"`, `"decoration"` or `"widget"` ([bones.md](bones.md)). Left out, the drawing at its place says it; needed where several faces stand behind one another in the picture |
| `black` | black in any light (0,0,0, also beside a lamp), whatever its paint: a drape that goes on past the end of the picture (`0x4D`) |
| `when` | `[object, state]`: the face is there only while the game shows that map object in that state (`node tools/renderer/objects.mts <room>` lists them): the oasis of `0x1B` is object 0 in state 1. Shapes and `gone` know it, too. The room is built again when it changes |
| `day` | it lies out of doors and is seen from a hall (the town below the throne room's balcony, `0x4D`): it keeps its own light, whatever the hall's lamps do. In a room whose `Heaven` line covers all of it, such a face is a sky far behind the room: as bright as the hour, no shadow on it, and it does not go black beside the map (`0x37`). Fire too, which shines by itself. Such faces are drawn up to 400 pixels beside the picture, for a far country is drawn small: paint the town on so far that the last arch never shows its end |

Beside `faces`:

| Field | Meaning |
|---|---|
| `gone` | `{ layers, at }`: dots that leave the sheets without a face, because faces show the thing elsewhere (both railings, the leaves over the wall). `poly` with four points instead of `at` where it is slanted. With `"hole": true` the ground of these cells is left out as well, for a pit whose floor and walls are all faces. With `"part": "bone"` the cells belong to the room itself and stay as they are when widgets or decoration are hidden: behind the flames of `0x1D` are whole bricks, and without it the sheets came back in the trench. A hole takes along what stands on a card there: leave out the cells of a statue, and lay the faces a dot above the sheet |
| `clean` with `"under": true` | the ground behind a face: this cell of BG2 is drawn like that one, but only where a face took a dot of BG2 away: a `gone` for BG1 alone does not count (`layers` `"12"`). Rock that is only on BG1 cannot come this way: lay a face on the ground, half a pixel high, with a `paint` from the rock beside it (behind the great pillars of `0x74`). Without `under` it holds for the bare ground: what the game hides behind a thing and 3D shows. Cells are counted by the map, also where the world is wider |
| `hollow` | `{ at, h }`: above `h` nothing in there is solid for the light; what stands higher hangs in the air. The ship stands on posts, and without it lay in its own shadow down to the beach |
| `sun` | the room has a sun. The program takes a drawing with much black for a night scene and lets nothing throw a shadow; the street and the mansion are black at their edges only |

**See-through as in the game.** Where the game mixes a layer with the one behind it (colour math), a face mixes the same two dots: the blue stones over the ravine of `0x05` show the rock's edge through them. It holds for the layer in front, and in a fade it follows (`under` in `src/soe_maps3d_faces.c`).

**Faces with the same paint share it** in the texture, but not with a face out of doors (`day`): that mark lies in the paint, and one of the two had the other's light (a pale strip in the passage of `0x1C`).

**One picture, several depths** (`0x1D`). The arena's trench is a flat drawing: fence, fire and bricks at one place. Each is a face with the same paint at its own ground row, so from the south the picture stays as it is, and the layers part
as soon as one walks. What a layer hides of the one behind it is painted from a piece of the same drawing where it lies open. A face with holes throws its shadow through them (`casts` `"bars"`).
A fire follows no corner of its trench: its line in plan is the trench's middle, smoothed over 48 dots, and each 16 dots of it are a face that leans a little (`fit` `"stretch"`). A second row stands 6 dots behind it, 5 lower, for whoever looks from beside.
Where the camera sees past the map's edge, the place goes on as in a mirror: the same faces, turned round at the edge, with their paint said as a rectangle.

**Rows that drift.** Some rooms shift single rows of the picture while they draw it (the front rows of the arena's crowd pass faster than the ring). A face finds its paint where the game shows it that moment (`Ahead` in `src/soe_maps3d_faces.c`).

## A body from one drawing

A thing that is drawn once, from the front, and round all the same: a skull, a tusk, a statue. As one card it is flat as soon as one walks round it. Lay **two nets with one outline** over the drawing
(`net` in the generator of `0x27`): each node keeps its place in the picture, and only how far south it lies is new, once for the front and once for the back. On the outline both have the same depth, so the body is closed.

- The front follows a profile, row by row: a flat top (depth grows with the row), a brow, an upright face. Towards the sides it turns away gently, over 10 to 18 pixels (a sine; an ellipse is so steep at its edge that it smears). Where the outline steps in, average it over some rows, or the front jumps there.
- Hollows (eyes, nose) are the dark dots: nodes among them lie some pixels deeper. More than 10 pixels between two nodes smears the paint.
- The back may bulge only as far as the line of sight allows (row = depth - height), or it shows above the drawing.
- A tube (a tusk, a horn) needs no profile: its thickness is the distance to the outline. Its back shows the same dots as its front.
- A back nobody drew gets a plain piece of the same material. A black rim in the drawing is a shadow and no body: keep it thin, or the side has black gashes.
- Front pieces cast `air`, back pieces that reach the ground `solid`.

## The light

The light sees a height map ([light.md](light.md)), and a face is too thin for it. So a face says what it is:

| `casts` | For | Effect |
|---|---|---|
| `"solid"` | roofs and tops of walls | stops light down to the ground |
| `"air"` | awnings, decks, roofs on posts | stops the sun, light passes below |
| `"bars"` | gates and railings | every ray looks up the dot it goes through: a hole lets it pass, so the ground behind the gate shows its grid. At most 64 in a room; a painted person is one too, so the shadow has their outline (`0x08`) |

## Writing them

Nobody types hundreds of faces. A room with faces has a small program, `out/renderer/rooms/<room>/gen.mts` (on one machine only, like all tracings), that writes `shape.json`
with the bodies of `tools/renderer/rooms/solids.mts`: `box`, `skin` (between two lines of points), `round`, `column`. What two rooms share lies one folder up: the wall with its gate, the cinema.

**A body from the drawing itself** (`relief`): for a statue, or whatever else is no cuboid. A function says for each dot how far south its surface lies; its height follows, so every dot keeps its place in the
picture and only gets a depth. Where the depth jumps, both sides end on what stands further south, and no gap opens.

**Something people walk on** is a face too: a deck, a flight of stairs. Say it in `shapes` twice, in this order: first the floor or ramp at its height with `"stand": true` (the people), then a floor at 0 for
layer `"1"` and for `"2"` (the sheets). So the edges are straight, and the ground goes on below.

1. Measure one length that settles the depth: a ladder, a stair, the foot on the pavement. The rest follows from *row = ground row - height*.
2. Give a side the rows of its front: painted at its own size, a ledge meets itself at the corner.
3. Take the sheets' copy away (`takes`, `gone`), name the ground behind it (`clean`).
4. Look from both ends of the room, not only from the middle: a wrong depth shows only from the side.

## Cliffs

**Why.** A rock with a flat top, seen from above and in front, is painted in two shades: the light top and the dark cliff below it. A sheet has to bend at the rim and at the foot, on a net of 4 dots, and a rim is no
line of the net: so cliffs were combs, slats and boards. Its east, west and north sides nobody painted at all.

`tools/renderer/rooms/cliffs.mts` reads the paint dot by dot and builds the rock from faces. A room's program says only how high each top lies. It works in this order:

1. **`read`: what is each dot?** Rock is told from ground by its hue, or by its palette where the room says so (`rock`); light rock is a top, dark rock a cliff. Small patches become what lies round them.
2. **The outline is closed.** Every few rows a dot or three of ground lie between two ledges. Such notches count as rock, and the ragged columns show the whole rock beside them (`moved`). A stone that touches the foot by a few dots is cut off.
3. **Each cliff is a curtain.** Its columns side by side make a strand; it is cut where its rim or its foot bends, and every piece is one face from the top's height down to the ground's.
   Where two strands lie at different depths, a joint closes the slit.
   **A notch** needs two walls nobody painted. Its foot is hidden behind the next rock's top: from the last drawn dot one more face goes down towards the lowest ground the cliff touches, as far as the rock before it hides it (`-cleft`).
   And beside it the top ends sideways at a cliff that lies deeper: the notch's inner side reaches, row by row, from the top's edge to the cliff's surface (`-notch-`). Down to the ground both stood out below rocks that lean. Without them the canyon's western rock stood there in shards (`0x59`, seen from 240,410).
4. **Each rim is a face too**, 10 dots of the top. So the edge one sees is the drawn one, not the net's.
5. **The other sides** hang from the edges of the levels, painted with a piece of cliff (`side`). Where the cliff below their southern end is drawn shorter than the rock is high, they lean as it does, also with a piece of top between the two.
6. **The net** lies flat under all that: each top lifted (`lift`), the ground going on below it, and `stand` for people. Bushes and gourds keep the lower sheet (`things`), an arch keeps its way (`arches`).
   The ground goes on 20 dots under a top at its own height; when it fell to 0 there, every slit showed a pit of sand.

What a room's program says: the levels as rough outlines, for they need not follow a cliff to the dot (`settle`); the plain ground to go on with under the rock; where the piece for the sides is.
With `rest` only the rock is described, and all other ground stays with the general rules. In `0x67` the ground under the rock is sand, mud or tar, whichever shows at the rock's foot.
With `moss` too the rock stands in ground that slopes by those rules (`0x69`): only tops have rims, a foot is calmed over 8 dots, the lower sheet lies level with each top, and nodes without rock are left alone.
With `seam` a room says where one cliff ends and the next begins, for paint does not tell two dark rocks apart (`0x5A`, front rock and ledge). Its undrawn sides are then faces of the room's own.
**An outline runs through the cliff, never below its foot**, or a strip of the ground under the rock rises with it and smears. `odd` in the answer of `terraces` lists each place where a top ends to the south without a cliff: print it.
**Stones that touch a cliff sideways** rise with it as shards. `loose` takes one cell of each such drawing and makes it ground wherever its tile lies.
**Stairs up a rock are part of the cliff**: give them the kind `CLIFF`, and a ramp with `stand` before all other shapes. As bands of four dots each they counted as slivers and hung in the air as one plate.
**All that lies on a rock belongs into `things`**, bones and weeds too (`bare` gives their cells), or each lies on a square of other paint, one level lower (`0x67`).
Levels are as far apart as the cliffs between them are painted tall, or every face leans: 56, 56, 28, 44 and 48 in `0x69`. Heaps of pebbles and lit stones inside a cliff are named by hand.
With `apart` everything lies on the lower sheet: in a room under leaves (`0x5B`) the upper one is the crowns, with a scroll of its own, and holds no rock.
`sliver` is the smallest patch that is a level of its own, 420 dots; 40 where a path climbs in narrow slices, or they melt into slabs.
A river behind a rock: let `floors` name water for the cells under its northern rim, and it moves there too.
A cliff that begins and ends on what looks like one floor has two levels all the same: the step between them runs north and south, where nobody can see it (`0x67` at 270,65).
Before building, colour the levels over the drawing and look: a wrong level shows at once.

### Closed bodies on a ground plan

**Why.** `cliffs.mts` follows the paint dot by dot, and a cliff's painted foot is no straight line: walls leaned by 5 to 15 degrees, corners stood open, a pillar was taken for a piece of the wall behind it, and the northern side was a row of single tiles with holes. The owner (2026-12-30): walls
"90ish°", "a raised plateau, not holes". So here the drawing only says where a rock stands; the rock itself is calculated. `out/renderer/rooms/plateaus.mts` (`bodies`, on one machine only like all tracings) does it for `0x59` `0x5B` `0x67`:

1. **The ground plan.** Each top, moved south by its height, is an area on the ground. Below its southern rim that is the foot of the drawn cliff. Its outline becomes a loop of straight pieces, corners shared. A pillar has a loop of its own, also where the drawing lets it touch a wall.
   **A side nobody painted** gets the southern face's rock at its own size, not stretched, and goes on round every bend; short folds between two fronts keep their drawn dark (`plateaus.mts`, option `rock`, 2026-12-31).
   Ground a rock uncovers is the lower layer's own where that has something on it (`under` from the cell itself), else plain ground of the kind beside it.
2. **Walls stand on the loop,** 90 degrees, from the lower level to the top. A piece that faces south shows the drawn cliff, laid on from the rim down (`takes`); east and west get the room's own stone (`west`, `east`, `dark`), a piece of cliff with nothing else in it: look at that rectangle, for a leg of the bug in it stood in every eastern wall.
3. **The back** is a slope from the line where one is stopped ([terraces.md](terraces.md#behind-a-rim)), or upright where nobody comes.
4. **The rim** is a ring of the top, 12 wide, with the drawing's own paint, and closes the corner with the wall. Inside it the top is the lifted sheet.
5. **The ground goes on below:** the net under a rock lies on the lower level, `clean` cells give it the paint of the ground at its foot. Never lend a cell from beyond the drawing (`drawn`): black.
6. **People first** (`stand`). What is said later wins, so stairs and ways over something come after the bodies' own floors: before them one walked level over the first steps and dropped 20. It holds nobody whom a script has put on a plane beneath the cell's (`Beneath`, `src/soe_maps3d_terrace.c`): who falls beside the hidden bridge of `0x06` sinks, and the stones hide him.

- **One sheet or two.** A sheet's corner is the mean of its four nodes. With two sheets the top tears off the ground at the rim, and nothing shows. In a room under leaves (`apart`) there is only one: it climbs over four dots on both sides of every step, and in the plane of the slope it came through as spikes. There the rim is 20 wide and the net below it 5 lower.
- **Something before the rock** (`thing`: the bug's legs, a gourd, bones) keeps its own dots. The rock behind it is read from BG2 (`layers` `"2"`), but only where BG2 has rock there (`lower`): else the mud behind the rock lay on its top as a dark plate. The outline is parted where the thing begins, so that only that piece is read so.
- **Stones at a foot** stay on the ground, but the wall takes the ragged dots of its own outline along, up to 8: a pebble that touches a wall sideways loses that much.
- **Count, do not guess:** the answer names tops without a piece, stray dots, walls, sides, slopes. The skeleton view should say `48 90` on every wall. `0x59` 2008 faces and 1159 `gone`, `0x67` 1114 and 768, `0x5B` 556 and 495.

### Described in part

**Why.** The village `0x25` has huts, palms and bushes, all made by general rules, and banks of earth that these rules draw as slopes. A room that is described loses the rules: one would have to write down every hut.
So a `shape.json` with `"partly": true` changes nothing but what it names. The rules run as in any room; after them each named corner of the lower sheet gets its height (of the upper one only where it is named by itself, `"layers": "1"`, and BG1 covers something), faces and `clean` count as
usual, painted shadows too, and `stand` lifts people. The room's program writes only corners whose height differs from what the rules give.
**Say no height for the upper sheet where faces took its dots.** The general rules still see a cover there; in `0x1E` that made two walls of 96 in the open wings that nobody saw, and the torches beside them lit nothing.

- **What a hut hides needs a bank too.** In 3D one sees behind the hut. The foot goes on behind it, and its paint comes from the bank beside it (`moved`), never from the hut's own dots.
- **Leaves over a bank** rise with it, by their distance to the rim; else they hang in the air before it or cut through it.
- **What stands on a shelf needs the shelf first.** In `0x14` the bookcases became level boards (`64`, `80` and `96` high) between two pillars; then stove, crate and barrel stand on them.
  Where a face takes BG1's dots, the corner there no longer counts as covered by the upper sheet, or the pillar's paint hides what stands behind it.
- **A palm on BG1 is a post** (`kRoughPost`): its box and the row of its foot. Without it the crown takes the height of the ground behind it and tears off its trunk.
  Where the rim of a bank leans out behind the trunk, take a foot a step further north.

### A regular building

A pyramid, a palace, a wall with a batter: **calculate it, never follow its dots.** Take the few measures the drawing fixes (foot row, edge of each step, height), and make every corner from
them. `0x06` is three frusta: from the foot row and the crown's row of a front follow height and depth of its slope, the flanks get the same, and the drawing's own flanks are only their paint. What a tree, a gate
or a crack hides of a wall gets clean stone from beside it (`paint`). What repeats is one model called with a place (22 small pyramids).

- Who walks on it needs its height without the sheet: the same tops as `shapes` with `"stand": true`, and after them the ground, floor 0, for each layer by itself.
- Whatever is painted higher than the ground it covers leaves something else behind it: `clean` with water or sand for the rows above.
- Stairs are cut in: the slope beside them ends at their cheeks, and the treads lie deeper by half a step. One flight is **one** cut, as wide as it is drawn: both cheeks upright and alike, from the ground to the plateau, and each
  tile of the drawing lies on the body it belongs to (treads, cheek or slope). Look up the flight's edges on the layers first: in `0x06` one flight had been cut 16 dots beside its drawing.
- A crack goes in: its sides go down into the dark, and broken slabs at its rim tilt a little. On ground one walks on only what is black goes down; the ground beside it stays level.
- **A wall that is drawn leaning stands upright** (`out/renderer/rooms/uprightwall.mts`; owner: walls stand at about 90). It stands on the line where nobody goes on, the crown grows as far as that line, and the
  paint is the brick of the wall it meets, in its own size: the slanting drawing drawn out over the whole height was three times too long and looked like wood (`0x0B` `0x4C`; `0x08` and `0x3A` still lean).
- An opening shows a dark back wall, not nothing: between balusters, bars and in cracks the game is dark, and what shines through from behind shows as bright dashes.

### Cutouts

**Why.** A cart, a cage or a painted trader lies on both layers, tile by tile as it happened to fit. Each layer bends on its own net, so the thing is torn along its tiles: carts in shards, a cap of hair
that hangs above its head, a paving stone that floats over it.
`tools/renderer/rooms/cutouts.mts` cuts it out dot by dot and lays it on a few exact planes:

1. **A mask** (`maskOf`): which dots of BG1 and of BG2 are the thing's own, told from the ground by colour. What stands before it counts as hidden, not as foreign, so the piece goes on under it.
2. **Its planes** (`cartParts`, `cageParts`, `roundParts`, `cardParts`): how far south each dot lies. A cart is a box on its corner with a bed inside, a tub is round, a person is flat.
3. **Strips** (`strips`): the mask on its plane as faces with straight sides. No own dot is lost.

The ground below it is said level for both layers, and the cells it had on BG2 are drawn like the paving beside them (`clean`, `under`).

**A figure drawn once, but with a body** (the statues of `0x4C`): its cutout in slices, 4 and 2 dots narrower before the widest one, 1 and 3 behind it. The slices in front keep the place of their dots, so no
seam shows; those behind have the height of the widest, and round the edge off. A flat statue let the Boy show beside its neck in the wrong place, a statue on the sheet had him in the middle of it.

### What grows and lies about

In a room described in part the general rules still judge the small things, tile by tile: a thicket of 5 by 4 tiles hung in 20 shreds, a weed stood in two halves (`0x67`). `tools/renderer/rooms/plants.mts` reads such a thing off its paint as one:
`clusters` finds the dots of one palette that belong together, `card` sets one up as a cutout, `thicket` gives a large one a front and a sloping top that meet in one edge, `bare` puts the ground below it.
Look at the ground first (`heights.mts`): what a cliff's rule says about mud (20) and what the plants, bones and tar beside it have (0) must be one level, or each of them lies in a square pit.

**Doorways people come out of** (`0x62`, the porch of `0x01`): the floor behind a door in a front is painted on the front, so whoever comes out walked up the wall and dropped to the ground. A small `ramp` with `stand: true`
in the doorway leads from the sill back into the house on the height of the floor before it. It moves only the people; the sheet and the faces stay.

### Blades

**Why.** The sedge round the swamp's islets is painted as a dark fringe. Lifted as one sheet it was a cushion with slopes of smeared paint; set upright as one face it was a card, thin as paper from the side, with black scraps where
the drawing's shade between two blades stood up with them.

**How.** The fringe lies level as a mat, on faces painted from itself, and rows of blades stand on it, one behind the other every 6 rows, each at most 15 high. A row is one upright face with `blades`:

- The program cuts it every 3 pixels. Each tip ends a little lower or higher, and tufts lean to us or away from us. A dot moves along the line of sight only, as far south as up, so from the game's place the picture stays the drawing.
- What a gap leaves out is painted on the mat or on the row behind. A row that also `takes` its dots has no gaps: nothing else shows them.
- `air` names the colours between the blades (grass, water, shade), or each row carries a strip of dark ground along.
- They are painted from the sheet of what stands on its own, so thousands of them need no paint of theirs. That sheet holds one thing for each dot: **before a gourd no blades**, or its picture stands there a second time. One plain face with
  the same `air` does it (`0x66` at 272,128).
- They take the light of the ground, not that of a wall: a blade of two dots has no side that turns away.
- The root begins just below the mat. One that began in front of it hung over the edge of the bank.
- The southernmost row is drawn first, and all of them before the mats: whatever they hide costs nothing then.
- **Bank and corner.** The bank is a face from the mat's edge down to the water, painted with its own drawing. Where one strand of it ends and the next begins further south, a side joins the two, or one looks through the slit at the water.
  Sides nobody painted are as high as the ground above them; on climbing ground two dots lower and cut in two where the ground sags, or their rim shows as a dark hair in the grass.
- **At the room's side** the mat keeps its dots in the sheet: past the border only the sheet goes on, mirrored, and had water in the middle of its sedge.

`review.mts` knows the mesh (`ofBlades`): blades stand on the mat, and a drawing that lies level is not told as bent because they stand on it.

## Traps

- **`stand` comes first.** Said last, the people's height also lifted the lower sheet, and holes with sand in them lay on every top.
- **A dot a face took is a hole in a lifted sheet**, and one sees the ground below through it. Take one row less than the rim shows, or a slit stays between the two.

- **A rule that runs after the descriptions undoes them.** The bug's rule had the last word on every rock in `0x67`, and no cliff showed though all were built. It leaves a described room's rocks alone now.
- **Gray places on BG1 are no paint.** The game adds BG1 as shade there; a face painted from it is gray. Paint it from `"2"`.
- **`takes` needs clean ground.** Without an `under` cell the sheet fills the hole from the cells beside it: gravel showed through the deck. If the sheet's copy
  lies in the very same place, leave `takes` out.
- **The tile table knows the drawing.** Where a thing became faces, its tiles still have an entry that lifts the sheet: say the ground, or the wall behind it, there for each layer by itself (`layers` `"1"` and `"2"`). In `0x1D` the fire's tiles folded the wall they are painted on.
- **A leaning side wall beside something that moves** (water that falls down it) tears on the sheet. Make it a face with `gone` for its dots, and let it go on below the water's surface.
- **BG2 has scraps behind BG1** where a wall begins or ends. The game never shows them, a face that took BG1's dots away does: name the ground with `clean`.
- **A buttress on a terrace** is no slab from the ground (`0x7C`): the program for the city wall made it wrong, so that room keeps its old ones.
- **An old description pulls the sheet.** A thing that became faces must leave `things.json` and `shapes` too. The jets still stood there as cards, and the wall behind them was torn: `nodes` that jump under a face are the sign.
- **What a face took is gone for the other modules as well:** water and trees leave such dots alone. A new module that reads the tiles asks `M3dFaceTakes` first.
- **A face thinner than a node throws no shadow by itself.** Give the body one `solid` piece just below its top.
- **A sheet in the plane of a face** wins here and there: a black line across the balcony. Lower the sheet below it (`shapes`, some 10 dots).
- **A flame's lamp stands where the sheet has its tile,** not where the face is: `0x4D` had light wedges on the floor until ramps lifted the sheet behind the pillars to the torches.
- **`void` hides a sheet only when it is deep** (`h` -250).
- **Strips whose rows do not meet:** where a coping ends on a crown both need a corner there, or a black triangle stays open.
- **Flat mode shows none of it:** with Depth *None* no face is drawn and no dot is taken, the picture is the game's. The sheet still had the slope it has below the faces, and where the two layers cross on it, dark bars lay on level grass (`0x66` at
  310,235). So there it lies level wherever a face covers it (`M3dFaceCovers`): along the line of sight that is the same picture. The light still knows the faces ([light.md](light.md), "Without 3D").

## Limits

12288 faces a room, 24 of them with `bars`; paint 512 pixels wide, 2048 rows together. More of either is an error of `shapes.mts`. The tall paint is packed first, and paint within other paint is not kept twice
(before, a room that was too full lost its last faces without a word). No measurable cost where a room has none; the ship, with 322,
takes 3.2 ms a frame, the street 2.6, the mansion 2.5 (3x, one game at a time, 2026-12-26). The court `0x5D` with 439 takes 3.3, the yard of `0x62` with 318 takes 2.6.
The canyon `0x59` had 3,600 and took 4.5; as closed bodies it has 3,167 with the `gone`. The swamp `0x65` has 9,700, most of them rows of blades, which are only drawn: 5 to 10 % more work a frame than before them (instructions counted, 2026-12-31).
