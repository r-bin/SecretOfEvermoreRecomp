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
/* Over the finished, lit picture, before the smoke: what stands on the floor, upside down in it. m: the model that was drawn; lit: as for M3dDraw. */
void M3dMirrorDraw(const M3dWorld *w, const M3dModel *m, const M3dCamera *c, int lit, uint32_t *px, const float *depth, const uint8_t *id, int wide, int high, int scale);

#endif
