/*
 * 3D maps, the flights: what people built (docs/renderer/flight.md, *Landmarks*). The map has six little pictures of roofs, and uses them for the huts
 * of the jungle, the houses below the castles, and the market of Nobilia alike; here each country builds as in its rooms, on the places and in the
 * direction the pictures have, with the rooms' own walls, roofs, windows and cloths.
 */
#include "soe_maps3d_mason.h"

#include <math.h>

#include "soe_maps3d_model.h"

typedef enum { kIvor, kEbon, kVillage, kMarket, kShipyard, kHorace } Place;

int M3dInNobilia(float x, float z) { return x > 760 && x < 910 && z > 200 && z < 312; }
static Place PlaceOf(float x, float z) { return M3dInNobilia(x, z) ? kMarket : x < 470 && z < 500 ? x < 320 ? kIvor : kEbon : z < 480 ? kVillage : x > 600 ? kShipyard : kHorace; }

static const M3dStuff kDoor = kOpening, kGlow = kGlowing(kYellow + 1), kIron = kPainted(kBlacks + 1, 128), kGold = kPainted(kYellow + 1, 128), kPole = kPainted(kGreys + 4, 128), kBoards = kMadeOf(kCutBoards, 122, 14), kPink = kMadeOf(kCutPink, 128, 12), kKerb = kMadeOf(kCutKerb, 128, 14);

static float Dice(const M3dMason *m, int salt)
{
    uint32_t h = (uint32_t)(int)m->x * 0x8DA6B343u ^ (uint32_t)(int)m->z * 0xD8163841u ^ (uint32_t)salt * 0xCB1AB31Fu;
    h = (h ^ h >> 13) * 0x5BD1E995u;
    return (float)((h ^ h >> 15) & 0xFFFF) / 65535.0f;
}

/* ---- small ones, x along their ridge, south their front ---- */

static void Post(M3dMason *m, float x, float z, float low, float top, float thick, const M3dStuff *of)
{
    const float a[3] = { x, low, z }, b[3] = { x, top, z };
    M3dBeam(m, a, b, thick, thick, of);
}

static void Flag(M3dMason *m, float x, float up, float z, float tall, int colour)
{
    const M3dStuff cloth = kPainted((uint8_t)colour, 140);
    Post(m, x, z, up, up + tall, 0.07f, &kPole);
    const float a[3] = { x, up + tall, z }, b[3] = { x + tall * 0.62f, up + tall * 0.86f, z + 0.35f }, c[3] = { x + tall * 0.60f, up + tall * 0.60f, z + 0.35f }, d[3] = { x, up + tall * 0.55f, z };
    M3dFourSided(m, a, b, c, d, &cloth), M3dFourSided(m, b, a, d, c, &cloth);
}

/* The town below the dark castle: the room's house, its front and the slope of its roof with the dormers one picture, on both sides. */
static void Timbered(M3dMason *m)
{
    static const M3dStuff kBeams = kMadeOf(kCutTimber, 128, 24), kFoot = kMadeOf(kCutWallEbon, 116, 16);
    const float w = 3.3f + 0.4f * Dice(m, 1), d = 1.9f, eaves = 1.7f, ridge = 3.9f, over = 0.35f;
    M3dBox(m, -w - 0.1f, -d - 0.1f, w + 0.1f, d + 0.1f, -1.5f, 0.12f, &kFoot, &kFoot);
    for (int side = -1; side <= 1; side += 2) {
        const float s = (float)side, x0 = -w * s, x1 = w * s, z = d * s, e = (d + over) * s;
        const float roof[4] = { 0, 0, 352, 112 }, wall[4] = { 0, 112, 352, 76 };
        const float a[3] = { x0 * 1.06f, ridge, 0 }, b[3] = { x1 * 1.06f, ridge, 0 }, c[3] = { x1 * 1.06f, eaves - 0.2f, e }, g[3] = { x0 * 1.06f, eaves - 0.2f, e }, h[3] = { x0, eaves, z }, i[3] = { x1, eaves, z }, j[3] = { x1, 0, z }, k[3] = { x0, 0, z };
        M3dPictured(m, kCutHouse, a, b, c, g, roof, 128, 0), M3dPictured(m, kCutHouse, h, i, j, k, wall, 128, 0);
        /* The roof from below, and the end of the house. */
        M3dFourSided(m, b, a, g, c, &kBeams);
        const float ex = s * w, p[3] = { ex, ridge - 0.05f, 0 }, q[3] = { ex, eaves, -z }, r[3] = { ex, eaves, z }, t[3] = { ex, 0, -z }, u[3] = { ex, 0, z };
        M3dThreeSided(m, p, q, r, &kBeams), M3dFourSided(m, r, q, t, u, &kBeams);
        /* Two of its windows have a light at night. */
        for (int n = 0; n < 2; n++) { const float cx = (n ? 0.53f : -0.55f) * w, half = 0.2f, part[4] = { 144 - 1080 + 1024 + 6, 128, 20, 34 }; const float o[4][3] = { { (cx - half) * s, 1.35f, z + 0.02f * s }, { (cx + half) * s, 1.35f, z + 0.02f * s }, { (cx + half) * s, 0.65f, z + 0.02f * s }, { (cx - half) * s, 0.65f, z + 0.02f * s } }; M3dPictured(m, kCutHouse, o[0], o[1], o[2], o[3], part, 128, 1); }
    }
    static const M3dStuff kChimney = kMadeOf(kCutWallEbon, 128, 16);
    M3dBox(m, w * 0.45f, -0.95f, w * 0.45f + 0.6f, -0.35f, eaves, ridge + 0.9f, &kChimney, &kIron);
}

