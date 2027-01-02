# Changelog

One section per release, newest first; the release page shows it. `VERSION` names the release `develop` works towards.

## 0.1.1

- **New mod: Fluids.** Standalone presentation-only mod (`Display`) with dropdown selectors for **Lava** (default **V20: Painterly HD-2D Volcanic Lake**, replacing blown-out circular rings with calm `#C86E2C` terracotta, subtle threads, and top-left ledge shadows; includes `V11–V19`, Round-1 dramatic variants, `Vanilla`, and `3D Maps Classic Glow`), **Water**, **Waterfalls & rapids**, and **Swamp, quicksand & sludge**, plus *Shoreline shadows & foam* and *Animate fluids*. Works natively inside 3D maps (keeping Living Water reflections, wader ripples, and ambient lava heat lighting) and standalone in 2D/Widescreen.
- **The game no longer quits when colours fade.** Now and then a fade ended the program, for example at the Revealer spell that shows hidden bridges.
- **The game no longer freezes while a script calculates.** Rarely, all characters stopped for good while the picture went on; seen in the desert (`0x1B`) with *Whole room alive* on.
- **3D maps: furniture in the castles and the cellar** (`0x0E` `0x0F` `0x60` `0x6F` `0x71` `0x72`): bookcases, tables, chairs, crates, barrels and banners are bodies with a depth of their own, and food, stones and books stand up on them. Candlesticks that 2D cuts off at the southern wall stand on their feet.
- **3D maps: the castle corridor with six pillars** (`0x0F`) is built anew: closed upright walls, arches one walks through, round pillars, a stone railing beside the stairs. **Both dining halls** (`0x0E` `0x6F`) have whole southern walls.
- **3D maps: the castle's galleries** (`0x72`) are built anew: plain stone between the columns, side doors as deep arches one walks through, with the leaf at the jamb when they are open, balconies with thickets in front of the wall, trees that stand in their troughs, and vents as blocks with openings.
- **3D maps: the castle's seventeen chambers** (`0x71`) are closed, with straight walls, whole landings and railings. In the dining halls and the corridor (`0x0E` `0x6F` `0x0F`) the carpet goes on behind the tables and nobody stands in the black any more; the arch of `0x5E` has its wall when the crates are gone.
- **3D maps: the bridge over the gorge, the clearing and the cave by the waterfall** (`0x1F` `0x20` `0x21`): cliffs fall upright to the river, the stone slab and the six blocks are whole bodies, rocks at the shore are round, and the clearing's rim keeps its grass.
- **3D maps: nobody vanishes behind a wall in the castle's galleries** (`0x72`): the walls between galleries and chambers are low where one walks beside them. In the chambers' corridors (`0x71`) both flights to the side have their steps and railings again, and the passages between the corridors run through under their banner arches.
- **3D maps: the garden with the well** (`0x6C`) lies on a cliff: the dark tree tops behind it are a wood far below and no longer a mountain. **The stair along the tall wall** (`0x75`), **the black maze of brick** (`0x73`) and **the insides of the two wagons** (`0x63`) are closed rooms with whole walls, rails and pipes.
- **3D maps: the stairs of both dining halls** (`0x0E` `0x6F`) climb to a landing on either side. The eastern ones lay flat, and at the head of the western ones one dropped back to the floor.
- **3D maps: the sewers** (`0x12` `0x79`) have the same sloped walls as the pyramid, which are drawn with the same stones, and closed rock where the roof has come down.
- **3D maps: three rooms of the station are back to how they were before the rebuild** (`0x7E`, `0x4A`, `0x43`): the machines in the acid stand whole again, the arena's pipes are round, the consoles have their pipe on top.
- **3D maps: Act 4 station rooms rebuilt as closed 3D cuboids** (Round 2 fixes verified visually in `0x46`, `0x47`, `0x4A`, `0x42`). Professor Ruffleberg's lab (`0x46`) keeps its arched fan doorway, unobstructed consoles and red button rack, clean east lifting beam bay floor, and stepped floating podium stairs; `0x47` and `0x4A` keep full southern floor visibility and unobstructed robot faces; `0x42` removes floating exterior scraps and restores its brown riveted corridor wall (`flat` 0.00% across all 12; live beams and displays kept).
- **3D maps: the great stone dog** of Nobilia is a real statue now: a greyhound that lies like a sphinx, with its headcloth, stones and paws, from every side. The same one is on the market square (`0x08`), in the scene with Aegis
  (`0x09`), in the jungle's first clearing late in the game (`0x36`), and on the world map.
- **3D maps: hidden bridges glow**, every one of them: once the Revealer shows them, their stones shine, shimmer and light what is near.
- **3D maps: the rope lift and the skeleton's ferry are bodies** (`0x07` `0x68` `0x1B`). The lift's shadow lies on the river far below it; the ferry leaves a furrow and the marks of its oars, and its riders leave no prints.
- **3D maps: bursts, the open energy core and living sparks glow** and light what is near.
- **3D maps: Rimsala** (`0x58`) no longer sinks into the walls or vanishes for a frame.
- **3D maps: the pyramid's mazes** (`0x55` `0x56` `0x57`): every wall has the same straight shape, wider at its foot; corners, ends and gates are closed.
- **3D maps: the square of Aegis** (`0x09`): the great statue is one closed body in every state, and the man in yellow walks over it; Aegis is whole, and the planks reach from bank to bank.
- **3D maps: the well** (`0x6C`) is a closed ring of stones with a dark shaft under its winch; **Ivor's gate** (`0x76`) has a whole wall behind the trees and a clear passage.
- **3D maps: the gorge at the waterfall** (`0x6B`) has level ground, upright rock and a chasm behind the fall. **The Oglin tunnel** (`0x4B`) has whole walls and a river below the floor, and enemies outside the torch's light are not seen.
- **3D maps: water with depth.** The pyramid's lake (`0x06`) and the river at the camp (`0x2F`) lie well below upright banks, full or dry; the ravine (`0x05`) has its plateau. **Aquagoth** (`0x6D`) is a closed, round body.
- **3D maps: Nobilia's crowd stands up.** The 39 people painted into the market's ground are whole figures with shadows (`0x08`). The arena is in 3D from the first picture of its scene, with the stands behind it (`0x1D`).
- **3D maps: the arena's cells** (`0x1E`): the southern bench runs along the wall, all torches hang at one height, and the hidden chamber has its bench.
- **3D maps: the columns with rams' heads** (`0x1C`) are round with square feet and tops; **the inn** (`0x0C`) has real beds, vases and a counter with a whole plate.
- **3D maps: the palace, the gate court and the pyramid.** The iron spikes on the palace's wall and in the pyramid's mazes are round and pointed, with a rod from one to the next (`0x0B` `0x55` `0x56` `0x57` `0x5F`). The palace has no slit beside it and no
  hole in the paving any more, its fountains are closed bowls, and its pools lie still. The side walls of both courts stand upright. A stone beast covers whoever stands behind it altogether (`0x4C`). Outside the pyramid every flight of stairs is one clean cut, and the
  cracks go into the stone (`0x06`).
