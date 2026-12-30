/*
 * 3D maps, a floor that mirrors (docs/renderer/water.md, "A floor that mirrors"): polished stone, still, without waves. Which floor it is a line of soe_maps3d_rough.inc says (kRoughMirror).
 */
#ifndef SOE_MAPS3D_MIRROR_H
#define SOE_MAPS3D_MIRROR_H

#include "soe_maps3d_world.h"

/* Before cells are painted: which floors of this room mirror, and what BG1 has on them besides the picture of a mirror. */
void M3dMirrorFind(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1);
/* BG1 has a mirror image painted there. */
int M3dMirrorPainted(int room, int rx, int ry);
/* BG1's plain dot, its shade on the floor, where a mirror image is painted at this map pixel; else 0. */
int M3dMirrorPlain(int rx, int ry);

/* What stands on the floor, upside down under it: a picture as large as the window, of which only the rows from..to - 1 count. A dot of 0 is none. */
enum { kM3dMirrorsSomebody = 1 };      /* the high byte of a dot of somebody in it; the room's are kM3dIs... */
typedef struct M3dUnder { M3dCamera camera; uint32_t *px; float *depth; size_t size; int from, to; float floor; } M3dUnder;
/* Three steps, over the finished, lit picture and before the smoke. Where it looks (M3dLookAt is done, the caller has cells painted and draws room and people); NULL: no such floor is seen. */
M3dUnder *M3dMirrorLook(const M3dWorld *w, const M3dModel *m, const M3dCamera *c, int wide, int high);
/* And into the floor with it. */
void M3dMirrorLay(const M3dWorld *w, const M3dCamera *c, uint32_t *px, const float *depth, const uint8_t *id, int wide, int high, int scale);

#endif
