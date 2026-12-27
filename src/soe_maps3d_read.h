/*
 * 3D maps, the flights: reading pictures between their dots. All of them go round at their edges. For the inner loops of
 * soe_maps3d_ground.c and soe_maps3d_sea.c.
 */
#ifndef SOE_MAPS3D_READ_H
#define SOE_MAPS3D_READ_H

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

static inline M3dColour M3dScaled(M3dColour c, float k) { return (M3dColour){ c.b * k, c.g * k, c.r * k }; }
static inline M3dColour M3dAdded(M3dColour a, M3dColour b, float k) { return (M3dColour){ a.b + b.b * k, a.g + b.g * k, a.r + b.r * k }; }
static inline M3dColour M3dMixed(M3dColour a, M3dColour b, float k) { return (M3dColour){ a.b + (b.b - a.b) * k, a.g + (b.g - a.g) * k, a.r + (b.r - a.r) * k }; }

#endif