- **3D maps: Nobilia’s walls and the palace.** The slanting supports of the town’s walls are slim slabs of stone, the same in all ten rooms (`0x08` `0x0A` `0x0B` `0x1B` `0x3A` `0x4C` `0x4E` `0x62` `0x7B` `0x7C`). The palace’s upper storey stands flush on the lower one (`0x0B`).
- **3D maps: the hall of the statues** (`0x58`): slanting walls join the upright ones, as the game draws them, and the southern wall is whole.
- **3D maps: Gomi's tower** (`0x37`) is three straight towers with a storey on every deck, upright ladders and slanting bridges between them, before a plain blue sky.
- **3D maps: the five small caves** (`0x35`) stand each by itself; no black wall joins them any more.
- **3D maps: the lava caves behind the volcano** (`0x3C`): the southern walls begin where the way ends and no longer swallow the Boy, and a fine crack marks both ends of the hidden way.
- **3D maps: the second act's coast.** The camp's river lies below its banks and has a bed when it is dry, carts and graves are bodies (`0x2F`); the bay lies below its shore (`0x04`); the way over the ravine is a level causeway (`0x4F`);
  the cliff beside the ship is as high as it is drawn, and its crates and barrels are whole (`0x68`). The river with the broken bridge lies deep between upright banks (`0x07`), the autumn undergrowth has real trees and a ravine
  with two sides (`0x05`), and the court with the colonnade has bodies for walls, awnings and basins (`0x1C`).
- **3D maps: rock faces in daylight** show their stone instead of black, and no black dots lie at the feet of small flowers (`0x65` most of all). With *Depth: 2D* the hut in the swamp `0x01` stands above its water again.
- **3D maps: nobody is cut off at the picture's edge.** Boats, people and enemies are whole there without the mod *Whole sprites* (`0x1B`: the ferry).
- **3D maps: one shadow for whoever flies or leaps**, where the game draws it, instead of a second one beside him.
- **3D maps: a desert without odd shadows.** The dark bars west of the temples and the brown fields painted round them are gone (`0x1B`); sand in six more rooms has only the shadows the light throws.
- **3D maps and Whole sprites: whoever is gone is gone.** An enemy who has burst leaves no ring of smoke behind (`0x5C`), and the Dog no longer waits in the mansion’s glass roof at the end of the first scene (`0x03`). The doves stay on the gate’s column (`0x02`).
- **3D maps: inside the village’s huts** the wall goes round in one piece of hide, with black outside instead of posts and gaps (`0x51`).
- **3D maps: two halls of the temple ruins.** The great columns are round and hide nobody whom 2D shows (`0x2C`); in the maze every hall has upright walls on all sides, its columns, gates and parapets are whole (`0x2D`).
- **3D maps: the caves along the underground river** have walls of one height, without spikes, ledges and lit wedges in the black (`0x4B`).
- **Whole sprites and 3D maps: bodies made of several parts are whole**, also beyond the old 4:3 picture: the swamp's boss and the skulls in the tar. In the 3D maps his tiles stay in order, and what he spits and the lantern enemies glow and light the
  ground (`0x01` `0x65` `0x66`).
- **3D maps: the great insect's lair** (`0x18`): the boss no longer tears along a line when it moves, the insect's eyes and mouth look out at the day, its teeth lean towards each other, and the cocoon is one body.
- **3D maps: the volcano's caves and two temple halls.** The hidden way lies on one level with its cave, gourd niche and tunnel mouths are whole (`0x3B` `0x3C`), great columns are round and the ways out stand open (`0x23` `0x29`).
- **3D maps: the swamp's water lilies stand up**, and each tree stump stands in the middle of the platform built round it. The water below bridges and platforms is whole, also with things hidden (`0x65`).
- **3D maps: the giant insect outside and inside.** Its legs are closed bodies one walks through (`0x67`); the two backbones are round slides, nuts and claws on the deck are whole, and the snakes of bones swing over the deck instead of below it (`0x16`).
- **3D maps: the town's gate in the desert** (`0x1B`) has slim supports, one stone deep.
- **3D maps: the palace is one house** (`0x0B`) with an upper storey, not one front behind another.
- **3D maps: the volcano's summit** (`0x52`) stands where 2D shows it, with sky beside it, and the whirls in the desert (`0x59`) are whole funnels.
- **3D maps: the village** (`0x25`): one sees the way in from the west again, and the banks behind the huts are whole. The plates in the floor of the rock temple (`0x69`) no longer bend what lies behind them.
- **3D maps: the village and the pipe creature’s cave.** The bank behind the village’s hut is whole (`0x25`); the cave’s side walls are columns like the northern wall’s, with black outside (`0x3F`).
- **3D maps: side walls that are walls.** In the volcano's caves, in two courts of the castle and in the inn's store the walls in the east, west and south stand upright, are as high as the one in the north and have its rock or bricks instead of streaks, and their
  corners are closed (`0x3E` `0x3B` `0x3C` `0x3F` `0x1E` `0x3A` `0x08` `0x0C`). So are the caves with the stone face, with the pyramids and with the cabins (`0x2E` `0x64` `0x30`), and the inside of the hut is as high in the south as in the north, its walls end in the dark, and straw lies below the hide (`0x34`).
- **3D maps: a tree's crown no longer cuts people in two.** Whom the game shows before the leaves is whole (`0x06` most of all), and no black patches lie on the ground below leaves (`0x26` `0x27` `0x6C` `0x33`).
- **3D maps: the swamp's banks and posts.** A bridge's posts reach up to its planks, rails end where the land begins, banks are even, and in a wide picture the grass goes on past the room's side (`0x65` `0x66` `0x01`). Tar mirrors faintly, and only what stands at its edge (`0x67`). Reeds are as bright as in 2D and no longer stand in a dark disc (`0x40` too).
- **3D maps: more of the north near a room's southern border.** Out of doors the picture stood up to 43 lines higher there than in 2D, and whoever one spoke to lost his head at the upper edge (`0x1C`). It is a third less now. In the halls over the chasm the picture no longer drops a storey at one step (`0x24`),
  the court's columns are round, and sand shows between the teeth of the rock by the river (`0x07`).
