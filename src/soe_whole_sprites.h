/* Whole sprites (docs/mods/whole-sprites.md): nobody ends at the border of the old 4:3 picture. Presentation only. */
#ifndef SOE_WHOLE_SPRITES_H
#define SOE_WHOLE_SPRITES_H

#include "soe_ws_sprites.h"

/* Is it on: whoever the 4:3 view shows a part of is drawn whole wherever the picture goes on. */
int SoeWholeSprites(void);
/* How those are drawn whom the game keeps in memory outside the 4:3 view. */
SoeWsLook SoeWholeSpritesBeyond(void);

#endif
