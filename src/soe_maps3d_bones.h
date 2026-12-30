/*
 * 3D maps, debugging: the bones of a room, its lines without its paint (docs/renderer/bones.md).
 */
#ifndef SOE_MAPS3D_BONES_H
#define SOE_MAPS3D_BONES_H

#include <stdio.h>

#include "soe_maps3d_world.h"

/* Finds the lines of a model, once for every `stamp`: call it each frame with a number that changes with the shape. world: what the
 * surfaces are, for the colours; NULL: all are walls. handmade: a model with black round it on purpose, no holes are looked for. Returns how many lines there are. */
int M3dBonesFind(const M3dModel *m, const M3dWorld *world, int handmade, uint64_t stamp);
/* What is wrong with that model: jumps (edges that climb with hardly any paint, the worst in pixels and where on the map), tears in the
 * ground and where the first one is, places where a widget and a wall are one piece (grown), and how many of the game's dots showed nothing at all in the picture
 * drawn last. */
typedef struct M3dFaults { int jumps, x, row, tears, tear_x, tear_row, grown, grown_x, grown_row, dots; float worst; } M3dFaults;
const M3dFaults *M3dBonesFaults(void);
/* The room's own walls and slopes: how much of them (in square pixels) lies in each of the ways of M3dSlant, and how high the walls are, the commonest first: that
 * height and its share of all of them. */
enum { kM3dWallHeights = 4 };
typedef struct M3dWalls { float area[5]; int heights, height[kM3dWallHeights]; float share[kM3dWallHeights]; } M3dWalls;
const M3dWalls *M3dBonesWalls(void);
/* The whole body, and which graphic each cell shows, for tools/renderer/review.mts. */
void M3dModelTell(const M3dModel *m, const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const int32_t him[2], const char *file);
void M3dBonesTell(FILE *to);          /* the net's faults, cell by cell */
/* Draws the lines over a finished picture (M3dPartsTone has painted its surfaces); at the end the walls' heights and angles and what the colours mean.
 * fade: the screen's brightness, 0 .. 1. */
void M3dBonesDraw(uint32_t *out, const float *depth, int w, int h, int scale, const M3dCamera *camera, float fade);
void M3dBonesWords(uint32_t *out, const float *depth, int w, int h, int scale, const M3dCamera *camera, float fade);

/* A line of the world in a finished picture. `id`: only on dots of the room itself, NULL: on all. near: how far behind the surface in front of it a dot may lie and
 * still be seen; hidden: how strong it is otherwise, dashed. */
typedef struct M3dSlate { uint32_t *out; const float *depth; const uint8_t *id; int w, h, scale; const M3dCamera *camera; } M3dSlate;
typedef struct M3dPoint { float x, y, z; } M3dPoint;
void M3dStroke(const M3dSlate *c, M3dPoint a, M3dPoint b, uint32_t colour, float strength, float hidden, float width, float near);
void M3dBlend(uint32_t *o, uint32_t colour, float k);
/* Words over the picture, on a dark ground. */
void M3dWords(const M3dSlate *c, int x, int y, const char *text, uint32_t colour, int size);

/* The game's collision where it lies on the room's floors (soe_maps3d_collision.c): every cell green or red, the border between the two, dashed wherever
 * something is before it. */
void M3dCollisionDraw(const M3dWorld *w, const M3dSlate *c, float fade);

#endif
