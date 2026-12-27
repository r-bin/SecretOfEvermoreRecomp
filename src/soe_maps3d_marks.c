/*
 * 3D maps, the flights: what stands on the land (docs/renderer/flight.md, *Landmarks*). Found by the tiles they are drawn with, so every map that uses
 * them has them. The drawing says where a thing is, how big, which way it lies and in which colours; what it looks like close by is ours.
 */
#include "soe_maps3d_mason.h"

#include <math.h>

#include "soe_maps3d_model.h"

enum { kWallAcross = 0x02, kWallDown = 0x18, kSquareTower = 0x10, kRoundTower = 0x07, kArena = 0x80, kKeep = 0x28, kPyramid = 0x09, kBug = 0x7E, kFirePit = 0x47, kBridge = 0x23, kChess = 0x03, kPool = 0x20, kShip = 0x6E, kStatue = 0x05, kBasin = 0x50 };

static const M3dStuff kStone = { kGreys + 1, 0, kFaceGrain, kGrainBlocks, 128, 8 }, kPale = { kGreys, 0, kFaceGrain, kGrainBlocks, 140, 6 }, kSandy = { kSands + 1, 0, kFaceGrain, kGrainBlocks, 128, 8 },
    kWalk = { kPurples + 2, 0, kFaceGrain, kGrainPaving, 132, 5 }, kGlow = { kYellow + 1, 0, kFaceGlow, 0, 128, 0 }, kIron = { kBlacks + 1, 0, kFacePaint, 0, 128, 0 };

/* ---- walls and towers ---- */

static void Wall(M3dLand *l, float x0, float z0, float x1, float z1)
{
    const float cx = (x0 + x1) * 0.5f, cz = (z0 + z1) * 0.5f;
    const M3dStuff *of = M3dInNobilia(cx, cz) ? &kSandy : &kStone;
    float low, high;
    M3dGroundUnder(l, x0, z0, x1, z1, &low, &high);
    M3dMason m;
    if (!M3dMasonBegin(&m, l, cx, cz, 0, kAlways)) return;
    x0 -= cx, x1 -= cx, z0 -= cz, z1 -= cz, low -= m.up, high -= m.up;
    const int across = x1 - x0 >= z1 - z0;
    const float top = high + 4.4f, bx = across ? 0 : 0.35f, bz = across ? 0.35f : 0;
    /* It leans in from a broad foot; its parapet stands out. */
    const M3dWay foot[4] = { { x0 - bx, z0 - bz }, { x1 + bx, z0 - bz }, { x1 + bx, z1 + bz }, { x0 - bx, z1 + bz } }, up[4] = { { x0 + bx, z0 + bz }, { x1 - bx, z0 + bz }, { x1 - bx, z1 - bz }, { x0 + bx, z1 - bz } }, out[4] = { { x0, z0 }, { x1, z0 }, { x1, z1 }, { x0, z1 } };
    M3dRing(&m, foot, low - 1, up, top - 0.9f, 4, of), M3dRing(&m, up, top - 0.9f, out, top - 0.3f, 4, &kPale), M3dRing(&m, out, top - 0.3f, out, top, 4, of), M3dLid(&m, out, top, 4, &kWalk);
    M3dMasonEnd(&m);
    if (!M3dMasonBegin(&m, l, cx, cz, 0, kNearOnly)) return;
    M3dTeeth(&m, x0, z0, x1, z1, top, 0, of);
    M3dMasonEnd(&m);
}

/* A run of wall tiles is one wall. */
static void Walls(M3dLand *l)
{
    for (int pass = 0; pass < 2; pass++) for (int a = 0; a < kLandTiles; a++) for (int b = 0; b < kLandTiles; b++) {
        int run = 0;
        for (; b + run < kLandTiles && l->tile[pass ? (b + run) * kLandTiles + a : a * kLandTiles + b + run] == (pass ? kWallDown : kWallAcross); run++) {}
        if (!run) continue;
        const float from = (float)(b * 8), to = (float)((b + run) * 8), at = (float)(a * 8);
        if (pass) Wall(l, at + 2, from, at + 6, to); else Wall(l, from, at + 2, to, at + 6);
        b += run;
    }
}

