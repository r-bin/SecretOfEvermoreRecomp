/*
 * 3D maps, the flights: trees, bushes and boulders (docs/renderer/flight.md, *Trees*). The map paints a wood as a green area; here a tree stands on
 * every fourth dot of it, a palm by the water, a bush where a meadow has a green dot, a boulder where one is drawn. Each is a small model, moved,
 * turned and stretched a little differently. Which place gets which is dice, but always the same dice, so they stand still.
 */
#include "soe_maps3d_flight.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_model.h"

enum { kCell = 4, kPlot = 16, kLevels = 3 };

static uint32_t Mixed(int x, int y, int salt)
{
    uint32_t h = (uint32_t)x * 0x8DA6B343u ^ (uint32_t)y * 0xD8163841u ^ (uint32_t)salt * 0xCB1AB31Fu;
    h = (h ^ h >> 13) * 0x5BD1E995u;
    return h ^ h >> 15;
}
static float Dice(int x, int y, int salt) { return (float)(Mixed(x, y, salt) & 0xFFFF) / 65535.0f; }

/* ---- the models ---- */

static int Dot(M3dTreeModel *m, float x, float up, float z) { m->dot[m->dots] = (M3dMarkDot){ x, up, z }; return m->dots++; }

/* Whichever way round it is given, it looks away from (x, up, z). */
static void Tri(M3dTreeModel *m, int a, int b, int c, int part, float x, float up, float z)
{
    const M3dMarkDot p = m->dot[a], q = m->dot[b], r = m->dot[c];
    const float ux = r.x - p.x, uy = r.up - p.up, uz = r.z - p.z, vx = q.x - p.x, vy = q.up - p.up, vz = q.z - p.z;
    const float n[3] = { uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx };
    const int away = n[0] * (p.x + q.x + r.x - 3 * x) + n[1] * (p.up + q.up + r.up - 3 * up) + n[2] * (p.z + q.z + r.z - 3 * z) > 0;
    m->triangle[m->triangles].dot[0] = (uint8_t)a, m->triangle[m->triangles].dot[1] = (uint8_t)(away ? b : c), m->triangle[m->triangles].dot[2] = (uint8_t)(away ? c : b);
    m->triangle[m->triangles++].part = (uint8_t)part;
}

/* A lump of leaves or stone: rings between two poles, uneven. */
static void LumpAt(M3dTreeModel *m, int part, float x, float up, float z, float wide, float tall, int sides, int rings, float uneven, int salt)
{
    int ring[4][10];
    const int top = Dot(m, x, up + tall * (1 - uneven * 0.4f * Dice(salt, 1, 9)), z), bottom = Dot(m, x, up - tall * 0.8f, z);
    for (int r = 0; r < rings; r++) for (int i = 0; i < sides; i++) {
        const float a = ((float)i + 0.5f * (float)(r & 1)) * 6.2831853f / (float)sides, down = ((float)r + 1) * 3.1415927f / (float)(rings + 1), k = 1 - uneven * Dice(salt + i, r, 10);
        ring[r][i] = Dot(m, x + cosf(a) * sinf(down) * wide * k, up + cosf(down) * tall * (1 - uneven * 0.5f * Dice(salt + i, r, 11)), z + sinf(a) * sinf(down) * wide * k);
    }
    for (int i = 0; i < sides; i++) {
        const int j = (i + 1) % sides;
        Tri(m, top, ring[0][i], ring[0][j], part, x, up, z), Tri(m, bottom, ring[rings - 1][i], ring[rings - 1][j], part, x, up, z);
        for (int r = 0; r + 1 < rings; r++) {
            const int *a = ring[r], *b = ring[r + 1];
            if (r & 1) Tri(m, a[i], a[j], b[j], part, x, up, z), Tri(m, a[i], b[i], b[j], part, x, up, z);
            else Tri(m, a[i], a[j], b[i], part, x, up, z), Tri(m, a[j], b[i], b[j], part, x, up, z);
        }
    }
}

