/*
 * 3D maps, a floor that mirrors (docs/renderer/water.md).
 *
 * The camera looks down at 45 degrees and upright things face it. So what a level floor gives back of them is in the picture already: from a dot of the floor the look goes
 * on under it, down and north; turned upside down that is a way up and north through the room, and where it first meets something, this dot shows it. The way is followed in
 * the finished picture, by its depth: walls, pillars, torches with their light and people need nothing of their own.
 * What lies past the edge of the picture (the top of a wall whose foot one sees) comes from a second, coarse drawing with a rim round it, as bright as the picture is at that edge.
 */
#include "soe_maps3d_light.h"
#include "soe_maps3d_mirror.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { kMost = 8 /* lines a room */, kSide = 40, kOver = 80 /* game pixels round the picture */, kBlock = 16, kStep = 4 /* pixels of height */, kClear = 88, kReach = 108 /* from that height on the image fades, and nothing higher is mirrored: an arch is 96 high */, kHalves = 5, kOld = 4 /* frames */ };
#define kThick 13.0f             /* what is so far behind something is hidden by it, not in it. One step comes 8 nearer to a wall, and a sprite is a stair of dots */
#define kThin 3.0f               /* where it meets something it is no further behind that */
#define kLevel 1.5f              /* so far from the floor's height a dot is still the floor */

static struct { int room, lines, plain; M3dRough line[kMost]; } s = { .room = -1 };

/* The last line counts: a carpet lies on the floor. */
static const M3dRough *LineAt(int x, int row)
{
    for (int i = s.lines - 1; i >= 0; i--) if (x >= s.line[i].x0 && x < s.line[i].x1 && row >= s.line[i].y0 && row < s.line[i].y1) return &s.line[i];
    return NULL;
}

static void Lines(int room)
{
    int next = 0;
    if (s.room == room) return;
    s.room = room, s.lines = s.plain = 0;
    for (const M3dRough *l; s.lines < kMost && (l = M3dRoughOf(room, &next));) if (l->kind == kRoughMirror) s.line[s.lines++] = *l;
}

int M3dMirrorPainted(int room, int rx, int ry)
{
    Lines(room);
    const M3dRough *l = LineAt(rx, ry);
    return l && l->colours;
}

void M3dMirrorFind(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1)
{
    int many[128] = { 0 };
    Lines(w->room);
    /* The commonest dot of BG1 on these floors is the shade that lies on all of them. */
    s.plain = 0;
    for (int i = 0; i < s.lines; i++)
        for (int y = s.line[i].y0; s.line[i].colours && y < s.line[i].y1 && y < w->h; y += 2)
            for (int x = s.line[i].x0 + (y >> 1 & 1); x < s.line[i].x1 && x < w->w; x += 4) many[M3dWorldDot(vram, tiles1, w->bg1[(y >> 4) * w->cells_w + (x >> 4)], x, y) & 0x7F]++;
    for (int i = 1; i < 128; i++) if (many[i] > many[s.plain] || !s.plain) s.plain = many[i] ? i : s.plain;
}

int M3dMirrorPlain(int rx, int ry)
{
    const M3dRough *l = s.plain ? LineAt(rx, ry) : NULL;
    return l && l->colours ? s.plain : 0;
}

/* ---- what lies past the edge ---- */

static struct { uint32_t *px; float *depth; int w, h, age, built; float light[2 * 64 + 64][3]; int across, down; M3dCamera camera; } s_rim;

static float Bright(uint32_t c, int shift) { return (float)(c >> shift & 255); }

/* How much brighter the finished picture is than the coarse one in a block at its edge. */
static void LightOf(const uint32_t *px, int wide, int scale, int bx, int by, float *out)
{
    float is[3] = { 0 }, was[3] = { 0 };
    for (int y = by * kBlock; y < (by + 1) * kBlock; y += 2)
        for (int x = bx * kBlock; x < (bx + 1) * kBlock; x += 2) {
            const uint32_t a = px[(size_t)(y * scale + scale / 2) * (size_t)wide + (size_t)(x * scale + scale / 2)], b = s_rim.px[(size_t)(y + kOver) * (size_t)s_rim.w + (size_t)(x + kSide)];
            for (int k = 0; k < 3; k++) is[k] += Bright(a, k * 8), was[k] += Bright(b, k * 8);
        }
    for (int k = 0; k < 3; k++) out[k] = M3dClamp((is[k] + 40) / (was[k] + 40), 0, 3);
}

