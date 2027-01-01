# Living water

Pools somebody described get waves instead of the game's still tiles (`src/soe_maps3d_water.c`, option *Living water* of
[3D maps](../mods/maps3d.md)). Only the picture changes. Good places to see it: `0x4C`, the pools before the temple
in Nobilia, `0x04`, the bay at Crustacia's fire pit, and the shores `0x4F` `0x05` `0x06` `0x07`. God mode's Windwalker is the quick way to both ([god-mode.md](../mods/god-mode.md)).

## 1. What is water

The tiles named `kWater` in `src/soe_maps3d_tiles.inc`, by the hash of their graphic; they come from the room descriptions
([3d/tiles.md](../3d/tiles.md)). Nothing of the art is stored: bed, mirror and colours are read from VRAM and CGRAM while the game runs,
so a fade or a change of palette follows by itself.

From there water spreads by itself (`SpreadWater` in `src/soe_maps3d_world.c`), because a room shares only some of its water tiles with a
described one, and a sea that moved in some tiles only was cut into squares:

- A tile beside water with at least 60 of 64 dots as blue as water is water.
- A tile beside water with at least 3 blue dots is a **shore**: each of its dots is water or ground by its own colour (`kM3dShoreTile`).
  The shore may draw the same blue from another palette, so its own blue dots count.
- A tile of one colour only, and that the water's own, is water wherever it lies (2026-12-31): an arm of the river of `0x4B` that shows between rocks touches no tile anybody knows, and glared violet in the torch's light.
- Moving foam on BG1 over it likewise.
- A tile somebody described as something that stands or shines stays that.
- **A fall is no pond.** The foam of a waterfall is blue as well, but pale: a colour whose red is more than 3 above the reddest one the known water uses is none. The white falls of `0x21` and `0x6B` lay there as blue ponds before.

**Under the surface:** BG1 without priority behind BG2 water is mixed into it by the game: a slope one sees through the water, as at the foot of
the pyramid (`0x06`). It is the bed there, bent like any bed, and no cover (`M3dSunken`). The shore's shade and the mirror begin where the surface comes out from under its bank (`sunk` rows below the drawn shore), not at the drawn shore itself.

