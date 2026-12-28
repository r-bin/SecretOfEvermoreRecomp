/*
 * 3D maps, faces (docs/renderer/faces.md): pieces of a real 3D model, each with four corners in space, painted from a place of the drawing.
 */
#ifndef SOE_MAPS3D_FACES_H
#define SOE_MAPS3D_FACES_H

#include "soe_maps3d_world.h"

/* `how`: 1 BG1 and 2 BG2 are where its paint is; the paint fills it whatever its size; it goes on straight instead of mirrored; its shadow is that of its
 * dots, so light falls through between bars; it stops light down to the ground; it stops the sun and has air below; its dots leave the room's
 * sheets. And two that are no piece at all: only dots that go; a place where nothing is solid above the height given, what stands there hangs.
 * kFaceFlame: of its paint only what burns, all else is air: rows of flames one behind the other. kFaceDay: it lies out of doors, seen from a hall: the
 * hall's lamps and darkness are not its own, it keeps the light it is drawn with. */
enum { kFaceStretch = 4, kFaceStraight = 8, kFaceBars = 16, kFaceSolid = 32, kFaceAir = 64, kFaceTakes = 128, kFaceGone = 256, kFaceHollow = 512, kFaceUnseen = 768, kFaceFlame = 1024, kFaceDay = 2048 };
/* Corners: x, the row of the ground below it, the height; from the upper left one round to the lower left, seen from its outside. Paint: x, y, width, height
 * in the drawing; width 0: each corner has the paint the game shows there, moved by x and y. */
typedef struct M3dFaceSaid { uint8_t room; uint16_t how; int16_t at[4][3], paint[4]; } M3dFaceSaid;
const M3dFaceSaid *M3dShapeFace(int room, int *next);       /* soe_maps3d_tiles.c */

/* The faces of the room; how many there are. */
int M3dFacesFind(M3dWorld *w, int room);
/* What they take from the light's height map (M3dWorld.top, crown). After it is made. */
void M3dFacesStand(M3dWorld *w);
/* The texture they are painted on: its height, 1 where there is none; its dots, when anything the paint depends on has changed. */
enum { kM3dFacesWide = 512 };
int M3dFacesTall(void);
int M3dFacesTexture(M3dModel *m);
void M3dFacesPaint(const M3dWorld *w, M3dTexture *t, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const M3dColours *c);
void M3dFacesModel(const M3dWorld *w, M3dModel *m, int texture);
/* This dot of BG1 (layer 0) or BG2 (1) is on a face and no longer on the sheet. */
int M3dFaceTakes(const M3dWorld *w, int x, int y, int layer);
/* How much light comes past the bars: from the place p along the unit vector d (y up, z south), `far` pixels long. */
int M3dFacesBar(void);
float M3dFacesClear(float px, float py, float pz, float dx, float dy, float dz, float far);

#endif
