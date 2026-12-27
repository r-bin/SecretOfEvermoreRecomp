/*
 * 3D maps, the flights: pointed rocks (docs/renderer/flight.md, *Landmarks*). The land is a sheet and finer than a dot nowhere; what is to stand sharp against the sky
 * is built: the crown round the volcano's crater, as its room 0x52 shows it from the south.
 */
#include "soe_maps3d_mason.h"

#include <math.h>

#include "soe_maps3d_model.h"

static float Dice(int salt)
{
    uint32_t h = (uint32_t)salt * 0xCB1AB31Fu ^ 0x51D7348Du;
    h = (h ^ h >> 13) * 0x5BD1E995u;
    return (float)((h ^ h >> 15) & 0xFFFF) / 65535.0f;
}

void M3dPeak(M3dMason *m, float x, float z, float low, float top, float wide, float lean_x, float lean_z, int salt, const M3dStuff *of)
{
    enum { kEdges = 7, kRows = 4 };
    static const float kIn[kRows] = { 1.25f, 0.86f, 0.52f, 0.20f }, kAt[kRows] = { 0, 0.34f, 0.68f, 0.90f };
    float was[kEdges][3], is[kEdges][3];
    const float tip[3] = { x + lean_x, top, z + lean_z };
    for (int j = 0; j < kRows; j++) {
        for (int i = 0; i < kEdges; i++) {
            /* Ridges and furrows by turns, each edge at a height of its own. */
            const float a = ((float)i + 0.6f * (Dice(salt + i) - 0.5f)) * 6.2831853f / kEdges, r = wide * kIn[j] * ((i & 1) ? 0.74f : 1.12f) * (0.86f + 0.28f * Dice(salt + i * 3 + j * 17));
            const float t = kAt[j] + (j ? 0.11f * (Dice(salt + i * 5 + j * 11) - 0.5f) : 0);
            is[i][0] = x + lean_x * t * t + cosf(a) * r, is[i][1] = low + (top - low) * t, is[i][2] = z + lean_z * t * t + sinf(a) * r;
        }
        for (int i = 0; i < kEdges; i++) {
            const int n = (i + 1) % kEdges;
            if (j) M3dThreeSided(m, is[n], is[i], was[i], of), M3dThreeSided(m, is[n], was[i], was[n], of);
            if (j == kRows - 1) M3dThreeSided(m, tip, is[i], is[n], of);
        }
        for (int i = 0; i < kEdges; i++) for (int k = 0; k < 3; k++) was[i][k] = is[i][k];
    }
}

/* How high the rim stands over the lava, all round it, as its room draws it from the south: degrees (0 the east, 90 the south), height. Between two of them it
 * runs straight, so what is a point there is one here. */
static const float kRim[][2] = {
    { 0, 9.6f }, { 9, 6.2f }, { 17, 6.8f }, { 25, 4.0f }, { 33, 2.4f }, { 39, 4.6f }, { 46, 1.7f }, { 53, 3.7f }, { 60, 1.3f }, { 68, 3.6f }, { 76, 1.5f }, { 84, 4.0f }, { 93, 1.4f }, { 101, 3.4f }, { 109, 1.3f },
    { 118, 4.3f }, { 126, 2.0f }, { 135, 5.0f }, { 143, 3.6f }, { 152, 7.2f }, { 161, 8.4f }, { 169, 12.0f }, { 177, 12.6f }, { 186, 15.4f }, { 194, 13.8f }, { 201, 10.6f }, { 209, 13.4f }, { 219, 8.6f },
    { 228, 6.0f }, { 236, 7.8f }, { 245, 6.4f }, { 256, 8.6f }, { 268, 8.2f }, { 280, 6.8f }, { 292, 5.4f }, { 302, 7.4f }, { 311, 9.2f }, { 321, 9.6f }, { 332, 13.2f }, { 341, 10.0f }, { 349, 10.8f }, { 360, 9.6f },
};

