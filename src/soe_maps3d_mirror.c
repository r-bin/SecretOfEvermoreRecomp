/*
 * 3D maps, a floor that mirrors (docs/renderer/water.md).
 *
 * What a level floor gives back is the room seen from under it: everything that stands on it once more, upside down, as if it hung below. So the room is drawn a second time that way
 * (M3dCamera.mirrors), the people too, as sharp as the picture itself, and laid into the floor. It has no light of its own: each part of it is as bright as the picture shows that part.
 */
#include "soe_maps3d_light.h"
#include "soe_maps3d_mirror.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { kMost = 8 /* lines a room */, kSide = 40, kClear = 72, kReach = 86 /* so far from the wall's foot the image of the room fades, and is gone: the whole arch is in it */ };
#define kDay 2.0f                /* so much brighter is the floor, at full strength, where it gives back the sky */
#define kDawn 44.0f              /* over so many pixels from the wall's foot it grows to that: outside the arches lies a painted dusk, and a floor bright at once had a hard edge there */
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

/* ---- the picture under the floor ---- */

enum { kBlock = 8, kAcross = 256, kDown = 128 /* blocks of so many game pixels whose light is one */ };

static M3dUnder s_under;
static struct { float is[3], was[3], light[3]; int known; } s_block[kDown][kAcross];

/* The piece of floor that mirrors and is seen; NULL: none. */
static const M3dRough *Seen(const M3dCamera *c)
{
    const float across = c->half_w / c->scale + kSide, down = c->half_h / c->scale + kSide;
    for (int i = 0; i < s.lines; i++)
        if (s.line[i].v > 0 && (float)s.line[i].x0 < c->x + across && (float)s.line[i].x1 > c->x - across && (float)s.line[i].y0 < c->z + down && (float)s.line[i].y1 > c->z - down) return &s.line[i];
    return NULL;
}

M3dUnder *M3dMirrorLook(const M3dWorld *w, const M3dModel *m, const M3dCamera *c, int wide, int high)
{
    if (s.room != w->room || c->distance <= 0) return NULL;
    const M3dRough *l = Seen(c);
    if (!l) return NULL;
    const size_t n = (size_t)wide * (size_t)high;
    if (n > s_under.size) {
        free(s_under.px), free(s_under.depth);
        s_under.px = malloc(n * sizeof *s_under.px), s_under.depth = malloc(n * sizeof *s_under.depth);
        s_under.size = s_under.px && s_under.depth ? n : 0;
        if (!s_under.size) return NULL;
    }
    s_under.floor = w->low[(l->y0 + l->y1) / 2 / kM3dNode * w->nodes_w + (l->x0 + l->x1) / 2 / kM3dNode];
    /* The rows of the picture that floor is in. */
    float x, top, bottom, depth;
    M3dProject(c, c->x, s_under.floor, (float)l->y0 + s_under.floor, &x, &top, &depth);
    M3dProject(c, c->x, s_under.floor, (float)l->y1 + s_under.floor, &x, &bottom, &depth);
    s_under.from = (int)M3dClamp(top, 0, (float)high), s_under.to = (int)M3dClamp(bottom + 1, 0, (float)high);
    if (s_under.from >= s_under.to) return NULL;
    s_under.camera = *c, s_under.camera.mirrors = 1, s_under.camera.under = s_under.floor;
    return M3dLookAt(m, &s_under.camera, wide, high) ? &s_under : NULL;
}

/* ---- laid into the floor ---- */

typedef struct Lay { const M3dWorld *w; const M3dCamera *c; uint32_t *px; const float *depth; const uint8_t *id; int wide, high, scale; } Lay;

/* Where in the room a dot lies that is so far away: over the ground, and how high. */
static void Place(const M3dCamera *c, int sx, int sy, float depth, float *x, float *y, float *z)
{
    const float far = depth / c->distance, b = c->distance - depth, a = ((float)sy + 0.5f - c->half_h) / c->scale * far;
    *x = c->x + ((float)sx + 0.5f - c->half_w) / c->scale * far, *y = (b - a) / 2 + c->level, *z = (b + a) / 2 + c->level + c->z;
}

/* The second picture is drawn in the paint's own colours. How the light changed them is seen in the first one, wherever it shows the same place. */
static void Light(int band, int bands, void *data)
{
    const Lay *q = data;
    const int n = q->scale, size = kBlock * n, down = (s_under.to - s_under.from + size - 1) / size;
    for (int by = down * band / bands; by < down * (band + 1) / bands; by++) {
        memset(s_block[by], 0, sizeof s_block[by]);
        for (int sy = s_under.from + by * size + n / 2; sy < s_under.from + (by + 1) * size && sy < s_under.to; sy += n) for (int sx = n / 2; sx < q->wide; sx += n) {
            const size_t o = (size_t)sy * (size_t)q->wide + (size_t)sx;
            const uint32_t was = s_under.px[o];
            float x, y, z, mx, my, depth;
            if (!was || s_under.depth[o] >= 1e8f || was >> 24 == kM3dIsDay || was >> 24 == kM3dMirrorsSomebody) continue;
            Place(q->c, sx, sy, s_under.depth[o], &x, &y, &z);
            M3dProject(q->c, x, 2 * s_under.floor - y, z, &mx, &my, &depth);
            const int ix = M3dFloor(mx), iy = M3dFloor(my);
            if (ix < 0 || iy < 0 || ix >= q->wide || iy >= q->high) continue;
            const size_t at = (size_t)iy * (size_t)q->wide + (size_t)ix;
            if (q->id[at] != kM3dRoom || fabsf(q->depth[at] - depth) > 4) continue;
            for (int k = 0; k < 3; k++) s_block[by][sx / size].is[k] += (float)(q->px[at] >> k * 8 & 255), s_block[by][sx / size].was[k] += (float)(was >> k * 8 & 255);
            s_block[by][sx / size].known++;
        }
    }
}

