/*
 * 3D maps, the flights: who sees the sun (docs/renderer/flight.md, *Light*). Every ray to the sun runs the same way, so one walk over the whole
 * world, away from the sun, traces all of them at once: it carries along how high the shadow is, lets it sink with the ray and lifts it over
 * whatever stands there. Afterwards any place at any height, also on a wall or in the air, knows its light by one look. The sun may move.
 */
#include "soe_maps3d_flight.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_model.h"

enum { kAll = kSolidSize - 1, kBlock = 32, kWarm = 480 /* rows to begin with, so that the shadows from beyond the edge are there */ };

static struct {
    float *high;                    /* how high the shadow reaches */
    float *turned;                  /* `solid` with x and z changed, for a sun in the east or west */
    uint8_t *open;
    uint32_t built, opened, turned_for;
    float sun[3];
    int swap;                       /* `high` is stored with x and z changed */
} s_shade;

static int Room(void)
{
    if (s_shade.high) return 1;
    float *p = malloc((size_t)kSolidDots * 2 * sizeof *p);
    uint8_t *q = malloc(kLandDots);
    if (!p || !q) { free(p), free(q); return 0; }
    s_shade.high = p, s_shade.turned = p + kSolidDots, s_shade.open = q;
    return 1;
}

static void TurnBand(int band, int bands, void *data)
{
    const float *from = data;
    for (int bz = kSolidSize / kBlock * band / bands; bz < kSolidSize / kBlock * (band + 1) / bands; bz++) for (int bx = 0; bx < kSolidSize / kBlock; bx++)
        for (int z = bz * kBlock; z < (bz + 1) * kBlock; z++) for (int x = bx * kBlock; x < (bx + 1) * kBlock; x++) s_shade.turned[z * kSolidSize + x] = from[x * kSolidSize + z];
}

/* One row further from the sun: `part` of the way to the next column. The shadow is what the row before had, sunk, or what stands there. */
static void Walk(const float *restrict stood, const float *restrict before, float *restrict row, int shift, float part, float sink)
{
    float carried[kSolidSize + 1];
    for (int x = 0; x < kSolidSize; x++) carried[x] = before[x] > stood[x] ? before[x] : stood[x];
    float wide[kSolidSize + 1];
    memcpy(wide, carried + (shift & kAll), (size_t)(kSolidSize - (shift & kAll)) * sizeof *wide);
    memcpy(wide + kSolidSize - (shift & kAll), carried, (size_t)(shift & kAll) * sizeof *wide);
    wide[kSolidSize] = wide[0];
    for (int x = 0; x < kSolidSize; x++) row[x] = wide[x] + (wide[x + 1] - wide[x]) * part - sink;
}

int M3dShadeMake(const M3dLand *l, const float sun[3])
{
    if (!Room()) return 0;
    const float moved = M3dDot3(sun, s_shade.sun);
    if (s_shade.built == l->built && moved > 0.99995f) return 1;
    const int swap = fabsf(sun[0]) > fabsf(sun[2]);
    if (swap && s_shade.turned_for != l->built) M3dParallel(TurnBand, l->solid), s_shade.turned_for = l->built;
    const float *solid = swap ? s_shade.turned : l->solid;
    /* Rows run along the smaller part of the sun's way; the walk goes against the greater one. */
    const float major = swap ? sun[0] : sun[2], minor = swap ? sun[2] : sun[0], across = minor / fabsf(major), sink = sun[1] / fabsf(major) * ((float)kLandSize / kSolidSize);
    const int step = major > 0 ? -1 : 1, shift = M3dFloor(across);
    const float part = across - (float)shift;
    int row = step > 0 ? kSolidSize - kWarm : kWarm - 1;
    static float low[kSolidSize];
    for (int x = 0; x < kSolidSize; x++) low[x] = -100;
    const float *before = low, *stood = low;
    for (int i = 0; i < kSolidSize + kWarm; i++, row += step) {
        float *to = s_shade.high + (size_t)(row & kAll) * kSolidSize;
        Walk(stood, before, to, shift, part, sink);
        before = to, stood = solid + (size_t)(row & kAll) * kSolidSize;
    }
    s_shade.swap = swap, s_shade.built = l->built;
    memcpy(s_shade.sun, sun, sizeof s_shade.sun);
    return 1;
}