**The bed has to go** (the owner, 2026-12-31: *we don't invent tiles under water*). Only what 2D shows in the water stays, as the cliff above does. Not done yet: [fluids/target.md](../fluids/target.md) §6.

The floor it copies for the bed is the commonest one of the room with nothing painted before it; ground below an awning gave the river of `0x2F` a bed of cloth (`FindBed`).

Another room gets living water when its water is described (`"form": "water"`) and the table is made again. Its water should be
whole 16x16 tiles; a described tile that is half shore moves all over. A shore drawn on BG1 over whole water tiles is fine: it lies level with the water.

## 2. The waves

A height per map pixel, for the part of the room the view covers and 24 pixels round it, three steps a frame: every pixel is
pulled to its eight neighbours, loses a little, and a rim gives nothing, so waves come back from it. They run on under what stands
in the pool. What makes them:

| Cause | How it is known |
|---|---|
| Something falls in (the jets of `0x4C`) | BG1 over water that a description names and that moves itself, the lowest cell of it. Foam has no name and makes no waves; a lily or a reed has a name and stands still, only the water below it moves. Until 2026-12-25 that was enough: every plant in the rivers of `0x2F` `0x40` `0x4F` threw rings. **What only adorns or shades (the tile's word) never falls in, and below it there must be water:** the lily pads of `0x0B` rock, so their graphic changes, and 32 of them made rings without end in a basin that is still; the drops of its fountain land in the fountain's own bowl (2026-12-31) |
| The Boy, the Dog, anyone else moves in the water | the feet from the entity records, only where the game lets them stand in it: not on a bridge, not beside a pool that lies below its rim |
| Rain | each streak that ends on water pushes it a little |
| The wind | see below, for the picture only |

**Waves of the wind** (`Breeze`): two fields of 30 waves each, long ones and short ones, mostly along the wind and no two crests alike. They drift over the pool at different speeds, the long one a
second time across it. Until 2026-12-24 it was six sines, which made the same dots everywhere. Higher in rain and storm. **Low and slow since 2026-12-25** (the owner's wish: natural, and nothing that draws the eye): about half as high and half as fast.

**Whoever wades** piles the water up before them and lets it fall in behind; at a walk that is a bow wave.

**What sort of water** it is comes from the kind of place ([weather.md](weather.md)), `SortOf`:

| Place | Waves | Light on the bed | Else |
|---|---|---|---|
| Coast | full | in the shallows, hardly any over deep water | swell: every seven seconds a crest comes in, breaks and runs out as foam; deep water is darker; less mirror |
| Nobilia, towns, jungle | three quarters | strongest | |
| Dark forest, castles | the same | half | a little foam |
| Swamp, bog | under a half, they die down soon | weak | a dark mirror |
| Caves, sewers, halls, station | a third: no wind gets there | half | a little more mirror |

**A current streams** (`FindCurrent`, `Ripple`). In the pipes of `0x3D` and `0x3E` the collision word carries people along: bit 13, and the low four bits say which of
eight ways. The Boy drifts 2 pixels a frame there (measured by his position). The water takes both from the same word: long ripples and torn foam
run along at that speed and go round corners. Two patterns take turns, each for 32 frames, so nothing winds up. No wind there. Any room with living water and such cells has it.

## 3. What one sees

| Part | How |
|---|---|
| Bed | in a swamp or a bog mud: the water's own colour at half its light, in slanting streaks (`Mud`; the commonest floor of `0x65` was the bark of a stump, and grass as soon as the stumps were hidden). Else the room's commonest 32x32 pixels of level floor, repeated; where hardly two pieces are alike, of the ground at the water (`Bank`: in `0x5A` one walks on the rock only, and a gourd lay all over the river). What a whole row or column of it has more or less than the rest is taken away (`Even`): a step was copied into the pools of `0x0B` as a line right across at every 32nd pixel; moved by the slope (refraction), with the distance from the rim more in the colour the game gives this water |
| Tint | clear water filters blue. The greener than blue the game's own colour is, the more filter, depth and sky follow it: the swamp of `0x01` |
| Leaves | strongly green dots, much brighter than the water, lie on it and rock with the waves; they do not count for its colour |
| Light on the bed | a net of light (`Net`): rays through a small field of waves, bent by its slopes and counted where they meet the bed, 32 pictures that go round, worked out when the first room with water is drawn. Two sizes of it take turns from place to place. The slope of the real waves moves it. Its lines are broad and faint (six passes of blur) and it belongs to the shallows, 50 pixels from the shore; sharp ones were the first thing one saw in every room with water. Over deep water broad patches grow lighter and darker instead, as where a breeze comes and goes. Rings that something made are lenses besides: brighter under a crest |
| Foam | on coasts, measured from the edge one sees (`beach`), for the pool goes on under sand and rocks |
| Mirror | the art north of the shore, upside down. The slope moves it, by more the further away the thing stands, and a slope away from us shows more of it: so ripples tear it apart |
| People | the frame's sprites, upside down from their feet; from a rim, twice its height further down. Only who stands north of the water or over it: we look north |
| Waders | who stands in water stands 9 px deep in it: legs under water are dim and in its colour, the mirror image begins at the waterline, no shadow falls on it. They go in and come out step by step (`M3dWaterWade`, `Wade`) |
| Flanks | lit from the upper left, as the game's pictures are |

**Bridges** (`FindSpans`, `Planks`, `Figure`). A level mirror shows whatever is `h` above the water `h` below it, and seen from where the game looks that is `2h` further down in the picture. So below a bridge one sees, from its edge downwards: its planks from
below, with their gaps, and dimmer than from above; then the feet, legs and head of whoever stands on it. Before, a bridge was a shore: the mirror began at its edge, and the Boy hung there upside down without legs, in the middle of the planks.

- *What is a bridge* the book of tiles says: wood one walks on that is a bridge, a floor or a ladder (`M3dSpans`, written by `tiles.mts` as `kSpans`), and only where the floor there is 6 to 120 above the water.
- *The water goes on below it.* Leaves that float are no shore either.
- *What hides what:* the planks hide the part of a person behind them as seen from the water, and a bank in front hides as much as it is high.
- A room without such a bridge keeps the old rule (`s.span` is empty).
- **Nothing is mirrored above the foot of what it belongs to** (`off >= 0`). Water that begins beside something, not below it, showed its picture upright: a flat gourd behind the real one.

With Depth *None* the game's own cells say where water is, not the description (`s.flat`): the water below a cliff made of faces lay as squares on the rock (`0x65` at 700,280).
There a hut on stilts lies on the lower sheet, as in the game's picture, and the water was laid over it: a dark blot (`0x01`). What the first background draws before the water stays (2026-12-31, `Show`).

## 4. Light on it

In `src/soe_maps3d_light.c`, for every light of the frame (lamps, fires, shots, spells, auras, the sun):

- **The surface tilts**: the flank of a wave that faces the light is brighter. Shadows fall on the water as on a floor.
- **Glint**: the mirror image of the light itself, a narrow bright one in a wide faint one, broken by the slopes. It is added, so a
  dark bed does not dim it, and it fades with a fade.
- **Water takes less than half of a lamp's light** (`kInWater`): the rest goes into it. As bright as sand, the shores of `0x04` and `0x68` were white as ice beside the Boy's lamp.

Tar is a liquid of its own: [giants.md](giants.md).

**Slime** (`murk`): yellow and green with hardly any blue, as in the gutters of `0x79` and `0x7A`. Nobody sees through it, so there is no bed: it keeps the game's own colour and scales, a little
softened, mirrors hardly anything and is dull (`M3dWaterShine`). The palette changes from room to room and moves, so the colours of the frame are asked, not the tiles.

**A bridge flush with the water** has no height that would say one stands on it. Where BG1 covers much of what is round the feet nobody wades (`OnDeck`).

## 5. Limits

- Water lies level with the floor round it unless the room's space is described ([3d/shape-language.md](../3d/shape-language.md)); `0x4C`'s lies 16 lower.
- The bed is invented: the game has none.
- Behind a rock made of faces the river goes on where the room's description names water for the hidden cell (`Behind`).
- **The room's border is no shore** and the last three pixels before it are painted like the ones beside them; past it the water goes on mirrored, with its light. Left as the game draws them they were the plain blue bars across the bays and rivers of `0x04` `0x40`.
- Out of sight the waves stand still: only the part with water one sees is reckoned.
- A mirror image starts at the first thing north of the water, whatever its height; below a bridge at its true height (above).
- A hut's or a rail's own underside is not mirrored, only planks are.

**Who stands on a body before water does not wade.** A terrace of the pyramid is painted over the river's rows; somebody more than 8 above the water, in a room with faces, is dry (`OnBody`).

**Water knows storeys** (`Storey`, 2026-12-30). Whoever walks through a whole pipe or a tunnel makes no ripples on the water that lies over that way, has no mirror image in it and no wet legs from it. Who walks high above it makes no ripples
either. Rings used to run along a half pipe while the Boy passed below it. Asked are the pipe he is in (`M3dGutterInside`) and, where a cell is open to both planes, the floor of his own plane: 12 away from the water's is another
storey. In a whole pipe with water he wades all the same, unseen, or he would climb out of it at its end.

**A lone tile of water** on BG1, still and with no water beside it, is none (`LoneWater`): the corner of a pipe in `0x12` has the graphic of a water tile of another room, and mirrored the Dog.

**A lily brings a square of water with it.** On BG1 its tile is full: round the leaf lies the water's colour once more, in the lily's own palette. Without waves, light and mist it was a dull square. The dot
of such a tile that has exactly the colour of the water below is looked through, by the paint and by the pool alike (`FindBacking`, `w->backing`).

**Who stands near the border** loses his mirror image over the last 60 pixels (`Figure`): past the border the picture goes on mirrored, and a second Boy hung in the water there.

**Before a whole pipe** the mirror image needs three rules more. Without them a column of orange and blue shreds ran out of the mouth before the Boy did:

- What the pipe hides of him the water does not show either.
- Over the last 24 pixels before the mouth the image fades: the pipe's inside goes on with the paint of these rows, folded there and back, and had pieces of him one behind the other.
- **A current tears every image.** On calm water a slope moves it by many pixels; on the short waves of a stream that left stripes. There it moves by 2 at most and shows him only as far as 27 below his feet, fading.

## 6. A floor that mirrors

**Why.** The game paints the arches of the throne room `0x4D` upside down into its polished floor. With depth the picture stayed where it was while the arches moved, and nobody who walks there was in it. The
owner wanted the paint gone and a floor that really mirrors: still, faint, without waves.

**How to say it:** one line of `src/soe_maps3d_rough.inc` for each piece of floor, in the game's picture: `{ room, kRoughMirror, x0, y0, x1, y1, strength, colours }`.

| | |
|---|---|
| `strength` | hundredths of the mirrored colour that are added to the floor's own; 32 in `0x4D`, less than the paint had. 0: this piece does not mirror, a carpet. The last line that holds a place counts |
| `colours` 1 | a mirror image is painted there on BG1. It goes, and the shade that BG1 lays on the rest of the floor (its commonest dot on these pieces) lies there too. With strength 0: only the shade |

The floor has to be level there; steps and what stands on it are left out by themselves.

**How it works** (`src/soe_maps3d_mirror.c`, `DrawUnder` in `src/soe_maps3d.c`). What a level floor gives back is the room seen from under it. So the rows of the picture that floor is in are drawn a second time, with
`M3dCamera.mirrors`: each corner as far below the floor as it is above it, and what faces away faces us. The people go in the same way, dot by dot, and the finished second picture is laid into the floor. It is as sharp as the first one
and nothing in it has to be told. (Until 2026-12-30 it was searched for in the finished picture, dot by dot, by depth: torn rows, combs under every arch, a scrambled Boy. The owner: *the quality is very poor*.)

- **Its light** comes from the first picture: for each block of 8 x 8 game pixels, how much brighter or darker that shows the same places than their paint is. What it does not show (the top of a wall) has the light of what is seen next to it.
- **It ends in one line.** The image of the room fades from 72 to 86 pixels south of the floor's northern edge, whatever stands before the wall: a column whose foot stands 14 further south is 14 taller and its image was 28 longer than the
  wall's, but the game paints both alike (owner). People are not cut there.
- **The day.** Where the look goes out through a window or into the open, the floor gives the day back in its own colour (`kDay`): the bright fields between the painted arches of 2D. It grows from the wall's foot inwards (`kDawn`, 44 px): outside the arches lies a painted dusk, and a floor bright at once had a hard edge there (owner, 2026-12-30). What stands there is mirrored down to its feet all the same.
- **Cost:** one more drawing of about a third of the rows; no difference in `0x4D` that stands out from the noise. Rooms without such a line pay nothing.

**Limits.** With the game's own flat picture (`none`) nothing mirrors, and the painted image stays.
