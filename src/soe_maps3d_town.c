/*
 * 3D maps, the flights: what people built (docs/renderer/flight.md, *Landmarks*). The map has six little pictures of roofs, and uses them for the huts
 * of the jungle, the houses below the castles, and the market of Nobilia alike; here each country builds in its own way, on the places, in the
 * direction and in the colours the pictures have. The castles, the palace and the arena are the pictures' outlines with our storeys on them.
 */
#include "soe_maps3d_mason.h"

#include <math.h>

#include "soe_maps3d_model.h"

#define kStone { kGreys + 1, 0, kFaceGrain, kGrainBlocks, 128, 8 }
#define kDoor { kBlacks + 1, kYellow, kFacePane, 0, 128, 0 }

typedef enum { kCastles, kJungle, kNobilia, kCoast, kDesert } Country;

int M3dInNobilia(float x, float z) { return x > 760 && x < 910 && z > 200 && z < 312; }
static Country CountryOf(float x, float z) { return M3dInNobilia(x, z) ? kNobilia : x < 470 && z < 500 ? kCastles : z < 480 ? kJungle : x > 600 ? kCoast : kDesert; }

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
    static const M3dStuff kPole = { kGreys + 4, 0, kFacePaint, 0, 128, 0 };
    const M3dStuff cloth = { (uint8_t)colour, 0, kFacePaint, 0, 140, 0 };
    Post(m, x, z, up, up + tall, 0.07f, &kPole);
    const float a[3] = { x, up + tall, z }, b[3] = { x + tall * 0.62f, up + tall * 0.86f, z + 0.35f }, c[3] = { x + tall * 0.60f, up + tall * 0.60f, z + 0.35f }, d[3] = { x, up + tall * 0.55f, z };
    M3dFourSided(m, a, b, c, d, &cloth), M3dFourSided(m, b, a, d, c, &cloth);
}

/* A house with a stone foot, walls of plaster between beams, and a steep roof. */
static void House(M3dMason *m, int roof)
{
    static const M3dStuff kFoot = { kGreys + 3, 0, kFaceGrain, kGrainBlocks, 128, 6 }, kWall = { kSands, 0, kFaceGrain, kGrainPlaster, 122, 8 }, kTimber = { kBrowns + 6, 0, kFacePaint, 0, 128, 0 }, kPane = kDoor;
    const M3dStuff tiles = { (uint8_t)roof, 0, kFaceGrain, kGrainShingles, 134, 5 };
    const float w = 2.7f + 0.3f * Dice(m, 1), d = 1.75f, h = 2.6f + 0.5f * Dice(m, 2);
    M3dBox(m, -w - 0.12f, -d - 0.12f, w + 0.12f, d + 0.12f, -1.5f, 0.6f, &kFoot, &kFoot);
    M3dGable(m, -w, -d, w, d, 0.6f, h, h + 2.3f, 0.55f, &kWall, &tiles);
    for (int side = -1; side <= 1; side += 2) {
        const float z = (float)side * (d + 0.03f);
        for (int i = 0; i < 4; i++) Post(m, -w + w * 2 * (float)i / 3, z, 0.6f, h, 0.09f, &kTimber);
        const float a[3] = { -w, h * 0.66f, z }, b[3] = { w, h * 0.66f, z };
        M3dBeam(m, a, b, 0.08f, 0.08f, &kTimber);
        for (int i = 0; i < 2; i++) { const float x = w * ((float)i * 1.34f - 0.67f); M3dBox(m, x - 0.36f, z - 0.05f, x + 0.36f, z + 0.05f, 1.25f, 2.0f, &kPane, &kTimber); }
        for (int k = -1; k <= 1; k += 2) { const float x = (float)side * (w + 0.03f), p[3] = { x, h, (float)k * d }, q[3] = { x, h + 2.2f, 0 }; M3dBeam(m, p, q, 0.09f, 0.09f, &kTimber); }
    }
    M3dBox(m, -0.42f, d - 0.02f, 0.42f, d + 0.12f, 0.1f, 1.75f, &kPane, &kTimber);
    M3dBox(m, w * 0.45f, -0.95f, w * 0.45f + 0.8f, -0.2f, h, h + 3.0f, &kFoot, &kTimber);
}

