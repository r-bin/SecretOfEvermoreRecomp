# How good our fluids are, and how a 10 looks

Rated 2026-12-31 by one reviewer (Claude) from still pictures of one frame in 15 rooms, the same frame in 2D, in 3D without *Fluids* and with its defaults. What the kinds have to do: [kinds.md](kinds.md).

**The owner, 2026-12-31:** *not super happy with any solution right now*, neither the game's 3D water, nor the mod, nor the first prototype. His rules since then:

1. **The spirit of the original fluid stays, and the new one takes its properties from it.** Where 2D shows tiles inside the water, so does the new water; where 2D shows none, neither does the new one.
2. **We invent no tiles under water.**
3. Snow comes from the snowy weather only.
4. Ice, and how it plays, waits until the picture is 10 of 10.

The pictures hold the game's art and stay on the machine: `out/renderer/fluids/` (`compare-1` to `4`, and `index.html`, in which the second version moves; `first/` has the rejected one).

## 1. The marks

| Kind (room) | 3D, *Fluids* off | *Fluids*, defaults | Why |
|---|---|---|---|
| River (`07`) | 5 | 3 | the drawing's shelf and depth are gone; a net of light on one flat blue. *Fluids* makes the net sharper |
| Lake (`06`) | 6 | 4 | the sunken cliff is seen, good; no life on the surface; slivers of plain blue at the bank |
| Coast (`04`) | 5 | 4 | soft white blotches are no surf; nothing moves the rim |
| River (`5A`) | 3 | not looked at | the tile's waves repeat as a zigzag |
| Waterfall (`21`) | 4 | 4 | the game's grain, nothing falls; no churn at its foot |
| River of the scene (`53`) | 2 | not looked at | grey gravel |
| Pool with fountain (`0B`) | 7 | 4 | whole mirror, dim wall below: good. *Fluids* makes a swimming pool of it |
| Canal (`55`) | 7 | 3 | torchlight on black water, good. *Fluids*: blue |
| Shaft (`6D`) | 6 | 2 | too bright a green. *Fluids*: blue |
| Swamp (`01`) | 6 | 3 | mirror good, leaves are a flat carpet. *Fluids* buries both under green |
| Lake (`40`) | 6 | 1 | *Fluids* turns blue water green |
| Tar (`67`) | 7 | 7 | mirror and stillness right, a blurred surface |
| Lava (`3B`) | 4 | 2 | neon rings. *Fluids*: dry sandstone, and a fault, below |
| Pipes (`3D`) | 7 | 5 | current right, blurred. *Fluids*: flat blue |
| Slime (`79`) | 7 | 4 | shine and streaks right. *Fluids*: flat paint |
| World sea (flights) | 6 | – | surf good; further out the tile repeats. From pictures of 2026-12-27, not taken anew |
| **Mean of the rows with both** | **5.9** | **3.5** | |

**In one sentence:** Living Water does the physics well and has lost the drawing: it copies the room's floor below the water as a bed, which rule 2 forbids; the *Fluids* defaults put one procedural pattern over everything and lower the mark nearly everywhere. The mod is off unless the player switches it on; whoever does gets these.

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

