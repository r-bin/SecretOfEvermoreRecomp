/*
 * 3D maps, the flights: building with a few shapes (docs/renderer/flight.md, *Landmarks*). What stands on the land is put together from them in
 * soe_maps3d_marks.c and soe_maps3d_town.c. Each piece has a place of its own, may be turned, and measures up from its ground.
 */
#ifndef SOE_MAPS3D_MASON_H
#define SOE_MAPS3D_MASON_H

#include "soe_maps3d_flight.h"

/* Rows of CGRAM, light to dark; the last three are the yellows of a fire. */
enum { kGreys = 32, kBrowns = 40, kGreens = 48, kBlues = 56, kPurples = 64, kFlames = 72, kReds = 80, kSands = 88, kBlacks = 96, kYellow = 101 };

/* What a face is made of: see M3dFace. */
typedef struct M3dStuff { uint8_t colour, other, look, grain, shade; float size; } M3dStuff;
typedef struct M3dWay { float x, z; } M3dWay;
typedef struct M3dStep { float wide, up; const M3dStuff *of; } M3dStep;       /* one storey of something turned or stepped: how wide it is there, how high, and what leads up to it */

typedef struct M3dMason { M3dLand *l; M3dMark *mark; float x, z, c, s, up; int first; } M3dMason;

#define kAlways 1e9f
#define kNearOnly 190.0f                /* battlements and the like */

int M3dMasonBegin(M3dMason *m, M3dLand *l, float x, float z, float turn, float until);     /* 0: no room. Its ground is the land's there */
void M3dMasonEnd(M3dMason *m);                                                              /* for shadows and for the camera */
void M3dFourSided(M3dMason *m, const float a[3], const float b[3], const float c[3], const float d[3], const M3dStuff *of);   /* clockwise as one looks at it */
void M3dRing(M3dMason *m, const M3dWay *low, float low_up, const M3dWay *high, float high_up, int n, const M3dStuff *of);
void M3dLid(M3dMason *m, const M3dWay *w, float up, int n, const M3dStuff *of);
void M3dBox(M3dMason *m, float x0, float z0, float x1, float z1, float low, float top, const M3dStuff *side, const M3dStuff *roof);
/* From outside at the bottom over the top to the inside: rings of n corners round (x, z). The last lid only if it is wanted. */
void M3dTurned(M3dMason *m, float x, float z, float deep, int sides, const M3dStep *step, int steps, const M3dStuff *lid);     /* deep: how much deeper than wide */
void M3dStepped(M3dMason *m, float x0, float z0, float x1, float z1, const M3dStep *step, int steps, const M3dStuff *lid);     /* the same over a rectangle; wide: how far inside it */
void M3dGable(M3dMason *m, float x0, float z0, float x1, float z1, float low, float eaves, float ridge, float over, const M3dStuff *wall, const M3dStuff *roof);
void M3dBeam(M3dMason *m, const float from[3], const float to[3], float thick, float thin, const M3dStuff *of);
void M3dTeeth(M3dMason *m, float x0, float z0, float x1, float z1, float up, int four, const M3dStuff *of);     /* battlements, along two edges or all four */
void M3dGroundUnder(const M3dLand *l, float x0, float z0, float x1, float z1, float *low, float *high);

void M3dTown(M3dLand *l, int tile, int tx, int tz);                /* soe_maps3d_town.c: houses, huts, tents, booths */
void M3dKeep(M3dLand *l, int tx, int tz);
void M3dArena(M3dLand *l, float x, float z);
int M3dInNobilia(float x, float z);

#endif
