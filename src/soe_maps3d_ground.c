/*
 * 3D maps, the flights: what the land looks like (docs/renderer/flight.md, *Colours*).
 *
 * The game's map says which ground lies where and in which colours, today's CGRAM what they look like today: so every recoloured flight comes by
 * itself. But a dot of it is as wide as a tree. So its outlines are cut anew from soft ones, its colours are the mean of the ground around, without
 * the huts, walls and trees painted on it, and what is finer than a dot comes from patterns (soe_maps3d_grain.c).
 */
#include "soe_maps3d_flight.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_read.h"

enum { kSizes = 7, kPatch = 16, kPatches = kLandSize / kPatch, kMostWide = 4096, kDeep = 30 /* dots from the shore */, kWash = 256 /* the colours, a dot for four by four */, kLiftCells = 128 };
#define kSlope 26.0f                   /* bytes a slope of 1 */
#define kShoreStep 3.0f                /* bytes a dot from the shore; 128 is the shore, more is water */
enum { kGreys = 32, kBrowns = 40, kGreens = 48, kPurples = 64, kFlames = 72, kSands = 88 };       /* rows of CGRAM, light to dark */

typedef enum { kWashGround, kWashWood, kWashRock, kWashSea, kWashes } Wash;

/* The first three whole and in halves, going round at every size.
 *   what   water, wood, rock, sand: outlines, 128 is the edge
 *   more   cliff, paved, bog, warmth of a fire
 *   form   slope along x, along z (128 is none), how much of the sky it sees, shore */
static struct {
    M3dFour *what[kSizes], *more[kSizes], *form[kSizes];
    M3dFour *run;                               /* on water: which way it runs or, by the sea, where the land is; 128 none */
    M3dFour wash[kWashes][kWash * kWash];       /* the mean colours; of the ground also how green it is */
    uint32_t built;
    uint16_t cgram[128];
    uint8_t sea[kPatches * kPatches];           /* nothing but open water here and in the patches around */
    float lift[kLiftCells * kLiftCells];        /* how high the land and what stands on it is, wide around */
} s_map;

static void Halve(const M3dFour *from, M3dFour *to, int n)
{
    for (int z = 0; z < n; z++) for (int x = 0; x < n; x++) {
        const M3dFour *a = from + z * 2 * n * 2 + x * 2, *b = a + n * 2;
        to[z * n + x] = (a[0] + a[1] + b[0] + b[1] + 0x0002000200020002ull) >> 2 & kFour;
    }
}

static int Room(void)
{
    if (s_map.run) return 1;
    size_t all = 0;
    for (int i = 0; i < kSizes; i++) all += (size_t)kLandDots >> 2 * i;
    M3dFour *p = malloc((all * 3 + kLandDots) * sizeof *p);
    if (!p) return 0;
    for (int i = 0; i < kSizes; i++) for (int k = 0; k < 3; k++) (k == 0 ? s_map.what : k == 1 ? s_map.more : s_map.form)[i] = p, p += (size_t)kLandDots >> 2 * i;
    s_map.run = p;
    return 1;
}

typedef struct Filling { const M3dLand *l; const uint8_t *open; const float *shore; } Filling;

static void FormBand(int band, int bands, void *data)
{
    const Filling *f = data;
    const M3dLand *l = f->l;
    for (int z = kLandSize / bands * band; z < kLandSize / bands * (band + 1); z++) for (int x = 0; x < kLandSize; x++) {
        const int i = z * kLandSize + x, e = M3dLandAt(x + 1, z), w = M3dLandAt(x - 1, z), s = M3dLandAt(x, z + 1), n = M3dLandAt(x, z - 1);
        s_map.form[0][i] = M3dFourOf(M3dByte(128 + (l->up[e] - l->up[w]) * 0.5f * kSlope), M3dByte(128 + (l->up[s] - l->up[n]) * 0.5f * kSlope), f->open[i], M3dByte(128 + f->shore[i] * kShoreStep));
        s_map.what[0][i] = M3dFourOf(l->soft[kSoftWater][i], l->soft[kSoftWood][i], l->soft[kSoftRock][i], l->soft[kSoftSand][i]);
        float warm = 0;
        for (int k = 0; k < l->fires; k++) {
            const float dx = (float)x + 0.5f - l->fire[k].x, dz = (float)z + 0.5f - l->fire[k].z, near = 1 - sqrtf(dx * dx + dz * dz) / (l->fire[k].size * 5);
            if (near > 0) warm = M3dMost(warm, near * near);
        }
        s_map.more[0][i] = M3dFourOf(l->soft[kSoftCliff][i], l->soft[kSoftPaved][i], l->soft[kSoftTar][i], M3dByte(warm * 255));
        float rx = 0, rz = 0;
        if (l->kind[i] == kLandLake && l->run[i] > 0) {
            /* Downhill along the water, over a few dots. */
            for (int j = -2; j <= 2; j++) for (int m = -2; m <= 2; m++) { const int at = M3dLandAt(x + m, z + j); if (l->run[at] > 0 || l->kind[at] == kLandSea) { const float d = l->run[at] - l->run[i]; rx -= d * (float)m, rz -= d * (float)j; } }
            const float len = sqrtf(rx * rx + rz * rz);
            if (len > 0.5f) rx /= len, rz /= len; else rx = rz = 0;
        }
        s_map.run[i] = M3dFourOf(M3dByte(128 + rx * 120), M3dByte(128 + rz * 120), 0, 0);
    }
}

/* From the shore on both sides, in dots: water more than 0, land less. */
static void Shores(const M3dLand *l, float *shore)
{
    for (int i = 0; i < kLandDots; i++) shore[i] = l->soft[kSoftWater][i] >= 128 ? 60 : -60;
    for (int side = 0; side < 2; side++) for (int round = 0; round < 2; round++) for (int back = 0; back < 2; back++) for (int n = 0; n < kLandDots; n++) {
        const int i = back ? kLandDots - 1 - n : n, x = i % kLandSize, z = i / kLandSize, d = back ? 1 : -1;
        const float own = side ? -shore[i] : shore[i];
        if (own <= 0) continue;
#define Of(a, b) M3dMost(side ? -shore[M3dLandAt(a, b)] : shore[M3dLandAt(a, b)], 0)
        const float near = M3dLeast(M3dLeast(Of(x + d, z), Of(x, z + d)) + 1, M3dLeast(Of(x + d, z + d), Of(x - d, z + d)) + 1.4142f);
#undef Of
        if (near < own) shore[i] = side ? -near : near;
    }
    /* Where the outline runs between two dots, the first one counts by how far it is from it. */
    for (int i = 0; i < kLandDots; i++) if (fabsf(shore[i]) <= 1) shore[i] = ((float)l->soft[kSoftWater][i] - 128) / 90; else shore[i] -= shore[i] > 0 ? 0.5f : -0.5f;
}