static void SquareTower(M3dLand *l, float x, float z)
{
    const M3dStuff *of = M3dInNobilia(x, z) ? &kSandy : &kStone;
    float low, high;
    M3dGroundUnder(l, x + 1, z + 1, x + 7, z + 7, &low, &high);
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x + 4, z + 4, 0, kAlways)) return;
    low -= m.up, high -= m.up;
    const float top = high + 7.8f;
    const M3dStep step[] = { { -0.3f, low - 1, NULL }, { 0.45f, high + 2, of }, { 0.45f, top - 1.0f, of }, { 0, top - 0.3f, &kPale }, { 0, top, of } };
    M3dStepped(&m, -3.3f, -3.3f, 3.3f, 3.3f, step, 5, &kWalk);
    M3dTeeth(&m, -3.3f, -3.3f, 3.3f, 3.3f, top, 1, of);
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
    static const M3dStuff kTiles = { kBrowns + 1, 0, kFaceGrain, kGrainShingles, 134, 4 }, kSlits = { kGreys + 1, kYellow, kFaceGrain, kGrainBlocks, 128, 8 }, kGold = { kYellow + 1, 0, kFacePaint, 0, 128, 0 };
    float low, high;
    M3dGroundUnder(l, x + 1, z + 1, x + 7, z + 7, &low, &high);
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x + 4, z + 4, 0, kAlways)) return;
    low -= m.up, high -= m.up;
    const float top = high + 8.6f;
    const M3dStep step[] = { { 3.5f, low - 1, NULL }, { 2.95f, high + 1.8f, &kStone }, { 2.85f, top - 1.3f, &kSlits }, { 3.45f, top - 0.5f, &kPale }, { 3.45f, top + 0.5f, &kStone }, { 3.95f, top + 0.25f, &kStone }, { 2.2f, top + 3.0f, &kTiles }, { 0.08f, top + 6.6f, &kTiles } };
    M3dTurned(&m, 0, 0, 1, 18, step, 8, NULL);
    const M3dStep ball[] = { { 0.06f, top + 6.2f, NULL }, { 0.24f, top + 6.7f, &kGold }, { 0.02f, top + 7.6f, &kGold } };
    M3dTurned(&m, 0, 0, 1, 6, ball, 3, NULL);
    M3dMasonEnd(&m);
}

/* ---- single things ---- */

static void Pyramid(M3dLand *l, float x, float z)
{
    static const M3dStuff kBrick = { kBrowns, 0, kFaceGrain, kGrainBlocks, 140, 8 }, kFlat = { kSands, 0, kFaceGrain, kGrainPaving, 128, 5 }, kIn = { kBlacks, kYellow, kFacePane, 0, 128, 0 }, kGold = { kFlames, 0, kFaceGrain, kGrainPlaster, 150, 6 };
    float low, high;
    M3dGroundUnder(l, x, z, x + 16, z + 16, &low, &high);
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x + 8, z + 8, 0, kAlways)) return;
    low -= m.up, high = M3dLeast(high - m.up, 3);
    M3dStep step[14] = { { 0, low - 1, NULL }, { 1.7f, high + 3.2f, &kBrick }, { 3.6f, high + 3.25f, &kFlat } };
    for (int i = 0; i < 5; i++) step[3 + i * 2] = (M3dStep){ 3.75f + (float)i * 0.78f, high + 4.6f + (float)i * 1.35f, &kBrick }, step[4 + i * 2] = (M3dStep){ 4.3f + (float)i * 0.78f, high + 4.65f + (float)i * 1.35f, &kFlat };
    M3dStepped(&m, -8, -8, 8, 8, step, 13, &kFlat);
    const M3dStep tip[] = { { 7.35f, high + 10, NULL }, { 7.98f, high + 11.6f, &kGold } };
    M3dStepped(&m, -8, -8, 8, 8, tip, 2, NULL);
    /* Stairs and the door on them, to the south. */
    M3dBox(&m, -1.5f, 4.0f, 1.5f, 5.4f, high + 3, high + 6.2f, &kBrick, &kFlat), M3dBox(&m, -0.8f, 5.3f, 0.8f, 5.5f, high + 3.2f, high + 5.4f, &kIn, &kIn);
    for (int i = 0; i < 6; i++) M3dBox(&m, -1.3f, 6.2f + (float)i * 0.42f, 1.3f, 6.7f + (float)i * 0.42f, low - 1, high + 3.0f - (float)i * 0.55f, &kFlat, &kFlat);
    M3dMasonEnd(&m);
}

