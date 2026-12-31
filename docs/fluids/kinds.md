# The fluids of Evermore, kind by kind

Which liquids there are, where, what each has to do, which tiles and creatures belong to it, and what cold does to it. How good ours are and how a 10 looks: [target.md](target.md).

Counted 2026-12-31 over all rooms in their first state: every cell whose graphic the book of tiles ([3d/tiles/](../3d/tiles/README.md)) calls a liquid. *Open* is how many of the cells one can walk on or partly on.
A room's own number of cells says how much of it is liquid, not how much one sees. Not in the count: what a script changes later, and water nobody described yet (`0x66` has some).

## 1. The kinds

| # | Kind | Rooms (most first) | Cells / open | Tiles (`docs/3d/tiles/`) |
|---|---|---|---|---|
| 1 | **River, lake**: clear, blue, a bright shelf along the bank and dark depth | `4B` `06` `6D`(green) `40` `1F` `2F` `53` `5A` `07` `05` `6B` `68` `4F` `04` `21` | 5156 / 719 | `coast/blue-water`, `blue-river`, `lake-edge`, `sand-shore`, `cave/river-shore` |
| 2 | **Coast**: the same tiles, but the sea; tide and surf | `04` `05` `4F` `68` | in 1 and 3 | the same, `coast/bright-current` |
| 3 | **Current**: a second, brighter layer with a torn rim that runs over 1 | `07` `53` `68` `05` `4F` `06` `21` | 523 / 97 | `coast/bright-current`, `river-foam` |
| 4 | **Waterfall**: brink, sheet, foot, spray | `6A` `6B` `53` `21` `74` | 1209 / 1120 | `coast/waterfall`, `rainbow` |
| 5 | **Pool, moat**: still, dark blue, between walls of stone | `0B` `08` `09` `4C` `1C`, the oasis of `1B` | 949 / 65 | `nobilia/moat`, `pool-rim`, `moat-steps` |
| 6 | **Fountain**: a jet that opens like a mushroom; jets out of a wall | `0B` `4C` | 66 / 1 | `nobilia/fountain`, `water-jet` |
| 7 | **Canal**: nearly black, stones one steps on | `55` | 259 / 45 | `antique/canal`, `stepping-stones`, `common/water-rings` |
| 8 | **Shaft**: green and dark below a grating | `6D` | in 1 | the river's tiles in a green palette |
| 9 | **Swamp**: black-green, leaves and lilies on it | `65` `01` `66` | 412 / 32, leaves 1865 / 26 | `swamp/water`, `floating-leaves`, `lily-pads`, `stepping-pad`, `sedge-bank`, `scaled-hump` |
| 10 | **Tar**: black, thick, shiny | `67` `16` | 5283 / 197 with 11 | `swamp/tar`, `ridged-egg`, `common/bubble` |
| 11 | **Lava**: the *same two graphics* as tar in another palette | `3B` `3F` `3C` `52`, below the pipes of `3D` | with 10 | `volcano/lava`, `glowing-crust`, `scorched-bank`, `sinking-boulder` |
| 12 | **Water in pipes**: rushes, carries the Boy along | `3D` `3E` `74` | 1610 / 1584 with 13 | `works/pipe-water`, `pipe-outfall`, `half-pipe`, `pipe-basin` |
| 13 | **Slime**: opaque, green, in pipes and out of drains | `79` `12` `7A` | 944 / 0 (drains) | `works/slime-spout`, `pipe-water` |
| 14 | **World map**: sea with a surf, rivers, lakes, two palace pools, the bog | the flights | – | Mode 7; the blues of CGRAM 104-106 and 109-111 take turns |

Small: tubs (`63` `7D`), the well of `6C` (a dark hollow, one sees no water), puddles of rain.

**No liquid, though one might think so.** *Quicksand* (`59`): nineteen funnels in dry sand that open and close (`desert/sand-pit`). It is sand, needs grains that slide, no surface and no shine. The glass tubes of `27` `48`.

**Water is no fact of a room but of a tile.** `40` and `5A` count as *swamp* for the weather and have clear blue water; `6D` has the river's tiles and is green; `3B` has the tar's tiles and is lava. So: **the tile says what kind
it is, the palette in CGRAM what colour, the collision word where it runs.** Never the room's biome.

## 2. What each has to do

*Mirror*: how much of the things north of it one sees in it. *What 2D shows in it*: looked at in the game's own picture, and **the whole of what may be seen in ours** (the owner: no invented tiles under water; what 2D shows must stay). Flat means: one level surface; it never becomes a mesh with hills, only its light tells of waves.

