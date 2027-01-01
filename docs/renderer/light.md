# Light in the 3D rooms

How the mod [3D maps](../mods/maps3d.md) lights a room (`src/soe_maps3d_light.c`; finding the lights: `src/soe_maps3d.c`).
Two parts: a **tracker** that knows where every light is and where it moves, and a **ray tracer** that uses it. The tracker
does not know the tracer, so a shader could take its place.

## Where the lights are

The game has no lights, only bright pixels. Each frame the tracker collects them, with a stable id per light:

| Kind | Found by | Id | State |
|---|---|---|---|
| Flame | small clusters of tiles that change by 8 or more dots at a time and have fire colours (inside also other bright colours: displays, teleporters). Across all rooms real flames change 33 dots or more, guards shifting their weight 4 or fewer | the cluster | seen: torches, campfire, candles A flame a face shows elsewhere (`moved`: the torches on the mazes' side walls) takes its lamp along (`M3dFacesFlame`) |
| Liquid | large moving patches in fire colours that are no lava, one light per 3x3 cells. Lava has a rule of its own: *Lava* below | the block | |
| Spark | the yellow marks of the makers' test map `0x15` (`Sparks` in [world §4](world.md)), one per 2x2 cells. They burn nothing: no smoke | the block | seen |
| Shot | the projectile pool `$7E6387`, 8 slots of 44 bytes: position, height, sprite | the slot | seen: the Bazooka's shell, 8 px a frame |
| Burning body | an enemy that is a kind of fire (`Burns` in `src/soe_maps3d.c`: records `0x35` and `0x56`, the swamp's lanterns, also what its boss spits): one flame at the middle of his sprite, and his own dots shine | the entity | seen: the fight with the swamp's boss |
| Spell | the spell slots `$7E3564` (stride `$76`, active `+$14`, position `+$48`/`+$4A`) | the slot | **unproven**: no recording here ever made one |
| Still fire | tiles someone described as shining ([tiles.md](../3d/tiles.md)): embers and hearths are painted once and never change. A candlestick shines at its top; one whose topmost tile is none that shines is out. A sign or a globe on a wall (the cinema's board) shines out over the pavement. Green fire counts too (`0x0D` `0x0F`), also where BG1's wall is added over it. Outdoors a moving thing with as much blue and green as red is a pennant, no flame (`0x62`) | the cluster | seen: the village's fire pit, the hut's hearth |
| Window | BG1 cells behind BG2 that are there only to be added by colour math: daylight on a wall. Only indoors: outdoors the sun does that. More than two in a room are none unless they lie 160 px or more apart (a room with nine huts): there BG1 is added for something else | the cluster | seen: the hut's window |
| Window by name | a `Window` line of the room ([world.md](world.md) §4): the halls of `0x0E` `0x14` `0x6F` `0x72` `0x7D`, the stained glass of `0x10`; `Slit` lines for the castles' slits, `0x0F` `0x71` `0x72` `0x75`. Then what the rule above found there does not count | the line | seen |
| Well | a `Well` line: a round opening in the ceiling (`0x6D`). Daylight falls straight down through it (`Shaft`), and shows in the damp air (`Mist`). A body of faces in it gets it by how far it looks up, none under its own overhang (`Under`), and only 0.42 of the floor's share (`kPainted`), since its drawing has light and shade already: Aquagoth was twice as bright as drawn. While a flash turns all colours white, the shades of form go with them | the line | seen |
| Shine | a `Shine` line: a lamp, a display, a heater, a laser gate. Its light has the colour of its bright dots, on either layer, and is there only while there are enough of them: a dark screen gives none (`Shine`). A pale grey-green screen throws green light, purer than painted. The line's number is its reach: 144 px for the heaters of `0x42`, 96 as usual. Below 0 the light lies under a grating and shines upwards (the vents of `0x73`); what one sees of such a glow is painted dark, so less is enough. The dots shine themselves too. In `0x46`, a `colours=1` guard on the whole machine prevents its moving fans from becoming a pool, followed by three shining rects for the two Tesla coils and the Evermore machine core | the line | seen: `0x42` `0x43` `0x45` `0x46` `0x47` `0x71` `0x73` `0x7E`; `0x00` only while its gates are off |
| Lifting beam | a `Beam` line, see *The lifting beams* | the line | seen: nine rooms |
| Weapon | the green dots of the Boy's sprite while one of the act 4 weapons is equipped (`$235F` = `$08` `$10` `$18`). They shine themselves too | one | seen: sword, axe, spear |
| Aura | the Boy's or the Dog's palette, against the one they had while nothing worked on them: what got brighter is the glow's colour. Not the flash that says "rested" (`$0B4D` Boy, `$0B4F` Dog): a sign to the player, no light | the character | seen: a blue spell; Defend's orange outline |
| Teleporter | bright sprite dots of the *stand-in*, a character without a body on which scripts play effects (record 25 of the character table, entity `+$60`), indoors and shadowless only: orange while the disc wakes, blue as it carries someone off. Outdoor `PLACEHOLDER` NPCs and animals (cat, buggy lady in `0x31`/`0x32`) never glow | the entity | seen: the disc of `0x64` |
| Torch in the dark | BG1 is darkness with a hole round the Boy (`0x4B`): the hole goes, he carries a torch that shows as much of the ground as the hole did (owner, 2026-12-31; until then a lamp lit the whole picture): all alike to 0.55 of the hole's width (`kTorchFull`), nothing at 1.45 (`kTorchEnd`), round his body as the hole is, not round the flame. The flame is never still. The light from everywhere is next to none (0.02), and people have at least two thirds of theirs only as far as the torch reaches (`people`, `TorchLeft`; owner, 2027-01-01: enemies outside the light are not to be seen). The game draws some enemies over its darkness, the rats and skeletons in full; until then 3D showed all of them at 0.6. Damage numbers stay readable everywhere. It stays for the room once seen, since the layer repeats every 512 px. Without rays the game's own darkness is drawn. It leaves no glint on water: straight above it that was a white blot | one | seen |
| Light on water | what falls on it goes into it for the most part (`kInWater`, 0.45), a lamp's as well as the daylight in the well of `0x6D`. Lamps of effects (`kLightEffect`: sparks, bursts) throw no image on it, their sprite is mirrored already and the image came out as hard white squares (2027-01-01). Nor the cave lamp's: it is all there is to see by, and the river of `0x4B` says where the way ends, blue as in 2D. However dark and plain a tile of water is, it is no nothing (`Drawn`): the light left black squares in the well's pool | – | seen |
| Effect | while a spell plays, or indoors for cyan-blue electric arcs (6+ dots with `b >= 24 && g >= 14 && b >= r + 12`): clusters of bright sprite dots that belong to nobody, matched to the nearest light of the frame before | given on first sight | seen: two spells, Tesla/lightning arcs in `0x46` |

A light is `{ id, kind, x, y, z, vx, vy, vz, r, g, b, radius }` (`M3dLight`), in room pixels and pixels a frame. Colour and
strength come from the bright dots themselves. Both are eased, so a flame flickers and does not blink; a light that goes out
drifts on along its last velocity while it fades. An effect drawn over a wall is moved towards the viewer until it is in front
of it. While a ring menu is open its icons do not count.

`SOE_MAPS3D_LOG=1` prints all lights every 30 frames, `=2` every frame.


## Relief

The mesh has a corner every four pixels, and dark rooms (the village `0x25`) have no sun: evenly lit from everywhere, a ring of stones was a carpet with stones on it. Two things
give form back, both once per game pixel, with the option *Relief*:

- **The drawing's own form** (`src/soe_maps3d_relief.c`): what is painted bright stands out, what is dark lies deep. The slope of the smoothed brightness (its root, so that night drawings count)
  tilts the surface before any light is added. Not across an edge in depth, and not under snow.
- **A sky with a direction** (`form` in `Rays`): it is brighter over the left shoulder, where the pictures are drawn as lit from. Level ground keeps its brightness exactly; what turns away
  loses up to half. Near something tall there is less of it, asked in six directions 16 px away and between the nodes. Under a sun the effect is about half.

Painted light is no form: a painted shadow counts as a hollow.

## Rays

One sample per game pixel, for the finished picture:

1. The depth buffer gives the pixel's place in the room, its neighbours give the surface's direction.
2. Outdoors one ray goes to the sun (upper left, as the art is drawn; its direction is a value in `M3dLighting`, so it can move), dimmed by the clouds. One ray goes to each light in reach.
3. The way to the light leads over the room's heights (`M3dWorld.top`: [world.md](world.md)); inside, walls have no top. How narrowly it clears
   an edge makes the shadow soft.
   **What has air below it stops the sun, not a lamp** (`M3dWorld.crown`): a tree's crown beside its trunk (more than 24 px of air), wood one walks
   beneath (a room with a `Plane` line and a `Rock` thickness), ribs that fill less than 0.6 of their outline. Of a crown only the trunk
   stands in `top`. Where the ground rises towards the viewer, the rows between two nodes are filled; left empty they were combs of shadow.
   **Pipes, globes and instruments are no heights but rods and balls** (`src/soe_maps3d_rod.c`): *Pipes, globes and instruments stand free* in [props.md](props.md).
4. Characters are cards facing the light with their sprites' silhouette, so the Boy throws a shadow shaped like the Boy. Whoever flies or leaps throws his from the place where the game's own black shadow lies (`lift`), or he has two.
5. **Whoever carries a light throws no shadow in it** (`carrier`).
6. **Light goes down a ledge, not up.** A light remembers the floor it burns over (`floor`): what is no higher does not stop it. A ledge,
   outdoors, is a band of blocked terrain up to 56 px deep between two floors; it stops light going north, up the face, and none going
   south (`M3dWorld.top_down`).
7. **What glows shines itself.** Sparks and the outline of someone under a spell take no shade and get a halo of their own colour (`Halo`).
8. Colours are multiplied. Lit black ground also gets a little light added, or a spell at night would light nothing.

**Soft shadows** (`Soften`): the heights that throw shadows are squares of 4 pixels, and so were the shadows' edges: teeth, stairs, black blocks. For each spot the
light that arrives and the light that would arrive without obstacles are blurred alike (only near a shadow, most of the picture has none), 5 pixels to each side and never over an edge. Their quotient is the shadow, so
the drawing itself stays sharp. About 1 ms a frame at 3x.

**Lava** (`src/soe_maps3d_lava.c`): a molten surface is no row of lamps, it glows all over. Its dots are found once per room: the plain orange fill, 12 cells
or more of it, and water someone described as shining. They shine by themselves, a little brighter than painted. Slow swells run through the glow,
and bubbles rise, grow bright and burst, each at its own time. What lies near is lit by a wide soft warmth without shadows (`M3dLavaHeat`):
a lake shines from everywhere at once, so it has no hard shadow. Round small islands BG1 paints the lava, in the lake's colour: that glows too. Small pools
painted with many colours count only where a line calls them pits ([terraces.md](terraces.md)); such a pit is a fire in the floor, and gets one strong warm lamp over
its middle besides (`M3dLavaLamps`), so whoever stands beside it throws a shadow. Before, one lamp per block of lava threw stripes over the rock.

**A window is a beam, no lamp, and the beam has the window's shape** (`Look`, `Beam`, `Dust`, `Through`). Daylight enters through the panes and falls straight down into the room, growing a little wider and softer, onto the
floor, the tables and whoever stands in it. What bars, lead or twigs keep out stays dark all the way: one sees it as streaks in the dust and as a pattern on the floor. What comes through a coloured pane has that pane's colour.
- *The panes* (`Look`): once per window its picture is read dot by dot from the tiles on the screen. Light dots are glass, darker ones are bars. That makes a mask in three colours, purer than painted, because the drawing mixes every
  colour with white glints. It is kept in four softnesses: the further below the window, the softer the one that is asked. Read again when a colour the window uses changes, freed with the room.
- *Which colour is glass* is plain where the window is painted on the wall. In the rooms where the game adds a layer of light (`0x0C`, `0x18`, `0x34`, `0x51`) one layer holds only light, on the wall below the window too; `PaneOf` finds the
  colour behind the brightest light, and keeps its patches of some size that lie high enough. Twigs are a dot thin there and count as thicker, or their shadow would be gone before it reaches the floor.
- *The dust*: 16 looks along the line of sight, only within the beam. *The wall* gets little: as a lamp before the wall a window burned it white and left the floor dark. *The glass itself* shines by its own dots, not by the bars between.
- *The sun stands where the artists had it.* They painted the light of their windows too: straight into the room, never aslant, but not equally steep in every room. So a window's line says how far its beam goes in for each
  pixel it falls (`v`, in hundredths; 80 without a line): 35 in the tall halls `0x0E` `0x6F` `0x72`, 98 to 115 for the slits, 110 in the houses of `0x7D`, 150 at the Tinker's. Windows in one wall must throw their patches on one row:
  if they do not, the wall is wrong, not the light (`0x7D`: a bucket beside a bed pulled the first window forward, `Proud` in [halls.md](halls.md)).
- *The painted light goes* while ours is on (`src/soe_maps3d_rays.c`), or there are two patches below every window. It is painted in two ways. As a layer that is only light and is added to the one with the wall and the floor:
  from each window downwards as far as it hangs together, that layer is left out, also for whoever walks through it. The shine on the glass stays. Or as a floor of brighter tiles: `Lit` lines name each of them and the plain tile it stands
  for, and it is exchanged up to 8 cells below a window. With the light off and in 2D the room is as painted.
- *Not every window is stained glass.* At the Tinker's one looks out of an opening onto a roof under a brown sky, and its light was red and green. 1000 more in `v` says that nothing but clear air is in it: white light, evenly over all of it.
- *A slit is a window in a thick wall* (`src/soe_maps3d_slit.c`): four dots wide, and towards the room the wall goes apart in slanting sides and a sloping sill. The artists painted the light on these stones as bright as the opening,
  and all of it was taken for glass: three bars of light and a broad patch where the game has a thin streak. A `Slit` line now cuts that niche into the wall, three quarters as deep as its sill is high in the drawing, and every dot keeps its
  place in the picture. The light comes through the opening alone, in two ways: the sun as a slim beam over the sill (`Beam`, `Dust`), a little wider with every pixel, for the sun is no point; and the brightness of the sky (`M3dSlitSky`), which
  the sides and the sill catch the more the nearer they are to it, and of which a faint fan reaches the floor. With the four dots alone the streaks lie where the artists painted them, in `0x0F` `0x72` `0x75` to a few pixels; in the
  northern hall of `0x71` (`v` 60) theirs is longer than any sun could make it.
- A pane is wide, so what stands before it throws a soft shadow: each spot looks at five places across it (`SeesWindow`) and is as bright as many of them it sees. Asked of the
  middle alone, furniture cut the patch on the floor into black blocks and stripes. Dots that are painted bright take less of the light, or a painted patch would turn white.

**The light ends softly in the black** (`FindRoom`, `Room`). Once for a room it is reckoned how far each node is from anything drawn; within 12 pixels the light fades out, node by node (by whole cells its end was a row of squares). Asked anew for every pixel by
looking round, it fell off in squares. Black is what is black or a grey nearly as dark: dark earth has a hue and is ground (`Unlit` in `soe_maps3d_world.c`).

**What is drawn dark is not darkened further** (`w->drawn`: the mean of everything that is not black). A room with fires loses up to 43 % of its light so that they show; in the cellar `0x74` and
the ruins `0x29` that left nothing to read.

**A scene without the Boy and the Dog** keeps the brightness it was drawn with (`lone` in `LightUp`), unless more than two lamps burn in the picture. Evening, clouds and "a room with a fire is dark" count on
their lamps. The first picture of the story (`0x02`) was hardly to be seen.

**What shines is never darker than painted** (`M3dWorldShines`): embers, a sign. Only its bright dots, so letters stay readable.

**A burning trench** (`Blaze` lines, `0x1D`): fire along a whole wall is one light, the brightest in the room. A line without `colours` names a strip of ground that
burns and how much it darkens what lies beside it (`v`, hundredths); a line with `colours` sets that many lamps along its strip, `v` hundredths as bright as usual (0: 100). `src/soe_maps3d_lava.c` does the rest:

- *The lamps* stand in the flames at the height of the tongues (`Blazes`). One lamp for every 24 to 48 pixels of fire, all along where fire is drawn and nowhere else: with nine for
  1024 pixels one saw fire that gave no light (owner, 2026-12-30). A lamp is as bright as its share of the strip is long (`kGlow`), so more of them do not make the room brighter. They flicker, each in its own time.
  Whatever stands at the trench throws a shadow away from it: fence, pillars, Boy, Dog. One lamp gives one sharp shadow, many of the same strength none, so high tongues are strong (`v` 240 to 290) and the low fire between them weak (40 to 100).
- *What it costs*: each reaches 156 pixels (`kLampReach`), so a place in the ring asks a few of them. A room holds 40 lights (`kM3dMaxLights`). A run of dots asks only those bars that can stand between it and the lamp
  (`M3dFacesBetween`): with its look at the boxes, and two bars fewer, the 15 new lamps cost 5 % of a frame instead of 31 %. Compare the instructions of a frame (`/usr/bin/time -l`), not its milliseconds: those say how busy the machine is.
- *The dark* (`M3dLavaDark`): beside a great fire the eye sees the rest darker. The light from everywhere loses up to 60 % near the strip and nothing farther away, only then the lamps can be bright without washing out the picture. The game paints
  the same shade along the trench; the room takes it off (`clean`), else it would be there twice.
- *Left out*: the warmth lava gives, and the lamps the moving tiles would become. Both together painted the whole ring red.

The flames themselves are faces that keep their own colours ([faces.md](faces.md), `air` and `day`).

**A great fire in a bowl** changes like a pool of lava, and would shine as weakly. White heat in more than a fifth of a small patch makes it a flame.

**Bars throw a grid** (`M3dFacesClear`, [faces.md](faces.md)): a gate or railing described as `bars` is asked dot by dot, for the sun and for every lamp. That part of the
sun's shadow stays out of *Soft shadows*, or the bars would run together. The further the bars are from the place, the softer their edges, and even in the middle of one a little light is left. Planks of a bridge are such
bars too: they lay as one dark plate on grass and water, now each throws its own stripe, on the water as well, and all of them move with the sun. The shadow the game painted there has to go (`clean`), or there are two.

**A front is not half as bright as the ground** (`Lift`): a tall wall turns away from the sky, counts what rises behind it as a corner, and takes the sun at a slant. Each takes a
little, and a picture full of house (`0x03`) had 53 % of the drawing's light left. So the room's part of the picture is added up once a frame, and as far as it is darker than 90 % of what level ground gets
in the same light, dark places are lifted, the darker the more. What is as bright as the ground does not change. Evening, clouds and a room darkened for its fires dim that ground too, so they stay.

**People stand out in the shade** (`Gather`, 2026-12-31): out of doors a shadow takes a third as much light from people as from the ground. The game draws them as bright beside a cliff as on open sand; with the full
shade they had less than half their light there (`0x59` `0x5B` `0x68`), and one lost sight of them. Indoors and at night the dark stays theirs.

**Ground that climbs is as bright as level ground** (`Climbs`, 2026-12-31): one walks on it and it is painted like the ground beside it. By its lean to the sun the lawn between two levels of `0x65` was a third darker, a stain with ruled edges. Roofs and rock keep their lean.

**Upright faces keep half of their light in the shade** (`Gather`, `steep`, 2026-12-31): out of doors a shadow takes half as much from what stands upright as from the ground. The artist gave rock, planks and statues their dark side already, and with the full
shade on top a bank that turns from the sun was black (`0x07`, 17 to 21 of 255), the ship's planks (`0x68`) and the rock of `0x65` nearly so.

**Black stays black** (`kBlack`, 2026-12-31): what is all but black on an upright face or on a wall's top (over `kOverhead`) is a doorway or the nothing behind the wall. No lamp makes it brown; two torches at the way into `0x29` lit two slabs beside the stairs. Black *ground* does take a lamp: night is drawn that dark.

**A dark drawing is taken for night:** more than one node in twelve black, and the ground one walks on dark too (`kDay`: the mean of red + green + blue over the walkable ground that is not black; 13 at most by night, 17 and more by day). Black *round* a drawing is no night: for it the hedges of `0x19`, the rocks of `0x1B`, the bridge of `0x7A` and eleven more rooms threw no shadow until 2026-12-28. `sun` in a description says it by hand (`0x02` `0x03` `0x31`).

**A fire is not shaded by its own bowl** (`near`): tops within its own cells do not count. Before, the hearth's rim cut a black rectangle into the floor.

**Furniture is round in plan** (`OccupyBodies`): a free thing of up to 7 by 5 cells stops light as an oval, as deep as it is drawn, not as a board. What is drawn as single blades (fewer than two thirds of its own squares: reeds, thorns) stops it only with the tuft at its foot; as full ovals the reeds of `0x01` and `0x66` stood in their own shade, half as bright as in 2D, with a dark disc behind each.

**A light burns where it is drawn.** Its height is that of the highest drawing beside it, so a candle's light sits at the flame and not at the candlestick's
foot or in the wall behind. A flame on a cutout (`Card`) burns where the cutout hangs (`M3dBlockFront`). Only the wall itself reaches the ceiling, not the furniture before it; otherwise each candlestick threw a shadow up to the ceiling.

**Clouds** (`Cloud`, option *Cloud shadows*): smooth noise in two sizes drifts over the room at 0.14 pixels a frame and takes up to 55 % of the
sun. Weather can close them, move the sun and colour its light: [weather.md](weather.md). A place is dark where its way to the sun crosses a cloud, so a shadow climbs a cliff correctly. Asked for by the owner instead of the
bright patches there were outdoors: water, pale sand and window tiles taken for lamps. Outdoors only warm colours are fire, and pale sand is none.

**A wall does not darken itself** (`skin`): the last 40 pixels before a steep face count as the wall it belongs to. Asked of a single spot, it
changed from column to column: streaks on round walls, black patches beside torches. A lamp nearer to the wall than those 40 pixels is judged by its way through the
wall's own 10 rows instead (`OwnWall`): its light ended in a hard upright edge (`0x60`). An edge that is gone with `SOE_MAPS3D_LIGHT=off` is ours, not the artist's.

**Each lamp looks round once, instead of a march per pixel** (`LookRound`): in 512 directions it notes, every 4 pixels outward, the
steepest top so far. A pixel is dark where that top is steeper than the way to the pixel: one look into the table. Marching from every
pixel cost twice the time and gave the same picture by eye. The sun's rays still march; where nothing within 16 pixels comes near
(`near_top`) they take those 16 at once.

**Bright is not white** (`kEasy`, `kMost`): where many lights meet, the light on the room nears a limit and the drawing stays visible. **The black
around a room takes no light** (`Room`): it fades out there within a few tiles, so no edge shows.

It runs on the processor, in bands on up to eight threads: it works with every video backend and without a window, so tests see
the same picture as players.

## What stays is kept (2026-12-25)

Most of a room never moves, so most of its light need not be asked again. What makes a frame cheap:

| Kept or saved | How |
|---|---|
| How much of the sun reaches a place, how shut in it is, whether it shines by itself | `Kept`, one entry per map pixel in a table that goes round every 512 pixels, and one for each of the two layers. Asked again when the room is measured again |
| What a window throws there: its dust, its glass, how much of each fifth of it a place sees | `Pane`, the same, for up to six windows. Characters are asked every frame |
| The sun that creeps on | its new way goes round 32 rows of the map one after the other, so no frame pays for the room |
| What a lamp sees around it | `LookRound` only when it has moved half a pixel |
| Clouds | one table, a dot every 8 pixels, read between the dots |
| Which lights and characters can matter | asked once for a run of 16 pixels, not for each (`FindNear`, `Between`) |
| The arithmetic of a run | for all 16 pixels side by side, in loops the compiler turns into vectors (`Shines`, `Apply`) |
| Fog, mist, sunbeams | asked at every fourth pixel, read in between where that is one surface (`AirOfRow`) |

Two bands that touch may meet at one map pixel. So every second band is lit first and the rest after it (`Job.odd`): no two threads write there at once, and the picture is the same every time.

**The lifting beams** (`Beam` lines, `src/soe_maps3d_beam.c`). The game paints them flat on the wall, a white shape. The owner found that boring and wanted them gone from the background. The wall
is whole behind them on BG1, so it is shown without them; the beam itself is drawn after the light, as a column that stands free: a shell of light, bright at its edges, two bands that wind up around it, sparks that rise, and
rings that leave its foot. What stands before it covers it, who is carried stands in it. It lights the floor a little. The last 32 rows below it are the plate one lands on: level floor, whatever the rules take it for.

**Acid** (an `Acid` line, `0x7E`) is the lava's rule in green: it glows and boils by itself and lights what is near from below (`M3dLavaGreen`). In the game's picture it looks like green lava (the owner's words).

**Without 3D:** *Depth: None (2D)* draws the game's own flat picture. The heights still exist, so light and shadows are the same.
Faces are not drawn then, but the light goes by them (`LightDepth` in `src/soe_maps3d.c`, `M3dFacesFlat`; 2026-12-30). Before, it saw a rock without its rim and its walls, only the lifted tops of the sheet, and between them and the drawn rim lay dark steps of four dots:
the owner's "weird and blocky shadows all over the place" (`0x59`, and every room with faces). They are measured once for each dot of the game's picture, and anew only when the camera moves or the room changes.

## Next: what should shine

Asked for by the owner (2026-12-23), open: a glow per spell element where the particles are too small to see. Done on 2026-12-24: god rays
through the jungle's canopy and a sun that moves ([weather.md](weather.md)).

## Next: a shader

The host can take over drawing (`render_hd_surface`, `present_hd` in snesrecomp's desktop host), so this can move to the GPU
without changing snesrecomp. The shader needs what already exists: the picture, its depth, the owner of each dot, the height map as a
texture, and the light list. Worth it for light per window pixel, bounced light, and slow processors. Not started.

## Bodies ask for themselves (2026-12-28)

The height map knows one height a dot, and the ground's mark (water, nothing, night) belongs to that. A body before or above it is something else. So each painted dot carries what it is (`src/soe_maps3d_model.h`):
ground, roof, thing or day. The fade towards places nobody painted and the waves' light are for ground only; before, the whole pyramid of `0x06` was too dark with a hard edge, and rocks at a chasm were black.
`day` dots get even daylight and no lamp. The marks go away after the light, so nothing that draws later sees them.

## Many torches, and torches on faces (2026-12-30)

**Why.** The owner saw a room full of painted shadows and no sign of the light (`0x1E`). It was there, but it could not be seen, for four reasons:

- **Fourteen torches, each reaching through the whole room.** All of them lit every place: the floor was twice as bright as drawn and orange, and a person's shadow took away one lamp of fourteen. Now a torch reaches less far the more
  others hang near it (`Alone` in `src/soe_maps3d_light.c`: 230 pixels, divided by 1 + half the sum of (1 - distance/230)² over the others). Pools of light with dusk between them, and the shadow of the Boy before a torch measured 40 % darker than the floor beside it (before: a tenth).
  21 other rooms have such crowds and changed (two places of each of 126 rooms compared): `0x0E` `0x0F` `0x11` `0x28` `0x29` `0x2A` `0x2B` `0x2C` `0x2D` `0x3B` `0x3F` `0x4D` `0x55` `0x56` `0x57` `0x58` `0x6F` `0x71` `0x72` `0x77` `0x78`. Most were far brighter
  and more orange than the drawing and are nearer to it now (the pyramid's maze and the throne room most of all); `0x58`, `0x71` and `0x72` were darker than the drawing already and lost a little more.
- **Torches lay on the floor.** Where a face shows the wall, the sheet below it is bare and has the floor's height. `M3dFacesFlame` asks the faces how high the flame hangs, and counts where that is higher than the sheet.
- **Walls nobody saw** stood before two of them ([faces.md](faces.md#described-in-part)).
- **Only the bench and people threw shadows.** A round thing made of faces throws one if its faces say `"casts": "solid"`.

Shadows the artists painted stay beside the computed ones unless the room says where the same floor lies in the light: `clean` cells without `under` in its `shape.json`. They count while the mod computes shadows, now also in a room described in part.

## Rock below its own lip, and the ground at a flower's foot (2026-12-31)

- **Rock faces were black in the swamp** (`0x65`, half as bright as drawn). The land on top reaches 12 to 15 pixels further south than the rock that carries it, so in the heights that stop rays the face lay inside its own land. Lamps had an allowance for that
  (`skin`), the sun had none. `PastLip` in `src/soe_maps3d_light.c` starts the sun's ray before the lip, at most 20 pixels out. And land drawn on both layers (`meant` 4) counts as solid, not as a crown with air below it (`Occupy` in `src/soe_maps3d_world.c`).
- **Black dots at the feet of small flowers.** Which way a surface looks is measured to the dot two further on, on the side whose depth is nearer. A flower's head two rows above can be nearer than the grass two rows below, and then the grass looks down.
  `Towards` now asks whether the dot between lies in line, and takes the dot next to it where neither side does. Seen in every room as cleaner edges; all 127 rooms were compared at three places each.

## Shadows below 0, and what blazes (2027-01-01)

- **Shadows below 0.** The height field (`Clear`) is still asked from height 0. Rods, bars, spikes, figures and rides are asked from the true height, but only on water deeper than 24 (`kDeep`). Asking so for every point below 0 changed some 50
  rooms. So the shadow of a bridge's deck or a bank on a deep river still lies as if the water were at 0.
- **Blazes** (`BlazeLight` in `soe_maps3d.c`): bursts, the open energy core and the living sparks are the light there is. Their bright dots shine, they light what is near and have one round halo each (`M3dAura`). Bursts are known by the
  stand-in's animation script (`$C9:58B0` to `$C9:5A9D`), the core by its own (`$C9:17AF` to `$C9:17FE`: opening and open; closed it is none), sparks by their character record (`0x4B`). So every burst of these scripts glows, wherever it is played.
- **Magical faces are no window** (`M3dFacesNoWindow`): BG1 is added behind the stones of a hidden bridge as behind daylight in a window. The program threw stained light from them, coloured stripes on the ledge below.

## Known faults

- Window glow and indoor fire light (2026-12-29): `M3dLightOver` keeps `floor = w->level[node]` for low indoor still emitters (eliminating square shadows around fire bowls and letting stump tables cast shadows); indoor `kEmitStill` reach is `230` for a torch that hangs alone (*Many torches*); `PastCasters` dims window rays more softly (`0.05f`) and `Dust` fades horizontally over `kEdge` so shafts never end in hard vertical slices; sunlit rooms (`kLightWindow`/`kLightWell`) brighten `mood.dark` to `0.35f`.
- Lamps that never change (stained glass, machines) give light only where someone described them; described so far: 8 rooms by tiles, others by `Shine` lines. The small screens of the shops in `0x54` have none.
- The glow above the vents of `0x73` is still painted on the wall as well. Later it should come from the light and a bump map (the owner's wish).
- A lightning strike lights as an effect, not the whole sky.
- Effects outside a spell (explosions of bosses, switches) are not lights yet.
- Slot positions are read a frame early or late now and then: a light can jump by a few pixels.
