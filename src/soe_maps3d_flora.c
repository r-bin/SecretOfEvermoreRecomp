/*
 * 3D maps, the flights: what grows (soe_maps3d_bodies.h). A room shows each plant once, from the south and above. Its leaves are cut from there and put where
 * they grow: fronds round a crown, tufts over a ball of leaves, bark round a trunk. The numbers are in widths of the plant.
 */
#include "soe_maps3d_bodies.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_model.h"

#define kPi 3.14159265f

/* ---- leaves laid out flat ---- */

enum { kLeafLong = 64, kLeafWide = 20 };

/* A room shows a frond a dozen dots long, bent and half hidden. Laid out flat it is a rib with leaflets that slant to its tip, each with a light edge and a dark
 * one, in the greens the room's own plant is drawn with. */
typedef struct Leaf { uint8_t to, from; int8_t broad; float slant; } Leaf;           /* broad: dots of a leaflet along the rib */
static const Leaf kLeaf[] = { { kCutFrondPalm, kCutPalm, 4, 1.1f }, { kCutFrondFern, kCutFernLeaf, 5, 0.6f } };

static int ByLight(const void *a, const void *b)
{
    const uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    const int l = (int)((x >> 8 & 255) * 2 + (x >> 16 & 255)), m = (int)((y >> 8 & 255) * 2 + (y >> 16 & 255));
    return l != m ? l - m : (x > y) - (x < y);
}

int M3dFloraLeaves(void)
{
    for (size_t n = 0; n < sizeof kLeaf / sizeof *kLeaf; n++) {
        const Leaf *l = &kLeaf[n];
        const M3dSheet *from = &kM3dSheet[l->from];
        M3dSheet *to = &kM3dSheet[l->to];
        free(to->dot[0]);
        *to = (M3dSheet){ .w = kLeafLong, .h = kLeafWide, .row = from->row, .foot = 0 };
        const int all = from->w * from->h;
        uint32_t *green = from->w ? malloc((size_t)all * sizeof *green) : NULL;
        if (!green || !(to->dot[0] = calloc(kLeafLong * kLeafWide, sizeof **to->dot))) { free(green); return 0; }
        int greens = 0;
        for (int i = 0; i < all; i++) { const uint32_t ink = from->dot[0][i]; if (ink >> 31 && (int)(ink >> 8 & 255) >= (int)(ink >> 16 & 255) && (ink >> 8 & 255) > (ink & 255) + 8) green[greens++] = ink; }
        if (greens) qsort(green, (size_t)greens, sizeof *green, ByLight);
        for (int x = 0; greens && x < kLeafLong; x++) for (int y = 0; y < kLeafWide; y++) {
            const float s = ((float)y + 0.5f) / kLeafWide, along = (float)x - (float)y * l->slant;
            const int leaf = M3dFloor(along / (float)l->broad), part = M3dFloor(along) - leaf * l->broad, own = leaf + (int)n * 50 + 9;
            const float t = M3dClamp(((float)(leaf * l->broad) + 2) / kLeafLong, 0, 1);
            /* Short where the frond begins, long in the middle, and it ends in a point; a leaflet gets thinner to its own tip. */
            const float end = M3dLeast(0.42f + 2.4f * t, 1) * M3dLeast((1.05f - t) * 2.4f, 1) * (0.78f + 0.22f * M3dDie(own));
            if (y > 1 && (s > end || along < 0 || (part == l->broad - 1 && s > end * 0.35f) || (part == 0 && s > end * 0.80f))) continue;
            const float light = y < 1 ? 0.84f : (part == 0 ? 0.44f : part == 1 ? 0.80f : 0.62f) + 0.16f * (M3dDie(own + 200) - 0.5f) - 0.20f * s;
            to->dot[0][y * kLeafLong + x] = green[(int)(M3dClamp(light, 0, 0.999f) * (float)greens)];
        }
        free(green);
        for (int c = 0; c < 3; c++) to->mean[c] = from->mean[c];
        if (!M3dSheetHalves(to)) return 0;
    }
    return 1;
}

/* ---- trees with a trunk and a ball of leaves ---- */

