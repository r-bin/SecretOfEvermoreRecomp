/*
 * 3D maps, the flights: the land (docs/renderer/flight.md, *The land*). The game's world is a flat picture of 128x128 tiles in the Mode 7 half of VRAM.
 * Its tiles are few and each means one thing, so the shape can be read from them, dot by dot:
 *
 *   levels    a cliff is painted dark at its top and orange at its foot. Those rims are held, the sea is held at 0, and everything
 *             between relaxes like a sheet of rubber: plateaus stay level, and where a cliff ends the ground becomes a slope.
 *   rock      rises with the distance from its rim, broken by ridges; the crater is a cone of its own
 *   woods     a canopy with crowns; dunes and boulders as they are painted
 *   light     once for the whole world: who sees the sun, and how much of the sky
 */
#include "soe_maps3d_flight.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_model.h"

const float kM3dLandSun[3] = { -0.5735f, 0.6428f, -0.5080f };

enum { kStep = 2, kGrid = kLandSize / kStep };
#define kCliff 9.0f               /* how high a cliff is */
#define kPeaks 25.0f              /* what the mountains tend to */
#define kFar 1e6f

/* ---- what a tile is ---- */

enum { kTileGround, kTileWood, kTileSea, kTileRiver, kTileCliff, kTileRock, kTileTar, kTileStone, kTileThings };

static int TileIs(int t)
{
    static const uint8_t kRange[][3] = {
        { 0x14, 0x17, kTileWood }, { 0x1C, 0x1F, kTileWood }, { 0x24, 0x27, kTileWood }, { 0x2C, 0x2F, kTileWood },
        { 0x50, 0x52, kTileSea }, { 0x62, 0x67, kTileSea }, { 0x6A, 0x6A, kTileSea }, { 0x6D, 0x6D, kTileSea }, { 0x72, 0x72, kTileSea }, { 0x75, 0x75, kTileSea }, { 0x7A, 0x7D, kTileSea },
        { 0x06, 0x06, kTileRiver }, { 0x23, 0x23, kTileRiver }, { 0x2B, 0x2B, kTileRiver }, { 0x4B, 0x4B, kTileRiver }, { 0x53, 0x53, kTileRiver }, { 0x5A, 0x5B, kTileRiver }, { 0x6B, 0x6C, kTileRiver }, { 0x73, 0x74, kTileRiver },
        { 0xD0, 0xD3, kTileCliff }, { 0xD8, 0xDB, kTileCliff }, { 0xE0, 0xE2, kTileCliff }, { 0xE8, 0xEA, kTileCliff },
        { 0x48, 0x4A, kTileRock }, { 0x58, 0x59, kTileRock }, { 0x60, 0x61, kTileRock }, { 0xB0, 0xCB, kTileRock }, { 0xDD, 0xDE, kTileRock }, { 0xE4, 0xE7, kTileRock }, { 0xEC, 0xF7, kTileRock },
        { 0x7E, 0x7F, kTileTar }, { 0x86, 0x87, kTileTar }, { 0x98, 0xAD, kTileTar },
        { 0x02, 0x05, kTileStone }, { 0x07, 0x0A, kTileStone }, { 0x0C, 0x0D, kTileStone }, { 0x10, 0x12, kTileStone }, { 0x18, 0x18, kTileStone }, { 0x28, 0x2A, kTileStone }, { 0x30, 0x32, kTileStone }, { 0x38, 0x3A, kTileStone },
        { 0x20, 0x20, kTileThings }, { 0x68, 0x71, kTileThings }, { 0x76, 0x77, kTileThings }, { 0x80, 0x93, kTileThings },
    };
    for (size_t i = 0; i < sizeof kRange / sizeof *kRange; i++) if (t >= kRange[i][0] && t <= kRange[i][1]) return kRange[i][2];
    return kTileGround;
}

/* The colours of the map come in rows of eight: greys, oranges, greens, blues, purples, fire, reds, sand, black, sea. */
enum { kGrey = 4, kOrange = 5, kGreen = 6, kBlue = 7, kPurple = 8, kFlame = 9, kSandRow = 11, kBlack = 12, kSeaRow = 13 };
static int Row(int dot) { return dot >> 3; }

