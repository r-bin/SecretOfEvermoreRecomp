/*
 * 3D maps, the flights: what stands on the land (docs/renderer/flight.md, *Landmarks*). Found by the tiles they are drawn with, so every map that uses
 * them has them. The map says where a thing is and how big; what it looks like is what one finds there in the game: its room's own model where there is one
 * (soe_maps3d_borrow.c), and its room's stones, boards and pictures on ours.
 */
#include "soe_maps3d_mason.h"

#include <math.h>

#include "soe_maps3d_model.h"

enum { kWallAcross = 0x02, kWallDown = 0x18, kSquareTower = 0x10, kRoundTower = 0x07, kArena = 0x80, kKeep = 0x28, kPyramid = 0x09, kBug = 0x7E, kFirePit = 0x47, kBridge = 0x23, kChess = 0x03, kWellTile = 0x20, kShip = 0x6E, kStatue = 0x05, kBasin = 0x50 };

/* Three builders: the city in the desert, the light castle and the dark one. */
typedef struct Style { M3dStuff wall, coping, walk, roof; } Style;
static const Style kStyle[3] = {
    { kMadeOf(kCutWallNobilia, 138, 12), kMadeOf(kCutPink, 136, 12), kMadeOf(kCutPaving, 128, 10), kMadeOf(kCutRoofGold, 128, 10) },
    { kMadeOf(kCutWallIvor, 140, 12), kMadeOf(kCutTopPyramid, 126, 12), kMadeOf(kCutCobble, 118, 10), kMadeOf(kCutRoofOrange, 136, 11) },
    { kMadeOf(kCutWallGreen, 128, 12), kMadeOf(kCutWallTown, 158, 12), kMadeOf(kCutWallEbon, 120, 10), kMadeOf(kCutRoofBrown, 120, 11) },
};
static const Style *StyleAt(float x, float z) { return &kStyle[M3dInNobilia(x, z) ? 0 : x < 320 ? 1 : 2]; }
static const M3dStuff kGlow = kGlowing(kYellow + 1), kIron = kPainted(kBlacks + 1, 128), kRope = kPainted(kSands + 1, 124), kBrick = kMadeOf(kCutBrickPyramid, 106, 14), kPurple = kMadeOf(kCutPlanks, 128, 16);

/* ---- walls and towers ---- */

static void Wall(M3dLand *l, float x0, float z0, float x1, float z1)
{
    const float cx = (x0 + x1) * 0.5f, cz = (z0 + z1) * 0.5f;
    const Style *of = StyleAt(cx, cz);
    float low, high;
    M3dGroundUnder(l, x0, z0, x1, z1, &low, &high);
    M3dMason m;
    if (!M3dMasonBegin(&m, l, cx, cz, 0, kAlways)) return;
    x0 -= cx, x1 -= cx, z0 -= cz, z1 -= cz, low -= m.up, high -= m.up;
    const int across = x1 - x0 >= z1 - z0;
    const float top = high + 4.4f, bx = across ? 0 : 0.35f, bz = across ? 0.35f : 0;
    /* It leans in from a broad foot; its parapet stands out. */
    const M3dWay foot[4] = { { x0 - bx, z0 - bz }, { x1 + bx, z0 - bz }, { x1 + bx, z1 + bz }, { x0 - bx, z1 + bz } }, up[4] = { { x0 + bx, z0 + bz }, { x1 - bx, z0 + bz }, { x1 - bx, z1 - bz }, { x0 + bx, z1 - bz } }, out[4] = { { x0, z0 }, { x1, z0 }, { x1, z1 }, { x0, z1 } };
    M3dRing(&m, foot, low - 1, up, top - 0.9f, 4, &of->wall), M3dRing(&m, up, top - 0.9f, out, top - 0.3f, 4, &of->coping), M3dRing(&m, out, top - 0.3f, out, top, 4, &of->coping), M3dLid(&m, out, top, 4, &of->walk);
    M3dMasonEnd(&m);
    if (!M3dMasonBegin(&m, l, cx, cz, 0, kNearOnly)) return;
    M3dTeeth(&m, x0, z0, x1, z1, top, 0, &of->coping);
    M3dMasonEnd(&m);
}

