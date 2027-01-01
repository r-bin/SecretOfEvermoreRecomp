# Which drawing has which body

Written by `tools/renderer/tiles.mts index` from `mesh` in each thing's file. **Ask here before you build a shape: what the same graphics draw gets the same body, from the same program, in every room.**

| Drawing | Body | Program | Has it in | Draws it, without that body yet |
|---|---|---|---|---|
| [common/barrel](common/barrel.json) | a round barrel, 15 high | `tools/renderer/rooms/furnish.mts` | 0F 60 71 72 | 0C 14 30 32 37 47 5E 68 74 7B 7C 7D |
| [common/crate](common/crate.json) | a box standing corner forward, 16 high | `tools/renderer/rooms/furnish.mts` | 0F 60 71 | 0C 14 30 32 37 46 47 5E 63 68 74 7B 7C 7D |
| [common/fallen-stones](common/fallen-stones.json) | a little picture that stands | `tools/renderer/rooms/furnish.mts` | 0E 0F | 03 0D 11 14 23 24 28 29 2A 2C 2D 32 5D 5E 6E 6F 71 72 75 |
| [common/food-and-drink](common/food-and-drink.json) | a little picture that stands on the table | `tools/renderer/rooms/furnish.mts` | 0E 0F 6F 71 | 7D |
| [common/lying-barrel](common/lying-barrel.json) | a barrel on its side, single or piled | `tools/renderer/rooms/furnish.mts` | 60 71 72 | 30 32 47 68 6F 74 77 7B 7C 7D |
| [keep/banner](keep/banner.json) | a cloth with folds, before its wall | `tools/renderer/rooms/furnish.mts` | 0F | 0D 11 4E 62 6E 71 72 78 |
| [keep/bookcase](keep/bookcase.json) | a case 16 deep, 16 high for each row of books | `tools/renderer/rooms/furnish.mts` | 0F 72 | 11 14 71 77 78 7D |
| [keep/candlestick](keep/candlestick.json) | an upright cut-out; the foot a southern wall hides comes from a whole one in the room | `tools/renderer/rooms/furnish.mts` | 0E 6F | 0F 10 11 14 60 71 72 77 78 7D |
| [keep/laid-table](keep/laid-table.json) | a table 16 high under its cloth | `tools/renderer/rooms/furnish.mts` | 6F 71 | 0E |
| [keep/padded-chair](keep/padded-chair.json) | a seat 8 high, its back to 24 | `tools/renderer/rooms/furnish.mts` | 0E 6F 71 72 | 74 |
| [keep/plain-chair](keep/plain-chair.json) | a seat 8 high, its back to 24 | `tools/renderer/rooms/furnish.mts` | 0F 71 | 14 63 77 7D |
| [keep/plank-table](keep/plank-table.json) | a table 16 high on legs | `tools/renderer/rooms/furnish.mts` | 0E 0F 71 | 11 14 39 45 63 6E 6F 74 77 78 7B 7C 7D |
| [keep/rubble](keep/rubble.json) | a mound, each dot where it is drawn | `tools/renderer/rooms/furnish.mts` | 0E 0F | 03 0D 11 14 24 27 28 29 2A 2C 2D 5D 5E 6E 6F 71 72 74 75 |
| [keep/side-door](keep/side-door.json) | the ledge flat on the black top of the walls, over the middle of its door | `tools/renderer/rooms/furnish.mts` | 0E 0F 6F 71 72 | 0D 11 14 5E 60 6E 77 78 |
| [keep/stone-chair](keep/stone-chair.json) | a throne, 32 high | `tools/renderer/rooms/furnish.mts` | 0E 6F | 11 78 |
| [keep/suit-of-armour](keep/suit-of-armour.json) | an upright cut-out; what a southern wall hides comes from a whole one in the room | `tools/renderer/rooms/furnish.mts` | 0F | 0D 0E 10 11 6E 71 78 |
| [nobilia/seated-beast](nobilia/seated-beast.json) | a model | `tools/renderer/models/stone-dog.mts` | 08 09 36 |  |
| [nobilia/seated-beast-bursting](nobilia/seated-beast-bursting.json) | a model | `tools/renderer/models/stone-dog.mts` | 08 09 36 |  |
| [nobilia/wall-support](nobilia/wall-support.json) | a support 96 high | `tools/renderer/rooms/supports.mts` | all that draw it |  |
| [works/sewer-wall](works/sewer-wall.json) | a wall 24 high, its sides 24 wide | `tools/renderer/rooms/sloped-walls.mts` | all that draw it |  |
| [works/sewer-wall-side](works/sewer-wall-side.json) | the side of works/sewer-wall | `tools/renderer/rooms/sloped-walls.mts` | all that draw it |  |
| [works/sewer-wall-top](works/sewer-wall-top.json) | the top of works/sewer-wall | `tools/renderer/rooms/sloped-walls.mts` | all that draw it |  |
