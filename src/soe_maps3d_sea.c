/*
 * 3D maps, the flights: water (docs/renderer/flight.md, *Water*). The sea breathes: a long swell far out, breakers that roll in, foam that runs up the
 * beach and back. Rivers run downhill to it, faster and white where they fall. Lakes lie still. The bog is water too, black, thick and slow.
 */
#include "soe_maps3d_flight.h"

#include <math.h>
#include <string.h>

#include "soe_maps3d_read.h"

enum { kWaves = 256, kWaveSizes = 6 };

static struct {
    int made;
    M3dFour wave[kWaveSizes][kWaves * kWaves];      /* slopes along x and z, height, and foam lace */
} s_sea;

/* A patch of waves that repeats: a few dozen long ones across each other. */
void M3dSeaBegin(const M3dShot *s)
{
    (void)s;
    if (s_sea.made) return;
    static float slope[2][kWaves * kWaves], high[kWaves * kWaves];
    memset(slope, 0, sizeof slope), memset(high, 0, sizeof high);
    uint32_t seed = 12345;
    for (int i = 0; i < 44; i++) {
        seed = seed * 1664525u + 1013904223u;
        const int kx = (int)(seed >> 8 & 31) - 15, kz = (int)(seed >> 16 & 31) - 15;
        const float long_ = sqrtf((float)(kx * kx + kz * kz)), phase = (float)(seed >> 24) * 0.0246f;
        if (long_ < 3) continue;
        static float wave[kWaves][2];
        const float size = 0.26f / (0.6f + long_ * 0.09f);
        for (int k = 0; k < kWaves; k++) wave[k][0] = cosf((float)k * 6.2831853f / kWaves + phase) * size, wave[k][1] = sinf((float)k * 6.2831853f / kWaves + phase) * size / long_;
        for (int z = 0; z < kWaves; z++) for (int x = 0; x < kWaves; x++) {
            const float *w = wave[(kx * x + kz * z) & (kWaves - 1)];
            const int at = z * kWaves + x;
            slope[0][at] += w[0] * (float)kx / long_, slope[1][at] += w[0] * (float)kz / long_, high[at] += w[1];
        }
    }
    for (int i = 0; i < kWaves * kWaves; i++) {
        /* Lace: thin where the waves are neither high nor low. */
        const float lace = M3dClamp(1.15f - fabsf(high[i]) * 15, 0, 1);
        s_sea.wave[0][i] = M3dFourOf(M3dByte(128 + slope[0][i] * 45), M3dByte(128 + slope[1][i] * 45), M3dByte(128 + high[i] * 400), M3dByte(lace * lace * 255));
    }
    for (int k = 1; k < kWaveSizes; k++) for (int z = 0, n = kWaves >> k; z < n; z++) for (int x = 0; x < n; x++) {
        const M3dFour *a = s_sea.wave[k - 1] + z * 2 * n * 2 + x * 2, *b = a + n * 2;
        s_sea.wave[k][z * n + x] = (a[0] + a[1] + b[0] + b[1] + 0x0002000200020002ull) >> 2 & kFour;
    }
    s_sea.made = 1;
}

/* The patch, `size` dots of the world wide. */
static inline M3dFour Wave(float x, float z, float size, float wide)
{
    const float texels = kWaves / size, level = M3dLog2(M3dMost(wide * texels, 1)) + 0.3f;
    const int i = level >= kWaveSizes - 1 ? kWaveSizes - 1 : (int)level;
    const float k = texels / (float)(1 << i);
    const M3dTaps t = M3dTapsOf(kWaves >> i, x * k, z * k);
    return M3dRead(s_sea.wave[i], &t);
}
#define SlopeX(w) ((M3dByteAt(w, 0) - 128) * (1.0f / 45))
#define SlopeZ(w) ((M3dByteAt(w, 1) - 128) * (1.0f / 45))

