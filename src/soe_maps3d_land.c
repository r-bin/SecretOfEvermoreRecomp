/*
 * 3D maps, the flights: the land (docs/renderer/flight.md, *The land*). The game's world is a flat picture of 128x128 tiles in the Mode 7 half of VRAM.
 * Its tiles are few and each means one thing, so the shape can be read from them, dot by dot:
 *
 *   levels    every tile of a cliff says which of its sides is the high one. Those are held, the sea is held at 0, and everything
 *             between relaxes like a sheet of rubber: plateaus stay level, and where a cliff ends the ground becomes a slope.
 *   dry bed   the river that ends before the pyramid once went on, round it: the same bed, deeper and without water
 *   rock      rises with the distance from its rim, broken by ridges; the crater is a cone of its own
 *   woods     are ground with trees on it (soe_maps3d_grove.c)
 *   rivers    run downhill to the open sea, whose distance along the water says which way
 *
 * The picture is a sketch, not a model: outlines are drawn soft and cut anew by whoever colours them, so no dot of it is seen as a square.
 */
#include "soe_maps3d_flight.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_model.h"

enum { kStep = 2, kGrid = kLandSize / kStep };
#define kCliff 9.0f               /* how high a cliff is */
#define kFallen 1.6f              /* so many times as high is it where the river of the jungle comes down */
#define kHomes 15.0f              /* and the one people live in, behind the ship */
#define kDryBed 2.6f              /* how deep the river without water lies */
#define kPeaks 25.0f              /* what the mountains tend to */
#define kFar 1e6f

/* ---- what a tile is ---- */

enum { kTileGround, kTileWood, kTileSea, kTileRiver, kTileCliff, kTileShip, kTileRock, kTileTar, kTileStone, kTileThings };

static int TileIs(int t)
{
    static const uint8_t kRange[][3] = {
        { 0x14, 0x17, kTileWood }, { 0x1C, 0x1F, kTileWood }, { 0x24, 0x27, kTileWood }, { 0x2C, 0x2F, kTileWood },
        { 0x50, 0x52, kTileSea }, { 0x62, 0x67, kTileSea }, { 0x6A, 0x6A, kTileSea }, { 0x6D, 0x6D, kTileSea }, { 0x72, 0x72, kTileSea }, { 0x75, 0x75, kTileSea }, { 0x7A, 0x7D, kTileSea },
        { 0x06, 0x06, kTileRiver }, { 0x23, 0x23, kTileRiver }, { 0x2B, 0x2B, kTileRiver }, { 0x4B, 0x4B, kTileRiver }, { 0x53, 0x53, kTileRiver }, { 0x5A, 0x5B, kTileRiver }, { 0x6B, 0x6C, kTileRiver }, { 0x73, 0x74, kTileRiver },
        { 0xD0, 0xD3, kTileCliff }, { 0xD8, 0xDB, kTileCliff }, { 0xE0, 0xE2, kTileCliff }, { 0xE8, 0xEA, kTileCliff }, { 0x6E, 0x6F, kTileShip },
        { 0x48, 0x4A, kTileRock }, { 0x58, 0x59, kTileRock }, { 0x60, 0x61, kTileRock }, { 0xB0, 0xCB, kTileRock }, { 0xDD, 0xDE, kTileRock }, { 0xE4, 0xE7, kTileRock }, { 0xEC, 0xF7, kTileRock },
        { 0x7E, 0x7F, kTileTar }, { 0x86, 0x87, kTileTar }, { 0x98, 0xAD, kTileTar },
        { 0x02, 0x05, kTileStone }, { 0x07, 0x0A, kTileStone }, { 0x0C, 0x0D, kTileStone }, { 0x10, 0x12, kTileStone }, { 0x18, 0x18, kTileStone }, { 0x28, 0x2A, kTileStone }, { 0x30, 0x32, kTileStone }, { 0x38, 0x3A, kTileStone },
        { 0x20, 0x20, kTileThings }, { 0x68, 0x6D, kTileThings }, { 0x70, 0x71, kTileThings }, { 0x76, 0x77, kTileThings }, { 0x80, 0x93, kTileThings },
    };
    for (size_t i = 0; i < sizeof kRange / sizeof *kRange; i++) if (t >= kRange[i][0] && t <= kRange[i][1]) return kRange[i][2];
    return kTileGround;
}

