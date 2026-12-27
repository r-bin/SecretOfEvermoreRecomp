/*
 * 3D maps, the flights: Nobilia inside its walls (docs/renderer/flight.md, *Landmarks*): the market, the palace with its two pools, and the square with the
 * canal. Laid out after their rooms, 0x0A, 0x0B and 0x08, sixteen dots of a room to one of the world where there is space for it.
 */
#include "soe_maps3d_mason.h"

#include <math.h>
#include <stddef.h>

#include "soe_maps3d_model.h"

static const M3dStuff kKerb = kMadeOf(kCutKerb, 128, 16), kPink = kMadeOf(kCutPink, 128, 12), kGold = kPainted(kYellow + 1, 116), kWood = kMadeOf(kCutBoards, 100, 14), kPlank = kMadeOf(kCutPlanks, 112, 16);

int M3dInNobilia(float x, float z) { return x > 760 && x < 910 && z > 200 && z < 312; }

static float Dice(const M3dMason *m, int salt)
{
    uint32_t h = (uint32_t)(int)(m->x * 4) * 0x8DA6B343u ^ (uint32_t)(int)(m->z * 4) * 0xD8163841u ^ (uint32_t)salt * 0xCB1AB31Fu;
    h = (h ^ h >> 13) * 0x5BD1E995u;
    return (float)((h ^ h >> 15) & 0xFFFF) / 65535.0f;
}

/* ---- the market ---- */

/* A dot of its room on the map. The room is twice as long as the place for it: the rows of stalls stand closer. */
#define kPerX 16.3f
#define kPerZ 36.4f
static float RoomX(float x) { return 792.6f + x / kPerX; }
static float RoomZ(float y) { return 257.4f + y / kPerZ; }

/* One stretch of cloth: from here to there, and the row its table stands on. table: what hangs down before it, 0 for a cloth without one. */
typedef struct Booth { int16_t x0, x1, y; uint8_t cloth, table; } Booth;
static const Booth kBooth[] = {
    { 147, 222, 125, kCutAwningPlum, kCutAwningPlum }, { 243, 337, 125, kCutAwningWhite, kCutAwningLeaf }, { 434, 526, 125, kCutAwningLeaf, kCutAwningPlum }, { 561, 639, 125, kCutAwningPlum, kCutAwningLeaf },
    { 35, 100, 150, kCutAwningLeaf, kCutAwningLeaf }, { 35, 95, 285, kCutAwningPlum, kCutAwningPlum }, { 35, 95, 420, kCutAwningWhite, 0 }, { 35, 100, 840, kCutAwningLeaf, kCutAwningPlum }, { 35, 95, 985, kCutAwningWhite, kCutAwningLeaf },
    { 322, 385, 330, kCutAwningWhite, kCutPlanks }, { 385, 449, 330, kCutAwningWhite, kCutAwningLeaf }, { 449, 513, 330, kCutAwningWhite, kCutPlanks }, { 513, 576, 330, kCutAwningWhite, kCutAwningLeaf }, { 576, 624, 330, kCutAwningWhite, kCutPlanks },
    { 225, 303, 520, kCutAwningLeaf, kCutAwningPlum }, { 337, 399, 520, kCutAwningPlum, kCutAwningLeaf }, { 577, 655, 520, kCutAwningWhite, kCutAwningPlum },
    { 160, 238, 715, kCutAwningPlum, kCutAwningPlum }, { 240, 318, 715, kCutAwningWhite, kCutAwningLeaf }, { 320, 415, 715, kCutAwningLeaf, 0 }, { 529, 591, 715, kCutAwningPlum, kCutAwningLeaf }, { 593, 639, 715, kCutAwningWhite, kCutAwningPlum },
    { 162, 240, 925, kCutAwningWhite, kCutAwningLeaf }, { 240, 320, 925, kCutAwningWhite, kCutAwningLeaf }, { 417, 495, 925, kCutAwningPlum, kCutAwningLeaf }, { 513, 607, 925, kCutAwningLeaf, kCutAwningPlum },
    { 162, 305, 1090, kCutAwningPlum, kCutAwningPlum }, { 417, 513, 1090, kCutAwningWhite, kCutPlanks }, { 513, 592, 1090, kCutAwningWhite, kCutPlanks }, { 592, 670, 1090, kCutAwningWhite, kCutPlanks },
};

