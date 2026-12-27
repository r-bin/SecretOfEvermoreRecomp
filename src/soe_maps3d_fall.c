/*
 * 3D maps, the flights: where the river of the jungle comes down (docs/renderer/flight.md, *Landmarks*), after its room 0x6B: a sheet of pale, speckled water, as
 * broad as it is even, from a deep blue river over a jagged lip down between black rocks. The shelf it falls from is made higher there in soe_maps3d_land.c.
 */
#include "soe_maps3d_mason.h"

#include <math.h>
#include <stddef.h>

#include "soe_maps3d_model.h"

static float Dice(int salt)
{
    uint32_t h = (uint32_t)salt * 0xCB1AB31Fu ^ 0x3A8F05C5u;
    h = (h ^ h >> 13) * 0x5BD1E995u;
    return (float)((h ^ h >> 15) & 0xFFFF) / 65535.0f;
}

/* Black rocks with points, on both sides of it, in it and at its foot: where, how high it begins and ends (0 the pool, 1 the lip), how thick, which way it leans. */
typedef struct Rock { float x, z, low, top, wide, lean_x, lean_z; } Rock;
static const Rock kRocks[] = {
    { -5.9f, 0.2f, -0.2f, 1.02f, 1.7f, 0.4f, -1.2f }, { -5.9f, -4.4f, 0.8f, 1.50f, 1.6f, 0.7f, 0.5f }, { -8.2f, -2.6f, 0.7f, 1.66f, 2.6f, 0.9f, 0.7f }, { -8.2f, 1.4f, -0.2f, 0.84f, 2.1f, 0.2f, -1.4f }, { -11.6f, -2.4f, 0.7f, 1.46f, 2.4f, -0.8f, 0.6f }, { -11.4f, 1.8f, -0.2f, 0.62f, 2.0f, 0.3f, -1.0f },
    { 5.9f, 0.0f, -0.2f, 1.10f, 1.8f, -0.4f, -1.2f }, { 6.0f, -4.6f, 0.8f, 1.44f, 1.5f, -0.7f, 0.4f }, { 8.4f, -2.8f, 0.7f, 1.52f, 2.5f, -0.8f, 0.8f }, { 8.4f, 1.6f, -0.2f, 0.72f, 2.2f, -0.2f, -1.2f }, { 11.7f, -2.6f, 0.7f, 1.70f, 2.7f, 0.9f, 0.5f }, { 11.6f, 1.6f, -0.2f, 0.92f, 1.9f, 0, -1.4f },
    { 4.7f, 1.2f, 0.25f, 0.66f, 1.0f, -1.2f, 1.0f }, { -4.8f, 4.2f, -0.2f, 0.30f, 1.3f, 0.2f, 0.4f }, { -2.9f, 5.3f, -0.2f, 0.17f, 0.9f, 0.2f, 0.2f }, { 4.6f, 4.6f, -0.2f, 0.24f, 1.2f, -0.2f, 0.3f }, { 6.1f, 6.4f, -0.2f, 0.15f, 1.0f, 0, 0.2f },
};

void M3dFall(M3dLand *l)
{
    static const M3dStuff kWater = kFlowing(kCutFall, 158, 5, 95), kLip = kFlowing(kCutFall, 186, 5, 95), kRock = kMadeOf(kCutFallRock, 190, 6), kPale = kMadeOf(kCutFallRock, 250, 6);
    enum { kAcross = 14, kDown = 10 };
    M3dMason m;
    if (!M3dMasonBegin(&m, l, l->fall_x, l->fall_z + 3, 0, kAlways)) return;
    const float top = M3dLandUp(l->up, m.x, m.z - 6) - m.up + 0.25f, base = M3dLandUp(l->up, m.x, m.z + 7) - m.up, tall = top - base;
    float at[kDown + 1][kAcross + 1][3];
    for (int j = 0; j <= kDown; j++) for (int i = 0; i <= kAcross; i++) {
        /* It leaves the lip level and falls ever steeper, in ropes that swell on the way. */
        const float t = j ? (float)(j - 1) / (kDown - 1) : 0, u = (float)i / kAcross * 2 - 1, ropes = 0.30f * sinf(u * 9 + 1.3f) + 0.18f * sinf(u * 17 + 0.4f);
        at[j][i][0] = u * (4.5f + 0.5f * t), at[j][i][1] = j ? top - tall * t * t - (j == kDown ? 0.4f : 0) : top + 0.02f, at[j][i][2] = j ? -3.2f + 0.5f * Dice(i) + 5.8f * t + ropes * (0.3f + t) - 0.9f * u * u * t : -5.8f;
    }
    for (int j = 0; j < kDown; j++) for (int i = 0; i < kAcross; i++) M3dFourSided(&m, at[j][i], at[j][i + 1], at[j + 1][i + 1], at[j + 1][i], j < 2 ? &kLip : &kWater);
    for (size_t i = 0; i < sizeof kRocks / sizeof *kRocks; i++) {
        const Rock *r = &kRocks[i];
        M3dPeak(&m, r->x, r->z, base + tall * r->low, base + tall * r->top, r->wide, r->lean_x, r->lean_z, (int)i * 31 + 5, i & 1 ? &kPale : &kRock);
    }
    for (int i = -1; i <= 1; i++) M3dLamp(&m, (float)i * 3.0f, base + 0.2f, 3.0f, 1.5f, kFireMist);
    M3dMasonEnd(&m);
}