static M3dLandKind KindOf(int tile, int dot)
{
    const int row = Row(dot);
    switch (tile) {
    case kTileWood: return row == kGreen || row == kOrange || row == kGrey || row == kPurple ? kLandWood : kLandGround;
    case kTileSea: return row == kSeaRow || row == kBlue ? kLandSea : kLandGround;
    case kTileRiver: return row == kSeaRow || row == kBlue ? kLandLake : kLandGround;
    case kTileCliff: return row == kOrange || row == kPurple ? kLandCliff : kLandGround;
    case kTileRock: return row == kFlame || row == kOrange ? kLandLava : row == kPurple || row == kBlack || row == kGrey ? kLandRock : kLandGround;
    case kTileTar: return row == kBlack || row == kGrey ? kLandTar : kLandGround;
    case kTileStone: return row == kGrey || row == kPurple || row == kSeaRow ? kLandStone : kLandGround;
    default: return kLandGround;
    }
}

/* ---- numbers ---- */

static float Hash(int x, int y, int salt)
{
    uint32_t h = (uint32_t)x * 0x8DA6B343u ^ (uint32_t)y * 0xD8163841u ^ (uint32_t)salt * 0xCB1AB31Fu;
    h = (h ^ h >> 13) * 0x5BD1E995u;
    return (float)((h ^ h >> 15) & 0xFFFF) / 65535.0f;
}

/* Smooth noise that goes round with the world: `cell` dots a step, a power of two. */
static float Noise(float x, float z, int cell, int salt)
{
    const float fx = x / (float)cell, fz = z / (float)cell;
    const int ix = M3dFloor(fx), iz = M3dFloor(fz), wrap = kLandSize / cell - 1;
    const float tx = M3dSmoothstep(fx - (float)ix), tz = M3dSmoothstep(fz - (float)iz);
    const float a = Hash(ix & wrap, iz & wrap, salt), b = Hash((ix + 1) & wrap, iz & wrap, salt), c = Hash(ix & wrap, (iz + 1) & wrap, salt), d = Hash((ix + 1) & wrap, (iz + 1) & wrap, salt);
    return (a + (b - a) * tx) * (1 - tz) + (c + (d - c) * tx) * tz;
}

float M3dLandUp(const float *field, float x, float z)
{
    const int ix = M3dFloor(x - 0.5f), iz = M3dFloor(z - 0.5f);
    const float tx = x - 0.5f - (float)ix, tz = z - 0.5f - (float)iz;
    const float a = field[M3dLandAt(ix, iz)], b = field[M3dLandAt(ix + 1, iz)], c = field[M3dLandAt(ix, iz + 1)], d = field[M3dLandAt(ix + 1, iz + 1)];
    return (a + (b - a) * tx) * (1 - tz) + (c + (d - c) * tx) * tz;
}

/* How far each dot is from the next one that is 0 in `far` (chamfer, going round once). */
static void Distances(float *far)
{
    for (int round = 0; round < 2; round++) {
        for (int z = 0; z < kLandSize; z++) for (int x = 0; x < kLandSize; x++) {
            float *f = &far[z * kLandSize + x], v = *f;
            v = M3dLeast(v, M3dLeast(far[M3dLandAt(x - 1, z)], far[M3dLandAt(x, z - 1)]) + 1);
            *f = M3dLeast(v, M3dLeast(far[M3dLandAt(x - 1, z - 1)], far[M3dLandAt(x + 1, z - 1)]) + 1.4142f);
        }
        for (int z = kLandSize - 1; z >= 0; z--) for (int x = kLandSize - 1; x >= 0; x--) {
            float *f = &far[z * kLandSize + x], v = *f;
            v = M3dLeast(v, M3dLeast(far[M3dLandAt(x + 1, z)], far[M3dLandAt(x, z + 1)]) + 1);
            *f = M3dLeast(v, M3dLeast(far[M3dLandAt(x + 1, z + 1)], far[M3dLandAt(x - 1, z + 1)]) + 1.4142f);
        }
    }
}

/* ---- the levels ---- */