/* Four crooked posts, a cloth that falls to the front and sags between them, a table with wares. */
static void Stall(M3dLand *l, const Booth *b)
{
    M3dMason m;
    if (!M3dMasonBegin(&m, l, RoomX((float)(b->x0 + b->x1) * 0.5f), RoomZ(b->y), 0, kAlways)) return;
    const M3dStuff awning = kMadeOf(b->cloth, 134, 14), skirt = kMadeOf(b->table, 122, 14);
    const float w = (float)(b->x1 - b->x0) * 0.5f / kPerX, d = 1.25f, lift = 0.35f * (Dice(&m, 1) - 0.5f), back = 3.15f + lift, front = 2.3f + lift, lean = 0.3f * (Dice(&m, 2) - 0.5f);
    for (int i = 0; i < 4; i++) {
        const float x = i & 1 ? w - 0.12f : 0.12f - w, z = i & 2 ? d - 0.1f : 0.1f - d, a[3] = { x + lean, -0.5f, z }, c[3] = { x, i & 2 ? front : back, z };
        M3dBeam(&m, a, c, 0.10f, 0.08f, &kWood);
    }
    enum { kFolds = 4 };
    float was[4][3];
    for (int i = 0; i <= kFolds; i++) {
        /* From behind over the top to the hem, which is never quite straight. */
        const float t = (float)i / kFolds, x = -w - 0.08f + (2 * w + 0.16f) * t, sag = 0.22f * sinf(t * 3.1416f) + 0.05f * Dice(&m, 10 + i), hem = 0.42f + 0.22f * Dice(&m, 20 + i);
        const float is[4][3] = { { x, back - sag, -d - 0.2f }, { x, (back + front) * 0.5f + 0.18f - sag * 1.2f, 0 }, { x, front + 0.02f - sag, d + 0.35f }, { x, front - sag - hem, d + 0.42f } };
        for (int k = 0; i && k < 3; k++) M3dFourSided(&m, was[k], is[k], is[k + 1], was[k + 1], &awning), M3dFourSided(&m, is[k], was[k], was[k + 1], is[k + 1], &awning);
        for (int k = 0; k < 4; k++) for (int c = 0; c < 3; c++) was[k][c] = is[k][c];
    }
    if (b->table) {
        M3dBox(&m, -w + 0.1f, d - 0.65f, w - 0.1f, d + 0.12f, 0.75f, 0.98f, &kWood, &kWood);
        M3dBox(&m, -w + 0.15f, d - 0.6f, w - 0.15f, d + 0.16f, 0.12f, 0.76f, &skirt, NULL), M3dBox(&m, -w + 0.2f, d - 0.6f, w - 0.2f, d + 0.05f, -0.5f, 0.12f, &kPlank, NULL);
        M3dMasonEnd(&m);
        /* What they sell: jugs, bowls, bolts of cloth. */
        if (!M3dMasonBegin(&m, l, m.x, m.z, 0, kNearOnly)) return;
        static const uint8_t kGoods[] = { kSands, kGreens + 2, kReds + 3, kSands + 2, kFlames + 1, kBrowns + 2, kPurples + 1, kGreys + 1 };
        const int n = M3dFloor((w * 2 - 0.3f) / 0.62f);
        for (int i = 0; i < n; i++) {
            const M3dStuff ware = kPainted(kGoods[(int)(Dice(&m, 30 + i) * 7.9f)], 112);
            const float x = -w + 0.45f + (float)i * 0.62f, r = 0.11f + 0.07f * Dice(&m, 40 + i), z = d - 0.35f + 0.2f * (Dice(&m, 50 + i) - 0.5f), up = 0.98f;
            const M3dStep jug[] = { { r * 0.7f, up, NULL }, { r * 1.2f, up + r * 1.1f, &ware }, { r * 0.5f, up + r * 2.2f, &ware }, { r * 0.7f, up + r * 2.7f, &ware } }, heap[] = { { r * 1.5f, up, NULL }, { r * 1.7f, up + r * 0.5f, &ware }, { 0.02f, up + r * 1.4f, &ware } };
            if (Dice(&m, 60 + i) < 0.5f) M3dTurned(&m, x, z, 1, 6, jug, 4, &ware); else M3dTurned(&m, x, z, 1, 6, heap, 3, NULL);
        }
    }
    M3dMasonEnd(&m);
}