static void FindSea(const M3dLand *l)
{
    static uint8_t open[kPatches * kPatches];
    memset(open, 1, sizeof open);
    for (int i = 0; i < kLandDots; i++)
        if (l->kind[i] != kLandSea) open[(i / kLandSize / kPatch) * kPatches + i % kLandSize / kPatch] = 0;
    for (int z = 0; z < kPatches; z++) for (int x = 0; x < kPatches; x++) {
        int all = 1;
        for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) all &= open[((z + j) & (kPatches - 1)) * kPatches + ((x + i) & (kPatches - 1))];
        s_map.sea[z * kPatches + x] = (uint8_t)all;
    }
}

/* The highest within three cells, evened out twice: a hill over every hill, for the camera to glide along. */
static void Lifts(const M3dLand *l)
{
    enum { kDots = kSolidSize / kLiftCells, kAll = kLiftCells - 1 };
    static float a[kLiftCells * kLiftCells], b[kLiftCells * kLiftCells];
    for (int z = 0; z < kLiftCells; z++) for (int x = 0; x < kLiftCells; x++) {
        float top = 0;
        for (int j = 0; j < kDots; j++) for (int i = 0; i < kDots; i++) top = M3dMost(top, l->solid[(z * kDots + j) * kSolidSize + x * kDots + i]);
        a[z * kLiftCells + x] = top;
    }
    for (int z = 0; z < kLiftCells; z++) for (int x = 0; x < kLiftCells; x++) {
        float top = 0;
        for (int j = -3; j <= 3; j++) for (int i = -3; i <= 3; i++) if (i * i + j * j <= 10) top = M3dMost(top, a[((z + j) & kAll) * kLiftCells + ((x + i) & kAll)]);
        b[z * kLiftCells + x] = top;
    }
    for (int round = 0; round < 3; round++) {
        for (int z = 0; z < kLiftCells; z++) for (int x = 0; x < kLiftCells; x++) {
            float sum = 0;
            for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) sum += b[((z + j) & kAll) * kLiftCells + ((x + i) & kAll)];
            a[z * kLiftCells + x] = sum / 9;
        }
        memcpy(b, a, sizeof b);
    }
    memcpy(s_map.lift, b, sizeof b);
}

float M3dGroundLift(const M3dLand *l, float x, float z)
{
    if (s_map.built != l->built) return 0;
    const float fx = x / (kLandSize / kLiftCells) - 0.5f, fz = z / (kLandSize / kLiftCells) - 0.5f;
    const int ix = M3dFloor(fx), iz = M3dFloor(fz), all = kLiftCells - 1;
    float sum = 0;
    /* A cubic spline: its slope has no corners, so the camera has none. */
    const float tx = fx - (float)ix, tz = fz - (float)iz;
    const float px[4] = { (1 - tx) * (1 - tx) * (1 - tx), 3 * tx * tx * tx - 6 * tx * tx + 4, -3 * tx * tx * tx + 3 * tx * tx + 3 * tx + 1, tx * tx * tx };
    const float pz[4] = { (1 - tz) * (1 - tz) * (1 - tz), 3 * tz * tz * tz - 6 * tz * tz + 4, -3 * tz * tz * tz + 3 * tz * tz + 3 * tz + 1, tz * tz * tz };
    for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) sum += px[i] * pz[j] * s_map.lift[((iz + j - 1) & all) * kLiftCells + ((ix + i - 1) & all)];
    return sum / 36;
}

/* ---- the colours ---- */

/* The mean colour of one kind of ground, four by four dots, and where there is none of it that of the nearest there is. */
static void Washed(const M3dLand *l, const M3dColour *colour, Wash which, M3dFour *out)
{
    enum { kLevels = 9 };
    typedef struct Sum { float b, g, r, green, n; } Sum;
    static Sum sum[kLevels][kWash * kWash];
    memset(sum[0], 0, sizeof sum[0]);
    for (int i = 0; i < kLandDots; i++) {
        const int kind = l->kind[i], row = l->dot[i] >> 3, tile = l->tile[(i / kLandSize >> 3) * kLandTiles + (i % kLandSize >> 3)];
        int is, green = 0;
        switch (which) {
        case kWashGround: is = kind == kLandGround && (row == 11 || row == 6) && !((tile >= 0x68 && tile <= 0x71) || tile == 0x76 || tile == 0x77 || (tile >= 0x7E && tile <= 0x93)), green = row == 6; break;
        case kWashWood: is = kind == kLandWood && row == 6; break;
        case kWashRock: is = kind == kLandRock; break;
        default: is = kind == kLandSea || kind == kLandLake; break;
        }
        if (!is) continue;
        Sum *s = &sum[0][(i / kLandSize >> 2) * kWash + (i % kLandSize >> 2)];
        const M3dColour c = colour[l->dot[i] & 127];
        s->b += c.b, s->g += c.g, s->r += c.r, s->green += (float)green, s->n += 1;
    }
    for (int k = 1; k < kLevels; k++) for (int z = 0, n = kWash >> k; z < n; z++) for (int x = 0; x < n; x++) {
        Sum t = { 0, 0, 0, 0, 0 };
        for (int j = 0; j < 4; j++) { const Sum *a = &sum[k - 1][(z * 2 + (j >> 1)) * n * 2 + x * 2 + (j & 1)]; t.b += a->b, t.g += a->g, t.r += a->r, t.green += a->green, t.n += a->n; }
        sum[k][z * n + x] = t;
    }
    /* Down again: where there is little, the coarser one helps out. */
    for (int k = kLevels - 2; k >= 0; k--) for (int z = 0, n = kWash >> k; z < n; z++) for (int x = 0; x < n; x++) {
        Sum *a = &sum[k][z * n + x];
        const Sum *up = &sum[k + 1][(z >> 1) * (n >> 1) + (x >> 1)];
        const float help = up->n > 0 ? 6 / up->n : 0;
        a->b += up->b * help, a->g += up->g * help, a->r += up->r * help, a->green += up->green * help, a->n += up->n * help;
    }
    for (int z = 0; z < kWash; z++) for (int x = 0; x < kWash; x++) {
        Sum t = { 0, 0, 0, 0, 0 };
        for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
            const Sum *a = &sum[0][((z + j) & (kWash - 1)) * kWash + ((x + i) & (kWash - 1))];
            const float w = a->n > 0 ? (float)((2 - abs(i)) * (2 - abs(j))) / a->n : 0;
            t.b += a->b * w, t.g += a->g * w, t.r += a->r * w, t.green += a->green * w, t.n += a->n * w;
        }
        const float k = t.n > 0 ? 1 / t.n : 0;
        out[z * kWash + x] = M3dFourOf(M3dByte(t.b * k), M3dByte(t.g * k), M3dByte(t.r * k), M3dByte(t.green * k * 255));
    }
}

