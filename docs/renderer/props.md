# Gourds, bushes, flowers, mushrooms, fire pits

Some drawings look wrong on the room's two lifted sheets however good the heights are: a gourd becomes a squashed sack, a flower a green bulge.
The mod [3D maps](../mods/maps3d.md) takes them out of the sheets and lets them stand on their own (`src/soe_maps3d_props.c`). They are found by their graphics
(the tile hashes of [tiles.md](../3d/tiles.md)), so they are right in every room, described or not.

| Drawing | Shape | Below it |
|---|---|---|
| Gourd, closed or opened | the same body everywhere: an upright round front: the drawing's own outline, 8 pixels deep, its belly right over its foot, so it hides nobody who stands before it. It stops light as a round body | the floor goes on; its painted shadow stays on the floor |
| The big round bush the raptors hide in (`0x5C`) | a dome of leaves, 18 pixels deep: its front comes down to its foot, its edge lies at its middle, so whoever stands before it is never inside it | the ground of BG2 |
| The crown of a great fern, a fan of light leaves, a dark fern, a bush of broad leaves | see [Leaves that stand out](#leaves-that-stand-out) | whole leaves of the thicket, in its shade; on open ground earth |
| Weeds one can cut or walk through | the same: a card of 13 pixels, a tall one of 26 | earth, or what BG2 has there |
| The great crystals of `0x27` | a prism with six sides cut to a point; the two sides nobody drew get the dots of their edge, darker | the ground of BG2; where BG2 has the crystal too, the next tile's |
| Urns with two handles, wide pots with a lid, the metal bowls of act 4 | round like gourds, the same body wherever one stands. Each look of a kind (closed, open) is named in `kVessels`: a look nobody named is a piece of ground, and rock and floor beside it moved when it was opened | the floor goes on; behind an altar only the upper half shows |
| Chests | a front, a flat lid as deep as it is drawn; the open lid stands on the back edge | the floor and the wall go on |
| The small pyramids of `0x06` `0x55` `0x64` | four sides that meet in a point; the two backs get the dots of the fronts, darker; one that lies under water stays a picture in the water, without a shadow | the ground of BG2 |
| Loose stones: rubble, flat boulders, skulls, ribs (`0x05` `0x06` `0x1B` `0x2B` `0x2F` `0x4F` `0x64` `0x68`) | see [Loose stones](#loose-stones) | the ground of BG2 |
| The upright rock of the desert | a level top, a round front and two sides, 28 pixels high | the same |
| The dunes of `0x1B`, drawn on BG2 | the sand itself rises to their crest, 11 pixels at most: long and gentle on one side, short and steep on the other | – |
| The great round column with two flames, in `0x29` `0x2A` `0x2C` `0x2D` | seven rings, each an ellipse as wide and deep as drawn, under a round black lid (`Column`). Its back gets the front's dots, darker; a foot no picture shows, behind the next column's top, gets those of the shaft. Its flames burn before it and it throws a shadow | what lies to its left goes on behind it |
| A tuft of dry grass (`0x2F`) | an upright cutout | sand |
| Flower | an upright cutout, as characters are: petals and the dark dots between them. It stands on the highest leaves it is painted on | in a thicket a whole tile of leaves, the one there is most of near it; else leaves filled in from the same tile |
| Tiny flowers in moss and grass | see [Tiny flowers](#tiny-flowers) | the grass beside them |
| Mushroom | an upright cutout. In the jungle it comes out of the grass, grows and goes back: the game redraws the tile, so each frame asks again which dots stand | grass |
| The face that peeks out of a hole in a cliff, in `0x25` and `0x5B` | an upright cutout, only while it is there | the hole's dark |
| Clipped hedge (`0x19` `0x76`) | a solid block with rounded shoulders, 1.7 times as high as drawn, or one would look over it (the owner's wish; seen flat it is as drawn). Its sides nobody drew are its own leaves, dark (`src/soe_maps3d_hedge.c`) | lawn; a tree's crown stays above it |
| Signpost in the dark wood (`0x22`) | an upright cutout, 2 pixels thick (`src/soe_maps3d_block.c`) | leaves from the same tile |
| Fire pit | the ring of stones is round and at most 7 pixels high | the soil around it is ground, not stone |

**What is a petal?** The leaf tiles use the lower half of their palette for green, petals the upper half. That one question separates them in
every colour the flowers come in; the purple ones start one entry lower.

**What is a mushroom, what is the face?** The mushroom uses colours the grass tile does not; between its edges each row is all mushroom. In the hole everything
that is not the hole's two darks is the face. By the game's own animation list it is there for about a ninth of the time.

**A thicket is a cushion on a bank** (`Beds`, `Roots`, `Cushion` in `src/soe_maps3d_world.c`). It is the wall of the jungle, and as a mat 10 pixels high it did not look like one. Guessed tile by tile it had been worse:
bulges three tiles high on one tile of ground, and sails between them. What it looks like follows from how it is drawn:

- **The brown ripples at its foot are the flank of a bank** (`jungle/rooty-bank`). They rise towards the leaves, 0.6 for each pixel where one can walk, 20 at most, and the leaves begin on top. The game lets one walk over most of them:
  the floor rises there and carries whoever stands on it. Under a ladder or a bridge they stay as they are, or they come through it.
- **The leaves rise at once behind their edge, and then slowly**: upright for 18 pixels, then 1 in 5, up to 30 above the ground. So the height goes with the width: a patch of one tile stays low, a broad thicket is a cushion.
  Nothing overhangs: the southern side is upright at most, for whatever stands south of it (flowers, the Boy) would be hidden.
- **Which tiles are a thicket is no guess**: [docs/3d/tiles/](../3d/tiles/README.md) says it (`use` undergrowth, `material` leaves; the ripples: `use` edge, `form` bank), and `saysOf` in `tools/renderer/tiles/book.mts` hands it to the program as `kSaysLeaves` and
  `kSaysRoots`. So a new drawing is a line there. Leaves nobody described are the soft mound of 10 pixels they were.
- Among terraces (`0x25`, `0x69`) a thicket is that much higher than the slope between two floors it grows on, measured from its own edge only.
- Below a sheet of leaves that scrolls by itself (`0x38`) it ends at 24. The sheet hangs at 28 over the ways (`kLeaves`), as low as people allow: at 44, where it was until 2026-12-30, the clearing one stands in was pushed off by the parallax
  and the leaves hid what 2D shows (the way out of `0x41` in the southwest). Over a thicket it rises to 18 above it, so there is room for flowers, over rock to 8 (`Lifts`, `RoofOver`).
- Leaves of BG1 on it, and the tips of its far edge, lie at its height. A `Sparks` line forgets what other rooms know of a tile, but not that it is a thicket (`0x36`).
- A tile of floor in the middle of it, wholly under a rock of BG1, is a slip of the artist nobody could see. The rock stands up, so the leaves beside it go on there (`Lost`, `0x40`).

This runs outdoors, and wherever these flowers grow.

**The wood round a clearing is one bank** (`Woods`, same file). There a bright band of leaves ends in the dark of the wood. Guessed cell by cell it was a hill in steps, up to 96 pixels, with its paint
hanging in blades (`0x27`: 19,781 jumps, now 572). Now it rises gently from the open ground to 18 pixels where the dark begins. Leaves on BG1 lie on that bank, one whole drawing at a time, unless a
twentieth of the drawing hangs over floor: that is a crown one walks under. It runs outdoors, in rooms nobody described, without cliffs.
Two numbers matter: the slope (`kBank`, 0.45) and the height (`kWood`, 18). As high as the canopy, 44, it looked right in the skeleton and wrong in paint: a bank that steep pulls every leaf long.

**Leaves under a canopy.** BG2 often goes on below the leaves of BG1, with drawings nobody was meant to see. With depth one sees past the edge of
the canopy, so what lies there is painted as dark leaves. Not in the flat picture, where nothing slides.

**A second gourd, flat and upright, behind a gourd at the water** (`0x65`) was no gourd at all: it was the water's mirror image, drawn above the foot of what stands there instead of below it ([water.md](water.md), *Bridges*). It stood there wherever something mirrored
stands lower than the shore's edge; the five rooms looked at with gourds on dry land had none.

**A gourd on BG2** is painted together with its ground. So the ground is level under all four of its tiles, not only under the lower two: the upper ones count as a standing thing in the tile table, and a brown box stood behind each such gourd (`0x26` `0x38` `0x41`). Leaves of BG1 that hang over it (`M3dGourdBelow`) stay up in the air, as they do beside it, and the gourd is whole below them, also with the canopy hidden. The ground filled in under it is the word there is most of two cells away: its own cells and those next to it have its painted shadow, which made a dark square.

**Named by a line of the room** ([world.md](world.md) §4), because no graphic tells it: a `Block` is a cuboid with the drawing on its top and front (the slab before the bridge in `0x1F`, the
table of `0x0E`; one walks on the slab). In a hall it can be a piece of wall or a doorway ([halls.md](halls.md)), and a named window on it shines from where it is painted. A `Card` is an upright cutout (chairs, bowls on the table). A statue is a `Card` in its palette, on a `Block` if it has a plinth (`0x19`, `0x2B`): with a height and colours the ground beside it goes on behind it, because the artist left filler there. With the number -1 it hangs three pixels before the wall it is painted on, and the stone beside it goes on behind it: the flags of act 3's castles, the displays of `0x45`. With `colours` as well it carries what BG2 paints under a pillar of BG1: the torches and drapes of `0x4D`. Their glow stays on the wall, the dark holder goes with the flame.
What hangs 32 pixels high or more and is wider than tall (the rope over the river of `0x07`: a `Tube`) throws no shadow; it was a wall's.

**A `Card` with a `Shine` of exactly the same rectangle is light**, not a thing: a laser gate, a beam (`0x7E`). It has no thickness, throws no shadow, and the floor behind it is BG2's own and no lamp itself (`M3dBlockBehindLight`). Give it a `Flat` strip below, or the hall takes the gate for a wall.

**Trees and woods** (`soe_maps3d_tree.c`). A crown lies partly on BG1, partly on BG2, so on two sheets it tore into squares. But a room's trees have a palette of their own: a `Tree` line gives a rectangle and that palette, and what has it on either layer stands upright on the lower edge, the trunk's foot. Behind it the nearest plain ground goes on. With a number the line is a wood: rows so high stand one behind the other. Single trees win over a wood's line, so give a trunk in a glade its own. Each tree also carries the leaves right over it, so no gap opens between two rows. Where a row is cut although the crown goes on, above or below, it ends in small humps of leaves (`Ragged`), not in a straight line. Give neighbouring lines the same feet, or a slot opens between them; and let a line begin above the highest leaf (`0x06`). Where crowns grow into each other one rectangle cuts them straight: several lines along the crown's outline, all with the same foot, are one tree (`0x76`). Their number is below 0: -1 minus how many pixels of the neighbours' leaves each carries on top (-1 none, -65 up to the natural outline), and behind them goes on what lies at the tree's foot, for a crown reaches over paths. A heap of rubble and a pillar painted in a palette of its own are a `Tree` too (`0x0D` `0x6E`). A hedge under a crown is none, and never the ground behind one. What goes on behind it is
the nearest plain ground, never water, and leaves if they are as near as anything (`GroundOf`): trees on a bank stood on squares of river, trees in the undergrowth on squares of sand.
Behind a lifted card the ground beside it goes on, unless BG2 has the same floor there as right above or below the card: then its own stays (carpet showed under the torches of `0x72`). The suits of armour there are plain cards. A number above 0 lifts it: that many rows south of its lower edge stands what carries it (the torches at the free pillars of `0x71`: holder on BG1, flame on BG2, each named by its palette). The painted glow round such a flame is left out, for cut out it hung there as a disc; the lamp has its own. A `Tube` is a pipe (`0x14`, the walls of `0x46`; 48 pixels wide it is one of the giant ones, `0x75`): cut out along its outline and swollen with the
distance to that outline, as a circle is, so a bend is as round as a straight piece. All three keep each dot where the game paints it, seen from straight above: what comes towards
us rises by as much.
**What a tree keeps off the light is round** (`Crown`, 2026-12-31): half an egg as wide as the crown and up to 28 deep each way, with air below it, over a trunk 8 wide. As thin as its card a crown threw a dark slab of level stripes on the sand beside it (`0x2F` `0x4F`).
The cells of a tree belong to nobody else in the light's heights: `M3dTreesFoot` puts the ground of its foot below them before anything is measured. The ground seen past a crown is borrowed from a neighbour, and where that one has shade painted on it, from the twin in the light the room's description names (`clean`).

Below a wood the ground of its rim goes on inwards and grows dark within two cells (`M3dTreeGloom`): past a crown's edge one sees the floor of a wood. Its own leaves lay there as a carpet with straight edges and corners (`0x04`).

**Pipes, globes and instruments stand free** (the Tinker's room `0x14`). The game painted them flat on the wall, so in 3D they were bulges in it and threw no shadow.
- **A `Tube` that begins 8 pixels or more above the ground hangs.** The wall behind it goes on, with the paint found below the pipe, and nothing of it reaches the floor (`Behind`, `M3dBlockNode`).
- **A `Ball`** is as round as its box is tall. `v` is how high its lowest row hangs; 1000 more: its left half is behind a wall, 2000 more: the right one.
- **Their shadow is reckoned from their form, not from the net** (`src/soe_maps3d_rod.c`). The net's heights know only what is massive down to the floor. So each pipe is a rod with round ends, each globe a ball, and a ray from a
  lamp, the sun or a window is asked how near it passes. Where no lamp shines, a soft shadow falls down to the right, as if the light from everywhere came mostly from the upper left; that is how the pictures are drawn.
- **A `Rod` line is only a shadow.** What is made of faces (flying machines, telescope, stove) gets one or a few: from dot to dot of the picture, on the ground row `v`, with `colours` as its radius. From 2500 on `v` says instead that it lies level,
  `v - 5000` high: the bone bridges of `0x17` that cross above others.
- **Brass is no fire.** A globe's painted gleam was taken for a flame and lit the floor brown (`M3dBlockBrass`).
- **What stands before a window is dark against it**, and little of the lit dust lies over it, or it looks like glass.

**The dark wood** (`0x1F` to `0x22`, `src/soe_maps3d_wood.c`; the bark's graphics say that a room is this wood). All of it is on BG2, trees and path alike, so it was one carpet. Trunks are half round and stand
on their roots, the trees far behind are one upright row, and the undergrowth is a bank 28 pixels high with an upright southern edge;
the meadow one walks on stays 3 pixels high, or the bank would look low. A bank and a trunk darken the ground around their feet (`Shade`): the drawing itself is so dark that height alone does not show.
Bark that runs on for more than a screen's height has no foot (a tree cut off by a maze piece's edge): a round ridge, 36 pixels high. The palette tells bark from leaves (flowers have the bark's too, but one can walk on them), and in the leaves' palette the first six
colours are undergrowth, the others the grass one walks on. In `0x1F` all of these share one palette: there only the bark's own graphics count.

**Who lives in the well** (`0x6D`). The boss is a drawing on BG1. It is a closed body of faces in the room's own shape file (front and back nets that meet on the drawing's outline, like the skull of `0x27`); the front shows live what the game draws
there, so eyes, foam, hurt colours and the fade are the game's. It stands while object 1 has state 0. The `Grate` (`src/soe_maps3d_boss.c`) lies level, 12 pixels above the water, and who walks there walks on it.

## Leaves that stand out

`src/soe_maps3d_plants.c`. However high a thicket is, a great fern painted into it is a pattern on a mat, and so is a weed on the ground. So their leaves are taken out of the sheet and stand over it, like the characters made of their
own paint: from their foot they rise steeply, then bow, as a leaf does (`Lift`). A kind (`kKinds`) says which tiles it has, where its foot is and how far it rises: the crown of a great fern 24, a bush of broad leaves 20, the dark fern 17,
a fan of light leaves 15.

- **What is a leaf?** The leaves behind a fern have its colours, in the same palette. What is brighter than the gaps between its fronds and lies in an ellipse is its own. Dot by dot that gave specks; so a dot counts when most of the nine round it do, and crumbs of less than
  ten dots go.
- **What is below it** is a whole tile: the one that shows nothing but leaves and is most frequent near it (`Near`), at three quarters of its brightness below the big ones, for they stand in their own shade. Dots drawn out of the tile's own rows were the stripes under flowers.
- **A weed** is one tile (`kWeeds`): alone on BG1, painted into BG2's ground, or painted on BG1 together with a piece of earth, which stays. It is no wall, also where the game shuts a way
  with it: the earth it is on stays level (after the raptors in `0x5C` one weed at the exit had become a wedge 70 pixels high).
- **Dry weed** (`stiff`, 2026-12-30): the dry stalks of the desert's rocks, two by two tiles on BG1 (`0x59` `0x67`). It has no leaves that bow: an upright cutout, its head 3 pixels towards us, on the ground of its foot. Only where enough of its dots are does it keep light off, or a stalk threw the shadow of a board.
  Not yet so: the great tussock of `0x06` and `0x2F` (eight tiles), the cattails of the swamp, the thorn thickets (`0x67` has its own cards).
- They stand on the highest ground below them, keep light off like a body, and stay below a sheet of leaves over the room.
- They are decoration, or a widget where they block the way: hidden (keys 3 and 4) they leave whole leaves or plain earth.

## Tiny flowers

`src/soe_maps3d_petals.c`. In the moss of the jungle, the grass of the swamp and the dark wood stand flowers of three to nine dots. The game paints them into the ground. Here each is a thing of its own (owner, 2026-12-30): its dots are cut out
of the tile, by the few of the sixteen colours that are flowers (`kKinds`), and stand as a small head four pixels over the grass, turned to the sky; below it the nearest dot of grass goes on. A new kind is a hash and its colours. Where the land is drawn on both layers (`meant` 4, the swamp) the grass lies on the front sheet: the flower stands on that one, and the grass goes on there.

- **They answer.** Whoever walks past within 13 pixels pushes them aside; whoever treads on one (7 pixels) presses it flat, darker, and it lies there for eight to twelve seconds, each for its own time, and then rises slowly within four: a trail through the meadow stays for a while (owner, 2026-12-30: after two seconds was too soon). A light gust runs over the meadow from the west. Only corners in the model move, nothing is built anew.
- **They take the light of the ground.** A normal is measured between dots two apart, and of a thing four dots wide that is nothing but its edges: lit like that they were half as bright as painted. So such dots have a class of their own (`kM3dIsSmall`).
- They are decoration: key 3 marks them or takes them away, and plain grass stays. In flat 2D they stand still where they are painted.
- Not taken: the white flowers of Podunk's lawn, which the game moves itself.

## Palms

The palm of the villages and the oasis is one drawing of 64 by 80 pixels on BG1. The general rules bend its crown like a cloth and let the trunk lie down. `palm()` in `tools/renderer/rooms/palms.mts` makes a body of it, for
a room's generator: `palm(id, room, [x, y] of the drawing, ground height, more)`. Every dot keeps its place in the picture.

- **The trunk** is a round tube that leans as drawn, and stands on its lowest row. It is `solid` for the light.
- **The crown** is seven leaves with their outlines in the drawing, the nearest first. They start at the top of the trunk; the two in front come 26 pixels towards us and hang before trunk and pool, those at the sides 19, those
  behind only a few. Heart and dark leaves lie behind them. The crown casts `air`: light passes below it.
- Each leaf goes on 5 pixels under its nearer neighbour, so no light comes between two of them from the side.
- The whole palm is one widget (key 4).

So far only `0x1B` has it. The six palms of `0x25` show the same drawing.

## Loose stones

**Why.** Pebbles are drawings on BG1 with air around them. A sheet is lifted by the tile, so a scatter of stones rose in a slope, hung in the air and threw a long shadow far from itself: the owner saw a desert whose
whole decoration floated (2026-12-28).

`src/soe_maps3d_stones.c` finds the tiles by their graphics and joins their dots to pieces that hang together. Each piece is a body of its own on **its own lowest row**, as deep as it is wide (8 pixels at most), its middle nearer
than its edge. Pieces of 9 by 9 pixels and more stop the light; a pebble would only lie in its own shadow.

**Only what lies on ground is loose.** The same drawings are painted into cliffs, where they are rock. A group of such tiles counts when there is at least as much open ground on and round it as it has neighbours; the upright rock must be
whole (its tiles also build the round pillars of `0x1F`) and have open ground on half of its sides. Without this, a level hole opened in the cliffs of `0x07`, and the cliff of `0x2F` bent.

## Spikes on a wall

**Why.** The iron spikes on the walls of the pyramid's mazes and of the palace's court are drawn half on the layer in front, half on the coping they stand on. On the sheets they bent with the stone, on cards they were paper with a
flat strip for the rod (owner, 2026-12-30: "the spikes should be 3d, also inside the pyramid").

`src/soe_maps3d_spikes.c` knows them by their graphics (`docs/3d/tiles/antique/spiked-coping.json`, `spiked-chain.json`), so **one rule serves every room** that has them: `0x0B` `0x55` `0x56` `0x57` `0x5F`. Nothing is said in a room's
folder; a card that a `shape.json` still has for a row of them is dropped (`Spiked()` in `src/soe_maps3d_panel.c`).

- **Which dots are iron:** in all these tiles the colours 1 to 6 are the stone, 7 and up the iron. The iron leaves the sheets, and the stone beside it, mirrored, goes on in its place.
- **The body:** nine rings of eight corners round an upright line, 21 high, with a belly just over the foot. Every ring is painted with the row of the drawing at its height, so it keeps its own light and rust.
- **Where it stands:** on the coping, as high as most of the southern edge of its tile. In rooms whose wall tops are lifted (`planes`) that is the height of the upper sheet.
- **The rod** is a round bar of six sides from one spike to the next, 12 over the foot, straight, along the wall and round its corners; never between two that stand more than 12 apart in height.
- **Light:** both stop the sun (`M3dSpikesClear`).
- **Hidden decoration:** the spikes go, the coping stays (`M3dSpikesFoot`).

Known: in `0x5F`, where one lights the room bit by bit, a rod to a spike that is still dark appears only with that spike.

## Rides

`soe_maps3d_rides.c`, 2027-01-01: what carries people is a body, though the game draws it as a sprite: the rope lift (`0x07`, and the same one in `0x68`) and the skeleton's ferry (`0x1B`).

- **Known by its sprite** (`kKinds`), never by a room.
- **Made of the sprite's own dots.** A body is a list of parts: boards, walls, round wood, flat cards. A point (x, z, h) takes the sprite's dot at (x, z - h); what the drawing does not show takes the nearest dot of the same part
  in the same row. The lift has round boards 4 high, posts, beam, braces and a wheel on the rope; the ferry a hollow hull 13 high with boards at 4, oars and a gangway. The skeleton is taken out of the sprite by the colours of bone and stays flat.
- **Riders** (`M3dRideCarries`) stand on the boards, do not wade and leave no prints. A bush or stone under the boards is covered, as in 2D.
- **How high a lift hangs** where the game moves it up by moving it north (`0x68`): the room's `kRoughRide` lines, points of its way, evenly in between (`M3dRideLevel`). The camera and the ropes take the same height; the floor painted behind it gave jumps and put it into the cliff.
- **Shadow**: the parts stop sun and lamps themselves (`M3dRidesClear`), asked anew each frame. A small grid says which parts can shade a place (`M3dRidesAim`), or the ferry cost 13 % more a frame; now 4 %. With widgets hidden body and shadow go, the riders stay.
- Left: the two are no longer mirrored in water; in one rowing frame the skull covers the bow's tip.

## Known faults

- Hedges: a few blades of grass between the leaves are the lawn's, not those painted there (1.6 to 1.7 % of the dots in `flat`).
- `0x76`: the purple crowns that grow together into a wood still tear.

- `0x65`: with the widgets hidden a square of water stays where the gourds at 192,176 and 288,272 stood.
- `0x36`: a small dark green rectangle at the right edge of the paved ground.
- Other small plants are not in the list and stay on the sheets. A new one is a hash in `src/soe_maps3d_plants.c` and a look at it in the game. The fans at the front of `0x07` are drawn on BG1 there and stay in the sheet.
- `0x25`: in the small hedge at 292,304 a strip of the cliff's earth, 4 pixels high, shows between the tips and the leaves before it: the cliff's face takes the tips, and the thicket begins higher than it ends.