void M3dPeaks(M3dLand *l)
{
    static const M3dStuff kRock = kMadeOf(kCutPeak, 140, 5), kTops = kMadeOf(kCutPeak, 196, 5), kPit = kMadeOf(kCutCrag, 130, 6);
    enum { kPoints = (int)(sizeof kRim / sizeof *kRim) - 1, kRows = 6 };
    M3dMason m;
    if (!M3dMasonBegin(&m, l, l->crater_x, l->crater_z, 0, kAlways)) return;
    const float lava = 24 - m.up;
    float at[kPoints][kRows][3];
    for (int i = 0; i < kPoints; i++) {
        const float a = kRim[i][0] * 0.01745329f, c = cosf(a), s = sinf(a), h = kRim[i][1], before = kRim[(i + kPoints - 1) % kPoints][1], after = kRim[i + 1][1];
        /* What stands out above its neighbours is a rib and goes down the slope as one; what lies between two of them is a furrow. */
        const float rib = M3dClamp((h - (before + after) * 0.5f) * 0.45f, -1, 1), crest = 9.7f + h * 0.10f + 0.5f * rib;
        /* From the lava up to the crest, and down outside to below the ground: how far out, how high. */
        const float row[kRows][2] = {
            { 7.6f, -0.8f }, { 8.8f - 0.5f * rib + h * 0.02f, h * 0.46f }, { crest, h }, { crest + 0.5f + h * 0.10f + 0.35f * rib, h * 0.74f }, { crest + 1.6f + h * 0.30f + 1.1f * rib, h * 0.30f - 0.6f }, { crest + 4.6f + h * 0.52f + 1.6f * rib, 0 },
        };
        for (int j = 0; j < kRows; j++) {
            const float turn = j == 1 || j == 4 ? 0.05f * (Dice(i * 7 + j) - 0.5f) : 0, r = row[j][0] * (j == 0 || j == 2 ? 1 : 0.97f + 0.06f * Dice(i * 13 + j * 5));
            at[i][j][0] = (c - s * turn) * r, at[i][j][2] = (s + c * turn) * r, at[i][j][1] = lava + row[j][1];
        }
        at[i][kRows - 1][1] = M3dLeast(M3dLandUp(l->up, m.x + at[i][kRows - 1][0], m.z + at[i][kRows - 1][2]) - m.up - 1.2f, at[i][kRows - 2][1] - 1);
    }
    for (int i = 0; i < kPoints; i++) for (int j = 0; j < kRows - 1; j++) {
        const int n = (i + 1) % kPoints;
        const M3dStuff *of = j == 2 ? &kTops : j == 0 ? &kPit : &kRock;
        const float *a = at[n][j + 1], *b = at[i][j + 1], *c = at[i][j], *d = at[n][j];
        /* Cut along the ridge, not across it. */
        if (kRim[i][1] > kRim[n][1]) M3dThreeSided(&m, b, a, c, of), M3dThreeSided(&m, a, d, c, of); else M3dThreeSided(&m, b, a, d, of), M3dThreeSided(&m, b, d, c, of);
    }
    /* Shoulders on the slopes: which way, how far out, how high over the lava, how broad. */
    static const float kShoulder[][4] = { { 176, 17.5f, 4.6f, 3.0f }, { 207, 18.5f, 2.6f, 2.8f }, { 345, 17.0f, 2.8f, 2.8f }, { 122, 17.0f, -2.4f, 2.6f }, { 62, 17.5f, -3.0f, 2.8f }, { 298, 17.0f, -0.6f, 2.8f }, { 92, 20.0f, -5.4f, 2.6f }, { 28, 19.0f, -3.6f, 2.4f } };
    for (int i = 0; i < (int)(sizeof kShoulder / sizeof *kShoulder); i++) {
        const float *p = kShoulder[i], a = p[0] * 0.01745329f, x = cosf(a) * p[1], z = sinf(a) * p[1];
        M3dPeak(&m, x, z, M3dLeast(M3dLandUp(l->up, m.x + x, m.z + z) - m.up, lava + p[2] - 3) - 3.2f, lava + p[2], p[3], -cosf(a) * 1.2f, -sinf(a) * 1.2f, i * 31, &kRock);
    }
    M3dMasonEnd(&m);
}