/* The wall east of the one fire pit that lies in a castle's yard: the way to the tower one is launched from. */
static int IsGate(const M3dLand *l, float x, float z) { return x > 24 && x < 480 && l->tile[(int)z / 8 * kLandTiles + (int)x / 8 - 1] == kFirePit; }

/* A run of wall tiles is one wall. */
static void Walls(M3dLand *l)
{
    for (int pass = 0; pass < 2; pass++) for (int a = 0; a < kLandTiles; a++) for (int b = 0; b < kLandTiles; b++) {
        int run = 0;
        for (; b + run < kLandTiles && l->tile[pass ? (b + run) * kLandTiles + a : a * kLandTiles + b + run] == (pass ? kWallDown : kWallAcross); run++) {}
        if (!run) continue;
        const float from = (float)(b * 8), to = (float)((b + run) * 8), at = (float)(a * 8);
        if (pass && IsGate(l, at, from)) M3dLaunchTower(l, at + 4, from + 4); else if (pass) Wall(l, at + 2, from, at + 6, to); else Wall(l, from, at + 2, to, at + 6);
        b += run;
    }
}

static void SquareTower(M3dLand *l, float x, float z)
{
    const Style *of = StyleAt(x, z);
    float low, high;
    M3dGroundUnder(l, x + 1, z + 1, x + 7, z + 7, &low, &high);
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x + 4, z + 4, 0, kAlways)) return;
    low -= m.up, high -= m.up;
    const float top = high + 7.8f;
    const M3dStep step[] = { { -0.3f, low - 1, NULL }, { 0.45f, high + 2, &of->wall }, { 0.45f, top - 1.0f, &of->wall }, { 0, top - 0.3f, &of->coping }, { 0, top, &of->coping } };
    M3dStepped(&m, -3.3f, -3.3f, 3.3f, 3.3f, step, 5, &of->walk);
    M3dTeeth(&m, -3.3f, -3.3f, 3.3f, 3.3f, top, 1, &of->coping);
    /* The orange dots at its corners are lamps. */
    for (int k = 0; k < 4; k++) {
        const float sx = k & 1 ? 1.0f : -1.0f, sz = k & 2 ? 1.0f : -1.0f, a[3] = { sx * 2.8f, top - 2.6f, sz * 2.8f }, b[3] = { sx * 3.65f, top - 2.2f, sz * 3.65f };
        M3dBeam(&m, a, b, 0.12f, 0.1f, &kIron);
        const M3dStep lamp[] = { { 0.1f, top - 2.3f, NULL }, { 0.36f, top - 2.0f, &kIron }, { 0.30f, top - 1.7f, &kGlow }, { 0.02f, top - 1.0f, &kGlow } };
        M3dTurned(&m, b[0], b[2], 1, 6, lamp, 4, NULL);
    }
    M3dMasonEnd(&m);
}

static void RoundTower(M3dLand *l, float x, float z)
{
    static const M3dStuff kGold = kPainted(kYellow + 1, 128);
    const Style *of = StyleAt(x, z);
    float low, high;
    M3dGroundUnder(l, x + 1, z + 1, x + 7, z + 7, &low, &high);
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x + 4, z + 4, 0, kAlways)) return;
    low -= m.up, high -= m.up;
    const float top = high + 8.6f;
    const M3dStep step[] = { { 3.5f, low - 1, NULL }, { 2.95f, high + 1.8f, &of->wall }, { 2.85f, top - 1.3f, &of->wall }, { 3.45f, top - 0.5f, &of->coping }, { 3.45f, top + 0.5f, &of->wall }, { 3.95f, top + 0.25f, &of->coping }, { 2.2f, top + 3.0f, &of->roof }, { 0.08f, top + 6.6f, &of->roof } };
    M3dTurned(&m, 0, 0, 1, 18, step, 8, NULL);
    const M3dStep ball[] = { { 0.06f, top + 6.2f, NULL }, { 0.24f, top + 6.7f, &kGold }, { 0.02f, top + 7.6f, &kGold } };
    M3dTurned(&m, 0, 0, 1, 6, ball, 3, NULL);
    for (int i = 0; i < 8; i++) { const float a = (float)i * 0.7854f, c = cosf(a), s = sinf(a), r = 2.93f, w = 0.42f, at = high + 4.1f + (float)(i & 1) * 1.5f; M3dPictureOn(&m, kCutWindow, c * r + s * w, s * r - c * w, c * r - s * w, s * r + c * w, at, at + 0.95f, 128, 1); }
    M3dMasonEnd(&m);
}