/* A round hut: clay, a thick cap of straw, bones over the door. */
static void Hut(M3dMason *m, int straw)
{
    static const M3dStuff kClay = { kSands + 3, 0, kFaceGrain, kGrainPlaster, 120, 6 }, kRim = { kBrowns + 6, 0, kFaceGrain, kGrainPlanks, 128, 4 }, kBone = { kSands, 0, kFacePaint, 0, 145, 0 }, kIn = kDoor;
    const M3dStuff thatch = { (uint8_t)straw, 0, kFaceGrain, kGrainThatch, 138, 5 };
    const float r = 1.0f + 0.16f * Dice(m, 1), tall = 1 + 0.2f * Dice(m, 2);
    const M3dStep wall[] = { { 2.05f * r, -1.5f, NULL }, { 1.95f * r, 1.7f, &kClay } };
    const M3dStep cap[] = { { 1.7f * r, 1.75f, NULL }, { 2.95f * r, 1.15f, &kRim }, { 3.0f * r, 1.42f, &thatch }, { 2.25f * r, 2.5f * tall, &thatch }, { 1.2f * r, 3.7f * tall, &thatch }, { 0.36f, 4.45f * tall, &thatch }, { 0.42f, 4.7f * tall, &kRim }, { 0.02f, 5.2f * tall, &thatch } };
    M3dTurned(m, 0, 0, 1, 12, wall, 2, NULL), M3dTurned(m, 0, 0, 1, 14, cap, 8, NULL);
    M3dBox(m, -0.5f, 1.6f * r, 0.5f, 2.1f * r, 0, 1.5f, &kIn, &kRim);
    for (int side = -1; side <= 1; side += 2) {
        const float s = (float)side, a[3] = { s * 0.75f, -0.3f, 2.5f * r }, b[3] = { s * 0.7f, 1.6f, 3.0f * r }, c[3] = { s * 0.05f, 2.5f, 3.1f * r };
        M3dBeam(m, a, b, 0.17f, 0.13f, &kBone), M3dBeam(m, b, c, 0.13f, 0.04f, &kBone);
    }
    /* A few stakes of a fence. */
    for (int i = 0; i < 7; i++) { const float t = 2.2f + (float)i * 0.42f; const float a[3] = { cosf(t) * 3.5f, -0.4f, -sinf(t) * 3.5f }, b[3] = { cosf(t) * 3.6f, 1.0f + 0.4f * Dice(m, 20 + i), -sinf(t) * 3.6f }; M3dBeam(m, a, b, 0.13f, 0.05f, &kRim); }
}

/* A booth of the market: four posts, a striped cloth that falls to the front, goods on a counter. */
static void Booth(M3dMason *m, int cloth)
{
    static const M3dStuff kWood = { kBrowns + 4, 0, kFaceGrain, kGrainPlanks, 128, 4 };
    const M3dStuff awning = { (uint8_t)cloth, kGreys, kFaceStripes, 0, 150, 1.25f };
    const float w = 2.6f, d = 1.6f, back = 3.5f, front = 2.45f;
    for (int i = 0; i < 4; i++) Post(m, i & 1 ? w - 0.15f : 0.15f - w, i & 2 ? d - 0.1f : 0.1f - d, -0.5f, i & 2 ? front : back, 0.11f, &kWood);
    /* It sags between its posts. */
    enum { kFolds = 4 };
    for (int i = 0; i < kFolds; i++) {
        const float x0 = -w - 0.2f + (2 * w + 0.4f) * (float)i / kFolds, x1 = -w - 0.2f + (2 * w + 0.4f) * (float)(i + 1) / kFolds;
#define Sag(k) (0.32f * sinf((float)(k) * 3.1416f / kFolds))
        const float a[3] = { x0, back + 0.1f - Sag(i), -d - 0.25f }, b[3] = { x1, back + 0.1f - Sag(i + 1), -d - 0.25f }, c[3] = { x1, front + 0.05f - Sag(i + 1), d + 0.5f }, e[3] = { x0, front + 0.05f - Sag(i), d + 0.5f };
        const float g[3] = { x1, c[1] - 0.5f, d + 0.55f }, h[3] = { x0, e[1] - 0.5f, d + 0.55f };
#undef Sag
        M3dFourSided(m, a, b, c, e, &awning), M3dFourSided(m, b, a, e, c, &awning), M3dFourSided(m, e, c, g, h, &awning), M3dFourSided(m, c, e, h, g, &awning);
    }
    M3dBox(m, -w + 0.3f, d - 0.7f, w - 0.3f, d + 0.1f, -0.5f, 1.05f, &kWood, &kWood);
    static const uint8_t kGoods[] = { kFlames, kGreens, kReds + 2, kSands, kYellow, kFlames + 2, kReds + 4, kBlues };
    for (int i = 0; i < 6; i++) {
        const M3dStuff ware = { kGoods[(int)(Dice(m, 30 + i) * 7.9f)], 0, kFacePaint, 0, 140, 0 };
        const float x = -w + 0.65f + (float)i * 0.72f, r = 0.2f + 0.08f * Dice(m, 40 + i);
        const M3dStep heap[] = { { r * 1.2f, 1.05f, NULL }, { r * 1.25f, 1.05f + r, &ware }, { 0.02f, 1.05f + r * 2.1f, &ware } };
        M3dTurned(m, x, d - 0.3f, 1, 6, heap, 3, NULL);
    }
    if (Dice(m, 3) > 0.4f) M3dBox(m, w * 0.35f, -d + 0.2f, w * 0.35f + 1.0f, -d + 1.2f, -0.3f, 0.95f, &kWood, &kWood);
}