- **3D maps: the volcano's caves** end in the south where 2D ends them, the ravine lies between two upright walls, and the cones are bodies (`0x3B` `0x3C` `0x3E`). One walks along the burning channel of `0x3C` between high rock and under the hall, and in the narrow ways nobody is hidden.
- **3D maps: *Widgets* and *Decoration* hide what they say.** Chests, gourds, beds, benches, tables with their chairs, candlesticks and piles of crates are widgets in every room, also in a corner nobody gets to; carpets and straw are decoration.
- **3D maps: the temple’s front** (`0x2B`): statues on real blocks, carved plinths and great columns with sides, thick trees at the borders, rock as a wall.
- **3D maps: what stands beside you no longer covers you.** On the steps before the palace (`0x0B`), on the temple's steps (`0x2B`) and beside other tall buildings one is drawn whole, as in 2D, up to the last step before the wall. With *Depth: 2D* a hut over water keeps its walls (`0x01`).
- **3D maps: the palace** (`0x0B`): the court behind its front is paved, and with widgets or decoration hidden the fountains, their jets and the lily pads are gone altogether.
- **3D maps: launch rings are rings**, level, closed and hollow, with an upright fire (`0x04` `0x2A` `0x2F` `0x36` `0x39` `0x3A` `0x5A`). The autumn camp's awnings, statue and wood are whole (`0x2F`).
- **3D maps: what one sees through in 2D one sees through in 3D**: the blue stones over the ravine (`0x05`).
- **3D maps: the pyramid's mazes have walls** instead of ramps from north to south, with torches that hang on them and light the way (`0x55` `0x56` `0x57`); in the hall of the statues each statue sits in one piece on its socket, before walls in two tiers (`0x58`). The caves with the stone face, with the pyramids and with the cabins end in the south where 2D ends them (`0x2E` `0x64` `0x30`).
- **3D maps: what is hidden throws no shadow and gives no light** (*Widgets* and *Decoration*, keys 3 and 4): bars, awnings, torches.
- **3D maps: the temple's halls have walls.** Closed corners, whole pillars and statues, a chasm with one wall, torches that hang on theirs, gates that sink into the floor (`0x23` `0x24` `0x29`); side walls, an open door and a fallen boulder in the hall of the great columns (`0x2C`).
- **3D maps: rock has upright sides** in its own paint where dark slats leaned, and no squares lie in the sand (`0x59` `0x5B` `0x67`). The giant insect's horns stand.
- **3D maps: clouds of spells and bursts hang in one piece**; one half of them lay on the ground.
- **3D maps: the river's caves, the five small caves and the well have walls all round** (`0x4B` `0x35` `0x6D`): upright, in the paint of the northern wall, and nobody is hidden behind the southern one.
- **3D maps: the autumn coast, second look.** Columns no longer cover who walks behind them (`0x1C`), tree crowns are nearly as wide as drawn and no box of leaves stands at the border (`0x05` `0x1C`), the western bank has one closed edge and a hidden bridge leaves plain
  water (`0x07`), the pit beside the pyramid has a clean side (`0x06`), and the broken pillar's stump in the arena no longer burns as a block (`0x1D`).
- **3D maps: the hall of skulls** (`0x28`): the brick floor breaks away over a real pit, stairs rise from hall to hall, altar, pillars and columns are whole, and walls stand all round.
- **3D maps: the hall with the great columns** (`0x2A`): round columns, towers in deep pits, walls all round and statues on their sockets.
- **3D maps: the clearing before the sewers** (`0x13`): upright rocks, a scaffold with leaning beams, and one walks in below the trees.
- **3D maps: rocks a script takes away** leave level ground instead of blocks of sand (`0x06`), and a lawn that climbs has no dark patch any more (`0x65`).
- **3D maps: the crossing between cliffs** (`0x40`): the rocks on both shores of the lake stand upright, peak behind peak.
- **3D maps: nobody has gaps behind somebody else.** Below the beam of the lift (`0x07`) the Boy had no hair and the Dog no head.
- **3D maps: a torch in the oglin tunnel** (`0x4B`). The Boy carries a flickering, warm light that shows about as much of the floor as the bright circle of the 2D picture; before, a lamp lit nearly all of it. Numbers, loot and enemies stay readable in the dark.
- **3D maps: rock, planks and statues in the shade show their paint** instead of near black (`0x07` `0x65` `0x68` most of all), and black doorways and wall tops stay black beside a torch (`0x29`).
- **3D maps: the status bar no longer covers you at a southern wall** (`0x2C` `0x24` `0x3B` and others).
- **3D maps: water in caves.** The river shines blue in the lamp's light (`0x4B`), and daylight lies on the well's pool as a soft round without dark squares (`0x6D`).
- **3D maps: nobody is lost in the shade.** Beside a cliff people keep most of their light, as in 2D (`0x59` `0x5B` `0x68`).
- **3D maps: trees throw round, soft shadows** instead of dark slabs, and the ground below their crowns has no grey squares (`0x2F` `0x4F` `0x04` and others). Near the southern border of a cave or a hall one sees as much of the northern wall as in 2D (`0x64` `0x46` `0x42`).
- **3D maps: hidden things leave the right ground behind.** No triangles of path where a weed stood, no grey squares where mushrooms stood among leaves (`0x05` `0x07` and others).
- **3D maps: the title, the river and the waterfall have depth.** The last four pictures that were shown flat (`0x50` `0x53` `0x61` `0x6A`) are in 3D: pipes and towers on the title, a cliff with trees before the river, rocks and an arch over the fall.
- **3D maps: bridges and tunnels, and rooms that change.** Whoever walks below a bridge or a rock keeps his own floor and no longer leaps onto the roof for a step; a dot of him shows only where something really stands before him.
  When a wall breaks, a gate opens or a rock sinks, the ground takes the wall's place at once instead of leaving a hump, and a room looks the same for whoever comes back to it: a paved court no longer stands in folds,
  halls behind opened gates no longer sink. New in *3D debugging*: the key right of 0 shows the canopy (tree crowns, leaves, awnings, arches) in
  turquoise with the ground, the tiles and the collision beneath, or hides it. The keys for decoration (3) and widgets (4) go by what each drawing is: the foot of a wall and stairs stay, carpets, flowers, gourds and huts go and leave plain ground.
- **3D maps: the jungle has depth.** A thicket is a cushion of leaves now, on the bank of roots that is drawn at its foot, and as high as it is broad. Great ferns, fans of leaves, broad-leaved bushes and the weeds one can cut stand out of it like the flowers do,
  and the stripes below the flowers are gone (`0x38` and every room with the same plants).
- **New mod, *Whole sprites*: no more half characters.** The game cuts everybody off at the edge of its old 4:3 picture; where the picture goes on, in *Widescreen* and in *3D maps*, the rest of them is drawn now, and everybody outside it too. Whom the game has put to sleep because he is far away
  is shown in greyscale (or in colour, or not at all). Off by default, changes only the picture.
- **3D maps: nobody is shown in pieces.** Whoever stood behind a wall of the 2D picture that stands elsewhere in 3D was a neck and a paw. Now he is there whole, or something in the room really covers him.
- **Room tour: type the room's number.** With the new option on, `^` asks for a room: its two hex digits take you there, ticked or not.
- **3D maps: the throne room.** The floor mirrors what stands in the hall, up to the top of the arches; the red curtain hangs in the foreground and goes on in black on both sides; banners hang inside, balconies have railings with depth, and the town goes on behind
  every arch (`0x4D`).
- **3D maps: the swamp's grass and bridges.** Sedge grows in rows of blades round every islet instead of a dark cushion. Bridges join the land at both ends, their planks throw striped shadows that move with the sun, and one sees through their
  posts. The water below a bridge shows it from below, then whoever stands on it, in one piece. Stumps have round roots and a hollow top, and the flat second gourd is gone (`0x65` `0x66` `0x01`).
- **3D maps: rocks are rocks.** In the canyon, at the jungle's edge and in the mire every rock is a closed body now: a flat top, walls of 90 degrees, a back, no gaps, and pillars that stand alone. Behind a rock the way ends where one sees the rock begin (`0x59` `0x5B` `0x67`).
  Dry weeds stand up instead of lying on the ground.
- **3D maps: no more blocky shadows with *Depth: None*.** The light knew only the tops of rocks and houses there, not their rims and walls, and threw stepped shadows round them (`0x59` and every room with modelled bodies).
- **3D maps: hidden decoration leaves the path whole.** On raised paths a hidden pebble left a black square (`0x65`).
- **3D maps: the desert's false shadows are gone.** A tuft of dry grass beside another one threw a shadow far away from itself (`0x1B`, `0x05`).
- **3D maps: flowers underfoot, leaves overhead.** The tiny flowers in the moss of the jungle, the swamp and the dark wood stand over the grass, stir in the wind and give way to whoever walks through them; trodden on, they lie flat for ten seconds or so, and a trail stays behind.
  The roof of leaves hangs lower, so a clearing stays open where 2D shows it (`0x41`, `0x38`, `0x5B`).
