# Whole sprites

Nobody ends at the border of the old 4:3 picture any more. Package `soe.enhancement.whole_sprites`, one feature (group Display), off by
default. Presentation only (plugin `soe.whole_sprites`): it reads WRAM and the ROM and writes neither.

## Why

The game puts no 8x8 or 16x16 piece of a sprite into OAM that starts at X = 256 or further right, and nobody who lies outside its 256 x 224 picture altogether
([../widescreen/sprites-and-cull.md](../widescreen/sprites-and-cull.md)). On a 4:3 screen nobody sees that. In widescreen and in the 3D maps the
picture goes on there, and people, boats and enemies were cut off at an invisible line.

## What it does

| Who | Drawn |
|---|---|
| The game shows a part of him | the rest too, in his colours, beyond all four borders |
| The game shows only some of his pieces because its room for sprites or for new tiles was full (3D maps) | all of them |
| He is awake, and wholly outside the 4:3 picture | in his colours |
| His body is made of several parts (the swamp's boss, the skulls in the tar) | every part, the nearer one before the farther |
| He is in memory, but inactive: the game has put him to sleep because the camera is far away | the option *Inactive characters*: greyscale (default), colour, not shown |
| He has burst, and a script still counts him (the raptors of `0x5C`): the game holds his last frame, a ring of smoke, and never wakes him (`+$10` `$0208`) | not at all |
| He stands outside the room, in the black, or waits in the map's first corner until a scene needs him (3D maps) | not at all |
| He was never awake, so he has no sprite yet | as the frame he stands in |
| Nobody's: numbers, rings, splashes, spells | as far as the game's own pieces of them reach over the border; the game holds no more of them |

Grey says: he stands still because the game does not move him, and turns to colour when he wakes. The game wakes everybody before they come into its
4:3 picture ([../widescreen/enemies.md](../widescreen/enemies.md)); *Whole room alive* keeps all of them awake, so there only those are grey whom it still holds back.

*Widescreen* has an option of its own for the margins, *Characters in the margins*. While *Whole sprites* is on, this one decides there; the
dark silhouettes of enemies still to spawn stay with Widescreen's option. In the 3D maps with depth everybody awake is there anyway, and *Whole sprites* adds the inactive ones.

## How it works

`src/soe_memory_sprites.c` makes a sprite record of the ROM into a picture (blocks, palettes, the depth the game gives it).
`src/soe_ws_sprites.c` puts such pictures into the margins of the flat picture. `src/soe_maps3d.c` keeps the PPU's sprites as a picture anyway, to stand each
one up on its own feet; that picture is now 384 dots wider on either side and 96 and 64 higher above and below, and `ReadBeyond` fills it from
memory. So those outside stand in the 3D world like everybody else, with a shadow, a mirror picture in water, and walls before them.

A body of several parts has bit 0 of `+$07` in its record and a list of up to nine parts, each with a sprite, a place and a depth of its own; the entity's own sprite is only one of them.
`SoeSpritePartsOf` reads the list (its header says where it lies). Where a nearer sprite covers a farther one beyond the 4:3 picture, the covered dots are remembered (`Cover`), so what flies
out of a mouth leaves no hole in it when the room stands them apart.

A sprite of memory and the picture on screen are a frame apart: both use the positions of the frame before
([../widescreen/progress.md](../widescreen/progress.md)).

`SOE_WHOLE_SPRITES=0|1` and `SOE_WHOLE_SPRITES_INACTIVE=none|grey|colour` win over the launcher.

## Whole in the 3D maps, always

With depth the 3D maps show more than the game's 4:3 picture, above all some fifteen rows more in the north, and a ferry ended there in a straight line. So with any depth everybody who is
awake is drawn whole, in his colours, also while this mod is off (`Completes` in `src/soe_maps3d.c`). What is left to the mod there: those who are inactive, and the 3D maps with *Depth: None*.

Another cause of pieces was a fault of the 3D maps too: somebody behind a wall of the flat picture, whom the game hides but for a few
dots, was drawn as those dots where the wall stands elsewhere in 3D (a dog in Nobilia was a neck and a paw). Now it is decided for the whole figure: if
one dot of him is seen, all of him is drawn, and only what stands before him in the 3D room covers him (`FindWhole`).

## MesenCE counterpart

None, and none possible: MesenCE draws nothing outside the game's own picture.
