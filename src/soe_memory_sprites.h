/*
 * The sprites the game would draw for what it holds in WRAM, made from the ROM: for whoever draws more than the game puts into OAM
 * (src/soe_ws_sprites.c, src/soe_maps3d.c). Reads WRAM and the ROM, writes neither. The facts are at the top of the .c.
 */
#ifndef SOE_MEMORY_SPRITES_H
#define SOE_MEMORY_SPRITES_H

#include <stdint.h>

enum { kSoeSpriteSide = 128 };      /* the largest sprite edge made */

/* A sprite record's box round its origin and its number of chunks, 0 when there is nothing to draw. */
int SoeSpriteBox(uint32_t sprite, int *x0, int *y0, int *x1, int *y1);
/* How many of its chunks lie in the 256 x 224 dots the game draws, with the origin at (x, y). */
int SoeSpriteChunks(uint32_t sprite, int x, int y);
/* The record as a picture: per dot its CGRAM entry (0x80 to 0xFF), 0 transparent; *x, *y where its corner lies from the origin. `dot` holds
 * kSoeSpriteSide x kSoeSpriteSide. 0 when there is nothing to draw. */
int SoeSpriteDots(uint32_t sprite, uint8_t palette_slot, uint8_t *dot, int *x, int *y, int *w, int *h);
/* The same into a picture of `most` x `most`: no record is larger than kSoeSpriteMost (the idol that carries Rimsala is 128 x 160). */
enum { kSoeSpriteMost = 272 };
int SoeSpriteDotsIn(uint32_t sprite, uint8_t palette_slot, uint8_t *dot, int most, int *x, int *y, int *w, int *h);
/* Whether the game draws the entity where it stands, and with which OBJ priority: 3 over the canopy, 2 under it. */
int SoeSpriteDepth(uint32_t entity, uint8_t *priority);
/* Whether the entity, asleep, never wakes again: an enemy who has burst and whom a script still counts. His sprite is the last ring of smoke. */
int SoeSpriteOver(uint32_t entity);
/* A body made of parts (the bog's tar beast, the swamp's boss): each part a sprite of its own, x and y from where the body's own sprite would be drawn, the front one
 * first. How many; 0: an ordinary character. */
enum { kSoeSpriteParts = 9 };
typedef struct SoeSpritePart { uint32_t sprite; int8_t x, y, depth; } SoeSpritePart;
int SoeSpritePartsOf(uint32_t entity, SoeSpritePart *part);
/* What a character (its record in bank $8E) stands as at `facing`, 0 unknown. */
uint32_t SoeSpriteStanding(uint16_t record, int facing);
/* The entity's sprite now: its own, or as it would stand while the game never animated it. */
uint32_t SoeSpriteOf(uint32_t entity);

#endif