- **3D maps: no shadow without a thing in the desert.** The temples in the north threw theirs onto open sand while the desert still went round, and clouds that nobody saw went over it (`0x1B`).
- **3D maps: the room's left and right edge in *Widescreen*.** The picture goes over into black upright and softly, where 2D has its black bars. Before, the jungle's leaves ended in a slanted black wedge, and rock and leaves stood there several times over.
- **3D maps: whoever slides through the green pipes sits in the water,** and the end of a whole pipe hides him exactly where it stands: before, he slid out over its shell (`0x3D` `0x3E` `0x3F`).
- **3D maps: the village and the stepped temple.** The rock ledge between the huts is a wall (`0x25`), and the path in the south of the temple winds round its bank without a tear (`0x69`).
- **3D maps: a wood goes on past the map's edge in *Widescreen*.** Its crowns ended in an upright cut, with bare ground and scraps of leaves beside it (`0x04` `0x2F` `0x05` `0x76`).
- **3D maps: below a wood it is dark.** Behind the crowns a carpet of leaves with straight edges lay on the ground (`0x04`); now the ground goes on there in the shade.
- **3D maps: gourds below leaves are round.** Where leaves hang over a gourd it was cut off in a straight line, with a dark square beside it (`0x26` `0x38` `0x41`).
- **3D maps: flowers beside a hut stay when widgets are hidden** (`0x33`), and the throne room's floor grows bright from the arches inwards instead of at a hard line (`0x4D`).
- **3D maps: the way out in the south, and the slides.** Whoever walks out of a room at its lower edge stays in the picture, feet and all. The southern roofs of the market and of the city stand as far into the picture as in 2D (`0x0A` `0x08`). On the two backbones one glides down in the bone field, the Boy slides on bone again instead of hanging in black (`0x16`).
- **3D maps: pits and cliffs.** The pits of the bone yard have upright walls and one depth (`0x27`); in the jungle below it the rock stands, with a second step and two caves (`0x41`).
- **3D maps: the oasis and the great skull.** The oasis of the desert has a pool one looks into, a stone box with water below its rim, and a palm whose leaves hang before its trunk; it is there again after every turn round the desert (`0x1B`).
  The mammoth's skull in the bone yard is a head with a flat top, hollow eyes and round tusks instead of a card, and no bone hangs in the air there any more (`0x27`).
- **3D maps: no black strips at the desert's western edge.** In a wide picture near the temples in the north every other row of sand was missing there (`0x1B`).
- **3D maps: the swamp and the mire have depth.** Grass paths stand on banks above the water and climb to the bridges, stumps are hollow, and the scaly humps rise out of the swamp as closed round backs (`0x65` `0x66` `0x01`). In the mire and in the canyon rock faces, their hollows and rims stand,
  thorn thickets are in one piece, and one stands on the giant insect’s legs instead of in them (`0x67` `0x59` `0x5B`).
- **3D maps: the arena's fire has depth.** The trench round the ring goes down between brick walls; one fence stands close to the ring and one far at the back, and between them, in the middle of the trench, the flames go round every corner without an edge. The fire is the brightest light of the room
  and shines wherever it burns: fence, pillars, Boy and Dog throw shadows from it, and the ring is no longer washed in red. Of the audience only the heads stand up, on all sides, and the covered booths among them are small pavilions with a roof, posts and people inside (`0x1D`).
- **3D maps: the first scene and the bone galleries.** Tall windows and the cinema's sign are as bright as in 2D, and the houses at both ends of the street are whole (`0x31` `0x32` `0x02` `0x03`). In `0x17` all teeth of the bridges lie flat, the ways out at the
  sides run over legs of the giant insect, the bridges' own legs have depth, and a tall gate leads to its lair. In `0x16` the bone deck reaches to the ragged rims of the holes: the camera no longer dives after whoever steps on them.
- **3D maps: the market and the great insect.** In `0x0A` every stall has counters on its open sides and straight posts up to its awning, cages are boxes one looks into, the houses in the south are whole houses with a sloping roof, and the doors are whole again.
  In `0x1E` the holding room has a bench of brick blocks along its walls, side walls of brick, a southern wall as high as the others, and whoever walks in the hidden passage is hidden by the wall's straight edge.
- **3D maps: torches light their surroundings.** Where many hang in one room each reaches less far, so there is light round them, dusk between them, and people, statues and jars throw shadows one can see (`0x1E`, the throne room `0x4D`).
  Nobody is cut off any more by a piece of the flat picture that stands elsewhere in 3D: only what really stands before him hides him.
  In `0x18` the great insect is a body that stands before its wall, with every leg a leg of its own. In `0x5A` the rock in the west and the launch ring stand, and in the canyon `0x59` no splinters of rock lie on the sand any more; its rocks go on standing in the jungle's half `0x5B`.
- **3D maps: the volcano.** Its caves have walls on all sides, black above and outside (`0x3B` `0x3C` `0x3E` `0x3F`). In `0x3F` the floor of pipes shows that it is made of pipes, and bursts lie on the pipe creature instead of tearing its head
  open. Whoever walks in a tunnel below makes no ripples on the water above him, and the mirror image before a whole pipe stays in one piece (`0x3D`).
- **3D maps: the throne room.** The polished floor of `0x4D` really mirrors pillars, torches, throne and people instead of showing painted arches; the banners hang inside, the town goes on behind every arch, and the red cloth at both sides hangs in the foreground.
  Its mirror image is as sharp as the hall itself, columns end where the arches end, and the day falls through the arches onto the floor.
- **3D maps: what you hide leaves plain ground.** With widgets (key 4) or decoration (key 3) hidden, a hut goes as a whole, with its dark doorway, its door stones and its shadow, and earth, water or lava goes on below it. The same for bones, bushes,
  lilies, mud cones, machines and the market's stalls with their awnings; terraces, the bottoms of pits and the black round a cave stay.
  A thicket or a cliff goes on behind a hidden hut.
- **3D maps: cliffs stand.** Outdoors a rock face rises as high as it is drawn instead of ending at 96 pixels with the rest lying on top like a carpet: seen best at the autumn camp by the river (`0x2F`). A cliff in the shade of a tree stays when
  decoration is hidden. Rock that fades to black is a ravine now and no wall: both sides of it lie on one level (`0x4F`, `0x05`).
