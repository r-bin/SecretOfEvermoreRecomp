# 3D maps: every room judged, 2026-12-25

Four agents, each with a quarter of the rooms, compared every room from nine places with the game's own picture of the same frame (`node tools/renderer/tour.mts`: 2D on
the left, 3D on the right) and did not know what had been repaired. After them five agents went through the rooms once more, worst first, and rated their own rooms again.

- **Judge** is the independent, strict rating **before** that last round: 5 nothing to do, 4 only seen when looked for, 3 faults one sees while playing, 2 one of them spoils a place, 1 worse than 2D.
  It is the rating of the worst place, not of the whole room.
- **After** is the rating by the one who repaired the room. Nobody else has looked at it since. A dash: the last round did not reach the room, or it was good enough.
- Still pictures only. Nobody has played these rooms in a window; flicker and movement were not judged.

| Rating | 5 | 4 | 3 | 2 | 1 |
|---|---|---|---|---|---|
| Judge, 122 rooms | 0 | 8 | 63 | 50 | 1 |
| with the repairers' own ratings where there is one, 2026-12-26 | 0 | 37 | 76 | 9 | 0 |

**No room is a 5.** Not judged: `0x15` (a test map) and the four flat pictures `0x50` `0x53` `0x61` `0x6A`.

## What to do next

1. The rooms that are still at 2, below. The last round stopped before `0x67` and before the threes from `0x54` `0x55` `0x56` `0x5A` `0x60` on; `0x52` and `0x7D` are half done.
2. Three causes that no line of a room cures:
   - `0x5D`: `Cut` in `src/soe_maps3d_side.c` takes the wall beside the southern way out for a small step, because the floor's profile ends at the map's edge, and mirrors its paint round the corner.
   - `0x59`: `M3dStone` puts ground hidden under a rim at height 0 even between a path at 48 and a top at 96, and the side is then drawn as a board.
   - `0x4E`, `0x4C`: a slanting wall end shares one sheet with the wall behind it. It wants a panel of its own in the room's description.
3. `0x3B`: orange spikes where the shore steps down a cell; `0x3E`: the lower half of both jets; `0x39`: the clock tower has no western side; `0x3A`: jamb and floor of the western doorway do not meet.
4. `0x14`: `lab.mts flat 14@218,106` differs in 1.11 % of the dots, above the limit of 1 %; it did before 2026-12-25 too. Nobody has looked for the cause.
5. The light on tall fronts: `0x79` is a quarter darker than 2D, the mansion in the scenes of `0x02` and `0x03` by almost half, the street `0x31` by a fifth. Measured in `0x03`: *Relief* takes 15 points,
   the wall's own steps in the height map keep about 15 points of the sun away, and *corners* (`Kept.shut`: every wall counts what rises behind it) some more. Weather and clouds have no part in it.

## Rooms

Coordinates are room pixels. "(code)" and "(shape)" say where the cause was found.