/* The sheet of rubber at one size, begun with the coarser one's result. held: a height, or below 0 where it is free. */
static void Relax(float *sheet, const float *held, int n, int rounds)
{
    for (int i = 0; i < n * n; i++) if (held[i] >= 0) sheet[i] = held[i];
    for (int r = 0; r < rounds; r++) for (int odd = 0; odd < 2; odd++)
        for (int z = 0; z < n; z++) for (int x = (z + odd) & 1; x < n; x += 2) {
            const int i = z * n + x;
            if (held[i] >= 0) continue;
            const float mean = (sheet[z * n + ((x + 1) & (n - 1))] + sheet[z * n + ((x - 1) & (n - 1))] + sheet[((z + 1) & (n - 1)) * n + x] + sheet[((z - 1) & (n - 1)) * n + x]) * 0.25f;
            sheet[i] += (mean - sheet[i]) * 1.7f;
        }
}

static int Levels(const M3dLand *l, float *sheet)
{
    enum { kSizes = 4 };                       /* 64, 128, 256, 512 cells */
    float *held[kSizes] = { 0 }, *was = calloc(kGrid * kGrid, sizeof *was);
    int ok = was != NULL;
    for (int s = 0; s < kSizes; s++) ok &= (held[s] = malloc((size_t)(kGrid >> s) * (size_t)(kGrid >> s) * sizeof **held)) != NULL;
    if (ok) {
        for (int cz = 0; cz < kGrid; cz++) for (int cx = 0; cx < kGrid; cx++) {
            int dark = 0, orange = 0, sea = 0;
            for (int z = cz * kStep - 1; z <= cz * kStep + kStep; z++) for (int x = cx * kStep - 1; x <= cx * kStep + kStep; x++) {
                const int i = M3dLandAt(x, z);
                if (l->kind[i] == kLandCliff) { if (Row(l->dot[i]) == kPurple) dark++; else orange++; }
                sea += l->kind[i] == kLandSea && TileIs(l->tile[((z & kLandMask) >> 3) * kLandTiles + ((x & kLandMask) >> 3)]) == kTileSea;
            }
            /* A lake up on a plateau is painted with the sea's tiles: only the open sea is held, found below. */
            held[0][cz * kGrid + cx] = sea >= 12 ? -2 : dark + orange < 5 ? -1 : dark >= orange * 3 ? kCliff : orange >= dark * 2 ? 0 : -1;
        }
        /* The open sea: from the north-west corner over water alone. */
        int *stack = malloc(kGrid * kGrid * sizeof *stack), n = 0;
        ok = stack != NULL;
        if (ok) {
            stack[n++] = 0, held[0][0] = 0;
            while (n) {
                const int i = stack[--n], x = i % kGrid, z = i / kGrid;
                const int next[4] = { z * kGrid + ((x + 1) & (kGrid - 1)), z * kGrid + ((x - 1) & (kGrid - 1)), ((z + 1) & (kGrid - 1)) * kGrid + x, ((z - 1) & (kGrid - 1)) * kGrid + x };
                for (int k = 0; k < 4; k++) if (held[0][next[k]] == -2) held[0][next[k]] = 0, stack[n++] = next[k];
            }
        }
        free(stack);
        for (int s = 1; s < kSizes; s++) for (int z = 0, m = kGrid >> s; z < m; z++) for (int x = 0; x < m; x++) {
            float sum = 0;
            int k = 0;
            for (int j = 0; j < 4; j++) { const float h = held[s - 1][(z * 2 + (j >> 1)) * m * 2 + x * 2 + (j & 1)]; if (h >= 0) sum += h, k++; }
            held[s][z * m + x] = k ? sum / (float)k : -1;
        }
        for (int s = kSizes - 1; s >= 0; s--) {
            const int m = kGrid >> s;
            for (int z = m - 1; s < kSizes - 1 && z >= 0; z--) for (int x = m - 1; x >= 0; x--) sheet[z * m + x] = was[(z >> 1) * (m >> 1) + (x >> 1)];
            if (s == kSizes - 1) memset(sheet, 0, (size_t)(m * m) * sizeof *sheet);
            Relax(sheet, held[s], m, s == kSizes - 1 ? 160 : 40);
            memcpy(was, sheet, (size_t)(m * m) * sizeof *sheet);
        }
    }
    for (int s = 0; s < kSizes; s++) free(held[s]);
    free(was);
    return ok;
}