/* ---- single things ---- */

/* The room's own pyramid: its slopes, terraces, stairs, porches and the little pyramids on its edges. Its north side is nowhere to be seen in the game: bricks. */
static void Pyramid(M3dLand *l, float x, float z)
{
    static const float kNorth[3][4][3] = { { { 944, 356, 100 }, { 368, 356, 100 }, { 288, 296, 0 }, { 1024, 296, 0 } }, { { 800, 464, 176 }, { 512, 464, 176 }, { 464, 404, 100 }, { 848, 404, 100 } }, { { 656, 576, 272 }, { 656, 576, 272 }, { 592, 512, 176 }, { 720, 512, 176 } } };
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x + 8, z + 8, 0, kAlways)) return;
    const float per = 32;
    const M3dLoan b = M3dBorrow(&m, kCutPyramid, 656, 590, 6, per, 128);
    M3dLoanShapes(&b, (M3dSpan){ 288, 260, 1024, 890 });
    for (int i = 0; i < 3; i++) {
        float p[4][3];
        for (int k = 0; k < 4; k++) p[k][0] = (kNorth[i][k][0] - 656) / per, p[k][1] = (kNorth[i][k][2] - 6) / per, p[k][2] = (kNorth[i][k][1] - 590) / per;
        if (i < 2) M3dFourSided(&m, p[0], p[1], p[2], p[3], &kBrick); else M3dThreeSided(&m, p[0], p[2], p[3], &kBrick);
    }
    const M3dStep foot[] = { { 0, -2, NULL }, { 0, 0.05f, &kBrick } };
    M3dStepped(&m, -11.5f, -9.2f, 11.5f, 8.5f, foot, 2, NULL);
    M3dMasonEnd(&m);
}

/* The way over a river, as high as the banks beside it: an arch of stone. */
static void Bridge(M3dLand *l, float x, float z)
{
    static const M3dStuff kStone = kMadeOf(kCutWallPalace, 128, 14), kPale = kMadeOf(kCutPink, 130, 14), kWalk = kMadeOf(kCutPink, 122, 12);
    float low, high, other;
    M3dGroundUnder(l, x - 3, z + 2, x, z + 6, &low, &high), M3dGroundUnder(l, x + 8, z + 2, x + 11, z + 6, &low, &other);
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x + 4, z + 4, 0, kAlways)) return;
    high = M3dMost(high, other) + 0.5f - m.up;
    enum { kParts = 8 };
    for (int i = 0; i < kParts; i++) {
        const float t0 = (float)i / kParts * 2 - 1, t1 = (float)(i + 1) / kParts * 2 - 1, x0 = t0 * 5.5f, x1 = t1 * 5.5f, u0 = high + 1.3f * (1 - t0 * t0), u1 = high + 1.3f * (1 - t1 * t1), d0 = high - 3.2f + 3.6f * sqrtf(M3dMost(0, 1 - t0 * t0 * 1.35f)), d1 = high - 3.2f + 3.6f * sqrtf(M3dMost(0, 1 - t1 * t1 * 1.35f));
        for (int side = 0; side < 2; side++) {
            const float zz = side ? 2.1f : -2.1f, l0 = side ? x0 : x1, l1 = side ? x1 : x0, a0 = side ? u0 : u1, a1 = side ? u1 : u0, b0 = side ? d0 : d1, b1 = side ? d1 : d0;
            const float a[3] = { l0, a0 + 0.8f, zz }, b[3] = { l1, a1 + 0.8f, zz }, c[3] = { l1, b1, zz }, d[3] = { l0, b0, zz }, zi = side ? 1.6f : -1.6f;
            const float e[3] = { l0, a0 + 0.8f, zi }, f[3] = { l1, a1 + 0.8f, zi }, g[3] = { l0, a0, zi }, h[3] = { l1, a1, zi };
            M3dFourSided(&m, a, b, c, d, &kStone), M3dFourSided(&m, e, f, b, a, &kPale), M3dFourSided(&m, f, e, g, h, &kStone);
        }
        const float a[3] = { x0, u0, -1.6f }, b[3] = { x1, u1, -1.6f }, c[3] = { x1, u1, 1.6f }, d[3] = { x0, u0, 1.6f }, e[3] = { x0, d0, 2.1f }, f[3] = { x1, d1, 2.1f }, g[3] = { x1, d1, -2.1f }, h[3] = { x0, d0, -2.1f };
        M3dFourSided(&m, a, b, c, d, &kWalk), M3dFourSided(&m, e, f, g, h, &kStone);
    }
    M3dMasonEnd(&m);
}