/* The colours of the map come in rows of eight: greys, oranges, greens, blues, purples, fire, reds, sand, black, sea. */
enum { kGrey = 4, kOrange = 5, kGreen = 6, kBlue = 7, kPurple = 8, kFlame = 9, kSandRow = 11, kBlack = 12, kSeaRow = 13 };
static int Row(int dot) { return dot >> 3; }

static M3dLandKind KindOf(int tile_id, int dot)
{
    const int row = Row(dot);
    switch (TileIs(tile_id)) {
    case kTileWood: return row == kGreen || row == kOrange || row == kGrey || row == kPurple ? kLandWood : kLandGround;
    case kTileSea: return row == kSeaRow || row == kBlue ? kLandSea : kLandGround;
    case kTileRiver: return row == kSeaRow || row == kBlue ? kLandLake : kLandGround;
    case kTileCliff: return row == kOrange || row == kPurple ? kLandCliff : kLandGround;
    case kTileShip: return kLandCliff;                                       /* it hangs before the cliff, which goes on behind it */
    case kTileRock: return row == kFlame || row == kOrange ? kLandLava : row == kPurple || row == kBlack || row == kGrey ? kLandRock : kLandGround;
    case kTileTar: return row == kBlack || row == kGrey ? kLandTar : kLandGround;
    case kTileStone: return tile_id == 0x31 ? kLandStone : kLandGround;      /* walls and roofs stand on ground: the marks */
    default: return kLandGround;
    }
}