static int DrawRim(const M3dModel *m, const M3dCamera *c, int built, int lit, const uint32_t *px, int wide, int high, int scale)
{
    const int w = wide / scale + 2 * kSide, h = high / scale + kOver;
    if (w != s_rim.w || h != s_rim.h) {
        free(s_rim.px), free(s_rim.depth);
        s_rim.px = malloc((size_t)w * (size_t)h * sizeof *s_rim.px), s_rim.depth = malloc((size_t)w * (size_t)h * sizeof *s_rim.depth);
        s_rim.w = s_rim.px && s_rim.depth ? w : 0, s_rim.h = h, s_rim.age = kOld;
        if (!s_rim.w) return 0;
    }
    M3dCamera coarse = *c;
    coarse.scale = c->scale / (float)scale, coarse.half_w = c->half_w / (float)scale + kSide, coarse.half_h = c->half_h / (float)scale + kOver;
    /* While the camera rests the last one will do. */
    if (++s_rim.age >= kOld || s_rim.built != built || coarse.x != s_rim.camera.x || coarse.z != s_rim.camera.z || coarse.level != s_rim.camera.level || coarse.distance != s_rim.camera.distance) {
        if (!M3dLookAt(m, &coarse, w, h)) return 0;
        M3dDraw(lit, 0, s_rim.px, s_rim.depth);
        s_rim.age = 0, s_rim.built = built, s_rim.camera = coarse;
    }
    s_rim.across = wide / scale / kBlock, s_rim.down = high / scale / kBlock;
    if (s_rim.across > 64 || s_rim.down > 32) return 0;
    for (int x = 0; x < s_rim.across; x++) LightOf(px, wide, scale, x, 0, s_rim.light[x]);
    for (int y = 0; y < s_rim.down; y++) LightOf(px, wide, scale, 0, y, s_rim.light[64 + y]), LightOf(px, wide, scale, s_rim.across - 1, y, s_rim.light[96 + y]);
    return 1;
}

/* Its colour there, in game pixels of the picture (one of the two lies outside). */
static uint32_t RimAt(int x, int y)
{
    const uint32_t c = s_rim.px[(size_t)(y + kOver) * (size_t)s_rim.w + (size_t)(x + kSide)];
    if (c >> 24 == kM3dIsDay) return c;
    /* Between the middles of two blocks. */
    const int side = y >= 0 ? x < 0 ? 64 : 96 : 0, n = side ? s_rim.down : s_rim.across;
    const float at = M3dClamp(((float)(side ? y : x) + 0.5f) / kBlock - 0.5f, 0, (float)(n - 1));
    const int i = (int)at, j = i + 1 < n ? i + 1 : i;
    uint32_t out = c & 0xFF000000u;
    for (int k = 0; k < 3; k++) out |= (uint32_t)M3dLeast(Bright(c, k * 8) * (s_rim.light[side + i][k] + (s_rim.light[side + j][k] - s_rim.light[side + i][k]) * (at - (float)i)), 255) << (k * 8);
    return out;
}

/* ---- the drawing ---- */

typedef struct Mirror { const M3dWorld *w; const M3dCamera *c; uint32_t *px; const float *depth; const uint8_t *id; int wide, high, scale; } Mirror;

/* How far away what one sees there is; where nothing is known, further than all. */
static inline float DepthAt(const Mirror *q, int x, int y)
{
    if (x >= 0 && y >= 0 && x < q->wide && y < q->high) return q->depth[(size_t)y * (size_t)q->wide + (size_t)x];
    const int rx = M3dFloor((float)x / (float)q->scale) + kSide, ry = M3dFloor((float)y / (float)q->scale) + kOver;
    return rx < 0 || ry < 0 || rx >= s_rim.w || ry >= s_rim.h ? 1e9f : s_rim.depth[(size_t)ry * (size_t)s_rim.w + (size_t)rx];
}

/* A wall that runs along the look shows but a sliver of itself, and in the floor long smears; the top of a thing is not seen from below: 1 for what faces us, 0 for those. */
static float Faces(const Mirror *q, int x, int y)
{
    const float is = DepthAt(q, x, y), west = fabsf(is - DepthAt(q, x - q->scale, y)), east = fabsf(is - DepthAt(q, x + q->scale, y));
    const float above = DepthAt(q, x, y - q->scale) - is, below = is - DepthAt(q, x, y + q->scale);
    return M3dClamp(2.4f - M3dLeast(west, east), 0, 1) * M3dClamp(1 - M3dLeast(above, below), 0, 1);
}

