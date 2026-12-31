/*
 * 3D maps, lava (docs/renderer/light.md): a surface that glows by itself, boils, and lights what is near.
 */
#ifndef SOE_MAPS3D_LAVA_H
#define SOE_MAPS3D_LAVA_H

#include "soe_maps3d_world.h"

/* After the room was measured: where its lava lies. 0: it has none. */
int M3dLavaFind(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint16_t *cgram);
int M3dLavaCell(int cell);                   /* this cell of the map is lava, or most of it */
void M3dLavaStep(void);                      /* a frame further */
void M3dLavaPaint(const M3dWorld *w, M3dModel *m, const M3dColours *c, const uint8_t *seen); /* Fluids surface pass */
int M3dLavaAny(void);
int M3dLavaGreen(void);                      /* it is acid, not molten rock */
int M3dLavaBlaze(void);                      /* it is the fire of `Blaze` lines: only lamps, and the dark round them */
void M3dLavaLamps(int scroll_x, int scroll_y, int extra);     /* the light of the small pits near the screen, each a lamp of its own */
/* How bright the lava at a map pixel glows, 1 as painted; 0: there is none. */
float M3dLavaGlow(float x, float row, float y);      /* y: its height, for the lava that goes on behind a rock */
void M3dLavaBehind(const M3dWorld *w);       /* once the heights are known: lava goes on behind rocks */
/* How much of its light reaches a place above the ground, 0 to 1: a wide soft light, without shadows. */
float M3dLavaHeat(float x, float y, float z);
float M3dLavaDark(float x, float z);         /* how much of the light from everywhere is missing beside a fire in a trench */

#endif
