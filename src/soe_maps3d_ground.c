/*
 * 3D maps, the flights: what the ground looks like (docs/renderer/flight.md, *Colours*).
 *
 * The colour of a dot is the game's own map in today's CGRAM; everything here only lights it. Flat ground in the sun has exactly
 * the game's colour, so the recoloured flights and the fades come by themselves. Far away the map is read from smaller copies
 * of itself, along the view, which is what the game's shimmer turns into when it holds still.
 */
#include "soe_maps3d_flight.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_model.h"

enum { kSizes = 7, kWaves = 256, kWaveSizes = 5, kWavesADot = 4, kPatch = 16, kPatches = kLandSize / kPatch, kDeep = 21 /* quarter dots from the shore */ };
#define kSlope 26.0f                   /* bytes a slope of 1 */
#define kShade 0.46f                   /* what the sky alone lights */

/* Four bytes with room between them, so that one multiplication weighs all four: byte i lies at bit 16 * i. */
typedef uint64_t Four;
#define kFour 0x00FF00FF00FF00FFull
static inline Four FourOf(uint32_t a, uint32_t b, uint32_t c, uint32_t d) { return a | (Four)b << 16 | (Four)c << 32 | (Four)d << 48; }
static inline float Part(Four f, int i) { return (float)(int)(f >> 16 * i & 255); }

/* Whole and in halves, going round at every size. colour: B G R; form: slope along x, along z (128 is none), sun, sky;
 * wet: water, how far the shore is, warmth of a fire, shine (tar). */
static struct {
    Four *colour[kSizes], *form[kSizes], *wet[kSizes];
    uint32_t built;
    uint16_t cgram[128];
    Four wave[kWaveSizes][kWaves * kWaves];
    uint8_t sea[kPatches * kPatches];           /* nothing but open water in the sun here and in the patches around */
} s_map;

static void Halve(const Four *from, Four *to, int n)
{
    for (int z = 0; z < n; z++) for (int x = 0; x < n; x++) {
        const Four *a = from + z * 2 * n * 2 + x * 2, *b = a + n * 2;
        to[z * n + x] = (a[0] + a[1] + b[0] + b[1] + 0x0002000200020002ull) >> 2 & kFour;
    }
}

static uint32_t Byte(float v) { return (uint32_t)M3dClamp(v + 0.5f, 0, 255); }

/* A patch of waves that repeats: a few dozen long ones across each other, as slopes. */
static void Waves(void)
{
    static float slope[2][kWaves * kWaves];
    memset(slope, 0, sizeof slope);
    uint32_t seed = 12345;
    for (int i = 0; i < 40; i++) {
        seed = seed * 1664525u + 1013904223u;
        const int kx = (int)(seed >> 8 & 31) - 15, kz = (int)(seed >> 16 & 31) - 15;
        const float long_ = sqrtf((float)(kx * kx + kz * kz)), phase = (float)(seed >> 24) * 0.0246f;
        if (long_ < 3) continue;
        for (int z = 0; z < kWaves; z++) for (int x = 0; x < kWaves; x++) {
            const float c = cosf((float)((kx * x + kz * z) & (kWaves - 1)) * 6.2831853f / kWaves + phase) / (0.6f + long_ * 0.09f) * 0.26f;
            slope[0][z * kWaves + x] += c * (float)kx / long_, slope[1][z * kWaves + x] += c * (float)kz / long_;
        }
    }
    for (int i = 0; i < kWaves * kWaves; i++) s_map.wave[0][i] = FourOf(Byte(128 + slope[0][i] * 45), Byte(128 + slope[1][i] * 45), 0, 0);
    for (int i = 1; i < kWaveSizes; i++) Halve(s_map.wave[i - 1], s_map.wave[i], kWaves >> i);
}

