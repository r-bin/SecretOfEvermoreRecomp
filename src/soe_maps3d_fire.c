/*
 * 3D maps, the flights: fire and smoke (docs/renderer/flight.md, *Fires*). The game marks the five places where one can land with
 * four yellow dots; here they burn, and their smoke is what one steers by. The crater smokes too. In the colours of the map's own fire.
 */
#include "soe_maps3d_flight.h"

#include <math.h>

#include "soe_maps3d_read.h"

enum { kYellow = 101, kAmber = 102, kRed = 103, kPuffs = 9, kSmoke = 33 };

static float Hash(int a, int b)
{
    uint32_t h = (uint32_t)a * 0x8DA6B343u ^ (uint32_t)b * 0xD8163841u;
    h = (h ^ h >> 13) * 0x5BD1E995u;
    return (float)((h ^ h >> 15) & 0xFFFF) / 65535.0f;
}

static float Noise(float x, float y)
{
    const int ix = M3dFloor(x), iy = M3dFloor(y);
    const float tx = M3dSmoothstep(x - (float)ix), ty = M3dSmoothstep(y - (float)iy);
    return (Hash(ix, iy) * (1 - tx) + Hash(ix + 1, iy) * tx) * (1 - ty) + (Hash(ix, iy + 1) * (1 - tx) + Hash(ix + 1, iy + 1) * tx) * ty;
}

/* `colour` over a dot of the picture. */
static void Over(const M3dShot *s, size_t at, M3dColour c, float part)
{
    const uint32_t was = s->out[at];
    const float keep = 1 - part;
    s->out[at] = M3dPack((M3dColour){ (float)(was & 255) * keep + c.b * s->fade * part, (float)(was >> 8 & 255) * keep + c.g * s->fade * part, (float)(was >> 16 & 255) * keep + c.r * s->fade * part }, 1);
}

typedef struct Patch { int x0, x1, y0, y1; float near; } Patch;

static int PatchAt(const M3dEye *e, float sx, float sy, float near, float wide, float above, float below, int y0, int y1, Patch *p)
{
    *p = (Patch){ M3dFloor(sx - wide), M3dCeil(sx + wide), M3dFloor(sy - above), M3dCeil(sy + below), near };
    if (p->x0 < 0) p->x0 = 0;
    if (p->x1 > e->w) p->x1 = e->w;
    if (p->y0 < y0) p->y0 = y0;
    if (p->y1 > y1) p->y1 = y1;
    return p->x0 < p->x1 && p->y0 < p->y1;
}

static void Flame(const M3dShot *s, const M3dFire *f, int which, int y0, int y1)
{
    const M3dEye *e = &s->eye;
    float sx, sy;
    Patch p;
    const float near = M3dSeenAt(e, f->x, f->up, f->z, &sx, &sy);
    if (near <= 0) return;
    const float size = f->size * e->f * near, tall = e->split ? size * 2.1f : size, t = s->time * 2.6f + (float)which * 3.7f, far = 1 / near;
    if (size < (f->kind == kFireTorch ? 0.45f : 0.8f) || !PatchAt(e, sx, sy, near, size, tall, e->split ? size * 0.35f : size, y0, y1, &p)) return;
    const M3dColour yellow = M3dSteady(s->view->cgram, kYellow), amber = M3dSteady(s->view->cgram, kAmber), red = M3dSteady(s->view->cgram, kRed);
    for (int y = p.y0; y < p.y1; y++) for (int x = p.x0; x < p.x1; x++) {
        const size_t at = (size_t)y * (size_t)e->w + (size_t)x;
        if (s->near[at] > near * (1 + 1.5f * near)) continue;
        const float u = ((float)x + 0.5f - sx) / size, v = (sy - (float)y - 0.5f) / tall;      /* v: 0 at the wood, 1 at the tip */
        float heat;
        if (e->split) {
            const float up = M3dMost(v, 0), sway = (Noise(u * 1.5f + (float)which, up * 2.2f - t * 1.5f) - 0.5f) * up * 1.1f, wide = (0.62f - 0.5f * up) * (v < 0 ? sqrtf(M3dMost(0, 1 - v * v * 9)) : 1);
            heat = wide <= 0 ? 0 : (1 - fabsf(u + sway) / wide) * (1.15f - up) + (Noise(u * 4 + 9, up * 5 - t * 3) - 0.5f) * 0.7f;
        } else {
            const float r = sqrtf(u * u + v * v), a = atan2f(v, u);
            heat = 0.95f - r * 1.35f + (Noise(a * 1.6f + 5, r * 3 - t * 2) - 0.5f) * 0.9f;
        }
        if (heat <= 0.05f) continue;
        const float k = M3dLeast(heat * 1.7f, 1);
        const M3dColour from = k < 0.5f ? red : amber, to = k < 0.5f ? amber : yellow;
        const float part = k < 0.5f ? k * 2 : k * 2 - 1;
        const M3dColour c = { from.b + (to.b - from.b) * part, from.g + (to.g - from.g) * part, from.r + (to.r - from.r) * part };
        Over(s, at, M3dMisty(s, c, far, -(((float)y + 0.5f - e->cy) / e->f)), M3dLeast(heat * 3.2f, 0.95f));
    }
}

