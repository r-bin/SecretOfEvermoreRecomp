/*
 * 3D maps, the flights: what the land looks like (docs/renderer/flight.md, *Colours*).
 *
 * The game's map says which ground lies where, its rooms what it looks like there: the grass, the rock and the paving of a country are those one
 * walks on in it (soe_maps3d_cuts.c), and a little of the map's own colour lies over them. Today's CGRAM against the one of an ordinary day says how much
 * each hue has changed, so every recoloured flight comes by itself. A dot of the map is as wide as a tree: its outlines are cut anew from soft ones,
 * its colours are the mean of the ground around, without the huts, walls and trees painted on it.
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

enum { kBorder = 255, kTints = 16, kDayColours = 0x5555F /* in the ROM: CGRAM 0..127 of a flight on an ordinary day */ };

/* What the ground of a country is made of. */
typedef struct Skin { uint8_t bare, grass, wood, cliff, rock, sand, paved, own; } Skin;      /* own: how much of the map's colour lies over it, of 100 */
static const Skin kSkin[kCountries] = {
    [kWild] = { kCutGravel, kCutHedgerow, kCutHedgerow, kCutGreyRock, kCutCrag, kCutSand, kCutCobble, 40 },
    [kJungle] = { kCutMoss, kCutMoss, kCutThicket, kCutStrata, kCutCrag, kCutPan, kCutCobble, 40 },
    [kFireland] = { kCutMoss, kCutMoss, kCutThicket, kCutStrata, kCutCrag, kCutPan, kCutCobble, 30 },
    [kPanland] = { kCutMud, kCutMoss, kCutThicket, kCutStrata, kCutCrag, kCutMud, kCutCobble, 25 },
    [kSwamp] = { kCutIsle, kCutIsle, kCutThicket, kCutStrata, kCutCrag, kCutPan, kCutCobble, 40 },
    [kPlateau] = { kCutGrass, kCutGrass, kCutMagenta, kCutBrownRock, kCutCrag, kCutSand, kCutCobble, 25 },
    [kForest] = { kCutMoss, kCutThicket, kCutThicket, kCutBrownRock, kCutCrag, kCutSand, kCutCobble, 25 },
    [kWellwood] = { kCutGrass, kCutWell, kCutWell, kCutBrownRock, kCutCrag, kCutSand, kCutCobble, 30 },
    [kMarshes] = { kCutMoss, kCutMarsh, kCutMarsh, kCutMarshRock, kCutCrag, kCutSand, kCutCobble, 35 },
    [kKeeps] = { kCutGrass, kCutGrass, kCutWell, kCutBrownRock, kCutCrag, kCutSand, kCutCobble, 25 },
    [kAntiqua] = { kCutGravel, kCutHedgerow, kCutHedgerow, kCutGreyRock, kCutCrag, kCutSand, kCutPaving, 35 },
    [kCamp] = { kCutSand, kCutLeafFall, kCutLeafFall, kCutGreyRock, kCutCrag, kCutSand, kCutPaving, 30 },
    [kCoast] = { kCutShore, kCutShore, kCutShore, kCutShoreRock, kCutCrag, kCutShore, kCutPaving, 12 },
    [kDesert] = { kCutSand, kCutHedgerow, kCutHedgerow, kCutGreyRock, kCutCrag, kCutSand, kCutPaving, 35 },
    [kNobilia] = { kCutPink, kCutHedgerow, kCutHedgerow, kCutGreyRock, kCutCrag, kCutSand, kCutPink, 15 },
    [kFalls] = { kCutMoss, kCutMoss, kCutThicket, kCutFallRock, kCutCrag, kCutSand, kCutCobble, 20 },
    [kBazaar] = { kCutPaving, kCutPaving, kCutPaving, kCutPaving, kCutPaving, kCutPaving, kCutPaving, 6 },
};
#define kFine 6.0f                     /* dots of a room to one of the map */