static int Room(void)
{
    if (s_map.colour[0]) return 1;
    size_t all = 0;
    for (int i = 0; i < kSizes; i++) all += (size_t)kLandDots >> 2 * i;
    Four *p = malloc(all * 3 * sizeof *p);
    if (!p) return 0;
    for (int i = 0; i < kSizes; i++) for (int k = 0; k < 3; k++) (k == 0 ? s_map.colour : k == 1 ? s_map.form : s_map.wet)[i] = p, p += (size_t)kLandDots >> 2 * i;
    Waves();
    return 1;
}

typedef struct Filling { const M3dLand *l; Four colour[256]; } Filling;

static void ColourBand(int band, int bands, void *data)
{
    const Filling *f = data;
    for (int i = kLandDots / bands * band; i < kLandDots / bands * (band + 1); i++) s_map.colour[0][i] = f->colour[f->l->dot[i]];
}

static void FormBand(int band, int bands, void *data)
{
    const M3dLand *l = ((const Filling *)data)->l;
    for (int z = kLandSize / bands * band; z < kLandSize / bands * (band + 1); z++) for (int x = 0; x < kLandSize; x++) {
        const int i = z * kLandSize + x;
        const float sx = (l->up[M3dLandAt(x + 1, z)] - l->up[M3dLandAt(x - 1, z)]) * 0.5f, sz = (l->up[M3dLandAt(x, z + 1)] - l->up[M3dLandAt(x, z - 1)]) * 0.5f;
        s_map.form[0][i] = FourOf(Byte(128 + sx * kSlope), Byte(128 + sz * kSlope), l->sun[i], l->open[i]);
        float warm = 0;
        for (int k = 0; k < l->fires; k++) {
            const float dx = (float)x + 0.5f - l->fire[k].x, dz = (float)z + 0.5f - l->fire[k].z, near = 1 - sqrtf(dx * dx + dz * dz) / (l->fire[k].size * 5);
            if (near > 0) warm = M3dMost(warm, near * near);
        }
        const int wet = l->kind[i] == kLandSea || l->kind[i] == kLandLake;
        s_map.wet[0][i] = FourOf(wet ? 255 : 0, l->shore[i], Byte(warm * 255), l->kind[i] == kLandTar ? 255 : 0);
    }
}

static void FindSea(const M3dLand *l)
{
    static uint8_t open[kPatches * kPatches];
    memset(open, 1, sizeof open);
    for (int i = 0; i < kLandDots; i++)
        if ((l->kind[i] != kLandSea && l->kind[i] != kLandLake) || l->shore[i] < kDeep || l->sun[i] < 255 || l->up[i] != 0) open[(i / kLandSize / kPatch) * kPatches + i % kLandSize / kPatch] = 0;
    for (int z = 0; z < kPatches; z++) for (int x = 0; x < kPatches; x++) {
        int all = 1;
        for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) all &= open[((z + j) & (kPatches - 1)) * kPatches + ((x + i) & (kPatches - 1))];
        s_map.sea[z * kPatches + x] = (uint8_t)all;
    }
}

void M3dGroundLight(const M3dShot *s)
{
    if (!Room()) return;
    Filling f = { .l = s->land };
    const int other = s_map.built != s->land->built;
    if (other || memcmp(s_map.cgram, s->view->cgram, sizeof s_map.cgram)) {
        for (int i = 0; i < 256; i++) { const uint32_t c = M3dPack(M3dCgram(s->view->cgram[i]), 1); f.colour[i] = FourOf(c & 255, c >> 8 & 255, c >> 16 & 255, 0); }
        M3dParallel(ColourBand, &f);
        for (int i = 1; i < kSizes; i++) Halve(s_map.colour[i - 1], s_map.colour[i], kLandSize >> i);
        memcpy(s_map.cgram, s->view->cgram, sizeof s_map.cgram);
    }
    if (other) {
        M3dParallel(FormBand, &f);
        FindSea(s->land);
        for (int i = 1; i < kSizes; i++) Halve(s_map.form[i - 1], s_map.form[i], kLandSize >> i), Halve(s_map.wet[i - 1], s_map.wet[i], kLandSize >> i);
        s_map.built = s->land->built;
    }
}