/* The town of the light castle: pale stone under orange tiles. */
static void Tiled(M3dMason *m)
{
    static const M3dStuff kWall = kMadeOf(kCutWallIvor, 144, 14), kTiles = kMadeOf(kCutRoofOrange, 136, 13), kFoot = kMadeOf(kCutCobble, 118, 14);
    const float w = 2.6f + 0.4f * Dice(m, 1), d = 1.75f, h = 2.1f + 0.4f * Dice(m, 2);
    M3dBox(m, -w - 0.12f, -d - 0.12f, w + 0.12f, d + 0.12f, -1.5f, 0.15f, &kFoot, &kFoot);
    M3dGable(m, -w, -d, w, d, 0.15f, h, h + 1.9f, 0.45f, &kWall, &kTiles);
    for (int side = -1; side <= 1; side += 2) {
        const float s = (float)side, z = s * (d + 0.03f), x = s * (w + 0.03f);
        for (int i = -1; i <= 1; i += 2) { const float at = (float)i * w * 0.62f; M3dPictureOn(m, kCutWindow, at - 0.42f * s, z, at + 0.42f * s, z, 0.85f, 1.7f, 128, 1); }
        M3dPictureOn(m, kCutWindow, x, 0.42f * s, x, -0.42f * s, 1.3f, 2.15f, 128, 1);
    }
    M3dBox(m, -0.4f, d - 0.02f, 0.4f, d + 0.08f, 0.1f, 1.4f, &kDoor, &kDoor);
    M3dBox(m, w * 0.45f, -0.95f, w * 0.45f + 0.7f, -0.25f, h, h + 2.4f, &kWall, &kIron);
}

/* The round hut of the village: a wall of clay with leaves on it, a brim of dark straw, a cap of light one, a frame of bones round the door. */
static void Hut(M3dMason *m)
{
    static const M3dStuff kClay = kMadeOf(kCutHutWall, 128, 18), kRim = kMadeOf(kCutThatchRim, 124, 18), kThatch = kMadeOf(kCutStraw, 138, 18);
    const float r = 1.0f + 0.12f * Dice(m, 1), tall = 1 + 0.12f * Dice(m, 2);
    const M3dStep wall[] = { { 2.45f * r, -1.5f, NULL }, { 2.35f * r, 1.9f, &kClay } };
    const M3dStep cap[] = { { 2.3f * r, 1.75f, NULL }, { 2.75f * r, 1.45f, &kRim }, { 2.95f * r, 2.05f, &kRim }, { 2.85f * r, 2.55f, &kThatch }, { 2.35f * r, 3.25f * tall, &kThatch }, { 1.55f * r, 3.95f * tall, &kThatch }, { 0.75f * r, 4.4f * tall, &kThatch }, { 0.03f, 4.6f * tall, &kThatch } };
    M3dTurned(m, 0, 0, 1, 14, wall, 2, NULL), M3dTurned(m, 0, 0, 1, 16, cap, 8, NULL);
    const float z = 2.42f * r;
    M3dPictureOn(m, kCutHutDoor, -0.82f, z + 0.05f, 0.82f, z + 0.05f, -0.3f, 1.75f, 128, 0);
    const float a[3] = { -0.82f, 1.75f, z + 0.05f }, b[3] = { 0.82f, 1.75f, z + 0.05f }, c[3] = { 0.82f, 1.6f, z - 0.5f }, d[3] = { -0.82f, 1.6f, z - 0.5f };
    M3dFourSided(m, d, c, b, a, &kRim);
    for (int side = -1; side <= 1; side += 2) { const float x = 0.82f * (float)side, e[3] = { x, 1.75f, z + 0.05f }, f[3] = { x, 1.75f, z - 0.7f }, g[3] = { x, -0.5f, z - 0.7f }, h[3] = { x, -0.5f, z + 0.05f }; if (side > 0) M3dFourSided(m, e, f, g, h, &kClay); else M3dFourSided(m, f, e, h, g, &kClay); }
}