/* The great bug in its pool of tar, 2 x 2 tiles: four pairs of legs, a shell of plates, a head to the north with its horns. */
static void Bug(M3dLand *l, float x, float z)
{
    static const float kLeg[4][4] = { { 3.2f, -3.4f, 7.6f, -5.2f }, { 4.4f, -0.8f, 8.2f, 0.8f }, { 4.2f, 2.0f, 6.9f, 5 }, { 2.6f, 4.0f, 4.6f, 7.4f } };       /* knee and foot */
    static const M3dStuff kShell = { kGreys + 1, 0, kFaceGrain, kGrainPlaster, 140, 7 }, kBelly = { kGreys + 4, 0, kFacePaint, 0, 128, 0 }, kPlate = { kGreys, 0, kFaceGrain, kGrainPlaster, 150, 5 }, kJoint = { kGreys + 3, 0, kFacePaint, 0, 128, 0 }, kEye = { kFlames + 1, 0, kFaceGlow, 0, 128, 0 };
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x + 8, z + 8.4f, 0, kAlways)) return;
    /* A long body: egg after egg, each over the next one's edge. */
    static const float kBody[6][4] = { { 5.6f, 1.9f, 3.4f, 1.0f }, { 3.8f, 2.6f, 4.4f, 1.0f }, { 1.6f, 3.1f, 5.4f, 0.95f }, { -0.8f, 2.9f, 5.8f, 0.9f }, { -3.0f, 2.2f, 5.0f, 0.8f }, { -5.2f, 1.7f, 4.4f, 1.0f } };      /* where, how wide, how high, how deep */
    for (int i = 0; i < 6; i++) {
        const float w = kBody[i][1], h = kBody[i][2], low = 1.1f;
        const M3dStep egg[] = { { w * 0.7f, low, NULL }, { w, low + (h - low) * 0.35f, &kBelly }, { w * 0.93f, low + (h - low) * 0.62f, &kShell }, { w * 0.66f, low + (h - low) * 0.88f, &kShell }, { w * 0.24f, h, i & 1 ? &kPlate : &kShell }, { 0.02f, h + 0.08f, &kPlate } };
        M3dTurned(&m, 0, kBody[i][0], kBody[i][3], 14, egg, 6, NULL);
    }
    for (int side = -1; side <= 1; side += 2) {
        const float s = (float)side;
        for (int i = 0; i < 4; i++) {
            const float hip[3] = { s * 1.9f, 3, kLeg[i][1] * 0.55f }, knee[3] = { s * kLeg[i][0], 6.8f - (float)i * 0.5f, kLeg[i][1] }, shin[3] = { s * (kLeg[i][0] * 0.35f + kLeg[i][2] * 0.65f), 2.9f, kLeg[i][1] * 0.35f + kLeg[i][3] * 0.65f }, foot[3] = { s * kLeg[i][2], -0.8f, kLeg[i][3] };
            M3dBeam(&m, hip, knee, 0.42f, 0.34f, &kJoint), M3dBeam(&m, knee, shin, 0.40f, 0.26f, &kPlate), M3dBeam(&m, shin, foot, 0.26f, 0.08f, &kJoint);
        }
        const float root[3] = { s * 0.8f, 3.6f, -6.4f }, mid[3] = { s * 1.9f, 4.6f, -8.2f }, tip[3] = { s * 0.8f, 4.0f, -10.0f };
        M3dBeam(&m, root, mid, 0.34f, 0.24f, &kPlate), M3dBeam(&m, mid, tip, 0.24f, 0.04f, &kPlate);
        const M3dStep eye[] = { { 0.1f, 3.2f, NULL }, { 0.34f, 3.5f, &kEye }, { 0.02f, 3.9f, &kEye } };
        M3dTurned(&m, s * 1.1f, -6.3f, 1, 6, eye, 3, NULL);
    }
    M3dMasonEnd(&m);
}