/* How high a dot of a cliff's tile is, 0 its foot, 1 its rim: straight ones and four corners, each of two tiles side by side. */
static float RimOf(int t, int x, int z)
{
    float up;
    switch (t) {
    case 0xD9: case 0x6E: case 0x6F: up = 7.5f - (float)z; break;            /* faces south */
    case 0xE1: up = (float)z + 0.5f; break;                                  /* north */
    case 0xD3: up = (float)x + 0.5f; break;                                  /* west */
    case 0xDB: up = 7.5f - (float)x; break;                                  /* east */
    case 0xD8: up = (float)(x - z) + 0.5f; break;                            /* south-west */
    case 0xD0: up = (float)(x + 8 - z) + 0.5f; break;
    case 0xD2: up = 15.5f - (float)(x + z); break;                           /* south-east */
    case 0xDA: up = 7.5f - (float)(x + z); break;
    case 0xE0: up = (float)(x + z) - 7.5f; break;                            /* north-west */
    case 0xE8: up = (float)(x + z) + 0.5f; break;
    case 0xEA: up = 7.5f - (float)(x - z); break;                            /* north-east */
    case 0xE2: up = -0.5f + (float)(z - x); break;
    default: up = 8;                                                         /* D1, E9: the edge of what lies above */
    }
    return M3dClamp((up / 8 - 0.5f) * 1.5f + 0.5f, 0, 1);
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

/* The river that ends below the temple once went on, west, south and round the pyramid: the map has it as dark ground, and the same tile on roads elsewhere.
 * Round the pyramid, which stands broader here than it is drawn, it keeps its distance. */
static int IsDry(const M3dLand *l, int at_x, int at_z)
{
    if (at_x < 526 || at_x > 580 || at_z < 630 || at_z > 744) return 0;
    const float fx = (float)at_x + 6 * (Noise((float)at_x, (float)at_z, 16, 31) - 0.5f), fz = (float)at_z + 6 * (Noise((float)at_x, (float)at_z, 16, 32) - 0.5f);
    if (fz > 700) {
        const float dx = M3dMost(M3dMost(540 - fx, fx - 564), 0), dz = M3dMost(M3dMost(710 - fz, fz - 729), 0), away = sqrtf(dx * dx + dz * dz);
        return away > 1.5f && away < 9.0f && (fx < 540 || fz < 710 || fx < 558);
    }
    const int x = M3dFloor(fx), z = M3dFloor(fz), t = l->tile[(z >> 3) * kLandTiles + (x >> 3)];
    return t == 0x46 || (t == 0x44 && (x & 7) + (z & 7) > 6) || (t == 0x4D && x > 566) || (t == 0x5A && x < 579 && z > 632);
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
    for (int z = 0; z < kLandSize; z++) {
        float *t = to + z * kLandSize;
        const float *add = spare + ((z + reach + 1) & kLandMask) * kLandSize, *take = spare + ((z - reach) & kLandMask) * kLandSize;
        for (int x = 0; x < kLandSize; x++) t[x] = sum[x] * part, sum[x] += add[x] - take[x];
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

/* The jungle lies on a high shelf, and its river falls down from it: the rim of the cliff rises towards that place. */
static float Shelf(const M3dLand *l, int x, int z)
{
    if (!l->fall) return kCliff;
    const float dx = M3dNearby((float)x - l->fall_x), dz = M3dNearby((float)z - l->fall_z), far = sqrtf(dx * dx + dz * dz * 4);
    return kCliff * (1 + (kFallen - 1) * M3dSmoothstep((96 - far) / 80));
}

static int Levels(const M3dLand *l, float *sheet)
{
    enum { kSizes = 4 };                       /* 64, 128, 256, 512 cells */
    float *held[kSizes] = { 0 }, *was = calloc(kGrid * kGrid, sizeof *was);
    int ok = was != NULL;
    for (int s = 0; s < kSizes; s++) ok &= (held[s] = malloc((size_t)(kGrid >> s) * (size_t)(kGrid >> s) * sizeof **held)) != NULL;
    if (ok) {
        for (int cz = 0; cz < kGrid; cz++) for (int cx = 0; cx < kGrid; cx++) {
            int rims = 0, sea = 0;
            float high = 0;
            for (int z = cz * kStep - 1; z <= cz * kStep + kStep; z++) for (int x = cx * kStep - 1; x <= cx * kStep + kStep; x++) {
                const int i = M3dLandAt(x, z);
                if (l->kind[i] == kLandCliff) rims++, high += RimOf(l->tile[(i / kLandSize >> 3) * kLandTiles + (i % kLandSize >> 3)], i % kLandSize & 7, i / kLandSize & 7);
                sea += l->kind[i] == kLandSea && TileIs(l->tile[((z & kLandMask) >> 3) * kLandTiles + ((x & kLandMask) >> 3)]) == kTileSea;
            }
            /* A lake up on a plateau is painted with the sea's tiles: only the open sea is held, found below. */
            held[0][cz * kGrid + cx] = sea >= 12 ? -2 : rims < 6 ? -1 : high / (float)rims * (cx * kStep > 704 && cx * kStep < 832 && cz * kStep > 640 && cz * kStep < 700 ? kHomes : Shelf(l, cx * kStep, cz * kStep));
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
        /* The swamp the river comes from lies a little higher than the place where it falls. */
        if (l->fall) for (int cz = 312 / kStep; cz < 412 / kStep; cz++) for (int cx = 604 / kStep; cx < 684 / kStep; cx++) if (held[0][cz * kGrid + cx] == -2) held[0][cz * kGrid + cx] = kCliff * kFallen + 0.2f;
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

typedef struct Shaping { M3dLand *l; const float *sheet, *rock, *sea; float crater_x, crater_z; int crater; } Shaping;     /* rock, sea: distances, evened out */

static float Ridges(float x, float z)
{
    /* The ridges wander: straight ones follow the grid of the noise. */
    const float wx = x + 9 * (Noise(x, z, 16, 21) - 0.5f), wz = z + 9 * (Noise(x, z, 16, 22) - 0.5f);
    const float a = 1 - fabsf(2 * Noise(wx, wz, 32, 1) - 1), b = 1 - fabsf(2 * Noise(wx, wz, 16, 2) - 1), c = 1 - fabsf(2 * Noise(wx, wz, 8, 3) - 1), d = 1 - fabsf(2 * Noise(wx, wz, 4, 6) - 1);
    return 0.42f * a * a * a + 0.38f * b * b + 0.26f * c * c * (0.3f + b) + 0.10f * d * d * (0.4f + c);
}

static void ShapeBand(int band, int bands, void *data)
{
    const Shaping *s = data;
    M3dLand *l = s->l;
    for (int z = kLandSize * band / bands; z < kLandSize * (band + 1) / bands; z++) for (int x = 0; x < kLandSize; x++) {
        const int i = z * kLandSize + x;
        const M3dLandKind kind = (M3dLandKind)l->kind[i];
        float up = SheetAt(s->sheet, x, z);
        if (kind == kLandSea) { l->up[i] = up; continue; }             /* the open sea is 0, a lake as high as its shores: LevelLakes */
        up += 1.6f * (1 - 1 / (1 + s->sea[i] * 0.18f)) + 0.7f * M3dLeast(s->sea[i] / 12, 1) * (Noise((float)x, (float)z, 16, 4) - 0.3f);       /* out of the water, and never quite flat */
        float d = s->rock[i];
        /* Under the bridge to the tower one is launched from the rock has been taken away. */
        if (d > 0 && x > 390 && x < 436 && z > 280 && z < 322) { const float dx = (float)x - 412, dz = (float)z - 299; d *= M3dSmoothstep((sqrtf(dx * dx + dz * dz) - 9) / 8); }
        if (d > 0.2f) {
            const float in = M3dSmoothstep(d / 3);
            up += in * (kPeaks * (1 - expf(-d / 15)) * (0.42f + 1.0f * Ridges((float)x, (float)z)) + 0.6f);
        }
        if (s->crater) {
            float dx = (float)x + 0.5f - s->crater_x, dz = (float)z + 0.5f - s->crater_z;
            const float r = sqrtf(dx * dx + dz * dz);
            if (r < 40) {
                /* Its room shows it from the south: high and torn in the west, less so in the east, a saddle behind and low teeth before; its peaks stand on that
                 * (soe_maps3d_peaks.c). The slopes are furrows with sharp ridges between them. */
                const float way = atan2f(dz, dx), ridge = 1 - fabsf(2 * Noise(way * 20.4f + 64, r * 0.22f, 4, 14) - 1), fine = 1 - fabsf(2 * Noise(way * 40.8f + 128, r * 0.45f, 4, 15) - 1);
                const float bent = r + 1.4f * (Noise((float)x, (float)z, 8, 9) - 0.5f) * M3dSmoothstep((r - 8) / 6), out = M3dMost(bent - 8.4f, 0), rim = 28.6f - 1.4f * sinf(way) - 0.8f * cosf(way);
                const float cone = rim - 1.22f * out + 0.0115f * out * out + (4.6f * (ridge - 0.55f) + 1.8f * (fine - 0.5f)) * M3dSmoothstep(out / 7) * (1 - 0.6f * M3dSmoothstep((r - 24) / 12));
                const float hole = 24 + 0.6f * M3dSmoothstep((bent - 6.8f) / 1.6f);           /* as wide as the drawn lava */
                if (d > 0.2f) up = M3dMost(up * M3dSmoothstep((r - 9) / 6), cone);
                if (bent < 8.4f) up = hole;
            }
        }
        l->up[i] = up;
    }
}

static int IsDune(int t) { return t == 0x34 || t == 0x35 || t == 0x3C || t == 0x3D || t == 0x55 || t == 0x56 || t == 0x5C; }

/* Dunes are painted as light and dark: the paint, evened out, is their height. */
static int Dunes(M3dLand *l)
{
    static const uint8_t kLight[8] = { 7, 6, 5, 4, 3, 2, 1, 0 };          /* 88 the lightest sand .. 95 */
    float *rough = malloc(kLandDots * sizeof *rough), *a = malloc(kLandDots * sizeof *a), *b = malloc(kLandDots * sizeof *b);
    if (!rough || !a || !b) { free(rough), free(a), free(b); return 0; }
    for (int i = 0; i < kLandDots; i++) rough[i] = Row(l->dot[i]) == kSandRow ? (float)kLight[l->dot[i] & 7] : 3.5f;
    Mean(rough, a, b, 2), Mean(a, rough, b, 2);
    for (int z = 0; z < kLandSize; z++) for (int x = 0; x < kLandSize; x++) {
        const int i = z * kLandSize + x, t = l->tile[(z >> 3) * kLandTiles + (x >> 3)];
        if (l->kind[i] == kLandGround && IsDune(t)) l->up[i] += (rough[i] - 4) * 0.62f;
    }
    free(rough), free(a), free(b);
    return 1;
}

/* The river is wider where it falls, and has dug itself a pool below. */
static void Widen(M3dLand *l)
{
    for (int j = -14; j < 18; j++) for (int i = -10; i <= 10; i++) {
        const float x = (float)i + 0.5f, z = (float)j + 0.5f, pool = x * x / 56 + (z - 11) * (z - 11) / 22, half = 2.4f + 2.2f * M3dSmoothstep((z + 14) / 11);
        if (pool < 1 || (j < 8 && fabsf(x) < half)) l->kind[M3dLandAt((int)l->fall_x + i, (int)l->fall_z + j)] = kLandLake;
    }
}

/* Behind the falling water the cliff stands upright, and the pool is level from there on. */
static void Dig(M3dLand *l)
{
    const float floor = l->up[M3dLandAt((int)l->fall_x, (int)l->fall_z + 17)] + 0.2f;
    for (int j = -2; j < 17; j++) for (int i = -10; i <= 10; i++) {
        const float x = (float)i + 0.5f, z = (float)j + 0.5f, wide = j < 5 ? 5.2f : 5.2f * sqrtf(M3dMost(0, 1 - (z - 5) * (z - 5) / 144)), in = M3dSmoothstep((z - 0.2f) / 1.8f) * M3dSmoothstep((wide + 1.5f - fabsf(x)) / 2.5f);
        float *up = &l->up[M3dLandAt((int)l->fall_x + i, (int)l->fall_z + j)];
        if (*up > floor) *up += (floor - *up) * in;
    }
}

/* ---- soft outlines ---- */

/* One kind of ground as a mask one can cut anywhere: 128 is its outline. */
typedef struct Softening { const M3dLand *l; int which; uint8_t *to, *spare; } Softening;

static int Belongs(const M3dLand *l, int i, int which)
{
    const int k = l->kind[i];
    switch (which) {
    case kSoftWater: return k == kLandSea || k == kLandLake;
    case kSoftWood: return k == kLandWood;
    case kSoftRock: return k == kLandRock || k == kLandLava;
    case kSoftSand: return k == kLandGround && IsDune(l->tile[(i / kLandSize >> 3) * kLandTiles + (i % kLandSize >> 3)]);
    case kSoftCliff: return k == kLandCliff;
    case kSoftPaved: return k == kLandStone;
    case kSoftDry: return k == kLandDry;
    default: return k == kLandTar;
    }
}

static void AcrossBand(int band, int bands, void *data)
{
    const Softening *s = data;
    for (int z = kLandSize * band / bands; z < kLandSize * (band + 1) / bands; z++) {
        uint8_t is[kLandSize + 4];
        for (int x = -2; x < kLandSize + 2; x++) is[x + 2] = (uint8_t)Belongs(s->l, M3dLandAt(x, z), s->which);
        for (int x = 0; x < kLandSize; x++) s->spare[z * kLandSize + x] = (uint8_t)(is[x] + is[x + 4] + 4 * (is[x + 1] + is[x + 3]) + 6 * is[x + 2]);
    }
}
static void DownBand(int band, int bands, void *data)
{
    const Softening *s = data;
    for (int z = kLandSize * band / bands; z < kLandSize * (band + 1) / bands; z++) {
        const uint8_t *r[5];
        for (int j = 0; j < 5; j++) r[j] = s->spare + ((z + j - 2) & kLandMask) * kLandSize;
        for (int x = 0; x < kLandSize; x++) { const int v = r[0][x] + r[4][x] + 4 * (r[1][x] + r[3][x]) + 6 * r[2][x]; s->to[z * kLandSize + x] = (uint8_t)(v >= 255 ? 255 : v); }
    }
}
static void Soft(const M3dLand *l, uint8_t *spare)
{
    for (int k = 0; k < kSofts; k++) {
        Softening s = { l, k, l->soft[k], spare };
        M3dParallel(AcrossBand, &s), M3dParallel(DownBand, &s);
    }
}

/* ---- which way the water runs ---- */

/* How far it is to the open sea along the water, in dots; what lies apart stays at 0 and stands still. */
static int Runs(M3dLand *l, float *spare, float *other)
{
    int *queue = malloc(kLandDots * sizeof *queue), n = 0;
    if (!queue) return 0;
    for (int i = 0; i < kLandDots; i++) l->run[i] = l->kind[i] == kLandLake ? -1 : 0;
    for (int i = 0; i < kLandDots; i++) if (l->kind[i] == kLandSea) queue[n++] = i;
    for (int at = 0; at < n; at++) {
        const int i = queue[at], x = i % kLandSize, z = i / kLandSize;
        /* Over a bridge, a fall or a gap in the drawing the river goes on. */
        for (int j = -2; j <= 2; j++) for (int k = -2; k <= 2; k++) {
            const int next = M3dLandAt(x + k, z + j);
            if (l->run[next] < 0) l->run[next] = l->run[i] + sqrtf((float)(j * j + k * k)), queue[n++] = next;
        }
    }
    free(queue);
    /* Evened out among the water alone, so that the current has no steps. */
    for (int i = 0; i < kLandDots; i++) if (l->run[i] < 0) l->run[i] = 0;
    for (int round = 0; round < 3; round++) {
        for (int i = 0; i < kLandDots; i++) spare[i] = l->run[i];
        for (int z = 0; z < kLandSize; z++) for (int x = 0; x < kLandSize; x++) {
            const int i = z * kLandSize + x;
            if (l->kind[i] != kLandLake) continue;
            float sum = 0, all = 0;
            for (int j = -1; j <= 1; j++) for (int k = -1; k <= 1; k++) { const int m = M3dLandAt(x + k, z + j); if (l->kind[m] == kLandLake) sum += spare[m], all++; }
            l->run[i] = sum / all;
        }
    }
    (void)other;
    return 1;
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
    uint8_t *bytes = malloc(kLandDots * (2 + kSofts));
    float *floats = malloc((kLandDots * 3 + kSolidDots + kLandDots / 4 + kLandDots / 16 + kLandDots / 64) * sizeof *floats);
    if (!bytes || !floats) { free(bytes); free(floats); return 0; }
    l->dot = bytes, l->kind = bytes + kLandDots;
    for (int i = 0; i < kSofts; i++) l->soft[i] = bytes + (2 + i) * kLandDots;
    l->up = floats, l->run = floats + kLandDots, l->solid = l->run + kLandDots, l->corner[0] = l->solid + kSolidDots;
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
        l->kind[z * kLandSize + x] = (uint8_t)KindOf(t, dot);
        if (l->kind[z * kLandSize + x] == kLandGround && IsDry(l, x, z)) l->kind[z * kLandSize + x] = kLandDry;
    }
    l->fall = 0;
    for (int i = 0; i < kLandTiles * kLandTiles; i++) if (l->tile[i] == 0x06 && i >= kLandTiles && l->tile[i - kLandTiles] == 0x5B) l->fall = 1, l->fall_x = (float)(i % kLandTiles * 8) + 4, l->fall_z = (float)(i / kLandTiles * 8);
    float *rock = malloc(kLandDots * sizeof *rock), *level = malloc(kLandDots * sizeof *level), *sea = malloc(kLandDots * sizeof *sea), *sheet = malloc(kGrid * kGrid * sizeof *sheet);
    int ok = rock && level && sea && sheet && Levels(l, sheet);
    if (ok) {
        for (int i = 0; i < kLandDots; i++) {
            rock[i] = l->kind[i] == kLandRock || l->kind[i] == kLandLava ? kFar : 0;
            sea[i] = l->kind[i] == kLandSea ? 0 : kFar;
        }
        Distances(rock), Distances(sea);
        float *spare = malloc(kLandDots * sizeof *spare), *even = malloc(kLandDots * sizeof *even);
        uint8_t *bytes = malloc(kLandDots);
        ok = spare && even && bytes;
        if (ok) {
            Mean(rock, even, spare, 2), memcpy(rock, even, kLandDots * sizeof *rock);
            Mean(sea, even, spare, 1), memcpy(sea, even, kLandDots * sizeof *sea);
            Shaping s = { .l = l, .sheet = sheet, .rock = rock, .sea = sea };
            for (int i = 0; i < kLandTiles * kLandTiles; i++) if (l->tile[i] == 0x58) s.crater = 1, s.crater_x = (float)(i % kLandTiles * 8) + 7.6f, s.crater_z = (float)(i / kLandTiles * 8) + 7.6f;
            l->crater = s.crater, l->crater_x = s.crater_x, l->crater_z = s.crater_z;
            M3dParallel(ShapeBand, &s);
            LevelLakes(l, l->up);
            if (l->fall) Widen(l);
            Soft(l, bytes);
            /* Evened out; ridges keep half of their edge. Then the beds of rivers, with water and without, and of the bog are let in along their soft outlines. */
            Mean(l->up, even, spare, 1), Mean(even, level, spare, 1);
            for (int i = 0; i < kLandDots; i++) {
                if (l->kind[i] == kLandSea) { l->up[i] = 0; continue; }
                l->up[i] = l->soft[kSoftRock][i] > 128 ? l->up[i] * 0.7f + even[i] * 0.3f : level[i];
                l->up[i] -= 1.1f * M3dSmoothstep((float)(l->soft[kSoftWater][i] - 40) / 170) * (l->kind[i] == kLandLake || l->soft[kSoftWater][i] < 128 ? 1.0f : 0) + 1.3f * M3dSmoothstep((float)(l->soft[kSoftTar][i] - 40) / 170) + kDryBed * M3dSmoothstep((float)(l->soft[kSoftDry][i] - 30) / 190);
            }
            if (l->fall) Dig(l);
            ok = Dunes(l) && Runs(l, spare, even);
        }
        free(spare), free(even), free(bytes);
        l->fires = l->lamps = 0;
        if (l->crater) l->fire[l->fires++] = (M3dFire){ l->crater_x, 24, l->crater_z, 5, kFireLava };
        for (int z = 0; z < kSolidSize; z++) for (int x = 0; x < kSolidSize; x++) l->solid[z * kSolidSize + x] = M3dLandUp(l->up, ((float)x + 0.5f) * 0.5f, ((float)z + 0.5f) * 0.5f);
        l->cards = 0;
        M3dLandMarks(l);
        M3dGrovePlant(l);
        l->top = 0;
        for (int i = 0; i < kSolidDots; i++) l->top = M3dMost(l->top, l->solid[i]);
        Corners(l);
        l->built = name;
    }
    free(rock), free(level), free(sea), free(sheet);
    return ok;
}