/* A stall of the market: four posts, a cloth that falls to the front and sags between them, a counter with a cloth of leaves before it. */
static void Stall(M3dMason *m, M3dCut cloth)
{
    static const M3dStuff kFront = kMadeOf(kCutAwningLeaf, 118, 16);
    const M3dStuff awning = kMadeOf((uint8_t)cloth, 134, 14);
    const float w = 2.6f, d = 1.5f, back = 3.3f, front = 2.45f;
    for (int i = 0; i < 4; i++) Post(m, i & 1 ? w - 0.15f : 0.15f - w, i & 2 ? d - 0.1f : 0.1f - d, -0.5f, i & 2 ? front : back, 0.11f, &kBoards);
    enum { kFolds = 4 };
    for (int i = 0; i < kFolds; i++) {
        const float x0 = -w - 0.2f + (2 * w + 0.4f) * (float)i / kFolds, x1 = -w - 0.2f + (2 * w + 0.4f) * (float)(i + 1) / kFolds;
#define Sag(k) (0.26f * sinf((float)(k) * 3.1416f / kFolds))
        const float a[3] = { x0, back + 0.1f - Sag(i), -d - 0.25f }, b[3] = { x1, back + 0.1f - Sag(i + 1), -d - 0.25f }, c[3] = { x1, front + 0.05f - Sag(i + 1), d + 0.5f }, e[3] = { x0, front + 0.05f - Sag(i), d + 0.5f };
        const float g[3] = { x1, c[1] - 0.45f, d + 0.55f }, h[3] = { x0, e[1] - 0.45f, d + 0.55f };
#undef Sag
        M3dFourSided(m, a, b, c, e, &awning), M3dFourSided(m, b, a, e, c, &awning), M3dFourSided(m, e, c, g, h, &awning), M3dFourSided(m, c, e, h, g, &awning);
    }
    M3dBox(m, -w + 0.2f, d - 0.7f, w - 0.2f, d + 0.1f, -0.5f, 1.05f, cloth == kCutAwningLeaf ? &kBoards : &kFront, &kBoards);
    static const uint8_t kGoods[] = { kSands, kGreens + 2, kReds + 3, kSands + 2, kYellow, kBrowns + 2, kPurples + 1, kBlues + 1 };
    for (int i = 0; i < 6; i++) {
        const M3dStuff ware = kPainted(kGoods[(int)(Dice(m, 30 + i) * 7.9f)], 118);
        const float x = -w + 0.65f + (float)i * 0.72f, r = 0.15f + 0.07f * Dice(m, 40 + i);
        const M3dStep heap[] = { { r * 1.2f, 1.05f, NULL }, { r * 1.25f, 1.05f + r, &ware }, { 0.02f, 1.05f + r * 2.1f, &ware } };
        M3dTurned(m, x, d - 0.3f, 1, 6, heap, 3, NULL);
    }
    /* Crates and baskets lie about. */
    static const M3dStuff kCrate = kMadeOf(kCutCrate, 118, 28), kBasket = kMadeOf(kCutThatchRim, 150, 24), kGreen = kPainted(kGreens + 3, 128);
    if (Dice(m, 3) > 0.45f) M3dBox(m, w + 0.5f, -0.4f, w + 1.4f, 0.5f, -0.4f, 0.9f, &kCrate, &kCrate);
    if (Dice(m, 4) > 0.35f) for (int i = 0; i < 2; i++) { const M3dStep b[] = { { 0.38f, -0.4f, NULL }, { 0.52f, 0.6f, &kBasket }, { 0.42f, 0.62f, &kGreen } }; M3dTurned(m, -w - 0.8f, -0.6f + (float)i * 1.15f, 1, 9, b, 3, &kGreen); }
}

/* The houses along the market's wall: grey plaster, beam ends, a flat gable of golden tiles. */
static void Townhouse(M3dMason *m)
{
    static const M3dStuff kWall = kMadeOf(kCutPlaster, 140, 14), kTiles = kMadeOf(kCutRoofGold, 134, 13);
    const float w = 2.7f, d = 1.8f, h = 2.7f + 0.5f * Dice(m, 2);
    M3dGable(m, -w, -d, w, d, -1.2f, h, h + 1.25f, 0.45f, &kWall, &kTiles);
    M3dBox(m, -0.5f, d - 0.02f, 0.5f, d + 0.1f, -0.2f, 1.6f, &kDoor, &kBoards);
    for (int i = 0; i < 5; i++) { const float x = -w + 0.5f + (float)i * (2 * w - 1) / 4; M3dBox(m, x - 0.1f, d, x + 0.1f, d + 0.3f, h - 0.55f, h - 0.35f, &kBoards, &kBoards); }
}