/* The way over a river, as high as the banks beside it: an arch of stone. */
static void Bridge(M3dLand *l, float x, float z)
{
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

/* A figure of the game on the board: a pawn, a rook, a bishop or a queen. */
static void Piece(M3dMason *m, float x, float z, int which, int dark, float up)
{
    static const M3dStuff kOf[2] = { { kSands, 0, kFaceGrain, kGrainPlaster, 158, 6 }, { kBlacks, 0, kFaceGrain, kGrainPlaster, 128, 6 } };
    const M3dStuff *of = &kOf[dark];
    const float tall = which == 0 ? 2.0f : which == 1 ? 2.6f : which == 2 ? 3.1f : 3.7f;
    const M3dStep foot[] = { { 0.72f, up, NULL }, { 0.72f, up + 0.3f, of }, { 0.5f, up + 0.5f, of }, { 0.27f, up + tall * 0.6f, of }, { 0.5f, up + tall * 0.66f, of }, { 0.3f, up + tall * 0.72f, of }, { which == 1 ? 0.52f : 0.42f, up + tall * 0.84f, of }, { which == 1 ? 0.52f : which == 3 ? 0.55f : 0.32f, up + tall * 0.96f, of }, { which == 1 ? 0.36f : 0.02f, up + tall * (which == 1 ? 0.96f : 1.08f), of } };
    M3dTurned(m, x, z, 1, 9, foot, 9, of);
}

static void Chessboard(M3dLand *l, float x, float z)
{
    static const M3dStuff kBoard = { kGreys, kBlacks + 2, kFaceBoard, 0, 165, 1.75f }, kFrame = { kGreys + 2, 0, kFaceGrain, kGrainPaving, 128, 5 };
    static const int8_t kPieces[][4] = { { 0, 7, 1, 1 }, { 3, 7, 3, 1 }, { 6, 7, 2, 1 }, { 1, 6, 0, 1 }, { 4, 6, 0, 1 }, { 5, 5, 0, 1 }, { 7, 0, 1, 0 }, { 4, 0, 3, 0 }, { 2, 0, 2, 0 }, { 6, 1, 0, 0 }, { 3, 2, 0, 0 }, { 0, 1, 0, 0 } };
    float low, high;
    M3dGroundUnder(l, x, z, x + 16, z + 16, &low, &high);
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x + 8, z + 8, 0, kAlways)) return;
    low -= m.up, high -= m.up;
    const M3dStep step[] = { { -0.6f, low - 1, NULL }, { 0, high + 0.7f, &kStone }, { 0, high + 1.3f, &kPale }, { 0.75f, high + 1.35f, &kFrame }, { 0.95f, high + 1.05f, &kFrame } };
    M3dStepped(&m, -8, -8, 8, 8, step, 5, &kBoard);
    for (size_t i = 0; i < sizeof kPieces / sizeof *kPieces; i++) Piece(&m, ((float)kPieces[i][0] - 3.5f) * 1.75f, ((float)kPieces[i][1] - 3.5f) * 1.75f, kPieces[i][2], kPieces[i][3], high + 1.05f);
    M3dMasonEnd(&m);
}

/* A round basin with water in it. */
static void Pool(M3dLand *l, float x, float z)
{
    static const M3dStuff kRim = { kFlames + 3, 0, kFaceGrain, kGrainBlocks, 128, 5 }, kLip = { kBrowns, 0, kFaceGrain, kGrainPaving, 136, 5 }, kWater = { 105, 0, kFaceWater, 0, 128, 0 };
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x + 4, z + 4, 0, kAlways)) return;
    const M3dStep step[] = { { 4.1f, -1.5f, NULL }, { 3.8f, 1.7f, &kRim }, { 2.7f, 1.8f, &kLip }, { 2.6f, 0.9f, &kRim } };
    M3dTurned(&m, 0, 0, 1, 20, step, 4, &kWater);
    M3dMasonEnd(&m);
}