void M3dCloudAt(const M3dShot *s, const M3dCloud *c, int y0, int y1)
{
    const M3dEye *e = &s->eye;
    float sx, sy;
    Patch p;
    const float near = M3dSeenAt(e, c->x, c->up / M3dMost(e->relief, 0.3f) * e->relief, c->z, &sx, &sy);
    if (near <= 0) return;
    const float size = c->size * e->f * near;
    if (size < 0.6f || c->thick < 0.004f || !PatchAt(e, sx, sy, near, size, size, size, y0, y1, &p)) return;
    const M3dColour lit = { c->colour.b * (s->sky_rgb[0] + s->sun_rgb[0]), c->colour.g * (s->sky_rgb[1] + s->sun_rgb[1]), c->colour.r * (s->sky_rgb[2] + s->sun_rgb[2]) }, dot = M3dMisty(s, lit, 1 / near, (e->cy - sy) / e->f);
    const float fine = (float)(c->shape & 255) * 1.7f, gone = 1 / near, deep = 1 / M3dMost(c->size, 0.1f), side = -M3dDot3(s->sun, e->right), above = M3dDot3(s->sun, e->down);
    const int rough = size < 5;
    for (int y = p.y0; y < p.y1; y++) for (int x = p.x0; x < p.x1; x++) {
        const size_t at = (size_t)y * (size_t)e->w + (size_t)x;
        const float u = ((float)x + 0.5f - sx) / size, v = ((float)y + 0.5f - sy) / size, r = u * u + v * v;
        if (r >= 1) continue;
        float before = 1;
        if (s->near[at] > 0) { before = (1 / s->near[at] - gone) * deep + 0.5f; if (before <= 0) continue; if (before > 1) before = 1; }        /* no edge where it meets the ground */
        /* Its edge is where the noise lets it be: no ball. */
        const float n = rough ? 0.5f : 0.55f * Noise(u * 1.7f + fine, v * 1.7f + fine + c->age * 2) + 0.30f * Noise(u * 3.9f + fine, v * 3.9f - fine) + 0.15f * Noise(u * 9 - fine, v * 9 + fine);
        const float body = rough ? 1 - r : M3dSmoothstep((1 - r) * 1.25f + (n - 0.5f) * 2.4f - 0.42f) * (1 - r * r), light = 1 - (u * side + v * above) * c->light + (rough ? 0 : (n - 0.5f) * 0.35f);
        Over(s, at, (M3dColour){ dot.b * light, dot.g * light, dot.r * light }, M3dClamp(c->thick * body * 1.5f * before, 0, 0.88f));
    }
}

static void Smoke(const M3dShot *s, const M3dFire *f, int which, int y0, int y1)
{
    const float tall = f->kind == kFireLava ? 26 : 17, thick = (f->kind == kFireLava ? 0.5f : 0.4f) * (s->eye.split ? 1 : 0.22f) /* from above one looks through all of it at once */, wind = s->sky_now ? 0.6f + s->sky_now->wind : 1;
    for (int i = kPuffs - 1; i >= 0; i--) {
        const float turn = s->time * (f->kind == kFireLava ? 0.045f : 0.07f) + (float)i / kPuffs, age = turn - floorf(turn);
        const int life = (int)floorf(turn) * kPuffs + i;
        const float lean = Hash(life, which) - 0.5f;
        M3dColour grey = M3dCgram(s->view->cgram[kSmoke]);
        grey = (M3dColour){ grey.b * 0.6f + 60, grey.g * 0.6f + 58, grey.r * 0.6f + 58 };
        if (age < 0.25f) { const M3dColour glow = M3dSteady(s->view->cgram, kRed); const float k = (0.25f - age) * 1.8f; grey = (M3dColour){ grey.b + (glow.b - grey.b) * k, grey.g + (glow.g - grey.g) * k, grey.r + (glow.r - grey.r) * k }; }
        const M3dCloud c = { .x = f->x + age * (9 + lean * 5) * wind, .up = f->up + (f->kind == kFireLava ? 1 : 3) + age * tall, .z = f->z + age * (3 + lean * 7), .size = f->size * (0.35f + age * (f->kind == kFireLava ? 1.5f : 1.9f)), .thick = thick * M3dLeast(age * 7, 1) * (1 - age) * (1 - age * 0.3f), .age = age, .light = 0.28f, .shape = life, .colour = grey };
        M3dCloudAt(s, &c, y0, y1);
    }
}