void M3dGroundLight(const M3dShot *s)
{
    if (!Room()) return;
    const M3dLand *l = s->land;
    const int other = s_map.built != l->built;
    if (other) {
        float *shore = malloc(kLandDots * sizeof *shore);
        if (!shore) return;
        Shores(l, shore);
        Filling f = { l, M3dShadeOpen(l), shore };
        M3dParallel(FormBand, &f);
        free(shore);
        FindSea(l), Lifts(l);
        for (int i = 1; i < kSizes; i++) Halve(s_map.what[i - 1], s_map.what[i], kLandSize >> i), Halve(s_map.more[i - 1], s_map.more[i], kLandSize >> i), Halve(s_map.form[i - 1], s_map.form[i], kLandSize >> i);
        s_map.built = l->built;
    }
    if (other || memcmp(s_map.cgram, s->view->cgram, sizeof s_map.cgram)) {
        M3dColour colour[128];
        for (int i = 0; i < 128; i++) colour[i] = M3dCgram(s->view->cgram[i]);
        for (int k = 0; k < kWashes; k++) Washed(l, colour, (Wash)k, s_map.wash[k]);
        memcpy(s_map.cgram, s->view->cgram, sizeof s_map.cgram);
    }
}

/* ---- reading ---- */

/* A map between two of its sizes. */
typedef struct Place { M3dTaps taps[2]; int size; M3dFour part; } Place;

static inline Place PlaceOf(float x, float z, float size)
{
    Place p;
    size = M3dClamp(size, 0, (float)(kSizes - 1));
    p.size = (int)size, p.part = (M3dFour)((size - (float)p.size) * 256);
    const float k = 1 / (float)(1 << p.size);
    p.taps[0] = M3dTapsOf(kLandSize >> p.size, x * k, z * k);
    if (p.part) p.taps[1] = M3dTapsOf(kLandSize >> (p.size + 1), x * k * 0.5f, z * k * 0.5f);
    return p;
}
static inline M3dFour ReadAt(M3dFour *const *map, const Place *p)
{
    const M3dFour a = M3dRead(map[p->size], &p->taps[0]);
    return p->part ? (a * (256 - p->part) + M3dRead(map[p->size + 1], &p->taps[1]) * p->part) >> 8 & kFour : a;
}
static inline M3dColour ColourOf(M3dFour c) { return (M3dColour){ M3dByteAt(c, 0), M3dByteAt(c, 1), M3dByteAt(c, 2) }; }
static inline M3dFour WashAt(Wash w, float x, float z) { const M3dTaps t = M3dTapsOf(kWash, x * 0.25f, z * 0.25f); return M3dRead(s_map.wash[w], &t); }

/* ---- light ---- */

/* The drawn colour is that of level ground in the sun: both parts of the light add up to 1 there. */
static inline M3dColour Lit(const M3dShot *s, M3dColour c, const float *n, float open, float sun)
{
    const float on = M3dMost(0, M3dDot3(n, s->sun)) / M3dMost(s->sun[1], 0.42f) * sun, sky = open * (0.72f + 0.28f * n[1]);
    return (M3dColour){ c.b * (s->sky_rgb[0] * sky + s->sun_rgb[0] * on), c.g * (s->sky_rgb[1] * sky + s->sun_rgb[1] * on), c.r * (s->sky_rgb[2] * sky + s->sun_rgb[2] * on) };
}
static inline M3dColour Warmed(const M3dShot *s, const M3dLook *k, M3dColour c, M3dColour own, float warm)
{
    if (warm <= 0) return c;
    const float w = warm * (0.8f + 0.2f * sinf(s->time * 11 + k->x)) * s->lamps;
    return (M3dColour){ c.b + own.b * w * 0.3f, c.g + own.g * w * 0.85f, c.r + own.r * w * 1.5f };
}

/* The sun at a place: shadows of the land and all that stands there, of clouds that drift by, and of the machine. */
static inline float SunAt(const M3dShot *s, float x, float up, float z, float soft)
{
    float sun = M3dShadeAt(x, up, z, soft);
    if (sun > 0 && s->clouds > 0) sun *= 1 - s->clouds * M3dSmoothstep((M3dSlow(x + s->time * 2.1f, z + s->time * 0.8f, 512) - 0.56f) * 6);
    return sun > 0 && s->cast.dark > 0 ? sun * (1 - M3dCraftShade(s, x, up, z)) : sun;
}

float M3dGroundSun(const M3dShot *s, float x, float up, float z) { return SunAt(s, x, up, z, 2); }

/* Rain makes it dark, snow lies where it is level. */
static inline M3dColour Weathered(const M3dShot *s, const M3dLook *k, M3dColour c, float level, float noise)
{
    if (s->wet > 0) c = M3dScaled(c, 1 - 0.30f * s->wet);
    if (s->white > 0) {
        const float here = s->white_all ? 1 : M3dClamp((500 - k->x + kLandSize * floorf(k->x / kLandSize)) / 70, 0, 1) * M3dClamp((540 - k->z + kLandSize * floorf(k->z / kLandSize)) / 70, 0, 1);
        const float much = here * M3dClamp((s->white * 1.5f + (level - 0.86f) * 3.2f + (noise - 0.5f) * 0.9f - 0.25f) * 1.6f, 0, 1);
        if (much > 0) c = M3dMixed(c, (M3dColour){ 250, 240, 232 }, much * 0.94f);
    }
    return c;
}

/* ---- one dot ---- */

static inline float Cut(float v, float sharp) { return M3dClamp((v - 128) * sharp + 0.5f, 0, 1); }

/* Which way a pattern lies on a slope: from above, or on steep ground from the side. */
static inline M3dFour OnSlope(const M3dLook *k, M3dGrain g, float sx, float sz, float size)
{
    const float ax = fabsf(sx), az = fabsf(sz), wide = M3dMost(k->wide, k->deep * 0.3f);
    if (ax < 0.9f && az < 0.9f) return M3dGrainAt(g, k->x, k->z, size, wide);
    return ax > az ? M3dGrainAt(g, k->z, k->up * 1.1f + k->x * 0.3f, size, k->wide) : M3dGrainAt(g, k->x, k->up * 1.1f + k->z * 0.3f, size, k->wide);
}

