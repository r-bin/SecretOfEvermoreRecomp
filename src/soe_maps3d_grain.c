/*
 * 3D maps, the flights: patterns finer than the map (docs/renderer/flight.md, *Grain*). A dot of the game's map is as wide as a tree; seen from
 * a few dots away it needs something in it. These patterns are ours and grey: they only make a colour of the game lighter or darker and give
 * it a slope. All repeat, made once when the first flight begins.
 */
#include "soe_maps3d_flight.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_model.h"

M3dFour *kM3dGrain[kGrains][kGrainSizes];

static uint32_t Mixed(int x, int y, int salt)
{
    uint32_t h = (uint32_t)x * 0x8DA6B343u ^ (uint32_t)y * 0xD8163841u ^ (uint32_t)salt * 0xCB1AB31Fu;
    h = (h ^ h >> 13) * 0x5BD1E995u;
    return h ^ h >> 15;
}
static float Hash(int x, int y, int salt) { return (float)(Mixed(x, y, salt) & 0xFFFF) / 65535.0f; }

/* u, v: 0..1 over the pattern; across, down: how many cells it has. */
static float Noise(float u, float v, int across, int down, int salt)
{
    const float fx = u * (float)across, fy = v * (float)down;
    const int ix = M3dFloor(fx), iy = M3dFloor(fy);
    const float tx = M3dSmoothstep(fx - (float)ix), ty = M3dSmoothstep(fy - (float)iy);
#define At(i, j) Hash(((ix + i) % across + across) % across, ((iy + j) % down + down) % down, salt)
    return (At(0, 0) * (1 - tx) + At(1, 0) * tx) * (1 - ty) + (At(0, 1) * (1 - tx) + At(1, 1) * tx) * ty;
#undef At
}
static float Rough(float u, float v, int cells, int rounds, int salt)
{
    float sum = 0, part = 0.5f, all = 0;
    for (int i = 0; i < rounds; i++, part *= 0.55f, cells *= 2) sum += part * Noise(u, v, cells, cells, salt + i), all += part;
    return sum / all;
}
/* Points strewn over cells: the distance to the nearest in cells, to the second, and whose it is. */
static float Cells(float u, float v, int across, int down, int salt, float *second, uint32_t *whose)
{
    const float fx = u * (float)across, fy = v * (float)down;
    const int ix = M3dFloor(fx), iy = M3dFloor(fy);
    float best = 9, next = 9;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        const int cx = ((ix + i) % across + across) % across, cy = ((iy + j) % down + down) % down;
        const float dx = (float)(ix + i) + 0.15f + 0.7f * Hash(cx, cy, salt) - fx, dy = (float)(iy + j) + 0.15f + 0.7f * Hash(cx, cy, salt + 1) - fy, d = sqrtf(dx * dx + dy * dy);
        if (d < best) next = best, best = d, *whose = Mixed(cx, cy, salt + 2);
        else if (d < next) next = d;
    }
    *second = next;
    return best;
}

/* Leaves over leaves, each lying its own way: how high the topmost is there, and whose it is. */
static float Leaves(float u, float v, int cells, int salt, uint32_t *whose)
{
    const float fx = u * (float)cells, fy = v * (float)cells;
    const int ix = M3dFloor(fx), iy = M3dFloor(fy);
    float best = 0;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        const uint32_t own = Mixed(((ix + i) % cells + cells) % cells, ((iy + j) % cells + cells) % cells, salt);
        const float dx = (float)(ix + i) + 0.2f + 0.6f * (float)(own & 255) / 255 - fx, dy = (float)(iy + j) + 0.2f + 0.6f * (float)(own >> 8 & 255) / 255 - fy, a = (float)(own >> 16 & 255) * 0.0246f;
        const float along = dx * cosf(a) + dy * sinf(a), across = dy * cosf(a) - dx * sinf(a), r = along * along * 1.5f + across * across * 6.5f;
        if (r >= 1) continue;
        const float high = 0.35f + 0.4f * (float)(own >> 24) / 255 + 0.25f * (1 - r) - 0.08f * M3dMost(0, 1 - fabsf(across) * 14);
        if (high > best) best = high, *whose = own;
    }
    return best;
}

typedef struct Spot { float high, bright, mask; } Spot;     /* 0..1 each, bright: 0.5 is none */

static float Edge(float t, float wide) { return M3dSmoothstep(M3dLeast(t, 1 - t) / wide); }

