# The skeleton view, collision, and the parts of a room

Debugging views of the mod [3D maps](../mods/maps3d.md). They show what the mod *thinks* the shape is, without the drawing that makes one see depth where there is none. One still picture must be
enough to say: this is a box with upright walls, this is a slope, this thing stands free, that one has grown into the wall. They can be combined, each has a key of *3D debugging*, a switch and an option of the lab:

| Key | Shows | Switch | `lab.mts look <room>` |
|---|---|---|---|
| 1 | **Skeleton**: the room without its paint (`src/soe_maps3d_bones.c`) | `SOE_MAPS3D_VIEW=bones` | `--view bones` |
| 2 | **Collision**: the game's own tiles on the 3D floor (`src/soe_maps3d_collision.c`) | `SOE_MAPS3D_COLLISION=on` | `--collision on` |
| 3 | **Decoration**: normal, marked, hidden (`src/soe_maps3d_parts.c`) | `SOE_MAPS3D_DECORATION` | `--decoration hidden` |
| 4 | **Widgets**: the same | `SOE_MAPS3D_WIDGETS` | `--widgets hidden` |
| right of 0 | **Canopy**, what hangs over our heads: normal, see-through, hidden | `SOE_MAPS3D_CANOPY` | `--canopy hidden` |
| 5 | Lines and surfaces over the art, by what each is taken for ([colours](world.md)) | `SOE_MAPS3D_VIEW=grid`, `shape` | `--view grid` |

**To judge a room's shape:** skeleton with collision, decoration and widgets hidden. What is left is floors and walls. Then bring the widgets back: each is a body of its own on red tiles.

**The whole room at once,** whatever its size: `node tools/renderer/rooms/card.mts <room>` puts the game's picture, the skeleton, the bare room with collision and the bare room from the southeast and the north
beside each other, with its measures above (`out/renderer/rooms/<room>/card.png`). What the room *should* be says its folder, and which rules it is held to its biome: [biomes.md](../3d/biomes.md).

## The skeleton

Surfaces are coloured by how they lie, whatever they are made of:

| Colour | Angle to the ground | Means |
|---|---|---|
| **blue** | 84 to 90° | an upright wall |
| **red** | 65 to 84° | a wall that leans: in a built room a fault |
| **amber** | 25 to 65° | a slope: a bank or stairs; as a wall of a built room a fault |
| olive | 6 to 25° | gently uneven ground |
| grey | level | floor; darker where nobody can walk, **black** on top of a wall, also where that is drawn over a floor |
| **orange** | any | a widget |
| **purple** | any | decoration |
| **turquoise**, seen through | any | canopy: what hangs over our heads. The ground beneath it shows as if it were not there |

On every larger wall stand **two numbers: its height in pixels and its angle** (`96 90`). The walls of one room have one height or a reason.

| Line | Means |
|---|---|
| white | the **foot** of a wall: where the room's floor ends |
| yellow | its **rim** |
| cyan | a **corner** between two walls. A box has them, and they are straight |
| grey | another fold |
| orange, purple, green, thinner | the outline of a widget, of decoration, of a roof of leaves |
| **pink** | **glued**: a widget and a wall are one piece here, nothing separates them |
| dashed and dim | it lies behind something |
| thin | one line per tile (16 pixels) a surface climbs; the cells on level ground, every fourth one brighter |
| **striped magenta area** | a hole: nothing was drawn there, one looks through the mesh or past it |
| **thick magenta** | a tear: the ground's net ends here inside the room and nothing joins it |
| **yellow to red, short and thick** (from 10, 24, 48 pixels) | a jump: neighbouring corners lie that far apart in height and the paint between them is smeared to over three times its length |
| crosses (only in the views of key 5) | lights |

Characters, HUD and dialogue stay as they are, and the room still hides a character as it does in the painted view. No light, water waves, smoke or beams. What the colours mean stands at the lower edge.

## Collision

The one thing about a room we know for certain. Over the skeleton and over the painted room:

| Shows | Means |
|---|---|
| green, red dots on a floor | the Boy can walk there, or not; half and slanting tiles are cut as the game cuts them |
| squares in the same colours | the tiles, 16 x 16; faint where nobody comes near |
| the line between green and red | the border, one per collision plane in the map editor's colours: 0 blue, 1 red, 2 green, 3 purple |
| cyan with an arrow | a tile that carries one away, and where to |
| purple; white, dashed | a tile seen through from another plane; a gate that holds only some |
| **dashed** | a wall, a roof or a thing covers it |

What it must agree with: a wall's foot (white) runs along the border, a widget stands on red, all green is floor and hangs together. Green on top of a wall, or a red floor as wide as a room,
is a wrong shape or a wrong height.