typedef struct Ground { M3dColour c; float gx, gz; } Ground;      /* gx, gz: what the pattern adds to the slope */

static inline void Lay(Ground *g, M3dColour c, M3dFour grain, float bright, float bump, float part)
{
    const float k = 1 + (M3dByteAt(grain, 0) - 128) * (1.0f / 128) * bright;
    g->c = M3dMixed(g->c, M3dScaled(c, k), part);
    g->gx += ((M3dByteAt(grain, 1) - 128) * (1.0f / 128) * bump - g->gx) * part, g->gz += ((M3dByteAt(grain, 2) - 128) * (1.0f / 128) * bump - g->gz) * part;
}

/* The crater: a pool that shines by itself, bright where its crust is torn; the walls round it take of its light. */
static M3dColour Molten(const M3dShot *s, const M3dLook *k, M3dColour c, float foot)
{
    const float dx = M3dNearby(k->x - s->land->crater_x), dz = M3dNearby(k->z - s->land->crater_z);
    if (fabsf(dx) > 11 || fabsf(dz) > 11) return c;
    const uint16_t *cg = s->view->cgram;
    const float r = sqrtf(dx * dx + dz * dz), t = s->time * 0.22f;
    const M3dFour a = M3dGrainAt(kGrainRock, k->x + t, k->z + 0.4f * t, 13, foot), b = M3dGrainAt(kGrainPlaster, k->x - 0.7f * t, k->z + t, 9, foot);
    const float torn = M3dClamp((M3dByteAt(a, 0) + M3dByteAt(b, 0) - 256) * 0.011f + 0.50f + 0.10f * sinf(s->time * 1.1f + k->x * 0.7f), 0, 1), pool = M3dClamp((6.4f - r) * 1.4f + torn - 0.5f, 0, 1);
    const M3dColour crust = M3dCgram(cg[kFlames + 6]), red = M3dCgram(cg[kFlames + 2]), hot = M3dScaled(M3dCgram(cg[kFlames]), 1.28f), glow = torn < 0.5f ? M3dMixed(crust, red, torn * 2) : M3dMixed(red, hot, torn * 2 - 1);
    const float wall = M3dClamp((11 - r) * 0.2f, 0, 1) * (0.35f + 0.4f * s->night);
    return M3dMixed(M3dAdded(c, red, wall * wall), glow, pool);
}

static M3dColour LandDot(const M3dShot *s, const M3dLook *k)
{
    if (!s->view->depth) return M3dCgram(s->view->cgram[s->land->dot[M3dLandAt(M3dFloor(k->x), M3dFloor(k->z))]]);        /* the game's own dot */
    const uint16_t *cg = s->view->cgram;
    const float foot = M3dMost(k->wide, k->deep * 0.4f), size = M3dLog2(M3dMost(foot, 0.02f)), sharp = 1 / M3dMost(18, 74 * foot);
    const Place at = PlaceOf(k->x, k->z, size);
    const M3dFour what = ReadAt(s_map.what, &at), more = ReadAt(s_map.more, &at), form = ReadAt(s_map.form, &at);
    const float relief = s->eye.relief, sx = (M3dByteAt(form, 0) - 128) / kSlope * relief, sz = (M3dByteAt(form, 1) - 128) / kSlope * relief, open = M3dByteAt(form, 2) * (1.0f / 255);
    const float steep = sqrtf(sx * sx + sz * sz), shore = (M3dByteAt(form, 3) - 128) / kShoreStep;
    const float water = Cut(M3dByteAt(what, 0), sharp), bog = Cut(M3dByteAt(more, 2), sharp), wet = M3dMost(water, bog);
    const float sun = SunAt(s, k->x, k->up / M3dMost(relief, 0.05f) + 0.12f, k->z, 0.5f);
    M3dColour c = { 0, 0, 0 };
    if (wet < 1) {
        const M3dFour ground = WashAt(kWashGround, k->x, k->z);
        Ground g = { ColourOf(ground), 0, 0 };
        /* What lies on top hides the rest: where one kind of ground covers a place for sure, the others are not asked. */
        const float whole = 128 + 45 + 0.5f / (sharp * 0.6f), sand1 = M3dByteAt(what, 3), wood1 = M3dByteAt(what, 1), rock1 = M3dByteAt(what, 2);
        float rag = 0, tone = 0.5f;
        if (sand1 < whole && wood1 < whole && rock1 < whole) {
            const M3dFour earth = OnSlope(k, kGrainEarth, sx, sz, 16);
            const float green = M3dByteAt(ground, 3) * (1.0f / 255), tuft = M3dByteAt(earth, 3) * (1.0f / 255), grass = M3dClamp((green * 2.6f + 0.22f - (1 - tuft)) * 2.2f, 0, 1);
            rag = (tuft - 0.5f) * 90 * M3dClamp(1.5f - foot, 0, 1), tone = M3dByteAt(earth, 0) * (1.0f / 255);
            Lay(&g, M3dScaled(M3dMixed(g.c, M3dCgram(cg[kGreens + 2]), 0.62f * grass), 1.12f), earth, 0.85f, 0.34f, 1);
        }
        const float sand = Cut(sand1 + rag * 0.5f, sharp * 0.6f), wood = Cut(wood1 + rag, sharp * 0.7f);
        if (sand > 0) { const M3dFour dune = M3dGrainAt(kGrainSand, k->x, k->z, 16, foot); Lay(&g, ColourOf(ground), dune, 0.8f, 0.42f, sand), tone = M3dByteAt(dune, 0) * (1.0f / 255); }
        if (wood > 0) {
            /* Leaves on the ground between the trunks; from afar the roof of the wood itself. */
            const float roof = M3dRoof(k->far), size_of = roof > 0.5f ? 32 : 8;
            const M3dFour leaves = M3dGrainAt(kGrainLeaves, k->x, k->z, size_of, foot);
            Lay(&g, M3dScaled(ColourOf(WashAt(kWashWood, k->x, k->z)), 0.95f + 0.38f * roof), leaves, 0.9f, 0.3f + 0.5f * roof, wood);
        }
        const float paved = Cut(M3dByteAt(more, 1), sharp);
        if (paved > 0) Lay(&g, M3dCgram(cg[kGreys + 1]), M3dGrainAt(kGrainPaving, k->x, k->z, 8, foot), 0.8f, 0.3f, paved);
        /* A cliff shows its layers; any other steep ground its rock. */
        const float cliff = M3dClamp(M3dMost(Cut(M3dByteAt(more, 0) + 40, sharp * 0.6f) * M3dClamp(steep * 1.6f - 0.5f, 0, 1), M3dClamp(steep * 1.5f - 1.35f, 0, 1)), 0, 1), rock = Cut(M3dByteAt(what, 2) + rag, sharp * 0.6f);
        if (cliff > rock && cliff > 0) {
            const M3dFour stone = OnSlope(k, kGrainRock, sx, sz, 16);
            const float bend = M3dSlow(k->x, k->z, 64) * 3.5f, layer = k->up * 0.62f + bend + (M3dByteAt(stone, 3) - 128) * 0.0028f, in = layer - floorf(layer), dark = M3dClamp((k->up - 5.6f) * 0.34f, 0, 0.75f);
            const M3dColour light = M3dCgram(cg[kBrowns + 2]), deep = M3dCgram(cg[kBrowns + 5]);
            const M3dColour band = M3dMixed(light, deep, M3dSmoothstep(M3dLeast(in, 1 - in) * 2.6f));
            Lay(&g, M3dMixed(M3dMixed(band, ColourOf(ground), 0.32f), M3dCgram(cg[kPurples + 3]), dark), stone, 1.0f, 0.85f, cliff);
        }
        if (rock > 0) {
            const M3dFour stone = OnSlope(k, kGrainRock, sx, sz, 32);
            const M3dColour own = ColourOf(WashAt(kWashRock, k->x, k->z));
            /* Scree gathers where it is less steep, bare crags are lighter. */
            Lay(&g, M3dMixed(own, M3dCgram(cg[kPurples + 1]), M3dClamp(steep * 0.35f - 0.12f, 0, 0.45f)), stone, 1.05f, 1.0f, rock);
            const float near = M3dClamp(1.2f - foot * 2, 0, 1) * rock;
            if (near > 0) {
                const M3dFour fine = OnSlope(k, kGrainRock, sz, sx, 8);
                g.c = M3dScaled(g.c, 1 + (M3dByteAt(fine, 0) - 128) * (1.0f / 128) * 0.5f * near), g.gx += (M3dByteAt(fine, 1) - 128) * (1.0f / 128) * 0.5f * near, g.gz += (M3dByteAt(fine, 2) - 128) * (1.0f / 128) * 0.5f * near;
            }
        }
        /* Wet sand where the waves have been. */
        if (shore > -2.2f && water < 1) g.c = M3dScaled(g.c, 1 - 0.34f * M3dClamp((shore + 1.9f) * 0.9f, 0, 1));
        const float nx = -sx - g.gx, nz = -sz - g.gz, one = 1 / sqrtf(1 + nx * nx + nz * nz), n[3] = { nx * one, one, nz * one };
        g.c = Weathered(s, k, g.c, 1 / sqrtf(1 + steep * steep), tone);
        c = Warmed(s, k, Lit(s, g.c, n, open, sun), g.c, M3dByteAt(more, 3) * (1.0f / 255));
        if (rock > 0 && s->land->crater) c = Molten(s, k, c, foot);
    }
    if (wet > 0) {
        M3dWet w = { .shore = M3dMost(shore, 0), .steep = steep, .sun = sun };
        if (bog > water) w.tar = 1, w.bed = M3dScaled(M3dCgram(cg[98]), 0.7f), w.shore = 9;
        else {
            w.bed = ColourOf(WashAt(kWashSea, k->x, k->z));
            const M3dTaps t = M3dTapsOf(kLandSize, k->x, k->z);
            const M3dFour run = M3dRead(s_map.run, &t);
            const float rx = (M3dByteAt(run, 0) - 128) / 120, rz = (M3dByteAt(run, 1) - 128) / 120, len = rx * rx + rz * rz;
            if (len > 0.05f) {
                const float one = 1 / sqrtf(len);
                w.run_x = rx * one, w.run_z = rz * one, w.run = M3dLandUp(s->land->run, k->x, k->z);
            } else if (s->land->kind[M3dLandAt(M3dFloor(k->x), M3dFloor(k->z))] == kLandLake) w.shore += 34;       /* no surf on a lake */
        }
        const M3dColour sea = M3dSeaDot(s, k, &w);
        c = wet < 1 ? M3dMixed(c, sea, wet) : sea;
    }
    return c;
}

