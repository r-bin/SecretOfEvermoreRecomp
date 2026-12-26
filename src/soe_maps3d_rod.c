/* Round things that hang or stand free, as far as light goes (docs/renderer/props.md): pipes and balls. The heights that stop rays (w->top) know only what is
 * massive down to the floor; a pipe before a wall is not. So each of them is a rod with round ends, and a ray is asked how near it passes.
 *
 * And even where no lamp shines they throw a shadow: most of the light from everywhere comes from over our left shoulder, as the pictures are drawn. */
#include "soe_maps3d_world.h"

#include <math.h>

typedef struct Rod { float x, y, z, ex, ey, ez, long2, r; } Rod;       /* one end, the way to the other one and its length squared (0: a ball) */
static Rod s_rod[kM3dMaxRods];
static int s_rods;

void M3dRodsForget(void) { s_rods = 0; }

void M3dRodAdd(float x0, float y0, float z0, float x1, float y1, float z1, float r)
{
    const float ex = x1 - x0, ey = y1 - y0, ez = z1 - z0;
    if (s_rods < kM3dMaxRods) s_rod[s_rods++] = (Rod){ x0, y0, z0, ex, ey, ez, ex * ex + ey * ey + ez * ez, r };
}

/* The way (x, y, z) from a place to the nearest point of a rod's middle. */
static float ToRod(const Rod *q, float px, float py, float pz, float way[3])
{
    const float ax = px - q->x, ay = py - q->y, az = pz - q->z, s = q->long2 > 0 ? M3dClamp((ax * q->ex + ay * q->ey + az * q->ez) / q->long2, 0, 1) : 0;
    way[0] = s * q->ex - ax, way[1] = s * q->ey - ay, way[2] = s * q->ez - az;
    return sqrtf(way[0] * way[0] + way[1] * way[1] + way[2] * way[2]);
}

/* How much a rod takes of a ray: 1 all, 0 none. `soft`: how blurred its edge is, for each pixel of the way; `at`: how far off it is. */
static float Takes(const Rod *q, float px, float py, float pz, float dx, float dy, float dz, float far, float soft, float *at)
{
    const float ax = px - q->x, ay = py - q->y, az = pz - q->z, b = dx * q->ex + dy * q->ey + dz * q->ez, d = dx * ax + dy * ay + dz * az, e = q->ex * ax + q->ey * ay + q->ez * az, det = q->long2 - b * b;
    float s = det > 1e-3f ? M3dClamp((e - b * d) / det, 0, 1) : 0;
    const float t = M3dClamp(s * b - d, 0, far);
    if (q->long2 > 0) s = M3dClamp((e + t * b) / q->long2, 0, 1);
    const float x = ax + dx * t - s * q->ex, y = ay + dy * t - s * q->ey, z = az + dz * t - s * q->ez, wide = 0.7f + soft * t, reach = q->r + wide;
    const float off2 = x * x + y * y + z * z;
    *at = t;
    if (off2 >= reach * reach || t <= 0) return 0;
    return M3dSmoothstep((reach - sqrtf(off2)) / (2 * wide)) * M3dLeast(1, q->r / wide);
}

/* What a rod is made of lies on the rod and gets its light all the same. */
#define kSkin 2.5f

void M3dRodsBetween(float px, float py, float pz, float qx, float qy, float qz, float wide, M3dRods *out)
{
    const float dx = qx - px, dy = qy - py, dz = qz - pz, far = sqrtf(dx * dx + dy * dy + dz * dz) + 1e-3f;
    out->n = 0;
    for (int k = 0; k < s_rods; k++) {
        Rod q = s_rod[k];
        float at;
        q.r += wide;
        if (out->n < kM3dMaxRods && (Takes(&q, px, py, pz, dx / far, dy / far, dz / far, far, 0.03f, &at) > 0)) out->rod[out->n++] = (uint8_t)k;
    }
}

float M3dRodsClear(const M3dRods *of, float px, float py, float pz, float dx, float dy, float dz, float far)
{
    float clear = 1, way[3], at;
    const int n = of ? of->n : s_rods;
    for (int i = 0; i < n; i++) {
        const int k = of ? of->rod[i] : i;
        const float takes = Takes(&s_rod[k], px, py, pz, dx, dy, dz, far, 0.03f, &at);
        if (takes > 0 && ToRod(&s_rod[k], px, py, pz, way) > s_rod[k].r + kSkin) clear *= 1 - takes;
    }
    return clear;
}

int M3dRodsTouch(float x, float y, float z)
{
    float way[3];
    for (int k = 0; k < s_rods; k++) if (ToRod(&s_rod[k], x, y, z, way) <= s_rod[k].r + kSkin) return 1;
    return 0;
}

int M3dRodsAny(void) { return s_rods; }

float M3dRodsHang(float px, float py, float pz, float nx, float ny, float nz)
{
    static const float kFrom[3] = { -0.33f, 0.74f, 0.586f };
    enum { kFar = 150 };
    const float faces = M3dClamp(2 * (nx * kFrom[0] + ny * kFrom[1] + nz * kFrom[2]), 0, 1);
    float clear = 1, way[3], at;
    for (int k = 0; k < s_rods; k++) {
        const Rod *q = &s_rod[k];
        const float off = ToRod(q, px, py, pz, way);
        if (off <= q->r + kSkin) continue;
        const float takes = faces > 0 ? faces * Takes(q, px, py, pz, kFrom[0], kFrom[1], kFrom[2], kFar, 0.13f, &at) : 0;
        if (takes > 0) clear *= 1 - 0.62f * takes * (1 - at / kFar);
        /* And right beside it there is less light, from wherever it comes. */
        const float round = off < 4 * q->r ? (q->r / off) * (q->r / off) * M3dClamp((nx * way[0] + ny * way[1] + nz * way[2]) / off, 0, 1) : 0;
        clear *= 1 - 0.45f * round;
    }
    return 1 - clear;
}
