/*
 * 3D maps, the flights: the swamp of Bugmuck, the lake the river of the jungle comes from (docs/renderer/flight.md, *Water*), after its room 0x65: still water, green
 * and nearly black, with bright duckweed on it, thorns along its shores, lilies, reeds, and dead trees with nests of wood that bridges lead to.
 */
#include "soe_maps3d_mason.h"

#include <math.h>
#include <stddef.h>

#include "soe_maps3d_model.h"
#include "soe_maps3d_read.h"

/* Its water, and how far it goes down the river before that is a clear one. */
float M3dSwampy(float x, float z)
{
    const float dx = M3dNearby(x - 641), dz = M3dNearby(z - 362);
    if (fabsf(dx) > 70 || dz < -80 || dz > 100) return 0;
    const float lake = 1 - M3dSmoothstep((sqrtf(dx * dx / (50 * 50) + dz * dz / (56 * 56)) - 0.94f) * 6), ox = dx - 23, oz = dz - 54, out = 1 - M3dSmoothstep((sqrtf(ox * ox + oz * oz) - 6) / 30);
    return M3dMost(lake, out);
}

void M3dSwampWet(const M3dShot *s, const M3dLook *k, float much, float foot, M3dWet *w)
{
    (void)k, (void)foot;
    const M3dSheet *weed = &kM3dSheet[kCutWeed];
    const M3dColour deep = M3dScaled(M3dTinted((M3dColour){ weed->mean[0], weed->mean[1], weed->mean[2] }, s->tint[weed->row]), 0.36f);
    w->bed = M3dMixed(w->bed, deep, much), w->still = much, w->green = much, w->shore += 34 * much;
    if (much > 0.5f) w->run_x = w->run_z = 0;
}

M3dColour M3dSwampOver(const M3dShot *s, const M3dLook *k, M3dColour water, float much, float foot, float shore, float sun)
{
    /* Carpets of it, dense in the bays, torn at the edges; single leaves around them. */
    const float slow = M3dByteAt(M3dGrainAt(kGrainPlaster, k->x + 0.12f * s->time, k->z, 96, foot), 0) * (1.0f / 255), fine = M3dByteAt(M3dGrainAt(kGrainEarth, k->x + 0.12f * s->time, k->z, 20, foot), 3) * (1.0f / 255);
    const float carpet = M3dClamp(((slow - 0.5f) * 5.0f + (fine - 0.5f) * 1.5f + 0.05f - M3dLeast(shore, 9) * 0.09f) * M3dClamp(2.4f - foot, 1, 2.4f), 0, 1) * much;
    if (carpet <= 0) return water;
    const M3dColour green = M3dPainted(s, kCutWeed, k->x * 6, k->z * 6, foot * 6);
    return M3dMixed(water, M3dLit(s, M3dScaled(green, 0.95f), (const float[3]){ 0, 1, 0 }, 0.9f, sun), carpet * 0.93f);
}

/* ---- what stands in it ---- */

static float Dice(int x, int z, int salt)
{
    uint32_t h = (uint32_t)x * 0x8DA6B343u ^ (uint32_t)z * 0xD8163841u ^ (uint32_t)salt * 0xCB1AB31Fu;
    h = (h ^ h >> 13) * 0x5BD1E995u;
    return (float)((h ^ h >> 15) & 0xFFFF) / 65535.0f;
}

/* How far it is from here to the shore, up to four dots; 0 on land. */
static int Off(const M3dLand *l, float x, float z)
{
    for (int r = 0; r < 5; r++) for (int i = 0; i < 8; i++) { const float a = (float)i * 0.7854f; if (l->soft[kSoftWater][M3dLandAt(M3dFloor(x + cosf(a) * (float)r), M3dFloor(z + sinf(a) * (float)r))] < 150) return r; }
    return 5;
}

