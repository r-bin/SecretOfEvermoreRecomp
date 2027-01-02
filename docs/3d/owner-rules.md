# What the owner wants to see

Rules from the owner's play tests and drawings (2026-12-22 and 23), in our words, with the place where each one lives. They beat every guess of
ours. A new wish gets a line here in the same commit that carries it out.

## The picture as a whole

| Rule | Where |
|---|---|
| The camera is the game's own: same place, same framing, never turned | `src/soe_maps3d.c` |
| It zooms only where the game's camera climbs or the Boy does, never because the room's shape changes below it; scenes run as smoothly as in 2D, camera and characters (2026-12-27) | [camera.md](../renderer/camera.md) |
| **Work has to become better, cheaper and easier to validate; kits come first, so that making a room is easy** (2027-01-02) | [kits.md](kits.md), [done.md](done.md) |
| Whether a **shape** is a 5 is decided in the skeleton view (2026-12-27): asked of a kit's shared parts. A room is finished when its play view beside 2D is right (2027-01-02, our reading of the line above) | *What a five looks like here* in [bones.md](../renderer/bones.md), [done.md](done.md) |
| One still picture must be enough to say whether the walls are right: angles, where they start and end, what is decoration and what is a widget. Each of these can be marked or taken away by a key; collision, the most important reference, lies over the room in 3D, dashed where something covers it (2026-12-30) | keys 1 to 4, [bones.md](../renderer/bones.md) |
| Rooms on a cuboid plan have walls of 90° and nothing else; nature has mostly slopes (2026-12-30) | the same |
| **Decoration** is optional, the room must be right without it. A **widget** stands in the room, has collision and often states, and never grows into a wall (2026-12-30) | *The parts of a room*, the same |
| Every room has a folder with a description in words, a biome and tags; every biome has rules a reviewer can check: rooms indoors have walls of 90° without a gap, all equally high (2026-12-30) | [rooms/](rooms/README.md), [biomes.md](biomes.md) |
| It must feel identical to the 2D game: form, size and look of a thing are the drawing's, only with depth. Collision alone is 1:1 | [huts.md](../renderer/huts.md) |
| What stands in front **in 3D** hides a character; what covers them in the flat picture does not count. The Boy and the Dog shimmer through it where the game shows them, but only while hardly anything of them is left to see: a statue covers them fully (2026-12-28). They never shimmer through a thing they would be seen beside on both sides, a beast, a column, a tree (2026-12-30, `0x4C`) | *Who hides whom* in [world.md](../renderer/world.md) |
| Nobody is cut off at the side of a hut's inside, in every hut: black that lies on the floor is no mask | `FillBehind`, `Paint` |
| Characters stay flat sprites | `src/soe_maps3d.c` |
| Sprites come from the original game only. Nothing that the game draws as a sprite is modelled or drawn anew, unless the owner allows that one (2026-12-27) | all of it; the flights' machines: `src/soe_maps3d_craft.c` |
| Painted people and animals stand alone, each in one piece: no hair apart from its head, no stone above it, a hen on top of its tub (2026-12-28) | *Cutouts* in [faces.md](../renderer/faces.md) |
| Imperfections are fine; a guess is better than a flat room | [decisions](../renderer/progress.md) |
| 2D stays possible, with light and water | option *Depth*, [maps3d.md](../mods/maps3d.md) |
| Fluent on the owner's Mac: widescreen, 3x, everything on | *Checks* in [maps3d.md](../mods/maps3d.md) |

## The finished room (2026-12-30)

What the owner asked of every room when the polish round began ([polish.md](polish.md) says how far it is). The sections below say how single things look.

| Rule | Where |
|---|---|
| The game looks as before, with a slight 3D effect, a slight parallax and ray-traced light, in play and in every cutscene. **Whatever plays worse than in 2D is a fault**, however good its shape is | [reviewing.md](reviewing.md), *Beside the game's picture* |
| Only the ground one walks on is flat, and it is always flat. **Everything else has some depth**: a wall, a bush, a stone, a sign, a crack in relief | `flat`, `tile` in `tools/renderer/review.mts` |
| Every tile is tagged as what it is. A piece of a wall or of the stairs is no decoration, a decoration is no wall | `part` in [bones.md](../renderer/bones.md), *The parts of a room*; [tiles/](tiles/README.md) |
| **Decoration and widgets are optional.** Hidden, they leave the plain ground they stood on. Of a tuft in the sand only the grass is the decoration: without it there is sand, and in 3D only the grass rises | the same; `lab.mts look <room> --decoration hidden` |
| **A hut is one widget, all of it** (2026-12-30, `0x33`, all huts): roof, wall, tusks and their feet, the scraps along its rim, the dark inside the doorway and every shadow it throws. Hidden, there is plain earth, as if no house had ever stood there | the same; words of `village/hut-front`, `hut-roof` in [tiles/](tiles/README.md) |
| **A wall stands where the collision begins.** Nobody walks on the mesh of a wall; the southern wall begins where the way ends, no strip of floor and no gap between | rule `border` in `tools/renderer/review.mts` |
| **Rock that fades to black going down is a ravine or a pit, no wall with a plateau on top** (`0x4F`). One cannot see the bottom, that is what the black says. The ground on both sides lies on **one level**: the painted face falls from the northern rim into the dark, and the southern ground starts again at the same height. A face that ends on lit ground is a cliff that rises | `M3dRavine` in `src/soe_maps3d_terrace.c`, [terraces.md](../renderer/terraces.md) |
| Indoors all walls are equally high and all floors equally high. A hut is a cylinder cut into a cuboid. **Outside the room everything is filled with black up to the ceiling** | [halls.md](../renderer/halls.md), [huts.md](../renderer/huts.md) |
| Tilted, a room still makes sense: no holes, no shapes nobody can explain. It need not be perfect | `review.mts show <room> whole` |
| No odd bodies: of each one asks what it *is* and whether its shape says so | the same |
| The rooms that were left as flat pictures (`0x50` `0x53` `0x61` `0x6A`) become 3D, too | [polish.md](polish.md) |
| Every widget and every decoration of the game is listed, with description, colour, form, height and the collision it should have. Who finds a new one adds it | [library/](library/README.md) |

## What a room is made of