/* Follows the look from a dot of the floor to what it meets: the dot where that is drawn, and how high it is. */
static int Meets(const Mirror *q, int sx, int sy, float a, float b, float *x, float *y, float *high)
{
    const M3dCamera *c = q->c;
    /* Per pixel down: north and away, a little to the side. */
    const float qx = ((float)sx + 0.5f - c->half_w) / c->scale, qy = ((float)sy + 0.5f - c->half_h) / c->scale, D = c->distance, n = 1 / (1 + qy / D);
    const float p = qx * (D - b) / D, dp = 2 * qx / D * n, dz = -(1 - qy / D) * n;
    /* Step by step, and then back and forth in halves of a step to the very place. */
    float up = kStep, step = kStep, from = 0, deep = 0;
    int past = 0;
    for (int halves = 0; up <= kReach;) {
        const float bt = b + up * (1 + dz), size = c->scale * D / (D - bt), mx = c->half_w + size * (p + up * dp), my = c->half_h + size * (a + up * (dz - 1));
        const float behind = D - bt - DepthAt(q, M3dFloor(mx), M3dFloor(my));
        if (my < (float)(-kOver * q->scale)) return 0;
        const int in = behind >= 0 && behind < kThick;
        /* It went under an arch and is behind the stones now: until it comes out above them it meets nothing. */
        if (past && in) { up += step; continue; }
        past = 0;
        if (in) *high = up, *x = mx, *y = my, deep = behind;
        if (in || halves) {
            if (!halves) from = up;
            if (halves++ == kHalves) {
                if (deep < kThin) return 1;
                halves = 0, past = 1, step = kStep, up = from + kStep;
                continue;
            }
            step /= 2, up += in ? -step : step;
        } else up += step;
    }
    return 0;
}

static void Band(int band, int bands, void *data)
{
    const Mirror *q = data;
    const M3dWorld *w = q->w;
    const M3dCamera *c = q->c;
    const int n = q->scale;
    for (int gy = q->high / n * band / bands; gy < q->high / n * (band + 1) / bands; gy++) for (int gx = 0; gx < q->wide / n; gx++) {
        const int sx = gx * n + n / 2, sy = gy * n + n / 2;
        const size_t o = (size_t)sy * (size_t)q->wide + (size_t)sx;
        if (q->id[o] != kM3dRoom || q->depth[o] >= 1e8f) continue;
        /* Where in the room this dot lies, and whether that is a floor that mirrors. */
        const float far = q->depth[o] / c->distance, b = c->distance - q->depth[o], a = ((float)sy + 0.5f - c->half_h) / c->scale * far;
        const float x = c->x + ((float)sx + 0.5f - c->half_w) / c->scale * far, y = (b - a) / 2 + c->level, row = a + c->z;
        if (x < 0 || row < 0 || x >= (float)w->w || row >= (float)w->h) continue;
        const M3dRough *l = LineAt((int)x, (int)row);
        float mx, my, high;
        if (!l || l->v <= 0 || fabsf(y - w->low[(int)row / kM3dNode * w->nodes_w + (int)x / kM3dNode]) > kLevel || !Meets(q, sx, sy, a, b, &mx, &my, &high)) continue;
        const int much = (int)((float)l->v / 100 * 256 * (1 - M3dSmoothstep((high - kClear) / (kReach - kClear))) * Faces(q, M3dFloor(mx), M3dFloor(my)));
        if (much <= 0) continue;
        for (int j = -(n / 2); j < n - n / 2; j++) for (int i = -(n / 2); i < n - n / 2; i++) {
            const size_t at = o + (size_t)(ptrdiff_t)(j * q->wide + i);
            if (q->id[at] != kM3dRoom || fabsf(q->depth[at] - q->depth[o]) > kLevel) continue;
            const int ix = M3dFloor(mx) + i, iy = M3dFloor(my) - j;
            const uint32_t seen = ix >= 0 && iy >= 0 && ix < q->wide && iy < q->high ? q->px[(size_t)iy * (size_t)q->wide + (size_t)ix]
                : RimAt((int)M3dClamp((float)M3dFloor((float)ix / (float)n), -kSide, (float)(q->wide / n + kSide - 1)), (int)M3dClamp((float)M3dFloor((float)iy / (float)n), -kOver, (float)(q->high / n - 1)));
            uint32_t out = q->px[at] & 0xFF000000u;
            for (int k = 0; k < 24; k += 8) {
                const uint32_t v = (q->px[at] >> k & 255) + ((seen >> k & 255) * (uint32_t)much >> 8);
                out |= (v > 255 ? 255 : v) << k;
            }
            q->px[at] = out;
        }
    }
}

void M3dMirrorDraw(const M3dWorld *w, const M3dModel *m, const M3dCamera *c, int lit, uint32_t *px, const float *depth, const uint8_t *id, int wide, int high, int scale)
{
    const float across = c->half_w / c->scale + kSide, down = c->half_h / c->scale + kSide;
    int near = 0;
    if (s.room != w->room || c->distance <= 0) return;
    for (int i = 0; i < s.lines; i++) near |= s.line[i].v > 0 && (float)s.line[i].x0 < c->x + across && (float)s.line[i].x1 > c->x - across && (float)s.line[i].y0 < c->z + down && (float)s.line[i].y1 > c->z - down;
    if (!near) return;
    Mirror q = { w, c, px, depth, id, wide, high, scale };
    if (!DrawRim(m, c, (int)w->built, lit, px, wide, high, scale)) return;
    M3dParallel(Band, &q);
}
