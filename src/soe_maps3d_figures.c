/*
 * 3D maps, the flights: what stands and does not grow (soe_maps3d_bodies.h): stones, columns, statues, and what the swamp has. A column goes round
 * with the picture of its front, a block shows it on four sides, and a figure, of which no room shows more than its front, swells out of its outline.
 */
#include "soe_maps3d_bodies.h"

#include <math.h>

#include "soe_maps3d_model.h"

#define kPi 3.14159265f

/* ---- stones ---- */

/* Hoops that are nobody's circle: every corner of a stone goes its own way. */
static void Boulder(M3dCut name, int f, M3dRect r, float wide, float deep, float up, float top, int salt)
{
    M3dBodyBegin(name, f);
    enum { kHoops = 4 };
    const float in[kHoops] = { 1.0f, 0.93f, 0.78f, top }, at[kHoops] = { -0.08f, up * 0.38f, up * 0.76f, up };
    M3dHoop h[kHoops];
    for (int i = 0; i < kHoops; i++) {
        const float t = (float)i / (kHoops - 1), off = 0.07f * wide * (M3dDie(salt + i * 3) - 0.5f) * 2;
        h[i] = (M3dHoop){ off, at[i], -off, wide * in[i] * (0.92f + 0.16f * M3dDie(salt + i)), deep * in[i] * (0.92f + 0.16f * M3dDie(salt + i + 50)), r.y1 - 1 - (r.y1 - r.y0) * t * 0.9f, r.x0, r.x1, 0.82f + 0.2f * t };
    }
    const int corners = f == kFine ? 8 : 5;
    M3dHoops(name, h, kHoops, corners, kBuilt);
    M3dHoopLid(name, &h[kHoops - 1], corners, (M3dRect){ r.x0 + (r.x1 - r.x0) * 0.25f, r.y0 + 2, r.x0 + (r.x1 - r.x0) * 0.75f, r.y0 + (r.y1 - r.y0) * 0.35f }, 1.1f, kBuilt);
}

/* The pillars of stone in the bare land: a stack of rings, hollow above. */
static void Cone(int f)
{
    M3dBodyBegin(kCutCone, f);
    const M3dRect r = M3dPieceOf(kCutCone, 0, 0, 48, 80);
    enum { kRings = 6 };
    M3dHoop h[kRings * 2];
    int n = 0;
    for (int i = 0; i < kRings; i++) {
        const float low = (float)i * 0.23f - 0.05f, wide = 0.47f - 0.012f * (float)i, y = r.y1 - 2 - (float)i * 10;
        h[n++] = (M3dHoop){ 0, low, 0, wide * 0.86f, wide * 0.86f, y, r.x0, r.x1, 0.75f }, h[n++] = (M3dHoop){ 0, low + 0.13f, 0, wide, wide, y - 6, r.x0, r.x1, 1 };
    }
    M3dHoops(kCutCone, h, n, f == kFine ? 10 : 6, kBuilt);
    M3dHoopLid(kCutCone, &h[n - 1], f == kFine ? 10 : 6, M3dPieceOf(kCutCone, 1, 0, 47, 22), 1, kBuilt);
}

/* ---- columns ---- */

/* `top`: the row its capital begins at; lid: what lies on it. All in dots of the room, 32 of them to one width. */
static void Column(M3dCut name, int f, float left, float top, float shaft, float base, float end, M3dRect lid)
{
    const float per = 1.0f / 32, tall = (end - top) * per, mid = left + 16;
    M3dBodyBegin(name, f);
    kM3dBody[name].stays = 1;
#define Up(y) ((end - (y)) * per)
    M3dSlab(name, -0.47f, -0.47f, 0.47f, 0.47f, -0.05f, Up(base + 7), (M3dRect){ left + 1, base + 7, left + 31, end }, (M3dRect){ left + 2, base + 2, left + 30, base + 7 }, 1);
    const M3dHoop h[] = {
        { 0, Up(base + 7), 0, 0.44f, 0.44f, base + 6, mid - 14, mid + 14, 0.9f }, { 0, Up(base + 3), 0, 0.40f, 0.40f, base + 2, mid - 11, mid + 11, 1 }, { 0, Up(base), 0, 0.27f, 0.27f, base - 1, mid - 8, mid + 8, 1 },
        { 0, Up(shaft), 0, 0.235f, 0.235f, shaft + 2, mid - 8, mid + 8, 1 }, { 0, Up(shaft - 6), 0, 0.36f, 0.36f, shaft - 6, mid - 12, mid + 12, 0.95f }, { 0, Up(top + 5), 0, 0.45f, 0.45f, top + 5, mid - 15, mid + 15, 1 },
    };
    M3dHoops(name, h, 6, f == kFine ? 12 : 7, kBuilt);
    M3dSlab(name, -0.48f, -0.48f, 0.48f, 0.48f, Up(top + 5), tall, (M3dRect){ left, top, left + 32, top + 5 }, lid, 1);
#undef Up
}

