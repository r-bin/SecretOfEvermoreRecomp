/*
 * 3D maps, rides (docs/renderer/props.md, Rides): what carries people and is one sprite in the game, the rope lift and the
 * skeleton's ferry. With depth each is a body, made of the sprite's own dots, that people stand on and that throws its own shadow.
 */
#ifndef SOE_MAPS3D_RIDES_H
#define SOE_MAPS3D_RIDES_H

#include <stdint.h>

#include "soe_maps3d_model.h"

/* Which ride a character's two sprite records show, 0 none. */
int M3dRideOf(uint32_t body, uint32_t shadow);

/* A frame's rides: forget the last ones, name each. (x, row): its origin on the map; level: the ground it stands on or hangs over; line: rows the drawn
 * camera is off its own; shown: 0 it carries people, and is neither drawn nor in the way of light. */
typedef struct M3dRide { uint32_t id, body, shadow; uint8_t palette, grey, shown; float x, row, level, line; } M3dRide;
void M3dRidesBegin(void);
void M3dRideSeen(const M3dRide *ride);

/* How high it hangs there: as high as the floor of that row, or where a room's lines say (kRoughRide). A lift before a cliff goes up, and the row the game has it in is that of whatever is painted behind it. */
struct M3dWorld;
float M3dRideLevel(const struct M3dWorld *w, int x, int row, float floor);

/* Does someone at a map pixel stand on one? How high its boards are above `level`, its own ground there. */
int M3dRideCarries(float x, float row, float *level, float *boards);

/* Are these the ropes a lift hangs on, somebody at column x whose picture goes from row y0 down to y1? The plane they hang in. */
int M3dRideHangsOn(int x, int y0, int y1, float *plane);

/* Into the finished picture of the room, before the people. colour: CGRAM as ARGB, [1] in grey; mark: laid over it (Widgets: marked), 0 none; id: what its dots are named. */
void M3dRidesDraw(const M3dCamera *c, const uint32_t colour[2][256], uint32_t mark, uint32_t *px, float *depth, uint8_t *is, int id, int w, int h);

/* How much of a ray passes them, 1 all: from a place, a unit vector, so far. Asked anew every frame: they move. */
int M3dRidesAny(void);
void M3dRidesAim(float dx, float dy, float dz);      /* first, once a frame: the way to the sun, along which nearly all rays go */
int M3dRidesShade(float x0, float z0, float x1, float z1);      /* can the shadow of one lie on any of these places? Each where its ray to the sun crosses height 0 */
float M3dRidesClear(float px, float py, float pz, float dx, float dy, float dz, float far);

/* What they leave in the sand (soe_maps3d_sand.c). */
void M3dRidesTrack(const struct M3dWorld *w);

#endif
