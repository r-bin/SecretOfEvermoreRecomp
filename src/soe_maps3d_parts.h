/*
 * 3D maps, debugging: what each triangle of a room is part of (docs/renderer/bones.md): the room itself, what adorns it, what stands in it.
 */
#ifndef SOE_MAPS3D_PARTS_H
#define SOE_MAPS3D_PARTS_H

#include "soe_maps3d_world.h"

/* How a kind of part is shown. What hangs over our heads is seen through while it is marked: what matters is the ground beneath it. */
typedef enum { kM3dPartNormal, kM3dPartMarked, kM3dPartHidden, kM3dPartShows } M3dPartShow;
typedef struct M3dShow { M3dPartShow adorns, widgets, roofs; } M3dShow;

/* How a triangle lies, by its angle to the ground, and how a line of the shape does. */
typedef enum { kM3dLevel, kM3dGentle, kM3dSlope, kM3dLeans, kM3dUpright, kM3dSlants } M3dSlant;
M3dSlant M3dSlantOf(float degrees);
/* The angle of a triangle to the ground, 0 .. 90, and where it looks, one long; below 0: it has no area. */
float M3dAngleOf(const M3dVertex *v, float normal[3]);

/* Says of every triangle that has no name yet what it is, once per model. world: NULL for a model somebody made by hand, whose builder has said all.
 * Then hides what is to be hidden, and lays floor where that was part of the ground's own sheet, also under what one looks through. */
void M3dPartsFind(const M3dWorld *w, M3dModel *m, M3dShow show);
/* The colour each triangle gets over its paint. bones: all of them, by how they lie; else only what is marked. */
void M3dPartsTone(const M3dWorld *w, M3dModel *m, int bones, M3dShow show, uint64_t stamp);
/* Which cells such parts are drawn in, all of the room's: 1 BG1, 2 BG2, kM3dGoneFace: one is a face somebody made, kM3dGoneOwn: the drawing on BG2 is a hidden face's own, though its tile says floor or wall; stands: a widget is among them; drawn1: where BG1 draws anything. After M3dPartsFind with a model of the whole room; `off`: 1 << kM3dWidget and so on. */
enum { kM3dGoneFace = 16, kM3dGoneOwn = 32, kM3dGoneBefore = 64 /* a face that stays is seen there: the roof behind the pennants of 0x62 */ };
void M3dPartsGone(const M3dWorld *w, const M3dModel *m, unsigned off, const uint8_t *drawn1, uint8_t *gone, uint8_t *stands);
uint32_t M3dSlantColour(M3dSlant slant);
enum { kM3dAdornsColour = 0xA868E8, kM3dWidgetColour = 0xF08A24, kM3dRoofsColour = 0x24D3C0 };

/* ---- soe_maps3d_bare.c: the room without them. Found once; then M3dWorldUpdate reads the copy of the game's memory, where plain ground lies in their place. */

void M3dBareFind(const M3dWorld *w, const M3dModel *m, unsigned off, const uint8_t *ram, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint16_t *cgram);
int M3dBareKnows(int room, unsigned off);
void M3dBareForget(void);
const uint8_t *M3dBareRam(const M3dWorld *w, const uint8_t *ram);
void M3dBareWays(M3dWorld *w);
/* What one might do in such a cell (M3dBareCell); what its graphic was, for the faces of it that are still built. */
int M3dBareWay(const M3dWorld *w, int cell);
int M3dBareSays(const M3dWorld *w, int layer, int cell);

#endif