/* A round tent, red as the map has it. */
static void Tent(M3dMason *m, int cloth, float size)
{
    const M3dStuff wall = { (uint8_t)cloth, kSands, kFaceStripes, 0, 140, 1.2f * size }, roof = { (uint8_t)(cloth + 1), (uint8_t)cloth, kFaceStripes, 0, 158, 1.5f * size };
    static const M3dStuff kIn = kDoor, kGold = { kYellow + 1, 0, kFacePaint, 0, 128, 0 };
    const float r = 2.2f * size;
    const M3dStep step[] = { { r, -0.6f, NULL }, { r * 0.96f, 1.6f, &wall }, { r * 1.18f, 1.45f, &wall }, { r * 1.05f, 2.15f, &roof }, { r * 0.62f, 3.1f, &roof }, { r * 0.24f, 3.8f, &roof }, { 0.02f, 4.5f, &roof } };
    M3dTurned(m, 0, 0, 1, 14, step, 7, NULL);
    const M3dStep ball[] = { { 0.02f, 4.3f, NULL }, { 0.2f, 4.5f, &kGold }, { 0.02f, 4.75f, &kGold } };
    M3dTurned(m, 0, 0, 1, 6, ball, 3, NULL);
    M3dBox(m, -0.5f, r * 0.9f, 0.5f, r * 1.02f, 0, 1.4f, &kIn, &wall);
}

/* A tent of the desert: a ridge and two cloths. */
static void Camp(M3dMason *m, int cloth)
{
    const M3dStuff sheet = { (uint8_t)cloth, kSands + 1, kFaceStripes, 0, 146, 1.7f };
    static const M3dStuff kIn = { kBlacks, kYellow, kFacePane, 0, 128, 0 }, kWood = { kBrowns + 5, 0, kFacePaint, 0, 128, 0 };
    M3dGable(m, -2.4f, -1.5f, 2.4f, 1.5f, -0.5f, 0.35f, 2.9f, 0.35f, &kIn, &sheet);
    for (int side = -1; side <= 1; side += 2) { const float a[3] = { (float)side * 2.9f, -0.3f, 0 }, b[3] = { (float)side * 2.65f, 3.5f, 0 }; M3dBeam(m, a, b, 0.1f, 0.08f, &kWood); }
}