/* Stones in courses: how far in from the joint, and which stone. */
static float Course(float u, float v, int across, int down, float joint, uint32_t *whose)
{
    const float row = v * (float)down, col = u * (float)across + ((M3dFloor(row) & 1) ? 0.5f : 0) + 0.24f * (Hash(M3dFloor(row) % down, 0, 77) - 0.5f);
    const int r = M3dFloor(row), c = M3dFloor(col);
    *whose = Mixed((c % across + across) % across, r % down, 5);
    return M3dLeast(Edge(col - (float)c, joint * (float)across / (float)down), Edge(row - (float)r, joint));
}

static Spot SpotOf(M3dGrain g, float u, float v)
{
    float second;
    uint32_t whose = 0, second_of = 0;
    switch (g) {
    case kGrainEarth: {
        const float n = Rough(u, v, 6, 5, 10), d = Cells(u, v, 22, 22, 20, &second, &whose), stone = (whose & 7) < 2 ? M3dMost(0, 1 - d / 0.32f) : 0;
        const float tuft = Rough(u + 0.02f * Noise(u, v, 40, 40, 30), v, 9, 4, 31), blade = Noise(u, v, 128, 40, 36);
        return (Spot){ 0.5f * n + 0.5f * sqrtf(stone), 0.32f + 0.36f * n + 0.22f * stone, M3dClamp((tuft - 0.5f) * 4 + 0.5f + (blade - 0.5f) * 0.9f, 0, 1) };
    }
    case kGrainSand: {
        const float warp = Rough(u, v, 4, 4, 40), wave = 0.5f + 0.5f * sinf(6.2831853f * (v * 11 + u * 3 + warp * 2.2f)), fine = Noise(u, v, 128, 128, 45);
        return (Spot){ wave * wave * 0.8f + fine * 0.12f, 0.40f + 0.12f * wave + 0.10f * fine + 0.10f * (warp - 0.5f), warp };
    }
    case kGrainRock: {
        /* Folds that wander, and here and there a crack. */
        const float wu = u + 0.05f * (Noise(u, v, 5, 5, 57) - 0.5f), wv = v + 0.05f * (Noise(u, v, 5, 5, 58) - 0.5f);
        float ridge = 0, part = 0.5f;
        for (int i = 0, cells = 3; i < 6; i++, cells *= 2, part *= 0.58f) { const float n = 1 - fabsf(2 * Noise(wu, wv, cells, cells, 50 + i) - 1); ridge += part * n * n; }
        const float crack = M3dSmoothstep(fabsf(Noise(wu, wv, 7, 5, 60) - 0.5f) / 0.022f) * M3dSmoothstep(fabsf(Noise(wu, wv, 4, 11, 61) - 0.5f) / 0.018f);
        return (Spot){ ridge * 0.95f + 0.07f * crack, 0.24f + 0.44f * ridge + 0.08f * crack, ridge };
    }
    case kGrainBlocks: {
        const float in = Course(u, v, 6, 10, 0.12f, &whose), n = Rough(u, v, 16, 4, 70), own = (float)(whose & 255) / 255;
        return (Spot){ in * (0.75f + 0.25f * own) + 0.14f * n, 0.17f + in * (0.19f + 0.19f * own) + 0.13f * n, in };
    }
    case kGrainPaving: {
        const float in = Course(u, v, 7, 7, 0.09f, &whose), n = Rough(u, v, 14, 4, 80), own = (float)(whose & 255) / 255;
        return (Spot){ in * 0.8f + 0.2f * n, 0.22f + in * (0.16f + 0.14f * own) + 0.16f * n, in };
    }
    case kGrainShingles: {
        const float row = v * 12, r = row - floorf(row), col = u * 14 + ((M3dFloor(row) & 1) ? 0.5f : 0), c = col - floorf(col), own = Hash(M3dFloor(col) % 14, M3dFloor(row), 90);
        const float round = 0.30f * (2 * c - 1) * (2 * c - 1), low = r + round, gap = M3dSmoothstep(M3dLeast(c, 1 - c) / 0.10f);
        const float part = low < 1 ? low : low - 1;
        return (Spot){ part * 0.9f * (0.7f + 0.3f * gap), 0.24f + 0.26f * part * (0.5f + 0.5f * gap) + 0.18f * own + 0.05f * Noise(u, v, 90, 30, 91), part };
    }
    case kGrainPlanks: {
        const float col = u * 9, c = col - floorf(col), own = Hash(M3dFloor(col), 1, 95), line = Noise(u, v, 90, 5, 96), in = Edge(c, 0.09f);
        return (Spot){ in * 0.7f + 0.2f * line, 0.20f + in * (0.16f + 0.16f * own) + 0.20f * line, in };
    }
    case kGrainThatch: {
        const float row = v * 5 + 0.25f * Noise(u, v, 20, 20, 100), r = row - floorf(row), straw = Noise(u, v, 128, 12, 101), thick = Noise(u, v, 30, 10, 102);
        return (Spot){ r * 0.7f + straw * 0.3f, 0.20f + 0.22f * r + 0.28f * straw + 0.10f * thick, r };
    }
    case kGrainLeaves: {
        const float leaf = Leaves(u, v, 26, 110, &whose), under = Leaves(u, v, 19, 111, &second_of), own = (float)(whose & 255) / 255, clump = Rough(u, v, 5, 4, 113), top = M3dMost(leaf, under * 0.7f);
        return (Spot){ top * 0.7f + clump * 0.5f, 0.17f + 0.30f * top + 0.10f * own * (leaf > 0) + 0.30f * clump, own };
    }
    default: {
        const float n = Rough(u, v, 5, 5, 120), run = Noise(u, v, 40, 3, 126);
        return (Spot){ n * 0.5f, 0.38f + 0.18f * n + 0.08f * run, n };
    }
    }
}