/* From one nest to the next: planks on two ropes, sagging. */
static void Span(M3dLand *l, const float a[3], const float b[3])
{
    static const M3dStuff kPlanks = kMadeOf(kCutRungs, 128, 14), kRope = kPainted(kSands + 1, 104);
    enum { kParts = 10 };
    M3dMason m;
    if (!M3dMasonBegin(&m, l, (a[0] + b[0]) * 0.5f, (a[2] + b[2]) * 0.5f, 0, kAlways)) return;
    const float dx = b[0] - a[0], dz = b[2] - a[2], one = 1 / sqrtf(dx * dx + dz * dz), sx = -dz * one * 0.62f, sz = dx * one * 0.62f, sag = 0.06f / one;
    float was[4][3];
    for (int i = 0; i <= kParts; i++) {
        const float t = (float)i / kParts, x = a[0] + dx * t - m.x, z = a[2] + dz * t - m.z, up = a[1] + (b[1] - a[1]) * t - sag * 4 * t * (1 - t) - m.up;
        const float is[4][3] = { { x + sx, up, z + sz }, { x - sx, up, z - sz }, { x + sx * 1.15f, up + 0.95f, z + sz * 1.15f }, { x - sx * 1.15f, up + 0.95f, z - sz * 1.15f } };
        if (i) {
            M3dFourSided(&m, was[0], is[0], is[1], was[1], &kPlanks), M3dFourSided(&m, is[0], was[0], was[1], is[1], &kPlanks);
            for (int side = 2; side < 4; side++) M3dBeam(&m, was[side], is[side], 0.05f, 0.05f, &kRope);
        }
        if (i % 2 == 0) for (int side = 0; side < 2; side++) M3dBeam(&m, is[side], is[side + 2], 0.045f, 0.045f, &kRope);
        for (int k = 0; k < 4; k++) for (int c = 0; c < 3; c++) was[k][c] = is[k][c];
    }
    M3dMasonEnd(&m);
}

void M3dSwampStand(M3dLand *l)
{
    /* Dead trees as thick as houses; the order is that of the bridges. */
    static const float kTree[][3] = { { 643, 363, 8.6f }, { 659, 366, 8.0f }, { 654, 386, 9.2f }, { 660, 402, 7.8f } };
    enum { kTrees = (int)(sizeof kTree / sizeof *kTree) };
    float nest[kTrees][3];
    for (int i = 0; i < kTrees; i++) {
        const float x = kTree[i][0], z = kTree[i][1], wide = kTree[i][2], up = M3dLandUp(l->up, x, z);
        nest[i][0] = x, nest[i][1] = up + 0.62f * wide, nest[i][2] = z;
        if (M3dCardAt(l, kCutDeadTree, x, up, z, wide)) l->card[l->cards - 1].turn = (uint8_t)(i * 71);
    }
    for (int i = 0; i + 1 < kTrees; i++) {
        const float dx = nest[i + 1][0] - nest[i][0], dz = nest[i + 1][2] - nest[i][2], one = 1 / sqrtf(dx * dx + dz * dz), r0 = kTree[i][2] * 0.36f * one, r1 = kTree[i + 1][2] * 0.36f * one;
        const float a[3] = { nest[i][0] + dx * r0, nest[i][1], nest[i][2] + dz * r0 }, b[3] = { nest[i + 1][0] - dx * r1, nest[i + 1][1], nest[i + 1][2] - dz * r1 };
        Span(l, a, b);
    }
    /* Leaves and flowers of lilies on the water, reeds near the shore. */
    for (int cz = 302 / 3; cz < 424 / 3; cz++) for (int cx = 590 / 3; cx < 692 / 3; cx++) {
        const float x = ((float)cx + 0.15f + 0.7f * Dice(cx, cz, 1)) * 3, z = ((float)cz + 0.15f + 0.7f * Dice(cx, cz, 2)) * 3, dice = Dice(cx, cz, 3);
        if (l->kind[M3dLandAt(M3dFloor(x), M3dFloor(z))] != kLandLake || M3dSwampy(x, z) < 0.6f) continue;
        const int off = Off(l, x, z);
        const float up = M3dLandUp(l->up, x, z);
        const M3dCut cut = off < 2 && dice < 0.55f ? kCutReed : dice < 0.34f ? kCutPad : dice < 0.42f && off > 1 ? kCutLotus : kCuts;
        if (cut == kCuts || !M3dCardAt(l, cut, x, up + (cut == kCutReed ? -0.2f : 0.05f), z, cut == kCutReed ? 1.9f + 1.0f * Dice(cx, cz, 4) : cut == kCutPad ? 1.0f + 1.2f * Dice(cx, cz, 4) : 2.0f + 0.8f * Dice(cx, cz, 4))) continue;
        M3dCard *c = &l->card[l->cards - 1];
        c->turn = (uint8_t)(Dice(cx, cz, 5) * 255), c->wind = cut == kCutReed ? 110 : 0;
        /* A leaf seldom swims alone. */
        if (cut == kCutPad && dice < 0.2f) M3dCardAt(l, kCutPad, x + 1.3f, up + 0.05f, z + 0.9f * (dice - 0.1f) * 10, 0.9f);
    }
}