typedef struct Tree {
    uint8_t cut, leaves;
    int16_t crown[4], trunk[4];         /* parts of its picture, counted from its corner */
    float up, wide, tall, size, lowest;         /* of the ball: its middle, half its width and height, and how large a tuft is */
    float foot, neck, lean;             /* half the width of the trunk below and above */
    uint8_t many[2];
} Tree;
static const Tree kTree[] = {
    { kCutRound, kCutRound, { 0, 0, 94, 76 }, { 37, 74, 47, 108 }, 0.66f, 0.31f, 0.24f, 0.46f, -0.55f, 0.055f, 0.035f, 0.02f, { 17, 8 } },
    { kCutPlum, kCutPlum, { 2, 0, 92, 78 }, { 36, 76, 46, 105 }, 0.70f, 0.31f, 0.25f, 0.46f, -0.55f, 0.055f, 0.035f, 0.05f, { 17, 8 } },
    { kCutPlum2, kCutPlum2, { 0, 0, 92, 82 }, { 30, 78, 40, 103 }, 0.68f, 0.32f, 0.23f, 0.46f, -0.5f, 0.055f, 0.035f, -0.05f, { 17, 8 } },
    { kCutOlive, kCutOlive, { 0, 0, 92, 52 }, { 45, 52, 55, 71 }, 0.62f, 0.33f, 0.13f, 0.44f, -0.35f, 0.055f, 0.035f, 0.05f, { 16, 8 } },
    { kCutOlive2, kCutOlive2, { 0, 0, 110, 75 }, { 44, 72, 54, 90 }, 0.60f, 0.33f, 0.16f, 0.44f, -0.4f, 0.05f, 0.035f, -0.04f, { 16, 8 } },
    { kCutAutumn2, kCutAutumn2, { 0, 0, 108, 75 }, { 45, 74, 55, 103 }, 0.64f, 0.31f, 0.22f, 0.46f, -0.5f, 0.05f, 0.035f, 0.05f, { 17, 8 } },
};

static void Bark(M3dCut cut, M3dRect r, float x, float z, float foot, float neck, float up, float lean, int corners)
{
    const M3dHoop h[] = {
        { x, -0.06f, z, foot * 1.7f, foot * 1.7f, r.y1 - 1, r.x0, r.x1, 0.7f }, { x, 0.07f, z, foot, foot, r.y1 - 6, r.x0, r.x1, 0.85f },
        { x + lean * 0.6f, up * 0.55f, z, (foot + neck) * 0.5f, (foot + neck) * 0.5f, (r.y0 + r.y1) * 0.5f, r.x0, r.x1, 0.9f }, { x + lean, up, z, neck, neck, r.y0, r.x0, r.x1, 0.6f },
    };
    M3dHoops(cut, h, 4, corners, 0);
}

static void Trees(int f)
{
    for (size_t i = 0; i < sizeof kTree / sizeof *kTree; i++) {
        const Tree *t = &kTree[i];
        M3dBodyBegin((M3dCut)t->cut, f);
        const M3dRect bark = M3dPieceOf((M3dCut)t->cut, t->trunk[0], t->trunk[1], t->trunk[2], t->trunk[3]), leaves = M3dPieceOf((M3dCut)t->leaves, t->crown[0], t->crown[1], t->crown[2], t->crown[3]);
        Bark((M3dCut)t->cut, bark, 0, 0, t->foot, t->neck, t->up - t->tall * 0.5f, t->lean, f == kFine ? 6 : 4);
        const M3dCrown c = { (M3dCut)t->leaves, leaves, t->lean, t->up, 0, t->wide, t->tall, t->size, t->lowest, t->many[f], f == kFine ? 7 : 4 };
        M3dCrownOf(&c);
        kM3dBody[t->cut].low = t->up - t->tall;
    }
    /* Three that stand together. */
    static const struct { uint8_t cut, like; } kGroup[] = { { kCutPlum4, 1 }, { kCutAutumn, 5 } };
    static const float kPlace[3][4] = { { -0.22f, -0.12f, 0.50f, 0.56f }, { 0.20f, -0.16f, 0.56f, 0.60f }, { 0.04f, 0.22f, 0.40f, 0.50f } };       /* x, z, how high, how large */
    for (size_t i = 0; i < sizeof kGroup / sizeof *kGroup; i++) {
        const Tree *t = &kTree[kGroup[i].like];
        M3dBodyBegin((M3dCut)kGroup[i].cut, f);
        const M3dRect bark = M3dPieceOf((M3dCut)t->cut, t->trunk[0], t->trunk[1], t->trunk[2], t->trunk[3]), leaves = M3dPieceOf((M3dCut)t->cut, t->crown[0], t->crown[1], t->crown[2], t->crown[3]);
        for (int k = 0; k < 3; k++) {
            const float *p = kPlace[k], s = p[3];
            Bark((M3dCut)t->cut, bark, p[0], p[1], t->foot * s, t->neck * s, p[2] - t->tall * 0.5f * s, 0, f == kFine ? 5 : 3);
            const M3dCrown c = { (M3dCut)t->cut, leaves, p[0], p[2], p[1], t->wide * s, t->tall * s, t->size * s, t->lowest, f == kFine ? 11 : 5, f == kFine ? 6 : 4 };
            M3dCrownOf(&c);
        }
        kM3dBody[kGroup[i].cut].low = 0.25f;
    }
}

/* ---- palms ---- */