typedef struct Making { float *high; int which; } Making;

static void HighBand(int band, int bands, void *data)
{
    Making *m = data;
    for (int v = kGrainSize * band / bands; v < kGrainSize * (band + 1) / bands; v++) for (int u = 0; u < kGrainSize; u++) {
        const Spot p = SpotOf((M3dGrain)m->which, ((float)u + 0.5f) / kGrainSize, ((float)v + 0.5f) / kGrainSize);
        const int i = v * kGrainSize + u;
        m->high[i] = p.high;
        kM3dGrain[m->which][0][i] = (M3dFour)(M3dClamp(p.bright, 0, 1) * 255) | (M3dFour)(M3dClamp(p.mask, 0, 1) * 255) << 48;
    }
}
static void SlopeBand(int band, int bands, void *data)
{
    static const float kSteep[kGrains] = { 0.9f, 0.7f, 1.5f, 1.4f, 0.8f, 1.6f, 0.9f, 1.1f, 0.9f, 0.4f };
    Making *m = data;
    const float *h = m->high, k = 420 * kSteep[m->which];
    const int all = kGrainSize - 1;
    for (int v = kGrainSize * band / bands; v < kGrainSize * (band + 1) / bands; v++) for (int u = 0; u < kGrainSize; u++) {
        const float du = h[v * kGrainSize + ((u + 1) & all)] - h[v * kGrainSize + ((u - 1) & all)], dv = h[((v + 1) & all) * kGrainSize + u] - h[((v - 1) & all) * kGrainSize + u];
        kM3dGrain[m->which][0][v * kGrainSize + u] |= (M3dFour)(M3dClamp(128 + du * k, 0, 255)) << 16 | (M3dFour)(M3dClamp(128 + dv * k, 0, 255)) << 32;
    }
}

int M3dGrainMake(void)
{
    if (kM3dGrain[0][0]) return 1;
    size_t all = 0;
    for (int i = 0; i < kGrainSizes; i++) all += (size_t)(kGrainSize >> i) * (size_t)(kGrainSize >> i);
    M3dFour *p = malloc(all * kGrains * sizeof *p);
    float *high = malloc(kGrainSize * kGrainSize * sizeof *high);
    if (!p || !high) { free(p), free(high); return 0; }
    for (int g = 0; g < kGrains; g++) for (int i = 0; i < kGrainSizes; i++) kM3dGrain[g][i] = p, p += (size_t)(kGrainSize >> i) * (size_t)(kGrainSize >> i);
    for (int g = 0; g < kGrains; g++) {
        Making m = { high, g };
        M3dParallel(HighBand, &m), M3dParallel(SlopeBand, &m);
        for (int i = 1; i < kGrainSizes; i++) for (int v = 0, n = kGrainSize >> i; v < n; v++) for (int u = 0; u < n; u++) {
            const M3dFour *a = kM3dGrain[g][i - 1] + v * 2 * n * 2 + u * 2, *b = a + n * 2;
            kM3dGrain[g][i][v * n + u] = (a[0] + a[1] + b[0] + b[1] + 0x0002000200020002ull) >> 2 & kFour;
        }
    }
    free(high);
    return 1;
}
