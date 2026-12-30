/* Whole sprites (docs/mods/whole-sprites.md): nobody ends at the border of the old 4:3 picture. Presentation only. */
#ifndef SOE_WHOLE_SPRITES_H
#define SOE_WHOLE_SPRITES_H

#include "soe_ws_sprites.h"

/* Is it on: everybody the game moves is drawn whole wherever the picture goes on, also outside the 4:3 view. */
int SoeWholeSprites(void);
/* How the inactive ones are drawn: in memory, but put to sleep because they are far away. */
SoeWsLook SoeWholeSpritesInactive(void);

#endif