/* ---- reading ---- */

/* The four dots a place lies between, and how much of each. */
typedef struct Taps { size_t at[4]; Four part[4]; } Taps;

/* soft: how wide the step from one dot to the next is, 1 all the way. */
static inline Taps TapsOf(int n, float x, float z, float soft)
{
    x -= 0.5f, z -= 0.5f;
    const int ix = M3dFloor(x), iz = M3dFloor(z), all = n - 1;
    float tx = x - (float)ix, tz = z - (float)iz;
    if (soft < 1) tx = M3dClamp((tx - 0.5f) / soft + 0.5f, 0, 1), tz = M3dClamp((tz - 0.5f) / soft + 0.5f, 0, 1);
    const size_t a = (size_t)(iz & all) * (size_t)n, b = (size_t)((iz + 1) & all) * (size_t)n, l = (size_t)(ix & all), r = (size_t)((ix + 1) & all);
    const unsigned kx = (unsigned)(tx * 256), kz = (unsigned)(tz * 256), both = kx * kz >> 8;
    return (Taps){ { a + l, a + r, b + l, b + r }, { 256 - kx - kz + both, kx - both, kz - both, both } };
}
static inline Four Read(const Four *map, const Taps *t)
{
    return (map[t->at[0]] * t->part[0] + map[t->at[1]] * t->part[1] + map[t->at[2]] * t->part[2] + map[t->at[3]] * t->part[3]) >> 8 & kFour;
}

/* The same between two sizes. */
typedef struct Place { Taps taps[2]; int size; Four part; } Place;

static inline Place PlaceOf(float x, float z, float size)
{
    Place p;
    size = M3dClamp(size, 0, (float)(kSizes - 1));
    p.size = (int)size, p.part = (Four)((size - (float)p.size) * 256);
    const float k = 1 / (float)(1 << p.size);
    p.taps[0] = TapsOf(kLandSize >> p.size, x * k, z * k, 1);
    if (p.part) p.taps[1] = TapsOf(kLandSize >> (p.size + 1), x * k * 0.5f, z * k * 0.5f, 1);
    return p;
}
static inline Four ReadAt(Four *const *map, const Place *p)
{
    const Four a = Read(map[p->size], &p->taps[0]);
    return p->part ? (a * (256 - p->part) + Read(map[p->size + 1], &p->taps[1]) * p->part) >> 8 & kFour : a;
}

static inline float Log2(float v)      /* roughly */
{
    union { float f; uint32_t i; } u = { v };
    return (float)u.i * 1.1920929e-7f - 126.94f;
}

static inline M3dColour ColourOf(Four c) { return (M3dColour){ Part(c, 0), Part(c, 1), Part(c, 2) }; }
static inline M3dColour Scaled(M3dColour c, float k) { return (M3dColour){ c.b * k, c.g * k, c.r * k }; }
static inline M3dColour Added(M3dColour a, M3dColour b, float k) { return (M3dColour){ a.b + b.b * k, a.g + b.g * k, a.r + b.r * k }; }
static inline M3dColour Mixed(M3dColour a, M3dColour b, float k) { return (M3dColour){ a.b + (b.b - a.b) * k, a.g + (b.g - a.g) * k, a.r + (b.r - a.r) * k }; }

/* ---- one dot ---- */

/* wide: map dots a dot of the picture is across; deep: the same along the view, more the flatter one looks. */
typedef struct Look { float x, up, z, ray[3], wide, deep, ax, az; } Look;