/* By the sea they build of planks, on stilts. */
static void Cabin(M3dMason *m, int roof)
{
    static const M3dStuff kPlank = { kBrowns + 2, 0, kFaceGrain, kGrainPlanks, 122, 5 }, kPost = { kBrowns + 6, 0, kFacePaint, 0, 128, 0 }, kIn = kDoor;
    const M3dStuff top = { (uint8_t)roof, 0, kFaceGrain, kGrainShingles, 134, 6 };
    for (int i = 0; i < 6; i++) Post(m, (float)(i % 3 - 1) * 2.4f, i < 3 ? -1.5f : 1.9f, -1.5f, 1.0f, 0.15f, &kPost);
    M3dBox(m, -3.0f, -1.9f, 3.0f, 2.4f, 0.75f, 1.0f, &kPlank, &kPlank);
    M3dGable(m, -2.4f, -1.6f, 2.4f, 1.5f, 1.0f, 3.0f, 4.9f, 0.5f, &kPlank, &top);
    M3dBox(m, -0.45f, 1.45f, 0.45f, 1.6f, 1.0f, 2.5f, &kIn, &kPost);
    for (int k = -1; k <= 1; k += 2) M3dBox(m, (float)k * 1.5f - 0.35f, 1.45f, (float)k * 1.5f + 0.35f, 1.58f, 1.7f, 2.4f, &kIn, &kPost);
}

/* A few tubs of green beside a roof, as its picture has. */
static void Green(M3dMason *m, float x, float z)
{
    static const M3dStuff kPot = { kBrowns + 3, 0, kFaceGrain, kGrainPlaster, 128, 4 }, kLeaf = { kGreens + 2, 0, kFaceGrain, kGrainLeaves, 146, 6 };
    for (int i = 0; i < 3; i++) {
        const float px = x + (float)(i - 1) * 0.95f, pz = z + (i == 1 ? 0.7f : 0), r = 0.45f + 0.25f * Dice(m, 50 + i);
        const M3dStep pot[] = { { r * 0.7f, -0.4f, NULL }, { r * 0.85f, 0.45f, &kPot }, { r * 1.25f, 0.8f, &kLeaf }, { r * 1.2f, 1.25f, &kLeaf }, { r * 0.6f, 1.75f, &kLeaf }, { 0.02f, 1.95f, &kLeaf } };
        M3dTurned(m, px, pz, 1, 7, pot, 6, NULL);
    }
}

void M3dTown(M3dLand *l, int tile, int tx, int tz)
{
    /* Where in its tile the picture of the roof is, and which way it lies. */
    const int red = tile == 0x68, small = tile == 0x69 || tile == 0x77, orange = tile == 0x71;
    const float x = (float)(tx * 8) + (small ? 5.0f : 4.2f), z = (float)(tz * 8) + (small ? 3.4f : 4.2f), turn = red ? 0 : orange ? 0.66f : -0.62f;
    const Country at = CountryOf(x, z);
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x, z, turn, kAlways)) return;
    switch (at) {
    case kCastles: House(&m, orange ? kFlames + 3 : kBlues + 3); break;
    case kJungle: Hut(&m, orange ? kFlames + 2 : kSands + 1); break;
    case kCoast: Cabin(&m, orange ? kBrowns + 2 : kBlues + 2); break;
    case kDesert: Camp(&m, orange ? kFlames + 1 : kBlues + 1); break;
    default:
        if (red) Tent(&m, kReds + 6, 1); else if (small) Tent(&m, kBlues + 2, 0.72f); else Booth(&m, orange ? kFlames + 1 : kBlues + 1);
    }
    if (small && at != kJungle) Green(&m, -3.6f, 0.6f);
    M3dMasonEnd(&m);
}

/* ---- the castle ---- */

static const M3dStuff kKeepWall = { kGreys + 1, kYellow, kFaceGrain, kGrainBlocks, 128, 8 }, kPlain = kStone, kLight = { kGreys, 0, kFaceGrain, kGrainBlocks, 140, 6 }, kPave = { kGreys + 1, 0, kFaceGrain, kGrainPaving, 128, 5 };