/* ---- statues ---- */

static void Statues(int f)
{
    const int cell = f == kFine ? 3 : 6;
    M3dBodyBegin(kCutCarrier, f), kM3dBody[kCutCarrier].stays = 1;
    M3dSlab(kCutCarrier, -0.5f, -0.42f, 0.5f, 0.42f, -0.05f, 0.62f, (M3dRect){ 385, 162, 415, 175 }, (M3dRect){ 386, 160, 412, 168 }, 1);
    M3dSwollen(kCutCarrier, (M3dRect){ 384, 96, 416, 162 }, 0, 0.42f, 0, 1.0f / 32, 0.34f, cell);

    /* They who play: each on a throne on three steps. The picture shows them from their side. */
    for (int k = 0; k < 2; k++) {
        const M3dCut name = k ? kCutThroneDark : kCutThroneLight;
        const float per = 1.0f / 80;
        M3dBodyBegin(name, f), kM3dBody[name].stays = 1;
        for (int i = 0; i < 3; i++) M3dSlab(name, -0.5f + 0.045f * (float)i, -0.40f + 0.045f * (float)i, 0.5f - 0.045f * (float)i, 0.40f - 0.045f * (float)i, i ? 0.13f * (float)i : -0.05f, 0.13f * (float)(i + 1), M3dPieceOf(name, 2, 118 - 10 * (float)i, 78, 127 - 10 * (float)i), M3dPieceOf(name, 6, 88, 74, 97), 1);
        M3dSwollen(name, M3dPieceOf(name, 0, 0, 80, 92), 0, 0.37f, 0, per, 0.21f, cell);
    }
}

/* ---- the swamp ---- */