/* Where Horace camps: a cloth on four poles, higher at the back, hides on the ground before it. */
static void Camp(M3dMason *m, M3dCut cloth)
{
    static const M3dStuff kHide = kPainted(kSands + 4, 112);
    const M3dStuff sheet = kMadeOf((uint8_t)cloth, 126, 14);
    const float w = 2.4f, d = 1.7f, back = 3.0f, front = 2.0f;
    for (int i = 0; i < 4; i++) Post(m, i & 1 ? w : -w, i & 2 ? d : -d, -0.5f, i & 2 ? front : back, 0.1f, &kBoards);
    const float a[3] = { -w, back, -d }, b[3] = { w, back, -d }, mid0[3] = { -w, 2.15f, 0 }, mid1[3] = { w, 2.15f, 0 }, c[3] = { w, front, d }, e[3] = { -w, front, d };
    M3dFourSided(m, a, b, mid1, mid0, &sheet), M3dFourSided(m, b, a, mid0, mid1, &sheet), M3dFourSided(m, mid0, mid1, c, e, &sheet), M3dFourSided(m, mid1, mid0, e, c, &sheet);
    M3dWay hide[8];
    for (int i = 0; i < 8; i++) { const float t = (float)i * 0.7854f, r = 0.8f + 0.5f * Dice(m, 60 + i); hide[i] = (M3dWay){ 0.6f + cosf(t) * r, 3.4f + sinf(t) * r * 0.7f }; }
    M3dLid(m, hide, 0.1f, 8, &kHide);
}

void M3dTown(M3dLand *l, int tile, int tx, int tz)
{
    /* Where in its tile the picture of the roof is, and which way it lies. */
    const int red = tile == 0x68, small = tile == 0x69, orange = tile == 0x71;
    const float x = (float)(tx * 8) + (small ? 5.0f : 4.2f), z = (float)(tz * 8) + (small ? 3.4f : 4.2f);
    const Place at = PlaceOf(x, z);
    if (at == kShipyard) return;                /* they live in the cliff: soe_maps3d_homes.c */
    /* The rooms build square to each other: the stalls stand in rows, everything else leans a little the way its picture does. */
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x, z, at == kMarket || red ? 0 : orange ? 0.30f : -0.28f, kAlways)) return;
    switch (at) {
    case kIvor: Tiled(&m); break;
    case kEbon: Timbered(&m); break;
    case kVillage: Hut(&m); break;
    case kHorace: Camp(&m, orange ? kCutAwningWhite : kCutAwningPlum); break;
    default: if (orange) Townhouse(&m); else Stall(&m, red ? kCutAwningPlum : small ? kCutAwningLeaf : kCutAwningWhite);
    }
    M3dMasonEnd(&m);
    if (small && at != kMarket) M3dCardAt(l, at == kVillage ? kCutFernBush : at == kIvor ? kCutShrub2 : kCutRound, x - 3.9f, m.up - 0.1f, z + 1.4f, at == kIvor ? 2.4f : 3.6f);
}

/* ---- the castles ---- */

typedef struct Build { M3dStuff wall, coping, walk, roof, column; } Build;
static const Build kBuild[2] = {
    { kMadeOf(kCutWallIvor, 140, 12), kMadeOf(kCutTopPyramid, 126, 12), kMadeOf(kCutCobble, 118, 10), kMadeOf(kCutRoofOrange, 136, 11), kMadeOf(kCutWallPalace, 158, 12) },
    { kMadeOf(kCutWallEbon, 116, 12), kMadeOf(kCutWallTown, 128, 12), kMadeOf(kCutWallEbon, 98, 10), kMadeOf(kCutRoofBrown, 112, 11), kMadeOf(kCutWallEbon, 92, 14) },
};

/* Eight windows round a tower. */
static void Lookouts(M3dMason *m, float x, float z, float r, float low, int n)
{
    for (int i = 0; i < n; i++) {
        const float a = ((float)i + 0.5f) * 6.2831853f / (float)n, c = cosf(a), s = sinf(a), w = 0.40f, at = low + (float)(i & 1) * 2.1f, o = r + 0.06f;
        M3dPictureOn(m, kCutWindow, x + c * o + s * w, z + s * o - c * w, x + c * o - s * w, z + s * o + c * w, at, at + 0.95f, 128, 1);
    }
}

