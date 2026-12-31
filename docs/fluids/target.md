# How good our fluids are, and how a 10 looks

Rated 2026-12-31 by one reviewer (Claude) from still pictures of one frame in 15 rooms, the same frame in 2D, in 3D without *Fluids* and with its defaults. **The owner has not judged them.** What the kinds have to do: [kinds.md](kinds.md).

The pictures hold the game's art and stay on the machine: `out/renderer/fluids/` (`compare-1` to `4`, and `index.html`, in which the target moves).

## 1. The marks

| Kind (room) | 3D, *Fluids* off | *Fluids*, defaults | Why | Prototype |
|---|---|---|---|---|
| River (`07`) | 5 | 3 | the drawing's shelf and depth are gone; a net of light on one flat blue. *Fluids* makes the net sharper | 7 |
| Lake (`06`) | 6 | 4 | the sunken cliff is seen, good; no life on the surface; slivers of plain blue at the bank | 7 |
| Coast (`04`) | 5 | 4 | soft white blotches are no surf; nothing moves the rim | 7 |
| River (`5A`) | 3 | not looked at | the tile's waves repeat as a zigzag | – |
| Waterfall (`21`) | 4 | 4 | the game's grain, nothing falls; no churn at its foot | 6 |
| River of the scene (`53`) | 2 | not looked at | grey gravel | – |
| Pool with fountain (`0B`) | 7 | 4 | whole mirror, dim wall below: good. *Fluids* makes a swimming pool of it | 8 |
| Canal (`55`) | 7 | 3 | torchlight on black water, good. *Fluids*: blue | 8 |
| Shaft (`6D`) | 6 | 2 | too bright a green. *Fluids*: blue | 7 |
| Swamp (`01`) | 6 | 3 | mirror good, leaves are a flat carpet. *Fluids* buries both under green | 8 |
| Lake (`40`) | 6 | 1 | *Fluids* turns blue water green | – |
| Tar (`67`) | 7 | 7 | mirror and stillness right, a blurred surface | 8 |
| Lava (`3B`) | 4 | 2 | neon rings. *Fluids*: dry sandstone, and a fault, below | 8 |
| Pipes (`3D`) | 7 | 5 | current right, blurred. *Fluids*: flat blue | 7 |
| Slime (`79`) | 7 | 4 | shine and streaks right. *Fluids*: flat paint | 8 |
| Any water in snow (`40`) | 3 | – | snow falls into it without a trace | 6 |
| World sea (flights) | 6 | – | surf good; further out the tile repeats. From pictures of 2026-12-27, not taken anew | – |
| **Mean of the rows with both** | **5.9** | **3.5** | | |

**In one sentence:** Living Water does the physics well and has lost the drawing; the *Fluids* defaults put one procedural pattern over everything and lower the mark nearly everywhere. The mod is off unless the player switches it on; whoever does gets these.

## 2. Faults found on the way (not repaired)

1. **Lava over rock:** `v20` paints a brown block over the island of `3B` (776,184). `v08` and `v11` paint there as well: the cells are taken for lava. With *Fluids* off the island is whole.
2. **Blue water painted green:** seen in `40`, to be expected in `5A` by the same rule: `is_swamp` in `src/soe_maps3d_water.c` asks `M3dPlaceOf` (weather), not the tile or its colour.
3. **Green and black water painted blue:** `6D`, `55`: the presets bring their own colours and never ask CGRAM.
4. Slivers of unpainted blue along the northern bank of `06`.
5. The river of `5A` shows one wave again and again, as a zigzag, with *Fluids* off. The cause was not looked for.

## 3. Why it looks like AI