static void Palm(M3dCut name, int f, float lean, float up)
{
    M3dBodyBegin(name, f);
    const M3dRect bark = { 258, 552, 271, 590 };
    const M3dHoop h[] = {
        { 0, -0.06f, 0, 0.13f, 0.13f, 589, bark.x0, bark.x1, 0.9f }, { 0, 0.10f, 0, 0.115f, 0.115f, 580, bark.x0, bark.x1, 1 }, { lean * 0.12f, up * 0.35f, 0, 0.09f, 0.09f, 570, bark.x0 + 1, bark.x1 - 1, 1 },
        { lean * 0.45f, up * 0.7f, 0, 0.07f, 0.07f, 558, 257, 267, 0.95f }, { lean, up, 0, 0.045f, 0.045f, 552, 257, 265, 0.6f },
    };
    M3dHoops(kCutPalm, h, 5, f == kFine ? 7 : 4, 0);
    const float at[3] = { lean, up - 0.01f, 0 };
    /* The old ones hang, the young ones stand; no two alike. */
    const int old = f == kFine ? 9 : 6, young = f == kFine ? 5 : 0, parts = f == kFine ? 5 : 2, own = name == kCutPalm ? 0 : 300;
    for (int i = 0; i < old; i++) {
        const float long_ = 0.56f + 0.26f * M3dDie(own + i + 31), age = M3dDie(own + i + 51);
        M3dFrond(kCutFrondPalm, at, ((float)i + 0.75f * M3dDie(own + i + 11)) * 2 * kPi / (float)old, long_, 0.75f - 0.75f * age, -1.05f - 0.45f * age, f == kFine ? 0.15f : 0.19f, parts, 1.02f - 0.24f * age);
    }
    for (int i = 0; i < young; i++) M3dFrond(kCutFrondPalm, at, ((float)i + 0.8f * M3dDie(own + i + 71)) * 2 * kPi / (float)young, 0.36f + 0.16f * M3dDie(own + i + 91), 1.25f, -0.55f, 0.12f, 4, 1.10f);
    kM3dBody[name].low = up - 0.35f;
}

/* ---- the jungle ---- */

/* The rooms show its roof of leaves from above and never what carries it: a trunk on roots like boards, the bark that of the palms, and branches that hold up
 * several tiers. up, x, z, wide, tall, size of the tufts, how many near and far. */
typedef struct Tier { float up, x, z, wide, tall, size; uint8_t many[2]; } Tier;
static void Canopy(M3dCut name, int f, M3dCut leaves, M3dRect r, const Tier *tier, int tiers, float neck, float lean, int flowers)
{
    M3dBodyBegin(name, f);
    const float foot = 0.040f, x0 = 258, x1 = 271;
    const M3dHoop h[] = { { 0, -0.05f, 0, foot * 1.35f, foot * 1.35f, 589, x0, x1, 0.50f }, { 0, 0.10f, 0, foot, foot, 582, x0, x1, 0.62f }, { lean * 0.5f, neck * 0.6f, 0, foot * 0.8f, foot * 0.8f, 568, x0, x1, 0.62f }, { lean, neck, 0, foot * 0.7f, foot * 0.7f, 556, x0, x1, 0.42f } };
    M3dHoops(kCutPalm, h, 4, f == kFine ? 6 : 4, 0);
    if (f == kFine) for (int i = 0; i < 5; i++) {
        /* Its roots, and the branches to the tiers. */
        const float a = ((float)i + 0.4f * M3dDie(i + 40)) * 2 * kPi / 5, c = cosf(a), s = sinf(a);
        const int t = M3dBodyDotAt(c * foot * 0.8f, 0.17f, s * foot * 0.8f, 260, 560, 0.6f), o = M3dBodyDotAt(c * 0.15f, -0.05f, s * 0.15f, 270, 588, 0.5f), n = M3dBodyDotAt(0, -0.05f, 0, 258, 588, 0.45f);
        M3dBodySideOf(t, o, n, kCutPalm, kBothSides);
        if (i >= tiers) continue;
        const float dx = tier[i].x - lean, dz = tier[i].z, far = sqrtf(dx * dx + dz * dz);
        if (far < 0.05f) continue;
        const M3dHoop arm[] = { { lean * 0.8f, neck * 0.72f, 0, 0.022f, 0.022f, 580, x0, x1, 0.55f }, { tier[i].x, tier[i].up - tier[i].tall * 0.4f, tier[i].z, 0.012f, 0.012f, 560, x0, x1, 0.45f } };
        M3dHoops(kCutPalm, arm, 2, 4, 0);
    }
    float low = 9;
    for (int i = 0; i < tiers; i++) {
        const Tier *t = &tier[i];
        const M3dCrown c = { leaves, r, t->x, t->up, t->z, t->wide, t->tall, t->size, -0.12f, t->many[f], f == kFine ? 7 : 4 };
        M3dCrownOf(&c);
        low = M3dLeast(low, t->up - t->tall);
    }
    for (int i = 0; i < flowers; i++) {
        const Tier *t = &tier[i % tiers];
        const float a = 0.8f + (float)i * 2.4f, y = 0.55f + 0.3f * M3dDie(i + 60), w = sqrtf(1 - y * y), facing[3] = { cosf(a) * w, y + 0.5f, sinf(a) * w };
        const float p[3] = { t->x + cosf(a) * w * (t->wide + 0.05f), t->up + y * t->tall + 0.05f, t->z + sinf(a) * w * (t->wide + 0.05f) };
        M3dTuft(i & 1 ? kCutFlowerWhite : kCutFlower, (M3dRect){ 0, 0, 0, 0 }, p, facing, 0.10f, 0.02f, 1, f == kFine ? 6 : 4);
    }
    kM3dBody[name].low = low;
}