static M3dColour MapColour(const Look *k)
{
    if (k->wide < 0.7f && k->deep < 1.4f) { const Taps t = TapsOf(kLandSize, k->x, k->z, M3dMost(k->wide, 0.02f)); return ColourOf(Read(s_map.colour[0], &t)); }
    const int n = k->deep > 6 * k->wide ? 6 : M3dCeil(k->deep / k->wide);
    const float size = Log2(M3dMost(k->wide, k->deep / (float)n));
    Four sum = 0;
    for (int i = 0; i < n; i++) {
        const float t = (((float)i + 0.5f) / (float)n - 0.5f) * k->deep;
        const Place p = PlaceOf(k->x + k->ax * t, k->z + k->az * t, size);
        sum += ReadAt(s_map.colour, &p);
    }
    return Scaled((M3dColour){ (float)(int)(sum & 0xFFFF), (float)(int)(sum >> 16 & 0xFFFF), (float)(int)(sum >> 32 & 0xFFFF) }, 1 / (float)n);
}

static float SunOn(const float *n) { return M3dMost(0, M3dDot3(n, kM3dLandSun)) / 0.6428f; }

/* Water: the game's colour without its dots, moving slopes that catch the sun, the sky at a flat angle, foam where it meets land or falls. */
static M3dColour Water(const M3dShot *s, const Look *k, M3dColour c, float shore, float steep, float sun, float shine)
{
    const float t = s->time, size = Log2(M3dMost(k->wide, k->deep * 0.4f) * kWavesADot);
    float sx = 0, sz = 0;
    for (int i = 0; i < 2; i++) {
        const float scale = i ? kWavesADot * 1.7f : kWavesADot * 0.6f, dx = i ? -0.35f : 0.8f, dz = i ? 0.6f : 0.35f;
        const int level = (int)M3dClamp(size + (i ? 0.77f : -0.74f) + 0.5f, 0, kWaveSizes - 1), n = kWaves >> level;
        const float per = scale / (float)(1 << level);
        const Taps at = TapsOf(n, (k->x + dx * t) * per, (k->z + dz * t) * per, 1);
        const Four w = Read(s_map.wave[level], &at);
        sx += (Part(w, 0) - 128) * (1.0f / 45), sz += (Part(w, 1) - 128) * (1.0f / 45);
    }
    const float calm = shine > 0 ? 0.1f : 0.22f, nx = -sx * calm, nz = -sz * calm, long_ = 1 / sqrtf(1 + nx * nx + nz * nz), n[3] = { nx * long_, long_, nz * long_ };
    const float far = 1 / sqrtf(M3dDot3(k->ray, k->ray)), view[3] = { -k->ray[0] * far, -k->ray[1] * far, -k->ray[2] * far };
    float half[3] = { view[0] + kM3dLandSun[0], view[1] + kM3dLandSun[1], view[2] + kM3dLandSun[2] };
    const float hl = 1 / sqrtf(M3dDot3(half, half)), glint = M3dMost(0, M3dDot3(n, half) * hl);
    const float facing = M3dClamp(M3dDot3(n, view), 0, 1), away = 1 - facing, mirror = (0.03f + 0.97f * away * away * away * away * away) * (shine > 0 ? 0.75f : 0.42f);
    float g = glint * glint; g *= g, g *= g, g *= g, g *= g;           /* ^32 */
    c = Scaled(c, 0.8f + 0.2f * sun + 0.9f * (SunOn(n) - 1) * (shine > 0 ? 0.3f : 1));
    c = Mixed(c, M3dSkyTowards(s, M3dClamp(2 * facing * n[1] - view[1], 0, 1)), M3dLeast(mirror, 0.6f));
    c = Added(c, (M3dColour){ 200, 235, 255 }, 0.16f * g * sun);
    if (shine > 0 || (shore * 4 >= kDeep && steep < 0.4f)) return c;
    /* Shallow by the land, and a line of foam that comes and goes. */
    const float swell = 0.5f + 0.5f * sinf(t * 0.9f + (k->x + k->z) * 0.21f + sx * 2), line = 1 - fabsf(shore - 0.5f - 0.9f * swell) / 0.45f;
    c = Added(c, (M3dColour){ 60, 62, 24 }, M3dMost(0, 1 - shore / 5) * 0.5f * sun);
    const float foam = M3dClamp(line, 0, 1) * (1 - 0.6f * swell) * M3dClamp(1.4f - k->wide, 0, 1) + M3dClamp((steep - 0.45f) * 1.6f, 0, 0.9f) * (0.55f + 0.45f * sinf(k->up * 3 + t * 9 + sx * 6));
    return Mixed(c, (M3dColour){ 235, 238, 230 }, M3dClamp(foam * 0.6f, 0, 0.85f) * (0.6f + 0.4f * sun));
}