/* The long basins of the palace: a kerb round the tiles of water that lie together. */
static void Basin(M3dLand *l, int tx, int tz)
{
    static const M3dStuff kWater = { 104, 0, kFaceWater, 0, 128, 0 };
    if (!M3dInNobilia((float)(tx * 8), (float)(tz * 8)) || l->tile[tz * kLandTiles + tx - 1] == kBasin || l->tile[(tz - 1) * kLandTiles + tx] == kBasin) return;
    int wide = 1, deep = 1;
    while (wide < 6 && l->tile[tz * kLandTiles + tx + wide] == kBasin) wide++;
    while (deep < 6 && l->tile[(tz + deep) * kLandTiles + tx] == kBasin) deep++;
    if (wide > 5 || deep > 5) return;
    const float w = (float)wide * 4, d = (float)deep * 4;
    M3dMason m;
    if (!M3dMasonBegin(&m, l, (float)(tx * 8) + w, (float)(tz * 8) + d, 0, kAlways)) return;
    const M3dStep step[] = { { 0, -2, NULL }, { 0, 1.5f, &kPale }, { 0.8f, 1.5f, &kPale }, { 0.8f, 1.0f, &kPale } };
    M3dStepped(&m, -w, -d, w, d, step, 4, &kWater);
    M3dMasonEnd(&m);
}

/* On the great square: a figure on its foot. */
static void Statue(M3dLand *l, float x, float z)
{
    static const M3dStuff kBronze = { kPurples, 0, kFaceGrain, kGrainPlaster, 138, 6 }, kPlinth = { kGreys, 0, kFaceGrain, kGrainBlocks, 145, 5 };
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x + 4, z + 4, 0, kAlways)) return;
    const M3dStep foot[] = { { 0.4f, -1, NULL }, { 0.4f, 0.6f, &kPlinth }, { 1.3f, 0.62f, &kPlinth }, { 1.4f, 3.2f, &kPlinth }, { 1.1f, 3.4f, &kPlinth }, { 1.1f, 3.8f, &kPlinth } };
    M3dStepped(&m, -3.5f, -3.5f, 3.5f, 3.5f, foot, 6, &kPlinth);
    const M3dStep body[] = { { 1.15f, 3.8f, NULL }, { 0.95f, 5.2f, &kBronze }, { 0.62f, 6.6f, &kBronze }, { 0.85f, 7.9f, &kBronze }, { 0.8f, 8.5f, &kBronze }, { 0.25f, 8.8f, &kBronze }, { 0.26f, 9.0f, &kBronze }, { 0.46f, 9.4f, &kBronze }, { 0.4f, 9.9f, &kBronze }, { 0.02f, 10.2f, &kBronze } };
    M3dTurned(&m, 0, 0, 0.8f, 10, body, 10, NULL);
    const float a[3] = { 0.75f, 8.2f, 0 }, b[3] = { 1.6f, 9.3f, 0.3f }, c[3] = { 1.5f, 11.0f, 0.4f }, d[3] = { -0.75f, 8.2f, 0 }, e[3] = { -1.2f, 6.9f, 0.5f };
    M3dBeam(&m, a, b, 0.24f, 0.2f, &kBronze), M3dBeam(&m, b, c, 0.2f, 0.12f, &kBronze), M3dBeam(&m, d, e, 0.24f, 0.16f, &kBronze);
    M3dMasonEnd(&m);
}

