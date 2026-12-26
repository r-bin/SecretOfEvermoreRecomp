/* The daylight somebody painted: bars of light on the wall below a window, bright squares on the floor. Where our own light falls through the window
 * (soe_maps3d_light.c) there would be two of each, so the painted ones are left out. docs/renderer/light.md.
 *
 * They are painted in two ways: as a layer that is only light and is added to the one with the wall and the floor, sometimes together with the shine on the
 * glass, which stays; or as a floor of brighter tiles, which a room line names (kRoughLit). */
#include "soe_maps3d_world.h"

#include <string.h>

enum { kPriority = 0x2000, kGraphic = 0x1FFF, kFarBelow = 8 };     /* cells: a painted patch of light is no further below its window */

static int Drawn(const uint16_t *vram, uint32_t tiles, uint16_t word)
{
    for (int k = 0; k < 64; k++) if (M3dWorldDot(vram, tiles, word, (k & 7) * 2 + 1, (k >> 3) * 2 + 1)) return 1;
    return 0;
}

/* One layer is behind the other here, and shows through it. */
static int Added(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, int cell)
{
    return !(w->bg1[cell] & kPriority) && w->bg2[cell] & kPriority && !w->moving[cell] && Drawn(vram, tiles1, w->bg1[cell]) && Drawn(vram, tiles2, w->bg2[cell]);
}

void M3dRaysFind(M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2)
{
    const int cw = w->cells_w, ch = w->cells_h;
    memset(w->rays, 0, (size_t)(cw * ch)), memset(w->unlit, 0, (size_t)(cw * ch) * sizeof *w->unlit);
    if (w->apart) return;
    for (int k = 0; k < w->emitters; k++) {
        const M3dEmitter *e = &w->emitter[k];
        if (e->kind != kEmitWindow && e->kind != kEmitPane) continue;
        const uint8_t is = e->kind == kEmitPane ? kM3dRaysOver : kM3dRaysEither;
        const int x0 = e->x0 / 16 - 1 > 0 ? e->x0 / 16 - 1 : 0, x1 = (e->x1 - 1) / 16 + 1 < cw ? (e->x1 - 1) / 16 + 1 : cw - 1, y0 = e->y0 / 16 - 1 > 0 ? e->y0 / 16 - 1 : 0;
        /* From the window down as far as it hangs together: a cell of it touches one above it, or one beside it. */
        for (int y = y0, foot = e->y1 / 16; y < ch && y <= foot; y++)
            for (int turn = 0; turn < 2; turn++)
                for (int n = 0; n <= x1 - x0; n++) {
                    const int x = turn ? x1 - n : x0 + n, i = y * cw + x, near = y <= e->y1 / 16 || w->rays[i - cw] == is || (x > x0 && w->rays[i - 1] == is) || (x < x1 && w->rays[i + 1] == is);
                    if (w->rays[i] || !near || !Added(w, vram, tiles1, tiles2, i)) continue;
                    w->rays[i] = is, foot = y + 1;
                }
        int next = 0;
        for (const M3dRough *l; (l = M3dRoughOf(w->room, &next));) {
            if (l->kind != kRoughLit) continue;
            for (int y = e->y1 / 16; y < ch && y <= e->y1 / 16 + kFarBelow; y++)
                for (int x = x0; x <= x1; x++)
                    if ((w->bg2[y * cw + x] & kGraphic) == l->x0 && (!l->y1 || (y * 16 >= l->x1 && y * 16 < l->y1))) w->unlit[y * cw + x] = (uint16_t)((w->bg2[y * cw + x] & ~kGraphic) | l->y0);
        }
    }
}

int M3dRayAt(const M3dWorld *w, int x, int y)
{
    const int ray = w->rays[(y >> 4) * w->cells_w + (x >> 4)];
    if (ray != kM3dRaysEither) return ray;
    int over = 0;
    return M3dGlassAt(w, x, y, &over) ? 0 : over ? kM3dRaysOver : kM3dRaysUnder;
}

int M3dRayBeside(const M3dWorld *w, const uint16_t *vram, uint32_t tiles2, int x, int y)
{
    for (int k = 2; k < 12; k++) {
        const int at = x + (k & 1 ? -16 : 16) * (k / 2), cell = (y >> 4) * w->cells_w + (at >> 4);
        if (at < 0 || at >= w->w || w->rays[cell]) continue;
        const int dot = M3dWorldDot(vram, tiles2, w->bg2[cell], at, y);
        if (dot) return dot;
    }
    return 0;
}

void M3dRaysOut(M3dWorld *w)
{
    if (!w->shadows || w->flat) return;
    for (int i = 0; i < w->cells_w * w->cells_h; i++) if (w->unlit[i]) w->bg2[i] = w->unlit[i];
}