/* What stands about between them. */
typedef enum { kSack, kJug, kCage, kCart, kStrawHeap } Thing;
typedef struct Loose { int16_t x, y; uint8_t is, n; } Loose;                   /* n of them together */
static const Loose kLoose[] = {
    { 235, 255, kCart, 1 }, { 455, 418, kCart, 1 }, { 345, 795, kCart, 1 }, { 735, 1050, kCart, 1 },
    { 415, 480, kCage, 2 }, { 435, 700, kCage, 1 }, { 290, 795, kCage, 1 }, { 335, 850, kCage, 1 }, { 640, 885, kCage, 2 }, { 400, 1000, kCage, 2 }, { 575, 560, kCage, 2 }, { 80, 1050, kCage, 4 }, { 95, 1180, kCage, 2 },
    { 240, 110, kSack, 1 }, { 545, 128, kSack, 1 }, { 640, 128, kSack, 1 }, { 195, 525, kSack, 2 }, { 320, 510, kSack, 1 }, { 330, 740, kSack, 2 }, { 460, 660, kSack, 3 }, { 510, 670, kSack, 1 }, { 545, 580, kSack, 3 }, { 62, 870, kSack, 1 }, { 405, 940, kSack, 3 }, { 398, 1075, kSack, 1 }, { 685, 1030, kSack, 3 }, { 62, 1070, kSack, 1 },
    { 248, 135, kJug, 1 }, { 65, 465, kJug, 4 }, { 215, 290, kJug, 2 }, { 335, 690, kJug, 2 }, { 505, 900, kJug, 2 }, { 610, 910, kJug, 2 }, { 410, 890, kJug, 1 }, { 695, 805, kJug, 2 }, { 695, 1075, kJug, 1 }, { 715, 495, kJug, 2 }, { 695, 975, kJug, 1 }, { 85, 1140, kJug, 3 }, { 360, 830, kJug, 1 },
    { 100, 310, kStrawHeap, 1 }, { 540, 150, kStrawHeap, 1 }, { 180, 480, kStrawHeap, 1 }, { 510, 490, kStrawHeap, 1 }, { 620, 590, kStrawHeap, 1 }, { 290, 750, kStrawHeap, 1 }, { 510, 730, kStrawHeap, 1 }, { 335, 885, kStrawHeap, 1 }, { 370, 985, kStrawHeap, 1 }, { 250, 320, kStrawHeap, 1 }, { 640, 160, kStrawHeap, 1 },
};

static void Cart(M3dMason *m)
{
    static const M3dStuff kDark = kMadeOf(kCutPlanks, 84, 16), kHay = kMadeOf(kCutStraw, 118, 18);
    const M3dWay low[4] = { { -0.95f, -1.2f }, { 0.95f, -1.2f }, { 0.95f, 1.2f }, { -0.95f, 1.2f } }, top[4] = { { -1.35f, -1.6f }, { 1.35f, -1.6f }, { 1.35f, 1.6f }, { -1.35f, 1.6f } }, in[4] = { { -0.85f, -1.1f }, { 0.85f, -1.1f }, { 0.85f, 1.1f }, { -0.85f, 1.1f } };
    M3dRing(m, low, 0.55f, top, 1.65f, 4, &kDark), M3dRing(m, top, 1.65f, in, 1.05f, 4, &kDark), M3dLid(m, in, 1.05f, 4, &kHay);
    for (int i = 0; i < 4; i++) M3dPost(m, top[i].x, top[i].z, 0.7f, 2.0f, 0.09f, &kDark);
    for (int side = -1; side <= 1; side += 2) {
        const M3dRib wheel[] = { { { (float)side * 1.10f, 0.62f, 0.3f }, 0.62f, 0.62f }, { { (float)side * 1.34f, 0.62f, 0.3f }, 0.62f, 0.62f } };
        const M3dHide hide = { .other = kDark };
        M3dSleeve(m, wheel, 2, 12, &hide);
        const float a[3] = { (float)side * 0.7f, 0.75f, 1.2f }, b[3] = { (float)side * 0.6f, 0.15f, 3.3f };
        M3dBeam(m, a, b, 0.09f, 0.08f, &kDark);
    }
}