static float SheetAt(const float *sheet, int x, int z)
{
    const float fx = ((float)x + 0.5f) / kStep - 0.5f, fz = ((float)z + 0.5f) / kStep - 0.5f;
    const int ix = M3dFloor(fx), iz = M3dFloor(fz), m = kGrid - 1;
    const float tx = fx - (float)ix, tz = fz - (float)iz;
    const float a = sheet[(iz & m) * kGrid + (ix & m)], b = sheet[(iz & m) * kGrid + ((ix + 1) & m)], c = sheet[((iz + 1) & m) * kGrid + (ix & m)], d = sheet[((iz + 1) & m) * kGrid + ((ix + 1) & m)];
    return (a + (b - a) * tx) * (1 - tz) + (c + (d - c) * tx) * tz;
}

/* Every lake is as level as water: the mean of what the sheet gives it. Rivers follow the ground. */
static void LevelLakes(M3dLand *l, float *up)
{
    static const int kNext[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    int *stack = malloc(kLandDots * sizeof *stack);
    uint8_t *seen = calloc(kLandDots, 1);
    for (int i = 0; stack && seen && i < kLandDots; i++) {
        if (l->kind[i] != kLandSea || seen[i]) continue;
        int n = 1, done = 0;
        double sum = 0;
        stack[0] = i, seen[i] = 1;
        while (done < n) {
            const int at = stack[done++];
            sum += up[at];
            for (int k = 0; k < 4; k++) {
                const int j = M3dLandAt(at % kLandSize + kNext[k][0], at / kLandSize + kNext[k][1]);
                if (l->kind[j] == kLandSea && !seen[j]) seen[j] = 1, stack[n++] = j;
            }
        }
        const float level = (float)(sum / n);
        for (int k = 0; k < n; k++) { up[stack[k]] = n > 60000 ? 0 : level; if (n <= 60000) l->kind[stack[k]] = kLandLake; }
    }
    free(stack);
    free(seen);
}

/* ---- the shape ---- */

typedef struct Shaping { M3dLand *l; const float *sheet, *rock, *wood, *sea; float crater_x, crater_z; int crater; } Shaping;

/* Crowns of trees: the nearest of the points strewn over cells of four dots. */
static float Crowns(int x, int z)
{
    const float px = (float)x + 0.5f, pz = (float)z + 0.5f;
    float best = 9;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        const int cx = (x >> 2) + i, cz = (z >> 2) + j, wrap = kLandSize / 4 - 1;
        const float dx = ((float)cx + 0.2f + 0.6f * Hash(cx & wrap, cz & wrap, 7)) * 4 - px, dz = ((float)cz + 0.2f + 0.6f * Hash(cx & wrap, cz & wrap, 8)) * 4 - pz;
        best = M3dLeast(best, dx * dx + dz * dz);
    }
    return M3dMost(0, 1 - best / 6.5f);
}

static float Ridges(float x, float z)
{
    /* The ridges wander: straight ones follow the grid of the noise. */
    const float wx = x + 9 * (Noise(x, z, 16, 21) - 0.5f), wz = z + 9 * (Noise(x, z, 16, 22) - 0.5f);
    const float a = 1 - fabsf(2 * Noise(wx, wz, 32, 1) - 1), b = 1 - fabsf(2 * Noise(wx, wz, 16, 2) - 1), c = 1 - fabsf(2 * Noise(wx, wz, 8, 3) - 1), d = 1 - fabsf(2 * Noise(x, z, 4, 6) - 1);
    return 0.42f * a * a * a + 0.38f * b * b + 0.26f * c * c * (0.3f + b) + 0.06f * d;
}