/* ---- what stands there ---- */

/* The windows of a wall: arched, a storey every 3.3 dots; 0 wall, 1 pane. */
static inline float Window(float along, float up, float sharp)
{
    const float u = along * 0.42f, v = up * 0.30f - 0.25f, fu = u - floorf(u), fv = v - floorf(v);
    if (v < 0) return 0;
    const float a = fabsf(fu - 0.5f) / 0.42f, b = (fv - 0.5f) / 0.30f, arch = b > 0.25f ? (b - 0.25f) * (b - 0.25f) * 1.3f : 0;
    return M3dClamp((0.40f - a - arch) * sharp, 0, 1) * M3dClamp((0.85f - fabsf(b)) * sharp, 0, 1);
}

static M3dColour MarkDot(const M3dShot *s, const M3dLook *k, const M3dFace *f)
{
    const uint16_t *cg = s->view->cgram;
    const float dx = M3dNearby(k->x - f->cx), dz = M3dNearby(k->z - f->cz), foot = M3dMost(k->wide, 0.004f), sharp = M3dLeast(1 / foot, 60);
    float n[3] = { f->n[0], f->n[1], f->n[2] }, along, down;
    if (f->look == kFaceWater) {
        const M3dWet w = { .bed = M3dCgram(cg[f->colour]), .shore = 40, .sun = SunAt(s, k->x, k->up + 0.1f, k->z, 0.4f) };
        return M3dSeaDot(s, k, &w);
    }
    if (f->round) {
        const float flat = sqrtf(M3dMost(dx * dx + dz * dz, 1e-4f)), side = sqrtf(M3dMost(0, 1 - n[1] * n[1])), in = n[0] * dx + n[2] * dz < 0 ? -1.0f : 1.0f;
        n[0] = dx / flat * side * in, n[2] = dz / flat * side * in;
        along = atan2f(dz, dx) * f->round * 0.5f, down = n[1] > 0.3f ? flat * 1.2f - (k->up - f->low) * 0.5f : -(k->up - f->low);
    } else if (fabsf(n[1]) > 0.95f) along = dx, down = dz;
    else {
        const float one = 1 / sqrtf(n[0] * n[0] + n[2] * n[2]);
        along = (dz * n[0] - dx * n[2]) * one, down = n[1] > 0.25f ? (dx * n[0] + dz * n[2]) * one / n[1] : -(k->up - f->low);
    }
    M3dColour c = M3dCgram(cg[f->colour]);
    if (f->look == kFaceGlow) return M3dScaled(c, (1.15f + 0.2f * sinf(s->time * 9 + k->x * 1.3f)) * (0.9f + 0.25f * s->night));
    if (f->look == kFacePane && s->night > 0.3f) return M3dScaled(M3dCgram(cg[f->other]), 0.35f + 0.8f * s->night);
    float gu = 0, gv = 0;
    if (f->look == kFacePane) c = M3dScaled(M3dCgram(cg[98]), 1.2f);
    else if (f->look == kFaceTop) c = ColourOf(WashAt(kWashGround, k->x, k->z));
    else if (f->look == kFaceBoard) {
        const float u = dx / f->size + 0.5f, v = dz / f->size + 0.5f, a = fabsf(u - floorf(u * 0.5f) * 2 - 1), b = fabsf(v - floorf(v * 0.5f) * 2 - 1);
        const float one = M3dClamp((a - 0.5f) * sharp * f->size + 0.5f, 0, 1), two = M3dClamp((b - 0.5f) * sharp * f->size + 0.5f, 0, 1), dark = one + two - 2 * one * two;
        c = M3dMixed(c, M3dCgram(cg[f->other]), dark);
        const M3dFour g = M3dGrainAt(kGrainPlaster, k->x, k->z, 8, foot);
        c = M3dScaled(c, 1 + (M3dByteAt(g, 0) - 128) * (1.0f / 128) * 0.7f);
    } else if (f->look == kFaceStripes) {
        const float u = along / f->size, a = fabsf(u - floorf(u) - 0.5f) * 2;
        c = M3dMixed(c, M3dCgram(cg[f->other]), M3dClamp((a - 0.5f) * sharp * f->size * 0.5f + 0.5f, 0, 1));
        const M3dFour g = M3dGrainAt(kGrainPlaster, along, down, 4, foot);
        gu = (M3dByteAt(g, 1) - 128) * (1.0f / 128) * 0.6f, c = M3dScaled(c, 1.04f + (M3dByteAt(g, 0) - 128) * (1.0f / 128) * 0.6f);
    } else if (f->look != kFacePaint) {
        const M3dFour g = M3dGrainAt((M3dGrain)f->grain, along, down, f->size, foot);
        c = M3dScaled(c, 1 + (M3dByteAt(g, 0) - 128) * (1.0f / 128) * 1.05f), gu = (M3dByteAt(g, 1) - 128) * (1.0f / 128) * 0.75f, gv = (M3dByteAt(g, 2) - 128) * (1.0f / 128) * 0.75f;
    }
    /* Old stone: streaks where water ran, and moss at its foot. */
    const float stands = M3dLandUp(s->land->up, k->x + n[0] * 0.8f, k->z + n[2] * 0.8f) * s->eye.relief, high = k->up - stands;
    if (f->look == kFaceGrain && fabsf(n[1]) < 0.5f) {
        const float run = M3dByteAt(M3dGrainAt(kGrainPlaster, along, k->up * 0.2f, 16, foot), 3) * (1.0f / 255);
        c = M3dScaled(c, 1.10f - 0.26f * run - 0.16f * M3dClamp(1 - high * 0.5f, 0, 1));
        if (f->other && foot < 0.5f) {
            /* Windows: dark by day, lit at night. A sill of light stone round them. */
            const float in = Window(along, k->up - f->low, sharp);
            if (in > 0) {
                c = M3dMixed(c, M3dScaled(M3dCgram(cg[98]), 0.9f), in * M3dClamp(1.6f - foot * 2.4f, 0, 1));
                if (s->night > 0.3f && in > 0.5f && (((M3dFloor(along * 0.42f) * 7 + M3dFloor(k->up * 0.30f) * 13 + (int)f->cx) & 3) != 0)) return M3dScaled(M3dCgram(cg[f->other]), 0.35f + 0.8f * s->night);
            }
        }
    }
    /* The pattern's slope lies in the face: along it and down it. */
    if (gu != 0 || gv != 0) {
        const float flat = sqrtf(n[0] * n[0] + n[2] * n[2]), ux = flat < 0.05f ? 1 : -n[2] / flat, uz = flat < 0.05f ? 0 : n[0] / flat;
        /* `down` is square to `along` and to the way it faces. */
        const float vx = n[1] * uz, vy = n[2] * ux - n[0] * uz, vz = -n[1] * ux;
        n[0] -= gu * ux - gv * vx, n[1] -= -gv * vy, n[2] -= gu * uz - gv * vz;
        const float one = 1 / sqrtf(M3dDot3(n, n));
        n[0] *= one, n[1] *= one, n[2] *= one;
    }
    const float open = (0.52f + 0.48f * M3dClamp(high / 5, 0, 1)) * (f->n[1] < -0.1f ? 0.5f : 1);
    const float sun = f->n[1] < -0.3f ? 0 : SunAt(s, k->x + n[0] * 0.55f, (k->up + 0.25f) / M3dMost(s->eye.relief, 0.05f), k->z + n[2] * 0.55f, 0.35f);
    c = M3dScaled(Weathered(s, k, c, f->n[1], 0.5f), (float)f->shade * (1.0f / 128));
    /* What the sunny ground throws back at a wall. */
    const float back = 0.10f * M3dMost(0, 1 - fabsf(n[1])) * M3dClamp(1 - high * 0.08f, 0, 1);
    return Lit(s, c, n, open + back, sun);
}