static void Put(M3dLand *l, const Loose *what)
{
    static const M3dStuff kWicker = kMadeOf(kCutThatchRim, 118, 24), kPotter = kMadeOf(kCutWallEbon, 134, 22), kBars = kMadeOf(kCutCage, 124, 28), kStraw = kMadeOf(kCutStraw, 116, 14), kNeck = kPainted(kBlacks + 1, 128);
    static const M3dStuff kFill[4] = { kPainted(kGreens + 3, 118), kPainted(kSands + 2, 110), kPainted(kGreens + 4, 122), kPainted(kSands + 4, 118) };
    M3dMason m;
    if (!M3dMasonBegin(&m, l, RoomX(what->x), RoomZ(what->y), what->is == kCart ? 0.5f + (float)(what->x % 7) * 0.8f : 0, kNearOnly)) return;
    if (what->is == kCart) Cart(&m);
    for (int i = 0; i < what->n && what->is != kCart; i++) {
        const float a = (float)i * 2.2f + Dice(&m, 1) * 6, far = i ? 1.0f : 0, x = cosf(a) * far, z = sinf(a) * far * 0.8f, r = 0.42f + 0.12f * Dice(&m, 5 + i);
        if (what->is == kSack) {
            const M3dStep s[] = { { r * 0.8f, -0.3f, NULL }, { r * 1.1f, r * 0.7f, &kWicker }, { r, r * 1.25f, &kWicker }, { r * 0.86f, r * 1.2f, &kWicker }, { 0.03f, r * 1.75f, &kFill[(int)(Dice(&m, 9 + i) * 3.9f)] } };
            M3dTurned(&m, x, z, 1, 9, s, 5, NULL);
        } else if (what->is == kJug) {
            const float g = r * 0.62f;
            const M3dStep s[] = { { g * 0.4f, -0.2f, NULL }, { g, g * 2.0f, &kPotter }, { g * 0.5f, g * 2.9f, &kPotter }, { g * 0.75f, g * 3.3f, &kPotter } };
            M3dTurned(&m, x * 0.75f, z * 0.75f, 1, 8, s, 4, &kNeck);
        } else if (what->is == kCage) M3dBox(&m, x - r * 1.1f, z - r * 1.1f, x + r * 1.1f, z + r * 1.1f, -0.3f, r * 2.3f, &kBars, &kBars);
        else {
            M3dWay heap[9], tip[9];
            for (int k = 0; k < 9; k++) { const float t = (float)k * 0.698f, far_ = 0.5f + 0.6f * Dice(&m, 20 + k); heap[k] = (M3dWay){ cosf(t) * far_ * 1.2f, sinf(t) * far_ }, tip[k] = (M3dWay){ heap[k].x * 0.6f, heap[k].z * 0.6f }; }
            M3dRing(&m, heap, 0, tip, 0.13f, 9, &kStraw), M3dLid(&m, tip, 0.13f, 9, &kStraw);
        }
    }
    M3dMasonEnd(&m);
}

/* The houses round it: grey plaster between corner stones, a row of beam ends, red doors, roofs of golden tiles. Along the east side their fronts look south, one behind
 * the other; along the south side they turn their backs. */