static void Jungle(int f)
{
    const M3dRect all = { 0, 0, 0, 0 };
    static const Tier kBroad[] = { { 0.70f, 0.02f, 0.00f, 0.24f, 0.13f, 0.34f, { 9, 5 } }, { 0.56f, 0.24f, 0.10f, 0.20f, 0.09f, 0.29f, { 7, 4 } }, { 0.53f, -0.22f, 0.15f, 0.21f, 0.09f, 0.30f, { 7, 4 } }, { 0.57f, -0.05f, -0.25f, 0.21f, 0.09f, 0.30f, { 7, 4 } } };
    static const Tier kSlim[] = { { 0.92f, 0.03f, 0.00f, 0.25f, 0.14f, 0.38f, { 10, 6 } }, { 0.70f, 0.20f, 0.16f, 0.20f, 0.09f, 0.32f, { 7, 4 } }, { 0.74f, -0.20f, -0.12f, 0.21f, 0.09f, 0.32f, { 7, 4 } } };
    Canopy(kCutFernTree, f, kCutFernBush, all, kBroad, 4, 0.62f, 0.02f, 3);
    Canopy(kCutFernFlower, f, kCutFernBush, all, kSlim, 3, 0.84f, 0.03f, 5);
}

/* Low leaves on the ground. */
static void Bush(M3dCut name, int f, M3dCut leaves, M3dRect r, float up, float tall, float size, int many)
{
    M3dBodyBegin(name, f);
    const M3dCrown c = { leaves, r, 0, up, 0, 0.29f, tall, size, -0.25f, f == kFine ? many : many * 3 / 5, f == kFine ? 7 : 4 };
    M3dCrownOf(&c);
    kM3dBody[name].low = 0;
}

void M3dFloraShape(int f)
{
    const M3dRect all = { 0, 0, 0, 0 };
    Trees(f);
    Palm(kCutPalm, f, -0.22f, 1.00f), Palm(kCutPalm2, f, 0.10f, 1.18f);
    Jungle(f);
    Bush(kCutFernBush, f, kCutFernBush, all, 0.30f, 0.26f, 0.46f, 12);
    Bush(kCutShrub, f, kCutShrub, M3dPieceOf(kCutShrub, 0, 0, 112, 78), 0.24f, 0.20f, 0.50f, 12);
    Bush(kCutShrub2, f, kCutShrub, M3dPieceOf(kCutShrub, 14, 4, 92, 60), 0.26f, 0.22f, 0.56f, 8);
    M3dBodyBegin(kCutTuftJ, f);
    const float at[3] = { 0, 0.12f, 0 };
    for (int i = 0; i < 7; i++) M3dFrond(kCutFrondFern, at, ((float)i + 0.5f * M3dDie(i + 90)) * 2 * kPi / 7, 0.62f, 0.9f, -0.7f, 0.13f, f == kFine ? 3 : 2, 0.95f);
    /* Blades of grass, leaning outward. */
    M3dBodyBegin(kCutTuft, f);
    for (int i = 0; i < 6; i++) { const float a = (float)i * kPi / 3 + 0.3f, facing[3] = { cosf(a), 0.30f, sinf(a) }, p[3] = { cosf(a) * 0.03f, 0.30f, sinf(a) * 0.03f }; M3dTuft(kCutTuft, all, p, facing, 0.62f + 0.2f * M3dDie(i + 140), 0.02f, 1, 4); }
    /* The dry bushes of the shore: twigs without a leaf. */
    M3dBodyBegin(kCutDryBush, f);
    for (int i = 0; i < 6; i++) { const float a = (float)i * kPi / 3 + 0.3f, facing[3] = { cosf(a), 0.30f, sinf(a) }, p[3] = { cosf(a) * 0.03f, 0.30f, sinf(a) * 0.03f }; M3dTuft(kCutDryBush, all, p, facing, 0.78f + 0.2f * M3dDie(i + 140), 0.02f, 1, 4); }
}