static void Swamp(int f)
{
    const M3dRect all = { 0, 0, 0, 0 };
    /* A lotus: two cups of petals, one in the other. The picture's upper half has them upright. */
    M3dBodyBegin(kCutLotus, f);
    const int corners = f == kFine ? 12 : 6;
    const M3dHoop outer[] = { { 0, 0.02f, 0, 0.13f, 0.13f, 281, 65, 93, 0.8f }, { 0, 0.10f, 0, 0.34f, 0.34f, 272, 65, 95, 0.95f }, { 0, 0.26f, 0, 0.50f, 0.50f, 257, 65, 95, 1.1f } };
    const M3dHoop inner[] = { { 0, 0.06f, 0, 0.08f, 0.08f, 276, 72, 90, 0.9f }, { 0, 0.22f, 0, 0.21f, 0.21f, 267, 70, 90, 1.05f }, { 0, 0.42f, 0, 0.29f, 0.29f, 256, 68, 92, 1.2f } };
    M3dHoops(kCutLotus, outer, 3, corners, kBothSides | kWithHoles), M3dHoops(kCutLotus, inner, 3, corners, kBothSides | kWithHoles);
    const float heart[3] = { 0, 0.16f, 0 }, up[3] = { 0, 1, 0.01f };
    M3dTuft(kCutLotus, (M3dRect){ 74, 264, 86, 274 }, heart, up, 0.26f, 0.05f, 1.1f, 4);

    /* Its leaf lies on the water. */
    M3dBodyBegin(kCutPad, f);
    const M3dHoop flat = { 0, 0.03f, 0, 0.5f, 0.5f, 0, 0, 0, 1 };
    M3dHoopLid(kCutPad, &flat, f == kFine ? 10 : 5, M3dPieceOf(kCutPad, 0, 0, (float)kM3dSheet[kCutPad].w, (float)kM3dSheet[kCutPad].h), 1, kWithHoles);

    M3dBodyBegin(kCutPoolPad, f), kM3dBody[kCutPoolPad].stays = 1;
    M3dHoopLid(kCutPoolPad, &flat, f == kFine ? 12 : 6, M3dPieceOf(kCutPoolPad, 0, 0, (float)kM3dSheet[kCutPoolPad].w, (float)kM3dSheet[kCutPoolPad].h), 1, kWithHoles);

    /* Dark grass and reeds. */
    M3dBodyBegin(kCutReed, f);
    for (int i = 0; i < 5; i++) { const float a = (float)i * 2 * kPi / 5 + 0.4f, facing[3] = { cosf(a), 0.22f, sinf(a) }, p[3] = { cosf(a) * 0.10f, 0.60f, sinf(a) * 0.10f }; M3dTuft(kCutReed, all, p, facing, 0.92f, 0.10f, 1, 4); }

    /* A dead tree as thick as a house, broken off, its roots in the water, and the nest of wood people have built round it. One width is that of the nest. */
    M3dBodyBegin(kCutDeadTree, f), kM3dBody[kCutDeadTree].stays = 1;
    const int round = f == kFine ? 11 : 7;
    const M3dHoop trunk[] = {
        { 0, -0.10f, 0, 0.52f, 0.52f, 675, 722, 750, 0.5f }, { 0, 0.04f, 0, 0.36f, 0.36f, 668, 722, 750, 0.75f }, { 0, 0.24f, 0, 0.21f, 0.21f, 660, 720, 751, 0.9f }, { 0, 0.60f, 0, 0.17f, 0.17f, 650, 720, 751, 0.8f },
        { 0, 1.05f, 0, 0.165f, 0.165f, 630, 720, 751, 1 }, { 0, 1.52f, 0, 0.175f, 0.175f, 598, 720, 751, 1.05f },
    };
    M3dHoops(kCutDeadTree, trunk, 6, round, kBuilt);
    /* Roots. */
    for (int i = 0; i < 6; i++) {
        const float a = ((float)i + 0.3f * M3dDie(i + 200)) * kPi / 3, far = 0.62f + 0.16f * M3dDie(i + 210), c = cosf(a), s = sinf(a), w = 0.10f;
        const int e = M3dBodyDotAt(c * far, -0.03f, s * far, 736 - 720, 80, 0.7f), l = M3dBodyDotAt(c * 0.18f - s * w, 0, s * 0.18f + c * w, 2, 70, 0.6f), r = M3dBodyDotAt(c * 0.18f + s * w, 0, s * 0.18f - c * w, 30, 70, 0.6f), t = M3dBodyDotAt(c * 0.18f, 0.30f, s * 0.18f, 16, 40, 0.95f);
        M3dBodySideOf(t, r, e, kCutDeadTree, kBuilt | kBothSides), M3dBodySideOf(t, e, l, kCutDeadTree, kBuilt | kBothSides);
    }
    /* Splinters where it broke. */
    for (int i = 0; i < 7; i++) {
        const float a = (float)i * 2 * kPi / 7, b = a + 2 * kPi / 7, m = (a + b) * 0.5f, r = 0.175f, h = 1.50f + 0.62f * M3dDie(i + 220) * M3dDie(i + 230) * (i % 3 ? 0.5f : 1.5f);
        const int p = M3dBodyDotAt(cosf(a) * r, 1.50f, sinf(a) * r, 2 + (float)i * 3, 22, 1), q = M3dBodyDotAt(cosf(b) * r, 1.50f, sinf(b) * r, 9 + (float)i * 3, 22, 1), t = M3dBodyDotAt(cosf(m) * r, h, sinf(m) * r, 5 + (float)i * 3, 4, 1.1f);
        M3dBodySideOf(p, q, t, kCutDeadTree, kBuilt | kBothSides);
    }
    /* The nest: ragged boards all round, and more of them above. */
    for (int tier = 0; tier < 2; tier++) for (int i = 0, n = f == kFine ? 9 : 6; i < n; i++) {
        const float a = ((float)i + 0.5f * (float)tier) * 2 * kPi / (float)n, r = tier ? 0.27f : 0.33f, facing[3] = { cosf(a) * 0.45f, 1, sinf(a) * 0.45f }, p[3] = { cosf(a) * r, 0.60f + 0.10f * (float)tier, sinf(a) * r };
        M3dTuft(kCutNest, (M3dRect){ (i & 1) ? 688 : 752, 642, (i & 1) ? 720 : 784, 702 }, p, facing, 0.34f, 0.03f, tier ? 1.15f : 0.85f, 4);
    }
}

void M3dFigureShape(int f)
{
    Boulder(kCutStump, f, M3dPieceOf(kCutStump, 0, 0, 30, 45), 0.42f, 0.38f, 0.95f, 0.42f, 3);
    Boulder(kCutStump2, f, M3dPieceOf(kCutStump2, 0, 0, 62, 45), 0.48f, 0.36f, 0.62f, 0.52f, 9);
    Cone(f);
    Column(kCutColumn, f, 16, 176, 200, 257, 276, (M3dRect){ 17, 160, 47, 176 });
    Column(kCutColumnGrey, f, 64, 1, 25, 92, 112, (M3dRect){ 66, 98, 94, 108 });
    Statues(f), Swamp(f);
}