| Rule | Where |
|---|---|
| Five classes: canopy above the player, solid ground, solid fixtures (water, statues, gates), decoration, painted characters | [classes.md](classes.md) |
| Foreground and background layer are a hint, never proof: the game uses them for technical reasons too | [classes.md](classes.md) |
| Taking a thing out leaves no hole: what is behind it is filled in | [shape-language.md](shape-language.md) |
| Every tile has a height and, where we know it, a form. A bush does not block light like a tree | [tiles.md](tiles.md) |
| Carts, tubs and pillars are whole, solid things; a wall is a wall and no triangles, with the hidden passage inside it; walls beside water go on below its surface (2026-12-28) | *Cutouts*, the same; [halls.md](../renderer/halls.md) |
| Fire may have depth, though the game draws it flat, and it throws bright light (2026-12-28) | *A burning trench* in [light.md](../renderer/light.md), `air` in [faces.md](../renderer/faces.md) |
| Stones, skulls and rocks lie on the ground, nothing of the decoration floats; stones are bodies, dunes rise a little (2026-12-28) | *Loose stones* in [props.md](../renderer/props.md) |
| The desert has no end in 3D either: no black border, no jump, no flat picture where the game starts it over (2026-12-28) | *Endless ground* in [world.md](../renderer/world.md) |
| A tree is one thing, trunk and crown together | `map-separator` |
| Rooms that share a map are not joined: the collision says what is connected, and between two places nobody can walk between there is no wall and no common lid (2026-12-31, `0x35`) | [biomes.md](biomes.md), tag `several` |

## Walls and buildings