/* Drops: those that fall from the crown of a fountain, and the spray where a river comes down. A few dozen, each on its way. */
static void Spring(const M3dShot *s, const M3dFire *f, int which, int y0, int y1)
{
    enum { kDrops = 34 };
    const M3dColour own = f->kind == kFireSpring ? (M3dColour){ kM3dSheet[kCutSpring].mean[0], kM3dSheet[kCutSpring].mean[1], kM3dSheet[kCutSpring].mean[2] } : (M3dColour){ 236, 224, 206 };
    const float *t = s->tint[kM3dSheet[f->kind == kFireSpring ? kCutSpring : kCutFall].row], tall = f->size;
    const M3dColour c = M3dTinted(own, t), pale = { c.b * 0.6f + 100, c.g * 0.6f + 92, c.r * 0.6f + 84 };
    for (int i = 0; i < kDrops; i++) {
        const float turn = s->time * (f->kind == kFireSpring ? 0.85f : 0.55f) + (float)i / kDrops * 5, age = turn - floorf(turn);
        const int life = (int)floorf(turn) * kDrops + i;
        const float way = Hash(life, which) * 6.2831853f, strong = 0.6f + 0.4f * Hash(which, life);
        M3dCloud d = { .light = 0.25f, .age = age * 0.4f, .shape = life };
        if (f->kind == kFireSpring) {
            /* From the rim of the crown (soe_maps3d_nobilia.c) down, faster and faster. */
            const float out = tall * (0.30f + 0.09f * strong * age), up = tall * (0.74f - 0.74f * age * age);
            d.x = f->x + cosf(way) * out, d.z = f->z + sinf(way) * out, d.up = f->up + up;
            d.size = tall * (0.10f - 0.03f * age), d.thick = 0.75f * (1 - age * 0.4f) * M3dLeast(age * 8 + 0.3f, 1), d.colour = i & 3 ? c : pale;
        } else {
            const float out = (Hash(life, 7) - 0.5f) * 2;
            d.x = f->x + out * tall * 1.5f, d.z = f->z + age * tall * (0.5f + strong), d.up = f->up + tall * (0.15f + 1.1f * age * strong);
            d.size = tall * (0.30f + 0.75f * age), d.thick = 0.42f * M3dLeast(age * 6, 1) * (1 - age), d.colour = pale;
        }
        M3dCloudAt(s, &d, y0, y1);
    }
}

void M3dFires(const M3dShot *s, int y0, int y1)
{
    const M3dLand *l = s->land;
    for (int i = 0; i < l->lamps; i++) {
        const M3dFire *f = &l->lamp[i];
        if (f->kind == kFireTorch) Flame(s, f, i, y0, y1); else Spring(s, f, i, y0, y1);
    }
    int order[kMaxFires];
    float near[kMaxFires], sx, sy;
    for (int i = 0; i < l->fires; i++) {
        int k = i;
        near[i] = M3dSeenAt(&s->eye, l->fire[i].x, l->fire[i].up, l->fire[i].z, &sx, &sy);
        for (; k > 0 && near[order[k - 1]] > near[i]; k--) order[k] = order[k - 1];
        order[k] = i;                                                   /* the far ones first */
    }
    for (int k = 0; k < l->fires; k++) {
        const int i = order[k];
        if (near[i] <= 0 || (s->eye.split && near[i] < 1 / s->eye.brim)) continue;
        if (l->fire[i].kind == kFireWood) Flame(s, &l->fire[i], i, y0, y1);
        Smoke(s, &l->fire[i], i, y0, y1);
    }
}