/* A pattern round a crown: from above, or from the side one looks at. */
static inline M3dFour Around(M3dGrain g, const M3dLook *k, const M3dTree *t, float dx, float dz, float high, float up, float size, float foot)
{
    const float ax = fabsf(dx), az = fabsf(dz), own = t->turn * 7;
    if (high > 0.62f && ax + az < t->size * 0.85f) return M3dGrainAt(g, k->x + own, k->z, size, foot);
    return ax > az ? M3dGrainAt(g, k->z + own, up, size, foot) : M3dGrainAt(g, k->x + own, up, size, foot);
}

static M3dColour TreeDot(const M3dShot *s, const M3dLook *k, const M3dTree *t, int part)
{
    const uint16_t *cg = s->view->cgram;
    const float dx = M3dNearby(k->x - t->x), dz = M3dNearby(k->z - t->z), up = k->up / M3dMost(s->eye.relief, 0.05f), high = M3dClamp((up - t->up) / t->tall, 0, 1), far = sqrtf(dx * dx + dz * dz) + 1e-3f, foot = M3dMost(k->wide, 0.01f);
    if (part == kTrunk) {
        const float n[3] = { dx / far, 0.1f, dz / far };
        const M3dFour bark = M3dGrainAt(kGrainPlanks, atan2f(dz, dx), up, 8, foot);
        return Lit(s, M3dScaled(M3dCgram(cg[kBrowns + 5]), 1 + (M3dByteAt(bark, 0) - 128) * (1.0f / 128)), n, 0.45f, SunAt(s, k->x + n[0] * 0.4f, up, k->z + n[2] * 0.4f, 0.8f));
    }
    const float tint = (float)t->tint * (1.0f / 255);
    float n[3], open;
    M3dColour c;
    M3dFour g;
    if (t->kind == kTreeRock) {
        g = Around(kGrainRock, k, t, dx, dz, high, up, 7, foot);
        c = M3dMixed(ColourOf(WashAt(kWashGround, k->x, k->z)), M3dCgram(cg[kGreys + 2]), 0.35f + 0.3f * tint);
        n[0] = dx / t->size, n[1] = 0.25f + high * 1.1f, n[2] = dz / t->size, open = 0.55f + 0.45f * high;
    } else {
        const int row = t->kind == kTreePine ? kGreens + 4 : t->kind == kTreePalm ? kGreens + 2 : kGreens + 3;
        g = Around(kGrainLeaves, k, t, dx, dz, high, up, t->kind == kTreePalm ? 5 : t->kind == kTreePine ? 7 : 10, foot);
        c = M3dMixed(ColourOf(WashAt(kWashWood, t->x, t->z)), M3dCgram(cg[row]), 0.5f);
        /* No two are alike: some yellower, some darker, now and then one in autumn as the map has orange dots. */
        c = (M3dColour){ c.b * (0.80f + 0.25f * tint), c.g * (1.02f + 0.30f * tint), c.r * (0.88f + 0.55f * (1 - tint)) };
        if (t->tint > 248 && t->kind == kTreeBroad) c = M3dMixed(c, M3dCgram(cg[kBrowns + 2]), 0.6f);
        c = M3dScaled(c, 1.30f + 0.42f * high);      /* half of a crown is in its own shade: together they are as light as the drawing */
        if (t->kind == kTreePine) n[0] = dx / far, n[1] = 0.75f, n[2] = dz / far;
        else if (t->kind == kTreePalm) n[0] = dx / t->size * 0.5f, n[1] = 1, n[2] = dz / t->size * 0.5f;
        else {
            /* Round as its lump is, and a little as the whole crown. */
            const M3dLump *l = &kM3dLump[t->kind][part];
            const float lx = dx / t->size - (l->x * t->c - l->z * t->s), lz = dz / t->size - (l->x * t->s + l->z * t->c), ly = (up - t->up) / t->tall - l->up;
            n[0] = lx / l->wide + dx / t->size * 0.4f, n[1] = ly / l->tall + (high - 0.42f) * 0.8f, n[2] = lz / l->wide + dz / t->size * 0.4f;
            c = M3dScaled(c, 0.90f + 0.20f * M3dClamp(ly / l->tall * 0.5f + 0.5f, 0, 1) + 0.03f * (float)(part & 3));
        }
        open = 0.46f + 0.60f * high * (0.55f + 0.45f * M3dLeast(far / t->size, 1));
    }
    const float bump = t->kind == kTreeRock ? 1.3f : 1.0f;
    n[0] -= (M3dByteAt(g, 1) - 128) * (1.0f / 128) * bump, n[2] -= (M3dByteAt(g, 2) - 128) * (1.0f / 128) * bump;
    const float one = 1 / sqrtf(M3dMost(M3dDot3(n, n), 1e-4f));
    n[0] *= one, n[1] *= one, n[2] *= one;
    c = M3dScaled(c, 1 + (M3dByteAt(g, 0) - 128) * (1.0f / 128) * 1.1f);
    c = Weathered(s, k, c, 0.55f + 0.45f * n[1], M3dByteAt(g, 0) * (1.0f / 255));
    const float sun = SunAt(s, k->x + n[0] * 0.5f, up + 0.5f, k->z + n[2] * 0.5f, 1.4f);
    M3dColour lit = Lit(s, c, n, open, sun);
    /* Leaves let some light through. */
    if (t->kind != kTreeRock) { const float through = M3dMost(0, -M3dDot3(n, s->sun)) * sun * 0.28f; lit = (M3dColour){ lit.b + c.b * through * 0.5f * s->sun_rgb[0], lit.g + c.g * through * 1.3f * s->sun_rgb[1], lit.r + c.r * through * s->sun_rgb[2] }; }
    return lit;
}