static void Turret(M3dMason *m, float x, float z, float r, float low, float top, float tip, int roof)
{
    const M3dStuff tiles = { (uint8_t)roof, 0, kFaceGrain, kGrainShingles, 138, 4 };
    static const M3dStuff kGold = { kYellow + 1, 0, kFacePaint, 0, 128, 0 };
    const M3dStep step[] = { { r * 1.12f, low, NULL }, { r, low + 1.6f, &kPlain }, { r, top - 1.2f, &kPlain }, { r * 1.26f, top - 0.4f, &kLight }, { r * 1.26f, top + 0.5f, &kPlain }, { r * 1.42f, top + 0.3f, &kPlain }, { r * 0.78f, top + (tip - top) * 0.42f, &tiles }, { 0.05f, tip, &tiles } };
    M3dTurned(m, x, z, 1, 14, step, 8, NULL);
    const M3dStep ball[] = { { 0.05f, tip - 0.3f, NULL }, { 0.17f, tip, &kGold }, { 0.02f, tip + 0.7f, &kGold } };
    M3dTurned(m, x, z, 1, 5, ball, 3, NULL);
}

/* Around the middle; w: half its width. */
static void Castle(M3dMason *m, float w, float d, float high)
{
    static const M3dStuff kIron = { kBlacks, kYellow, kFacePane, 0, 128, 0 }, kTorch = { kYellow + 1, 0, kFaceGlow, 0, 128, 0 }, kLead = { kPurples + 2, 0, kFaceGrain, kGrainPaving, 134, 5 };
    const float in = w * 0.46f, top = high + 10.5f, tower = high + 18.5f;
    const M3dStep body[] = { { 0.2f, -1.5f, NULL }, { 1.3f, high + 2.4f, &kPlain }, { 1.4f, top - 1.0f, &kKeepWall }, { 0.9f, top - 0.2f, &kLight }, { 0.9f, top + 0.3f, &kPlain } };
    M3dStepped(m, -w, -d, w, d, body, 5, &kLead);
    M3dTeeth(m, 0.9f - w, 0.9f - d, w - 0.9f, d - 0.9f, top + 0.3f, 1, &kPlain);
    const M3dStep upper[] = { { 0, top, NULL }, { 0, tower - 1.1f, &kKeepWall }, { -0.55f, tower - 0.2f, &kLight }, { -0.55f, tower + 0.3f, &kPlain } };
    M3dStepped(m, -in, -in, in, in, upper, 4, &kLead);
    M3dTeeth(m, -in - 0.55f, -in - 0.55f, in + 0.55f, in + 0.55f, tower + 0.3f, 1, &kPlain);
    for (int i = 0; i < 4; i++) Turret(m, (i & 1 ? 1.0f : -1.0f) * (w - 1.7f), (i & 2 ? 1.0f : -1.0f) * (d - 1.7f), 1.9f, -1.5f, high + 14.5f, high + 21.5f, kBlues + 3);
    /* Buttresses, the gate and its torches. */
    for (int side = -1; side <= 1; side += 2) for (int k = -1; k <= 1; k += 2) {
        const float x = (float)side * w * 0.36f, z0 = k > 0 ? d - 1.5f : -d + 0.3f;
        M3dBox(m, x - 0.5f, z0, x + 0.5f, z0 + 1.2f, -1.5f, high + 6.5f, &kPlain, &kLight);
        M3dBox(m, k > 0 ? w - 1.5f : -w + 0.3f, x - 0.5f, k > 0 ? w - 0.3f : -w + 1.5f, x + 0.5f, -1.5f, high + 6.5f, &kPlain, &kLight);
    }
    M3dBox(m, -2.2f, d - 1.4f, 2.2f, d + 0.5f, -1.5f, high + 5.4f, &kLight, &kLight), M3dTeeth(m, -2.2f, d - 1.4f, 2.2f, d + 0.5f, high + 5.4f, 1, &kPlain);
    M3dBox(m, -1.15f, d + 0.4f, 1.15f, d + 0.58f, -1, high + 3.0f, &kIron, &kIron), M3dBox(m, -0.75f, d + 0.4f, 0.75f, d + 0.58f, high + 3.0f, high + 3.6f, &kIron, &kIron);
    for (int side = -1; side <= 1; side += 2) M3dBox(m, (float)side * 1.65f - 0.16f, d + 0.5f, (float)side * 1.65f + 0.16f, d + 0.8f, high + 2.5f, high + 3.1f, &kTorch, &kTorch);
    Flag(m, 0, tower + 0.3f, 0, 5.5f, kReds + 6);
}