| Rule | Where |
|---|---|
| **No invented textures where they can be avoided: a side wall wears the northern wall's texture, or the side as drawn with its perspective corrected, where there is one (2027-01-02)** | `0x62`, `0x72`; `sides()` in `tools/renderer/rooms/hall.mts` |
| A walled place is two outlines: the inner one is the floor, the outer one the walls' top. Side walls are trapezoids between them, straight and whole up to their top | [shape-language.md](shape-language.md), *Rules of thumb* |
| The floor ends **behind** the southern wall, not on top of it | `lift` |
| Who stands behind a house is hidden by it, never drawn on its roof | `lift`, `deep`, `ridge` |
| A room indoors is a hollow cuboid: its southern wall is as high as its northern one. The 2D map shows it as a strip only because its camera looks over it so steeply; keep full-height south walls without vertical camera follow drift near south edges, and fill the gap below them with floor (2026-12-27, 2026-12-29) | *A room is a box* in [halls.md](../renderer/halls.md), `tools/renderer/boxes.mts`, [camera.md](../renderer/camera.md) |
| Floor hatches lie flat when open and hide characters sliding into or emerging from them behind the flat high-priority rim (2026-12-29) | `src/soe_maps3d_rough.inc`, `src/soe_maps3d.c` |
| Doors, arches, crossings and secret passages are found: nobody walks over their roof, and the camera does not jump there (2026-12-27) | `tools/renderer/passages.mts`, [camera.md](../renderer/camera.md) |
| The podium of the laboratory `0x46` is a free floating platform with stairs leading up to it; nothing stands beside the stairs (2026-12-27) | `Slab`, [halls.md](../renderer/halls.md) |
| Statues stand on solid blocks | `deep`, `lid` |
| A palace is a cuboid, never a wedge: its sides are as upright and as high as its front (2026-12-28) | `0x0B` in [faces.md](../renderer/faces.md) |
| What lies out of doors behind an arch is really there: a balcony has depth, a railing, and the town below it in daylight (2026-12-28) | `day` in [faces.md](../renderer/faces.md) |
| A throne is a body (2026-12-28) | the same |
| A regular building has its exact shape: a pyramid is even slopes, straight edges, equal steps, whatever the drawing's dots suggest (2026-12-28) | *A regular building* in [faces.md](../renderer/faces.md) |
| A round hut is an uneven cylinder with an uneven cone on top, never a bent front; all huts of one drawing are identical | [huts.md](../renderer/huts.md) |
| Pits and wells are perfect cylinders | one ellipse for both walls |
| The street of the first scene (`0x31`, no collision): one front after the other, every house a cuboid with straight sides, both ends of the street alike. Awnings lean at 45° and hang apart from the wall as decoration; the pavement is a body with a curb. The cinema has its sign, booth and doors. The cinema and the last house are the same in both years. The collision in the middle of `0x31` only traps the Boy and says nothing about shape | `0x31` `0x32` |
| The empty lot beside the cinema in the later year (`0x32`) is a scene of its own: a wire fence between posts, its boards standing out from it, and behind it crates, kegs and barrels as bodies on real ground (2026-12-26) | [faces.md](../renderer/faces.md) |
| The mansion's front `0x02` (the four notes of 2026-12-23): a wall with taller posts at its end and the gate between, mirrored; nothing of the wall lies in the leaves, the gate is a body and throws the shadow of its bars (2026-12-26); stairs that go round the corner; the entrance level with posts and statues; the balcony one can walk on, a wall before it | `0x02`, taken over from `0x03` |
| The boss of `0x6D` pops out and looks menacing, in several parts; the grating lies flat, clearly above the water; daylight falls through a hole as wide as the well | [props.md](../renderer/props.md) |
| In the dark wood every tree is a body and the grass at the border has volume; signs are 3D | the same |
| The hedges of the mazes are full cubes, rather higher than drawn: nobody may think one can walk through | the same |
| A castle's wall is equally high all along, with the door carved into it (`0x0F`) | `poly` of a wall in [shape-language.md](shape-language.md) |
| **A column keeps the form of its head** (2027-01-02, `0x72`, holds for most columns of act 3): what the tiles at its top or side show is a slice through it, and it has that slice down to its foot | `hall.mts`, [lessons.md](lessons.md) |
| **What the game draws on top of a wall lies on top of it** in 3D: rims, notches, the frame over a side door (2027-01-02, `0x72`) | `hall.mts` |
| The castles' side walls are very high, only the cross walls between chambers are lower (2027-01-02, `0x72`) | `hall.mts` |
| An open door is one thing, leaf and bands together; a flag hangs whole; a small stone railing is a body with its knob on top (2027-01-02, `0x72`) | `0x72` |
| A tree of which a wall leaves only the tip stands whole before that wall (2027-01-02, `0x72`) | `0x72` |
| A column that starts in the middle of a room pierces the tile it stands on and goes on below. The platform round it and its railings are bodies, alike on all sides; the cliff with torches behind is modelled too (2027-01-02, `0x1A`) | `0x1A` |
| Dark tree tops beyond a clearing are far away, down a steep cliff, never a mountain (2027-01-02, `0x6C`) | `0x6C` |
| **Canopy stands out in the foreground.** Its tiles are marked as canopy once, in the book of tiles, and every room uses that (2027-01-02, `0x1F`) | [classes.md](classes.md) |
| A board drawn along the edge of a deck is the upper beam of the frame below it, seen from above: it lies flat, and no stick points up. Crossed frames have a depth and stand on every side of a stage (2027-01-02, `0x62`) | `0x62` |
| Wheels belong to a wagon: an axle from wheel to wheel, and the wagon's beams on it (2027-01-02, `0x62`) | `0x62` |
| A town wall that runs north to south is a flat wall of the same stones as the northern one, leaning as Nobilia's do; the blocks drawn in a row along its upper edge stick out of it (2027-01-02, `0x62`) | `0x62` |
| A yard has its southern wall too, though the game shows only its crown (2027-01-02, `0x62`) | `0x62` |
| A rock is no sheet: it has volume, ridges and tips, and natural rock has no wall at 90° (2027-01-02, `0x40`) | `0x40` |
| The whole ship before the cliff (`0x68`) is a 3D model | [faces.md](../renderer/faces.md) |
| Pipes, tables and chairs are bodies, a slab is a cuboid | [props.md](../renderer/props.md) |
| Gourds look like the drawing, in every room | [props.md](../renderer/props.md) |
| Flowers stand up as flat cutouts over a green floor. **A thicket pops out clearly** (2026-12-30, `0x38`: *barely feels 3D*): the rippled brown tiles at its foot are its raised edge, and the big leaves stand up like sprites. What was disliked before was a bulge one tile wide and three tall: the height goes with the width, and nothing stands up that is not drawn so | [props.md](../renderer/props.md) |
| Thickets are *way better* since 2026-12-30. The tiny pale flowers in the dark grass (`0x38`, `0x5B`) are decoration too, each a small thing of its own; they answer whoever walks through them: trodden down for a while, or moved by a little wind (2026-12-30) | [props.md](../renderer/props.md) |
| Mushrooms, and the face in the hole, stand up as flat cutouts too | [props.md](../renderer/props.md) |
| The village lies on a hill: levels where the huts are, ramps where steps are painted, cliffs and no hills between them | [terraces.md](../renderer/terraces.md) |
| Grass one can cut is flat ground with small bumps, one per tuft; on a ramp it follows the ramp | [terraces.md](../renderer/terraces.md) |
| A cliff is a cliff: upright, flat on top, all of one room equally tall, 3 tiles in `0x5B` and the canyon `0x59` | [terraces.md](../renderer/terraces.md); `0x59` `0x5B` `0x67`: [faces.md](../renderer/faces.md#cliffs) |
| The volcano `0x3B`: grey rock 3 tiles high and upright, crust and lava one level; the wall at the back 4 to 5 tiles, 90° | [terraces.md](../renderer/terraces.md), *By colour* |
| Magmar's cave `0x3F`: lava and crust are one flat level, the grid of pipes lies level above it, we stand on the pipes; the pipes and Magmar have volume; the wall is 4 to 5 tiles, 90° | the same |
| Walls the game never shows from the side (the volcano) have the pattern of the north wall | [terraces.md](../renderer/terraces.md) |
| A house has no roof tiles on its side: without other information it looks the same all round | [world.md](../renderer/world.md) |
| An awning leaves no copy of itself on the floor; the side bars of a stall are level with the bar in front | `0x0A` |
| **A stall is a whole stall** (2026-12-30, `0x0A`): counters with their cloth on every open side (south, east, north, west where nothing closes it), also where the drawing shows only two of them; otherwise it looks like a hole. The poles carry the roof: straight, unbroken, from the ground up to the awning. The short ones are the **back row**, seen behind the counter and the trader | `0x0A` |
| **A cage is a cuboid** with bars on all sides and on top, and its shadow is that of a cuboid of bars (2026-12-30) | `0x0A` |
| **A roof is a roof:** the roofs at the southern edge have a slope or a height, no flat sheet on the ground (2026-12-30) | `0x0A` |
| A door sits whole in its frame: posts and lintel unbroken around the leaf (2026-12-30, *very broken*) | `0x0A` |
| The market's wagons are close to good (2026-12-30); no scrap of them may float beside them | `0x0A` |
| The great bug in Bugmuck (`0x67`) pops out of the map and looks stunning; its legs are hollow, one walks in them sideways and under them only north and south | [giants.md](../renderer/giants.md) |
| No decoration that floats or hangs in pieces: a thicket, a weed, a bone is one thing on the ground (`0x67`, 2026-12-26) | *What grows and lies about* in [faces.md](../renderer/faces.md) |
| Bugmuck's upper level is a plateau 3 tiles above the ground; along the north wall lies a higher one nobody can walk on | [giants.md](../renderer/giants.md) |
| Small lava pools (`0x3C`) are pits, very full, with 90° edges | the same |
| The sand pits `0x59` have three levels: sand, the stone path 3 tiles above it, and a plateau nobody reaches 3 tiles above that. The arch to the acid rain is flat on top and level with the plateau | [faces.md](../renderer/faces.md#cliffs) |
| Bugmuck's mud runs out into the sand without a cliff | the same |
| The sides and the back of a cliff are 90° walls, never slopes | the same; still slopes in `0x07` |
| Cracked grey rock in the volcano is a ramp, the brown beside it a steep wall | [terraces.md](../renderer/terraces.md), *By colour* |
| One walks through the volcano's tunnels, not over them: the game says who is on which level | `kRoughPlane`, the same page |
| The bone room `0x17` has three layers of paths, top, middle and bottom (2026-12-26) | *Three storeys*, [panels.md](../renderer/panels.md) |
| `0x17` is 8 to 9 of 10 (2026-12-30): it sells the effect, all bridges work. To the 10: the teeth at the rims of the bridges all have **one angle, here flat**; the ways out at the sides are 3D pieces of the giant insect’s legs; the way out in the north is a huge gate into the boss’s chamber; the legs of the bridges have more body, their openings lie deeper | [bones.md](../renderer/bones.md), *What a five looks like here* |
| Half pipes, green and rusty, are thin round shells with a flat riveted strip on each side, two of them could be screwed together. No cuboids. They look the same in every room (2026-12-28) | [pipes.md](../renderer/pipes.md) |
| Pipes carry water: every end is joined to something, there are no gaps. **Where two cross without room for both, the whole pipe goes straight on through the half pipe** (2026-12-30; the bend below the other looked awful): it is a cheat, so nothing of it may show inside the trough. Whole pipes are **hollow**, not filled with black: one sees the Boy pass in them, and nothing cuts him | [pipes.md](../renderer/pipes.md) |
| A drawing is the same thing in every room that uses it: its form belongs to the tile, not to the room | [reviewing.md](reviewing.md), *A drawing has one form* |
| Indoors a room is a hollow box cut into stone: one height for the walls, mostly one level for the floor, nothing between without a reason | the same, *The owner's questions*; [halls.md](../renderer/halls.md) |
| The bushes of the raptors (`0x5C`) are big round bushes; the big ferns pop out too, but make no huge bulge | [props.md](../renderer/props.md) |
| The crystals of `0x27` are huge bodies; its pits have 90° walls, and the spikes in them are only decoration | `kRoughPit`, [terraces.md](../renderer/terraces.md) |
| Most of the overworld is flat: whatever sticks out of a room's height map is a cliff or a fault | [heights/](heights/README.md) |
| Painted people and animals are flat 2D planes like the Boy, in the market too | [panels.md](../renderer/panels.md) |
| A house fills its corner up to the wall and has no holes | `0x08`, `Lends` in `src/soe_maps3d_world.c` |
| Buttresses are smooth; a statue is split into segments; a tree's crown stands a little before its trunk | `panels` in [shape-language.md](shape-language.md) |
| Rooms of act 2 are stamped into brick: stone up to the ceiling, 90° sides, mostly one depth, the hidden passage inside the wall | [halls.md](../renderer/halls.md) |
| The makers' test map `0x15` is flat; its yellow marks shine and do not smoke | `Sparks` in [world §4](../renderer/world.md) |
| The pyramid is a stepped pyramid with plateaus; its cracks were paint until 2026-12-30: then he wished them to go in. The light yellow ground before it is flat; the tiny pyramids are real ones | `0x06`, [props.md](../renderer/props.md) |
| The arena `0x1D` has a trench with burning fire round the fighting ground, no bump; its pillars are cylinders; the heads in the front rows are flat planes | `0x1D`, panels |
| **The arena's fire has depth** (2026-12-30, `0x1D`): the trench goes down, one fence close to the ring and one far at the back, the flames a layer of their own between the two. The fire is a very bright light: fence, pillar and Boy throw shadows from it. The pillars are good | `0x1D`, [light.md](../renderer/light.md) |
| Of the audience in the south only the heads stand up like sprites, not their seats (2026-12-30) | `0x1D` |
| **A pit is as deep as its wall is drawn**, from the rim down to its floor, and one depth all round. Where something in front hides the lower part, the wall goes on behind it as its neighbours show it (2026-12-30, `0x1D`: 32, two tiles; the middle of the south had 16) | `0x1D`, [faces.md](../renderer/faces.md) |
| **The holding room** (2026-12-30, `0x1E`): the bright bricks are a bench of blocks, each 1 x 1 x 1 tile; 1 x 1 x 3 and 1 x 1 x 1 together make an L. The corners in the southwest and southeast have that bench too | `0x1E` |
| `0x1E`: the western wall has a wall's pattern, no drawn-out beams; mesh and collision are the same line, and no wall stands before the Boy where 2D shows him | `0x1E` |
| `0x1E`: the armour in the south stands on the ground, also when it can then hardly be seen; the same in the hidden room. Its gourd is a widget | `0x1E` |
| **All supports of Nobilia’s walls use the same tiles, so they are one mesh, built by one piece of code.** The tiles carry the information how their mesh looks (2026-12-31): a very slim upright triangle, one stone deep. The same goes for whatever else a town repeats | [wall-support.json](tiles/nobilia/wall-support.json), `mesh` in [tiles/](tiles/README.md) |
| **A hidden passage hides whoever walks in it, as in 2D.** Its entrance may be hinted at in the wall, as an opening (2026-12-30, `0x1E`). The hint is a very subtle crack in the wall: with none nobody would know the way, with a plain one it is no secret (2026-12-31, `0x3C`) | `0x1E`, [tunnels.md](tunnels.md) |
| **The throne room** (2026-12-30, `0x4D`): the banners hang inside, before the windows, not outside. The white houses go on behind the windows, so that one never looks past them (above all in the west). No painted reflection on the floor: the floor itself reflects | `0x4D`, [water.md](../renderer/water.md) |
| `0x4D`: the red cloth at the left and right border is a curtain in the foreground, not the side of the room (2026-12-30) | `0x4D` |
| **`0x4D`, second look** (2026-12-30): *really good now*. The drapes go on far to the left and the right in plain black, like a canopy. The whole arch shows in the floor, as in the game's paint. The railing is a row of cubes in the background, the upper part of its tile seen from above and the lower from the front | `0x4D` |
| A picture on a wall does not smoke, however bright it is (2026-12-30, the portrait of `0x4D`) | [smoke.md](../renderer/smoke.md) |
| **Walls have their authentic size, always**, unless the owner changes the rule: where a wall as high as the others hides something 2D shows (the strip of lava in the south of `0x3F`), the wall wins (2026-12-30) | `0x3F`, the caves of the volcano |
| The market `0x0A` is *perfect* since 2026-12-30; what we add there (counters on the open sides) is on the list of changes: [departures.md](departures.md). Its southern houses must be seen, not only the edge of their roofs | `0x0A` |
| `0x3F`: the floor of pipes shows that it is made of pipes: the round of each pops out a little, though one walks on it (2026-12-30) | `0x3F` |
| **Nothing invisible hides people.** Where a face replaced a drawing, the dots of the old drawing hide nobody any more: `0x1E`, below the torch in the south and in the hidden passage (2026-12-30) | `0x1E`, all rooms with faces |
| Never incomplete sprites: nobody is cut off at the edge of the old 4:3 picture, and nobody is a neck and a paw because the game hides the rest behind a wall that stands elsewhere in 3D (2026-12-30, `0x1B` `0x08`) | `FindWhole` and `Completes` in `src/soe_maps3d.c` (with depth always, no mod needed); [whole-sprites.md](../mods/whole-sprites.md) |
| `0x1E` looks very good (2026-12-30). What he missed: its southern wall looked weird, and the room lay in painted shadows while the light seemed not to work there. Both rebuilt the same day, not seen by him yet | `0x1E`, [light.md](../renderer/light.md) |
| The mesh of `0x17` is a 10 of 10 (2026-12-30) | `0x17` |
| The desert goes round (`0x1B`), and its shadows must go round with it: no dark squares on open sand (2026-12-30) | `0x1B` |
| **No cloud shadows in the desert** (2026-12-30, `0x1B`): on open sand they were taken for faulty shadows, and the sun is what hurts there | `M3dCloudless`, [weather.md](../renderer/weather.md) |
| **The oasis** (2026-12-30, `0x1B`): the pool is a cuboid of stone with a smaller cuboid cut out of it, and in that the water. The palm follows the rules for trees: its trunk stands up, its leaves come a little towards us, so that they pop out | `0x1B`, all palms and basins |
| **A mirroring floor is as sharp as the picture** (2026-12-30, `0x4D`): no streaks, no torn rows. A column's mirror image is as long as that of the wall behind it, for in 2D both are equally high | `0x4D`, `soe_maps3d_mirror.c` |
| **What grows behind a hut is not part of it** (2026-12-30, `0x33`): with the hut hidden the thicket behind it goes on, also where the hut had covered it in the drawing; no earth with a straight edge | `soe_maps3d_bare.c`, all huts |
| **Fire burns in the middle of its trench** (2026-12-30, `0x1D`): it looks like real fire, not like a picture on the back wall and along its corners. There are as many lights as there is fire. The covered boxes in the audience, like tents, stand out clearly | `0x1D` |
| Trodden flowers do not rise at once: the trail stays for a while (2026-12-30, `0x41` `0x38`; he likes them) | [props.md](../renderer/props.md) |
| **The swamp** (2026-12-30, `0x65` `0x66` `0x01`): a bridge is joined to the land at both ends, nothing hangs loose. The roots of the trees that carry bridges, and the great stumps, are bodies, not paintings on the ground. Where a thing stands as a body its flat drawing is gone: no second gourd behind the first. What the game draws see-through stays see-through: no dark squares round the branches of a post | swamp rooms, all bridges |
| **Rock stands upright** (2026-12-30, `0x59` `0x5B` `0x67`): its walls are close to 90 degrees, no leaning funnels, no single tiles with gaps between them, no holes on the side away from us, no scraps beside it. What is drawn as a raised plateau is one: closed all round, flat on top. No blocky dark squares as shadows on rock | canyon, mire, all rock |
| **Where a wall is, one cannot walk, and where one cannot walk, the wall is** (2026-12-30, he meets it in most rooms): the edge of a rock or a wall lies on the line where the collision stops the Boy, also when the camera has moved on and the picture shifts with the depth | all rooms |
| Single dry plants stand up like sprites (2026-12-30, the dry flower of the canyon) | `0x59`, [props.md](../renderer/props.md) |
| **The pyramid’s stairs** (2026-12-30, `0x06`): the flight is cut into the stone as one piece, with the same cheek on both sides; no strip of steps beside the steps, no dark slot, no loose tile of floor in the wall. The cracks go in | `0x06` |
| **The palace block** (2026-12-30, `0x0B`): no gap between palace and wall, no black hole in the pavement. Iron spikes are round bodies, here and inside the pyramid. The water in the court lies calm: no rings nobody made | `0x0B`, pyramid rooms |
| **The side walls and the southern wall look like the northern one** (2026-12-30, seen in `0x3E` `0x3B` `0x3C`, true for many rooms): upright, as high, with the northern wall's own paint at its own size and with its light. No paint drawn out into streaks, no ramp where a wall belongs, no bands, no slits or black notches where a wall meets the floor or the next wall, corners closed. A side wall that is drawn leaning stands upright on the line that stops the Boy (`0x4C` `0x0B`; its bricks there are ours, not yet judged by the owner) | all rooms indoors and all courts, [halls.md](../renderer/halls.md) |
| In the throne room a painted shadow outside the arches lies beside the bright mirroring floor inside, with a hard edge between (2026-12-30, `0x4D`): it looks a bit weird. Light and mirror go over the edge as the floor does | `0x4D` |
| Hidden decoration takes no flower behind a hidden hut with it that key 4 (widgets) does not own (2026-12-30, `0x33`; else close to perfect) | `0x33`, [bones.md](../renderer/bones.md) |
| **The beasts of the gate court** (2026-12-30, `0x4C`): good that they hide the Boy, but then all of him: nothing of him shows through a head or a neck that stands before him | `0x4C` |
| **A shadow painted on the ground gives way to a real one** (2026-12-30, the bridges of the swamp): it moves with the light, and it has the shape of what throws it, so below planks with gaps lie stripes, no solid band | all bridges, `0x65` |
| Thickets as walls of leaves are the right idea, in the swamp they still look cheap: single torn sheets, one behind the other, with nothing between (2026-12-30) | swamp thickets |
| **A mirror image in water** hangs together: it begins where the thing touches the water, or as far below the water as a bridge is above it, and nobody lacks his feet in it (2026-12-30, the bridges of the swamp) | [water.md](../renderer/water.md) |
| `0x27` (2026-12-30): that bones stick out is good, but none of them floats. The great skull in the north is a body, flat on top, where the alchemist walks over it | `0x27` |
| The great insect is a body one walks into (`0x18` `0x67`, 2026-12-31): its eyes and its mouth are windows, with no complex mesh; its teeth point a little outwards and towards each other. Its legs are closed at the bottom, and nobody clips through them | `0x18`, `0x67` |
| The slide is 3D, and the snake of bones lies on the floor, not beneath it (2026-12-31) | `0x16`, `0x17` |
| Plates in the floor are flat plates: they do not bend the mesh behind them (2026-12-31) | `0x69` |
| **A way in is seen at least as well as in 2D** (2026-12-31): no thicket before the entrance to `0x26`; the hidden way in the volcano can be found, and the room behind it lies on the level of its entrance | `0x25`, `0x3C` |
| A large flower of the swamp pops out like a sprite (2026-12-31) | `0x65` `0x66` `0x01` |
| The great stump stands in the middle of its platform: the platform was built round it (2026-12-31) | `0x65` |
| **The palace is one house with an upper storey**, not two fronts, one behind the other; the upper storey is the ground floor copied on top of itself, flush with it, no setback (2026-12-31) | `0x0B` |
| **What lies beneath a bridge is modelled without the bridge**: take it away, make the ground and water look good on their own, bring it back (2026-12-31) | `0x65`, every bridge |
| The hall of the pyramid's boss has diagonal walls between the ones at 90°: fronts upright, the sides that join them slant in their own drawing (2026-12-31) | `0x58` |
| The tower in the sky is three **straight** towers, joined by slanting bridges, as seen from the world map. The middle one is the measure, for it holds the lift. Behind them is a plain blue sky box for now. Platforms that make no sense in 3D are connected all the same (2026-12-31) | [`0x37`](rooms/37/README.md) |
| The triangles that support the town wall are slim: no deeper than the one stone they are drawn with (2026-12-31) | `0x1B`, the town's gate in the desert; the same in the town wall's rooms |
| At a crossing of two ways nobody is cut by an edge or a front: he is before it or in it (2026-12-31, the volcano; perhaps every crossing) | [tunnels.md](tunnels.md) |
| Pillars are bodies, what decorates them is a flat plane before them | `0x1C`, `0x2B`, panels |
| Walls look alike from all sides | `0x0C` |
| The ravine `0x4F` is deep and steep; the holes in `0x2F` are cuts of 90°; its dry grass stands up flat | [terraces.md](../renderer/terraces.md), [props.md](../renderer/props.md) |
| The pyramid's maze `0x55` `0x56` `0x57`: straight blocks, closed at the back, all walls connected; the gallery is a plateau one tile deep with pillars on it; spikes stand on the walls; a sarcophagus is a cuboid; statues are flat planes on cuboid sockets, away from the wall; urns are round | *Rooms of exact pieces* in [panels.md](../renderer/panels.md) |
| **The pyramid's walls are trapezoids** (2026-12-31, `0x55` `0x56` `0x57`, the whole dungeon): wider at the bottom than at the top, but straight; one shape for every wall of every map, and the maze comes out of one program. Walls, corners and maps join without gaps. Statues do not stick into the wall. This takes the place of "straight blocks" above | the pyramid's generator |
| The temple `0x2B` is made of plain cuboids. The halls inside should be too: their columns and chasms are done, the rest is still open | the same |

## Light

| Rule | Where |
|---|---|
| Fire pits, hearths and hut windows shine | `shines` in [tiles.md](tiles.md) |
| Light falls down stairs and ledges, not up them | [light.md](../renderer/light.md) |
| A glowing Boy throws no shadow in his own light, and his outline shines | [light.md](../renderer/light.md) |
| The green act 4 weapons shine; the flash at 100 % stamina does not | [light.md](../renderer/light.md) |
| The cat and the baby buggy lady in Podunk are not light sources (2026-12-29) | [light.md](../renderer/light.md) |
| The Evermore machine, both Tesla coils, and the electric lightning arc radiate light (2026-12-29) | [light.md](../renderer/light.md) |
| Painted shadows go, real ones take their place | `shade` in [tiles.md](tiles.md) |
| A window is the brightest light in its room, with visible rays, and not white-hot itself | `Beam` in [light.md](../renderer/light.md) |
| Stained glass and openings to the outside are lights with rays; green torches are lights; pennants are none | [light.md](../renderer/light.md) |
| Displays and monitors are lights while they are on; laser gates and lamps too; a heater is a large, intense one; a vent has a light under it | `Shine` in [light.md](../renderer/light.md) |
| Rays through stained glass have the glass's colours | *A window is a beam*, the same |
| A window is no hole with light coming out: its bars and its glass shape the light. Rays through the grid, and a patch on the floor in the shape of the window, the grid and the colours of its panes (2026-12-26) | *A window is a beam*, the same |
| Patches of light the game painted on the floor go where ours fall, and they say how ours should look: the sun stands so that both look alike (2026-12-26) | *The sun stands where the artists had it*, *The painted light goes*, the same |
| Parallel windows in one wall throw their patches on one level (2026-12-26) | the same |
| A castle's window is a slit in a thick wall: slim light, and it plays on the slanting sides of the niche (2026-12-26) | *A slit is a window in a thick wall*, the same |
| Through the Tinker's window one sees another rooftop: no stained glass, so its light is white (2026-12-26) | *Not every window is stained glass*, the same |
| A lifting beam is more than a white shape, and is no part of the background | *The lifting beams* in [light.md](../renderer/light.md) |
| Flags, armour and lamps stand apart from the wall, all over act 3 | `Card` in [props.md](../renderer/props.md) |
| The giant pipes one crawls through are 3D models, pipes on walls are round | `Tube`, the same |
| The Tinker's decoration and pipes are no part of the room: each is a 3D model of its own and throws a shadow (2026-12-26) | *Pipes, globes and instruments stand free*, the same |
| No weird shadows in a window's rays: soft, no blocks or stripes | `SeesWindow` in [light.md](../renderer/light.md) |
| Fires smoke, as a simulation | [smoke.md](../renderer/smoke.md) |
| Around a stove it is bright, not dark; no blocky shadows from a stump or at a hut's door | [light.md](../renderer/light.md) |
| The cinema glows | [light.md](../renderer/light.md) |
| Lava glows and bubbles | *Lava* in [light.md](../renderer/light.md) |
| A lava pit is a strong warm light | `M3dLavaLamps`, the same |
| No blocky ghost shadows: soft edges, seen best with the Boy's lamp | `Soften`, the same |
| Shadows fall right close to a light too: it burns where its flame is drawn | [light.md](../renderer/light.md) |
| Outdoors: no light without a source, no rays on sand or water. Clouds have soft shadows that drift over the ground | *Clouds* in [light.md](../renderer/light.md) |
| Weather (cloud shadows, states of the sun, rain, snow, thunder) and surroundings (swamp and bog air, fog, fireflies, ants, bugs, machines, sandstorm, god rays through the canopy), each with a switch (2026-12-24) | [weather.md](../renderer/weather.md) |
| Snow lies only where it can stay: not on walls, not at anything that burns or smokes, but on top of palms; everybody leaves footprints in it (2026-12-25) | *Snow that lies* in [weather.md](../renderer/weather.md) |
| The picture must not look flat (2026-12-25) | *Relief* in [light.md](../renderer/light.md) |
| Sand is a simulation too | *Sand* in [weather.md](../renderer/weather.md) |
| What the swamp's boss spits glows, and so do the lantern enemies: they are a kind of fire (2026-12-31) | *Where the lights are*, the same |
| The teleporter's animation glows | *Where the lights are* in [light.md](../renderer/light.md) |
| In the Oglin tunnel `0x4B` the Boy has the light of a torch; it shows roughly as much of the floor as the bright circle of 2D (2026-12-31; before: "a little more" than that) | *Torch in the dark*, the same |
| In the Oglin tunnel `0x4B` nobody is seen outside the light, also those 2D shows there (2027-01-01) | *Torch in the dark*, the same |

## Flights

| Rule | Where |
|---|---|
| The flat Mode 7 ground is a landscape, with the same look, view and handling as in the game, only better (2026-12-27) | [flight.md](../renderer/flight.md) |
| What matters on it: water, the big landmarks (volcano, the great bug, arena, mountain chains), and the fires that mark where one can land | *Landmarks*, *Fires*, the same |
| The flying machines are 2.5D: the game's own sprites on a body with depth, no squares. Models of them were made and set aside on the rule about sprites (2026-12-27) | *The machines*, the same |
| Never into the mesh: the camera stays clear of it (2026-12-27) | *The camera*, the same |
| Light with drop shadows of what is big. The map is no sphere of which half lies in the dark | *Light*, the same |
| The ground has no holes; what stands on it is no part of it: trees, booths, huts, arena, castles, chessboard | *Trees*, *Landmarks*, the same |
| Not bound to the game's resolution, only to its rough form and idea | *Grain*, the same |
| The rooms' fancy water: rivers flow the way they do in the game, the ocean has waves | *Water*, the same |
| Weather and hours as in the rooms; speed is to be seen; now and then something happens below, as a sandstorm | *Weather and speed*, the same |
| It looks like the game's rooms seen from above, not like computer graphics of the nineties: every landmark is compared with its room, nothing is invented (2026-12-27) | *From the rooms*, *Landmarks*, the same |
| Models the rooms already have are used (2026-12-27) | `src/soe_maps3d_borrow.c` |
| The tower beside Ebon Keep's fire pit is a rocket launching station (2026-12-27) | `M3dLaunchTower` |
| The dog of Nobilia is a whole body, the great bug looks as in the game (2026-12-27) | `src/soe_maps3d_beasts.c` |
| The dog is a greyhound that lies as a sphinx, with the drawing's stones, dark lines, crest and snout; the same model in `0x08`, `0x09`, `0x36` and here (2027-01-01) | [stone-dog.md](../3d-models/stone-dog.md) |
| A new model is shown as a concept first, and built after he agrees (2027-01-01) | [3d-models](../3d-models/README.md) |
| Crustacia lives inside the wall, not on the ground, and its cliff is closed (2026-12-27) | `src/soe_maps3d_homes.c`, *The land*, the same |
| The river that has dried up is carved into the land, just without water (2026-12-27) | `IsDry`, *The land*, the same |
| Trees do not pop in; the picture leans the way the game does (2026-12-27) | *Trees*, *The camera*, the same |
| Nothing on the land turns with the player: decoration is 3D (2026-12-27) | *Bodies*, the same |
| Act 1 shows only palms and the canopy; infer what carries the canopy and add some palms (2026-12-27) | *Bodies*, the same |
| What is painted on a mountain stays the same while one flies at it and away (2026-12-27) | *From the rooms*, `Lie` |
| Each landmark as distinct as its room: the volcano pointed, the waterfall out of act 1, the swamp, the launching tower a cylinder, the palace, the market with its houses on the outer sides and no grid, a sandy coast (2026-12-27) | *Landmarks*, the same |
| Neither the palace nor its water blinks; torches and the fountain look real (2026-12-27) | *Colours, grain*, `M3dSteady`; *Fires*, *Water* |
| Good as they were in the second version: flowing rivers, huts, volcano, mountain chains, resolution, weather, arena, chessboard; mostly also act 1's trees, fire pits, the bug, Crustacia (2026-12-27) | the same |
| Every flight can be started by a key | the mod [Flights](../mods/flights.md) |

## Water

| Rule | Where |
|---|---|
| Calm, idyllic, never twitching; a sea is one surface, not cut by tiles | [water.md](../renderer/water.md) |
| Ripples only where something touches it; water below a rim stays still | [water.md](../renderer/water.md) |
| It mirrors characters and buildings, and ripples break the mirror image | [water.md](../renderer/water.md) |
| Bugmuck's tar is a liquid too, though black and still | [giants.md](../renderer/giants.md) |
| Light plays on it. It must not look lame: no dots in rows, each water its own character (2026-12-24) | [water.md](../renderer/water.md) |
| Who stands in water stands a little below its surface, and the mirror image shows nothing of what is under water | [water.md](../renderer/water.md) |
| In the pipes it rushes as fast as it carries the Boy | [water.md](../renderer/water.md), *A current streams* |
| Water knows storeys: whoever walks through a tunnel or a whole pipe makes no ripples on the water that lies above or below that way, and the mirror image in a whole pipe follows its round (2026-12-30, `0x3D` `0x3E`) | [water.md](../renderer/water.md), [pipes.md](../renderer/pipes.md) |
| **The spirit of the original fluid stays; the new one takes its properties from it.** Where 2D shows tiles inside the water, so does ours. **No tiles are invented under water** (2026-12-31; not carried out yet: Living Water still copies a floor there) | [fluids/target.md](../fluids/target.md) |
| Snow comes from the snowy weather only; ice waits until liquids look 10 of 10 (2026-12-31) | the same |
| Swampy water lies one tile below the ground; islands and bridges are level with the ground and mirrored in it, lilies and stones stand out of it (2027-01-02, `0x40`, as the swamp of act 1) | `0x40` |

## How we work

| Rule | Where |
|---|---|
| Descriptions of rooms are public, in `docs/`, as long as nothing of the game itself is in them (2026-12-30) | [progress.md](progress.md), *What may be published* |
| Objects replace tiles, and the mesh is made of tiles: who looks into a room looks for what changes in it, and whether the new tiles break the room (2026-12-30) | [objects.md](objects.md) |
| Each tile says *pass through* and its level: tunnels are found without playing, and the mesh holds for whoever walks on top and for whoever walks beneath (2026-12-30) | [tunnels.md](tunnels.md) |
| The canopy is known exactly, has a colour and a key of its own, and does not hide what is under it (2026-12-30) | [tiles/](tiles/README.md), [bones.md](../renderer/bones.md) |
| For every tile it is written down what it is, what of, what for, which whole it belongs to and how it stands in 3D: an even wall is 90°, a half pipe a half pipe (2026-12-30) | [tiles/](tiles/README.md) |
| The same tile gets the same mesh, from the same program, in every room: the sewers `0x12` `0x79` use the pyramid's walls, so they are built by its generator (2026-12-31) | [tiles/meshes.md](tiles/meshes.md) |
| Rooms that are nearly the same share tags, rules and program (2026-12-31) | `twin` and `mesh` in [rooms/](rooms/README.md); `tools/renderer/rooms/kin.mts` finds them |
| Some tiles are used for the ceiling only, a door's ledge for example: they mark the usually flat upper bound of an indoor room, and never lie elsewhere (2026-12-31) | `marks` in [tiles/](tiles/README.md) |
| The outline 2D draws on top of the walls tells the room's form. Side walls take the pattern of the northern wall, of which we know the most (2026-12-31) | [halls.md](../renderer/halls.md), *The four walls* |
| Of some things 2D shows the upper half only, for a wall stands before them: candlesticks, armour, much decoration in acts 2 and 3. It is the same widget as the whole one, and in 3D one sees its lower half (2026-12-31) | [furniture.md](../3d-models/furniture.md) |
| Furniture is a model: bookcase, banner, table, chair, crate, barrel. Small things on a table stand up as little pictures; rubble is a body or such pictures (2026-12-31) | [furniture.md](../3d-models/furniture.md) |
| **A castle wall is cobbled where no column is drawn** (2027-01-02, `0x72`): the sides nobody painted take `keep/stone-wall`, never the stripes of `keep/wall-columns` | `paint` in `castle.mts` |
| The greenery on a castle's wall is no part of it: a small stone balcony with a tiny tree in it, and it stands out from the wall. So do the two trees in their trough (2027-01-02, `0x72`) | `woods/ragged-crown`, `nobilia/round-tree` |
| A door in a side wall looks and works like one in a northern wall: arch, two pillars, planks with iron bands. Open, it shows the game's own open door (2027-01-02, `0x72`) | `keep/plank-door`, `keep/door-arch`; objects 0 to 5 of `0x72` |
| A way down into a cellar is a stone cuboid with smaller cuboids cut out of it: the opening, and the gap one walks in at (2027-01-02, `0x72`) | `shaft` in `tools/renderer/models/furniture.mts` |
| A door's frame is hollow: one walks through it. The mark over a door is level, on the wall's top, over the middle of its door (2026-12-31) | `castle.mts`, `furnish.mts` |
| No tile hangs loose or flies, in act 3 above all (2026-12-31) | `float`, `ceiling` in [reviewing.md](reviewing.md) |
| A rebuilt room that is worse than its old version goes back to that (2027-01-01) | [reviewing.md](reviewing.md), *Old beside new* |
| What tiles there are is asked of the map editor, not collected again (2026-12-30) | `tools/renderer/tiles/facts.mts` |
| Old and new mansion fronts (`0x02`/`0x03`) share one mesh, walkable porches, extended fence walls without gaps, 3D balcony railing in front of the player, overhead canopy trees, and non-smoking orb (2026-12-29) | `out/renderer/rooms/mansion.mts`, `gate.mts`, `src/soe_maps3d_rough.inc` |
| Hut collision and 3D southern cutaway wall match strictly outside walkable floor and cover the Boy at the bottom edge; window glow fades softly, brightens the room, and lets actors/tables cast shadows without square fire-bowl shadows (2026-12-29); since 2026-12-31 the southern wall is as high as the others and stands further south, by the rule for all rooms | `src/soe_maps3d_interior.c`, `src/soe_maps3d.c`, `src/soe_maps3d_light.c`, `out/renderer/rooms/51/gen.mts` |
| Fire Eyes' Village (`0x25`): four earth tiers (`0`/`32`/`48`/`80`), marked vertical ramps and front-bank horizontal ramp H1, pure dirt/plants without artificial walls, canopy removed from ground level instead of doubled (2026-12-29) | `src/soe_maps3d_rough.inc`, `src/soe_maps3d_tiles.c`, `src/soe_maps3d_world.c`, `out/renderer/rooms/25/gen.mts` |
| People painted into the ground stand up like sprites, whole, with a shadow (2026-12-31) | `0x08`; [departures.md](departures.md) |
| Beds, counters and vases are bodies that stand on the floor and drop a shadow; a column with a face is a cylinder between a cuboid base and top, the face flat (2026-12-31) | `0x0C` `0x1C` |
| A bench hugs its wall and never points into the room; torches on walls of one room hang at one height (2026-12-31) | `0x1E` |
| A scene is in depth from its first picture: nothing begins flat and leaps (2026-12-31) | [world.md](../renderer/world.md), *A painted view behind the room* |
| Keep a picture of every step, faults too | `out/renderer/archive/`, never in git |
| While the maps are worked on, no weather and no mode that has nothing to do with them (2026-12-26) | `QUIET` in `tools/renderer/lab.mts`; God mode stays, it puts the Boy anywhere |
| After each pushed batch the owner's program is renewed: `build/SecretOfEvermoreSNESRecomp-3d` | `lab.mts play` |
| The owner's own test runs with this mod and widescreen only | `build/mods/preloaded/state.toml`, theirs |