/* ---- the picture ---- */

/* 1 / distance of the sea along a ray, 0 beyond its end: high = drop * (distance along the ray), the ground sinking with the fourth power.
 * beside: the answer of the dot before, to begin with; 0: none. */
static inline float SeaNear(const M3dEye *e, float drop, float flat, float beside)
{
    if (drop <= e->dip * sqrtf(flat) || drop < 1e-4f) return 0;
    const float bend = e->bend * flat * flat;
    float w = beside > 0 ? 1 / beside : 0;
    for (int again = beside > 0 ? 0 : 1; again < 2; again++) {
        if (again) w = e->up / drop;
        for (int i = again ? 5 : 2; i > 0; i--) { const float w3 = w * w * w; w += (e->up + bend * w3 * w - drop * w) / M3dMost(drop - 4 * bend * w3, drop * 0.02f); }
        if (w > 0 && drop - 4 * bend * w * w * w > 0) break;                /* at the very horizon the dot beside may lead over it, and from there to nowhere */
    }
    return w > 0 && w < 1e6f ? 1 / w : 0;
}

M3dColour M3dMisty(const M3dShot *s, M3dColour c, float far, float rise)
{
    const M3dEye *e = &s->eye;
    if (!e->split) return c;
    const float at = M3dClamp((1 / far - s->mist_from) / (1.0f / 60 - s->mist_from), 0, 1) * kMists;
    const int i = (int)at;
    const M3dColour m = i < kMists ? M3dMixed(s->mist[i], s->mist[i + 1], at - (float)i) : s->mist[kMists];
    c = (M3dColour){ c.b + m.b * (1 - c.b / 255), c.g + m.g * (1 - c.g / 255), c.r + m.r * (1 - c.r / 255) };
    if (s->fog[0] > 0) c = M3dMixed(c, s->fog_rgb, s->fog[i]);
    /* What looks over the horizon goes into the sky behind it. */
    const float over = far * 1.6f / e->brim - 1;
    return over > 0 ? M3dMixed(c, M3dSkyTowards(s, M3dMost(0, e->dip + rise) * e->f / (float)e->scale / 110), M3dLeast(0.35f + over * 1.1f, 1)) : c;
}