/* The ship that lies in the cliff above the coast: its stern, a mast, a yard with what is left of its sail. */
static void Ship(M3dLand *l, float x, float z)
{
    static const M3dStuff kHull = { kBrowns + 1, 0, kFaceGrain, kGrainPlanks, 132, 5 }, kDeck = { kBrowns, 0, kFaceGrain, kGrainPlanks, 140, 4 }, kYard = { kReds + 7, 0, kFacePaint, 0, 128, 0 }, kSail = { kGreys, 0, kFaceGrain, kGrainPlaster, 146, 6 }, kIn = { kBlacks, kYellow, kFacePane, 0, 128, 0 };
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x + 8.4f, z + 7, 0.05f, kAlways)) return;
    /* Its outline, bow to the south. */
    static const M3dWay kDeckOf[8] = { { -4.2f, -6.5f }, { 4.2f, -6.5f }, { 4.9f, -2.5f }, { 4.4f, 2.0f }, { 2.4f, 5.2f }, { 0, 6.8f }, { -2.4f, 5.2f }, { -4.6f, 0 } };
    M3dWay low[8], mid[8], in[8];
    for (int i = 0; i < 8; i++) low[i] = (M3dWay){ kDeckOf[i].x * 0.45f, kDeckOf[i].z * 0.8f }, mid[i] = (M3dWay){ kDeckOf[i].x * 0.86f, kDeckOf[i].z * 0.92f }, in[i] = (M3dWay){ kDeckOf[i].x * 0.9f, kDeckOf[i].z * 0.93f };
    M3dRing(&m, low, -1.5f, mid, 1.4f, 8, &kHull), M3dRing(&m, mid, 1.4f, kDeckOf, 4.6f, 8, &kHull), M3dRing(&m, kDeckOf, 4.6f, in, 4.6f, 8, &kDeck), M3dRing(&m, in, 4.6f, in, 3.7f, 8, &kHull), M3dLid(&m, in, 3.7f, 8, &kDeck);
    M3dBox(&m, -3.6f, -6.2f, 3.6f, -2.4f, 3.6f, 6.6f, &kHull, &kDeck), M3dBox(&m, -0.5f, -2.45f, 0.5f, -2.3f, 3.7f, 5.4f, &kIn, &kIn);
    const float foot[3] = { 0, 3.5f, -0.8f }, top[3] = { 0.5f, 13.5f, -1.4f }, l0[3] = { -7.6f, 10.2f, -1.0f }, r0[3] = { 8.0f, 10.8f, -1.6f }, bow[3] = { 0, 4.4f, 6.2f }, spar[3] = { 0.3f, 6.4f, 11.0f };
    M3dBeam(&m, foot, top, 0.36f, 0.2f, &kHull), M3dBeam(&m, l0, r0, 0.24f, 0.2f, &kYard), M3dBeam(&m, bow, spar, 0.26f, 0.12f, &kHull);
    const float a[3] = { -5.6f, 10.1f, -0.75f }, b[3] = { 1.6f, 10.4f, -1.0f }, c[3] = { 0.9f, 6.2f, 0.4f }, d[3] = { -4.4f, 7.4f, 0.3f };
    M3dFourSided(&m, a, b, c, d, &kSail), M3dFourSided(&m, b, a, d, c, &kSail);
    M3dMasonEnd(&m);
}

/* A place to land: stones round a fire. The flame itself is drawn anew every picture. */
static void FirePit(M3dLand *l, float x, float z)
{
    static const M3dStuff kLog = { kBrowns + 6, 0, kFaceGrain, kGrainPlanks, 128, 4 }, kBoulder = { kGreys + 2, 0, kFaceGrain, kGrainRock, 134, 5 };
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
    l->marks = l->faces = l->mark_dots = l->mark_triangles = 0;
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
        case kBug: Bug(l, x, z); break;
        case kBridge: Bridge(l, x, z); break;
        case kPool: Pool(l, x, z); break;
        case kFirePit: FirePit(l, x, z); break;
        case kShip: Ship(l, x, z); break;
        case kStatue: Statue(l, x, z); break;
        case kBasin: Basin(l, tx, tz); break;
        case kChess: if (tx && tz && l->tile[i - 1] != kChess && l->tile[i - kLandTiles] != kChess) Chessboard(l, x, z); break;
        case 0x68: case 0x69: case 0x70: case 0x71: case 0x77: M3dTown(l, t, tx, tz); break;
        default: break;
        }
    }
}
