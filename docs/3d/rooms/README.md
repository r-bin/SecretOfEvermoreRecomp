# The rooms, one folder each

Written by `tools/renderer/rooms/pages.mts`; what to change is in the folders. Each has two files:

- **`README.md`**: what the place is, what shape it has, what to look out for. In our own words, no pictures and nothing copied from the game.
- **`room.json`**: what can be checked: its biome and tags, where its walls end (`walls`, pixels above the room's zero), its floors, what stands in it (`widgets`, with their states and their place
  `[x, y, wide, high]` in the game's picture; `wall`: set into a wall, as a door is), what adorns it, `parts` where the mod takes a thing for the wrong part, `except` for a rule that does not hold there, with the reason.

What a biome and a tag ask for: [biomes.md](../biomes.md). The room as one picture with its measures: `node tools/renderer/rooms/card.mts <room>`. What is wrong with it: `node tools/renderer/review.mts <room>`.

[indoor](../biomes.md#indoor) 48 · [cave](../biomes.md#cave) 9 · [volcano](../biomes.md#volcano) 5 · [jungle](../biomes.md#jungle) 10 · [forest](../biomes.md#forest) 9 · [swamp](../biomes.md#swamp) 5 · [desert](../biomes.md#desert) 4 · [coast](../biomes.md#coast) 3 · [town](../biomes.md#town) 20 · [garden](../biomes.md#garden) 3 · [scaffold](../biomes.md#scaffold) 5 · [picture](../biomes.md#picture) 5 · [test](../biomes.md#test) 1

| Room | What it is | Biome | Tags | Walls | Floors |
|---|---|---|---|---|---|
| [`00`](00/README.md) | Station: a hall of floor hatches between two lifting beams | indoor | hall beam | 96 | 0 |
| [`01`](01/README.md) | Swamp: a hut on stilts and grass islets | swamp | water bridge hut |  | 0 |
| [`02`](02/README.md) | The mansion’s front, years before | town | stairs garden night | 516 350 | 0 64 |
| [`03`](03/README.md) | The mansion’s front, years later | town | stairs garden | 506 350 | 0 64 |
| [`04`](04/README.md) | A paved place above the sea, with a launch ring | coast | cliffs water canopy ring | 128 95 | 0 |
| [`05`](05/README.md) | Autumn undergrowth between a ravine and the sea | forest | pit water |  | 0 |
| [`06`](06/README.md) | A great stepped pyramid in a lake | desert | water stairs storeys cliffs | 96 176 | 0 100 176 |
| [`07`](07/README.md) | A river between a wood and grey rock | forest | water cliffs bridge | 48 | 0 |
| [`08`](08/README.md) | City square: a statue in a moat | town | water columns storeys | 96 74 44 | 0 |
| [`09`](09/README.md) | The same square in a scene | town | water scene flat |  | 0 |
| [`0A`](0a/README.md) | The market | town |  | 96 72 | 0 |
| [`0B`](0b/README.md) | The palace’s front with two pools | town | water columns bridge | 158 144 240 | 0 16 -8 |
| [`0C`](0c/README.md) | An inn and a store, two houses on one map | indoor | several windows | 64 | 0 |
| [`0D`](0d/README.md) | Castle: a stair shaft and a ruined hall | indoor | several stairs storeys columns | 224 128 96 | 0 64 92 128 |
| [`0E`](0e/README.md) | Castle: the dining hall | indoor | hall stairs windows | 160 | 0 32 |
| [`0F`](0f/README.md) | Castle: a corridor with six pillars and its chambers | indoor | hall columns several | 88 | 0 |
| [`10`](10/README.md) | Castle: the council hall | indoor | hall windows scene | 158 175 | 0 |
| [`11`](11/README.md) | Castle: the entrance hall on four levels | indoor | hall stairs storeys windows columns | 324 110 | 0 44 80 152 |
| [`12`](12/README.md) | Sewers: dry red pipes between stone blocks | indoor | maze pipes | 24 72 96 | 0 -12 |
| [`13`](13/README.md) | A clearing before the sewers | forest | cliffs stairs pipes night storeys | 46 130 | 0 48 |
| [`14`](14/README.md) | A workshop above the roofs | indoor | hall stairs storeys pipes machines windows | 230 196 | 52 88 |
| [`15`](15/README.md) | The makers’ test map | test | flat |  | 0 |
| [`16`](16/README.md) | A field of bones above a chasm | scaffold | pit bones | 160 | 160 |
| [`17`](17/README.md) | Bone galleries in three storeys | scaffold | storeys bones pit |  | 40 0 -40 |
| [`18`](18/README.md) | The lair of the great insect | cave | boss bones pit | 174 238 | 0 |
| [`19`](19/README.md) | A hedge maze on a rock | garden | maze cliffs bridge | 22 | 0 |
| [`1A`](1a/README.md) | A wooden stair tower at night | scaffold | stairs storeys night tower |  | 0 192 248 376 432 488 624 |
| [`1B`](1b/README.md) | The endless desert | desert | endless | 94 76 | 0 8 |
| [`1C`](1c/README.md) | A court with a colonnade and a fountain | town | columns water | 56 128 | 0 |
| [`1D`](1d/README.md) | The arena | town | pit columns boss | 298 40 | 0 |
| [`1E`](1e/README.md) | A brick holding room and a hidden chamber | indoor | several | 80 | 0 |
| [`1F`](1f/README.md) | A bridge over a gorge | forest | water cliffs bridge | 95 48 | 0 |
| [`20`](20/README.md) | A clearing in the dark wood | forest | canopy | 94 46 | 0 |
| [`21`](21/README.md) | A cave beside a waterfall | forest | cliffs water cave canopy | 142 | 0 |
| [`22`](22/README.md) | The wood as a kit of pieces | forest | maze canopy several | 150 119 83 | 0 |
| [`23`](23/README.md) | Temple ruins: cells with torches | indoor | maze columns | 112 96 64 | 0 16 |
| [`24`](24/README.md) | Temple ruins: two halves above a chasm | indoor | maze stairs storeys columns pit | 216 248 | 152 |
| [`25`](25/README.md) | The village | jungle | canopy hut stairs storeys cliffs night | 128 80 48 32 | 0 32 48 80 |
| [`26`](26/README.md) | A small clearing with three gourds | jungle | canopy |  | 0 |
| [`27`](27/README.md) | The bone yard | jungle | canopy pit bones |  | 0 |
| [`28`](28/README.md) | Temple ruins: hall of skulls | indoor | maze columns stairs storeys pit | 80 112 128 368 | 0 32 48 |
| [`29`](29/README.md) | Temple ruins: a hall round a shaft | indoor | hall columns pit | 98 114 88 34 | 24 34 |
| [`2A`](2a/README.md) | Temple ruins: a hall with four towers in pits | indoor | hall columns stairs storeys pit | 144 48 8 | 0 16 |
| [`2B`](2b/README.md) | The temple’s front | town | stairs columns storeys | 128 45 | 0 16 32 48 64 |
| [`2C`](2c/README.md) | Temple ruins: the hall of four great columns | indoor | hall columns | 128 | 0 |
| [`2D`](2d/README.md) | Temple ruins: the great maze | indoor | maze columns stairs storeys pit | 64 98 130 162 210 226 236 245 252 254 263 | 0 16 34 98 162 172 181 188 190 199 |
| [`2E`](2e/README.md) | A cave with a stone face | cave |  | 94 | 0 |
| [`2F`](2f/README.md) | A camp at a river in autumn | forest | water cliffs canopy bridge camp | 96 | 0 |
| [`30`](30/README.md) | Three caves and two cabins | cave | several | 96 64 | 0 |
| [`31`](31/README.md) | The street of the first scene | town | scene night canopy | 146 104 132 | 0 |
| [`32`](32/README.md) | The same street years later | town | scene | 132 96 | 4 |
| [`33`](33/README.md) | A hut in the jungle | jungle | canopy hut night |  | 0 |
| [`34`](34/README.md) | Inside the hut | indoor | hut | 76 | 0 |
| [`35`](35/README.md) | Five small caves | cave | several maze | 46 | 0 |
| [`36`](36/README.md) | The first clearing, with a launch ring | jungle | canopy ring |  | 0 |
| [`37`](37/README.md) | Three towers of planks, ropes and scrap in the sky | scaffold | storeys tower stairs | 128 | 0 80 208 336 464 592 720 848 960 1104 1216 1360 1488 1616 |
| [`38`](38/README.md) | The jungle’s maze of thickets | jungle | canopy maze |  | 0 |
| [`39`](39/README.md) | A castle’s roof terrace with a clock tower | town | tower bridge ring parallax | 404 338 | 0 |
| [`3A`](3a/README.md) | A court with a launch ring | town | ring | 92 | 0 |
| [`3B`](3b/README.md) | The volcano’s lake of lava | volcano | lava cliffs stairs storeys | 112 48 | 0 48 |
| [`3C`](3c/README.md) | Caves of the volcano | volcano | cave several lava maze | 78 94 62 | 0 |
| [`3D`](3d/README.md) | Green pipes above the lava | volcano | pipes maze lava | 48 65 | 40 48 |
| [`3E`](3e/README.md) | Four caves with pipes | volcano | cave several pipes | 60 | 0 -8 |
| [`3F`](3f/README.md) | The pipe creature’s cave | volcano | cave boss pipes lava | 72 | 24 |
| [`40`](40/README.md) | A crossing between cliffs | swamp | water bridge cliffs night | 46 62 80 94 | 0 |
| [`41`](41/README.md) | The jungle at the foot of a rock | jungle | canopy cliffs night | 48 96 | 0 |
| [`42`](42/README.md) | Station: the furnace hall | indoor | hall machines pipes beam | 68 | 4 |
| [`43`](43/README.md) | Station: the console room | indoor | hall machines beam | 96 | 0 |
| [`44`](44/README.md) | Station: the dark greenhouse | indoor | maze machines pipes beam dark | 96 144 | 0 |
| [`45`](45/README.md) | Station: the dark control room | indoor | hall machines beam dark | 96 | 0 |
| [`46`](46/README.md) | The laboratory | indoor | hall machines stairs beam several | 144 128 | 0 20 |
| [`47`](47/README.md) | Station: a dark store | indoor | hall machines beam dark | 96 | 0 |
| [`48`](48/README.md) | Under the dome: walkways on legs | scaffold | storeys bridge machines water | 128 176 152 | 0 128 |
| [`49`](49/README.md) | Station: the scrap yard | indoor | hall machines beam dark | 112 | 0 |
| [`4A`](4a/README.md) | Station: the arena of pipes | indoor | hall machines boss pipes dark | 94 | 0 |
| [`4B`](4b/README.md) | Caves along an underground river | cave | several water maze | 64 | 0 |
| [`4C`](4c/README.md) | The gate court with six stone beasts | town | water columns | 124 71 | 0 -12 |
| [`4D`](4d/README.md) | The throne room | indoor | hall stairs columns parallax | 120 136 | 0 24 |
| [`4E`](4e/README.md) | A long lane in the town | town |  | 92 | 0 |
| [`4F`](4f/README.md) | A ledge above the beach | coast | cliffs water storeys cave | 96 192 | 0 96 |
| [`50`](50/README.md) | The sky the Boy and the Dog fly through | picture | scene parallax |  |  |
| [`51`](51/README.md) | Inside nine huts | indoor | several hut | 64 | 0 |
| [`52`](52/README.md) | Snow mountains with a crater | picture | scene cliffs lava parallax | 60 | 0 |
| [`53`](53/README.md) | A river that carries a boat to its fall | picture | scene water cliffs | 66 | 0 -80 |
| [`54`](54/README.md) | Station: two halls with podiums | indoor | hall several stairs storeys machines pipes beam | 72 98 | 0 28 |
| [`55`](55/README.md) | Pyramid: the maze with the canal | indoor | maze columns water | 24 48 56 72 | 0 24 |
| [`56`](56/README.md) | Pyramid: the maze with the sarcophagi | indoor | maze columns | 24 48 56 72 | 0 24 |
| [`57`](57/README.md) | Pyramid: the maze with the round plates | indoor | maze several | 24 48 | 0 24 |
| [`58`](58/README.md) | Pyramid: the hall of the statues | indoor | hall boss | 48 96 | 0 |
| [`59`](59/README.md) | The canyon with sand pits | desert | cliffs storeys pit | 96 48 | 0 48 |
| [`5A`](5a/README.md) | A ledge above a river | desert | cliffs water storeys ring | 48 104 | 48 |
| [`5B`](5b/README.md) | Where the jungle ends in sand | jungle | canopy cliffs storeys | 96 48 | 0 48 |
| [`5C`](5c/README.md) | The raptors’ clearing | jungle | canopy night boss |  | 0 |
| [`5D`](5d/README.md) | The castle’s forecourt | town | columns | 96 80 144 | 0 |
| [`5E`](5e/README.md) | Castle: a hall on three floors | indoor | hall stairs storeys pit | 222 174 | 36 72 80 |
| [`5F`](5f/README.md) | A black maze with invisible walls | indoor | flat dark maze |  | 0 |
| [`60`](60/README.md) | A cellar | indoor | stairs storeys | 96 164 142 | 0 68 |
| [`61`](61/README.md) | The front of a tower of machines and the skyline of the title | picture | scene night tower machines pipes parallax |  |  |
| [`62`](62/README.md) | The fair in a walled yard | town | stairs storeys | 95 185 47 | 0 48 |
| [`63`](63/README.md) | Inside two wagons | indoor | several stairs | 64 | 0 |
| [`64`](64/README.md) | A cave with four small pyramids | cave | boss columns | 96 | 0 |
| [`65`](65/README.md) | The swamp’s maze of paths | swamp | maze bridge water |  | 0 64 |
| [`66`](66/README.md) | Where the jungle ends in the swamp | swamp | canopy water |  | 0 |
| [`67`](67/README.md) | The mire with the giant insect | swamp | cliffs storeys giant bones | 48 96 | 0 48 |
| [`68`](68/README.md) | A ship before the cliff | coast | cliffs water storeys bridge ship | 607 557 395 250 215 | 0 105 215 250 395 |
| [`69`](69/README.md) | The stepped rock temple in the jungle | jungle | cliffs storeys stairs maze | 48 95 144 192 248 304 352 376 | 0 24 48 96 144 304 |
| [`6A`](6a/README.md) | A waterfall the Boy and the Dog fall down | picture | scene water |  | 500 |
| [`6B`](6b/README.md) | Autumn rocks and a waterfall, pieces of a scene | forest | several scene water cliffs canopy | 20 48 76 156 | 0 20 26 34 40 48 64 76 156 |
| [`6C`](6c/README.md) | A garden with a well | garden | canopy water | 22 63 | 0 |
| [`6D`](6d/README.md) | The bottom of the well | cave | boss water | 176 | 12 |
| [`6E`](6e/README.md) | The bright castle: stair shaft and hall | indoor | several stairs storeys columns | 298 133 | 0 48 128 |
| [`6F`](6f/README.md) | The bright castle: the dining hall | indoor | hall stairs windows | 160 | 0 32 |
| [`70`](70/README.md) | A bridge between two castles | town | bridge storeys pit | 46 72 104 | 0 -144 |
| [`71`](71/README.md) | The bright castle: corridors and seventeen chambers | indoor | several maze columns stairs | 138 128 202 | 28 |
| [`72`](72/README.md) | The bright castle: two galleries | indoor | several hall columns windows | 178 160 | 0 12 20 |
| [`73`](73/README.md) | A black maze of brick | indoor | maze dark | 40 | 0 |
| [`74`](74/README.md) | Caves below the castle | cave | columns pipes dark stairs | 96 | 0 |
| [`75`](75/README.md) | A stair along a tall wall | indoor | stairs storeys pipes windows | 256 160 96 | 0 76 160 |
| [`76`](76/README.md) | A castle garden on a cliff | garden | canopy cliffs | 96 80 124 | 0 |
| [`77`](77/README.md) | A theatre | indoor | hall stairs columns dark | 112 56 | 0 48 |
| [`78`](78/README.md) | The bright castle: the entrance hall | indoor | hall stairs storeys windows columns | 312 202 238 | 0 44 80 152 |
| [`79`](79/README.md) | Sewers: pipes full of green slime | indoor | maze pipes water | 24 72 96 | 0 -8 |
| [`7A`](7a/README.md) | A rock ledge in the dark | cave | cliffs storeys pipes night | 98 26 56 | 0 8 20 28 |
| [`7B`](7b/README.md) | A town street on two levels | town | stairs storeys | 66 128 | 0 68 |
| [`7C`](7c/README.md) | The town below the castle | town | stairs storeys | 300 160 198 | 24 92 156 |
| [`7D`](7d/README.md) | Inside the town’s houses | indoor | several stairs windows | 56 | 0 |
| [`7E`](7e/README.md) | Station: the hydroponics hall | indoor | several machines beam pipes | 64 80 | 0 |