typedef struct House { float x0, z0, x1, z1, tall; int8_t door; } House;
static const House kHouse[] = {
    { 835.6f, 258.0f, 842.2f, 261.2f, 3.0f, 0 }, { 837.6f, 261.6f, 842.2f, 264.6f, 2.5f, 0 }, { 834.5f, 265.6f, 842.2f, 269.6f, 3.6f, 1 }, { 836.8f, 270.2f, 842.2f, 273.0f, 2.6f, 0 }, { 833.0f, 274.6f, 842.2f, 278.8f, 3.8f, 1 },
    { 837.8f, 288.6f, 842.2f, 291.6f, 2.8f, 0 },
    { 799.2f, 293.0f, 809.8f, 297.8f, 3.4f, -1 }, { 809.9f, 294.0f, 817.7f, 298.0f, 2.7f, 0 }, { 819.0f, 293.0f, 827.6f, 297.8f, 3.3f, -1 }, { 828.4f, 293.9f, 836.0f, 298.0f, 2.8f, 0 }, { 836.1f, 292.6f, 842.2f, 297.8f, 3.6f, 0 },
};

static void Home(M3dLand *l, const House *h)
{
    static const M3dStuff kPlaster = kMadeOf(kCutPlaster, 140, 14), kTiles = kMadeOf(kCutRoofGold, 134, 13), kRidge = kMadeOf(kCutRoofGold, 188, 13), kStones = kMadeOf(kCutPaving, 112, 18), kEnds = kPainted(kReds + 5, 116);
    M3dMason m;
    if (!M3dMasonBegin(&m, l, (h->x0 + h->x1) * 0.5f, (h->z0 + h->z1) * 0.5f, 0, kAlways)) return;
    const float w = (h->x1 - h->x0) * 0.5f, d = (h->z1 - h->z0) * 0.5f, up = h->tall, rise = d * 0.62f;
    M3dGable(&m, -w, -d, w, d, -1.2f, up, up + rise, 0.32f, &kPlaster, &kTiles);
    const float a[3] = { -w - 0.34f, up + rise + 0.03f, 0 }, b[3] = { w + 0.34f, up + rise + 0.03f, 0 };
    M3dBeam(&m, a, b, 0.17f, 0.17f, &kRidge);
    for (int i = 0; i < 4; i++) { const float x = i & 1 ? w : -w, z = i & 2 ? d : -d; M3dBox(&m, x - 0.2f, z - 0.2f, x + 0.2f, z + 0.2f, -1.2f, up - 0.1f, &kStones, NULL); }
    for (int side = -1; side <= 1; side += 2) for (int i = 0, n = M3dFloor(w * 2 / 0.95f); i < n; i++) {
        const float x = -w + 0.55f + (float)i * (2 * w - 1.1f) / (float)(n - 1), z = (float)side * d;
        M3dBox(&m, x - 0.09f, M3dLeast(z, z + (float)side * 0.25f), x + 0.09f, M3dMost(z, z + (float)side * 0.25f), up - 0.75f, up - 0.57f, &kEnds, &kEnds);
    }
    if (h->door) { const float s = h->door > 0 ? 1.0f : -1.0f, z = s * (d + 0.05f), x = -w * 0.15f; M3dPictureOn(&m, kCutHouseDoor, x - 0.8f * s, z, x + 0.8f * s, z, 0, 2.3f, 128, 0); }
    M3dMasonEnd(&m);
}

void M3dMarket(M3dLand *l)
{
    if (l->tile[256 / 8 * kLandTiles + 792 / 8] != 0x68) return;            /* a map without it */
    for (size_t i = 0; i < sizeof kBooth / sizeof *kBooth; i++) Stall(l, &kBooth[i]);
    for (size_t i = 0; i < sizeof kLoose / sizeof *kLoose; i++) Put(l, &kLoose[i]);
    for (size_t i = 0; i < sizeof kHouse / sizeof *kHouse; i++) Home(l, &kHouse[i]);
}

/* ---- the palace ---- */

