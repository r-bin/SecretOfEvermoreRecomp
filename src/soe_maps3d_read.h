/*
 * 3D maps, the flights: reading pictures between their dots. All of them go round at their edges. For the inner loops of
 * soe_maps3d_ground.c and soe_maps3d_sea.c.
 */
#ifndef SOE_MAPS3D_READ_H
#define SOE_MAPS3D_READ_H

#include <math.h>

#include "soe_maps3d_flight.h"
#include "soe_maps3d_model.h"

static inline M3dFour M3dFourOf(uint32_t a, uint32_t b, uint32_t c, uint32_t d) { return a | (M3dFour)b << 16 | (M3dFour)c << 32 | (M3dFour)d << 48; }
static inline float M3dByteAt(M3dFour f, int i) { return (float)(int)(f >> 16 * i & 255); }
static inline uint32_t M3dByte(float v) { return (uint32_t)(v < 0 ? 0 : v > 255 ? 255 : v + 0.5f); }

/* The four dots a place lies between, and how much of each. */
typedef struct M3dTaps { size_t at[4]; M3dFour part[4]; } M3dTaps;

static inline M3dTaps M3dTapsOf(int n, float x, float z)
{
    x -= 0.5f, z -= 0.5f;
    const int ix = M3dFloor(x), iz = M3dFloor(z), all = n - 1;
    const size_t a = (size_t)(iz & all) * (size_t)n, b = (size_t)((iz + 1) & all) * (size_t)n, l = (size_t)(ix & all), r = (size_t)((ix + 1) & all);
    const unsigned kx = (unsigned)((x - (float)ix) * 256), kz = (unsigned)((z - (float)iz) * 256), both = kx * kz >> 8;
    return (M3dTaps){ { a + l, a + r, b + l, b + r }, { 256 - kx - kz + both, kx - both, kz - both, both } };
}
static inline M3dFour M3dRead(const M3dFour *map, const M3dTaps *t)
{
    return (map[t->at[0]] * t->part[0] + map[t->at[1]] * t->part[1] + map[t->at[2]] * t->part[2] + map[t->at[3]] * t->part[3]) >> 8 & kFour;
}

static inline float M3dLog2(float v)      /* roughly */
{
    union { float f; uint32_t i; } u = { v };
    return (float)u.i * 1.1920929e-7f - 126.94f;
}

/* A pattern that is `size` dots of the world wide, a power of two. wide: dots of the world to a dot of the picture. */
static inline M3dFour M3dGrainAt(M3dGrain g, float u, float v, float size, float wide)
{
    const float texels = kGrainSize / size, level = M3dLog2(M3dMost(wide * texels, 1)) + 0.4f;
    const int i = level >= kGrainSizes - 1 ? kGrainSizes - 1 : (int)level, n = kGrainSize >> i;
    const float k = texels / (float)(1 << i);
    const M3dTaps t = M3dTapsOf(n, u * k, v * k);
    return M3dRead(kM3dGrain[g][i], &t);
}
/* Slow noise, 0..1, a step every `size` / 5 dots. */
static inline float M3dSlow(float x, float z, float size) { return M3dByteAt(M3dGrainAt(kGrainPlaster, x, z, size, size / 64), 3) * (1.0f / 255); }

/* ---- the rooms' pictures ---- */

static inline M3dFour M3dSpread(uint32_t c) { return (c & 0x00FF00FFu) | (M3dFour)(c & 0xFF00FF00u) << 24; }        /* b r g a */

static inline M3dFour M3dSheetSize(const M3dSheet *s, int i, float u, float v, float sharp)
{
    const float k = 1 / (float)(1 << i);
    u = u * k - 0.5f, v = v * k - 0.5f;
    int x = M3dFloor(u), y = M3dFloor(v), x1 = x + 1, y1 = y + 1;
    float tx = u - (float)x, ty = v - (float)y;
    if (sharp > 1) tx = M3dClamp((tx - 0.5f) * sharp + 0.5f, 0, 1), ty = M3dClamp((ty - 0.5f) * sharp + 0.5f, 0, 1);       /* its dots stay dots, however near */
    const int w = (s->w + (1 << i) - 1) >> i, h = (s->h + (1 << i) - 1) >> i;
    if (s->wraps) x &= w - 1, x1 &= w - 1, y &= h - 1, y1 &= h - 1;
    else x = x < 0 ? 0 : x >= w ? w - 1 : x, x1 = x1 < 0 ? 0 : x1 >= w ? w - 1 : x1, y = y < 0 ? 0 : y >= h ? h - 1 : y, y1 = y1 < 0 ? 0 : y1 >= h ? h - 1 : y1;
    const uint32_t *a = s->dot[i] + (size_t)y * (size_t)w, *b = s->dot[i] + (size_t)y1 * (size_t)w;
    const unsigned kx = (unsigned)(tx * 256), ky = (unsigned)(ty * 256), both = kx * ky >> 8;
    return (M3dSpread(a[x]) * (256 - kx - ky + both) + M3dSpread(a[x1]) * (kx - both) + M3dSpread(b[x]) * (ky - both) + M3dSpread(b[x1]) * both) >> 8 & kFour;
}
/* A place of a sheet, in its own dots; wide: how many of them a dot of the picture is across. b r g and how much is there. */
static inline M3dFour M3dSheetAt(const M3dSheet *s, float u, float v, float wide)
{
    const float size = wide > 1 ? M3dLog2(wide) : 0;
    const int i = (int)size;
    if (i >= s->sizes - 1) return M3dSheetSize(s, s->sizes - 1, u, v, 0);
    const M3dFour part = (M3dFour)((size - (float)i) * 256), a = M3dSheetSize(s, i, u, v, wide < 1 ? 1 / M3dMost(wide, 0.001f) : 0);
    return part < 20 ? a : (a * (256 - part) + M3dSheetSize(s, i + 1, u, v, 0) * part) >> 8 & kFour;
}
static inline M3dColour M3dInk(M3dFour f) { return (M3dColour){ M3dByteAt(f, 0), M3dByteAt(f, 2), M3dByteAt(f, 1) }; }
static inline M3dColour M3dTinted(M3dColour c, const float *t) { return (M3dColour){ c.b * t[0], c.g * t[1], c.r * t[2] }; }