- **3D maps: mansion (`0x02`/`0x03`), huts (`0x34`/`0x51`), and village (`0x25`).** Shared mesh for old and new mansion fronts (walkable porches on both, extended fence walls with solid border buttresses and no border gap, vertical side walls, 3D balcony railing in front of the player, overhead canopy trees instead of floor cards, orb glow without smoke). In `0x34` and `0x51`: removed the square fire-bowl shadow, broadened window-glow lighting and room brightness, enabled soft stump-table and character shadows inside the window glow, matched `0x34`'s southern cutaway wall strictly outside walkable collision with real indoor depth occlusion, and restored full-height southern walls across all nine huts of `0x51` (`boxes` `1448 -> 108` px too low, `review` `89 -> 87`, `flat` `0.08 %`). In Fire Eyes' Village (`0x25`): fixed the four-tier layout (`0` / `32` / `48` / `80`), added horizontal ramp H1 behind `palm-1`, removed contaminated dirt-bank swatch and radial domes, fixed twisted cliff quads and plateau fallback holes, smoothed vertical ramp V1 (`0` V1 passage steps), prevented lifted canopy from being copied onto the ground sheet (`meant` bit `64`), and fixed the `272,272` tear (`0` tears, `1858` jumps vs `2834`, `review` `156 -> 125`).

- **Download, choose your ROM, play.** The new small pack is about 4 MB and builds nothing: no build tools, no 5 GB, no 20 minutes. It runs
  the game's code from your ROM, about four fifths of it as our own C and the rest in an interpreter. In the recorded runs
  compared so far it plays exactly as the native build does.