/* Round all four sides of a block, a strip of the palace's picture: so many of its dots to one of the world, its middle in the middle of each side. */
static void Strip(M3dMason *m, float w, float d, float low, float top, float row, float rows, float per)
{
    for (int side = 0; side < 4; side++) {
        static const float kX[5] = { -1, 1, 1, -1, -1 }, kZ[5] = { 1, 1, -1, -1, 1 };
        const float x0 = kX[side] * w, z0 = kZ[side] * d, x1 = kX[side + 1] * w, z1 = kZ[side + 1] * d, wide = M3dLeast((side & 1 ? d : w) * 2 * per, 606);
        const float a[3] = { x0, top, z0 }, b[3] = { x1, top, z1 }, c[3] = { x1, low, z1 }, e[3] = { x0, low, z0 }, part[4] = { 304 - wide * 0.5f, row, wide, rows };
        M3dPictured(m, kCutPalace, a, b, c, e, part, 128, 0);
    }
}

/* Two storeys of galleries all round it: a wall of dark stone set back behind columns with rams' heads, golden doors in arches, between them beams with carved
 * figures; along the roof a comb of gold. On three steps. */
void M3dPalace(M3dMason *m, float w, float high)
{
    static const M3dStuff kWall = kMadeOf(kCutWallPalace, 112, 13), kLedge = kMadeOf(kCutKerb, 160, 16), kCeiling = kMadeOf(kCutWallPalace, 64, 13);
    const float per = 608 / (w * 2 - 2), x = w - 1, z = 5.6f, foot = high + 1.35f, column = 1.18f, tall = column * 111 / 32, beam = 1.15f, back = 1.75f;
    const M3dStep steps[] = { { 0, -1.5f, NULL }, { 0, high + 0.45f, &kKerb }, { 0.55f, high + 0.45f, &kPink }, { 0.55f, high + 0.9f, &kKerb }, { 1.1f, high + 0.9f, &kPink }, { 1.1f, foot, &kKerb } };
    M3dStepped(m, -w - 0.6f, -8.2f, w + 0.6f, 8.2f, steps, 6, &kPink);
    for (int storey = 0; storey < 2; storey++) {
        const float low = foot + (float)storey * (tall + beam), top = low + tall;
        M3dBox(m, -x + back, -z + back, x - back, z - back, low, top, &kWall, NULL);
        /* The beam: its picture, a ledge of pale stone on it, and what one sees of it from below. */
        Strip(m, x, z, top, top + beam - 0.12f, storey ? 14 : 142, 34, per);
        const M3dStep ledge[] = { { 0, top + beam - 0.12f, NULL }, { -0.16f, top + beam - 0.10f, &kLedge }, { -0.16f, top + beam, &kLedge } };
        M3dStepped(m, -x, -z, x, z, ledge, 3, &kPink);
        const M3dWay under[4] = { { -x, z }, { x, z }, { x, -z }, { -x, -z } };
        M3dLid(m, under, top, 4, &kCeiling);
        for (int side = -1; side <= 1; side += 2) {
            const float s = (float)side, at = s * (z - back + 0.04f), end = s * (x - back + 0.04f), half = 1.12f, h = tall * 0.74f, part[4] = { 96, storey ? 58 : 186, 65, 72 };
            for (int i = -1; i <= 1; i++) { const float cx = (float)i * 176 / per, a[3] = { cx - half * s, low + h, at }, b[3] = { cx + half * s, low + h, at }, c[3] = { b[0], low, at }, d[3] = { a[0], low, at }; M3dPictured(m, kCutPalace, a, b, c, d, part, 128, 0); }
            const float a[3] = { end, low + h, half * s }, b[3] = { end, low + h, -half * s }, c[3] = { end, low, -half * s }, d[3] = { end, low, half * s };
            M3dPictured(m, kCutPalace, a, b, c, d, part, 128, 0);
            static const float kAt[] = { 16, 64, 192, 240, 368, 416, 544, 592 };
            for (int i = 0; i < 8; i++) M3dCardAt(m->l, kCutColumnGrey, m->x + (kAt[i] - 304) / per, m->up + low, m->z + s * (z - 0.62f), column);
            for (int i = -1; i <= 1; i += 2) M3dCardAt(m->l, kCutColumnGrey, m->x + s * (x - 0.62f), m->up + low, m->z + (float)i * 1.9f, column);
        }
    }
    const float roof = foot + 2 * (tall + beam);
    const M3dStep crest[] = { { -0.1f, roof - 0.02f, NULL }, { -0.1f, roof + 0.22f, &kGold }, { 0.25f, roof + 0.22f, &kGold }, { 0.25f, roof, &kGold } };
    M3dStepped(m, -x, -z, x, z, crest, 4, NULL);
    /* Its teeth: a tall one and a small one by turns. */
    for (int side = 0; side < 4; side++) {
        const int across = side < 2, n = across ? 36 : 18;
        for (int i = 0; i <= n; i++) {
            const float t = (float)i / (float)n * 2 - 1, px = across ? t * x : side & 1 ? x : -x, pz = across ? (side & 1 ? z : -z) : t * z, h = i & 1 ? 0.34f : 0.85f;
            const M3dStep tooth[] = { { i & 1 ? 0.13f : 0.17f, roof + 0.2f, NULL }, { 0.01f, roof + 0.2f + h, &kGold } };
            M3dTurned(m, px, pz, 1, 4, tooth, 2, NULL);
        }
    }
    for (int side = -1; side <= 1; side += 2) for (int i = -1; i <= 1; i += 2) M3dTorch(m, (float)i * 88 / per + 0.02f, foot + tall * 0.62f, (float)side * (z - back), 0, (float)side);
}

