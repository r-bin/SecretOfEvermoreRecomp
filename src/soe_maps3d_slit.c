/* Slits: windows in thick walls, as castles have them (docs/renderer/light.md). The opening is only four dots wide. Towards the
 * room the wall goes apart in slanting sides and a sloping sill, painted with the light that falls on them.
 *
 * So the wall gets a niche of that shape, and the light comes through the narrow opening alone: as a slim beam, which runs over the sill down to the floor, and
 * as the brightness of the sky, which the sides and the sill catch the more the nearer they are to it. */
#include "soe_maps3d_world.h"
#include "soe_maps3d_light.h"

#include <math.h>
#include <stddef.h>

enum { kFrame = 5, kLooks = 5 };        /* pixels from the middle to where the sides begin; places along the slit that light a dot */
#define kDeep 0.75f                     /* how deep the wall is, against the rows of its sill: it slopes a little */

/* How far north of the wall's face a dot of the drawing lies. A dot keeps its place in the picture: what lies deeper is lower by as much. */
float M3dSlitDepth(const M3dWorld *w, float x, float row)
{
    int next = 0;
    for (const M3dRough *l; w->slits && (l = M3dRoughOf(w->room, &next));) {
        if (l->kind != kRoughSlit || x <= l->x0 || x >= l->x1 || row < l->y0 || row >= l->y1) continue;
        const float half = (float)(l->x1 - l->x0) / 2, side = (half - fabsf(x - (float)l->x0 - half)) / (half - kFrame), sill = (float)(l->y1 - row) / l->colours;
        return kDeep * l->colours * M3dClamp(side < sill ? side : sill, 0, 1);
    }
    return 0;
}

/* The same for a piece of wall that is no part of the ground's net (soe_maps3d_block.c): upright, `foot` its row on the ground. */
void M3dSlitFace(const M3dWorld *w, M3dModel *m, int x0, int y0, int x1, int y1, float foot)
{
    for (int y = y0; y < y1; y += kM3dNode)
        for (int x = x0; x < x1; x += kM3dNode) {
            const float left = (float)x, right = (float)(x + kM3dNode < x1 ? x + kM3dNode : x1), rows[2] = { (float)y, (float)(y + kM3dNode < y1 ? y + kM3dNode : y1) };
            M3dVertex v[4], over[4];
            float ceiling = 0;
            for (int k = 0; k < 4; k++) {
                const float at = k == 1 || k == 2 ? right : left, row = rows[k >= 2], deep = M3dSlitDepth(w, at, row - (k >= 2 ? 0.01f : 0));
                v[k] = (M3dVertex){ at, foot - row - deep, foot - deep, at, row, 1 };
                if (k >= 2) continue;
                const float open = M3dSlitDepth(w, at, row - 0.01f) > 0 ? 0 : deep;
                over[k] = (M3dVertex){ at, foot - row, foot, (left + right) / 2, row - 0.5f, 0.55f };
                over[3 - k] = (M3dVertex){ at, foot - row - open, foot - open, (left + right) / 2, row - 0.5f, 0.55f }, ceiling += open;
            }
            M3dQuad(m, v[0], v[1], v[2], v[3]);
            if (ceiling > 0) M3dQuad(m, over[0], over[1], over[2], over[3]);
        }
}

/* `row`: of the light, the middle of the slit; it already lies in the depth of the wall. */
void M3dSlitShape(const M3dEmitter *e, float row, M3dGlass *g)
{
    g->deep = kDeep * (float)e->sill, g->half = (float)e->half, g->sill = g->deep + row - (float)(e->y1 + e->sill);
}

/* How much of the way from a place to the slit is free, `up` and `side` being where it goes through the wall's face: over the sill's edge and between the sides. */
static float Gate(const M3dLight *a, float up, float side)
{
    return M3dClamp((up - a->y - a->glass.sill) / 3 + 0.5f, 0, 1) * M3dClamp((a->glass.half - fabsf(side - a->x)) / 3 + 0.5f, 0, 1);
}

/* The light of the sky through the slit, on a place that looks along (nx, ny, nz). */
float M3dSlitSky(const M3dLight *a, float x, float y, float z, float nx, float ny, float nz)
{
    const M3dGlass *g = &a->glass;
    const float dz = a->z - z, out = z - a->z - g->deep;       /* before the wall's face */
    float sum = 0;
    if (dz > -0.5f) return 0;
    for (int k = 0; k < kLooks; k++) {
        const float dx = a->x - x, dy = a->y + g->h * (((float)k + 0.5f) / kLooks - 0.5f) - y, far2 = dx * dx + dy * dy + dz * dz, faces = nx * dx + ny * dy + nz * dz;
        if (faces <= 0) continue;
        const float part = out / -dz, open = out <= 0 ? 1 : Gate(a, y + dy * part, x + dx * part);
        sum += open * faces * -dz / ((far2 + 8) * (far2 + 8));
    }
    return sum * g->h / kLooks;
}