| Room | Judge | After | What is left |
|---|---|---|---|
| `0x00` | 2 | 3 | Looked at again: floor whole, brightness as in 2D. Grating walls hide the Boy half at 350,770; loose piece of grating at 410,745 |
| `0x01` | 2 | 3 | Steps at both ends of the balcony, 155,140 and 275,140, and a thin slot along its rail; yellow and blue patch (bug 132) not touched |
| `0x02` | 2 | 3 | The wall, its railing and the gate are models, the gate throws the shadow of its bars. Front of the house too dark in the story's scene: 49 to 66 % of 2D (item 5). Balcony rails at 200,420 and 390,420 are fans |
| `0x03` | 3 | 3 | In the scene the camera climbs to the balcony with the picture (it stayed below, and all was black). Front too dark, 50 to 55 %. Balcony rails at 75,420 and 260,420 are fans; bushes at 300,618 and 20,630 missing |
| `0x04` | 2 | 3 | Squares of sand between the rows at the eastern border, 350 to 410,150 to 300; the lamp draws a dark oblong on the crowns at 330,130 |
| `0x05` | 2 | 3 | At 2,182 the crown hides the Boy (as before); front striped sideways; dark square 80 to 110,215; 272 to 304,270 and 386,8 not tried |
| `0x06` | 2 | 3 | Looked at again: crown and pit whole, water paler and greyer than in 2D |
| `0x07` | 3 | 4 | Nothing noted: both posts are round with their caps again, the rope is whole |
| `0x08` | 2 | 2 | Gate 715 to 755,355 to 440 open: walls and slopes of the shape |
| `0x09` | 3 | 4 | Decks still dark |
| `0x0A` | 2 | 2 | Western gate 16 to 48,560 to 700 open: the same |
| `0x0B` | 2 | 3 | Black band south of the paving where the wall is low in the picture, 1300 to 1376,545 to 575; one odd square at 1305,535; jagged coping of the porches 60 to 110 and 1270 to 1320,60 to 130 |
| `0x0C` | 4 | – | Side wall's rim kinks at its southern end (inn room only, the others never came into view) |
| `0x0D` | 3 | – | Green flames on both side walls cut into dark slanted boxes, 45,585 and 385,585; Boy and Dog stand on plain black |
| `0x0E` | 2 | 3 | Black dashes along the stairs' edge 480,150 to 200; chairs behind the table lean a little |
| `0x0F` | 2 | 3 | Pillars round 670,540, black wedges in the archways (bug 90), thin black lines in the dark round 600,120 |
| `0x10` | 3 | 4 | Middle window bleached |
| `0x11` | 3 | 4 | Nothing noted: the green flame and the hood are right again |
| `0x12` | 3 | – | A stretched plank stands upright in the northern archway, 995,40 to 127 |
| `0x13` | 2 | 3 | Black slits west of the stairs, 176 to 190,90 to 215 (not tried) |
| `0x14` | 1 | 3 | Looked at again from six places: stairs, railings, table, globe and pipes whole. Side walls near black; `flat` 1.24 % at 218,106 |
| `0x16` | 3 | – | Loose grey squares hang in the wall's openings, 379,50 and 454,87; pale scraps along the eastern root, 750 to 815,975 to 1090 |
| `0x17` | 2 | 2 | Upper exits 462,410 and 2,390: Boy seen again (at 2,390 cut in two by the edge of the opening). 462,554: still nothing of him, cause in the shape. A dark scrap of rock hangs at the picture's upper edge when one stands in the lower exits |
| `0x18` | 3 | 4 | The foot of the second red leg is drawn out a little, 64 and 320,185 |
| `0x19` | 2 | 2 | Single squares of hedge in the lawn, 104,528, 1024,808, 1096 to 1160,245 (code); strips of grass beyond the eastern border at 1190,260 |
| `0x1A` | 3 | 3 | Hard-edged panels of the back wall |
| `0x1B` | 3 | – | Pebbles beside the stumps stretched into wings; ladder of black holes along the western border |
| `0x1C` | 2 | 2 | Beam 175 to 295,0 to 50 and 740 to 950,0 to 40 open. Cards on the fronts cured the smear and hung a pale jagged shelf between the columns |
| `0x1D` | 4 | – | Crowd and sand before the drum almost black |
| `0x1E` | 3 | 3 | Folded blocks beside the side niches, 70 and 250,110 to 160 (shape) |
| `0x1F` | 3 | 4 | Rays of grass in the south-western corner, 0 to 40,320 to 340 |
| `0x20` | 3 | – | During the white flash hard-edged burnt patches round the Boy; tree at 330,90 is a stepped block (**the flash is no longer lit on top**, not rated again) |
| `0x21` | 3 | 3 | Dark upright streaks in the lake at 256 (the room's last column is empty on both layers); small teeth along the cave's upper edge |
| `0x22` | 3 | 3 | Sheet only, no try: the wood's own code shapes trunk 240,20 (a trunk without a foot is a ridge) and the cuts at the pieces' edges; mist over the path 80 to 150 |
| `0x23` | 2 | 3 | Steep dark slab 416 to 432,352 to 416; Boy at 300,500 beside the block (perspective, now shimmers) |
| `0x24` | 3 | 3 | Grey spikes at the chasm's edge 500 to 545,590 to 625; columns at 512 to 560,528 to 608 have feet a step before the shaft (as cards they tore the torch between them) |
| `0x25` | 3 | 3 | Cold fire pits smoke (light, no line for it); square-edged dark patches beside the hearth 790,500; rock behind the hut at 880,520 in steps |
| `0x26` | 3 | 3 | The black shard in the western gourd is a leaf tip on BG1, 80 to 96,96 to 112, that the flat picture draws over it too; the gourd's body takes both layers, no line parts them. Rest of the room good |
| `0x27` | 3 | 3 | Black and leaf squares painted on BG2 under the skull are seen from the side, 340 to 390,96 to 176; dark bar 416,545 to 600 is the pit's eastern wall, painted black |
| `0x28` | 2 | 3 | Of the upper flames at 1128 and 1240,1112 only the tips are seen; the hind columns' shafts end 32 px above the steps |
| `0x29` | 2 | 3 | In the chasm on the east side a pale disc on a brown board 545,150 to 220; ledge 112 to 192,144 to 216 dim and ragged |
| `0x2A` | 2 | 3 | Cobbles on the inner side walls of the shafts, 208 to 240,368 to 480; the four painted light spots beside the columns appear twice, 60 to 130,190 to 270 |
| `0x2B` | 2 | 3 | Crowns end straight at the room's border, 0 and 1104 (where the drawing ends); north-western wood 0 to 96,16 to 176 still sheared in rows (as trees it bared a black plank behind the column's slab 16 to 48,160); black strip 830,0 to 200 |
| `0x2C` | 4 | – | Rubble beside the floor plate repeated three times in a row, 200 to 260,260; small black shreds at the great columns' feet |
| `0x2D` | 2 | 3 | Striped brown patches below the rims further north, 384 to 416,1184 to 1210 and 830 to 870,1184; the walls between the halls are streaked; small black squares beside the heads at 160, 336 and 912 |
| `0x2E` | 3 | 4 | Western side wall 48 to 64,0 to 100 smeared upright |
| `0x2F` | 2 | 3 | Straight upper edges where the wood has no edge in the drawing, 0 to 80,370 and 976 to 1040,625; a scrap of leaves at 816,590; rocks in the north 590 to 690,0 to 100 stretched |
| `0x30` | 3 | 3 | Northern wall of both cabins stands in two to four depths, 450 to 540,430 to 500 and 720 to 1000,384 to 470 (that alone keeps it from a 4); pier of rock 272 to 336,140 to 240 striped |
| `0x31` | 3 | 4 | Houses are cuboids with ledges that run round the corner, awnings hang free, the pavement has a curb; both ends, the middle and the cinema looked at |
| `0x32` | 3 | 4 | The same houses; six places looked at. Hard step where the lamps' light ends on both pillars |
| `0x33` | 4 | – | Leaves in the south-western corner pulled into slanting streaks, 15 to 90,150 to 230 |
| `0x34` | 3 | 4 | No line: Boy at 134,286 seen down to the waist now, cured in the code (2D: to the knees); one place looked at |
| `0x35` | 3 | 4 | Hide on its frame leans to one side, 505 and 880,140; walls elsewhere still in two halves 12 px apart, no slit seen |
| `0x36` | 3 | 4 | Purple flower 232,344 with a few upright stripes; mirrored rows of small leaf tips past the western border, x below 0,150 to 230 (code: border) |
| `0x37` | 3 | 4 | Hard square edges of light on the leaves, 540,1850 (code: light on leaves far below); column 703,1420 to 1500 upright now |
| `0x38` | 3 | 3 | Upper slopes of bushes drawn out into stripes, 330 to 390,900 to 940; dark leaves hide more than in 2D. Seen in an empty copy, 3 places |
| `0x39` | 3 | 3 | Sky fault cured by two lines. Western side of the clock tower still a black board, 496,330 to 430: nothing is drawn there between the described front and the wall (code or shape: the tower needs a side) |
| `0x3A` | 3 | 3 | No line tried: the room is described. The doorway in the western wall is a slanting opening whose jamb and floor do not meet, 16 to 48,128 to 260: BG2 rises there by the rule, BG1 by the shape (cure in the shape: say BG2 at 16 to 48,128 to 192) |
| `0x3B` | 2 | 3 | Orange spikes where BG1's shore steps down a cell, 1040,1312 1136,1280 1184,1264 733,1300 (code: not two sheets at one height, 2 px between them change nothing); lower half of sides of the plateau is one flat dark slab, 528,900 and 912,130 (code) |
| `0x3C` | 2 | 4 | Walls beside the lava channel lie back as slopes and step where the front begins, 1632 to 1664,500 to 600 and 1712,500 to 600; tops of the walls end in steps against the black. Seen in an empty copy of the room (the scene holds the camera), 11 places |
| `0x3D` | 3 | 4 | Plain green patch in the front of one channel, 944 to 992,488; a few narrow slits left where a round pipe or a dark bolt meets the front, 1040 and 1185,904, 636,1048 |
| `0x3E` | 3 | 3 | No line helps. Blue part of both jets drawn as dark water in torn scraps with a black square behind it, 1118 to 1136,240 to 270 and 1456 to 1472,272 to 300 (code: water and colour sums where BG2 alone is water in the air); foe at 1295,150 cut by the side of the wall |
| `0x3F` | 4 | – | Lava glares, girl and pipes burnt orange by it; little black hooks hang over the shore at 45,145 |
| `0x40` | 2 | 4 | Leaves behind the middle peaks end in a straight upper edge, 224 to 288,112 (seen from the south); water veils the feet of the rocks; rings at 123,374 and 274,339 (code) |
| `0x41` | 3 | 3 | No line possible, not looked at anew: the dark leaves hang at one height for the whole room (kCanopy) and hide by parallax what 2D shows, pod's lid 488,163, gourd 492,519; stepped light streak 680,450 to 520 |
| `0x42` | 3 | 4 | Thin black and red scraps on the floor east of the heaters by the western wall, 66,250 66,360; small steps along the outer edge of the great machine's pipes, 640,128 to 160 (4 px nodes); wires bend at walls (code) |
| `0x43` | 3 | 4 | No line: pipe at 730,130 cured in the code, seen; dark bent bands in the paint of both side walls, 16 and 768,130 to 280 (code: side paint) |
| `0x44` | 3 | 4 | Loose rim west of the way out, 480 to 544,224 to 232; other halls seen at 230,446 only |
| `0x45` | 3 | 4 | A faint upright edge in the light at 160,300 to 440, seen from 104,404 |
| `0x46` | 2 | 4 | The bushes end in a straight cut at 352,700 to 816 and have combed right edges; lift hall and corridor in the north not looked at |
| `0x47` | 4 | – | Pitch-black cut-outs and one blue-lit box in the southern consoles, 614,559 and 772,571; hardly seen in the dark |
| `0x48` | 3 | 4 | The plates at 0 and 1760,384 (the program takes 24 blocks a room); thin dashed white lines beside some legs, 620,380 and 1130,1060; the same in the shape: the outline of a leg must not hold the plate of the leg behind it |
| `0x49` | 3 | 4 | Black wedge east of the first machine, 336 to 345,350 to 390; two black slots between pipes at 730,460 |
| `0x4A` | 2 | 4 | A thin black seam where the room is mirrored past its border, x 0 and x 320; walls lie level there, no depth |
| `0x4B` | 2 | 3 | Black slot between the block and the rock before it, 160,1424 to 1480; the side is still flat |
| `0x4C` | 2 | 3 | Small shards of the wall at their feet, 20 to 48,60 to 140 and 160 to 250 (shape); dark blue square in the wall behind the jets, 304 to 318,336 to 366 and 448 to 478 (code) |
| `0x4D` | 3 | – | Side curtains are kinked striped boards, the western one broken in two, 0 to 30,90 to 130; torches flood the hall orange |
| `0x4E` | 2 | 3 | The slanting edges of all walls fray, everywhere, worst 180,440 and 300,1040 (shape); masonry spots at the feet of some, 96,1090 |
| `0x4F` | 2 | 3 | Dark box in the ledge, 384 to 400,320 to 352 (one trial, worse); grey band along the rim when seen from the north, 200 to 448,140; stretched rock where the ravine meets the western wall, 192,100 to 140 |
| `0x51` | 3 | 3 | Those slashes, 290 to 310,60 to 110 at every hut; pale upright planks where the wall steps down a cell, 48 and 208,110 to 150 at every hut; black scratch under some windows, 100 to 140,88 |
| `0x52` | 3 | – | Eastern peak is broken into hovering blocks with a black hole, 265 to 300,90 to 170; pale slabs hang in the sky at the western border |
| `0x54` | 3 | – | Foot of the rainbow tube is a scrap picture of machinery, 382,580; outer pillars broken above the foot, 28,680 and 925,185 |
| `0x55` | 3 | – | Spiked rail breaks at the fence corners, first spans lie slanting on the floor, 15,155 and 1172,1126; lamps' gold on the canal has hard upright edges |
| `0x56` | 3 | – | Corner of the bronze floor plate torn off, stands apart as a dark box, 1405,250; rail spans lie slanting over a black wedge, 0 to 25,892 |
| `0x57` | 4 | – | Torch beside the free-standing gate hangs loose in the air, 1080,714; short gap in the rail at the gate's roof, 990,430 |
| `0x58` | 2 | 4 | Idol hangs before its wall, the way out is whole and has its four torches. Tiny black remnants beside the upper two |
| `0x59` | 2 | 2 | Hollow boxes at the western border gone, the path there is one level (seen from 2,306 and 30,370). Worst fault open (code): brown boards with sand painted on them for the sides of the rims, 48 to 72,784 to 850 and 656 to 672,1008 to 1090; splinters 600,1100 and black points 60,960 not cured |
| `0x5A` | 3 | – | Fringe of hanging teeth along the eastern side of the upper cliff, 70 to 95,40 to 110; sand patch shredded into dark slivers, 0 to 25,205 |
| `0x5B` | 3 | – | Sunlight makes burnt patches with hard stepped edges, 660 to 690,460 to 520; two dark ledges cross the flat rock, 325 to 430,112 |
| `0x5C` | 3 | – | Bare earth path breaks into dark squares with ruler edges wherever light falls on it, 225 to 257,195 to 225 and 224 to 242,355 to 394 (**the dark squares are cured since**, not rated again) |
| `0x5D` | 2 | 2 | The long side walls are dark masonry like the southern front, no more planks of wood. Worst fault open (code): battlement paint and a grey plate on the walls' inner sides at the southern way out, 80 to 96 and 224 to 240,560 to 640; tree tubs at 60 and 270,400 have a torn hind edge |
| `0x5E` | 2 | 3 | One board past the eastern border, 370,20 to 200 (seen from 266,190); thin slivers at the walls' feet, 16 to 40,470 to 520 and 32,700 to 780; the banisters' feet are painted twice, 150 and 200,320; the scraps in the stairwell not touched |
| `0x5F` | 3 | – | Light falls in hard stepped squares on the black beside the walls, 75 to 105,810 to 880 and 95 to 175,495 to 520 (**the light squares are cured since**, not rated again) |
| `0x60` | 3 | – | Warm light on the back wall ends in a hard upright edge at 135,20 to 80; black slit in it at 214,40 to 90 |
| `0x62` | 3 | – | Roofs of the outer wagons 95 to 160 and 560 to 690,30 to 115 torn open into fans; seen only when the camera stands high |
| `0x63` | 3 | – | Both side walls run past the room's south end as wooden spears, about 545 and 675,300 to 345 |
| `0x64` | 2 | 3 | Looked at again, nothing changed: the "holes" are the shadows painted beside the pyramids. Left: the side walls in the west and east are streaked and nearly black |
| `0x65` | 3 | – | Water full of dark and pale squares with hard steps, 1220 to 1270,850 to 930, 1100 to 1200,1520 to 1578; milky, 2D near black |
| `0x66` | 3 | – | Leaves on the southern slope 180 to 300,530 to 580 pulled into streaks and yellow shards; damage digits torn at 118,558 |
| `0x67` | 2 | – | Claw 610 to 800,545 to 715 cut into jumping slats; thorn hedges 150 to 240,150 to 220, 390 to 465,215 to 300 in pieces |
| `0x68` | 2 | 4 | The whole ship is a model; looked at from the deck, the beach, both cliffs, the yard and the crow's nest. The lift's chain is bent when one stands inside the western cliff |
| `0x69` | 3 | – | Upper terrace 560 to 700,100 to 145: moss strips and dark stair-shaped teeth in the paving; root blade stands at 625,660 to 760 |
| `0x6B` | 2 | 3 | Both ridges beside the path lie level, only free boulders stand; no folds and wedges. One brown square under the edge of the western crown, 16 to 32,288 |
| `0x6C` | 4 | – | A square of paler grass stands up at 200 to 215,195 to 210 |
| `0x6D` | 2 | 4 | Boss whole from three places; its shell is one trunk, no water between the parts |
| `0x6E` | 3 | – | Black squares behind the heads of the armours at the great pillar, 322 and 390,765; torches bleached to white blots |
| `0x6F` | 3 | – | Flames of the wall torches float over the carpet, 15 pixels beside their holders: 38 and 442,165, 38 and 442,310 |
| `0x70` | 3 | – | Tower beside the bridges, 450 to 500,340 to 440: battlement falls in pieces onto the wall, its corner stones fanned out |
| `0x71` | 2 | 3 | Free pillars are solid up to their black tops, the carpet goes on behind them. Not touched: boards at 560 to 610,440 to 540 with black slits, spikes beside the stairs 1850,720 |
| `0x72` | 2 | 3 | Tops of the corridor pillars stand at their height, no scraps of carpet under the torches. Left: a dark patch with a toothed edge on the floor at 430 to 458,560 to 640 |
| `0x73` | 3 | – | Red pipe above the grating 1390,130 torn to stumps; dark bars over the brick above gratings 280,60 and 1744,320 |
| `0x74` | 2 | 3 | Looked at again: as bright as 2D. A veil of mist over cages and skulls; barrels at 640,520 not seen from the two places looked at |
| `0x75` | 3 | – | Both red pipes break off in a black arc above the parapet at 185,440 and 325,440; wall candles 184,95 and 275,135 sit in black notches |
| `0x76` | 3 | – | Tree crowns cut by straight edges, 560,600 to 660 and 530,620 to 660, squares of hedge beside them; turf plates on the rock 705,730 |
| `0x77` | 3 | – | Second pair of stage curtains 85 and 390,60 to 170 torn into dark strips; red spikes in the black at 95,370 |
| `0x78` | 2 | 3 | Fire upright, shelf and window flat. Curtains beside the bay lean outwards; window scraps in the dark at 130 and 360,480 not touched |
| `0x79` | 2 | 3 | Looked at again: slime is slime, paler than in 2D and without its scales; the room is 75 % as bright; the Boy stands in it to the waist |
| `0x7A` | 2 | 3 | Looked at again: fall and slab right. Slime paler than in 2D; paint of the eastern rock streaked beside the stairs, 250,60 to 160 |
| `0x7B` | 2 | 4 | Crate at 48 to 72,325 split along its edge; ivy in the east lies flat, 1560,500 |
| `0x7C` | 2 | 4 | Points of roofs that begin on the last rows stand alone in the dark, 440 and 1120,945; rails of the stairs taper at their feet, 1530,600 and 490,430 |
| `0x7D` | 2 | – | Pale slabs of wall stand free as spikes: 1235,40 to 130, 1035,480, 100,1090, 420,770 to 850; white splinters at the table 60,930 to 1000 |
| `0x7E` | 2 | 3 | Gratings lie on their walls once. Left: machines in the acid too dark, the pipe at 335,160, narrow grey plates beside the walls at 1216 and 1376,350 |