/* The garden with the board: ivory and ebony squares grown over at the edges, a hedge round it, and in two corners the two who play, on their thrones. */
static void Chessboard(M3dLand *l, float x, float z)
{
    static const M3dStuff kSquare[2] = { kMadeOf(kCutIvory, 128, 22), kMadeOf(kCutEbony, 128, 22) }, kGrassy = kMadeOf(kCutGrass, 122, 12), kEarth = kMadeOf(kCutBrownRock, 128, 10), kLeaves = kMadeOf(kCutHedge, 128, 14);
    float low, high;
    M3dGroundUnder(l, x, z, x + 16, z + 16, &low, &high);
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x + 8, z + 8, 0, kAlways)) return;
    low -= m.up, high = high - m.up + 0.25f;
    const M3dStep step[] = { { -0.6f, low - 1, NULL }, { 0, high, &kEarth } };
    M3dStepped(&m, -8, -8, 8, 8, step, 2, &kGrassy);
    enum { kAcross = 6, kDown = 6 };
    const float one = 2.05f, up = high + 0.07f;
    for (int j = 0; j < kDown; j++) for (int i = 0; i < kAcross; i++) {
        const float x0 = ((float)i - kAcross * 0.5f) * one, z0 = ((float)j - kDown * 0.5f) * one;
        /* The grass has taken the corners. */
        const int edge = (i == 0 || i == kAcross - 1) + (j == 0 || j == kDown - 1);
        const float in = edge == 2 ? 0.8f : 0;
        const M3dWay w[4] = { { x0 + (i ? 0 : in), z0 + (j ? 0 : in) }, { x0 + one - (i < kAcross - 1 ? 0 : in), z0 + (j ? 0 : in) }, { x0 + one - (i < kAcross - 1 ? 0 : in), z0 + one - (j < kDown - 1 ? 0 : in) }, { x0 + (i ? 0 : in), z0 + one - (j < kDown - 1 ? 0 : in) } };
        M3dLid(&m, w, up, 4, &kSquare[(i + j) & 1]);
    }
    for (int side = -1; side <= 1; side += 2) {
        const float s = (float)side, a = s > 0 ? 6.9f : -7.8f;
        M3dBox(&m, -7.8f, a, 7.8f, a + 0.9f, high - 0.1f, high + 1.1f, &kLeaves, &kLeaves);
        /* Way in and out are on these two sides, over the bridges. */
        M3dBox(&m, a, -7.8f, a + 0.9f, -2.0f, high - 0.1f, high + 1.1f, &kLeaves, &kLeaves), M3dBox(&m, a, 2.0f, a + 0.9f, 7.8f, high - 0.1f, high + 1.1f, &kLeaves, &kLeaves);
    }
    M3dMasonEnd(&m);
    M3dCardAt(l, kCutThroneLight, x + 2.7f, m.up + up, z + 6.3f, 3.5f), M3dCardAt(l, kCutThroneDark, x + 13.3f, m.up + up, z + 12.4f, 3.5f);
}