static void Turret(M3dMason *m, float x, float z, float r, float low, float top, float tip, const Build *b)
{
    const M3dStep step[] = { { r * 1.12f, low, NULL }, { r, low + 1.6f, &b->wall }, { r, top - 1.2f, &b->wall }, { r * 1.26f, top - 0.4f, &b->coping }, { r * 1.26f, top + 0.5f, &b->wall }, { r * 1.42f, top + 0.3f, &b->coping }, { r * 0.78f, top + (tip - top) * 0.42f, &b->roof }, { 0.05f, tip, &b->roof } };
    M3dTurned(m, x, z, 1, 14, step, 8, NULL);
    const M3dStep ball[] = { { 0.05f, tip - 0.3f, NULL }, { 0.17f, tip, &kGold }, { 0.02f, tip + 0.7f, &kGold } };
    M3dTurned(m, x, z, 1, 5, ball, 3, NULL);
    Lookouts(m, x, z, r, low + (top - low) * 0.5f, 6);
}

/* A row of windows on each of the four walls of a block round the middle. */
static void Windows(M3dMason *m, float w, float d, float low, float step)
{
    for (int side = -1; side <= 1; side += 2) {
        const float s = (float)side;
        for (float t = -w + step; t < w - step * 0.5f; t += step) M3dPictureOn(m, kCutWindow, t - 0.5f * s, s * (d + 0.04f), t + 0.5f * s, s * (d + 0.04f), low, low + 1.05f, 128, 1);
        for (float t = -d + step; t < d - step * 0.5f; t += step) M3dPictureOn(m, kCutWindow, s * (w + 0.04f), t + 0.5f * s, s * (w + 0.04f), t - 0.5f * s, low, low + 1.05f, 128, 1);
    }
}

/* Around the middle; w, d: half its size. Ivor: pale walls, bundles of columns, orange roofs, the front with the rose window. Ebon: dark walls and
 * roofs, and before it the gate with the gargoyles, the room's own model. */
static void Castle(M3dMason *m, float w, float d, float high, int dark)
{
    const Build *b = &kBuild[dark];
    const float in = w * 0.46f, top = high + (dark ? 8.0f : 9.5f), tower = high + (dark ? 14.5f : 17.0f);
    const M3dStep body[] = { { 0.2f, -1.5f, NULL }, { 1.3f, high + 2.4f, &b->wall }, { 1.4f, top - 1.0f, &b->wall }, { 0.9f, top - 0.2f, &b->coping }, { 0.9f, top + 0.3f, &b->coping } };
    M3dStepped(m, -w, -d, w, d, body, 5, &b->walk);
    M3dTeeth(m, 0.9f - w, 0.9f - d, w - 0.9f, d - 0.9f, top + 0.3f, 1, &b->coping);
    Windows(m, w - 1.36f, d - 1.36f, high + 4.6f, 3.1f);
    /* Half columns between them, as high as the wall. */
    for (int side = -1; side <= 1; side += 2) for (int k = 0; k < 6; k++) {
        const float s = (float)side, t = ((float)k - 2.5f) * 3.1f;
        const M3dStep half[] = { { 0.62f, -1.5f, NULL }, { 0.42f, high + 1.2f, &b->column }, { 0.42f, top - 1.1f, &b->column }, { 0.7f, top - 0.5f, &b->coping } };
        M3dTurned(m, t, s * (d - 1.35f), 0.8f, 8, half, 4, NULL), M3dTurned(m, s * (w - 1.35f), t, 1, 8, half, 4, NULL);
    }
    for (int i = 0; i < 4; i++) Turret(m, (i & 1 ? 1.0f : -1.0f) * (w - 1.7f), (i & 2 ? 1.0f : -1.0f) * (d - 1.7f), 1.9f, -1.5f, high + (dark ? 11.5f : 13.5f), high + (dark ? 17.0f : 20.0f), b);
    const M3dStep upper[] = { { 0, top, NULL }, { 0, tower - 1.1f, &b->wall }, { -0.55f, tower - 0.2f, &b->coping }, { -0.55f, tower + 0.3f, &b->coping } };
    M3dStepped(m, -in, -in, in, in, upper, 4, &b->walk);
    M3dTeeth(m, -in - 0.55f, -in - 0.55f, in + 0.55f, in + 0.55f, tower + 0.3f, 1, &b->coping);
    Windows(m, in, in, top + 2.6f, 2.6f);
    if (dark) {
        const M3dLoan gate = M3dBorrow(m, kCutGateEbon, 160, 200 - (d + 1) * 24, -(high - 0.5f) * 24, 24, 128);
        M3dLoanFaces(&gate, (M3dSpan){ 0, 60, 320, 300 }, 1);
        return;
    }
    /* The front with the rose window, and the bridge to it. */
    M3dBox(m, -3.0f, d - 1.6f, 3.0f, d + 0.6f, -1.5f, high + 9.2f, &b->wall, &b->walk), M3dTeeth(m, -3.0f, d - 1.6f, 3.0f, d + 0.6f, high + 9.2f, 1, &b->coping);
    M3dPictureOn(m, kCutIvorFront, -2.6f, d + 0.65f, 2.6f, d + 0.65f, high - 0.1f, high + 8.1f, 128, 0);
    for (int side = -1; side <= 1; side += 2) M3dBox(m, (float)side * 3.3f - 0.16f, d + 0.5f, (float)side * 3.3f + 0.16f, d + 0.8f, high + 2.5f, high + 3.1f, &kGlow, &kGlow);
    Flag(m, 0, tower + 0.3f, 0, 5.5f, kReds + 6);
}