## The parts of a room

| Part | What | Examples |
|---|---|---|
| **bone** | floors, walls, rock, stairs: the shape a room is judged by | |
| **decoration** | adorns the room and stops nobody. Optional: the room is right without it | flowers, hides on the floor, cracks, pennants |
| **widget** | stands in the room and stops one; often it has states | gourds (closed, opened), huts, columns, torches, tables, chairs, painted people and animals |
| **canopy** | hangs over our heads: one walks beneath it and is hidden | tree crowns, leaves, awnings, arches |

What is canopy stands in [docs/3d/tiles/](../3d/tiles/README.md), graphic by graphic; a front layer that scrolls by itself is canopy as a whole. Nothing is guessed:
that something hangs in the air says little, a house's roof does too. The inside of many crowns is painted on the **back** layer behind an empty front tile, and counts as well. A crown marked in part has a graphic there that is
described wrong: `node tools/renderer/tiles.mts <room>@<x>,<y>` names it, `tiles.mts say <hash> is=canopy use=canopy form=hang` corrects it, then `index` and a build. `review.mts` counts what is missed and what is taken for canopy and is none (rule `canopy`).

How it is told, in this order:

1. **The room's folder**, where one looked and the rest was wrong: `parts` in [docs/3d/rooms/](../3d/rooms/README.md)`<room>/room.json` (`node tools/renderer/rooms/pages.mts` writes `src/soe_maps3d_kinds.inc` from all of them).
2. **The body**: whoever builds one says what it is (`M3dModel.now`: a gourd is a widget, a flower is not).
3. **The words of the graphic** in [docs/3d/tiles/](../3d/tiles/README.md) (`src/soe_maps3d_says.inc`, asked with `M3dSays`): a wall's foot is a wall, however its bump was built, and a cliff in the shade of something stays the room: the shade alone adorns. Collision decides only whether something that adorns
   stops one, and is a widget then. The faces of a described room ([faces.md](faces.md)) are told by what is painted on most of them, unless the face says its `part` itself: a wall one sees only behind flames is no fire.
4. **A guess** by surface class and collision, for what nobody described. Until 2026-12-30 it was the rule for everything, and it took the foot of stairs and walls for decoration.

A piece told wrong has wrong words: `tiles.mts <room>@<x>,<y>` names the graphic, `tiles.mts say` corrects it, then `index` and a build. `review.mts` measures it (rule `part`).