static void ShapeBand(int band, int bands, void *data)
{
    const Shaping *s = data;
    M3dLand *l = s->l;
    for (int z = kLandSize * band / bands; z < kLandSize * (band + 1) / bands; z++) for (int x = 0; x < kLandSize; x++) {
        const int i = z * kLandSize + x, tile = l->tile[(z >> 3) * kLandTiles + (x >> 3)];
        const M3dLandKind kind = (M3dLandKind)l->kind[i];
        float up = SheetAt(s->sheet, x, z);
        if (kind == kLandSea) { l->up[i] = 0; continue; }
        up += 1.6f * (1 - 1 / (1 + s->sea[i] * 0.18f)) + 0.5f * M3dLeast(s->sea[i] / 12, 1) * (Noise((float)x, (float)z, 16, 4) - 0.3f);       /* out of the water, and never quite flat */
        if (kind == kLandWood) up += M3dSmoothstep(s->wood[i] / 2.2f) * (1.7f + 1.7f * Crowns(x, z) + 1.1f * Noise((float)x, (float)z, 8, 5));
        if (kind == kLandRock || kind == kLandLava) {
            const float d = s->rock[i];
            up += kPeaks * (1 - expf(-d / 15)) * (0.42f + 1.0f * Ridges((float)x, (float)z)) + 1.2f * M3dLeast(d, 2) * 0.5f;
        }
        if (s->crater) {
            float dx = (float)x + 0.5f - s->crater_x, dz = (float)z + 0.5f - s->crater_z;
            const float r = sqrtf(dx * dx + dz * dz);
            if (r < 40) {
                const float bent = r + 1.6f * (Noise((float)x, (float)z, 8, 9) - 0.5f) * M3dSmoothstep(r / 12), cone = 29 - 0.95f * M3dMost(bent - 5.6f, 0) + 0.012f * bent * bent;
                const float hole = 20.5f + 8.5f * M3dSmoothstep((bent - 3.2f) / 2.4f);
                if (kind == kLandRock || kind == kLandLava) up = M3dMost(up * M3dSmoothstep((r - 7) / 6), cone);
                if (bent < 5.6f) up = hole;
            }
        }
        if (kind == kLandLake) up -= 1.1f;
        if (kind == kLandTar) up -= 1.4f;
        if (tile == 0x0F) { const float dx = (float)(x & 7) - 3.3f, dz = (float)(z & 7) - 3.3f; up += 2.3f * sqrtf(M3dMost(0, 1 - (dx * dx + dz * dz) / 11)); }       /* a boulder */
        l->up[i] = up;
    }
}

/* Dunes are painted as light and dark: the paint, evened out, is their height. */
static int Dunes(M3dLand *l)
{
    static const uint8_t kLight[8] = { 7, 6, 5, 4, 3, 2, 1, 0 };          /* 88 the lightest sand .. 95 */
    float *rough = malloc(kLandDots * sizeof *rough);
    if (!rough) return 0;
    for (int i = 0; i < kLandDots; i++) rough[i] = Row(l->dot[i]) == kSandRow ? (float)kLight[l->dot[i] & 7] : 3.5f;
    for (int z = 0; z < kLandSize; z++) for (int x = 0; x < kLandSize; x++) {
        const int i = z * kLandSize + x, t = l->tile[(z >> 3) * kLandTiles + (x >> 3)];
        if (l->kind[i] != kLandGround || !(t == 0x34 || t == 0x35 || t == 0x3C || t == 0x3D || t == 0x55 || t == 0x56 || t == 0x5C)) continue;
        float sum = 0;
        for (int j = -2; j <= 2; j++) for (int k = -2; k <= 2; k++) sum += rough[M3dLandAt(x + k, z + j)];
        l->up[i] += (sum / 25 - 4) * 0.55f;
    }
    free(rough);
    return 1;
}

/* A little smoother than the dots, but not over a rim. */
static int Soften(M3dLand *l, float *spare)
{
    memcpy(spare, l->up, kLandDots * sizeof *spare);
    for (int z = 0; z < kLandSize; z++) for (int x = 0; x < kLandSize; x++) {
        const int i = z * kLandSize + x;
        if (l->kind[i] == kLandSea || l->kind[i] == kLandLake || l->kind[i] == kLandTar) continue;
        const float mean = (spare[M3dLandAt(x - 1, z)] + spare[M3dLandAt(x + 1, z)] + spare[M3dLandAt(x, z - 1)] + spare[M3dLandAt(x, z + 1)]) * 0.25f;
        l->up[i] = spare[i] * 0.5f + mean * 0.5f;
    }
    return 1;
}

/* Huts, stalls, ruins: what is drawn on the ground in no colour of the ground rises with the distance from its outline, as a roof does. */
static void Outlines(M3dLand *l, float *in)
{
    for (int i = 0; i < kLandDots; i++) {
        const int t = l->tile[(i / kLandSize >> 3) * kLandTiles + (i % kLandSize >> 3)], row = Row(l->dot[i]);
        const int thing = (t >= 0x68 && t <= 0x71 && t != 0x6A && t != 0x6B && t != 0x6C && t != 0x6D) || t == 0x76 || t == 0x77 || t == 0x04 || t == 0x05 || t == 0x0C || t == 0x0D;
        in[i] = thing && row != kSandRow && row != kGreen ? kFar : 0;
    }
    Distances(in);
    for (int i = 0; i < kLandDots; i++) if (in[i] > 0) l->up[i] += 0.8f + 1.3f * M3dLeast(in[i], 3.5f);
}

