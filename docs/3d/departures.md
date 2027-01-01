# What the 3D maps show that the game does not draw

The mod changes no memory, no rule and no collision of the game: that is measured (`lab.mts sync`). But a room in 3D has sides nobody ever painted, and here and there we had to add something or leave something out. This is the list,
wished by the owner on 2026-12-30. Who adds something that 2D does not show writes a row here in the same commit; what is missing in it is a fault.

*Added*: the drawing has nothing there. *Replaced*: the drawing shows it, but in another way. *Left out*: the drawing has it, we do not show it.

| Room | What | Kind | Why |
|---|---|---|---|
| `0x08` `0x3A` | The side walls stand upright and their crown is three times as wide; they have the bricks of the northern wall instead of the slanting drawing | Replaced | owner: walls stand at about 90; drawn out over the whole height the slant looked like wood |
| `0x0B` `0x4C` | The side walls stand upright and carry their own drawing, laid back on them: at height h it is h/3 further out | Replaced | stroke for stroke as in 2D, not drawn out |
| `0x0B` `0x4C` | Half a pilaster behind each buttress; paving up to the foot of the southern wall | Added | hidden parts of what is drawn |
| `0x06` | The double crown at x 880 to 912 turns from one tree's foot to the other's; the porch roofs go back to the slope as one even surface | Replaced | two upright cards cut it in half |
| `0x06` | The lake lies 16 below its banks and its bed 32, with upright rock banks | Added | owner: depth even when full; 2D draws no height between water and bank |
| `0x06` | Ground beside the shore has the room's sand where leaves hang over it | Replaced | the drawing has water or leaves there |
| `0x06` | Left-over cells of water behind the rock of the dry bed | Left out | hidden in 2D, blue specks in 3D |
| `0x06` | The hidden bridge's stones lie level, and the rock falls away below them | Added | owner: the glow belongs to the stones |
| Launch rings: `0x04` `0x2A` `0x2F` `0x36` `0x39` `0x3A` `0x5A` | The inner northern wall, the floor and the sides of the ring have its own stones; in `0x39` the southern parapet stands 16 high | Added | 2D shows the ring from one side only, and the parapet has to be as high as what it hides |
| `0x2F` | Sides, back and top of the statue's plinth; the awnings' cloths lie level on two posts each | Added | 2D shows their fronts only |
| `0x2F` | The western way into the dry bed is a slope of 28° | Added | 2D draws shade there and lets one walk down; a bed lies below its banks |
| `0x0B` `0x55` `0x56` `0x57` `0x5F` | The iron spikes and the rod between them have a back; behind them the stone of the coping goes on | Added | owner: the spikes should be 3D |
| `0x0A` | Counters with their cloth on the open sides of the stalls (north, east, west), where the drawing has only one or two | Added | without them a stall looks like a hole (owner) |
| `0x0A` | The stalls' poles go on, straight, from the ground to the awning; the cages have bars on all sides and on top; the southern houses have a roof with a slope | Added | the hidden part of a thing that is drawn |
| `0x1E` | The bench of bricks in the southwest and the southeast corner | Added | the owner's wish; the drawing shows it in the north only |
| `0x0C` | An oval shadow under each vase, in the paint of the beds' shadows | Added | owner, 2026-12-31: vases drop a shadow. Away from the windows' beams the light indoors is even, so the light throws none |
| `0x1C` | The columns are closed cylinders between a cuboid plinth and a cuboid slab, the ram's head one flat plane before the shaft. The plinth's level top reaches 15 rows further north than the drawn, slanting shoulders and has no dark outline; the joints of the shaft are level rings and hang a little in the middle | Replaced | owner, 2026-12-31 |
| `0x1C` | The feet of the upper row on the balcony go on above the picture's border: a foot and a stump of 8 | Added | the map ends there |
| `0x1E` | The southern bench hugs the walls: along the wing's southern wall, round the corner, down the side wall. It begins a tile further south than drawn (picture row 272 instead of 256) | Replaced | owner, 2026-12-31: it pointed into the room |
| `0x1E` | A bench along the southern wall of the hidden chamber, open at the three niches; the wall's top hides it from the game's camera | Added | owner, 2026-12-31 |
| `0x1E` | The two torches on each side wall hang 20 to 52 above the floor, as those of the northern walls | Replaced | owner, 2026-12-31: one height |
| `0x08` | The 39 townspeople who are tiles stand upright, each whole, painted from a copy of the same person that nobody hides; the old man in the southeast has the feet the enter script forgets, and a tuft of red hair without a girl (at 448,544) is gone | Replaced | owner, 2026-12-31; 2D cuts whoever stands behind along the tile |
| `0x1E` | The armour and the jars in the south stand on the ground and are whole; the drawing shows their upper halves | Replaced | drawn, they would hang in the wall |
| `0x1E` | 64 pixels of floor between the row where the way ends and the southern wall, with the benches and the side walls going on to it | Added | a wall as high as the others whose edge is where it is drawn stands that far back |
| `0x1E` | The painted shadows on the floor are gone, the computed ones are there instead | Left out | two shadows of one thing, and only one of them follows the torches |
| Rooms with many torches (`0x1E`, `0x4D`, the pyramid's maze and others) | Pools of light round the torches, dusk between them | Added | [light.md](../renderer/light.md), *Many torches* |
| `0x4D` | The arches painted into the floor are gone, the floor mirrors what stands in the hall | Replaced | owner |
| `0x4D` | Left and right of the red curtain plain black goes on as far as one sees, and over the hall | Added | owner: one looks in from under a canopy |
| `0x4D` | The railings of the balconies are rows of cubes with openings, their top seen from above | Replaced | owner; the drawing shows top and front in one tile |
| `0x4D` | The town goes on behind every arch and beyond the last one | Added | from the side one looked past its end |
| `0x1D` | Two fences, one near and one far, and between them one curtain of flames along the middle of the trench with a lower row behind it; the far fence shines dark through the flames | Replaced | owner: the fire had corners and lay on the wall |
| `0x1D` | The covered booths are bodies: roofs with hips and a back, a floor cut into the stand; the heads of the northern crowd rise from a ramp as the southern ones do | Added | owner: they should stand out more |
| `0x1D` | Wall, trench, fire, ring and crowd go straight on, 192 past the eastern edge and 80 past the western | Added | a wide picture sees past that edge |
| `0x1D` | One column of floor and flame in the void at 32..48,240..304 is not shown | Left out | 2D is black there; the 3D camera sees further up |
| `0x1D` | The bricks of the trench behind fire and fence | Added | the hidden part of a wall that is drawn |
| `0x3D` `0x3E` | Where a whole pipe and a half pipe cross without room for both, the whole one goes straight on through the other, and nothing of it shows inside | Replaced | owner: the cheat looks better than the bend |
| `0x3D` `0x3E` | Whole pipes are hollow, and whoever is inside is seen at their ends | Replaced | owner; 2D paints the opening black |
| `0x3D` | Once object 2 has turned the way at 400,384 the water of the half pipe runs on over the crossing. The game forgets five cells there and shows a bright strip with orange squares | Replaced | a gap in the game's data; the other eight crossings keep their water. The flat picture still shows it |
| `0x3B` `0x3C` `0x3E` `0x3F` | Southern and side walls as high as the wall at the back and in its paint, the drawn strip and rim are their top; before the southern one the floor, its pipes and the lava go on to the wall's foot | Added | owner: walls have their authentic size |
| `0x3A` | 96 rows of paving and a southern wall behind the row where the way ends | Added | the drawing ends at the wall's coping |
| `0x0C` | Side walls in plain bricks, and the wall behind the stacks of crates and barrels, completed from the wall beside it | Added | hidden, or never drawn |
| `0x3F` | The pipes of the floor are round, with dark grooves between them | Replaced | owner; one walks on their tops, which lie level |
| `0x25` | The ledge 532..672,430..535 and the bank beside the northern hut rise up to 24 above the floors behind them and slope down to them; so does the rock round the eastern palm | Added | the wall is painted taller than the two floors lie apart |
| `0x25` | The trunks of two palms stand nearer than their crowns | Replaced | whoever stands on the terrace stands before the leaves, as in 2D |
| `0x69` | The wall between the two arms of the path is a ridge with a back; steps between two walls have sides | Added | 2D shows only the front |
| `0x17` | The ways out at the sides lie on legs of the giant insect, a gate stands before its lair | Replaced | owner; the drawing hints at both |
| `0x31` `0x32` | The houses at both ends of the street go on | Added | the picture ends in the middle of a house |
| `0x2F` | Rock sides of the river's banks, 32 deep when it is dry, 8 above the water when it is full; a beam below both bridges | Added | the drawing shows the bed from above only; a bed lies below its banks |
| `0x2F` | The hidden walls of seven graves and the earth of their ground; floor and hidden boards of the two handcarts | Added | owner: a pit has one depth all round; a cart is a closed box |
| `0x2F` | Leaves go on behind crowns, above the dry bed and past the map's southern end | Added | else one sees sand where 2D has leaves |
| `0x2F` `0x04` `0x68` | Shadows painted on sand | Left out | the light throws them |
| `0x2F` | The full river lies 16 below upright banks | Replaced | owner: depth even when full |
| `0x2B` | The great plinths, the blocks on their columns, the statues' blocks and the free columns have sides and backs in their own plain stone; a pale pier stands behind each great column | Added | bodies; the game draws the front only |
| `0x2B` | Crowns are thick and closed behind, trunks stand below them, and at both borders they close round with leaves of the one crown drawn whole | Added | trees were cards; the border cuts them |
| `0x2B` | The rock is a wall up to 76 with a level top in the north, a rim 16 high in the south | Added | the drawing ends at the border |
| `0x2B` | The shadows painted beside columns, under trees and on the plinths' tops are gone | Left out | the light throws them |
| `0x2B` | The free columns' plates are 5 rows deeper than drawn | Replaced | a square plate on a round column |
| `0x04` | The bay lies 8 below its shore, the drawn dark rim is the bank's side | Replaced | water is a sheet below its rim |
| `0x4F` | The causeway and the rock's sides are upright bodies, black below, gravel up to the line where one is stopped, and a strip over the gap once the causeway has fallen | Replaced | owner: rock stands at 90 degrees; 2D slants the sides |
| `0x68` | The rock is as high as it is drawn, so the way beside the ship falls by 35 to the east | Replaced | owner; the western cliff is drawn 258 high, the eastern one 210 |
| `0x68` | Crates, barrels, kegs and porches are whole bodies, also where another one hides them in 2D | Added | they are seen from more sides |
| `0x68` | The stern is tucked in below the gallery, the props go up into the hull, the cabin is 9 narrower in the west | Replaced | the Boy must be seen beside the cabin; the hull hid the beach |
| `0x68` | The lift goes straight up before the cliff, then in over the way to the upper ledge | Replaced | 2D moves it north over the drawing |
| `0x1C` | The white walls between the stalls have sides, stand 56 high and end in a slant in the north | Added | walls are bodies as high as the others |
| `0x1C` | Awnings slope to straight poles and have a back; awnings and baskets go on past the picture's edge | Added | the hidden part of a thing that is drawn |
| `0x1C` | The northern wall goes up to 128, the way in below the balcony is a dark corridor; columns and blocks have backs and sides; the basins' water lies below the paving, its banks are upright | Added | the drawing ends there; bodies |
| `0x07` | The river lies 64 below the banks; the banks' eastern and western sides have the paint of the southern coast and lean in under the rim where fewer than 64 rows are painted | Added | one depth all round, walls at about 90 |
| `0x07` | The wood in the west is 32 high with a level top; the bridge has a vault, northern pillars and undersides; posts and rope have a back | Added | the drawing shows them from above or from the front only |
| `0x2E` `0x30` `0x64` | Side and southern walls as high as the northern one and in its paint; the drawn rim is their top, the ground goes on to their foot | Added | owner: all walls of a room the same height |
| `0x30` `0x64` | The flat grey shade on rock and floor is gone, computed shadows instead | Left out | two shadows of one thing |
| `0x30` | Green pots in the rims are whole, the tavern's too; the cabins' side and southern walls are of the northern wall's logs, 64 high as it is, with beams on top and corners aslant | Added | drawn cut off by the rim; 2D never shows the walls |
| `0x30` | The caves' northern walls go on in rock above their drawn rim, up to 96 all round; outside lies the dark rock as far as it is drawn, black beyond | Added | owner: all walls of a room the same height |
| `0x2E` `0x30` `0x64` | The side walls stand upright and 9 further out than they are drawn; beside them the rim goes on in the wide view | Replaced | owner: walls stand at 90; nearer, they cut him, who is 18 wide |
| `0x30` | The end of the tavern's counter stands up against the wall, with its jar before it | Replaced | the drawing leads the board 16 rows up the wall |
| `0x2E` | The stone beast stands up to 8 out of its boards | Replaced | owner: a slight 3D effect; it is drawn over them |
| `0x55` `0x56` `0x57` | Walls from north to south are blocks with upright sides and square ends; torches hang on those sides, 14 further out | Replaced | 2D shows leaning sides, slanted and rounded ends; owner: side walls look like the northern one |
| `0x23` `0x24` `0x29` | Between the last row one gets to and the southern wall's foot 64 rows of plain floor | Added | the wall is a box 64 high; 2D hides that floor |
| `0x23` `0x24` `0x29` | Backs and sides of the walls in the plain stone of the northern wall; shafts below pillar heads of which 2D shows only head and neck | Added | hidden parts of what is drawn |
| `0x23` `0x24` `0x29` | Torches on side walls hang on an arm that comes out of the wall | Replaced | drawn in profile beside the wall they hung in the air |
| `0x24` | The chasm's wall leans out by 8 over its 152 | Replaced | its foot goes back so far that the southern hall's edge is seen whole |
| `0x24` `0x29` | Pieces of glass lie at the floor's height and hide what lies below; their dark triangles are left out | Replaced | the game adds them to the picture, a face can only cover |
| `0x29` | Walls 64 over their floor instead of 104 to 138 | Replaced | so high they are drawn |
| `0x29` | Lower parts of the ram-headed columns behind walls and block; roofs and lintels behind the two gates; low plinths under statues and skeletons; bright cobbles below the fire blocks | Added | hidden parts of what is drawn |
| `0x2C` | The side walls stand in the northern wall's rock, 128 high; each corner that steps in stands some 30 rows further south | Replaced | jagged black is drawn there; at its own row the corner stood between the camera and whoever comes in at the door |
| `0x55` `0x56` | The corner behind a crouching idol is open down to the floor | Replaced | drawn behind it, the wall runs through |
| `0x56` | The flights go on below the southern wall's rim | Added | they end at the rim |
| `0x58` | The fronts stand upright and only the walls between them slant; the southern wall stands in one plane, its low ledges at the way out are gone | Replaced | in 2D every wall leans; owner: diagonal walls between the ones at 90° |
| `0x59` `0x5B` `0x67` | Rock walls to the west and east are one upright face in the southern rock's paint, with plain ground at their foot | Replaced | a dark leaning strip is drawn there |
| `0x59` | Stones behind a rock are whole; rock goes on behind the rim at 608..700,1200 and beside the sand's ends at 656,416, 624,544 and 624,768 | Added | half hidden by its rim |
| `0x67` | The insect's horns and spikes stand upright on its head; sand goes on behind the rock's top at 48..96,160..192 | Replaced | drawn flat, as seen from above |
| `0x5B` | Dark faces close the ledge's north-western end | Added | nothing is drawn there |
| `0x3E` | Shadows painted on the floor beside pipes and walls | Left out | the light throws them |
| `0x3C` | The ravine's walls go down upright from the painted rim; the caves' floor has no painted squares round the lava | Replaced | one depth all round; the squares were the lava's painted glow |
| `0x3B` | The southern rims and the walls of narrow ways lie 48 high, and the rock rises to its full height (112, 94) in the black behind them | Replaced | owner: nobody is hidden where 2D shows him; at full height they stood over the way |
| `0x3C` | The burning channel lies 94 below the hall; its two long sides have the northern wall's rock, and the hall is a bridge over its northern end | Added | 2D shows no sides; the hall is walked over, the channel under it |
| `0x3C` | Beside a way's mouth the last painted column slopes from 94 to 48 | Replaced | without it the low walls of the way begin with a torn corner |
| `0x3B` | A narrow slanting face, 8 wide, closes the corners between columns of the northern wall that stand 10 to 26 dots apart in depth | Added | nobody painted those sides; they were black slits and wood grain |
| `0x3B` | The two arches in the north stand upright with the dark in them, the tip of the way painted on it | Replaced | they stood 40 dots behind their columns, which hid half of the opening |
| `0x34` | The southern wall is black and stands as far south of the floor as it is high | Added | 2D never shows it; the round end of the floor stays in sight |
| `0x07` | Rock, way and bank go on past the eastern border, as in a mirror | Added | the drawing ends there, behind it stood water |
| `0x1C` | The colonnade's columns have backs and sides, the first tree a trunk down to the ground; leaves and paving go on past the border | Added | bodies; the drawing ends there |
| `0x1C` | The sides of the gate and of the wall's steps have the shade of the niches | Added | nobody painted them |
| `0x07` | Single dots of land that swam on the water beside the banks | Left out | with the river lower they hung in the air |
| `0x05` | Crowns are thick and closed behind, trunks have sides; below the crowns the leaves, the lawn and the paths go on, guessed from the room's own drawings | Added | trees were cards; nobody painted that ground |
| `0x05` | The ravine has a near wall, a floor 112 down and black below the painted 80; the low rocks have a flat top, sides and a back | Added | a ravine has two sides; bodies |
| `0x05` | Trees that the border cuts through go on past it, as in a mirror (at the western border a round tree stands instead, a copy of the one at 491); gravel lies behind the two rocks at the ravine | Added | the drawing ends there; nobody drew what lies behind the rocks |
| `0x05` | The stones floating over the ravine are opaque | Replaced | a face has no half transparency |
| `0x65` | Lit grass where the game paints a bridge's shadow on the land | Replaced | the computed shadow is there instead, and moves with the sun |
| `0x65` | Sedge and grass go on below the planks; the posts' arms reach up to the deck and their wood goes on below it | Added | from the side one looks below the deck; flat on the water the arms were a second drawing |
| `0x65` `0x66` | Bank, grass and sedge go on past the side of the room, turned round as in a mirror | Added | a wide picture sees past that edge |
| `0x01` | The end of one more islet past the eastern border, which the map holds and the game never shows | Left out | it hung in the water |
| `0x1C` | Capitals and slabs of the balcony three quarters as wide as drawn, the shaft tapers up to them | Replaced | the lens draws what is high larger; at full width they covered the Boy |
| `0x1C` | Dark floor goes on behind the wall beside the gate; the eastern tree's trunk goes down to the ground | Added | nobody painted what lies behind |
| `0x05` | All crowns lean back 28 over 48 rows | Replaced | the lens: upright they were much wider than drawn |
| `0x65` | The rock at both ends of the path ends in pieces of the path's own sedge | Added | there the drawing goes on into the thicket |
| `0x07` | The western bank between 192 and 262 wears the southern coast's rock | Replaced | its own few dots brought the water's edge along as blue hairs |
| `0x1D` | Past the western border the fire burns lower and lower, to nothing at -80 | Added | widescreen; the wall fades to black there and the fire ended in an upright line |
| `0x6D` | The southern rim lies 48 high, and the rock rises to 176 in the black behind it | Replaced | owner: nobody is hidden where 2D shows him |
| `0x6D` | The soft strips of rock along the side walls | Left out | the wall itself stands there, in the northern wall's paint |
| `0x6D` | Black ground below the bars beside the southern rim and in the way out | Replaced | the drawing has no water there |
| `0x6D` | The creature is a closed body of its own dots; its back, which the game's camera never sees, shows the front's | Added | owner: partly 3D; nobody drew a back |
| `0x4B` `0x6D` | Side walls stand up to 9 further out than drawn | Replaced | he is 18 wide, and nearer the wall hid him |
| `0x4B` | The jar is a round body with plain earth below it; thin rocks have tops in the wall's rock | Added | nobody painted backs and tops |
| `0x35` | Southern and slanting rims lie 48 high, and the rock rises to 96 in the black behind them; the soft strips of rock beside the side walls are the walls themselves | Replaced | owner: nobody is hidden where 2D shows him |
| `0x28` | The pit under the brick floor has four upright walls of rock and a black bottom, 80 deep; the bricks go on as a thin lid under the southern wall | Added | owner: a pit has upright walls and is black at the bottom; 2D shows its northern wall only |
| `0x28` | The halls in the middle and in the east lie 32 higher, the corridor under the rope 48 | Added | the stairs between them have to lead somewhere; 2D has no height |
| `0x28` | The altar has sides, back and a top with sunken skulls; pillars and columns are whole down to the floor; the floor goes on behind the southern walls up to their foot | Added | the hidden part of what is drawn |
| `0x13` | Sides and tops of the rocks, the cheeks beside the steps, the back of the ridge before the pipe, in the rock's own drawing | Added | 2D shows their fronts only |
| `0x13` | The coping's top, the sides of the beams, and rubble behind the beams where they cover it | Added | they stand free of the wall (owner: scaffolds are bodies) |
| `0x40` | Sides, tops and backs of the rocks on both shores, in the rock's own drawing | Added | 2D shows their fronts only |
| `0x40` | A nick of leaves in the lake between two southern peaks is water | Left out | a leftover behind the rock; in 3D one sees all of its square |
| `0x2A` | Side walls, southern wall and the upper part of the northern one are 144 high in the northern wall's masonry | Added | owner: every wall looks like the northern one; 2D cuts the northern wall off at the map's edge and shows the others' tops only |
| `0x2A` | The towers have sides and a back, the pits four upright walls and a black bottom 144 below | Added | owner: a pit has upright walls and is black at the bottom; 2D shows northern walls and fronts only |
| `0x2A` | The gallery under the hall's floor goes on 17 further north under the edge, dimmed | Added | in 3D one looks under the edge |
| `0x2A` | The great columns have round feet from their crown's rim, eight of them a lower shaft from the last of the row | Added | 2D hides them behind the next column |
| `0x2A` | The statues have a back and stand on sockets with sides | Added | 2D shows their front only |
| `0x2A` | The parapet goes on behind the broken columns, and the corner posts have a whole foot | Added | the hidden part of what is drawn |
| `0x2A` | The floor goes on behind the southern wall's rim up to its foot | Added | a wall whose rim lies where it is drawn stands that far back |
| `0x25` | The bank behind the hut 600,268 is whole, 32 tall, also where 2D shows the roof before it | Added | with depth the roof stands lower and one sees behind it |
| `0x3F` | The side walls are columns like those of the northern wall, one behind the other, and the crust, the lava and five pipes go on between them | Added | the drawing has only a slanting strip there; laid flat it was streaks |
| `0x3F` | Outside the map lies black at the walls' height | Added | 2D shows nothing there |
| `0x3F` | The burst beside the head hangs in the air before the shoulder | Replaced | in 2D it is painted over it; on the ground the shoulder hid it |
| `0x51` | The side walls go on south beside the dark floor, and a southern wall of hide stands 64 south of the rim, seen only when tilted | Added | 2D draws neither: a hut is a round room, all walls alike |
| `0x51` | Whoever stands at the southern rim or at the sides is whole; the wall is 64 high at its two ends, too | Replaced | 2D cuts him with the black before the rim, and the drawing stops about 12 rows lower at the ends |
| `0x2C` `0x2D` | The great columns are round bodies 70 high that taper and lean back 70 | Replaced | as wide as drawn, and nobody beside them is hidden whom 2D shows |
| `0x2C` | The way in runs on west of the door; the rock above 128 lies on the corners' tops; the boulder has a back | Added | the hidden part of what is drawn |
| `0x2D` | Every hall has a southern wall 64 high (48 or 55 where the drawing folds); terrace walls are 10 deep, the pier 16; the fronts stand back under a cornice that hangs over | Added | 2D shows the northern walls only |
| `0x2D` | Nine levels at 199 190 181 172 162 146 78 52 34, three of them drawn at 226 208 190; the heads at the southern rim are capitals on the wall's top | Replaced | stairs join them, and the walls between are of one height |
| `0x4B` | Rims that slant or run north to south stand up to 9 further out where he walks | Replaced | he is 18 wide, and on the drawn line the rim hid half of him |
| `0x4B` | Thin tips of rock at the walls' feet are low stones with a back nobody sees | Replaced | as high as the wall they were spikes, and he is stopped by a triangle there |
| `0x4B` | The fronts of the narrow piers are 64 high like all others, drawn 47; the southern walls stand up to 20 back under the edge of the black | Replaced | the wall is of one height, and its inner sides showed as lit wedges |
| `0x4B` | The drawn strips of rim along the side walls | Left out | they floated in the black |
| `0x4B` | The river lies 8 below the floor between upright banks of dark earth, and the walls beside it go on down to it | Replaced | owner: lower; 2D has no height |
| `0x4B` | Two arms of the river at 560..608,176 and 528..608,368 are plain water | Replaced | the drawing there did not fit the lower river |
| `0x4B` | A single drop of water on the way at 1184,1328..1360 | Left out | it would be a hole in the way |
| `0x4B` | 45 fronts drawn lower than the wall reach its top | Replaced | one saw through under the lid |
| `0x4B` | Enemies outside the torch's light, rats and skeletons too | Left out | owner: they should be invisible there |
| `0x6B` | Sides and backs of the rock, and the rock behind leaves and boulders, from the rock's own drawing | Added | 2D never shows them |
| `0x6B` | The black gash at the foot of the north-western wall (48..128, 224..312) is rock | Replaced | upright it was loose black slabs |
| `0x6B` | The chasm has a black ground 160 below the path, and the fall goes on down to it | Added | 2D paints only black; without it one looks through |
| `0x6B` | The crown over the pool has no trunk | Left out | it would stand in the water |
| `0x18` | The eyes and the mouth are openings with a white plane behind them; the teeth lean out by up to 6 and towards each other | Replaced | owner: they are windows, seen from inside |
| `0x18` | The cocoon is a round body in front of the mouth; behind the red insect it is black | Added | the hidden part of what is drawn |
| `0x18` | The red insect takes less of the lamps' light than the room | Changed | it is drawn lit already |
| `0x18` | The light of the eyes begins ten dots further out than the drawn openings | Changed | it lay on the red insect's flanks |
| `0x59` | An open sand pit is a shallow funnel, about 10 deep | Added | 2D paints only its shade |
| `0x52` | Beside the second mountain (wide picture) the squares of rock of the lower layer are sky | Replaced | 2D hides them behind the flank |
| `0x25` | The way in the west goes on as earth below the leaves to the map's edge, and the leaves hang 26 above the ground there and round the gourd 432,208 | Added | with depth the leaves hid the way more than in 2D |
| `0x25` | The banks behind the huts 344,240, 192,352 and 880,540 are whole, also where 2D shows the roof before them | Added | with depth the roofs stand lower and one sees behind them |
| `0x01` | The lantern enemies and what the swamp's boss spits give light | Added | owner: they are a kind of fire |
| `0x16` | The two backbones are round: their back lies 14 above their flanks, and whoever slides lies on it | Added | owner: the slide should be 3D |
| `0x16` | The bone snakes’ roots have the deck’s level, not the pit’s | Replaced | owner: the snake was beneath the floor; in 2D it swings over the deck |
| `0x67` | Undersides of the legs, ribs and floor inside their joints and the rock below their feet go on from what is painted beside them | Added | nobody painted them; one saw the mud through the leg |
| `0x1B` | The supports at the corners of the town's gate are slabs 8 deep; their tops have the stone of the wall's crown, and the flanks go on behind them | Added | owner: a support is one stone deep |
| `0x3B` `0x3C` | Side walls of the northern rock's columns; dark rock on the ridges' sides | Added | 2D paints no side walls |
| `0x3C` | The southern walls' lit edge is 18 high and stands where the way ends, 28 rows further south than 2D draws it; the floor goes on to there | Changed | owner: no gap between collision and wall; 2D hides who walks there |
| `0x3C` | A fine crack in the rock at both ends of the hidden way | Added | owner: with no hint nobody would know the way |
| `0x0B` | The palace's upper storey stands flush on the lower one | Changed | owner: it is the ground floor once more |
| `0x05` | The bridge the Revealer shows glows, shimmers and lights the rock; 2D only adds its blue to the rock | Added | owner: a magical bridge, glowing and transparent |
| `0x05` | The ledge north-west of the cleft has a rim and a rock face that falls into the black | Added | owner: the plateau was missing; the collision map puts it level with the middle way |
| `0x4F` | The two blunt rocks are closed bodies with rounded corners, sides and a back; the painted shade beside the southern one is gone | Replaced | owner: the rock should be 3D and look like the other rocks |
| `0x4F` | The cleft before the pots has straight edges, two upright walls of one rock and a black bottom | Replaced | owner's picture 8: torn triangles at its end |
| `0x07` | The bridge's kerb, railings and rails are deeper than drawn, balusters and pillars are round, the broken ends have a rough stone core, the slab and arches an underside | Added | the drawing shows one side of each; as cards they read flat (owner, 10.png) |
| `0x07` | The rope runs straight from post to post; its drawn bent ends are gone | Replaced | owner, 9.png |
| `0x07` | Sand under both rope posts when widgets are hidden | Replaced | the drawing has the posts there |
| `0x2B` | The temple's body behind its front: outer walls, upper wall, frieze, roof | Added | owner: "a way bigger cuboid and extend all the way to the back"; 2D ends at the map's edge |
| `0x2B` | Side walls and the dark end of the passage behind the door | Added | 2D shows only the opening |
| `0x2B` | Backs and sides of the colonnade's and the free columns | Added | owner: "the columns should be 3d" |
| `0x2B` | Trunks, and the parts of the crowns that lie outside the map or behind others | Added | owner: "the trees around the temple dont look good" |
| `0x2B` | Leaves at the seam of two mirrored half crowns | Replaced | the mirror seam showed; the game's whole crown stands there |
| `0x2B` | The ground below the statues | Replaced | square patches of leaves were left there |
| `0x37` | Three straight towers; decks go on beneath what stands on them and join their wings | Changed | owner: the lift needs a straight tower; connect the platforms |
| `0x37` | One plain blue sky; no clouds, and the far wood lies level on the ground | Replaced | owner: a blue sky box for now |
| `0x3C` | The little cave of lava and its hidden way lie as deep as the channel | Changed | owner: on one level with the entrance |
| `0x23` `0x29` | Black openings with a lintel at the ways out; the southern great columns end as low posts | Changed | nobody is hidden behind them |
| `0x65` | The water lilies stand upright in the water | Added | owner: large flowers pop out like sprites |
| `0x0C` | The painted shadow under the four beds | Left out | in depth it lies before the legs and the bed hovers |
| `0x0C` | The brown of the walls' top goes on past the drawing | Added | no hard edge to black behind the rim |
| everywhere | Explosions, the open energy core and the living sparks shine, have a halo and light what is near | Added | owner, 2026-12-31 |
| `0x58` | The idol hangs in one upright plane before the walls and comes out a little larger than in 2D | Replaced | it is nearer than the wall; 2D has no depth |
| `0x07` `0x68` | The rope lift is a body: round boards, posts, beam, braces, a wheel on the rope; backs and undersides repeat the nearest drawn dot | Added | owner: 3D, to drop a proper shadow |
| `0x1B` | The skeleton's ferry is a body with a hollow hull, oars and a gangway; the skeleton stays flat | Added | owner: the boat should be 3D |
| `0x1B` | The ferry leaves a furrow and oar marks in the sand, its riders leave no prints | Added | owner: boat footprints, not the boys' |
| `0x07` `0x68` | Someone at the back edge of the lift stands on its boards; 2D hides his feet behind them | Changed | the boards are a floor |
| `0x07` | Shadows of rope, lift and people on the river lie where the light from above meets the water 64 below | Changed | they lay as if the water were at 0 |
| `0x55` `0x56` `0x57` | The northern slope of every wall, in the bricks of a front | Added | seen edge-on in 2D; owner: trapezoids, the same everywhere |
| `0x55` `0x56` `0x57` | The round ends of the side strips and the stone at a wall's northern end are straight, in the next courses' paint | Replaced | one cross-section for every wall |
| `0x55` `0x56` `0x57` | A gate is 48 high in a wall of 24, with piers, an underside and the wall's cut in its passage | Replaced | the Boy has to fit under it |
| `0x55` `0x56` | The crouching figures stand up to 12 further from a side wall; their sockets have sides, a back and a top | Replaced | owner: they clipped into the wall |
| `0x55` `0x56` `0x57` | Stones that wall up a gate have a back; in `0x56` so has the piece that breaks | Added | closed body |
| `0x56` | The flights go on below the southern wall, the drawing once more | Added | they end at the rim |
| `0x58` | The northern slope of the southern wall; the first course of the way out comes from one period further down | Added | the strips' ends are drawn over |
| `0x09` | Back of the throne, and Aegis' back, painted with dark pieces of the same drawing | Added | nobody drew them; a body is closed |
| `0x09` | The cheeks of the stairs, three dots of thickness under the planks | Added | the same |
| `0x09` | Black behind the cracks while the statue breaks | Added | the game's cracks are black; else the ground shows |
| `0x09` | The light stands upright behind the throne and lies inside the shell; six dots of it beside each flank are missing | Replaced | it is one flat column in 2D; the throne's foot leans outward there |
| `0x6C` | the rope hangs straight | Replaced | drawn with bends that jump with its two states |
| `0x6C` | painted shadows beside the posts and the steps | Left out | the light throws its own |
| `0x76` | the castle's wall, its plinth and the lower part of the western bundle behind the trees | Added | 2D shows leaves there; the same wall goes on, from its own stones |
| `0x76` | side walls, vault and end of the passage, in the dark of its own floor, 32 dots more of it | Added | 2D shows only the floor; brick looked at along the wall became streaks |
| `0x76` | the wall east of x 560 goes on upright below row 128, down to -128 | Replaced | drawn as if it lay flat |
| `0x29` | The parts of four statues that stand behind the wall | Added | owner: we can infer how the statue looks behind the wall |
| `0x24` `0x2D` | The ravine's far wall, its depth and the bridge's sides | Added | owner: the bridge is flat and this is a ravine |
| `0x24` `0x29` `0x2D` | The wall behind a shining hidden stone is black | Replaced | its dots are the stone's then |
| `0x23` `0x24` `0x28` `0x29` `0x2D` | Heads at a wall's northern end are low posts | Changed | owner: the wall does not match the collision |
| `0x2D` | The eastern halls stand one and two storeys higher, the hidden crossing is level over the ravine | Changed | owner: both sides of the bridge have the same height |
| `0x2D` | The ram's-head column at 150,1270 is half as high and leans back | Replaced | at its full height it hid the statue and an enemy behind it, both seen in 2D |
| `0x29` `0x2D` | Nothing above the carving of the ram-headed columns | Left out | owner: the black part is a hallucination |
| `0x09` | A black floor inside the throne while it breaks | Added | else paving shows through |
| `0x09` | The light stands upright behind the throne and lies inside the shell | Replaced | it is one flat column in 2D |
| `0x08` `0x09` `0x36` and the world map | Flanks, back, nape and tail of the stone dog: plain stone with the drawn joints continued | Added | nobody drew them ([stone-dog.md](../3d-models/stone-dog.md)) |
| Swamp | A bridge's shadow is stripes the light throws, not the painted band; the water shows the bridge from below | Changed | owner: shadows should be dynamic, and stripes |
| Jungle, swamp, dark wood | The tiny flowers in the grass stir in the wind, make way and lie flat for a while when trodden on | Added | owner: decoration that answers |
| Halls, huts, caves | Side walls and southern walls, with the paint of the wall one sees; black above the walls, up to the ceiling | Added | 2D never shows them; [halls.md](../renderer/halls.md) |
| All rooms | Light, shadows, haze, mirror images in water | Added | each can be turned off in the menu of the mod |
| All rooms | Beyond the border of the map the last cells are repeated, mirrored | Added | the picture is wider than the game's |