/* ---- palace and temple ---- */

/* The palace of Nobilia: two storeys of columns between carved friezes, golden doors; the same on its back, and its sides plain. */
static void Palace(M3dMason *m, float w, float high)
{
    static const M3dStuff kWall = kMadeOf(kCutWallPalace, 128, 13);
    const float per = 608 / (w * 2 - 2), up = 282 / per, x = w - 1, z = 5.0f, foot = high + 1.4f;
    const M3dStep steps[] = { { 0, -1.5f, NULL }, { 0, high + 0.45f, &kKerb }, { 0.55f, high + 0.45f, &kPink }, { 0.55f, high + 0.9f, &kKerb }, { 1.1f, high + 0.9f, &kPink }, { 1.1f, foot, &kKerb } };
    M3dStepped(m, -w - 0.6f, -z - 3.4f, w + 0.6f, z + 3.4f, steps, 6, &kPink);
    M3dBox(m, -x, -z, x, z, foot, foot + up, &kWall, &kPink);
    M3dPictureOn(m, kCutPalace, -x, z + 0.06f, x, z + 0.06f, foot, foot + up, 128, 0), M3dPictureOn(m, kCutPalace, x, -z - 0.06f, -x, -z - 0.06f, foot, foot + up, 128, 0);
    const M3dStep crest[] = { { -0.25f, foot + up - 0.35f, NULL }, { -0.25f, foot + up + 0.25f, &kGold }, { 0.4f, foot + up + 0.25f, &kKerb }, { 0.4f, foot + up, &kKerb } };
    M3dStepped(m, -x, -z, x, z, crest, 4, NULL);
    /* Its columns stand before the wall. */
    static const float kAt[] = { 16, 64, 192, 240, 368, 416, 544, 592 };
    for (int side = -1; side <= 1; side += 2) for (int i = 0; i < 8; i++) for (int k = 0; k < 2; k++) {
        static const M3dStuff kMarble = kMadeOf(kCutColumnGrey, 128, 28);
        const float s = (float)side, px = -x + kAt[i] / per, pz = s * (z + 0.62f), low = foot + (k ? up * 0.47f : 0), tall = up * 0.35f;
        const M3dStep column[] = { { 0.52f, low, NULL }, { 0.52f, low + 0.3f, &kMarble }, { 0.34f, low + 0.42f, &kMarble }, { 0.30f, low + tall - 0.7f, &kMarble }, { 0.55f, low + tall - 0.35f, &kMarble }, { 0.55f, low + tall, &kMarble } };
        M3dTurned(m, px, pz, 1, 8, column, 6, NULL);
    }
    for (int side = -1; side <= 1; side += 2) { const float s = (float)side; M3dBox(m, -x - 0.2f, M3dLeast(s * z, s * (z + 1.2f)), x + 0.2f, M3dMost(s * z, s * (z + 1.2f)), foot + up * 0.355f, foot + up * 0.47f, &kKerb, &kPink), M3dBox(m, -x - 0.2f, M3dLeast(s * z, s * (z + 1.2f)), x + 0.2f, M3dMost(s * z, s * (z + 1.2f)), foot + up * 0.825f, foot + up * 0.94f, &kKerb, &kPink); }
}

/* Beside it: a colonnade on a step. */
static void Colonnade(M3dLand *l, M3dMason *m, float w, float d, float high)
{
    const M3dStep steps[] = { { 0.2f, -1.5f, NULL }, { 0.2f, high + 0.5f, &kKerb }, { 0.8f, high + 0.5f, &kPink }, { 0.8f, high + 1.0f, &kKerb } };
    M3dStepped(m, -w, -d, w, d, steps, 4, &kPink);
    static const M3dStuff kWall = kMadeOf(kCutWallPalace, 128, 13);
    M3dBox(m, -w + 1, -d + 1.2f, w - 1, -d + 2.4f, high + 1, high + 6.4f, &kWall, &kKerb);
    for (int i = 0; i < 6; i++) M3dCardAt(l, kCutColumnGrey, m->x + ((float)i - 2.5f) * (w * 2 - 3) / 5, m->up + high + 1, m->z - d + 4.0f, 1.5f);
}