1. **The drawing leads.** Shelf, depth, sunken rock, crescent waves, painted mirror images and colours are the game's; the shader moves and lights them, and never paints them anew. What it may add is on the short list of §5. Stopped and seen from afar it could be a tile of 1995.
2. **Light and motion are modern, the pixels are not.** Heights, mirror, distance to the shore and flow are reckoned finely; only the last step goes to the grid and to the palette's steps.
3. **Calm** (owner's rule: idyllic, never twitching). In a still picture at most a tenth of the surface is crest or glint. The picture steps 15 times a second, positions move smoothly.
4. **Everything has a cause.** A ring has somebody who made it, foam a rock or a shore, a glint a light.
5. **Each kind is known from one square of 64 pixels**, without its colour.
6. **It belongs to the room.** Wet sand behind the wave, light of the lava on the rock, a dark line where wall meets water, the mirror begins where the thing touches it.
7. **A character reads at a glance**: no halo, no crest across the face, legs dim and not gone.
8. **Fast enough:** on the CPU no more than today's Living Water. The patterns below are noise at one sample a game pixel, a ninth of the dots.

A kind has its 10 when the owner says so, seen moving in the game, not in a still.

## 5. The prototype, second version

The first one painted the water anew in the room's colours. It lost the sunken cliff and the shelf again, only more prettily, and is rejected. The second one takes every liquid pixel **from the drawing** and does four things to it:

| Step | What | How much |
|---|---|---|
| 1 push | the drawing is read a little aside, by the slope of the waves; never from beyond the rim | 1 to 3 pixels, none at the bank |
| 2 light | one step brighter where a wave faces the sky, one darker behind it; the hue stays | few places; open water least, its crescents are drawn already |
| 3 carry | a stream moves its drawing along: two copies in turn, the one with the clearer mark wins, so a crescent comes and goes whole | river and falling sheet. In pipes the metal stays and only light runs over it |
| 4 mirror | what stands north of it, torn by the slope, in the water's colour | weak; the mirror images the game painted are kept |

**Added, not in the drawing:** rings round whoever stands in it, a thin line of foam at the coast, churn below the fall, a glow at the lava's rim. Each can go without touching the rest. No bed, no fish, no net of light, no sparkles.

What 2D shows in each liquid, and what therefore has to be seen, is a column of [kinds.md](kinds.md) §2.

**Two numbers** (`calm.mjs`, 13 places). *Restless*: liquid pixels that change visibly from one step of 1/15 s to the next. *Far off*: pixels whose light is far from the drawing's.

| | Restless | Far off |
|---|---|---|
| Lake `06`, `40`, pool, canal, shaft, swamp, tar, lava | under 1 % | 0 to 5 % |
| Coast `04` | 0.9 % | 9 %, the foam |
| River `07`, slime `79` | 4 % | 1 to 2 % |
| Pipes `3D` | 9 % | 3 % |
| Waterfall `21` with its pool | 34 % | 19 % |

They tell a fault from a look, not a 7 from a 10.

**What is still weak**, seen by its maker in stills: the coast's foam is a line, not surf; the churn below the fall is torn and stands on people's feet; the fall itself is a little blurred; the light in the lava lies in large flat patches; in the pipes one hardly sees the current; `6D` mirrors
rock in brown smears between the bars. Masks were cut from pictures, not from tiles, so single dots at the rim are wrong. `53`, `5A` and the world sea were not tried. **The owner has not judged it.**

## 6. What to do, in this order

| | Work | Gain |
|---|---|---|
| 1 | the owner's verdict on the second version, moving | everything below hangs on it |
| 2 | one kind per liquid tile, from the book of tiles, instead of the place; colours from CGRAM; the lava mask | faults 1 to 3 |
| 3 | Living Water reads the water's own tiles instead of a bed: `FindBed`, `Bank`, `Mud`, `Even` go, `M3dSunken` stays | rule 2; river, lake, coast, pool: most cells of the game |
| 4 | the last step to the grid | no blur beside sharp pixels |
| 5 | streams, pipes, falls; `53` and `5A` | |
| 6 | lava and tar | |
| 7 | foam at the coast, the same on the world map | |
| 8 | rings and wakes of creatures | |

Snow on liquids and ice come after that, and not before the owner calls the picture a 10.

Presets: one good look for each kind, *Original* and *Off* beside it. Thirty styles to choose from is thirty that nobody finished.

## 7. What we learned

From two prototypes and the mod's presets, 2026-12-31. For whoever works on a liquid next, in the mod, in Living Water or in a third prototype.

**How to begin**

- **Look at 2D first and write down what the liquid shows**, then change it. The first prototype began with *how does good water look* and was rejected; the second began with *what is drawn here*. The list exists: [kinds.md](kinds.md) §2.
- **Compare with 2D, not with what we have.** Beside a flat blue net everything looks good. The level bars of the second version, which the game does not have, were seen only when both stood side by side.
- **Take away before adding.** Each round got better by halving something: push, steps of light, streaks on the tar, patches on the lava.
- Stills show faults of form, never whether it is calm. Count what changes from step to step, then let the owner see it move.

**What worked and what did not**

| Wanted | Did not work | Worked |
|---|---|---|
| Waves on open water | steps of light everywhere: level bars that bury the drawn crescents; a push of more than about 3 pixels: crescents become bars too | a small push, light on the highest crests only |
| A stream | two copies chosen by noise: ragged patches; halving their weight against the drawing's contrast: restless (7 % a step) | the copy with the clearer mark wins, its turn weighing more than its contrast, and slowly (3 pixels a second): 4 % |
| Pipes | carrying the drawing along: white and blue speckle, for the metal moved too | the metal stays, long streaks of light run over it |
| Shifting a pipe by whole tiles | in 3D its drawing repeats at no distance, perspective has bent it | do it in the tile, before it is projected |
| Lava | plates of skin, large patches of light: camouflage | the flat orange, small steps, a glow at the rim, the game's own bubbles |
| Tar | many folds | hardly any; what makes it tar is the mirror and that it lies still |
| Swamp | leaves drawn anew: crumbs | the drawn leaves, left alone |
| Colour | a ramp of our own per room | the drawing's pixel, one step lighter or darker, same hue |

**Traps**

- **People are no liquid.** They stand inside its outline: a stream that reads the drawing beside it doubles and cuts them, and the closed mask swallows their pale dots. The game knows which dots are sprites; a mask from pictures has to guess.
- **A mask from pictures is good for a prototype only**: the difference between two presets, closed by two pixels. It misses the rim, and it takes over the presets' own faults, such as the lava over rock.
- **Read never from beyond the rim**, or sand and rock swim in the water.
- A colour test tells no liquid from another: tar and lava share graphics, `6D` is green with the river's tiles, a fall's white is also foam and also a poodle's highlight.
- A flight's saved state did not give the same flight again; the world sea needs another way to be photographed.

**The tools** stay on the machine, for they hold or make the game's art: `out/renderer/fluids/`. `capture.mts` takes one frame in several variants from the lab (`SOE_LAB=fluids`), `prep.mts` makes drawing and mask, `tune.mjs` holds the last changes to the shader `web/proto2.js`,
`still.mjs` pictures, `sheets.mjs` the comparisons, `calm.mjs` the two numbers, `page.mjs` the moving page. Should they get lost: a WebGL shader over a frame of the lab, with one map of *liquid, distance to the rim, rows to what stands north of it*, is all there is to it.
