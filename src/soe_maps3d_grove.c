/*
 * 3D maps, the flights: which country lies where, and what grows there (docs/renderer/flight.md, *Trees*). The map paints every wood alike; the rooms do
 * not: ferns and palms in the jungle, magenta crowns west of the castles, a black forest between them, gold-green trees round the pyramid. So a wood here is
 * planted with the trees of the rooms that lie there (everscript-vscode docs/map-format/world-map.md), each a body made after its picture (soe_maps3d_flora.c).
 * Which place gets which is dice, but always the same dice, so they stand still.
 */
#include "soe_maps3d_flight.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_bodies.h"
#include "soe_maps3d_model.h"

enum { kCell = 4, kPlot = 16 };

static uint32_t Mixed(int x, int y, int salt)
{
    uint32_t h = (uint32_t)x * 0x8DA6B343u ^ (uint32_t)y * 0xD8163841u ^ (uint32_t)salt * 0xCB1AB31Fu;
    h = (h ^ h >> 13) * 0x5BD1E995u;
    return h ^ h >> 15;
}
static float Dice(int x, int y, int salt) { return (float)(Mixed(x, y, salt) & 0xFFFF) / 65535.0f; }

/* ---- the countries ---- */

/* The first one a place lies in. round: an ellipse in that box. */
typedef struct Area { int16_t x0, z0, x1, z1; uint8_t round, is; } Area;
static const Area kArea[] = {
    { 789, 253, 843, 299, 0, kBazaar }, { 774, 212, 896, 308, 0, kNobilia },
    { 526, 300, 596, 354, 1, kFireland }, { 572, 382, 634, 474, 1, kPanland }, { 600, 312, 682, 412, 1, kSwamp }, { 598, 484, 658, 520, 1, kFalls }, { 484, 268, 736, 506, 1, kJungle },
    { 490, 640, 562, 706, 1, kCamp }, { 700, 636, 830, 720, 0, kCoast }, { 640, 40, 1024, 640, 0, kDesert }, { 460, 500, 800, 830, 0, kAntiqua },
    { 226, 274, 292, 364, 0, kKeeps }, { 346, 274, 418, 362, 0, kKeeps }, { 284, 314, 394, 446, 1, kForest }, { 204, 88, 420, 262, 1, kMarshes }, { 212, 430, 410, 560, 0, kWellwood }, { 100, 10, 470, 560, 0, kPlateau },
};

M3dCountry M3dCountryAt(float x, float z)
{
    for (size_t i = 0; i < sizeof kArea / sizeof *kArea; i++) {
        const Area *a = &kArea[i];
        const float cx = (float)(a->x0 + a->x1) * 0.5f, cz = (float)(a->z0 + a->z1) * 0.5f, dx = M3dNearby(x - cx) / ((float)(a->x1 - a->x0) * 0.5f), dz = M3dNearby(z - cz) / ((float)(a->z1 - a->z0) * 0.5f);
        if (a->round ? dx * dx + dz * dz < 1 : dx * dx * dx * dx + dz * dz * dz * dz < 1) return (M3dCountry)a->is;
    }
    return kWild;
}