typedef struct Row { const M3dShot *s; float v, beyond, *near; const uint32_t *face; uint32_t *out; int y; } Row;

/* One dot of the picture. 0: the sky is there; 1: something; 2: the open sea. beside: how near the sea is at a dot close by, 0: not known. */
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
    M3dLook k = { .x = e->x + ray[0] * away, .z = e->z + ray[2] * away, .ray = { ray[0], ray[1], ray[2] }, .wide = away / e->f, .ax = ray[0] * per, .az = ray[2] * per };
    k.deep = e->split ? k.wide * sqrtf(flat + ray[1] * ray[1]) / seen : k.wide;
    k.far = away * sqrtf(flat + ray[1] * ray[1]);
    const int open = bare && s->view->depth && M3dMost(k.wide, k.deep) < kPatch && s_map.sea[(M3dFloor(k.z) & kLandMask) / kPatch * kPatches + (M3dFloor(k.x) & kLandMask) / kPatch];
    if (open) {
        const M3dWet w = { .bed = ColourOf(WashAt(kWashSea, k.x, k.z)), .shore = kDeep, .sun = s->clouds > 0 || s->cast.dark > 0 ? SunAt(s, k.x, 0.2f, k.z, 0.5f) : 1 };
        *colour = M3dSeaDot(s, &k, &w);
    } else {
        const float far = flat * away * away;
        k.up = bare ? 0 : e->up + ray[1] * away + e->bend * far * far;
        const uint32_t what = bare ? 0 : r->face[x];
        *colour = !what ? LandDot(s, &k) : what & kTreeFace ? TreeDot(s, &k, &s->land->tree[what & ((1u << kTreePartShift) - 1)], what >> kTreePartShift & 7) : MarkDot(s, &k, &s->land->face[what - 1]);
    }
    if (e->split) *colour = M3dMisty(s, *colour, away * ground, ray[1] * per);
    return open ? 2 : 1;
}

/* Whether two colours are so near each other that what lies between them is their mean. */
static inline int Alike(uint32_t a, uint32_t b, int most)
{
    for (int shift = 0; shift < 24; shift += 8) { const int d = (int)(a >> shift & 255) - (int)(b >> shift & 255); if (d > most || d < -most) return 0; }
    return 1;
}

/* A row where every second dot is worked out. One between two that lie on the same thing and are alike is their mean; where they are not, it is
 * worked out as well: what is fine stays fine, and calm sand and walls cost half. */
static void GroundRow(const M3dShot *s, int y, int between)
{
    const M3dEye *e = &s->eye;
    const ptrdiff_t w = e->w;
    uint32_t *face = s->face + (size_t)y * (size_t)w, *out = s->out + (size_t)y * (size_t)w;
    float *near = s->near + (size_t)y * (size_t)w, beside = 0;
    const Row r = { .s = s, .v = ((float)y + 0.5f - e->cy) / e->f, .beyond = e->split && e->bend > 0 ? 1.6f * 1.6f / (e->brim * e->brim) : 0, .near = near, .face = face, .out = out, .y = y };
    const int alike = 13 + (int)(M3dLeast(s->speed * 0.4f, 13) + 22 * M3dClamp((s->view->took - 9) / 5, 0, 1));         /* what rushes by needs less, and so does a slow machine */
    uint8_t done[kMostWide];
    M3dColour c;
    memset(done, 0, sizeof done);
    /* Waves and clouds are higher than a dot. In a row between two finished ones the open sea and the plain sky are the mean of these. */
    for (int x = 0; x < e->w; x++) if (near[x] <= 0) {
        face[x] = 0;                                                    /* the sea is ground as well */
        if (between && face[x - w] == kOpenSea && face[x + w] == kOpenSea) near[x] = (near[x - w] + near[x + w]) * 0.5f, face[x] = kOpenSea, out[x] = M3dMix4(out[x - w], out[x + w], 128);
        else if (between == 2 && near[x - w] <= 0 && near[x + w] <= 0) face[x] = kPlainSky, out[x] = M3dMix4(out[x - w], out[x + w], 128);
    }
    /* So is a thing of its own that is alike above and below. */
    if (between) for (int x = 0; x < e->w; x++) if (near[x] > 0 && face[x] < kPlainSky && face[x - w] == face[x] && face[x + w] == face[x] && near[x - w] > 0 && near[x + w] > 0 && Alike(out[x - w], out[x + w], alike))
        out[x] = M3dMix4(out[x - w], out[x + w], 128), done[x] = 1;
    for (int x = y & 1; x < e->w; x += 2) {
        if (face[x] == kOpenSea || face[x] == kPlainSky || done[x]) { beside = near[x]; continue; }
        const int bare = near[x] <= 0, what = DotOf(&r, x, bare ? beside : 0, &c);
        beside = bare ? near[x] : 0;
        if (what) out[x] = M3dPack(c, s->fade);
        if (what == 2) face[x] = kOpenSea;
    }
    for (int x = 1 - (y & 1); x < e->w; x += 2) {
        if (face[x] == kOpenSea || face[x] == kPlainSky || done[x]) continue;
        const int bare = near[x] <= 0;
        const float a = x > 0 ? near[x - 1] : 0, b = x + 1 < e->w ? near[x + 1] : 0;
        const int sea = bare && x > 0 && x + 1 < e->w && face[x - 1] == kOpenSea && face[x + 1] == kOpenSea;
        if (sea || (a > 0 && b > 0 && face[x] == face[x - 1] && face[x] == face[x + 1] && Alike(out[x - 1], out[x + 1], alike))) {
            if (bare) near[x] = (a + b) * 0.5f;
            if (sea) face[x] = kOpenSea;
            out[x] = M3dMix4(out[x - 1], out[x + 1], 128);
        } else {
            const int what = DotOf(&r, x, bare ? a : 0, &c);
            if (what) out[x] = M3dPack(c, s->fade);
            if (what == 2) face[x] = kOpenSea;
        }
    }
    for (int x = 0, sky; x < e->w; x++) if (near[x] <= 0 && face[x] != kPlainSky) { for (sky = x; x < e->w && near[x] <= 0 && face[x] != kPlainSky; x++) {} M3dSkyRow(s, y, sky, x); }
}

void M3dGroundBand(const M3dShot *s, int y0, int y1)
{
    if (!s_map.run || s_map.built != s->land->built || s->eye.w > kMostWide) return;
    const int plain = s->night > 0.05f ? 1 : 2;                         /* a star may be one dot */
    for (int y = y0; y < y1; y += 2) GroundRow(s, y, 0);
    for (int y = y0 + 1; y < y1; y += 2) GroundRow(s, y, y + 1 < y1 ? plain : 0);
}