/* The well in the wood: a ring of stones, and a beam over it with the rope. */
static void Well(M3dLand *l, float x, float z)
{
    static const M3dStuff kStones = kMadeOf(kCutGravel, 140, 16), kLog = kMadeOf(kCutBoards, 128, 16), kWater = { .look = kFaceWater, .colour = 110, .shade = 128 };
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x + 4, z + 4, 0, kAlways)) return;
    const M3dStep ring[] = { { 2.3f, -1.5f, NULL }, { 2.1f, 1.5f, &kStones }, { 1.5f, 1.55f, &kStones }, { 1.45f, 0.6f, &kStones } };
    M3dTurned(&m, 0, 0, 0.9f, 16, ring, 4, &kWater);
    for (int side = -1; side <= 1; side += 2) { const float a[3] = { (float)side * 3.1f, -0.5f, -0.3f }, b[3] = { (float)side * 3.1f, 3.9f, -0.3f }; M3dBeam(&m, a, b, 0.24f, 0.24f, &kLog); }
    const float a[3] = { -3.7f, 3.7f, -0.3f }, b[3] = { 3.7f, 3.7f, -0.3f }, c[3] = { 0, 3.6f, -0.3f }, d[3] = { 0, 0.7f, -0.3f };
    M3dBeam(&m, a, b, 0.26f, 0.26f, &kLog), M3dBeam(&m, c, d, 0.06f, 0.06f, &kRope);
    M3dMasonEnd(&m);
}

/* The long basins of the palace: a kerb round the tiles of water that lie together. */
static void Basin(M3dLand *l, int tx, int tz)
{
    static const M3dStuff kWater = { .look = kFaceWater, .colour = 106, .shade = 128 }, kKerb = kMadeOf(kCutKerb, 128, 16);
    if (!M3dInNobilia((float)(tx * 8), (float)(tz * 8)) || l->tile[tz * kLandTiles + tx - 1] == kBasin || l->tile[(tz - 1) * kLandTiles + tx] == kBasin) return;
    int wide = 1, deep = 1;
    while (wide < 6 && l->tile[tz * kLandTiles + tx + wide] == kBasin) wide++;
    while (deep < 6 && l->tile[(tz + deep) * kLandTiles + tx] == kBasin) deep++;
    if (wide > 5 || deep > 5) return;
    const float w = (float)wide * 4, d = (float)deep * 4;
    M3dMason m;
    if (!M3dMasonBegin(&m, l, (float)(tx * 8) + w, (float)(tz * 8) + d, 0, kAlways)) return;
    const M3dStep step[] = { { 0, -2, NULL }, { 0, 0.9f, &kKerb }, { 0.95f, 0.9f, &kKerb }, { 0.95f, 0.3f, &kKerb } };
    M3dStepped(&m, -w, -d, w, d, step, 4, &kWater);
    M3dMasonEnd(&m);
    M3dCardAt(l, kCutFountain, m.x, m.up + 0.2f, m.z + 1.2f, 3.4f);
}

/* On the great square: the dog of stone on its throne (soe_maps3d_beasts.c). Round it the canal behind a kerb. */
static void Beast(M3dLand *l, float x, float z)
{
    static const M3dStuff kKerb = kMadeOf(kCutKerb, 128, 16), kWater = { .look = kFaceWater, .colour = 110, .shade = 128 }, kFlags = kMadeOf(kCutPink, 128, 14);
    enum { kSides = 4 };
    static const float kRing[kSides][4] = { { -8.4f, -9.6f, 8.4f, -8.4f }, { -8.4f, 8.4f, 8.4f, 9.6f }, { -8.4f, -8.4f, -7.2f, 8.4f }, { 7.2f, -8.4f, 8.4f, 8.4f } };
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x + 4, z + 4, 0, kAlways)) return;
    for (int i = 0; i < kSides; i++) M3dBox(&m, kRing[i][0], kRing[i][1], kRing[i][2], kRing[i][3], -1, 0.5f, &kKerb, &kKerb);
    M3dBox(&m, -7.2f, -8.4f, 7.2f, 8.4f, -1, 0.15f, &kKerb, &kWater), M3dBox(&m, -5.4f, -6.8f, 5.4f, 6.8f, -1, 0.5f, &kKerb, &kFlags);
    M3dBox(&m, -1.1f, 6.8f, 1.1f, 8.4f, -1, 0.45f, &kKerb, &kFlags);
    M3dStoneDog(&m, 0.5f);
    M3dMasonEnd(&m);
}