/* ---- light ---- */

static void SunBand(int band, int bands, void *data)
{
    M3dLand *l = data;
    const float flat = sqrtf(kM3dLandSun[0] * kM3dLandSun[0] + kM3dLandSun[2] * kM3dLandSun[2]), dx = kM3dLandSun[0] / flat, dz = kM3dLandSun[2] / flat, rise = kM3dLandSun[1] / flat;
    for (int z = kLandSize * band / bands; z < kLandSize * (band + 1) / bands; z++) for (int x = 0; x < kLandSize; x++) {
        const int i = z * kLandSize + x;
        const float from = l->solid[i] + 0.15f;
        float lit = 1;
        for (float t = 1; t < 40 && from + t * rise < l->top && lit > 0; t += t < 8 ? 0.8f : 1.6f) {
            const float over = M3dLandUp(l->solid, (float)x + 0.5f + dx * t, (float)z + 0.5f + dz * t) - (from + t * rise);
            lit = M3dLeast(lit, 1 - (over / t + 0.05f) * 9);         /* the farther the edge, the softer */
        }
        l->sun[i] = (uint8_t)(M3dClamp(lit, 0, 1) * 255);
    }
}

/* The mean over a square, by running sums along rows and then columns. */
static void Mean(const float *from, float *to, float *spare, int reach)
{
    const float part = 1 / (float)(2 * reach + 1);
    for (int z = 0; z < kLandSize; z++) {
        float sum = 0;
        for (int x = -reach; x <= reach; x++) sum += from[M3dLandAt(x, z)];
        for (int x = 0; x < kLandSize; x++) { spare[z * kLandSize + x] = sum * part; sum += from[M3dLandAt(x + reach + 1, z)] - from[M3dLandAt(x - reach, z)]; }
    }
    float sum[kLandSize] = { 0 };
    for (int z = -reach; z <= reach; z++) for (int x = 0; x < kLandSize; x++) sum[x] += spare[M3dLandAt(x, z)];
    for (int z = 0; z < kLandSize; z++) for (int x = 0; x < kLandSize; x++) { to[z * kLandSize + x] = sum[x] * part; sum[x] += spare[M3dLandAt(x, z + reach + 1)] - spare[M3dLandAt(x, z - reach)]; }
}

static void Light(M3dLand *l, float *a, float *b)
{
    M3dParallel(SunBand, l);
    Mean(l->solid, a, b, 3);
    for (int i = 0; i < kLandDots; i++) l->open[i] = (uint8_t)(M3dClamp(1 - M3dMost(a[i] - l->solid[i], 0) * 0.11f, 0.45f, 1) * 255);
    Mean(l->solid, a, b, 12);
    for (int i = 0; i < kLandDots; i++) l->open[i] = (uint8_t)((float)l->open[i] * M3dClamp(1 - M3dMost(a[i] - l->solid[i], 0) * 0.035f, 0.6f, 1));
}

/* ---- all of it ---- */

/* A corner of the mesh is the mean of the dots round it, as many as its level has to a step; each level from the one before. */
static void Corners(M3dLand *l)
{
    for (int level = 0; level < 4; level++) {
        const int n = kLandSize >> level, all = n - 1;
        const float *from = level ? l->corner[level - 1] : l->up;
        for (int z = 0; z < n; z++) for (int x = 0; x < n; x++) {
            float sum = 0;
            if (!level) sum = (from[M3dLandAt(x, z)] + from[M3dLandAt(x - 1, z)] + from[M3dLandAt(x, z - 1)] + from[M3dLandAt(x - 1, z - 1)]) * 4;
            else for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) sum += from[((z * 2 + j) & (all * 2 + 1)) * n * 2 + ((x * 2 + i) & (all * 2 + 1))] * (float)((2 - abs(i)) * (2 - abs(j)));
            l->corner[level][z * n + x] = sum / 16;
        }
    }
    memset(l->rises, 0, sizeof l->rises);
    for (int z = 0; z < kLandSize; z++) for (int x = 0; x < kLandSize; x++) if (l->up[z * kLandSize + x] > 0)
        for (int k = 0; k < 4; k++) l->rises[((z + (k >> 1)) & kLandMask) / 32 * (kLandSize / 32) + ((x + (k & 1)) & kLandMask) / 32] = 1;
}