| Kind | Flat? | Mirror | What 2D shows in it | On it | Current | When somebody touches it |
|---|---|---|---|---|---|---|
| River, lake | yes | half, torn by waves | bright even shelf by the bank, dark depth with small crescents; the sunken cliff (`06` `2F`); mirror images of the pillars, painted (`07`) | a few crests, rare glints | along the bed, slow; 3 is its fast middle | a ring and a wake that the current carries off |
| Coast | yes, its rim moves | weak | the same shelf and crescents, no sand | swell towards the shore, foam that breaks up | none, but in and out | a ring; foam gives way |
| World sea | yes | the sky only | not looked at | swell far out, surf at every shore | none | – |
| Waterfall | no: a sheet | none | white-blue grain; rock through the thin strip at its left; dots of foam at its foot (`21`) | strands, clumps, spray at the foot | down, faster the lower | whoever stands in it parts it |
| Pool, moat | yes | strong and whole | a dark net of tiny waves, nothing below it | lily pads, petals | none | clear rings that come back from the rim |
| Fountain | jet: a body; basin: rings | weak in the basin | – | drops | up and out | the jet bends round a body |
| Canal | yes | the clearest of all | the blocks of the wall going down, then black | the light of torches as long streaks | none | slow wide rings; a stone going under leaves a splash |
| Shaft | yes | dim, bars and boss | black patches on green, no ground | daylight as one patch | none | thick rings, tentacles leave a wake |
| Swamp | yes | dim, dark things only | one black-green, thin rings, the bridge's shadow | duckweed, leaves, lilies that rock | hardly | the leaves open and close again behind him |
| Tar | nearly: slow folds | strong but oily | one flat black, a few bubbles | domes that swell and burst | creeps | a dent that closes slowly, no ring |
| Lava | nearly | none: it *gives* light | one flat orange, a few bubbles | skin that cools at the rim, tears and sinks; blisters | creeps | a scorch, sparks |
| Pipe | yes, round bed | torn, hardly any | the metal, and the legs of whoever wades | long streaks, foam at joints | as fast as it carries him (2 px a frame), round corners | a bow wave |
| Slime | yes, a little arched | none, a wet shine | the metal and the legs, half through it | lumps, thick streaks | half the pipe's speed | strings that close |

## 3. Which creatures

From the rooms' enter scripts (first visit; a `×` is how many stand in the script, not how many one meets). None of them reacts to a liquid today except by our rings and wet legs ([renderer/water.md](../renderer/water.md) §2).

| Kind | Who lives in it or at it | What the liquid should do for them |
|---|---|---|
| Swamp | Frippo ×35 (`65`) ×7 (`66`), Mosquito, Carniflower, Widowmaker; Salabog, the swamp's boss | hop: splash and ring where it lands; the boss pushes a bow wave |
| Tar | Tar Skull ×7 (`67`) ×6 (`16`), Maggot ×21, ×13 | the skull comes out of a dome of tar, strings run off it, the hole closes slowly |
| Lava | Viper ×14 and its commander (`3B`), Fire Eyes, Magmar (`3F`) | lit from below while near the rim; Magmar's shafts have a white-hot collar where they dip in |
| Pipes | Mosquito ×8 (`3D`) ×5 (`3E`) | nothing: they fly |
| Slime | Blue Goo ×16 (`12`) ×5 (`40`), Rat ×19, ×16 | goo leaves a wet trail, the same shine as the liquid |
| Shaft | Aquagoth, Tentacle ×4 | each tentacle: a collar of foam, a ring when it strikes; calm between |
| River in the cave | Oglin ×31, Rat ×12, Bone Buzzard ×8 (`4B`) | only a mirror image by torchlight |
| Canal | Son of Set, Bone Buzzard, Mummy Cat (`55`) | a mirror image: here one sees who comes |
| Coast, river | Rogue, Mad Monk, Sand Spider, Son of Set | wade, mirror |
| Falls | Mad Monk ×2, Mosquito (`6B`) | – |

**Ours, that nobody can touch** (`src/soe_maps3d_fauna.c`): dragonflies at swamp and coast, gnats over the swamp. Nothing more is planned: no fish, no
shapes below the surface; the game shows none.

## 4. Weather and cold

**Later.** The owner, 2026-12-31: snow comes from the snowy weather only, and ice waits until the picture itself is 10 of 10. The columns on rain and wind count now, the one on cold is a store of ideas.

What there is: rain makes rings, wind raises waves, fronts take the mirror's sky. **Snow does nothing at all to a liquid** (`Water, lava: none` in [weather.md](../renderer/weather.md) §2a).

**Where snow meets a liquid.** By itself it falls round the castles only, and of those rooms only `7A` has one: slime. The lake of `40` and the woods get none unless the player sets *Weather: snow*, then everything has it.

| Kind | Rain | Wind | Cold and snow |
|---|---|---|---|
| River, lake | rings, dull mirror | longer crests | flakes melt with a dot of a ring; a rim of ice where nothing runs (at most 8 px), open in the middle and round whoever wades |
| Coast, current, fall, pipe | rings lost in the waves | higher swell | never freezes; the fall gets icicles at its sides, breath of mist |
| Pool, moat, fountain | the best rings of the game | ripples only in open courts | thin clear ice from the rim, snow on it; breaks into plates where somebody walks, closes again |
| Canal, shaft, sewers | none: indoors | none | none |
| Swamp | rings between the leaves | leaves drift | slush, snow on lilies and leaves; the black water stays open |
| Tar | drops lie on it as beads | none | snow lies on it a while, goes grey and sinks |
| Lava | steam, one short puff a drop | bends the sparks | never lies; flakes are gone a hand above it |
| Slime (`7A`) | thins at the rim | none | steams: it is warm; the snow beside it has a melted, green edge |
| World sea | grey, no sun in it | whitecaps | grey-blue |

Ice is a liquid that stands still: the same map of distances to the shore, one number for how cold it is, nothing that has to be drawn by hand.