/* The colours a sheet has today at one place of a pattern. */
static inline M3dColour M3dPainted(const M3dShot *s, M3dCut cut, float u, float v, float wide)
{
    const M3dSheet *sheet = &kM3dSheet[cut];
    return M3dTinted(M3dInk(M3dSheetAt(sheet, u, v, wide)), s->tint[sheet->row]);
}

/* The game lets three yellows of its fires (101 to 103) and twice three blues (104 to 106, 109 to 111) take turns, which makes a dot of the map glitter. What is
 * painted with one of them all over would blink: here a yellow is the lightest, the middle or the darkest of the three, whoever has it now, and a blue their mean. */
static inline M3dColour M3dSteady(const uint16_t *cgram, int i)
{
    if (i < 101 || i > 111 || i == 107 || i == 108) return M3dCgram(cgram[i]);
    const int first = i < 104 ? 101 : i < 107 ? 104 : 109;
    const M3dColour c[3] = { M3dCgram(cgram[first]), M3dCgram(cgram[first + 1]), M3dCgram(cgram[first + 2]) };
    if (first != 101) return (M3dColour){ (c[0].b + c[1].b + c[2].b) / 3, (c[0].g + c[1].g + c[2].g) / 3, (c[0].r + c[1].r + c[2].r) / 3 };
    int light = 0, dark = 0;
    for (int k = 1; k < 3; k++) { if (c[k].g > c[light].g) light = k; if (c[k].g <= c[dark].g) dark = k; }
    return c[i == 101 ? light : i == 103 ? dark : 3 - light - dark];
}

static inline M3dColour M3dScaled(M3dColour c, float k) { return (M3dColour){ c.b * k, c.g * k, c.r * k }; }
static inline M3dColour M3dAdded(M3dColour a, M3dColour b, float k) { return (M3dColour){ a.b + b.b * k, a.g + b.g * k, a.r + b.r * k }; }
static inline M3dColour M3dMixed(M3dColour a, M3dColour b, float k) { return (M3dColour){ a.b + (b.b - a.b) * k, a.g + (b.g - a.g) * k, a.r + (b.r - a.r) * k }; }

/* ---- light ---- */

/* The rooms are painted for eyes that stand in them. Under the bright sky of a flight they are that much lighter. */
#define kM3dBright 1.18f

/* The drawn colour is that of level ground in the sun: both parts of the light add up to 1 there. */
static inline M3dColour M3dLit(const M3dShot *s, M3dColour c, const float *n, float open, float sun)
{
    const float on = M3dMost(0, M3dDot3(n, s->sun)) / M3dMost(s->sun[1], 0.42f), light = M3dLeast(on, 1.3f) * sun, sky = open * (0.72f + 0.28f * n[1]);
    c = M3dScaled(c, kM3dBright);
    return (M3dColour){ c.b * (s->sky_rgb[0] * sky + s->sun_rgb[0] * light), c.g * (s->sky_rgb[1] * sky + s->sun_rgb[1] * light), c.r * (s->sky_rgb[2] * sky + s->sun_rgb[2] * light) };
}

/* How much snow a place gets: only the cold north-west does, unless it snows everywhere. */
static inline float M3dSnowed(const M3dShot *s, const M3dLook *k)
{
    if (s->white <= 0 || s->white_all) return s->white;
    return s->white * M3dClamp((500 - k->x + kLandSize * floorf(k->x / kLandSize)) / 70, 0, 1) * M3dClamp((540 - k->z + kLandSize * floorf(k->z / kLandSize)) / 70, 0, 1);
}

/* Rain makes it dark, snow lies where it is level. */
static inline M3dColour M3dWeathered(const M3dShot *s, const M3dLook *k, M3dColour c, float level, float noise)
{
    if (s->wet > 0) c = M3dScaled(c, 1 - 0.30f * s->wet);
    const float white = M3dSnowed(s, k);
    if (white > 0) {
        const float much = M3dClamp(white * 4, 0, 1) * M3dClamp((white * 1.5f + (level - 0.86f) * 3.2f + (noise - 0.5f) * 0.9f - 0.25f) * 1.6f, 0, 1);
        if (much > 0) c = M3dMixed(c, (M3dColour){ 250, 240, 232 }, much * 0.94f);
    }
    return c;
}

#endif