A thing takes what is one with it along: its painted shadow (`shade`), the crown on its trunk, the threshold and the dark inside of a hut. So one hut is one part, from the tip to the feet of its tusks. Three things are never part of a
thing: the bottom of a pit and the dark below its wall, a level top that BG2 paints below an empty front tile, and the black round a room (dark cells that reach the map's edge, or more than 64 of them).

A face (faces.md) that says its `part` keeps it, so a stall goes with its awning. Any other is a thing when a thing is drawn where it stands, on the layer it takes its paint from: a wall behind a palm is painted from BG2 and stays. A side
shows no paint of the game; it goes with the thing within whose bounds it lies. What a face of the room itself (`"part": "bone"`) is painted from stays, also below a hidden fence: the arena's bricks (`0x1D`).

**Hidden, a part leaves plain ground**, as if it had never stood there (owner, 2026-12-30). A hidden thing is no hole to be patched but a map object in one more state (`src/soe_maps3d_bare.c`): in a copy of the game's memory its cells get
the tiles this room has in such a place, and the room is measured again. So height, paint, light, waves, shadows and mirror images follow by themselves, and with everything shown none of it runs.

1. **Which cells:** those the named parts cover, on each layer for itself, and what is one with them. What BG2 has below them was often never made to be seen (a black square under a doorway): it counts only where it goes on from the ground beside.
   A body often reaches over cells it took no paint from: what is told as the room's own there (floor, wall, leaves, roots) stays. The leaves beside the hut's roof went with it, and the flower between them.
   A room's own face that is itself a thing (`adorns`: a basin in its pool, `0x0B`) goes with it (`Take` in `src/soe_maps3d_faces.c`). What lies behind a row of spikes was always seen, so it stays when they are hidden (`M3dSpikesHere`).
2. **Which ground:** that of the nearest cell beside the thing, floor, liquid, wall, or a piece of something larger. Sideways is nearer than up and down, for what stands before a wall is wall in its rows and floor at its feet.
   **What touches the thing on both sides goes on behind it** (`Behind`): a thicket, a cliff, a wall, down to a straight line between the two places where it ends beside the thing (owner, 2026-12-30: the leaves behind the hut of `0x33` are not part of the hut). Ground one could walk on behind it stays ground.
   **Where the description names the ground below the thing** (`clean` with `under`), that ground lies there and nothing is guessed (2026-12-31, `Twin`). What is painted at such a place is the thing's foot or its shade, no ground to learn from:
   the golden foot of the mazes' coffins lay on their walls (`0x55` `0x56`). A face's own drawing (`takes`) goes with it although its tile is a wall's foot elsewhere (`kM3dGoneOwn`); below a wall that is a face itself, wall stays wall. With `under` it lies there wherever a widget stood, not where only an adornment hung or a face that stays is seen: behind the pennants of `0x62` is a roof (`Named`). So does what a hidden thing's face paints from BG2 alone, also where another face lies before it (the brick behind a lamp on a fire block, `0x29`).
   What hangs on a widget is that widget, too: the torches of a fire block go with it, or key 4 leaves them in the air.
3. **Which tile:** of that kind the one that lies beside such neighbours elsewhere in the room, nearest first, from the border inwards; the more often it was laid already, the less (one flower stood there six times). A herb or a skull painted together with its ground gets the floor its own dots agree with.
   A neighbour such a tile never has elsewhere costs it 8 of those dots: the rim of a path agreed with a weed's dots better than the plain earth all round it, and lay there as triangles (`0x05`).
   A mushroom among leaves of the layer in front leaves a gap in them; the leaves close over it (`Leaves`, the grey squares of `0x07`).
4. **No light and no shadow of it stays either** (2026-12-31, `M3dBareOff`): the bars of a hidden gate and the posts of a hidden awning throw none, and the fire of a hidden brazier or torch is out. The faces are asked for that, for the picture's own
   grid no longer holds the thing (`Hidden` in `src/soe_maps3d_faces.c`, `M3dFacesFlame`). Nor does it take dots of the lower sheet: new ground lies there (`Take`).
5. **The floors keep their heights.** A line that names a floor, a slope or a cliff holds although a thing stands on its point; a line that names the thing itself (how high its porch is) does not.
   **On a path or a rock that a room's description lifts off the net** the new ground is up there too (`M3dBareUp`): like the lifted ground beside it, if it lies no higher or lower than a path would climb. Before, the cell fell to the net, 64 below the climb of `0x65`: black squares where pebbles had lain.

A place that comes out wrong has, nearly always, a graphic with wrong words beside it. Only where nothing of the room fits is there a grey plug. `review.mts` measures all of it (rule `bare`, [reviewing.md](../3d/reviewing.md)).

## What a five looks like here

**Since 2027-01-02 this is asked of a kit's shared bodies, at its pilot;** a room is finished by [its play view](../3d/done.md), and the skeleton tells the causes.

**The owner's rule** (2026-12-27): whether a room is a 5 is decided in **this** view. Paint hides a broken shape, the skeleton does not. Forget the drawing and ask: *would somebody who never saw the game draw this very room from these lines?*

| The skeleton of a 5 | A fault |
|---|---|
| Indoors: a box. All walls **blue**, one height on all of them, cyan corners. A floor, walls on all four sides, **the southern one as high as the northern** ([halls.md](halls.md)) | red or amber walls, a kerb in the south, a wall that ends nowhere |
| Outdoors: banks are slopes, cliffs upright, and it is **not flat** where the drawing shows a cliff | one grey plane with walls painted on it |
| A widget is orange all round and has a foot of its own | pink lines: it is part of the wall. Orange that runs up a wall |
| Every body is closed: house, pillar, crate, stairs have a front, a top and sides that meet in corners | an open sheet, a fan of lines, saw teeth, waves on a wall that is painted straight |
| Doors, arches and hidden ways are openings one looks into; the floor goes through them on one level | a floor that ends before the door, a step or a roof one stands on in the middle of a way |
| Level ground is a plain grid | lines on it that belong to nothing: a hump, throwing a shadow nobody can explain |
| What floats floats, what stands has a foot on a floor, stairs meet both their floors | sides under a floating plate, a gap below a body |
| No magenta. Yellow, orange and red only where a cliff or a wall is meant | the rest |
| It stays the same while a scene runs, doors open and machines start ([camera.md](camera.md), `jump`) | walls that move |

The painted view can only take marks away from that, never give any.

## How the lines are found

The model is 20,000 to 60,000 small triangles in sheets that know nothing of each other. Once per model:

1. **Weld.** Corners at one place of the picture and nearly one height are one point.
2. **Edges.** An edge is a line of the shape when a surface that meets it does not go on past it. "Goes on" bends by less than 37°. Two strips of a wall
   may be cut into different steps, so where no neighbour shares the corners, the spot 1.5 pixels past the edge is looked up among all triangles.
   Level ground may step by 4 pixels: that is a patch, no shape. An edge whose two surfaces lie on one side of it in the picture is an outline.
3. **Chains.** Such edges in a row become few straight lines that leave the row by 3.6 pixels at most, so a staircase of nodes is a diagonal.
   Loose pieces under 20 pixels are noise and go.

4. **Faults.** Everything of the net is asked, also what no camera sees yet (dashed): a hidden tear or jump shows as soon as one walks elsewhere.
   A wall that climbs a row per row of paint is no jump, however tall, nor is a side that was built on purpose with paint of its own.
   An edge that lies below the sheet on both its sides is buried and no tear.
   `SOE_MAPS3D_LOG=1` (always on in the lab) says how many there are, how bad the worst is and where: `look <room> --view bones` prints that line.

**Seams** (`Seams` in `src/soe_maps3d_world.c`, 2026-12-25). The ground's net remembers the heights of each node's four corners. Where two neighbours do not have the same one, a piece joins them,
in the dark of the higher one's last dot. It is drawn only where nothing else was (`kM3dFills`): a side somebody built, or a floor that goes on behind, stays what one sees. As a real side it was worse than
the hole: it hid the floors that halls show under their walls. 7,485 tears in 46 rooms became 265 in four (`0x3B` `0x59` `0x3F` `0x67`); the rest lies where a sheet ends on purpose or on the mirrored border.

5. **Roles.** Where the surfaces of an edge go says what it is: down from a floor's height to a wall is a foot, the wall's upper end a rim, two upright walls a corner.
6. **Walls.** Upright and slanting triangles that go on in one plane are one wall; its numbers stand in its middle, the largest walls first. `look <room> --view bones` also prints, for the whole room, how much
   of all walls is upright, leaning or a slope, and the commonest heights.

Drawing: the painted picture is made first, for its depth and for what hides whom, then its colours are thrown away and the lines are drawn against that depth.

## Every room, measured

2026-12-24, one place per room: where the Boy stands in the lab's save state, 4:3. A clean number here says nothing about the rest of a large room. What a repair does to
it: `0x12` had 3338 jumps before it was made of blocks, and none since, but 60 tears it
did not have.

| Fault | Rooms | Worst |
|---|---|---|
| Dots one looks through | 27 of 122 | `0x70` 4201, `0x31` 2129, `0x17` 537, `0x54` 446, `0x2D` 305, `0x46` 283, `0x67` 214, `0x7E` 192, `0x43` 187, `0x3F` 176 |
| Tears in the ground, seen or hidden | 25 | `0x2D` 1176, `0x46` 1166, `0x44` 839, `0x3F` 658, `0x54` 590, `0x47` 581, `0x7D` 501, `0x59` 423, `0x24` 394, `0x27` 390 |
| Highest jump, in pixels (map x,row) | 71 with 48 or more | `0x3F` 184 (176,-64), `0x03` 154 (328,600), `0x49` 154 (308,340), `0x02` 147 (124,224), `0x10` 132 (132,236), `0x70` 128 (336,96), `0x75` 126 (292,332), `0x0D` 119 (240,656), `0x7C` 114 (292,60), `0x11` 112 (112,496) |
| Most jumps | 49 with 1000 or more | `0x49` 6138, `0x14` 4554, `0x1F` 4423, `0x76` 4241, `0x74` 4238, `0x2E` 4015, `0x17` 3641, `0x1A` 3528, `0x77` 3338, `0x0D` 3160 |

Checked against the painted picture: the smeared house wall of `0x31`, the drawn-out roots of `0x17`, the crumpled corner of `0x0D` and the black strip
below `0x70` are such places. In `0x70`, `0x31` and `0x17` the see-through dots lie past the map's edge, where nothing goes on. A place with
a negative number (`0x3F`, also `0x67` and `0x59`) lies in the mirrored strip the mod adds there, not in the drawn room.

## Known limits

- Ragged lines are mostly true: the guessed heights are ragged there. A canopy's outline runs along whole cells.
- A line can have a gap where the surface beside it bends just about 37°.
- The black round the floor of a hand-made hut is meant, so holes are not looked for there.
- A jump can be meant: a cliff nobody described has no paint for its side.
- A thing that is only painted on a wall (a pipe, a shelf) is told as grown into it.
- Collision is drawn on the floor one stands on; under a bridge it takes the plane of its own tile.
- Huts `0x33` and `0x34` show the shape that is played, the hand-made one; the views *Lines* and *Surfaces* show the general rule's.