| Tell | Where | Instead |
|---|---|---|
| One Voronoi net over everything | `hd2d_lake`, `caustics` | caustics in shallow, sunlit, still water only |
| Soft blur beside sharp pixels | surf, tar, pipes | every edge of the liquid lies on the game's pixel grid, 3 dots wide |
| A gradient of a thousand blues | all water | five or six steps, the room's own from CGRAM |
| The same energy everywhere | sparkles strewn evenly | quiet areas and gusts; most of the surface does nothing |
| Bubbles and rings on a lattice, perfect circles | lava, `cmp-17` | few, each with a life: swell, stand, burst; rings that break up |
| The pattern ignores the shore | all presets | everything asks how far the bank is |
| Colour from the shader, not from the place | `55` `6D` `40` | the game's palette is the truth |

## 4. The rules of a 10

1. **The drawing leads.** Shelf, depth, sunken rock, crescent waves and colours are the game's; the shader moves them. Stopped and seen from afar it could be a tile of 1995.
2. **Light and motion are modern, the pixels are not.** Heights, mirror, distance to the shore and flow are reckoned finely; only the last step goes to the grid and to the palette's steps.
3. **Calm** (owner's rule: idyllic, never twitching). In a still picture at most a tenth of the surface is crest or glint. The picture steps 15 times a second, positions move smoothly.
4. **Everything has a cause.** A ring has somebody who made it, foam a rock or a shore, a glint a light.
5. **Each kind is known from one square of 64 pixels**, without its colour.
6. **It belongs to the room.** Wet sand behind the wave, light of the lava on the rock, a dark line where wall meets water, the mirror begins where the thing touches it.
7. **A character reads at a glance**: no halo, no crest across the face, legs dim and not gone.
8. **Fast enough:** on the CPU no more than today's Living Water. The patterns below are noise at one sample a game pixel, a ninth of the dots.

A kind has its 10 when the owner says so, seen moving in the game, not in a still.

## 5. The prototype

A WebGL shader over real frames of the lab, 13 places. Order of work for each game pixel, the same for all kinds:

| Step | What | From |
|---|---|---|
| 1 | is it liquid, which kind | the tile |
| 2 | how far is the rim, how far north does something stand | one pass over the room when it is measured |
| 3 | depth: the drawing's own bright shelf, its rim torn by noise | the art |
| 4 | height and slope: Living Water's field and a stretched, warped noise that the current carries | exists |
| 5 | a step of the ramp up or down where the slope faces the sky | CGRAM |
| 6 | mirror, moved by the slope, in the water's own colours, none on a crest | exists |
| 7 | what lies on it: foam, leaves, skin, ice | the distances of 2 |
| 8 | rim: wet sand, white line, glow on rock | the distances of 2 |

**It is no 10 yet.** Seen by its maker: a light rim still clings to people in open water (`06` `07`), because the mask was cut from pictures and not from tiles; the fall is too even; the crests of the river are a little too many; leaves of the
swamp have become crumbs and lost their pointed shape, which the game's own tiles have; the ice has too white an outline. It has no lamps on the water and knows nothing of storeys. The world sea, `53` and `5A` were not tried.

## 6. What to do, in this order

| | Work | Gain |
|---|---|---|
| 1 | the mod's defaults: water `living`, swamp and falls `vanilla`, until 2 and 3 are done; the lava mask (fault 1) | the worst marks go at once |
| 2 | one kind per liquid tile, from the book of tiles, instead of the place; colours from CGRAM | faults 2, 3 |
| 3 | the last step to grid and palette, in Living Water itself; shelf and depth back | river, lake, coast, `5A`: the most cells of the game |
| 4 | lava: skin, rim, light on rock | the volcano |
| 5 | falls and foot, `53` | the act's opening scenes |
| 6 | tide at the coast, the same surf on the world map | |
| 7 | leaves that part, tar that closes, creatures' splashes | |
| 8 | cold: ice from the rim, flakes, steam over slime | |

Presets: one good look for each kind, *Original* and *Off* beside it. Thirty styles to choose from is thirty that nobody finished.

## 7. Questions for the owner

1. Is the direction right: the game's own steps of colour, on its pixel grid?
2. May snow come to the lake `40` and the woods by itself, or only by the option?
3. May ice carry? Drawing only, it would have to break under everybody.
4. Dark shapes below the river and striders on the pool: allowed, although they are no sprites of the game?