static int Room(M3dLand *l)
{
    if (l->dot) return 1;
    uint8_t *bytes = malloc(kLandDots * 5);
    float *floats = malloc((kLandDots * 3 + kLandDots / 4 + kLandDots / 16 + kLandDots / 64) * sizeof *floats);
    if (!bytes || !floats) { free(bytes); free(floats); return 0; }
    l->dot = bytes, l->kind = bytes + kLandDots, l->sun = bytes + 2 * kLandDots, l->open = bytes + 3 * kLandDots, l->shore = bytes + 4 * kLandDots;
    l->up = floats, l->solid = floats + kLandDots, l->corner[0] = l->solid + kLandDots;
    for (int i = 1; i < 4; i++) l->corner[i] = l->corner[i - 1] + (kLandDots >> 2 * (i - 1));
    return 1;
}

static uint32_t NameOf(const uint16_t *vram)
{
    uint32_t h = 0x811C9DC5u;
    for (int i = 0; i < 0x4000; i++) h = (h ^ vram[i]) * 0x01000193u;
    return h ? h : 1;
}

int M3dLandOf(M3dLand *l, const uint16_t *vram)
{
    const uint32_t name = NameOf(vram);
    if (l->built == name) return 1;
    l->built = 0;
    if (!Room(l)) return 0;
    for (int i = 0; i < kLandTiles * kLandTiles; i++) l->tile[i] = (uint8_t)vram[i];
    for (int z = 0; z < kLandSize; z++) for (int x = 0; x < kLandSize; x++) {
        const int t = l->tile[(z >> 3) * kLandTiles + (x >> 3)], dot = vram[t * 64 + (z & 7) * 8 + (x & 7)] >> 8;
        l->dot[z * kLandSize + x] = (uint8_t)dot;
        l->kind[z * kLandSize + x] = (uint8_t)KindOf(TileIs(t), dot);
    }
    float *rock = malloc(kLandDots * sizeof *rock), *wood = malloc(kLandDots * sizeof *wood), *sea = malloc(kLandDots * sizeof *sea), *sheet = malloc(kGrid * kGrid * sizeof *sheet);
    int ok = rock && wood && sea && sheet && Levels(l, sheet);
    if (ok) {
        for (int i = 0; i < kLandDots; i++) {
            rock[i] = l->kind[i] == kLandRock || l->kind[i] == kLandLava ? kFar : 0;
            wood[i] = l->kind[i] == kLandWood ? kFar : 0;
            sea[i] = l->kind[i] == kLandSea ? 0 : kFar;
        }
        Distances(rock), Distances(wood), Distances(sea);
        Shaping s = { .l = l, .sheet = sheet, .rock = rock, .wood = wood, .sea = sea };
        for (int i = 0; i < kLandTiles * kLandTiles; i++) if (l->tile[i] == 0x58) s.crater = 1, s.crater_x = (float)(i % kLandTiles * 8) + 7.6f, s.crater_z = (float)(i / kLandTiles * 8) + 7.6f;
        M3dParallel(ShapeBand, &s);
        ok = Dunes(l);
        LevelLakes(l, l->up);
        Soften(l, rock);
        Outlines(l, rock);
        /* On water: how far the land is. */
        for (int i = 0; i < kLandDots; i++) wood[i] = l->kind[i] == kLandSea || l->kind[i] == kLandLake ? kFar : 0;
        Distances(wood);
        for (int i = 0; i < kLandDots; i++) l->shore[i] = (uint8_t)M3dLeast(wood[i] * 4, 255);
        l->fires = 0;
        if (s.crater) l->fire[l->fires++] = (M3dFire){ s.crater_x, 21, s.crater_z, 5, 1 };
        memcpy(l->solid, l->up, kLandDots * sizeof *l->solid);
        M3dLandMarks(l);
        l->top = 0;
        for (int i = 0; i < kLandDots; i++) l->top = M3dMost(l->top, l->solid[i]);
        Light(l, rock, wood);
        Corners(l);
        l->built = name;
    }
    free(rock), free(wood), free(sea), free(sheet);
    return ok;
}