/* What a crown is made of: a big one in the middle and others round it, no two as high. */
const M3dLump kM3dLump[kTrees][kLumps] = {
    [kTreeBroad] = { { 0.02f, 0.70f, 0, 0.62f, 0.30f }, { 0.50f, 0.56f, 0.16f, 0.46f, 0.23f }, { -0.44f, 0.60f, 0.26f, 0.47f, 0.24f }, { 0.02f, 0.52f, -0.52f, 0.46f, 0.22f }, { 0.12f, 0.48f, 0.55f, 0.42f, 0.20f }, { -0.42f, 0.45f, -0.30f, 0.44f, 0.20f }, { 0.42f, 0.78f, -0.26f, 0.36f, 0.19f } },
    [kTreeBush] = { { 0, 0.4f, 0, 0.8f, 0.6f }, { 0.5f, 0.3f, 0.3f, 0.55f, 0.45f }, { -0.5f, 0.26f, 0.2f, 0.5f, 0.4f } },
    [kTreeRock] = { { 0, 0.36f, 0, 1, 0.64f }, { 0.72f, 0.12f, 0.42f, 0.42f, 0.30f } },
};
static void Lumps(M3dTreeModel *m, M3dTreeKind kind, int count, int sides, int rings, float uneven)
{
    for (int i = 0; i < count; i++) { const M3dLump *l = &kM3dLump[kind][i]; LumpAt(m, i, l->x, l->up, l->z, l->wide * (rings < 2 ? 1.08f : 1), l->tall * (rings < 2 ? 1.08f : 1), sides, rings, uneven, 1 + i * 11); }
}

static void Trunk(M3dTreeModel *m, float wide, float up, float lean_x, float lean_z, int sides)
{
    int low[6], high[6];
    for (int i = 0; i < sides; i++) {
        const float a = (float)i * 6.2831853f / (float)sides;
        low[i] = Dot(m, cosf(a) * wide * 1.3f, -0.05f, sinf(a) * wide * 1.3f), high[i] = Dot(m, lean_x + cosf(a) * wide * 0.7f, up, lean_z + sinf(a) * wide * 0.7f);
    }
    for (int i = 0; i < sides; i++) { const int j = (i + 1) % sides; Tri(m, low[i], low[j], high[i], kTrunk, lean_x * 0.5f, up * 0.5f, lean_z * 0.5f), Tri(m, low[j], high[j], high[i], kTrunk, lean_x * 0.5f, up * 0.5f, lean_z * 0.5f); }
}

/* A skirt of branches, its hem in and out. */
static void Skirt(M3dTreeModel *m, float low, float high, float wide, int sides, int salt)
{
    int hem[14];
    const int tip = Dot(m, 0, high, 0), under = Dot(m, 0, low + 0.06f, 0);
    for (int i = 0; i < sides; i++) {
        const float a = ((float)i + 0.4f * Dice(i, salt, 12)) * 6.2831853f / (float)sides, r = wide * (i & 1 ? 0.72f : 1) * (0.88f + 0.24f * Dice(i, salt, 13));
        hem[i] = Dot(m, cosf(a) * r, low + (i & 1 ? 0.035f : -0.02f), sinf(a) * r);
    }
    for (int i = 0; i < sides; i++) { const int j = (i + 1) % sides; Tri(m, tip, hem[i], hem[j], 0, 0, low + 0.02f, 0), Tri(m, under, hem[i], hem[j], 0, 0, high, 0); }
}

static void Frond(M3dTreeModel *m, float x, float up, float z, float a, float reach, float droop, int bent)
{
    const float c = cosf(a), s = sinf(a), w = 0.15f * reach;
    const int root = Dot(m, x, up, z), l = Dot(m, x + c * reach * 0.5f - s * w, up + 0.05f, z + s * reach * 0.5f + c * w), r = Dot(m, x + c * reach * 0.5f + s * w, up + 0.05f, z + s * reach * 0.5f - c * w);
    const int tip = Dot(m, x + c * reach, up - droop, z + s * reach);
    for (int side = -1; side <= 1; side += 2) {
        const float from = up - (float)side * 9;
        Tri(m, root, l, r, 0, x, from, z);
        if (bent) Tri(m, l, r, tip, 0, x, from, z);
    }
}

static M3dTreeModel s_model[kTrees][kLevels];