/* What the first picture does not show, the top of a wall whose foot one sees, has the light of what is seen next to it. */
static void Rest(int across, int down)
{
    enum { kEnough = 4 };
    float last[3] = { 1, 1, 1 };
    for (int y = 0; y < down; y++) for (int x = 0; x < across; x++) {
        const int known = s_block[y][x].known >= kEnough;
        for (int k = 0; k < 3; k++) {
            if (known) s_block[y][x].light[k] = M3dClamp((s_block[y][x].is[k] + 8) / (s_block[y][x].was[k] + 8), 0, 4);
            else s_block[y][x].light[k] = y ? s_block[y - 1][x].light[k] : last[k];
            last[k] = s_block[y][x].light[k];
        }
    }
}

/* Between the middles of four blocks. */
static void LightAt(int sx, int sy, int size, int across, int down, float *light)
{
    const float x = M3dClamp(((float)sx + 0.5f) / (float)size - 0.5f, 0, (float)(across - 1)), y = M3dClamp(((float)(sy - s_under.from) + 0.5f) / (float)size - 0.5f, 0, (float)(down - 1));
    const int x0 = (int)x, y0 = (int)y, x1 = x0 + 1 < across ? x0 + 1 : x0, y1 = y0 + 1 < down ? y0 + 1 : y0;
    const float fx = x - (float)x0, fy = y - (float)y0;
    for (int k = 0; k < 3; k++)
        light[k] = (s_block[y0][x0].light[k] * (1 - fx) + s_block[y0][x1].light[k] * fx) * (1 - fy) + (s_block[y1][x0].light[k] * (1 - fx) + s_block[y1][x1].light[k] * fx) * fy;
}

static void Band(int band, int bands, void *data)
{
    const Lay *q = data;
    const M3dWorld *w = q->w;
    const int rows = s_under.to - s_under.from, size = kBlock * q->scale, across = (q->wide + size - 1) / size, down = (rows + size - 1) / size;
    for (int sy = s_under.from + rows * band / bands; sy < s_under.from + rows * (band + 1) / bands; sy++) for (int sx = 0; sx < q->wide; sx++) {
        const size_t o = (size_t)sy * (size_t)q->wide + (size_t)sx;
        const uint32_t seen = s_under.px[o];
        if (q->id[o] != kM3dRoom || q->depth[o] >= 1e8f || (seen && s_under.depth[o] < q->depth[o] - kLevel)) continue;
        float x, y, z, light[3] = { 1, 1, 1 };
        Place(q->c, sx, sy, q->depth[o], &x, &y, &z);
        const float row = z - y;
        if (fabsf(y - s_under.floor) > kLevel || x < 0 || row < 0 || x >= (float)w->w || row >= (float)w->h) continue;
        const M3dRough *l = LineAt((int)x, (int)row);
        if (!l || l->v <= 0) continue;
        const int somebody = seen >> 24 == kM3dMirrorsSomebody;
        /* The image of the room ends in one line, whatever stands before its wall, as the game paints it: a column has the wall's height there. */
        const float much = (float)l->v / 100 * (somebody ? 1 : 1 - M3dSmoothstep((row - (float)l->y0 - kClear) / (kReach - kClear)));
        if (much <= 0) continue;
        if (!somebody && seen >> 24 != kM3dIsDay) LightAt(sx, sy, size, across, down, light);
        const uint32_t was = q->px[o];
        uint32_t out = was & 0xFF000000u;
        /* The look goes out into the open, or through a window at what lies there: it gives the day back, in the floor's own colour. */
        const int open = !seen || seen >> 24 == kM3dIsDay || s_under.depth[o] > q->depth[o] + 2 * (kReach + 16);
        const float day = kDay * much * M3dSmoothstep((row - (float)l->y0) / kDawn);
        for (int k = 0; k < 3; k++) if (open) out |= (uint32_t)M3dLeast((float)(was >> k * 8 & 255) * (1 + day), 255) << k * 8;
        else out |= (uint32_t)M3dLeast((float)(was >> k * 8 & 255) + (float)(seen >> k * 8 & 255) * light[k] * much, 255) << k * 8;
        q->px[o] = out;
    }
}

void M3dMirrorLay(const M3dWorld *w, const M3dCamera *c, uint32_t *px, const float *depth, const uint8_t *id, int wide, int high, int scale)
{
    const int size = kBlock * scale, across = (wide + size - 1) / size, down = (s_under.to - s_under.from + size - 1) / size;
    if (across > kAcross || down > kDown) return;
    Lay q = { w, c, px, depth, id, wide, high, scale };
    M3dParallel(Light, &q);
    Rest(across, down);
    M3dParallel(Band, &q);
}