/* What grows in a wood, how often (of 100, the last one the rest) and how wide; bush: where a meadow has a green dot. light: 128 as drawn. */
typedef struct Sort { uint8_t cut, often; float wide; } Sort;
typedef struct Wood { Sort tree[4]; Sort bush; uint8_t light, thin; } Wood;                /* thin: broad trees, only every other plot has one */
static const Wood kWood[kCountries] = {
    [kWild] = { { { kCutRound, 60, 6.2f }, { kCutOlive, 80, 6.4f }, { kCutShrub, 100, 6.4f } }, { kCutShrub2, 60, 3.2f }, 124 },
    [kJungle] = { { { kCutFernTree, 56, 10.0f }, { kCutFernFlower, 76, 8.0f }, { kCutPalm, 90, 6.0f }, { kCutPalm2, 100, 6.4f } }, { kCutTuftJ, 55, 2.2f }, 122, 1 },
    [kFireland] = { { { kCutFernTree, 50, 9.0f }, { kCutFernFlower, 78, 7.6f }, { kCutPalm, 100, 5.8f } }, { kCutTuftJ, 55, 2.2f }, 112, 1 },
    [kPanland] = { { { kCutFernTree, 70, 9.2f }, { kCutPalm, 84, 5.6f }, { kCutFernBush, 100, 5.2f } }, { kCutTuftJ, 40, 2.0f }, 118, 1 },
    [kSwamp] = { { { kCutFernTree, 50, 9.4f }, { kCutPalm2, 74, 6.0f }, { kCutFernFlower, 100, 7.8f } }, { kCutTuftJ, 60, 2.4f }, 104, 1 },
    [kPlateau] = { { { kCutPlum, 40, 6.2f }, { kCutPlum2, 80, 6.2f }, { kCutPlum4, 100, 9.0f } }, { kCutShrub2, 50, 2.8f }, 128 },
    [kForest] = { { { kCutRound, 70, 6.6f }, { kCutShrub, 100, 6.8f } }, { kCutShrub2, 50, 2.8f }, 74 },
    [kWellwood] = { { { kCutRound, 74, 6.4f }, { kCutShrub, 90, 6.4f }, { kCutPlum2, 100, 6.0f } }, { kCutShrub2, 60, 3.0f }, 116 },
    [kMarshes] = { { { kCutRound, 60, 6.2f }, { kCutShrub, 100, 6.4f } }, { kCutShrub2, 50, 2.8f }, 96 },
    [kKeeps] = { { { kCutRound, 50, 5.4f }, { kCutOlive, 100, 5.4f } }, { kCutShrub2, 50, 2.6f }, 110 },
    [kAntiqua] = { { { kCutOlive, 34, 6.4f }, { kCutOlive2, 64, 7.0f }, { kCutShrub, 100, 7.0f } }, { kCutShrub2, 60, 3.0f }, 128 },
    [kCamp] = { { { kCutAutumn2, 70, 7.0f }, { kCutAutumn, 100, 10.5f } }, { kCutTuft, 60, 2.2f }, 128 },
    [kCoast] = { { { kCutDryBush, 60, 2.4f }, { kCutOlive, 100, 5.4f } }, { kCutDryBush, 34, 1.7f }, 124 },
    [kDesert] = { { { kCutOlive, 100, 6.2f } }, { kCutTuft, 50, 2.0f }, 128 },
    [kFalls] = { { { kCutOlive, 50, 6.0f }, { kCutPalm, 70, 5.6f }, { kCutShrub, 100, 5.6f } }, { kCutTuftJ, 50, 2.2f }, 118 },
    [kNobilia] = { { { kCutRound, 100, 5.4f } }, { kCutRound, 30, 4.4f }, 128 },
};

/* ---- planting ---- */

int M3dCardAt(M3dLand *l, M3dCut cut, float x, float up, float z, float wide)
{
    if (l->cards == l->card_room) {
        const int more = l->card_room ? l->card_room * 2 : 16384;
        M3dCard *c = realloc(l->card, (size_t)more * sizeof *c);
        if (!c) return 0;
        l->card = c, l->card_room = more;
    }
    l->card[l->cards++] = (M3dCard){ x, up, z, wide, (uint8_t)cut, 0, 128, 0 };
    return 1;
}

/* For its shadow, and for who flies over it. */
static void Cast(M3dLand *l, const M3dCard *c)
{
    const M3dBody *b = &kM3dBody[c->cut];
    const float top = b->tall * c->wide, low = b->low * c->wide, wide = b->reach * c->wide * 0.86f, mid = c->up + (low + top) * 0.5f, cap = (top - low) * 0.5f;
    for (int j = M3dFloor((c->z - wide) * 2); j <= M3dCeil((c->z + wide) * 2); j++) for (int i = M3dFloor((c->x - wide) * 2); i <= M3dCeil((c->x + wide) * 2); i++) {
        const float dx = ((float)i + 0.5f) * 0.5f - c->x, dz = ((float)j + 0.5f) * 0.5f - c->z, r = (dx * dx + dz * dz) / (wide * wide);
        float *s = &l->solid[(size_t)(j & (kSolidSize - 1)) * kSolidSize + (size_t)(i & (kSolidSize - 1))];
        if (r < 1) *s = M3dMost(*s, mid + cap * sqrtf(1 - r));
    }
}

static void Plant(M3dLand *l, const Sort *of, float x, float z, int light, int cx, int cz)
{
    const uint32_t own = Mixed(cx, cz, 17);
    const float size = 0.86f + 0.28f * Dice(cx, cz, 16);
    if (!M3dCardAt(l, (M3dCut)of->cut, x, M3dLandUp(l->up, x, z) - 0.15f, z, of->wide * size)) return;
    M3dCard *c = &l->card[l->cards - 1];
    c->turn = (uint8_t)(own >> 5), c->light = (uint8_t)((float)light * (0.90f + 0.20f * Dice(cx, cz, 19))), c->wind = 128;
    Cast(l, c);
}

static const Sort *Pick(const Wood *w, float dice)
{
    const Sort *s = w->tree;
    while (dice * 100 > (float)s->often && s[1].cut && s < w->tree + 3) s++;
    return s;
}

static int Free(const M3dLand *l, float x, float z)
{
    for (int i = 0; i < l->fires; i++) { const float dx = x - l->fire[i].x, dz = z - l->fire[i].z; if (dx * dx + dz * dz < 30) return 0; }
    const float stands = l->solid[(size_t)(M3dFloor(z * 2) & (kSolidSize - 1)) * kSolidSize + (size_t)(M3dFloor(x * 2) & (kSolidSize - 1))];
    return stands < M3dLandUp(l->up, x, z) + 0.8f;
}