static inline float Sine(float turns) { const float t = turns - floorf(turns), a = t < 0.5f ? t * 2 : t * 2 - 1, p = 4 * a * (1 - a); return t < 0.5f ? p : -p; }       /* roughly */

M3dColour M3dSeaDot(const M3dShot *s, const M3dLook *k, const M3dWet *w)
{
    const float t = s->time, wide = M3dMost(k->wide, k->deep * 0.4f), shore = w->shore;
    const int river = w->run_x != 0 || w->run_z != 0;
    float sx, sz, foam = 0, net = 0, high = 0;
    if (w->tar > 0) {
        /* The bog: slow bulges, and bubbles that swell and burst. */
        const M3dFour a = Wave(k->x + 0.25f * t, k->z + 0.1f * t, 64, wide);
        sx = SlopeX(a) * 0.35f, sz = SlopeZ(a) * 0.35f;
        const float cx = floorf(k->x / 3), cz = floorf(k->z / 3);
        const uint32_t h = ((uint32_t)(int)cx * 0x8DA6B343u ^ (uint32_t)(int)cz * 0xD8163841u) * 0x5BD1E995u;
        const float life = t * (0.10f + 0.08f * (float)(h >> 24) / 255) + (float)(h & 1023) / 1023, age = life - floorf(life);
        if ((h >> 10 & 3) == 0 && k->wide < 0.5f) {
            const float bx = (cx + 0.3f + 0.4f * (float)(h >> 12 & 255) / 255) * 3 - k->x, bz = (cz + 0.3f + 0.4f * (float)(h >> 20 & 15) / 15) * 3 - k->z, r = sqrtf(bx * bx + bz * bz), size = 0.75f * M3dSmoothstep(age * 1.6f);
            if (age < 0.8f && r < size) sx += bx / size * -1.6f, sz += bz / size * -1.6f;
            else if (age >= 0.8f) { const float ring = r - (0.75f + (age - 0.8f) * 6); if (fabsf(ring) < 0.35f) { const float push = Sine(ring * 1.4f) * (1 - age) * 3; sx += bx * push, sz += bz * push; } }
        }
    } else if (w->still > 0) {
        /* A basin: a breath of wind over it. */
        const M3dFour a = Wave(k->x + 0.20f * t, k->z + 0.12f * t, 9, wide);
        sx = SlopeX(a) * 0.45f * w->still, sz = SlopeZ(a) * 0.45f * w->still;
        if (w->green > 0 && k->wide < 0.6f) {
            /* Something comes up for air: rings that widen and fade. */
            const float cx = floorf(k->x / 7), cz = floorf(k->z / 7);
            const uint32_t h = ((uint32_t)(int)cx * 0x8DA6B343u ^ (uint32_t)(int)cz * 0xD8163841u) * 0x5BD1E995u;
            const float life = t * (0.16f + 0.10f * (float)(h >> 24) / 255) + (float)(h & 1023) / 1023, age = life - floorf(life), bx = (cx + 0.5f) * 7 - k->x, bz = (cz + 0.5f) * 7 - k->z, r = sqrtf(bx * bx + bz * bz), size = 3.3f * age;
            if ((h >> 10 & 3) != 3 && r < size + 0.4f && r > size - 1.5f && r > 0.05f) { const float push = Sine((r - size) * 1.3f) * (1 - age) * 1.5f * w->green / r; sx += bx * push, sz += bz * push; }
        }
    } else if (river) {
        /* The patch goes along with the current, twice: while one fades out to begin anew, the other is there. */
        const float pace = 2.6f + 7 * M3dLeast(w->steep, 1.2f);
        sx = sz = 0;
        for (int i = 0; i < 2; i++) {
            const float at = t * 0.45f + (float)i * 0.5f, part = at - floorf(at), much = 1 - fabsf(2 * part - 1), go = (part - 0.5f) * pace / 0.45f;
            const M3dFour a = Wave(k->x - w->run_x * go + (float)i * 11.3f, k->z - w->run_z * go + (float)i * 5.7f, 26, wide);
            sx += SlopeX(a) * much, sz += SlopeZ(a) * much, high += M3dByteAt(a, 2) * much, foam += M3dByteAt(a, 3) * much;
        }
        /* Long threads of foam in the middle of the stream, more of it at the banks and where it falls. */
        const float thread = M3dByteAt(M3dGrainAt(kGrainThatch, shore * 1.7f + k->x * 0.05f, w->run - t * pace, 16, wide), 0) * (1.0f / 255), falls = M3dClamp((w->steep - 0.35f) * 2.2f, 0, 1);
        foam = foam * (1.0f / 255) * M3dClamp(1 - shore * 0.9f, 0.10f, 1) * 0.8f + M3dClamp((thread - 0.52f) * 3.2f, 0, 1) * (0.26f + 0.74f * falls) + 0.55f * falls;
        net = M3dMost(0, 1 - fabsf(high - 128) * 0.05f);
    } else {
        const M3dFour a = Wave(k->x + 0.8f * t, k->z + 0.35f * t, 74, wide), b = Wave(k->x - 0.35f * t, k->z + 0.6f * t, 27, wide);
        /* The swell comes from the north-west; near the shore it turns to meet it, rises and breaks. */
        const float near = M3dSmoothstep((26 - shore) / 20), slow = k->wide < 6 ? M3dSlow(k->x, k->z, 128) : 0.5f;
        const float open = (k->x * 0.8f + k->z * 0.6f) * 0.045f + slow * 1.6f - t * 0.16f, roll = shore * 0.085f + slow * 1.3f + t * 0.15f;
        const float lift = 0.11f * (1 - near) * Sine(open + 0.25f) * M3dClamp(2 - wide * 0.4f, 0, 1);
        sx = SlopeX(a) * 0.8f + SlopeX(b) + lift * 0.8f, sz = SlopeZ(a) * 0.8f + SlopeZ(b) + lift * 0.6f;
        net = M3dMost(0, 1 - fabsf(M3dByteAt(a, 2) + M3dByteAt(b, 2) - 256) * 0.045f);
        if (near > 0 && shore < 30) {
            const float at = roll - floorf(roll), front = at < 0.16f ? at / 0.16f : (1 - at) / 0.84f;       /* steep before it, a long back */
            const float grown = near * (0.35f + 0.65f * M3dSmoothstep((14 - shore) / 10)), slope = (at < 0.16f ? -0.55f : 0.10f) * grown;
            sx += w->run_x + slope * M3dClamp(1.6f - wide, 0, 1) * (sx > 0 ? 0.5f : 0.7f), sz += slope * M3dClamp(1.6f - wide, 0, 1);
            const float lace = M3dByteAt(Wave(k->x + 0.3f * t, k->z, 13, wide), 3) * (1.0f / 255);
            foam = M3dClamp(front * front * 1.8f - 0.75f, 0, 1) * M3dSmoothstep((11.5f - shore) / 7) * (0.45f + 0.55f * lace);
            /* What is left of it runs up the beach and back. */
            const float reach = 0.7f + 1.3f * (0.5f + 0.5f * Sine(roll * 0.5f + 0.1f)), edge = reach - shore;
            if (edge > 0) foam = M3dMost(foam, (0.35f + 0.65f * lace) * M3dClamp(1.25f - edge * 0.5f, 0.25f, 1));
        }
    }
    const float rain = s->sky_now ? s->sky_now->rain : 0;
    if (rain > 0.05f && k->wide < 1.2f && w->tar <= 0) { const M3dFour r = Wave(k->x * 1.3f + floorf(t * 9) * 7.7f, k->z * 1.3f + floorf(t * 9) * 3.1f, 9, wide); sx += SlopeX(r) * rain * 1.3f, sz += SlopeZ(r) * rain * 1.3f; }

    const float calm = w->tar > 0 ? 0.55f : river ? 0.20f : 0.10f, nx = -sx * calm, nz = -sz * calm, one = 1 / sqrtf(1 + nx * nx + nz * nz), n[3] = { nx * one, one, nz * one };
    const float far = 1 / sqrtf(M3dDot3(k->ray, k->ray)), view[3] = { -k->ray[0] * far, -k->ray[1] * far, -k->ray[2] * far };
    float half[3] = { view[0] + s->sun[0], view[1] + s->sun[1], view[2] + s->sun[2] };
    const float hl = 1 / sqrtf(M3dMost(M3dDot3(half, half), 1e-6f)), glint = M3dMost(0, M3dDot3(n, half) * hl), slant = M3dMost(0, M3dDot3(n, s->sun)) / M3dMost(s->sun[1], 0.3f) - 1;
    const float facing = M3dClamp(M3dDot3(n, view), 0, 1), away = 1 - facing, away2 = away * away, mirror = 0.03f + 0.97f * away2 * away2 * away;
    float g = glint * glint; g *= g, g *= g, g *= g, g *= g;           /* ^32 */
    const float sun = w->sun;
    M3dColour c = w->bed;
    if (w->tar <= 0 && w->still <= 0) {
        /* The ripples are those of the rooms' water, in the map's colour. */
        const M3dSheet *ripples = &kM3dSheet[kCutWaves];
        const float drift = river ? 0 : t * 0.5f, fine = 5;
        const M3dColour ink = M3dInk(M3dSheetAt(ripples, (k->x + drift) * fine, (k->z + drift * 0.6f) * fine, wide * fine));
        if (!river) c = M3dScaled(c, 0.3f + 0.7f * (ink.b + ink.g) / (ripples->mean[0] + ripples->mean[1]));
        /* Shallow by the land: the ground shines through, with the net of light on it. */
        const float shallow = M3dClamp(1 - shore * (river ? 0.55f : 0.16f), 0, 1);
        if (shallow > 0) {
            c = M3dAdded(c, (M3dColour){ 52, 66, 34 }, shallow * shallow * (0.12f + 0.88f * sun));
            if (wide < 0.8f) c = M3dAdded(c, (M3dColour){ 90, 110, 70 }, shallow * net * net * net * sun * 0.45f * (1 - wide));
        }
    }
    const float k_sun = 0.86f * sun * (1 + slant * 1.1f);
    c = M3dScaled(c, kM3dBright);
    c = (M3dColour){ c.b * (s->sky_rgb[0] + s->sun_rgb[0] * k_sun), c.g * (s->sky_rgb[1] + s->sun_rgb[1] * k_sun), c.r * (s->sky_rgb[2] + s->sun_rgb[2] * k_sun) };
    c = M3dMixed(c, M3dSkyTowards(s, M3dClamp(2 * facing * n[1] - view[1], 0, 1)), M3dLeast(mirror * (w->tar > 0 ? 0.8f : river ? 0.5f : 0.3f), 0.62f));
    c = M3dAdded(c, (M3dColour){ 210 * s->sun_rgb[0], 240 * s->sun_rgb[1], 255 * s->sun_rgb[2] }, (w->tar > 0 ? 0.5f : river ? 0.5f : 0.2f) * g * (0.35f + 0.65f * g) * sun);
    if (w->tar > 0 || foam <= 0.01f) return c;
    const float lit = 236 * (0.42f + 0.58f * sun);
    return M3dMixed(c, (M3dColour){ lit * (s->sky_rgb[0] + 0.55f * s->sun_rgb[0]), lit * (s->sky_rgb[1] + 0.55f * s->sun_rgb[1]), lit * (s->sky_rgb[2] + 0.55f * s->sun_rgb[2]) }, M3dClamp(foam, 0, 1) * 0.82f * M3dClamp(1.8f - k->wide * 0.7f, 0.25f, 1));
}