/* A temple or palace: steps, a row of columns, a flat roof with a smaller storey on it. in: how much of its picture is steps. */
static void Temple(M3dMason *m, float w, float d, float in_x, float in_z, float high)
{
    static const M3dStuff kMarble = { kGreys, 0, kFaceGrain, kGrainPlaster, 148, 8 }, kInside = { kSands + 1, 0, kFaceGrain, kGrainBlocks, 122, 6 }, kDark = kDoor, kGold = { kFlames, 0, kFacePaint, 0, 140, 0 };
    const float foot = high + 2.6f, x = w - in_x, z = d - in_z, tall = M3dLeast(M3dLeast(x, z) * 0.75f + 2.2f, 6.5f), eaves = foot + tall;
    const M3dStep steps[] = { { 0.3f, -1.5f, NULL }, { 0.3f, high + 0.8f, &kLight }, { 0.3f + in_x * 0.30f, high + 0.85f, &kPave }, { 0.3f + in_x * 0.30f, high + 1.7f, &kLight }, { 0.3f + in_x * 0.58f, high + 1.75f, &kPave }, { 0.3f + in_x * 0.58f, foot, &kLight } };
    M3dStepped(m, -w, -d, w, d, steps, 6, &kPave);
    const float cx = x * 0.72f, cz = z * 0.72f;
    M3dBox(m, -cx, -cz, cx, cz, foot, eaves, &kInside, NULL);
    M3dBox(m, -cx * 0.28f, cz, cx * 0.28f, cz + 0.12f, foot, foot + tall * 0.66f, &kDark, &kMarble);
    for (int side = 0; side < 4; side++) {
        const float len = side < 2 ? x : z;
        const int n = M3dFloor(len * 2 / 2.3f + 0.5f) < 2 ? 2 : M3dFloor(len * 2 / 2.3f + 0.5f);
        for (int i = side < 2 ? 0 : 1; i < (side < 2 ? n + 1 : n); i++) {
            const float t = -len + 0.45f + (len * 2 - 0.9f) * (float)i / (float)n, px = side < 2 ? t : side & 1 ? x - 0.45f : 0.45f - x, pz = side < 2 ? (side & 1 ? z - 0.45f : 0.45f - z) : t;
            const M3dStep column[] = { { 0.56f, foot, NULL }, { 0.56f, foot + 0.35f, &kMarble }, { 0.40f, foot + 0.5f, &kMarble }, { 0.34f, eaves - 0.5f, &kMarble }, { 0.58f, eaves - 0.12f, &kMarble }, { 0.58f, eaves, &kMarble } };
            M3dTurned(m, px, pz, 1, 8, column, 6, NULL);
        }
    }
    const M3dStep roof[] = { { 0, eaves, NULL }, { -0.15f, eaves + 0.9f, &kMarble }, { -0.55f, eaves + 1.15f, &kMarble }, { -0.55f, eaves + 1.5f, &kGold }, { 0.2f, eaves + 1.5f, &kLight }, { 0.2f, eaves + 1.2f, &kLight } };
    M3dStepped(m, -x, -z, x, z, roof, 6, &kPave);
    if (x > 4) {
        const M3dStep upper[] = { { x * 0.45f, eaves + 1.2f, NULL }, { x * 0.45f, eaves + 3.4f, &kInside }, { x * 0.45f - 0.4f, eaves + 3.6f, &kMarble }, { x * 0.45f - 0.4f, eaves + 4.1f, &kMarble } };
        M3dStepped(m, -x, -z, x, z, upper, 4, NULL);
        const M3dStuff tiles = { kFlames + 3, 0, kFaceGrain, kGrainShingles, 128, 5 };
        const M3dStep cap[] = { { x * 0.45f - 0.4f, eaves + 4.1f, NULL }, { M3dLeast(x, z) - 0.1f, eaves + 6.4f, &tiles } };
        M3dStepped(m, -x, -z, x, z, cap, 2, NULL);
    }
}

/* Is a round tower within three tiles? Then the stepped roof is a castle's keep, else a temple. */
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
    if (IsCastle(l, tx, tz)) Castle(&m, w, d, high);
    else if (wide > 1) Temple(&m, w, d, w * 0.36f, d * 0.36f, high);
    else Temple(&m, w, d, w * 0.52f, d * 0.52f, high);
    M3dMasonEnd(&m);
}