/* All cards plot by plot. */
static void Sorted(M3dLand *l)
{
    M3dCard *to = malloc((size_t)(l->cards ? l->cards : 1) * sizeof *to);
    static int at[kPlots * kPlots + 1];
    memset(at, 0, sizeof at);
#define PlotOf(c) (((M3dFloor((c)->z) & kLandMask) / kPlot) * kPlots + (M3dFloor((c)->x) & kLandMask) / kPlot)
    for (int i = 0; i < l->cards; i++) at[PlotOf(&l->card[i]) + 1]++;
    for (int i = 0; i < kPlots * kPlots; i++) at[i + 1] += at[i];
    memcpy(l->plot, at, sizeof at);
    if (!to) { l->cards = 0; memset(l->plot, 0, sizeof l->plot); return; }
    for (int i = 0; i < l->cards; i++) to[at[PlotOf(&l->card[i])]++] = l->card[i];
#undef PlotOf
    free(l->card);
    l->card = to, l->card_room = l->cards ? l->cards : 1;
}

void M3dGrovePlant(M3dLand *l)
{
    for (int i = 0; i < l->cards; i++) Cast(l, &l->card[i]);             /* columns, statues and what else the landmarks brought */
    /* What stands there before the first tree does. */
    static uint8_t taken[kLandSize / kCell][kLandSize / kCell];
    for (int cz = 0; cz < kLandSize / kCell; cz++) for (int cx = 0; cx < kLandSize / kCell; cx++)
        taken[cz][cx] = (uint8_t)!Free(l, ((float)cx + 0.2f + 0.6f * Dice(cx, cz, 7)) * kCell, ((float)cz + 0.2f + 0.6f * Dice(cx, cz, 8)) * kCell);
    for (int cz = 0; cz < kLandSize / kCell; cz++) for (int cx = 0; cx < kLandSize / kCell; cx++) {
        const float x = ((float)cx + 0.2f + 0.6f * Dice(cx, cz, 7)) * kCell, z = ((float)cz + 0.2f + 0.6f * Dice(cx, cz, 8)) * kCell, dice = Dice(cx, cz, 15), other = Dice(cx, cz, 21);
        const int i = M3dLandAt(M3dFloor(x), M3dFloor(z)), tile = l->tile[(cz * kCell >> 3) * kLandTiles + (cx * kCell >> 3)];
        const M3dCountry at = M3dCountryAt(x + 14 * (Dice(cx >> 1, cz >> 1, 22) - 0.5f), z + 14 * (Dice(cx >> 1, cz >> 1, 23) - 0.5f));
        const Wood *w = &kWood[at];
        if (M3dCountryAt(x, z) == kBazaar) continue;                    /* not a blade grows there */
        if (tile == 0x0F && !(cx & 1) && !(cz & 1)) {
            const int dark = at == kJungle || at == kFireland || at == kPanland || at == kSwamp;
            const Sort stone = { dark ? kCutCone : dice < 0.5f ? kCutStump : kCutStump2, 100, dark ? 2.4f : dice < 0.5f ? 2.6f : 4.2f };
            Plant(l, &stone, (float)(cx * kCell) + 3.6f, (float)(cz * kCell) + 3.6f, 128, cx, cz), l->card[l->cards - 1].wind = 0;
            continue;
        }
        if (taken[cz][cx] || l->soft[kSoftWater][i] > 60 || l->soft[kSoftTar][i] > 30 || l->soft[kSoftRock][i] > 150) continue;
        /* Nothing hides the bed of the river that has dried up. */
        if (l->soft[kSoftDry][i] > 20 || l->soft[kSoftDry][M3dLandAt((int)x, (int)z - 5)] > 100 || l->soft[kSoftDry][M3dLandAt((int)x + 3, (int)z)] > 100 || l->soft[kSoftDry][M3dLandAt((int)x - 3, (int)z)] > 100) continue;
        if (l->soft[kSoftWood][i] > 118) {
            if (!w->thin || !((cx + cz) & 1)) Plant(l, Pick(w, dice), x, z, w->light, cx, cz);
            continue;
        }
        if (l->kind[i] != kLandGround || l->soft[kSoftSand][i] > 90 || l->soft[kSoftPaved][i] > 60) continue;
        int green = 0;
        for (int k = 0; k < 9; k++) green += l->dot[M3dLandAt(M3dFloor(x) + k % 3 - 1, M3dFloor(z) + k / 3 - 1)] >> 3 == 6;
        if (green >= 2 && dice * 100 < (float)w->bush.often) Plant(l, &w->bush, x, z, w->light, cx, cz);
        else if ((at == kJungle || at == kSwamp) && l->soft[kSoftCliff][i] < 20 && other > 0.88f) { static const Sort kLone = { kCutPalm2, 100, 5.0f }; Plant(l, &kLone, x, z, 128, cx, cz); }
    }
    Sorted(l);
}