/* The game's water is strewn with dots: their mean. */
static inline M3dColour SeaColour(const Look *k, float size) { const Place p = PlaceOf(k->x, k->z, M3dMost(size, 1.6f)); return ColourOf(ReadAt(s_map.colour, &p)); }

static inline int IsOpenSea(const Look *k)
{
    return M3dMost(k->wide, k->deep) < kPatch && s_map.sea[(M3dFloor(k->z) & kLandMask) / kPatch * kPatches + (M3dFloor(k->x) & kLandMask) / kPatch];
}

static M3dColour LandDot(const M3dShot *s, const Look *k)
{
    if (!s->view->depth) { const Taps t = TapsOf(kLandSize, k->x, k->z, 0.001f); return ColourOf(Read(s_map.colour[0], &t)); }     /* the game's own dot */
    const float size = Log2(M3dMost(k->wide, k->deep * 0.45f));
    const Place at = PlaceOf(k->x, k->z, size);
    const Four form = ReadAt(s_map.form, &at), wet = ReadAt(s_map.wet, &at);
    const float relief = s->eye.relief, sx = (Part(form, 0) - 128) / kSlope * relief, sz = (Part(form, 1) - 128) / kSlope * relief;
    const float shade = Part(form, 2) / 255, open = Part(form, 3) / 255, water = Part(wet, 0) / 255, fire = Part(wet, 2) / 255, shine = Part(wet, 3) / 255;
    const float sun = (1 - (1 - shade) * M3dLeast(relief * 1.5f, 1)) * (1 - M3dCraftShade(s, k->x, k->z));
    M3dColour c = { 0, 0, 0 };
    if (water < 1) {
        const float long_ = 1 / sqrtf(1 + sx * sx + sz * sz), n[3] = { -sx * long_, long_, -sz * long_ };
        c = MapColour(k);
        const float light = kShade * open * (0.75f + 0.25f * long_) + (1 - kShade) * SunOn(n) * sun;
        const float warm = fire > 0 ? fire * (0.8f + 0.2f * sinf(s->time * 11 + k->x)) : 0;
        c = (M3dColour){ c.b * (light + warm * 0.25f), c.g * (light + warm * 0.75f), c.r * (light + warm * 1.35f) };
        if (shine > 0) c = Mixed(c, Water(s, k, Scaled(c, 0.7f), 60, 0, sun, 1), shine);
    }
    if (water > 0) {
        const M3dColour w = Water(s, k, SeaColour(k, size), Part(wet, 1) / 4, sqrtf(sx * sx + sz * sz), sun, 0);
        c = water < 1 ? Mixed(c, w, water) : w;
    }
    return c;
}

/* Courses of stone, a little uneven. */
static float Bricks(const Look *k, const float *n)
{
    if (k->wide > 0.8f) return 1;
    const float along = fabsf(n[0]) > fabsf(n[2]) ? k->z : k->x, row = k->up * 1.25f, course = floorf(row), across = along * 0.55f + (((int)course & 1) ? 0.5f : 0), stone = floorf(across);
    const float edge = M3dLeast(row - course, across - stone), sharp = M3dClamp(1.2f - k->wide * 1.6f, 0, 1);
    const uint32_t h = (uint32_t)((int)course * 7919 + (int)stone * 104729) * 2654435761u;
    return 1 + sharp * ((edge < 0.13f ? -0.3f : 0) + ((float)(h >> 24) / 255 - 0.5f) * 0.22f);
}