/* The Halls of Collosia: the room's own flights of steps, blocks and banisters, a temple cut off by the cliff behind them; its columns and carriers stand up. */
static void Halls(M3dLand *l, M3dMason *m, float high)
{
    static const M3dStuff kWall = kMadeOf(kCutGreyRock, 128, 10), kFlat = kMadeOf(kCutPaving, 124, 10), kBlack = kMadeOf(kCutWallEbon, 84, 14), kFrieze = kMadeOf(kCutKerb, 122, 14);
    const float per = 34, up = -high * per;
    const M3dLoan b = M3dBorrow(m, kCutHalls, 528, 60, up, per, 128);
#define X(x) (((x) - 528) / per)
#define Z(z) (((z) - 60) / per)
#define U(h) ((h) / per + high)
    const M3dStep foot[] = { { 0, -2, NULL }, { 0, U(0) + 0.02f, &kFlat } };
    M3dStepped(m, X(80), Z(-290), X(976), Z(318), foot, 2, NULL);
    M3dLoanShapes(&b, (M3dSpan){ 80, 40, 976, 330 });
    /* The house behind the columns, with the terraces going round it. */
    M3dBox(m, X(105), Z(-280), X(951), Z(62), U(0) - 1, U(32), &kFlat, &kFlat), M3dBox(m, X(160), Z(-262), X(896), Z(66), U(30), U(64), &kFlat, &kFlat);
    M3dBox(m, X(200), Z(-230), X(856), Z(126), U(60), U(168), &kWall, &kFlat);
    M3dBox(m, X(180), Z(-246), X(876), Z(190), U(168), U(196), &kFrieze, &kFlat), M3dBox(m, X(224), Z(-206), X(832), Z(150), U(196), U(214), &kWall, &kFlat);
    for (int side = -1; side <= 1; side += 2) { const float x = (float)side * (X(864) - X(528)); const M3dStep column[] = { { 0.62f, U(126), NULL }, { 0.62f, U(138), &kBlack }, { 0.42f, U(142), &kBlack }, { 0.38f, U(196), &kBlack }, { 0.85f, U(198), &kFrieze } }; M3dTurned(m, x, Z(212), 1, 10, column, 5, NULL); M3dBox(m, x - 1.0f, Z(178), x + 1.0f, Z(248), U(197), U(232), &kFrieze, &kFrieze); }
    M3dBox(m, X(490), Z(120), X(566), Z(130), U(64), U(134), &kDoor, &kFrieze);
#undef X
#undef Z
#undef U
#define Card(cut, px, pz, h, wide) M3dCardAt(l, cut, m->x + ((px) - 528) / per, m->up + high + (h) / per, m->z + ((pz) - 60) / per, (wide) / per)
    static const int16_t kRow[] = { 256, 352, 448, 480, 576, 608, 656, 704, 752, 800, 304, 400 };
    for (size_t i = 0; i < sizeof kRow / sizeof *kRow; i++) Card(kCutColumn, (float)kRow[i], 168, 64, 34.0f);
    for (int i = 0; i < 4; i++) Card(kCutCarrier, i & 1 ? 656.0f : 400.0f, i & 2 ? 328.0f : 208.0f, i & 2 ? 12.0f : 60.0f, 34.0f);
    static const int16_t kFree[][2] = { { 176, 485 }, { 400, 485 }, { 880, 485 }, { 32, 290 }, { 1024, 306 } };
    for (int i = 0; i < 5; i++) M3dCardAt(l, kCutColumn, m->x + ((float)kFree[i][0] - 528) / per, M3dLandUp(l->up, m->x + ((float)kFree[i][0] - 528) / per, m->z + ((float)kFree[i][1] - 60) / per), m->z + ((float)kFree[i][1] - 60) / per, 1.05f);
#undef Card
}

/* Is a round tower within three tiles? Then the stepped roof is a castle's keep. */
static int IsCastle(const M3dLand *l, int tx, int tz)
{
    for (int z = -3; z <= 5; z++) for (int x = -3; x <= 5; x++) if (l->tile[((tz + z) & (kLandTiles - 1)) * kLandTiles + ((tx + x) & (kLandTiles - 1))] == 0x07) return 1;
    return 0;
}

