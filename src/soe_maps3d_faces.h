/*
 * 3D maps, faces (docs/renderer/faces.md): pieces of a real 3D model, each with four corners in space, painted from a place of the drawing.
 */
#ifndef SOE_MAPS3D_FACES_H
#define SOE_MAPS3D_FACES_H

#include "soe_maps3d_world.h"

/* `how`: 1 BG1 and 2 BG2 are where its paint is; the paint fills it whatever its size; it goes on straight instead of mirrored; its shadow is that of its
 * dots, so light falls through between bars; it stops light down to the ground; it stops the sun and has air below; its dots leave the room's
 * sheets. And two that are no piece at all: only dots that go; a place where nothing is solid above the height given, what stands there hangs.
 * kFaceOutline: cut out along its outline: up to five dots of the drawing (`air`) name the colours behind it, and those are air: flames before a wall, a head before its
 * seat. On both layers at once BG1's dots count only where BG2's burn: iron one sees dark through the fire. kFaceHole, with kFaceGone: the sheets are not drawn there at all, faces build the place. kFaceDay: it lies out of doors, seen from a hall: the
 * hall's lamps and darkness are not its own, it keeps the light it is drawn with. A flame does, too. kFaceDim: the fire before it is in its drawing
 * already, so it takes less of the lamps'. Both, kFaceBlack: black, in any light. kFaceBlades: a row of blades, each with a height and a lean of its own, lit as the ground is. kFaceBone, kFaceAdorns, both (a widget): which part of the room it is; else soe_maps3d_parts.c tells it by its place.
 * kFaceMagic: a magical thing (the stones of a hidden bridge): it shines by itself, a shimmer runs over it, one sees through it, and it lights what is near. */
enum { kFaceStretch = 4, kFaceStraight = 8, kFaceBars = 16, kFaceSolid = 32, kFaceAir = 64, kFaceTakes = 128, kFaceGone = 256, kFaceHollow = 512, kFaceUnseen = 768, kFaceOutline = 1024, kFaceDay = 2048, kFaceHole = 4096, kFaceDim = 8192, kFaceBlack = kFaceDay | kFaceDim, kFaceBone = 16384, kFaceAdorns = 32768, kFaceBlades = 65536, kFaceMagic = 131072 };
/* Corners: x, the row of the ground below it, the height; from the upper left one round to the lower left, seen from its outside. Paint: x, y, width, height
 * in the drawing; width 0: each corner has the paint the game shows there, moved by x and y. */
enum { kM3dFaceAir = 5 };
typedef struct M3dFaceSaid { uint8_t room; uint32_t how; int16_t at[4][3], paint[4], air[2 * kM3dFaceAir]; uint8_t when[2]; } M3dFaceSaid;      /* air: each x, y; when: M3dShapeNow */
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
/* Rows of blades (kFaceBlades): their mesh, painted from the sheet of what stands on its own; whether one of them shows this dot of BG1, whose colour has this number. */
void M3dBladesModel(const M3dWorld *w, M3dModel *m, int texture);
int M3dFaceBlade(const M3dWorld *w, int x, int y, int dot);
int M3dFaceSedge(const M3dWorld *w, int cell);      /* blades stand on this cell */
/* Without depth (w->flat) they are not drawn: the game's own picture is there. But the light has to know where they stand, or every rock keeps only what the sheets say of it, and the
 * strips between its lifted top and the drawn rim are dark steps of four dots. `paint`: the texture M3dFacesPaint has painted. `made`: another number
 * whenever they were built anew. NULL: nothing to add. */
const M3dModel *M3dFacesFlat(const M3dWorld *w, const M3dTexture *paint, int *made);
/* The light its magical faces give, near what is seen; once a frame. Whether there are any. */
int M3dFacesMagic(const M3dWorld *w, int scroll_x, int scroll_y, const uint16_t *cgram);
/* Cells magical faces are painted from lose their mark: BG1 is added behind them as behind a window's daylight, and it is none. Before M3dFacesFind. */
void M3dFacesNoWindow(const M3dWorld *w, int room, uint8_t *mark);
/* `how` of the face a triangle belongs to, counted from the mesh's first. */
int M3dFacesHow(int triangle);
/* What a face of the room itself is painted from stays when the thing before it goes: 1 BG1, 2 BG2, per cell. */
void M3dFacesKeep(const M3dWorld *w, uint8_t *kept);
/* This dot of BG1 (layer 0) or BG2 (1) is on a face and no longer on the sheet. */
int M3dFaceTakes(const M3dWorld *w, int x, int y, int layer);
int M3dFaceCovers(const M3dWorld *w, int x, int y, int layer);      /* the same, whatever is drawn: with Depth none no face is, and the sheet below one has a slope the picture does not show */
/* A face shows this dot, or replaces it: whom the game hides behind the drawing is hidden here by the body, or by nothing. */
int M3dFaceHas(const M3dWorld *w, int x, int y, int layer);
/* An upright face shows the flame drawn at (x, row), higher than the sheets say (h): they are bare there and tell only of the floor. Or it shows it elsewhere (`moved`:
 * a torch out on its wall's upright side), then all three say where. 0: none does; -1: it is hidden, and its fire with it. */
int M3dFacesFlame(const M3dWorld *w, float *x, float *row, float *h);
/* Faces build this node of the room, a trench or a stand: the sheets, which bend from its one height to the next, leave it out. */
int M3dFacesHole(int node);
/* How much light comes past the bars: from the place p along the unit vector d (y up, z south), `far` pixels long. */
int M3dFacesBar(void);
uint64_t M3dFacesBetween(const float lo[3], const float hi[3], const float to[3]);       /* which bars can stand between a box of places and a light, as bits */
float M3dFacesClear(uint64_t which, float px, float py, float pz, float dx, float dy, float dz, float far);

#endif
