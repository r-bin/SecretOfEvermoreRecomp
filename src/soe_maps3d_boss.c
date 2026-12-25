/*
 * 3D maps, a creature that rises from the water, and the grating over that water (docs/renderer/props.md).
 *
 * Both are one drawing on BG1. As one sheet the creature was a carpet and the grating bent up to it. The creature stands upright on its lowest
 * row; each of its parts (a line of the room: shell, neck, head) swells out towards us by itself, and what is painted bright a little more. The
 * grating lies level above the water, and who walks there walks on it.
 */
#include "soe_maps3d_world.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { kMaxParts = 8, kIron = 9, kDeepest = 6 };      /* from this colour on the grating's palette is wood and moss, below it rock */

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

static float MiddleY(const M3dRough *l) { return (float)(l->y0 + l->y1) / 2; }

/* It lies within a larger one: a head between the claws. */
static int Within(const M3dRough *l, const M3dRough *o) { return l != o && l->x0 >= o->x0 && l->x1 <= o->x1 && MiddleY(l) > (float)o->y0 && MiddleY(l) < (float)o->y1; }

/* Its height over its foot at a place of the drawing. The parts above each other are one trunk: from the middle of one to the middle of the next it changes its
 * width and thickness evenly. As bodies of their own both ended where they met, and the shell was torn off the neck. What lies within a part swells by itself. */
static float Body(const M3dRough *const *part, int parts, int foot, float x, float y)
{
    const M3dRough *above = NULL, *below = NULL;
    float out = 0;
    for (int n = 0; n < parts; n++) {
        int within = 0;
        for (int k = 0; k < parts; k++) within |= Within(part[n], part[k]);
        if (within) {
            const float half = (float)(part[n]->x1 - part[n]->x0) / 2, tall = (float)(part[n]->y1 - part[n]->y0) / 2;
            const float u = (x - (float)part[n]->x0) / half - 1, v = (y - (float)part[n]->y0) / tall - 1, d = 1 - u * u - v * v;
            if (d > 0) out = fmaxf(out, (float)part[n]->v * sqrtf(d));
            continue;
        }
        if (MiddleY(part[n]) <= y && (!above || MiddleY(part[n]) > MiddleY(above))) above = part[n];
        if (MiddleY(part[n]) > y && (!below || MiddleY(part[n]) < MiddleY(below))) below = part[n];
    }
    if (above || below) {
        const M3dRough *a = above ? above : below, *b = below ? below : above;
        const float t = a == b ? 0 : (y - MiddleY(a)) / (MiddleY(b) - MiddleY(a)), end = a == b ? (y - MiddleY(a)) / ((float)(a->y1 - a->y0) / 2) : 0;
        const float x0 = (float)a->x0 + (float)(b->x0 - a->x0) * t, x1 = (float)a->x1 + (float)(b->x1 - a->x1) * t, u = 2 * (x - x0) / (x1 - x0) - 1, d = 1 - u * u - end * end;
        if (d > 0) out = fmaxf(out, ((float)a->v + (float)(b->v - a->v) * t) * sqrtf(d));
    }
    return fmaxf(0, (float)foot - y) + out;
}

/* After everything else has its height: what a line names here stands as it says. */
void M3dBoss(M3dWorld *w, int room, const uint16_t *vram, uint32_t tiles1, const uint16_t *cgram, uint8_t *hangs)
{
    const M3dRough *part[kMaxParts];
    int next = 0, parts = 0, foot = 0;
    w->creature = 0;
    if (w->apart) return;
    for (const M3dRough *l; (l = M3dRoughOf(room, &next));) {
        if (l->kind == kRoughGrate) Grate(w, l, vram, tiles1, hangs);
        if (l->kind == kRoughBody && parts < kMaxParts) part[parts++] = l, foot = l->y1 > foot ? l->y1 : foot;
    }
    w->creature = parts > 0;
    for (int i = 0; parts && i < w->nodes_w * w->nodes_h; i++) {
        const int x = i % w->nodes_w, y = i / w->nodes_w;
        const uint16_t word = w->bg1[(y >> 2) * w->cells_w + (x >> 2)];
        if (!part[0]->colours || !Has(part[0], word)) continue;
        float bright = 0;
        for (int k = 0; k < 16; k++) bright += (float)(cgram[M3dWorldDot(vram, tiles1, word, (x & 3) * 4 + (k & 3), (y & 3) * 4 + (k >> 2))] >> 5 & 31);
        const float h = Body(part, parts, foot, (float)(x * kM3dNode + 2), (float)(y * kM3dNode + 2));
        w->high[i] = h - (float)kDeepest + (h > kDeepest ? fminf(5, bright / 48) : 0), hangs[i] = 0;
    }
}