- The pack that builds the native game on your machine is now called `selfbuild`. It is the faster of the two.
- **3D maps: lab/Podunk lighting, flat floor hatches, chute occlusion, and south walls.** Disabled `stand_in` glow outdoors (so Podunk's cat and baby buggy lady no longer emit light while `0x64`'s teleporter still glows); added shining rects for `0x46`'s Evermore machine core and Tesla coils plus indoor cyan-blue `LooseLights` detection for crackling electric arcs; flattened red floor hatches and their BG1 enemy-mask objects in `0x46` and `0x00`; stopped un-hiding 2D-occluded sprites when the covering surface is flat at or below the actor's floor (so the Boy hides sliding down `0x46`'s chute and Guardbots emerge cleanly from floor hatches); removed vertical drift in `Follow()` and filled raised non-black `Empty2` south-wall edges in `M3dHallBehind()` so full-height south walls stay steady without a black strip behind the HUD.
- **3D maps: balanced lamps, occluded decks and cliffs, brighter dark cave, wider frustum.** The Dog's lamp is softened from neon cyan to cool silver-white and carried lamps dim in daylight so stone, awnings and water no longer blow out; lamps on bridges and cliff plateaus no longer shine through onto streets or tar below; the dark cave's lamp reaches further with cleaner `LIGHT=off` debugging; and perspective frustum margins close interior diagonal void holes in tall rooms (`0x48`).
- **3D maps: closed pipe-flange margin tears (`0x3E`).** `Strip()` in `src/soe_maps3d_gutter.c` now sets each outer vertex's depth `z` from its own height `y` instead of `p->b->h`, keeping `row = z - y` aligned with the ground mesh and closing the `y=192` T-junction tears in `0x3E` (3 -> 0 tears, `flat` 0.02 %).
- **3D maps: 127-room walkthrough audit & hall conversions.** Completed a map-by-map walkthrough of all 127 rooms (16 fixed+verified, 11 clean, 4 flat-ok). Added `kRoughHall` box walls for `0x0C` (warehouse, jumps `1166 -> 5`), `0x2C` (pyramid column hall, low south `216 -> 0 px`, jumps `321 -> 7`), `0x78` (gothic hall, `772 -> 316 px`, jumps `1243 -> 17`), `0x58` (eagle temple, `228 -> 0 px`, jumps `810 -> 3`), and `0x23` (pyramid maze, `288 -> 96 px`, jumps `64 -> 2`, hidden `35% -> 21%`), alongside doorway/wall/ramp fixes in `0x71`, `0x7B`, `0x22`, `0x2F`, `0x48`, and `0x16`. Whole-game net jumps dropped `241,258 -> 230,115` and under-something passages `552 -> 505`.
- **3D maps now cover the whole world, with ray-traced light.** Torches, lava, shots and spells shine and throw shadows. Shapes are
  guessed from where one can walk, so some are wrong. The light also works on the flat
  2D picture (Depth: None). New options: Light and Rooms. New feature
  *3D debugging*: the number keys show the room's skeleton with the height and angle of its walls (1), its collision in 3D (2), mark or hide decoration (3) and widgets (4), show the mesh (5), and switch depth, lamps, light, weather and the sun (6 to 0). Off by default, only the picture changes.
- **3D maps, the flights: the world below is a landscape now.** The glider and the red ship fly over mountains, cliffs, woods of single trees, dunes, rivers that flow and a sea with
  breakers, past the volcano, the arena, Nobilia's market, both castles and the giant bug, and over the fires where one can land; their smoke shows the way from afar. What is big
  throws its shadow. Weather and hours are those of the rooms, with whirls of sand in the desert and mist over the swamp; rain, snow and clouds go by as fast as one flies.
  The machines are the game's sprites without their squares, on a body that leans into curves. The camera climbs over what is in its way; steering and landing places are the game's.
  Also in widescreen. Option *Flights over a landscape*.
  **It looks like the game now:** ground, walls, roofs and trees are the rooms' own pictures, read from your ROM. The pyramid, the ship of Crustacia with the homes in its cliff, Nobilia's stone dog, the
  great bug, Gomi's towers and the tower the rocket starts from are built after their rooms. Trees no longer pop up in the distance, cliffs are closed, the river that has
  dried up can be seen, and the picture leans into a curve the same way as in the game.
  **Trees, stones and columns have a body now** and no longer turn with you: act 1 has its roof of leaves on trunks, with palms between them. New after their rooms: the volcano's pointed crown, the waterfall out of
  act 1, the swamp under its duckweed, Nobilia's market and palace with pools and fountains, the round launching tower, the sandy coast of Crustacia. The rock on a mountain stays the same however near one flies,
  walls and water no longer blink, torches burn, and the view from above no longer jumps out to sea north of the arena.
- New mod *Flights* (off by default): M starts the next of the game's eleven flights, Shift+M the one before, from anywhere and also in the middle of one.
- 3D maps, rooms: in the market carts, tubs, cages and traders are whole things now, and nobody's hair or a stone hangs over a head. The arena's pillars are round and complete, and behind them burns a real fire: rows of flames that light
  the whole ring. The holding room has proper brick walls with its hidden way inside them. In the fountain court the snake statues have a body and hide whoever stands behind them, the walls reach down into the water, and steps lead to it.
- 3D maps, pipes: the green and rusty half pipes are round troughs as thin as sheet metal in every room, with their riveted rims, and nowhere is there a gap: they join each other, run into closed pipes,
  pour into deep basins, or go on into the rock. Whoever walks in one stands in its bed. Closed pipes are hollow: one sees into them, and whoever wades out. Where two cross, the closed one runs straight on,
  as in the game's picture, and two that lie side by side are two round tubes.
- 3D maps, the desert south of Nobilia: it keeps its depth however far one walks, without a black border or a jump where the game starts it over. Stones, skulls and rocks lie on the sand as bodies instead of hanging in the air,
  there and in seven other places, and the dunes rise.
- 3D maps, great buildings: the pyramid has the shape of a pyramid, with stairs cut into its slopes, porches, barred gates and cracks. The palace is upright on every side. In the throne room the throne is a body, and behind the arches
  lie balconies with the town below them in daylight. The walls of the pyramids north of the desert are whole.
- 3D maps, cutscenes: the camera no longer zooms in and out over every roof and wall. It climbs where the game's own picture climbs, and glides where the Boy goes up stairs.
  **In every other cutscene, too:** when the game's camera leaves for another place, ours knows where it goes and glides there; it no longer starts late, hurries at the end or looks past a deck at the ground below.
  People no longer vanish or turn to shadows in cave mouths, doorways and holes in walls, nobody leaps onto the house he comes out of, whoever falls down a shaft falls, and rooms keep their shape while a scene plays.
  Both openings are measured frame by frame: the one that plays by itself, and a new game up to the laboratory. In the laboratory the platform floats and its stairs are even; doors that open no longer push their frame forward;
  a white flash is white. Indoors, more rooms have a southern wall as high as the northern one.
- 3D maps, the rooms: crates, barrels and jars stand before a straight wall instead of pulling it into spikes; the village huts have upright walls; a great flight of stairs that was only painted
  now climbs; the lake in the cave has a level shore; gourds, pots and trees no longer carry a square of ground behind them, and painted shade no longer lies about as grey plates.
  Hedges, rocks and bridges in fourteen more places throw a shadow in the sun.
  In castles, caves and the station the floor goes on behind pillars and great columns instead of ending in a black hole, walls no longer break off above side doors, and laser gates are light, not slabs.
  Two rocky places got their true shape: a ledge above a beach is whole, and the path beside a gutter of slime runs along a cliff that falls into the dark, not beside a wall.
- 3D maps, light: hearths, fire pits and lit windows shine now. Light falls down over a ledge but not up. The Boy and the Dog throw
  no shadow in their own glow, and the outline of a spell glows itself. In the places described so far, bushes, stones and furniture
  have their own height, so a bush no longer blocks light like a tree. Drawing takes less time.
- 3D maps, volcano, canyon and swamp: tunnels one walks through, ramps and steep walls in the lava caves, straight pipes that dip where two
  cross, small lava pits that light the cave. On the bug's plain thickets, weeds and bones stand whole on the mud. The canyon and the bug's plain have plateaus
  whose cliffs stand upright, with the rims, notches and stairs they were drawn with, and the sand runs out into the mud. The beach below the ravine lies
  under a real cliff now, and the ravine drops from the edge one stands on. In the
  swamp the wooden walkways stand on their trees and one passes beneath them. The raptors' bushes are round, great ferns bow out of their beds, and among the bones the crystals stand tall over pits with upright walls. Shadows have soft edges instead of squares,
  and lamps shine beneath trees and walkways.
- 3D maps, windows: the light has the shape of its window. Bars and twigs throw streaks into the dust and a pattern onto the floor, and stained glass
  casts its colours on floor and tables. The light the game had painted below its windows gives way to it and says how steep it falls.
  The castles' windows are slits in thick walls now: a slim shaft of light, and slanting sides and a sill that catch it.
- 3D maps, the Tinker's workshop: pipes, globes, flying machines and the telescope hang and stand free of the walls and throw shadows. Pipes, posts and tree stumps elsewhere throw soft ones too.
- 3D maps, room audit fixes (`0x5E`, `0x64`, `0x3B`, `0x3F`, `0x02`, `0x03`, `0x58`, `0x14`, `0x23`, `0x2A`, `0x5D`, `0x05`, `0x0F`): closed the southern border tear in the castle cellar (`0x5E`, `y=828` → `832`), replaced streaked black cave side walls in the pyramid cave (`0x64`) with matching rock masonry, welded sloped rock-wall corners by 4-neighbor adjacency in `M3dCornerOf` (`CornerOf`) to close the last 162 net tears in the volcano (`0x3B`, `0x3F`), guarded `ViewLevel()` so tall visible walls never clip behind the camera plane (`0x02`, `0x03`), fixed hanging sprites with chains above their anchor in `Hang()` and preserved intact BG2 ground behind lifted `layers: "1"` panels in `Paint()` (`0x58`), verified `0x14` at `flat` 0.67%, lifted the remaining 18 dungeon walls in `0x23` (`behind: true` void fill, jumps 1347 → 62, tall 124 → 0), folded hidden lower shafts on stacked columns (`ColumnLimit`/`ColumnFold` in `src/soe_maps3d_props.c`, `0x2A`), modelled both 8 px courtyard planters with centered trees and stray tile `4d42` removed (`0x5D`), kept `Carry()` off explicit `kRoughFace` ramps while aligning and extending the northern cliff of `0x05` (jumps 2681 → 1366, tall 103 → 56), and skipped out-of-bounds/void/black-node carrier lamps in `CarrierBlocked()` while adding `w->crown` to `s_light[i].roof` (`0x0F`, `0x78`, `0x19`).
- 3D maps, Wave 2 fixes (`0x7E`, `0x39`, `0x42`, `0x74`, `0x2B`, `0x7C`, `0x78`, `0x59`): removed the artificial −22% darkening and excessive vertical AO on indoor south-facing walls/machines in `Form()` (`src/soe_maps3d_light.c`, lifting `0x7E`'s acid machines and indoor halls while preserving relief), closed the sky shaft and modelled the clock tower's W/E/back/crown faces and stepped western walls in `0x39` (jumps 1917 → 1240, worst 96 → 56 px), skipped transparent BG2 void (`0xa800`) in `M3dHallBehind()` (`src/soe_maps3d_hall.c`, eliminating 1,096 pitch-black floor hole pixels behind `0x42`'s heaters), restored `0x74`'s three giant curved fluted south pillars, arced skull-pipe jets (`clean under: true`), and upper stair rail notch (`74/shape.json`, `partly: true`), fixed `0x2B`'s NW autumn wood (`kRoughTree`) and `pillar-slab-32-277` black plank (`ground-west` widened to `x=0`, jumps 1487 → 888, tall 91 → 22), fixed `M3dFacesTall()` returning `0` plus `0x7C`'s north castle wall, NE corner hole, battered east town wall, and 9 floating southern roof tips (jumps 20357 → 14169, tall 1117 → 567, worst 200 → 119 px), fixed `0x78`'s 4 leaning curtains (`kRoughCard v=1`), E/W gallery borders (`0..496`), and 6 south-void flame wedges (jumps 3449 → 1241, tall 148 → 97, worst 171 → 97 px), and grounded both 24 px `alone` pillars in `0x59` (`HIGH 96 → PATH+24 72`, eliminating the backward overhang above their shadow; Bug 153 verified as `y=2` PPU clip + `row >= feet`), tightened `M3dRavine()` (`src/soe_maps3d_terrace.c`) to stop 1 pure-black node north of the scalloped rim while removing `0x4F`'s obsolete `kRoughBlock` strips (eliminating the razor-straight black bar and pale grey shelf across the ravine), replaced `0x25`'s 6 `kRoughPost` palms with detached glued BG1 `faces` (`takes: true`, `casts: 'bars'`) for intact BG2 behind them and ray-traced frond shadows (`worst 69 → 53 px`, `flat 0.17%`), and covered `0x06`'s northern woods (`0,0,1280,192`, `1 << 7`) while splitting the east `kRoughTree` around the pit mouth (eliminating northern blue water streaks, sand ribbon, and red wedge; jumps 2746 → 2162, tall 212 → 132).
- 3D maps, inside Bugmuck: the bone bridges lie in three storeys. One path runs beneath the others, and long spines cross high above the galleries.
- 3D maps, castles: stairs that run sideways are even flights now, no heaps of planks. The two throne halls have their four levels, and the clock tower
  stands before its sky, with a level bridge that leads to its door. The great staircase of the castle climbs landing over landing.
  The old town has upright walls, buttresses, bridges and pennants on ropes, its market has a stage and three wagons on wheels, the half-timbered houses have straight walls, roofs and dormers, the sewer and the pipe maze are stone blocks with straight gutters and pipes, and pillars, battlements and statues stand whole. Autumn trees and whole woods stand upright on their trunks, and nobody sinks into the well's garden any more. Gourds hide nobody who stands before them, and the river in the dark cave is one sheet of water. Urns, pots, chests and metal bowls are things of their own now: opening one no longer bends the rock beside it. The floor of the temple's halls goes on beneath the heads of the columns, and the sewer's gutters run straight.
  In the houses of Ebon Keep and Ivor Tower tables, desks, beds and suits of armour stand on the floor, and one walks through the arches from room to room.
- 3D maps, 18 more rooms are cut into solid stone or wood instead of draped over it: caves, towers, castle halls, huts and the pipe halls.
  Walls are closed bodies there: no black slits at corners, and a step in a wall goes on with the wall's own paint. Beds, pots and chests no longer pull the wall above them forward.
- 3D maps, living water: the pools before the temple in Nobilia and the bay at Crustacia's fire pit have waves. They bend the bed and the mirror image, and torches, spells and glowing
  characters glitter on them. Whoever stands behind the water or on a bridge is mirrored in it, and only who really stands in water makes
  ripples. Option *Living water*; more places follow.
- 3D maps, Nobilia: the fire pit's court, the square, the market, the inn and the way to the palace with its grounds have real walls now, as high as they are drawn, with
  buttresses, straight gates one looks through, statues on solid podiums, a round fire pit, and calm water below its rim. Whoever stands behind a
  house is behind it, trees are one piece, and some painted shadows give way to real ones. The same for the hall of
  the pyramid, the ramparts of Ivor Tower, the volcano's pipe caves and its top, the swamp hut, the ledge over the river, a dark
  cellar, a forest clearing and a dark machine hall.
  Other rooms still get guessed walls.
- 3D maps, over the dark: the bone bridges inside Bugmuck lie level over a black depth, their arches hang and their teeth stand. The cabins of the Metroplex tunnels stand on their legs high above the ground,
  the junkyard has an even floor under its girders, and below the Chessboard and at the collapsing bridge in the Halls of Collosia walls, pillars and stairs are straight. The wood round the mammoth graveyard rises
  as one gentle bank of leaves. Many other rooms still have torn edges.
- **3D maps have weather now.** Clouds, rain with puddles, thunderstorms and snow come and go, each where it belongs; the sun can stand at morning, noon, evening or night, or a whole day passes in
  twenty minutes. Windows show what is going on outside. Lightning is gentle unless you ask for more.
- 3D maps, snow: it lies thick on the ground and in flecks on palms, hedges, roofs and statues, never on walls. It melts round fires and torches, and everybody who walks through it leaves footprints.
- 3D maps look less flat: stones, bark and thatch have the form they are drawn with, and what turns away from the light is darker. Option *Relief*. Torches smoke a little.
- 3D maps, surroundings: mist, fireflies that light the ground, bubbles and gnats over the swamp, fog in the dark forest, sunbeams through the jungle's leaves, ants, butterflies, bees and beetles, sandstorms, sparks and
  scanning beams in the space station. Open sand keeps footprints until the wind fills them. Each has its own switch under *Weather* and *Environment*.
- 3D maps, water looks like water: irregular waves instead of a pattern, a net of light on the bed, foam that breaks on the shore, darker depths, a bow wave before whoever wades, still water in swamps and caves.
- **3D maps, every room gone through once more.** A frame takes about half as long as before. Nearly all tears in the rooms are closed. Past a room's border only its ground goes on, not the
  whole room mirrored; what is painted black outside a room stays black, without fog or lamplight. The volcano's caves have solid rock, trees keep their crowns, and the wolf no longer
  comes apart in the middle.
- 3D maps, water is calmer: slower and flatter waves, fewer and softer glints, falls that run instead of flicker. Nobody sinks into a bridge.
- 3D maps: where a wall that rises in 3D hides the Boy or the Dog, they shimmer through it.
- 3D maps: fixed a crash that could follow a change of rooms.
- 3D maps, huts: the round huts of the village, the jungle and the swamp are real bodies now, a round wall under a straw roof,
  as large and as shaggy as drawn, and all alike.
- 3D maps, cleaner rooms: floors that end over darkness have a clean edge, pillars and chests there stand straight, small plants and signs stand up,
  and the ground goes on where a black wedge showed at a room's border. Many lights together no longer wash the picture out, and the dark
  around a room stays dark.
- 3D maps, hiding: whoever walks behind a hut, a pillar or a statue is hidden by what stands there in 3D, no longer by the flat picture's outline.
- 3D maps, every room: those guessed walls are as high as drawn now, with steep sides and straight pillars. Pits and shafts go down,
  swamps lie low, streets of houses and skies stand upright, and the dark cave has depth too. Shapes stay rough. Four places
  that are a single picture (a skyline, a waterfall) stay flat.
- 3D maps, act 2: painted people and animals stand up flat like the Boy instead of hanging over the counter. In Nobilia the buttresses are smooth, the statue is made of
  several pieces, tree crowns stand a little before their trunks, and houses have no holes. The halls are cut into brick with upright walls, and hidden passages run inside the wall.
- 3D maps, stone built straight: the pyramid's maze, the outside of the temple and Vigor's arena are made of plain blocks now, closed at the back, with straight
  stairs, solid pillars, and statues on sockets before the wall. The great columns in the halls are round, with their flames before them. Fire burns in a trench round the arena. Urns are round, the tiny pyramids are real ones, and
  the ravine, the dug holes and the chasms in the halls go straight down.
- 3D maps, the castle and its gardens: the castle's walls are equally high all along, with real doorways carved in and round pillars before them. Its windows,
  the stained glass and the green torches light the rooms, with visible rays. The hedges of the mazes are solid blocks, pipes are round, tables and chairs are bodies. In the dark wood the trees are
  round, the undergrowth has volume and signs stand up. The boss in the well rises from the water behind a level grating, under daylight that falls through the well's mouth.
- 3D maps, light: candlesticks stand on the floor and light the wall behind them without a hard edge, and torches at walls and pillars burn as flames instead of glowing discs.
- 3D maps, light: a real lamp lights the dark Oglin tunnel instead of a painted circle, and teleporters glow.
- 3D maps, water: whoever stands in water stands in it up to the knees, and the mirror image begins at the surface.
- 3D maps, living water: a swamp stays murky and green, and its leaves float on the water. Along the shores of Antiqua the whole sea moves
  now, up to its edge, and the rock below the surface shows through. The foam no longer makes endless ripples.
- 3D maps, light: the shadows of clouds drift slowly over the ground outdoors. Option *Cloud shadows*. Sand and water no longer glow by
  themselves in daylight.
- 3D maps, light: the green weapons of the space station glow and light what is near. The flash that says "rested" is no light any more.
- 3D maps, Bugmuck: the great bug is a real giant now, a domed shell with plates and thorns, hollow legs one walks through and knees one
  walks under. The rocks are plateaus, and the tar is a thick black liquid that mirrors what stands in it.
- 3D maps: the pipes in Magmar's cave and Magmar are round and lie above the lava. In Nobilia awnings no longer leave a copy on the floor,
  counters are level all round, and houses have stone sides.
- 3D maps, the volcano: its grey rock is a real plateau with upright walls, lava and its crust lie level, small lava pools are full pits, Magmar sits before
  an upright wall over flat pipes, and the water in the green pipes rushes as fast as it carries you.
- 3D maps: the sides of cliffs that the game never draws are rock now, no longer dark slabs of sand, and rock pillars are round and whole from
  top to bottom. Entering a large room such as Bugmuck no longer stutters for seconds.
- 3D maps, light: lava glows and bubbles by itself and warms the rock around it. Candles light the room from their flame, so shadows beside
  them fall where they should.
- 3D maps, light: daylight falls through a hut's window as a beam with visible rays. A stove lights what is around it, the cinema's sign glows, and
  gourds, pots and stumps throw round shadows. Gourds look as drawn again, and nobody is cut off at the edge of a hut's inside.
- 3D maps: the mansion of the first scene stands in depth, from the gate up to the balcony.
- 3D maps: the street of the first scene has real house fronts now, with awnings, leaning roofs and the cinema. Chests and barrels stand on a
  level floor.
- 3D maps: the pyramid is a stepped pyramid now, with plateaus and stairs. Its inner walls are straight, with sloped sides, and no longer
  have black patches beside the torches. A forest crossing, a mansion's front and Strong Heart's hut have real shapes too.
- 3D maps: the volcano's peaks no longer vanish; clouds and mist drift around them as in the game.
- 3D maps, plants and gourds: gourds stand upright and round in every room. Flowers stand up over green leaves, and beds of leaves are low and soft
  instead of bulging. The torn plants in the village are whole.
- 3D maps, light: shadows in the light of a hut's window are soft, without black blocks and stripes.
- 3D maps, smoke: fire pits and hearths smoke. It rises, curls and drifts, takes the fire's colour and swirls when someone walks through it. Option *Smoke*.
- 3D maps, cliffs: the village lies on its hill, with ramps where steps are painted; the canyon and the jungle's edge have upright cliffs of one height
  instead of hills. Grass you can cut is flat ground with small tufts. Mushrooms and the face in the hole stand up. In the huts nobody is cut off at the dark edge.
- Widescreen, *Whole room alive*: the arena in Nobilia and the volcano's top no longer crash.
- 3D maps, the temple on its hill in the jungle: its steps, the path that winds up to it and the ladder are really that high now. The river with the broken
  bridge has whole rocks, a straight bridge, and a rope that hangs between its posts. Rocks elsewhere lost their dark holes.
- 3D maps: see-through floors and shades (the palace, the arena) look as in the game.
- 3D maps, acts 3 and 4: the castles and the space station have upright walls. Flags, armour and lamps stand apart from them, windows throw rays, the giant pipes are
  round. Lamps, laser gates, heaters and vents give light, and so do displays while they are on. The lifting beams are columns of light with sparks, and the acid glows.
- 3D maps: light through stained glass has the glass's colours. The street of the first scene has solid houses with straight sides, awnings that hang before them, a raised
  pavement and the same cinema as later.
- 3D maps: the ship before the cliff is a whole model, from the keel and the rudder over cabin and railings up to the crow's nest, and stands on its props on the beach. The
  wall before the mansion is out of the leaves, and its gate is a real one: the sun throws the shadow of every bar. The shining marks of the test map no longer smoke.
- 3D maps: when a scene looks up a house, the view climbs with it. Before, the talk on the mansion's balcony was a black picture. Tall house fronts and walls are about
  as bright as drawn, evening and torchlight stay dark.
- 3D maps: more real models. The show's three wagons have roofs, wheels and stairs, and its stage stands on its frames. The city walls have upright buttresses, and one walks
  through their gates. The winged statue sits on its throne, the ruined court has whole walls with battlements and two stone beasts, a balcony with a carved edge runs above
  the arena's columns, and the jets before the temple spring out of the wall into the canal.
- 3D maps: the winged idol hangs on its wall again,
  the boss in the well is in one piece, and fire, shelf and window behind the throne stand straight.
- 3D maps, castles and station: free pillars are solid up to their tops and the carpet goes on behind them, gratings lie on their walls only once. The rocks beside the
  ravine's path no longer fold.
- 3D maps: trees whose crowns grow into each other stay whole, in the garden before the castle for one. The torches, drapes and flags of the great hall hang whole before their pillars.
  Inside the giant insect nothing hangs in the openings any more. In the desert stumps and stones stand clear of their pebbles, and its western edge has no black bars.
- 3D maps: the stepped temple in the jungle is built of whole terraces with upright walls, each as tall as it is drawn. So are the rocks above the sandy river, and the river goes on behind them.
- 3D maps: the mountain round the volcano's top is one piece, no more hovering blocks. The cliffs at the jungle's edge stand upright, and the leaves lie on top of them.
  The walls of the small sleeping room end at its corner.
- 3D maps: the earth banks of the jungle village stand upright, also behind the huts, and its palms stand straight on their trunks.
- 3D maps: woods end in leaves instead of straight cuts, from whichever side one looks. In the volcano the lava's shore has no orange spikes any more, and the pipes round the great machine lie in one piece.
- God mode: press Start in the field to take off in the Windwalker from anywhere. Hold B over a fire pit to land.
- Not measured yet: the small pack's speed on slow machines, above all with widescreen and 3D maps.
- **New mod, *Room tour*:** look at all 127 rooms, or only those you tick, in the order one plays them or shuffled. The ^ key (left of 1) goes to the next, Shift held walks through
  walls. The rooms are empty: no scenes, nobody there. Off by default; a reset or a loaded save state brings the normal game back.
- 3D maps: entering a room stutters less, for each is measured once instead of up to six times. Beside the cinema one looks through a wire fence at crates and barrels that stand there.

## 0.1.0

First release, an early preview.

- *Secret of Evermore* (USA) as a native program, built on your machine from your own ROM. The pack contains no part of the game.
- Plays exactly as the reference emulator MesenCE 2.2.1 in the recorded runs it is tested with, among them a complete run of
  311,006 frames (about 86 minutes): memory and sound state match at every frame, and so does the picture except that dimmed and
  fading screens can be one shade brighter.
- Save states, rewind, controllers, shaders and an OpenGL or SDL picture, from the snesrecomp host.
- Mods, all off by default: widescreen, adaptive HUD, 3D maps (two rooms so far), convenience, God mode, practice hotkeys, debug
  overlay, combat RNG.

Known limits:

- Only the USA ROM. Other releases are refused.
- Played and tested on macOS (Apple Silicon). The Windows, Linux and Intel Mac packs are built and checked automatically, but no
  one has played through on them yet: please [report](https://github.com/r-bin/SecretOfEvermoreRecomp/issues) how it goes.
- The programs are not signed, so Windows and macOS warn on the first start (see the README).
- With widescreen's *Whole room alive* and other mods on, memory in room `0x38` (South Jungle) can differ from the original
  game's. No visible effect is known; without mods the replays show no difference.