void M3dKeep(M3dLand *l, int tx, int tz)
{
    int wide = 1, deep = 1;
    while (wide < 4 && l->tile[tz * kLandTiles + ((tx + wide) & (kLandTiles - 1))] != 0x2A) wide++;
    while (deep < 4 && l->tile[((tz + deep) & (kLandTiles - 1)) * kLandTiles + tx] != 0x38) deep++;
    const float w = (float)(wide + 1) * 4, d = (float)(deep + 1) * 4, x = (float)(tx * 8) + w, z = (float)(tz * 8) + d;
    float low, high;
    M3dGroundUnder(l, x - w, z - d, x + w, z + d, &low, &high);
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x, z, 0, kAlways)) return;
    high = M3dLeast(high - m.up, 3);
    if (IsCastle(l, tx, tz)) Castle(&m, w, d, high, x > 320);
    else if (!M3dInNobilia(x, z)) Halls(l, &m, high);
    else if (wide > 1) Palace(&m, w, high);
    else Colonnade(l, &m, w, d, high);
    M3dMasonEnd(&m);
}

/* ---- the arena, drawn over 4 x 3 tiles ---- */

void M3dArena(M3dLand *l, float x, float z)
{
    enum { kSides = 36, kLamps = 18 };
    static const M3dStuff kOuter = kMadeOf(kCutWallNobilia, 134, 12), kSeat = kMadeOf(kCutCrowd, 150, 12), kRiser = kMadeOf(kCutCrowd, 118, 12), kInner = kMadeOf(kCutArenaWall, 118, 12), kFloor = kMadeOf(kCutArena, 128, 9), kIn = kOpening;
    const float cx = x + 16.2f, cz = z + 12, wide = 13.8f, deep = 9.8f / 13.8f;
    float low, high;
    M3dGroundUnder(l, x + 3, z + 3, x + 29, z + 21, &low, &high);
    M3dMason m;
    if (!M3dMasonBegin(&m, l, cx, cz, 0, kAlways)) return;
    high = M3dLeast(high - m.up, 2.5f);
    const M3dStep step[] = {
        { wide, -1.5f, NULL }, { wide, high + 7.6f, &kOuter }, { wide + 0.4f, high + 7.9f, &kKerb }, { wide + 0.4f, high + 8.5f, &kKerb }, { wide - 0.5f, high + 8.5f, &kKerb }, { wide - 0.5f, high + 7.6f, &kKerb }, { wide - 1.9f, high + 7.6f, &kPink },
        { wide - 1.9f, high + 6.6f, &kRiser }, { wide - 2.8f, high + 6.6f, &kSeat }, { wide - 2.8f, high + 5.6f, &kRiser }, { wide - 3.7f, high + 5.6f, &kSeat }, { wide - 3.7f, high + 4.6f, &kRiser }, { wide - 4.6f, high + 4.6f, &kSeat },
        { wide - 4.6f, high + 3.6f, &kRiser }, { wide - 5.5f, high + 3.6f, &kSeat }, { wide - 5.5f, high + 0.7f, &kInner },
    };
    M3dTurned(&m, 0, 0, deep, kSides, step, 16, &kFloor);
    for (int i = 0; i < kLamps; i++) {
        const float a = ((float)i + 0.5f) * 6.2831853f / kLamps, px = cosf(a) * (wide - 1.5f), pz = sinf(a) * (wide - 1.5f) * deep, up = high + 7.6f;
        Post(&m, px, pz, up, up + 1.5f, 0.1f, &kIron);
        const M3dStep bowl[] = { { 0.14f, up + 1.4f, NULL }, { 0.42f, up + 1.7f, &kIron }, { 0.36f, up + 2.0f, &kGlow }, { 0.02f, up + 2.8f, &kGlow } };
        M3dTurned(&m, px, pz, 1, 6, bowl, 4, NULL);
    }
    /* Gates to the south and north, and the one the fighters come out of. */
    for (int side = -1; side <= 1; side += 2) {
        const float s = (float)side, e = s * (wide * deep + 0.1f), i = s * (wide - 5.5f) * deep;
        M3dBox(&m, -2.2f, M3dLeast(e, e - s * 1.0f), 2.2f, M3dMost(e, e - s * 1.0f) + 0.15f, -1.5f, high + 9.6f, &kOuter, &kPink);
        M3dPictureOn(&m, kCutGate, -2.0f * s, e + s * 0.22f, 2.0f * s, e + s * 0.22f, -0.2f, high + 4.6f, 128, 0);
        M3dBox(&m, -0.9f, i - 0.12f, 0.9f, i + 0.12f, high + 0.5f, high + 2.7f, &kIn, &kIn);
        Flag(&m, s * 1.7f, high + 9.6f, e, 3.6f, kFlames + 1), Flag(&m, s * -(wide - 0.4f), high + 8.5f, 0, 3.6f, kReds + 6);
    }
    M3dMasonEnd(&m);
}