/* What the mad one built: three towers of whatever he found, storey on storey of walls from everywhere, decks of ragged boards between them, tied together with
 * rope. Its walls are the room's picture; the drawing is eighteen screens high, so they have fewer storeys. */
static void Patchwork(M3dLand *l, float x, float z, int storeys, int first, float wide)
{
    static const M3dStuff kCrate = kMadeOf(kCutCrate, 128, 20), kTub = kMadeOf(kCutBoards, 104, 20);
    const float tall = 3.3f, half = 1.75f;
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x, z, 0, kAlways)) return;
    const uint32_t own = (uint32_t)(x * 7 + z * 13);
#define Of(salt) ((float)((own * 2654435761u ^ (uint32_t)(salt) * 0x9E3779B1u) * 2246822519u >> 20 & 1023) / 1023)
    for (int i = 0; i < storeys; i++) {
        /* A storey of the drawing is 128 rows; every side shows another one, so no tower is like the next. */
        const float low = (float)i * tall - (i ? 0 : 0.8f), top = (float)(i + 1) * tall, in = half - 0.35f * Of(i + 40);
        for (int side = 0; side < 4; side++) {
            static const float kX[5] = { -1, 1, 1, -1, -1 }, kZ[5] = { 1, 1, -1, -1, 1 };
            const float part[4] = { 0, (float)((first + i * 3 + side) % 9) * 128 + 100, 96, 128 };
            const float a[3] = { kX[side] * in, top, kZ[side] * in }, b[3] = { kX[side + 1] * in, top, kZ[side + 1] * in }, c[3] = { b[0], low, b[2] }, d[3] = { a[0], low, a[2] };
            M3dPictured(&m, kCutGomi, a, b, c, d, part, 128, 0);
        }
        enum { kEdge = 11 };
        M3dWay deck[kEdge];
        const float ox = (Of(i + 1) - 0.5f) * 1.5f, oz = (Of(i + 9) - 0.5f) * 1.2f, last = i == storeys - 1 ? wide : 1;
        for (int k = 0; k < kEdge; k++) { const float t = (float)k * 6.2831853f / kEdge, r = (2.55f + 0.75f * Of(i * 16 + k + 100)) * last; deck[k] = (M3dWay){ cosf(t) * r * 1.25f + ox, sinf(t) * r * 0.9f + oz }; }
        M3dRing(&m, deck, top - 0.42f, deck, top, kEdge, &kPurple), M3dLid(&m, deck, top, kEdge, &kPurple);
        /* Seen from below. */
        for (int k = 1; k + 1 < kEdge; k++) { const float p[3] = { deck[0].x, top - 0.42f, deck[0].z }, q[3] = { deck[k + 1].x, top - 0.42f, deck[k + 1].z }, w[3] = { deck[k].x, top - 0.42f, deck[k].z }; M3dThreeSided(&m, p, q, w, &kPurple); }
        for (int k = 0; k < 3; k++) {
            const M3dWay from = deck[(k * 4 + i) % kEdge], to = i ? (M3dWay){ from.x * 0.75f, from.z * 0.75f } : (M3dWay){ from.x * 2.1f, from.z * 2.1f };
            const float a[3] = { from.x, top - 0.1f, from.z }, b[3] = { to.x, low + 0.1f, to.z };
            M3dBeam(&m, a, b, 0.08f, 0.08f, &kRope);
        }
    }
    const float top = (float)storeys * tall;
    for (int i = 0; i < (wide > 1.2f ? 9 : 3); i++) {
        const float px = (Of(i + 60) - 0.5f) * 4.2f * wide, pz = (Of(i + 80) - 0.7f) * 2.6f * wide, h = 0.75f * (float)(1 + (int)(Of(i + 90) * 2.6f));
        if (i & 1) { const M3dStep tub[] = { { 0.32f, top, NULL }, { 0.42f, top + 0.5f, &kTub }, { 0.32f, top + 1.0f, &kTub } }; M3dTurned(&m, px, pz, 1, 8, tub, 3, &kTub); }
        else M3dBox(&m, px - 0.42f, pz - 0.42f, px + 0.42f, pz + 0.42f, top, top + h, &kCrate, &kCrate);
    }