/* Beside it: six of the same columns on three steps before a wall. */
void M3dColonnade(M3dMason *m, float w, float d, float high)
{
    static const M3dStuff kWall = kMadeOf(kCutWallPalace, 112, 13);
    const M3dStep steps[] = { { 0.2f, -1.5f, NULL }, { 0.2f, high + 0.45f, &kKerb }, { 0.75f, high + 0.45f, &kPink }, { 0.75f, high + 0.9f, &kKerb }, { 1.3f, high + 0.9f, &kPink }, { 1.3f, high + 1.35f, &kKerb } };
    M3dStepped(m, -w, -d, w, d, steps, 6, &kPink);
    M3dBox(m, -w + 1.4f, -d + 1.4f, w - 1.4f, -d + 2.6f, high + 1.35f, high + 6.6f, &kWall, &kKerb);
    for (int i = 0; i < 6; i++) M3dCardAt(m->l, kCutColumnGrey, m->x + ((float)i - 2.5f) * (w * 2 - 4.4f) / 5, m->up + high + 1.35f, m->z - d + 4.0f, 1.45f);
}

/* The long pools of the palace: a kerb of carved tiles, a bank, dark water with the leaves of lilies on it, and in the middle the fountain. */
void M3dPool(M3dLand *l, int tx, int tz)
{
    static const M3dStuff kWater = { .look = kFaceWater, .cut = kCutPool, .shade = 124, .dense = 14 }, kBasin = { .look = kFaceWater, .cut = kCutSpring, .shade = 140, .dense = 14 }, kBank = kMadeOf(kCutKerb, 84, 20), kStone = kMadeOf(kCutWallPalace, 136, 14), kRim = kMadeOf(kCutKerb, 138, 20);
    enum { kTile = 0x50 };
    if (!M3dInNobilia((float)(tx * 8), (float)(tz * 8)) || l->tile[tz * kLandTiles + tx - 1] == kTile || l->tile[(tz - 1) * kLandTiles + tx] == kTile) return;
    int wide = 1, deep = 1;
    while (wide < 6 && l->tile[tz * kLandTiles + tx + wide] == kTile) wide++;
    while (deep < 6 && l->tile[(tz + deep) * kLandTiles + tx] == kTile) deep++;
    if (wide > 5 || deep > 5) return;
    const float w = (float)wide * 4 - 0.3f, d = (float)deep * 4 - 0.2f;
    M3dMason m;
    if (!M3dMasonBegin(&m, l, (float)(tx * 8) + w + 0.3f, (float)(tz * 8) + d + 0.2f, 0, kAlways)) return;
    const M3dStep step[] = { { 0, -2, NULL }, { 0, 0.75f, &kKerb }, { 0.95f, 0.75f, &kKerb }, { 1.05f, 0.3f, &kBank } };
    M3dStepped(&m, -w, -d, w, d, step, 4, &kWater);
    /* Two steps of stone with a trough of brighter water; out of it the jet, which opens like a mushroom. What falls from its rim is drops (soe_maps3d_fire.c). */
    const M3dStep foot[] = { { 0, -1, NULL }, { 0, 0.62f, &kStone }, { 0.32f, 0.62f, &kRim }, { 0.32f, 1.12f, &kStone }, { 0.60f, 1.12f, &kRim }, { 0.60f, 0.98f, &kStone } };
    M3dStepped(&m, -1.9f, -1.45f, 1.9f, 1.45f, foot, 6, &kBasin);
    static const M3dStuff kJet = kFlowing(kCutSpring, 150, 9, 60), kCrown = kFlowing(kCutSpring, 176, 9, 34);
    const M3dStep jet[] = { { 0.62f, 0.9f, NULL }, { 0.36f, 1.5f, &kJet }, { 0.30f, 2.9f, &kJet }, { 0.46f, 3.7f, &kJet } };
    const M3dStep crown[] = { { 1.12f, 3.05f, NULL }, { 1.20f, 3.45f, &kCrown }, { 1.04f, 3.95f, &kCrown }, { 0.66f, 4.3f, &kCrown }, { 0.2f, 4.42f, &kCrown } };
    M3dTurned(&m, 0, 0, 1, 7, jet, 4, NULL), M3dTurned(&m, 0, 0, 1, 11, crown, 5, &kCrown);
    M3dLamp(&m, 0, 0.98f, 0, 3.7f, kFireSpring);
    M3dMasonEnd(&m);
    static const float kPad[][3] = { { -0.78f, 0.38f, 1.7f }, { -0.60f, -0.45f, 1.3f }, { -0.42f, 0.55f, 0.7f }, { -0.86f, -0.30f, 0.6f }, { 0.62f, 0.42f, 1.8f }, { 0.74f, -0.42f, 1.2f }, { 0.44f, -0.62f, 0.6f }, { 0.88f, 0.10f, 0.7f }, { 0.42f, 0.66f, 0.8f }, { -0.36f, -0.70f, 0.6f }, { 0.14f, 0.78f, 0.7f } };
    for (size_t i = 0; i < sizeof kPad / sizeof *kPad; i++) M3dCardAt(l, kCutPoolPad, m.x + kPad[i][0] * (w - 1.5f), m.up + 0.31f, m.z + kPad[i][1] * (d - 1.3f), kPad[i][2]), l->card[l->cards - 1].turn = (uint8_t)(i * 77);
}