static void Models(void)
{
    if (s_model[0][0].dots) return;
    M3dTreeModel *m = s_model[kTreeBroad];
    Trunk(&m[0], 0.10f, 0.45f, 0, 0, 5);
    Lumps(&m[0], kTreeBroad, 7, 8, 2, 0.16f), Lumps(&m[1], kTreeBroad, 6, 6, 1, 0.14f), Lumps(&m[2], kTreeBroad, 4, 5, 1, 0.1f);

    m = s_model[kTreePine];
    Trunk(&m[0], 0.08f, 0.3f, 0, 0, 5);
    Skirt(&m[0], 0.16f, 0.58f, 0.86f, 12, 1), Skirt(&m[0], 0.36f, 0.78f, 0.68f, 10, 2), Skirt(&m[0], 0.58f, 1.0f, 0.46f, 10, 3);
    Skirt(&m[1], 0.14f, 0.66f, 0.84f, 8, 1), Skirt(&m[1], 0.46f, 1.0f, 0.58f, 8, 2);
    Skirt(&m[2], 0.12f, 1.0f, 0.78f, 6, 1);

    m = s_model[kTreePalm];
    Trunk(&m[0], 0.07f, 0.86f, 0.16f, 0.05f, 5), Trunk(&m[1], 0.07f, 0.86f, 0.16f, 0.05f, 3);
    for (int i = 0; i < 9; i++) Frond(&m[0], 0.16f, 0.86f, 0.05f, (float)i * 0.698f + 0.3f * Dice(i, 1, 14), 0.8f + 0.3f * Dice(i, 2, 14), 0.10f + 0.18f * Dice(i, 3, 14), 1);
    for (int i = 0; i < 6; i++) Frond(&m[1], 0.16f, 0.86f, 0.05f, (float)i * 1.047f, 0.95f, 0.16f, 1);
    Skirt(&m[2], 0.72f, 0.95f, 0.85f, 6, 4);

    m = s_model[kTreeBush];
    Lumps(&m[0], kTreeBush, 3, 7, 2, 0.25f), Lumps(&m[1], kTreeBush, 2, 6, 1, 0.2f), Lumps(&m[2], kTreeBush, 1, 5, 1, 0.2f);

    m = s_model[kTreeRock];
    Lumps(&m[0], kTreeRock, 2, 8, 3, 0.36f), Lumps(&m[1], kTreeRock, 2, 6, 2, 0.34f), Lumps(&m[2], kTreeRock, 1, 6, 1, 0.3f);
}

const M3dTreeModel *M3dGroveModel(M3dTreeKind kind, int level) { return &s_model[kind][level]; }

/* ---- where they stand ---- */

static int Plant(M3dLand *l, M3dTreeKind kind, float x, float z, float size, float tall, uint32_t dice)
{
    const int rock = kind == kTreeRock;
    const float up = M3dLandUp(l->up, x, z);
    if (l->trees == l->tree_room) {
        const int more = l->tree_room ? l->tree_room * 2 : 16384;
        M3dTree *t = realloc(l->tree, (size_t)more * sizeof *t);
        if (!t) return 0;
        l->tree = t, l->tree_room = more;
    }
    l->tree[l->trees++] = (M3dTree){ x, up - (rock ? size * 0.12f : 0.1f), z, size, tall, (float)(dice >> 24) * 0.0245437f, cosf((float)(dice >> 24) * 0.0245437f), sinf((float)(dice >> 24) * 0.0245437f), (uint8_t)kind, (uint8_t)(dice >> 16) };
    /* For its shadow. */
    const float wide = size * (kind == kTreePalm ? 0.75f : 0.95f), mid = up + tall * (kind == kTreePalm ? 0.8f : 0.45f), cap = kind == kTreePalm ? tall * 0.08f : tall * 0.5f;
    for (int j = M3dFloor((z - wide) * 2); j <= M3dCeil((z + wide) * 2); j++) for (int i = M3dFloor((x - wide) * 2); i <= M3dCeil((x + wide) * 2); i++) {
        const float dx = ((float)i + 0.5f) * 0.5f - x, dz = ((float)j + 0.5f) * 0.5f - z, r = (dx * dx + dz * dz) / (wide * wide);
        if (r >= 1) continue;
        float *s = &l->solid[(size_t)(j & (kSolidSize - 1)) * kSolidSize + (size_t)(i & (kSolidSize - 1))];
        *s = M3dMost(*s, kind == kTreePine ? up + tall * (1 - sqrtf(r)) : mid + cap * sqrtf(1 - r));
    }
    return 1;
}

/* Which trees grow where: firs in the west, a jungle in the middle, a warm country in the south and east. */
static M3dTreeKind Grows(float x, float z, float dice)
{
    if (x < 470 && z < 500) return dice < 0.82f ? kTreePine : kTreeBroad;
    if (z < 480) return dice < 0.88f ? kTreeBroad : kTreePalm;
    return dice < 0.70f ? kTreeBroad : dice < 0.86f ? kTreePalm : kTreePine;
}