/* ---- the arena, drawn over 4 x 3 tiles ---- */

void M3dArena(M3dLand *l, float x, float z)
{
    enum { kSides = 36, kLamps = 18 };
    static const M3dStuff kOuter = { kGreys + 1, kBlacks + 1, kFaceGrain, kGrainBlocks, 128, 8 }, kSeat = { kSands + 2, 0, kFaceGrain, kGrainPaving, 132, 5 }, kRiser = { kSands + 4, 0, kFaceGrain, kGrainBlocks, 128, 5 }, kFloor = { kBrowns, 0, kFaceGrain, kGrainSand, 150, 12 },
        kLamp = { kYellow + 1, 0, kFaceGlow, 0, 128, 0 }, kIron = { kBlacks + 1, 0, kFacePaint, 0, 128, 0 }, kIn = { kBlacks, kYellow, kFacePane, 0, 128, 0 };
    const float cx = x + 16.2f, cz = z + 12, wide = 13.8f, deep = 9.8f / 13.8f;
    float low, high;
    M3dGroundUnder(l, x + 3, z + 3, x + 29, z + 21, &low, &high);
    M3dMason m;
    if (!M3dMasonBegin(&m, l, cx, cz, 0, kAlways)) return;
    high = M3dLeast(high - m.up, 2.5f);
    const M3dStep step[] = {
        { wide, -1.5f, NULL }, { wide, high + 7.6f, &kOuter }, { wide + 0.4f, high + 7.9f, &kLight }, { wide + 0.4f, high + 8.5f, &kLight }, { wide - 0.5f, high + 8.5f, &kLight }, { wide - 0.5f, high + 7.6f, &kLight }, { wide - 1.9f, high + 7.6f, &kPave },
        { wide - 1.9f, high + 6.6f, &kRiser }, { wide - 2.8f, high + 6.6f, &kSeat }, { wide - 2.8f, high + 5.6f, &kRiser }, { wide - 3.7f, high + 5.6f, &kSeat }, { wide - 3.7f, high + 4.6f, &kRiser }, { wide - 4.6f, high + 4.6f, &kSeat },
        { wide - 4.6f, high + 3.6f, &kRiser }, { wide - 5.5f, high + 3.6f, &kSeat }, { wide - 5.5f, high + 0.7f, &kOuter },
    };
    M3dTurned(&m, 0, 0, deep, kSides, step, 16, &kFloor);
    for (int i = 0; i < kLamps; i++) {
        const float a = ((float)i + 0.5f) * 6.2831853f / kLamps, px = cosf(a) * (wide - 1.5f), pz = sinf(a) * (wide - 1.5f) * deep, up = high + 7.6f;
        Post(&m, px, pz, up, up + 1.5f, 0.1f, &kIron);
        const M3dStep bowl[] = { { 0.14f, up + 1.4f, NULL }, { 0.42f, up + 1.7f, &kIron }, { 0.36f, up + 2.0f, &kLamp }, { 0.02f, up + 2.8f, &kLamp } };
        M3dTurned(&m, px, pz, 1, 6, bowl, 4, NULL);
    }
    /* Gates to the south and north, and the one the fighters come out of. */
    for (int side = -1; side <= 1; side += 2) {
        const float e = (float)side * (wide * deep + 0.1f), i = (float)side * (wide - 5.5f) * deep;
        M3dBox(&m, -2.0f, M3dLeast(e, e - (float)side * 1.0f), 2.0f, M3dMost(e, e - (float)side * 1.0f) + 0.15f, -1.5f, high + 9.6f, &kLight, &kLight);
        M3dBox(&m, -1.1f, e - 0.2f, 1.1f, e + 0.2f, -1, high + 4.2f, &kIn, &kIn);
        M3dBox(&m, -0.9f, i - 0.12f, 0.9f, i + 0.12f, high + 0.5f, high + 2.7f, &kIn, &kIn);
        Flag(&m, (float)side * 1.7f, high + 9.6f, e, 3.6f, kFlames + 1), Flag(&m, (float)side * -(wide - 0.4f), high + 8.5f, 0, 3.6f, kReds + 6);
    }
    M3dMasonEnd(&m);
}