static M3dColour MarkDot(const M3dShot *s, const Look *k, const M3dFace *f)
{
    M3dColour c = f->look == kFaceTop ? MapColour(k) : M3dCgram(s->view->cgram[f->colour]);
    if (f->look == kFaceGlow) return Scaled(c, 1.1f + 0.2f * sinf(s->time * 9 + k->x * 1.3f));
    if (f->look == kFaceBrick) c = Scaled(c, Bricks(k, f->n));
    /* A wall is lit by what falls on the ground before it. */
    const float out = f->n[1] > 0.7f ? 0 : 1.3f;
    const Taps at = TapsOf(kLandSize, k->x + f->n[0] * out, k->z + f->n[2] * out, 1);
    const Four form = Read(s_map.form[0], &at);
    const float open = out > 0 ? 0.55f + 0.45f * M3dClamp((k->up - M3dLandUp(s->land->up, k->x + f->n[0] * out, k->z + f->n[2] * out) * s->eye.relief) / 5, 0, 1) : Part(form, 3) / 255;
    const float sun = (out > 0 && f->n[1] < 0.3f ? 0.25f + 0.75f * Part(form, 2) / 255 : Part(form, 2) / 255) * (1 - M3dCraftShade(s, k->x, k->z));
    return Scaled(c, (kShade * open + (1 - kShade) * SunOn(f->n) * sun) * (float)f->shade / 128);
}

/* ---- the picture ---- */

/* 1 / distance of the sea along a ray, 0 beyond its end: high = drop * (distance along the ray), the ground sinking with the fourth power.
 * beside: the answer of the dot before, to begin with; 0: none. */
static inline float SeaNear(const M3dEye *e, float drop, float flat, float beside)
{
    if (drop <= e->dip * sqrtf(flat) || drop < 1e-4f) return 0;
    const float bend = e->bend * flat * flat;
    float w = beside > 0 ? 1 / beside : e->up / drop;
    for (int i = beside > 0 ? 2 : 5; i > 0; i--) { const float w3 = w * w * w; w += (e->up + bend * w3 * w - drop * w) / M3dMost(drop - 4 * bend * w3, drop * 0.02f); }
    return 1 / w;
}

M3dColour M3dMisty(const M3dShot *s, M3dColour c, float far, float rise)
{
    const M3dEye *e = &s->eye;
    if (!e->split) return c;
    const float at = M3dClamp((1 / far - s->mist_from) / (1.0f / 60 - s->mist_from), 0, 1) * kMists;
    const int i = (int)at;
    const M3dColour m = i < kMists ? Mixed(s->mist[i], s->mist[i + 1], at - (float)i) : s->mist[kMists];
    c = (M3dColour){ c.b + m.b * (1 - c.b / 255), c.g + m.g * (1 - c.g / 255), c.r + m.r * (1 - c.r / 255) };
    /* What looks over the horizon goes into the sky behind it. */
    const float over = far * 1.6f / e->brim - 1;
    return over > 0 ? Mixed(c, M3dSkyTowards(s, M3dMost(0, e->dip + rise) * e->f / (float)e->scale / 110), M3dLeast(0.35f + over * 1.1f, 1)) : c;
}

typedef struct Row { const M3dShot *s; float v, beyond, *near; const uint16_t *face; uint32_t *out; int y; } Row;

