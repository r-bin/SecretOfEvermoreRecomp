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
uint32_t M3dSlantColour(M3dSlant slant);
enum { kM3dAdornsColour = 0xA868E8, kM3dWidgetColour = 0xF08A24, kM3dRoofsColour = 0x24D3C0 };

#endif
