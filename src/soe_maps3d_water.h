/*
 * 3D maps, living water (docs/renderer/water.md): waves on the pools somebody described (kWater tiles), what one sees through
 * them and in them, and how they throw a light back.
 */
#ifndef SOE_MAPS3D_WATER_H
#define SOE_MAPS3D_WATER_H

#include "soe_maps3d_world.h"

/* After the room was measured: finds its pools and their bed. */
void M3dWaterFind(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2);
void M3dWaterForget(void);
/* Someone (`who`, below kM3dMaxWaders) stands at a map pixel: whoever moves in the water makes waves. Not in water that lies
 * below its rim or that the game lets nobody into, and not on a bridge over it. plane: the collision plane they are on, which says whether
 * they are on this storey at all or go below the water, or above it, where two ways cross. */
enum { kM3dMaxWaders = 64 };
void M3dWaterTouch(const M3dWorld *w, int who, float x, float row, int plane);
/* They go below what lies there, through a tunnel or a whole pipe: the water mirrors nothing of them. */
int M3dWaterOver(const M3dWorld *w, float x, float row, int plane);
/* Who is mirrored: the dots `id` of a sprite picture (screen pixels), standing with the feet on map row `feet`; wades: so much of them is under water; grey: drawn in grey; level: the height they stand at. */
typedef struct M3dFigure { int id, x0, y0, x1, y1; float feet, wades; int grey; float level; } M3dFigure;
typedef struct M3dFigures {
    int count, scroll_x, scroll_y;
    const uint8_t *owner, *dot;  /* `pitch` a row, within every figure's box */
    int pitch;
    uint32_t colour[2][256];     /* [1]: of those who are drawn in grey */
    M3dFigure figure[kM3dMaxWaders];
} M3dFigures;
/* Something small falls on the water at a map pixel, `hard` as a push; 0: one sees no water there. */
int M3dWaterDrop(float x, float row, float hard);
/* How deep someone stands in the water at a map pixel, 0 beside it or above it. sure: they are there even where the game lets nobody stand. */
float M3dWaterWade(const M3dWorld *w, float x, float row, int plane, int sure);
void M3dWaterFigures(const M3dFigures *f);          /* for the next paint; the caller keeps it */
/* A frame further; then paints the pools into the model's textures, over the art that is there. */
void M3dWaterPaint(const M3dWorld *w, M3dModel *m, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const M3dColours *c, const uint8_t *seen);      /* per cell: one sees it */
/* The slope of the water one sees at a map pixel; 0 where one sees none. */
int M3dWaterSlope(float x, float row, float *across, float *down);
/* How much of a light's mirror image this liquid gives back: slime is dull. */
float M3dWaterShine(void);

#endif