float M3dShadeAt(float x, float up, float z, float soft)
{
    const float fx = x * 2 - 0.5f, fz = z * 2 - 0.5f, k = 1 / soft;
    const int ix = M3dFloor(fx), iz = M3dFloor(fz);
    const float tx = fx - (float)ix, tz = fz - (float)iz, *h = s_shade.high;
    const size_t x0 = (size_t)(ix & kAll), x1 = (size_t)((ix + 1) & kAll), z0 = (size_t)(iz & kAll), z1 = (size_t)((iz + 1) & kAll);
    float a, b, c, d;                       /* a b: at z0, c d: at z1 */
    if (s_shade.swap) a = h[x0 * kSolidSize + z0], b = h[x1 * kSolidSize + z0], c = h[x0 * kSolidSize + z1], d = h[x1 * kSolidSize + z1];
    else a = h[z0 * kSolidSize + x0], b = h[z0 * kSolidSize + x1], c = h[z1 * kSolidSize + x0], d = h[z1 * kSolidSize + x1];
#define Lit(v) M3dClamp((up - (v)) * k + 0.5f, 0, 1)
    return (Lit(a) * (1 - tx) + Lit(b) * tx) * (1 - tz) + (Lit(c) * (1 - tx) + Lit(d) * tx) * tz;
#undef Lit
}

/* ---- the light from everywhere ---- */

enum { kCoarse = kLandSize / 2, kCoarseAll = kCoarse - 1 };

/* What lies higher around a place takes some of the sky from it: the mean of the heights around, near and far. */
static void Mean(const float *from, float *to, float *spare, int reach)
{
    const float part = 1 / (float)(2 * reach + 1);
    for (int z = 0; z < kCoarse; z++) {
        const float *f = from + z * kCoarse;
        float sum = 0;
        for (int x = -reach; x <= reach; x++) sum += f[x & kCoarseAll];
        for (int x = 0; x < kCoarse; x++) spare[z * kCoarse + x] = sum * part, sum += f[(x + reach + 1) & kCoarseAll] - f[(x - reach) & kCoarseAll];
    }
    float sum[kCoarse] = { 0 };
    for (int z = -reach; z <= reach; z++) for (int x = 0; x < kCoarse; x++) sum[x] += spare[(z & kCoarseAll) * kCoarse + x];
    for (int z = 0; z < kCoarse; z++) {
        const float *add = spare + ((z + reach + 1) & kCoarseAll) * kCoarse, *take = spare + ((z - reach) & kCoarseAll) * kCoarse;
        for (int x = 0; x < kCoarse; x++) to[z * kCoarse + x] = sum[x] * part, sum[x] += add[x] - take[x];
    }
}

uint8_t *M3dShadeOpen(const M3dLand *l)
{
    if (!Room()) return NULL;
    if (s_shade.opened == l->built) return s_shade.open;
    float *p = malloc(kCoarse * kCoarse * 4 * sizeof *p);
    if (!p) { memset(s_shade.open, 255, kLandDots); return s_shade.open; }
    float *high = p, *near = p + kCoarse * kCoarse, *far = near + kCoarse * kCoarse, *spare = far + kCoarse * kCoarse;
    for (int z = 0; z < kCoarse; z++) for (int x = 0; x < kCoarse; x++) {
        float sum = 0;
        for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) sum += l->solid[(z * 4 + j) * kSolidSize + x * 4 + i];
        high[z * kCoarse + x] = sum / 16;
    }
    Mean(high, near, spare, 1), Mean(high, far, spare, 6);
    for (int z = 0; z < kLandSize; z++) for (int x = 0; x < kLandSize; x++) {
        /* Between the coarse places, so that it has no squares either. */
        const float fx = (float)x * 0.5f - 0.25f, fz = (float)z * 0.5f - 0.25f;
        const int ix = M3dFloor(fx), iz = M3dFloor(fz);
        const float tx = fx - (float)ix, tz = fz - (float)iz, own = l->up[z * kLandSize + x];
        const int a = (iz & kCoarseAll) * kCoarse, b = ((iz + 1) & kCoarseAll) * kCoarse, x0 = ix & kCoarseAll, x1 = (ix + 1) & kCoarseAll;
        const float n = (near[a + x0] * (1 - tx) + near[a + x1] * tx) * (1 - tz) + (near[b + x0] * (1 - tx) + near[b + x1] * tx) * tz;
        const float f = (far[a + x0] * (1 - tx) + far[a + x1] * tx) * (1 - tz) + (far[b + x0] * (1 - tx) + far[b + x1] * tx) * tz;
        s_shade.open[z * kLandSize + x] = (uint8_t)(255 * M3dClamp(1 - M3dMost(n - own, 0) * 0.13f, 0.45f, 1) * M3dClamp(1 - M3dMost(f - own, 0) * 0.03f, 0.6f, 1));
    }
    free(p);
    s_shade.opened = l->built;
    return s_shade.open;
}