static int Free(const M3dLand *l, float x, float z)
{
    for (int i = 0; i < l->fires; i++) { const float dx = x - l->fire[i].x, dz = z - l->fire[i].z; if (dx * dx + dz * dz < 30) return 0; }
    const float stands = l->solid[(size_t)(M3dFloor(z * 2) & (kSolidSize - 1)) * kSolidSize + (size_t)(M3dFloor(x * 2) & (kSolidSize - 1))];
    return stands < M3dLandUp(l->up, x, z) + 0.8f;
}

void M3dGrovePlant(M3dLand *l)
{
    Models();
    l->trees = 0;
    /* What stands there before the first tree does. */
    static uint8_t taken[kLandSize / kCell][kLandSize / kCell];
    for (int cz = 0; cz < kLandSize / kCell; cz++) for (int cx = 0; cx < kLandSize / kCell; cx++)
        taken[cz][cx] = (uint8_t)!Free(l, ((float)cx + 0.2f + 0.6f * Dice(cx, cz, 7)) * kCell, ((float)cz + 0.2f + 0.6f * Dice(cx, cz, 8)) * kCell);
    for (int plot = 0; plot < kPlots * kPlots; plot++) {
        l->plot[plot] = l->trees;
        for (int n = 0; n < (kPlot / kCell) * (kPlot / kCell); n++) {
            const int cx = plot % kPlots * (kPlot / kCell) + n % (kPlot / kCell), cz = plot / kPlots * (kPlot / kCell) + n / (kPlot / kCell);
            /* The same places the roof of the wood has its crowns at (soe_maps3d_land.c). */
            const float x = ((float)cx + 0.2f + 0.6f * Dice(cx, cz, 7)) * kCell, z = ((float)cz + 0.2f + 0.6f * Dice(cx, cz, 8)) * kCell, dice = Dice(cx, cz, 15), other = Dice(cx, cz, 16);
            const int i = M3dLandAt(M3dFloor(x), M3dFloor(z)), tile = l->tile[(cz * kCell >> 3) * kLandTiles + (cx * kCell >> 3)];
            const uint32_t own = Mixed(cx, cz, 17);
            if (tile == 0x0F && !(cx & 1) && !(cz & 1)) { Plant(l, kTreeRock, (float)(cx * kCell) + 3.6f, (float)(cz * kCell) + 3.6f, 1.9f + 1.1f * dice, 1.8f + 1.3f * other, own); continue; }
            if (taken[cz][cx] || l->soft[kSoftWater][i] > 60 || l->soft[kSoftTar][i] > 30 || l->soft[kSoftRock][i] > 150) continue;
            if (l->soft[kSoftWood][i] > 118) {
                const M3dTreeKind kind = Grows(x, z, dice);
                const float grown = 0.82f + 0.36f * other;
                Plant(l, kind, x, z, (kind == kTreePine ? 1.75f : kind == kTreePalm ? 2.4f : 2.5f) * grown, (kind == kTreePine ? 5.6f : kind == kTreePalm ? 5.8f : 4.7f) * (0.8f + 0.4f * Dice(cx, cz, 18)), own);
            } else if (l->kind[i] == kLandGround && l->soft[kSoftSand][i] < 90 && l->soft[kSoftPaved][i] < 60) {
                int green = 0;
                for (int k = 0; k < 9; k++) green += l->dot[M3dLandAt(M3dFloor(x) + k % 3 - 1, M3dFloor(z) + k / 3 - 1)] >> 3 == 6;
                if (green >= 2 && dice < 0.5f) Plant(l, kTreeBush, x, z, 0.55f + 0.5f * other, 0.7f + 0.6f * other, own);
                else if (x > 470 && l->soft[kSoftCliff][i] < 20 && dice > 0.9f) {
                    int wet = 0;
                    for (int k = 0; k < 8; k++) wet |= l->soft[kSoftWater][M3dLandAt(M3dFloor(x + 7 * cosf((float)k * 0.785f)), M3dFloor(z + 7 * sinf((float)k * 0.785f)))] > 200;
                    if (wet) Plant(l, kTreePalm, x, z, 2.0f + 0.7f * other, 4.6f + 1.8f * other, own);
                }
            }
        }
    }
    l->plot[kPlots * kPlots] = l->trees;
}