/* On the great square: the dog of stone on its throne (soe_maps3d_beasts.c). Round it the canal behind a kerb. */
void M3dSquare(M3dLand *l, float x, float z)
{
    static const M3dStuff kWater = { .look = kFaceWater, .cut = kCutPool, .shade = 124, .dense = 14 };
    enum { kSides = 4 };
    static const float kRing[kSides][4] = { { -8.4f, -9.6f, 8.4f, -8.4f }, { -8.4f, 8.4f, 8.4f, 9.6f }, { -8.4f, -8.4f, -7.2f, 8.4f }, { 7.2f, -8.4f, 8.4f, 8.4f } };
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x + 4, z + 4, 0, kAlways)) return;
    for (int i = 0; i < kSides; i++) M3dBox(&m, kRing[i][0], kRing[i][1], kRing[i][2], kRing[i][3], -1, 0.5f, &kKerb, &kKerb);
    M3dBox(&m, -7.2f, -8.4f, 7.2f, 8.4f, -1, 0.15f, &kKerb, &kWater), M3dBox(&m, -5.4f, -6.8f, 5.4f, 6.8f, -1, 0.5f, &kKerb, &kPink);
    M3dBox(&m, -1.1f, 6.8f, 1.1f, 8.4f, -1, 0.45f, &kKerb, &kPink);
    M3dStoneDog(&m, 0.5f);
    M3dMasonEnd(&m);
}