/* One dot of the picture. 0: the sky is there; 1: something; 2: open sea. */
static int DotOf(const Row *r, int x, float beside, M3dColour *colour)
{
    const M3dShot *s = r->s;
    const M3dEye *e = &s->eye;
    const float u = ((float)x + 0.5f - e->cx) / e->f, v = r->v;
    const float ray[3] = { e->ahead[0] + u * e->right[0] + v * e->down[0], e->ahead[1] + u * e->right[1] + v * e->down[1], e->ahead[2] + u * e->right[2] + v * e->down[2] };
    const float flat = ray[0] * ray[0] + ray[2] * ray[2];
    float *near = &r->near[x];
    int bare = *near <= 0;
    if (bare) *near = SeaNear(e, -ray[1], flat, beside);
    else if (*near * *near < flat * r->beyond) {                /* past the horizon: is the sea before it? */
        const float sea = SeaNear(e, -ray[1], flat, 0);
        if (sea > *near) *near = sea, bare = 1;
    }
    if (*near <= 0) return 0;
    const float away = 1 / *near, ground = sqrtf(M3dMost(flat, 1e-6f)), seen = M3dMost(-ray[1], 0.03f), per = 1 / ground;
    Look k = { .x = e->x + ray[0] * away, .z = e->z + ray[2] * away, .ray = { ray[0], ray[1], ray[2] }, .wide = away / e->f, .ax = ray[0] * per, .az = ray[2] * per };
    k.deep = e->split ? k.wide * sqrtf(flat + ray[1] * ray[1]) / seen : k.wide;
    const int open = bare && s->view->depth && IsOpenSea(&k);
    if (open) *colour = Water(s, &k, SeaColour(&k, Log2(M3dMost(k.wide, k.deep * 0.45f))), 60, 0, 1 - M3dCraftShade(s, k.x, k.z), 0);
    else {
        const float far = flat * away * away;
        k.up = bare ? 0 : e->up + ray[1] * away + e->bend * far * far;
        *colour = !bare && r->face[x] ? MarkDot(s, &k, &s->land->face[r->face[x] - 1]) : LandDot(s, &k);
    }
    if (e->split) *colour = M3dMisty(s, *colour, away * ground, ray[1] * per);
    return open ? 2 : 1;
}

void M3dGroundBand(const M3dShot *s, int y0, int y1)
{
    const M3dEye *e = &s->eye;
    if (!s_map.colour[0]) return;
    Row r = { .s = s, .beyond = e->split && e->bend > 0 ? 1.6f * 1.6f / (e->brim * e->brim) : 0 };
    for (r.y = y0; r.y < y1; r.y++) {
        r.near = s->near + (size_t)r.y * (size_t)e->w, r.face = s->face + (size_t)r.y * (size_t)e->w, r.out = s->out + (size_t)r.y * (size_t)e->w;
        r.v = ((float)r.y + 0.5f - e->cy) / e->f;
        int sky = -1, before = 0;
        M3dColour last = { 0, 0, 0 }, c;
        for (int x = 0; x < e->w; x++) {
            /* Waves are wider than a dot: in the open sea every second one is the mean of its neighbours. */
            if (before == 2 && x + 1 < e->w && r.near[x] <= 0 && r.near[x + 1] <= 0) {
                if (DotOf(&r, x + 1, r.near[x - 1], &c) != 2) { r.near[x + 1] = 0; goto alone; }
                r.near[x] = (r.near[x - 1] + r.near[x + 1]) * 0.5f;
                r.out[x] = M3dPack((M3dColour){ (last.b + c.b) * 0.5f, (last.g + c.g) * 0.5f, (last.r + c.r) * 0.5f }, s->fade);
                r.out[++x] = M3dPack(c, s->fade), last = c;
                continue;
            }
        alone:
            before = DotOf(&r, x, before && r.near[x] <= 0 ? r.near[x - 1] : 0, &c);
            if (!before) { if (sky < 0) sky = x; continue; }
            if (sky >= 0) M3dSkyRow(s, r.y, sky, x), sky = -1;
            r.out[x] = M3dPack(c, s->fade), last = c;
        }
        if (sky >= 0) M3dSkyRow(s, r.y, sky, e->w);
    }
}