#undef Of
    M3dMasonEnd(&m);
}

static void MadTowers(M3dLand *l, float x, float z)
{
    Patchwork(l, x - 30, z + 8, 4, 2, 1), Patchwork(l, x - 14.5f, z + 1, 5, 0, 1.75f), Patchwork(l, x + 1.5f, z + 9, 3, 5, 1);
    /* The bridges between them. */
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x - 14, z + 5, 0, kAlways)) return;
    const float a0[3] = { -13.6f, 9.8f, 2.4f }, a1[3] = { -2.6f, 13.0f, -3.4f }, b0[3] = { 2.0f, 13.0f, -3.4f }, b1[3] = { 13.0f, 6.5f, 3.4f };
    M3dBeam(&m, a0, a1, 0.34f, 0.34f, &kPurple), M3dBeam(&m, b0, b1, 0.34f, 0.34f, &kPurple);
    M3dMasonEnd(&m);
}

/* A place to land: stones round a fire. The flame itself is drawn anew every picture. */
static void FirePit(M3dLand *l, float x, float z)
{
    static const M3dStuff kLog = kPainted(kBrowns + 6, 128), kBoulder = kMadeOf(kCutGreyRock, 140, 30);
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x + 4, z + 4, 0, kNearOnly)) return;
    if (l->fires < kMaxFires) l->fire[l->fires++] = (M3dFire){ x + 4, m.up + 0.4f, z + 4, 2.6f, 0 };
    for (int i = 0; i < 9; i++) {
        const float a = (float)i * 0.698f, r = 0.5f + 0.16f * sinf((float)i * 2.7f);
        const M3dStep stone[] = { { r, -0.5f, NULL }, { r * 1.15f, r * 0.7f, &kBoulder }, { r * 0.6f, r * 1.4f, &kBoulder }, { 0.02f, r * 1.6f, &kBoulder } };
        M3dTurned(&m, cosf(a) * 2.2f, sinf(a) * 2.2f, 0.9f, 6, stone, 4, NULL);
    }
    for (int i = 0; i < 5; i++) { const float t = (float)i * 1.2566f, a[3] = { cosf(t) * 1.35f, -0.05f, sinf(t) * 1.35f }, b[3] = { -cosf(t) * 0.15f, 1.5f, -sinf(t) * 0.15f }; M3dBeam(&m, a, b, 0.2f, 0.12f, &kLog); }
}

void M3dLandMarks(M3dLand *l)
{
    l->marks = l->faces = l->mark_dots = l->mark_triangles = l->hangs = 0;
    Walls(l);
    for (int i = 0; i < kLandTiles * kLandTiles; i++) {
        const int tx = i % kLandTiles, tz = i / kLandTiles, t = l->tile[i];
        const float x = (float)(tx * 8), z = (float)(tz * 8);
        switch (t) {
        case kSquareTower: SquareTower(l, x, z); break;
        case kRoundTower: RoundTower(l, x, z); break;
        case kKeep: M3dKeep(l, tx, tz); break;
        case kPyramid: Pyramid(l, x, z); break;
        case kArena: M3dArena(l, x, z); break;
        case kBug: M3dBug(l, x, z); break;
        case kBridge: Bridge(l, x, z); break;
        case kWellTile: Well(l, x, z); break;
        case kFirePit: FirePit(l, x, z); break;
        case kShip: M3dShip(l, x, z); break;
        case kStatue: if (M3dInNobilia(x, z)) Beast(l, x, z); else MadTowers(l, x, z); break;
        case kBasin: Basin(l, tx, tz); break;
        case kChess: if (tx && tz && l->tile[i - 1] != kChess && l->tile[i - kLandTiles] != kChess) Chessboard(l, x, z); break;
        case 0x68: case 0x69: case 0x70: case 0x71: M3dTown(l, t, tx, tz); break;      /* 77 is the ship's foot */
        default: break;
        }
    }
}
