/*
 * 3D maps, the grating over the water where a creature lives (docs/renderer/props.md).
 *
 * Both are one drawing on BG1; as one sheet the grating bent up to the creature. It lies level above the water, and who walks there walks on it. The creature is a body made of its own
 * drawing (shape.json of 0x6D, docs/renderer/faces.md).
 */
#include "soe_maps3d_world.h"

enum { kIron = 9 };      /* from this colour on the grating's palette is wood and moss, below it rock */

static int Has(const M3dRough *l, uint16_t word) { return !l->colours || l->colours >> (word >> 10 & 7) & 1; }

static void Grate(M3dWorld *w, const M3dRough *l, const uint16_t *vram, uint32_t tiles1, uint8_t *hangs)
{
    for (int y = l->y0 / kM3dNode; y < l->y1 / kM3dNode && y < w->nodes_h; y++)
        for (int x = l->x0 / kM3dNode; x < l->x1 / kM3dNode && x < w->nodes_w; x++) {
            const int i = y * w->nodes_w + x, cell = (y >> 2) * w->cells_w + (x >> 2);
            int wood = 0, rock = 0;
            if (!Has(l, w->bg2[cell])) continue;          /* the water it lies over */
            for (int k = 0; k < 256; k += 5) {
                const int dot = M3dWorldDot(vram, tiles1, w->bg1[cell], k & 15, k >> 4) & 15;
                wood += dot >= kIron, rock += dot && dot < kIron;
            }
            w->low[i] = 0;
            if (rock > wood) continue;
            w->level[i] = w->high[i] = l->v, hangs[i] = 0;
        }
}

/* After everything else has its height: what a line names here stands as it says. */
void M3dBoss(M3dWorld *w, int room, const uint16_t *vram, uint32_t tiles1, uint8_t *hangs)
{
    int next = 0;
    if (w->apart) return;
    for (const M3dRough *l; (l = M3dRoughOf(room, &next));) if (l->kind == kRoughGrate) Grate(w, l, vram, tiles1, hangs);
}