typedef enum { kWashGround, kWashWood, kWashRock, kWashSea, kWashes } Wash;

/* The first four whole and in halves, going round at every size.
 *   what   water, wood, rock, sand: outlines, 128 is the edge
 *   more   cliff, paved, bog, warmth of a fire
 *   form   slope along x, along z (128 is none), how much of the sky it sees, shore
 *   lie    which way the land falls, wide around, along x and z (128 is level): what is painted on a slope goes by this one, so that it stays the same however
 *          near one comes */
static struct {
    M3dFour *what[kSizes], *more[kSizes], *form[kSizes], *lie[kSizes];
    M3dFour *run;                               /* on water: which way it runs or, by the sea, where the land is; 128 none. And the bed without water */
    M3dFour wash[kWashes][kWash * kWash];       /* the mean colours; of the ground also how green it is */
    uint32_t built;
    uint16_t cgram[128];
    uint8_t sea[kPatches * kPatches];           /* nothing but open water here and in the patches around */
    float lift[kLiftCells * kLiftCells];        /* how high the land and what stands on it is, wide around */
    uint8_t country[kWash * kWash];             /* where all of a cell and its neighbours lie in one, else kBorder */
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
    M3dFour *p = malloc((all * 4 + kLandDots) * sizeof *p);
    if (!p) return 0;
    for (int i = 0; i < kSizes; i++) for (int k = 0; k < 4; k++) (k == 0 ? s_map.what : k == 1 ? s_map.more : k == 2 ? s_map.form : s_map.lie)[i] = p, p += (size_t)kLandDots >> 2 * i;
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
        float fx = 0, fz = 0;
        for (int j = -2; j <= 2; j++) for (int m = -2; m <= 2; m++) { const float up = l->up[M3dLandAt(x + m, z + j)]; fx += up * (float)m, fz += up * (float)j; }
        const float fall = 1 / sqrtf(1 + (fx * fx + fz * fz) / 2500);
        s_map.lie[0][i] = M3dFourOf(M3dByte(128 - fx / 50 * fall * 120), M3dByte(128 - fz / 50 * fall * 120), 0, 0);
        s_map.run[i] = M3dFourOf(M3dByte(128 + rx * 120), M3dByte(128 + rz * 120), l->soft[kSoftDry][i], 0);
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

/* Which country a cell of 4x4 dots lies in; at a border every dot is asked for itself. */
static void Countries(void)
{
    for (int z = 0; z < kWash; z++) for (int x = 0; x < kWash; x++) {
        const M3dCountry at = M3dCountryAt((float)x * 4 + 2, (float)z * 4 + 2);
        int same = 1;
        for (int k = 0; k < 9; k++) same &= M3dCountryAt((float)(x + k % 3 - 1) * 4 + 2, (float)(z + k / 3 - 1) * 4 + 2) == at;
        s_map.country[z * kWash + x] = (uint8_t)(same ? (int)at : kBorder);
    }
}

/* How each hue of the map has changed since an ordinary day: the rooms' pictures change with it. */
static void Tints(M3dShot *s)
{
    const uint8_t *day = s->view->rom_size >= kDayColours + 256 ? s->view->rom + kDayColours : NULL;
    for (int row = 0; row < kTints; row++) {
        M3dColour now = { 6, 6, 6 }, then = now;
        for (int i = 0; i < 8; i++) now = M3dAdded(now, M3dCgram(s->view->cgram[row * 8 + i]), 1), then = M3dAdded(then, day ? M3dCgram((uint16_t)(day[(row * 8 + i) * 2] | day[(row * 8 + i) * 2 + 1] << 8)) : M3dCgram(s->view->cgram[row * 8 + i]), 1);
        s->tint[row][0] = M3dClamp(now.b / then.b, 0.1f, 2.6f), s->tint[row][1] = M3dClamp(now.g / then.g, 0.1f, 2.6f), s->tint[row][2] = M3dClamp(now.r / then.r, 0.1f, 2.6f);
    }
}

void M3dGroundLight(M3dShot *s)
{
    Tints(s);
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
        FindSea(l), Lifts(l), Countries();
        for (int i = 1; i < kSizes; i++) Halve(s_map.what[i - 1], s_map.what[i], kLandSize >> i), Halve(s_map.more[i - 1], s_map.more[i], kLandSize >> i), Halve(s_map.form[i - 1], s_map.form[i], kLandSize >> i), Halve(s_map.lie[i - 1], s_map.lie[i], kLandSize >> i);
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

/* ---- one dot ---- */

static inline float Cut(float v, float sharp) { return M3dClamp((v - 128) * sharp + 0.5f, 0, 1); }

static inline const Skin *SkinAt(const M3dLook *k, M3dFour slow, float tuft)
{
    /* Borders wind, and nobody could say where the one ends. */
    const float x = k->x + (M3dByteAt(slow, 1) - 128) * 0.35f + (tuft - 0.5f) * 5, z = k->z + (M3dByteAt(slow, 2) - 128) * 0.35f - (tuft - 0.5f) * 5;
    const int at = s_map.country[((M3dFloor(z) & kLandMask) >> 2) * kWash + ((M3dFloor(x) & kLandMask) >> 2)];
    return &kSkin[at == kBorder ? (int)M3dCountryAt(x, z) : at];
}

/* How a dot of the land is painted. Nothing here may depend on who looks: neither on the mesh, which is coarser far away, nor on how flat a low flight makes the hills. */
typedef struct Lie { float up, wall, east, foot, wide; M3dFour slow; } Lie;        /* wall: 0 lies .. 1 stands; east: how much it looks along x rather than z */

/* The true height of the land, without what is finer than a dot of the picture. */
static float Height(const M3dLand *l, float x, float z, float size)
{
    const int i = size <= 0 ? 0 : size >= 3 ? 3 : (int)size;
    float up[2] = { 0, 0 };
    const float part = i == 3 || size <= 0 ? 0 : size - (float)i;
    for (int k = 0; k < (part > 0 ? 2 : 1); k++) {
        const int n = kLandSize >> (i + k), all = n - 1;
        const float *h = l->corner[i + k], fx = x / (float)(1 << (i + k)), fz = z / (float)(1 << (i + k));
        const int ix = M3dFloor(fx), iz = M3dFloor(fz), a = (iz & all) * n, b = ((iz + 1) & all) * n, x0 = ix & all, x1 = (ix + 1) & all;
        const float tx = fx - (float)ix, tz = fz - (float)iz;
        up[k] = (h[a + x0] + (h[a + x1] - h[a + x0]) * tx) * (1 - tz) + (h[b + x0] + (h[b + x1] - h[b + x0]) * tx) * tz;
    }
    return up[0] + (up[1] - up[0]) * part;
}

static inline float Sum(M3dColour c) { return c.b + c.g + c.r; }

/* A piece of a room lying on the land, or on steep ground hanging down it as the walls of the rooms do, from the south and the east; between the two what is drawn
 * lighter comes first, so the strokes of both stay whole. In some places it begins elsewhere, so nobody sees that it is always the same piece. A part of the map's own
 * colour comes over it. */
static M3dColour Laid(const M3dShot *s, const M3dLook *k, M3dCut cut, const Lie *lie, float wall, M3dColour own, float part)
{
    const M3dSheet *sheet = &kM3dSheet[cut];
    M3dColour c = { 0, 0, 0 };
    if (wall < 1) {
        const float other = floorf(M3dByteAt(lie->slow, 3) * (1.0f / 52));
        c = M3dInk(M3dSheetAt(sheet, k->x * kFine + other * 23, k->z * kFine + other * 37, lie->foot * kFine));
    }
    if (wall > 0) {
        const float v = -lie->up * 1.35f * kFine, wide = lie->wide * kFine;
        M3dColour a = { 0, 0, 0 }, b = a;
        if (lie->east < 1) a = M3dInk(M3dSheetAt(sheet, k->x * kFine, v, wide));
        if (lie->east > 0) b = M3dInk(M3dSheetAt(sheet, k->z * kFine + 29, v + 11, wide));
        const float east = lie->east <= 0 || lie->east >= 1 ? lie->east : M3dClamp((lie->east - 0.5f) * 1.6f + (Sum(b) - Sum(a)) * 0.012f * M3dClamp(1.6f - wide, 0, 1) + 0.5f, 0, 1);
        const M3dColour side = M3dMixed(a, b, east);
        c = wall < 1 ? M3dMixed(c, side, M3dClamp((wall - 0.5f) * 1.4f + (Sum(side) - Sum(c)) * 0.006f + 0.5f, 0, 1)) : side;
    }
    const float *t = s->tint[sheet->row];
    c = M3dTinted(c, t);
    return (M3dColour){ c.b * (1 + part * (M3dLeast(own.b / (sheet->mean[0] * t[0] + 1), 2.5f) - 1)), c.g * (1 + part * (M3dLeast(own.g / (sheet->mean[1] * t[1] + 1), 2.5f) - 1)), c.r * (1 + part * (M3dLeast(own.r / (sheet->mean[2] * t[2] + 1), 2.5f) - 1)) };
}

/* One ground over another: between them the dark line somebody would have drawn. */
static inline M3dColour Over(M3dColour below, M3dColour above, float part, float rim) { return M3dScaled(M3dMixed(below, above, part), 1 - rim * 4 * part * (1 - part)); }

/* The crater as in its room: a black crust in plates, red between them, and one place where it is open; the walls round it take of its light. */
static M3dColour Molten(const M3dShot *s, const M3dLook *k, M3dColour c, float foot)
{
    const float dx = M3dNearby(k->x - s->land->crater_x), dz = M3dNearby(k->z - s->land->crater_z);
    if (fabsf(dx) > 13 || fabsf(dz) > 13) return c;
    const uint16_t *cg = s->view->cgram;
    const float r = sqrtf(dx * dx + dz * dz), t = s->time * 0.22f, beat = 0.86f + 0.14f * sinf(s->time * 1.1f + k->x * 0.7f);
    const M3dFour a = M3dGrainAt(kGrainRock, k->x + t, k->z + 0.4f * t, 13, foot);
    const float torn = (M3dByteAt(a, 0) - 128) * 0.03f, open = M3dClamp((3.1f - sqrtf((dx + 0.6f) * (dx + 0.6f) + dz * dz * 2.2f) + torn) * 1.3f, 0, 1), pool = M3dClamp((9.2f - r) * 1.6f, 0, 1);
/* The room looks at it from the south, so its plates are longer than they are drawn. */
    const M3dColour ink = M3dPainted(s, kCutCrust, dx * 4.2f + 5 + t, dz * 2.7f + 3, foot * 4.2f), hot = M3dScaled(M3dCgram(cg[kFlames]), 1.32f * beat);
    /* What is red in the drawing is light, not paint. */
    const float vein = M3dClamp((ink.r - 62) * 0.010f, 0, 1);
    M3dColour lava = M3dAdded(M3dScaled(ink, 0.8f), (M3dColour){ 0, 26, 118 }, vein * (0.6f + 0.5f * s->night) * beat);
    lava = M3dMixed(lava, hot, open);
    const float wall = M3dClamp((12.5f - r) * 0.17f, 0, 1) * (0.42f + 0.4f * s->night);
    return M3dMixed(M3dAdded(c, M3dCgram(cg[kFlames + 2]), wall * wall), lava, pool);
}

/* Where the river comes down (soe_maps3d_fall.c): how near that is, for the deep blue it has there; and the foam below. */
static float Fallen(const M3dLand *l, float x, float z)
{
    const float dx = M3dNearby(x - l->fall_x), dz = M3dNearby(z - l->fall_z), far = sqrtf(dx * dx + dz * dz * 0.5f);
    return M3dClamp((46 - far) / 30, 0, 1);
}
static M3dColour Foaming(const M3dShot *s, const M3dLook *k, M3dColour c, float foot, float sun)
{
    const float dx = M3dNearby(k->x - s->land->fall_x), dz = M3dNearby(k->z - s->land->fall_z) - 6.2f, across = M3dMost(fabsf(dx) - 3.4f, 0), far = sqrtf(across * across + dz * dz);
    if (far > 6 || dz < -8) return c;
    const float t = s->time * 1.4f, lace = M3dByteAt(M3dGrainAt(kGrainPlaster, k->x * 1.6f, (dz - t) * 1.6f, 16, foot), 0) * (1.0f / 255), much = M3dClamp((1 - far / 6) * 1.7f + (lace - 0.62f) * 1.6f, 0, 1);
    return M3dMixed(c, M3dLit(s, (M3dColour){ 226, 214, 192 }, (const float[3]){ 0, 1, 0 }, 1, sun), much * 0.92f);
}

static M3dColour LandDot(const M3dShot *s, const M3dLook *k)
{
    if (!s->view->depth) return M3dCgram(s->view->cgram[s->land->dot[M3dLandAt(M3dFloor(k->x), M3dFloor(k->z))]]);        /* the game's own dot */
    const uint16_t *cg = s->view->cgram;
    const float foot = M3dMost(k->wide, k->deep * 0.4f), size = M3dLog2(M3dMost(foot, 0.02f)), sharp = 1 / M3dMost(18, 74 * foot);
    const Place at = PlaceOf(k->x, k->z, size);
    const M3dFour what = ReadAt(s_map.what, &at), more = ReadAt(s_map.more, &at), form = ReadAt(s_map.form, &at);
    const float relief = s->eye.relief, sx = (M3dByteAt(form, 0) - 128) / kSlope, sz = (M3dByteAt(form, 1) - 128) / kSlope, open = M3dByteAt(form, 2) * (1.0f / 255);
    const float steep = sqrtf(sx * sx + sz * sz), shore = (M3dByteAt(form, 3) - 128) / kShoreStep;
    const float water = Cut(M3dByteAt(what, 0), sharp), bog = Cut(M3dByteAt(more, 2), sharp), wet = M3dMost(water, bog);
    const float sun = SunAt(s, k->x, k->up / M3dMost(relief, 0.05f) + 0.12f, k->z, 0.5f);
    M3dColour c = { 0, 0, 0 };
    if (wet < 1) {
        const M3dFour ground = WashAt(kWashGround, k->x, k->z), slow = M3dGrainAt(kGrainPlaster, k->x, k->z, 128, 1), tufts = M3dGrainAt(kGrainEarth, k->x, k->z, 16, foot);
        const M3dColour own = ColourOf(ground);
        const float tuft = M3dByteAt(tufts, 3) * (1.0f / 255);
        const Skin *skin = SkinAt(k, slow, tuft);
        const float part = (float)skin->own * 0.01f, close = M3dClamp(1.5f - foot, 0, 1), rag = (tuft - 0.5f) * 90 * close, rim = 0.42f * M3dClamp(1.4f - foot * 1.6f, 0, 1);
        /* What lies on top hides the rest: where one kind of ground covers a place for sure, the others are not asked. */
        const float whole = 128 + 45 + 0.5f / (sharp * 0.6f), sand1 = M3dByteAt(what, 3), wood1 = M3dByteAt(what, 1), rock1 = M3dByteAt(what, 2), paved = Cut(M3dByteAt(more, 1), sharp);
        const M3dFour falls = ReadAt(s_map.lie, &at);
        const float nx = (M3dByteAt(falls, 0) - 128) * (1.0f / 120), nz = (M3dByteAt(falls, 1) - 128) * (1.0f / 120), side = nx * nx + nz * nz, fall = sqrtf(side / M3dMost(1 - side, 0.02f));
        const Lie lie = { Height(s->land, k->x, k->z, size), M3dClamp((fall - 0.55f) * 4, 0, 1), side > 1e-4f ? M3dClamp((nx * nx / side - 0.5f) * 2.2f + 0.5f, 0, 1) : 0, foot, k->wide, slow };
        const float bank = M3dClamp((fall - 0.8f) * 4, 0, 1);              /* meadows and woods lie, unless it is really steep */
        M3dColour g = own;
        if (sand1 < whole && wood1 < whole && rock1 < whole && paved < 1) {
            const float green = M3dByteAt(ground, 3) * (1.0f / 255), grass = M3dClamp((green * 2.6f - 0.62f + tuft * 0.9f) * (1.5f + 5 * close), 0, 1);
            if (grass < 1) g = Laid(s, k, skin->bare, &lie, bank, own, part);
            if (grass > 0) g = Over(g, Laid(s, k, skin->grass, &lie, bank, own, part * 0.4f), grass, skin->bare == skin->grass ? 0 : rim);
        }
        const float sand = Cut(sand1 + rag * 0.5f, sharp * 0.6f), wood = Cut(wood1 + rag, sharp * 0.7f);
        if (sand > 0) {
            const float dune = M3dByteAt(M3dGrainAt(kGrainSand, k->x, k->z, 32, foot), 0) - 128;
            g = Over(g, M3dScaled(Laid(s, k, skin->sand, &lie, bank, own, part), 1 + dune * 0.0022f), sand, 0);
        }
        if (wood > 0) g = Over(g, Laid(s, k, skin->wood, &lie, bank, ColourOf(WashAt(kWashWood, k->x, k->z)), 0.2f), wood, rim);
        if (paved > 0) g = Over(g, Laid(s, k, skin->paved, &lie, 0, M3dCgram(cg[kGreys + 1]), 0.2f), paved, rim);
        /* The river without water: cracked mud, and banks of stone along it. */
        if (k->x > 520 && k->x < 586 && k->z > 624 && k->z < 750) {
            const M3dTaps t = M3dTapsOf(kLandSize, k->x, k->z);
            const float bed = M3dByteAt(M3dRead(s_map.run, &t), 2), rocks = Cut(bed + 88 + rag * 0.5f, sharp * 0.6f), floor = Cut(bed - 34 + rag * 0.4f, sharp * 0.6f);
            if (rocks > 0) g = Over(g, Laid(s, k, kCutGreyRock, &lie, lie.wall, M3dCgram(cg[kBrowns + 3]), 0.35f), rocks, rim);
            if (floor > 0) g = Over(g, Laid(s, k, kCutPan, &lie, 0, M3dCgram(cg[kSands + 3]), 0.45f), floor, rim);
        }
        /* A cliff shows its layers; any other steep ground its rock. */
        const float cliff = M3dClamp(M3dMost(Cut(M3dByteAt(more, 0) + 40, sharp * 0.6f) * M3dClamp(fall * 1.8f - 0.5f, 0, 1), M3dClamp(fall * 1.8f - 1.35f, 0, 1)), 0, 1), rock = Cut(rock1 + rag, sharp * 0.6f);
        if (cliff > rock && cliff > 0) g = Over(g, Laid(s, k, skin->cliff, &lie, lie.wall, M3dCgram(cg[kBrowns + 3]), 0.3f), cliff, rim);
        if (rock > 0) g = Over(g, Laid(s, k, skin->rock, &lie, M3dClamp((fall - 0.28f) * 4, 0, 1), ColourOf(WashAt(kWashRock, k->x, k->z)), 0.5f), rock, rim);
        /* Thorns all along the shores of the swamp. */
        const float swamp = shore > -3 ? M3dSwampy(k->x, k->z) : 0;
        if (swamp > 0) { const float thorns = M3dClamp((shore + 2.3f + rag * 0.03f) * 1.3f, 0, 1) * swamp; if (thorns > 0) g = Over(g, Laid(s, k, kCutThorn, &lie, 0, own, 0.1f), thorns, 0); }
        /* Wet sand where the waves have been. */
        else if (shore > -2.2f && water < 1) g = M3dScaled(g, 1 - 0.34f * M3dClamp((shore + 1.9f) * 0.9f, 0, 1));
        const float one = 1 / sqrtf(1 + steep * steep), n[3] = { -sx * one, one, -sz * one };
        g = M3dWeathered(s, k, g, one, tuft);
        c = Warmed(s, k, M3dLit(s, g, n, open, sun), g, M3dByteAt(more, 3) * (1.0f / 255));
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
        const float swampy = bog > water ? 0 : M3dSwampy(k->x, k->z), fallen = s->land->fall && bog <= water ? Fallen(s->land, k->x, k->z) : 0;
        if (fallen > 0) w.bed = M3dMixed(w.bed, M3dPainted(s, kCutDeep, k->x * 5, k->z * 5, foot * 5), M3dLeast(fallen * 1.6f, 1));
        if (swampy > 0) M3dSwampWet(s, k, swampy, foot, &w);
        M3dColour sea = M3dSeaDot(s, k, &w);
        if (fallen > 0) sea = Foaming(s, k, sea, foot, sun);
        if (swampy > 0) sea = M3dSwampOver(s, k, sea, swampy, foot, M3dMost(shore, 0), sun);
        c = wet < 1 ? M3dMixed(c, sea, wet) : sea;
    }
    return c;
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

typedef struct Row { const M3dShot *s; float v, beyond, *near; const uint32_t *face, *leaf; uint32_t *out; int y; } Row;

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
        *colour = !what ? LandDot(s, &k) : what & kCardFace ? M3dStandDot(s, &k, what, r->leaf[x], (float)x + 0.5f, (float)r->y + 0.5f) : M3dSkinDot(s, &k, &s->land->face[what - 1]);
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

/* The same thing: the same side of a mark, or the same tree, whose leaves are many sides and one drawing. */
static inline int Same(uint32_t a, uint32_t b) { return a == b || (a & b & kCardFace && !((a ^ b) & kWhichStand)); }

/* A row where every second dot is worked out. One between two that lie on the same thing and are alike is their mean; where they are not, it is
 * worked out as well: what is fine stays fine, and calm sand and walls cost half. */
static void GroundRow(const M3dShot *s, int y, int between)
{
    const M3dEye *e = &s->eye;
    const ptrdiff_t w = e->w;
    uint32_t *face = s->face + (size_t)y * (size_t)w, *out = s->out + (size_t)y * (size_t)w;
    float *near = s->near + (size_t)y * (size_t)w, beside = 0;
    const Row r = { .s = s, .v = ((float)y + 0.5f - e->cy) / e->f, .beyond = e->split && e->bend > 0 ? 1.6f * 1.6f / (e->brim * e->brim) : 0, .near = near, .face = face, .leaf = s->leaf + (size_t)y * (size_t)w, .out = out, .y = y };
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
    if (between) for (int x = 0; x < e->w; x++) if (near[x] > 0 && face[x] != kPlainSky && face[x] != kOpenSea && Same(face[x - w], face[x]) && Same(face[x + w], face[x]) && near[x - w] > 0 && near[x + w] > 0 && Alike(out[x - w], out[x + w], alike))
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
        if (sea || (a > 0 && b > 0 && Same(face[x], face[x - 1]) && Same(face[x], face[x + 1]) && Alike(out[x - 1], out[x + 1], alike))) {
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
