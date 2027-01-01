/*
 * 3D maps, faces (docs/renderer/faces.md).
 *
 * The room's sheets and panels only know what the game shows: every dot of the drawing, once, at some height. A house seen from beside has a wall nobody
 * drew, a gate has a thickness, a ship has a hull that goes round. Those are faces: four corners in space and a place of the drawing they are painted from,
 * dot for dot as large as the game draws it. All paint of a room lies in one texture.
 */
#include "soe_maps3d_faces.h"
#include "soe_maps3d_light.h"
#include "soe_maps3d_parts.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { kMaxFaces = 12288, kMaxTall = 4096 /* 0x71, seventeen chambers on one map, needs 3100 */, kMaxBars = 64 /* the bits of M3dFacesBetween */ };
#define kSpan 16.0f              /* no edge is longer: the camera's depth bends a long one */

typedef struct Face { const M3dFaceSaid *said; int x, y, w, h, u, v, end, dx, dy; } Face;      /* the paint's place in the drawing, and in the texture; how many triangles the model has up to its last; a copy (M3dEndlessPlaces): how far it is moved */
/* What throws a shadow through its dots: a corner and its two edges in space (x, y up, z south), with what the ray needs of them,
 * and the box it and its soft edge lie in. */
typedef struct Bar { const Face *f; float a[3], e[3], g[3], n[3], ee, gg, eg, det, lo[3], hi[3]; } Bar;

static struct {
    Face face[kMaxFaces];
    M3dFaceSaid copy[kMaxFaces];      /* those of a ground that repeats, at the places where it does */
    int faces, tall, room, bars;
    Bar bar[kMaxBars];
    unsigned read;               /* w->measured when the dots were read */
    uint16_t *dot;               /* per dot of the texture: its colour, 0 none, and kDay, kFront */
    uint8_t *under;              /* the same dots: the colour of the other layer behind it, where the game draws both, 0 none; kUnder1: that is BG1's */
    int math;                    /* the game's colour maths when it was painted */
    size_t dots;
    uint8_t *takes;              /* two bits per dot of the room: it is no longer BG1's sheet's, BG2's */
    uint8_t *built;              /* the same two bits: a face shows it, at its place or elsewhere */
    size_t bytes, built_bytes;
    uint8_t *blade;              /* two bits per dot of BG1: a row of blades shows it; one whose dots left the sheets, the tips */
    uint8_t *sedge;              /* per cell: blades stand on it, so all of BG1 there takes the light as they do: a tip of two dots has no side that could turn away from it */
    size_t blade_bytes, sedge_cells;
    int blades;
    uint8_t airy[2][128];        /* which numbers of colours are no blade, for rows and for tips */
    uint8_t *hole;               /* per node: kFaceHole */
    size_t nodes;
    int holes;
    uint16_t cgram[128];
    uint8_t brightness[32];
    const uint32_t *painted;     /* the texture that has the colours above */
    uint32_t look[kMaxFaces];    /* of a face with animated tiles (a flame, a screen): the graphics it was read from; 0: nothing moves on it */
} s = { .room = -1 };

/* It belongs to a thing that is hidden: it throws no shadow and gives no light. */
static int Hidden(const M3dWorld *w, const Face *f)
{
    const int is = f->said->how & (kFaceBone | kFaceAdorns);
    if (is) return is != kFaceBone && M3dBareOff(w, is & kFaceBone ? kM3dWidget : kM3dAdorns);
    return M3dBareFace(w, (float)(f->x - f->dx) + (float)f->w / 2, (float)(f->y - f->dy) + (float)f->h / 2);
}

static float Long(const int16_t *a, const int16_t *b)
{
    const float x = (float)(b[0] - a[0]), y = (float)(b[1] - a[1]), z = (float)(b[2] - a[2]);
    return sqrtf(x * x + y * y + z * z);
}

/* The dots of the drawing a face shows as the game does: an outline of four corners. */
static int Shows(const M3dFaceSaid *d, float x, float y)
{
    int in = 0;
    for (int i = 0, j = 3; i < 4; j = i++) {
        const float xi = d->at[i][0], yi = (float)(d->at[i][1] - d->at[i][2]), xj = d->at[j][0], yj = (float)(d->at[j][1] - d->at[j][2]);
        if ((yi > y) != (yj > y) && x < (xj - xi) * (y - yi) / (yj - yi) + xi) in = !in;
    }
    return in;
}

static void Take(const M3dWorld *w, const Face *f, uint8_t *to, int bits)
{
    const int off = bits == 2 && Hidden(w, f);      /* it shows nothing: the ground laid in its place keeps its dots, or no water moved there and a dark square lay in the swamp of 0x65 */
    for (int y = f->y > 0 ? f->y : 0; y < f->y + f->h && y < w->h; y++)
        for (int x = f->x > 0 ? f->x : 0; x < f->x + f->w && x < w->w; x++) {
            const size_t i = (size_t)y * (size_t)w->w + (size_t)x;
            if ((off || f->said->how & (kFaceHole | kFaceAdorns)) && M3dBareFace(w, (float)x, (float)y)) continue;      /* what stood over the hole is hidden: there is ground again. So it is where a thing's own face is (a basin in a pool, 0x0B) */
            if (f->said->paint[2] || Shows(f->said, (float)x + 0.5f, (float)y + 0.5f)) to[i >> 2] |= (uint8_t)(bits << (i & 3) * 2);
        }
}

/* The nodes that lie in it whole. */
static void Hole(const M3dWorld *w, const Face *f)
{
    for (int y = (f->y + kM3dNode - 1) / kM3dNode; (y + 1) * kM3dNode <= f->y + f->h && y < w->nodes_h; y++)
        for (int x = (f->x + kM3dNode - 1) / kM3dNode; (x + 1) * kM3dNode <= f->x + f->w && x < w->nodes_w; x++) s.hole[y * w->nodes_w + x] = !M3dBareCell(w, (y >> 2) * w->cells_w + (x >> 2));      /* with the thing hidden there is ground again */
}

int M3dFacesHole(int node) { return s.holes && s.hole[node]; }

void M3dFacesKeep(const M3dWorld *w, uint8_t *kept)
{
    for (int i = 0; i < s.faces; i++) {
        const Face *f = &s.face[i];
        if ((f->said->how & (kFaceBone | kFaceAdorns)) != kFaceBone || (f->said->how & kFaceUnseen) == kFaceUnseen) continue;
        for (int y = f->y > 0 ? f->y / 16 : 0; y * 16 < f->y + f->h && y < w->cells_h; y++)
            for (int x = f->x > 0 ? f->x / 16 : 0; x * 16 < f->x + f->w && x < w->cells_w; x++) kept[y * w->cells_w + x] |= (uint8_t)(f->said->how & 3);
    }
}

static int Taller(const void *a, const void *b)
{
    const int i = *(const int *)a, j = *(const int *)b, more = s.face[j].h - s.face[i].h;
    return more ? more : i - j;
}

/* The paint of all faces side by side in one texture, the tall ones first, so that little of a shelf stays empty. What lies within the paint of an earlier one
 * shares it. tools/renderer/rooms/shapes.mts does the same sum and refuses a room that has no place. */
static void Pack(void)
{
    static int order[kMaxFaces];
    int n = 0, shelf = 0, across = 0;
    for (int i = 0; i < s.faces; i++) if (!(s.face[i].said->how & (kFaceUnseen | kFaceBlades))) order[n++] = i;
    qsort(order, (size_t)n, sizeof *order, Taller);
    for (int i = 0; i < n; i++) {
        Face *f = &s.face[order[i]];
        const Face *in = NULL;
        for (int k = 0; k < i && !in; k++) {
            const Face *o = &s.face[order[k]];
            const int x = f->x - f->dx - (o->x - o->dx), y = f->y - f->dy - (o->y - o->dy);      /* a copy has the very paint of the first, and kFaceDay is a mark in the paint: shared, one of the two had the other's light */
            if (x >= 0 && y >= 0 && x + f->w <= o->w && y + f->h <= o->h && !((o->said->how ^ f->said->how) & (3 | kFaceOutline | kFaceDay | kFaceMagic)) && !memcmp(o->said->air, f->said->air, sizeof f->said->air)) in = o, f->u = o->u + x, f->v = o->v + y;
        }
        if (in) continue;
        if (across + f->w > kM3dFacesWide) s.tall += shelf, shelf = across = 0;
        f->u = across, f->v = s.tall, across += f->w;
        if (f->h > shelf) shelf = f->h;
    }
    s.tall += shelf;
}

/* Everywhere this face is in the world: once, but for a ground that repeats (M3dEndlessPlaces). */
static int Places(const M3dRough *endless, const M3dWorld *w, const M3dFaceSaid *d, int at[kM3dMostPlaces][2])
{
    int x0 = d->at[0][0], x1 = x0, y0 = d->at[0][1], y1 = y0;
    for (int k = 1; k < 4; k++) {
        const int x = d->at[k][0], y = d->at[k][1];
        x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1, y0 = y < y0 ? y : y0, y1 = y > y1 ? y : y1;
    }
    return M3dEndlessPlaces(endless, w, x0, y0, x1, y1, at);
}

/* The same face so far away; one without paint of its own shows what is drawn where it is. The dots that name its background stay where the map has them, as its paint is read there (Read). */
static const M3dFaceSaid *Copy(const M3dFaceSaid *d, int dx, int dy, M3dFaceSaid *to)
{
    *to = *d;
    for (int k = 0; k < 4; k++) to->at[k][0] = (int16_t)(d->at[k][0] + dx), to->at[k][1] = (int16_t)(d->at[k][1] + dy);
    if (d->paint[2]) to->paint[0] = (int16_t)(d->paint[0] + dx), to->paint[1] = (int16_t)(d->paint[1] + dy);
    return to;
}

void M3dFacesNoWindow(const M3dWorld *w, int room, uint8_t *mark)
{
    const M3dFaceSaid *d;
    for (int next = 0; (d = M3dShapeFace(room, &next)) != NULL;) {
        if (!(d->how & kFaceMagic) || !M3dShapeNow(w, d->when)) continue;
        int x0 = d->paint[0], y0 = d->paint[1], x1 = x0 + d->paint[2], y1 = y0 + d->paint[3];
        if (!d->paint[2]) {
            x0 = y0 = 1 << 20, x1 = y1 = -(1 << 20);
            for (int k = 0; k < 4; k++) {
                const int x = d->at[k][0] + d->paint[0], y = d->at[k][1] - d->at[k][2] + d->paint[1];
                x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1, y0 = y < y0 ? y : y0, y1 = y > y1 ? y : y1;
            }
        }
        /* Every cell with its middle on it. */
        for (int y = y0 > 8 ? (y0 + 7) / 16 : 0; y * 16 + 8 < y1 && y < w->cells_h; y++)
            for (int x = x0 > 8 ? (x0 + 7) / 16 : 0; x * 16 + 8 < x1 && x < w->cells_w; x++) mark[y * w->cells_w + x] = 0;
    }
}

int M3dFacesFind(M3dWorld *w, int room)
{
    s.faces = s.bars = s.holes = s.blades = 0, s.tall = 0, s.room = room, s.read = w->measured - 1, s.painted = NULL;
    const M3dRough *endless = M3dEndlessOf(room);
    const M3dFaceSaid *said;
    int takes = 0, holes = 0;
    for (int next = 0, more = 0, places[kM3dMostPlaces][2]; s.faces < kMaxFaces && (more || (said = M3dShapeFace(room, &next)) != NULL);) {
        if (!more && !(more = M3dShapeNow(w, said->when) ? Places(endless, w, said, places) : 0)) continue;
        more--;
        const M3dFaceSaid *d = places[more][0] | places[more][1] ? Copy(said, places[more][0], places[more][1], &s.copy[s.faces]) : said;
        Face f = { .said = d, .x = d->paint[0], .y = d->paint[1], .w = d->paint[2], .h = d->paint[3], .dx = places[more][0], .dy = places[more][1] };
        if (!f.w) {
            int x1 = -(1 << 20), y1 = -(1 << 20);
            f.x = f.y = 1 << 20;
            for (int k = 0; k < 4; k++) {
                const int x = d->at[k][0], y = d->at[k][1] - d->at[k][2];
                if (x < f.x) f.x = x;
                if (x > x1) x1 = x;
                if (y < f.y) f.y = y;
                if (y > y1) y1 = y;
            }
            f.w = x1 - f.x, f.h = y1 - f.y;
            f.x += d->paint[0], f.y += d->paint[1];
        }
        if (f.w <= 0 || f.h <= 0 || (f.w > kM3dFacesWide && !(d->how & kFaceUnseen))) continue;
        takes |= d->how & (kFaceTakes | kFaceGone), holes |= d->how & kFaceHole, s.blades += (d->how & kFaceBlades) != 0;
        s.face[s.faces++] = f;
    }
    Pack();
    if (s.tall > kMaxTall) s.faces = s.tall = 0;
    const size_t bytes = ((size_t)w->w * (size_t)w->h + 3) / 4;
    if (takes && bytes > s.bytes) free(s.takes), s.takes = malloc(bytes), s.bytes = s.takes ? bytes : 0;
    if (s.bytes) memset(s.takes, 0, s.bytes);
    if (s.faces && bytes > s.built_bytes) free(s.built), s.built = malloc(bytes), s.built_bytes = s.built ? bytes : 0;
    if (s.built_bytes) memset(s.built, 0, s.built_bytes);
    if (s.blades && bytes > s.blade_bytes) free(s.blade), s.blade = malloc(bytes), s.blade_bytes = s.blade ? bytes : 0;
    if (s.blades && s.blade_bytes) memset(s.blade, 0, s.blade_bytes);
    const size_t cells = (size_t)w->cells_w * (size_t)w->cells_h;
    if (s.blades && cells > s.sedge_cells) free(s.sedge), s.sedge = malloc(cells), s.sedge_cells = s.sedge ? cells : 0;
    if (s.blades && s.sedge_cells) memset(s.sedge, 0, s.sedge_cells);
    if (!s.blade_bytes || !s.sedge_cells) s.blades = 0;
    const size_t nodes = (size_t)w->nodes_w * (size_t)w->nodes_h;
    if (holes && nodes > s.nodes) free(s.hole), s.hole = malloc(nodes), s.nodes = s.hole ? nodes : 0;
    if (holes && s.nodes >= nodes) memset(s.hole, 0, s.nodes), s.holes = 1;
    for (int i = 0; i < s.faces; i++) {
        const Face *f = &s.face[i];
        if (f->said->how & (kFaceTakes | kFaceGone) && s.bytes >= bytes) Take(w, f, s.takes, f->said->how & 3);
        if (f->said->how & kFaceBlades && s.blades) {
            Take(w, f, s.blade, f->said->how & kFaceTakes ? 3 : 1);
            for (int y = f->y > 0 ? f->y / 16 : 0; y * 16 < f->y + f->h && y < w->cells_h; y++)
                for (int x = f->x > 0 ? f->x / 16 : 0; x * 16 < f->x + f->w && x < w->cells_w; x++) s.sedge[y * w->cells_w + x] = 1;
        }
        const int gone = (f->said->how & kFaceUnseen) == kFaceGone, own = !(f->said->how & kFaceUnseen) && !(f->said->paint[0] | f->said->paint[1] | f->said->paint[2]);
        if ((gone || own || f->said->how & kFaceTakes) && s.built_bytes >= bytes) Take(w, f, s.built, f->said->how & 3);
        if (f->said->how & kFaceHole && s.holes) Hole(w, f);
        if (!(f->said->how & kFaceBars) || s.bars == kMaxBars || Hidden(w, f)) continue;
        Bar b = { .f = f };
        const int16_t (*p)[3] = f->said->at;
        for (int k = 0; k < 3; k++) { static const int kAxis[3] = { 0, 2, 1 }; const int c = kAxis[k]; b.a[k] = p[0][c], b.e[k] = (float)(p[1][c] - p[0][c]), b.g[k] = (float)(p[3][c] - p[0][c]); }
        for (int k = 0; k < 3; k++) { const int m = (k + 1) % 3, n = (k + 2) % 3; b.n[k] = b.e[m] * b.g[n] - b.e[n] * b.g[m], b.ee += b.e[k] * b.e[k], b.gg += b.g[k] * b.g[k], b.eg += b.e[k] * b.g[k]; }
        b.det = b.ee * b.gg - b.eg * b.eg;
        const float soft = 1 + 1.6f * sqrtf(fmaxf(b.ee / (float)(f->w * f->w), b.gg / (float)(f->h * f->h)));       /* M3dFacesClear looks that far beside a dot */
        for (int k = 0; k < 3; k++) b.lo[k] = b.a[k] + fminf(b.e[k], 0) + fminf(b.g[k], 0) - soft, b.hi[k] = b.a[k] + fmaxf(b.e[k], 0) + fmaxf(b.g[k], 0) + soft;
        if (b.det > 0) s.bar[s.bars++] = b;
    }
    return s.faces;
}

static void Between(const int16_t at[4][3], float a, float b, float out[3])
{
    for (int k = 0; k < 3; k++) {
        const float top = (float)at[0][k] + (float)(at[1][k] - at[0][k]) * a, low = (float)at[3][k] + (float)(at[2][k] - at[3][k]) * a;
        out[k] = top + (low - top) * b;
    }
}

/* What stands on posts: the light finds nothing solid under it, and it hangs over what lies there. */
static void Hollow(M3dWorld *w, const M3dFaceSaid *d)
{
    const float low = d->at[0][2];
    for (int z = d->at[0][1] / kM3dNode; z < d->at[2][1] / kM3dNode && z < w->nodes_h; z++)
        for (int x = d->at[0][0] / kM3dNode; x < d->at[2][0] / kM3dNode && x < w->nodes_w; x++) {
            const int n = z * w->nodes_w + x;
            if (w->top[n] <= low) continue;
            w->crown[n] = fmaxf(w->crown[n], w->top[n]), w->top[n] = low, w->top_down[n] = fminf(w->top_down[n], low);
        }
}

void M3dFacesStand(M3dWorld *w)
{
    /* What is hidden was not known yet when the bars were found: the crowd of 0x08 was gone and its shadows were not. */
    int bars = 0;
    for (int i = 0; i < s.bars; i++) if (!Hidden(w, s.bar[i].f)) s.bar[bars++] = s.bar[i];
    s.bars = bars;
    for (int i = 0; i < s.faces; i++) if (s.face[i].said->how & kFaceHollow) Hollow(w, s.face[i].said);
    for (int i = 0; i < s.faces; i++) {
        const M3dFaceSaid *d = s.face[i].said;
        if (!(d->how & (kFaceSolid | kFaceAir)) || Hidden(w, &s.face[i]) || M3dBareFace(w, (float)(d->at[0][0] + d->at[2][0]) / 2, (float)(d->at[0][1] + d->at[2][1] - d->at[0][2] - d->at[2][2]) / 2)) continue;
        float *to = d->how & kFaceSolid ? w->top : w->crown, p[3];
        const int across = (int)(fmaxf(Long(d->at[0], d->at[1]), Long(d->at[3], d->at[2])) / 2) + 1, down = (int)(fmaxf(Long(d->at[0], d->at[3]), Long(d->at[1], d->at[2])) / 2) + 1;
        for (int k = 0; k <= across * down + across + down; k++) {
            Between(d->at, ((float)(k % (across + 1)) * 0.98f + 0.01f * (float)across) / (float)across, ((float)(k / (across + 1)) * 0.98f + 0.01f * (float)down) / (float)down, p);
            const int x = (int)floorf(p[0]) / kM3dNode, z = (int)floorf(p[1]) / kM3dNode, n = z * w->nodes_w + x;
            if (p[0] < 0 || p[1] < 0 || x >= w->nodes_w || z >= w->nodes_h) continue;
            to[n] = fmaxf(to[n], p[2]);
            if (d->how & kFaceSolid) w->top_down[n] = fmaxf(w->top_down[n], p[2]);
            w->tallest = fmaxf(w->tallest, p[2]);
        }
    }
}

int M3dFacesTall(void) { return s.tall > 0 ? s.tall : 1; }

int M3dFacesTexture(M3dModel *m)
{
    s.painted = NULL;
    return M3dAddPainted(m, 0, 0, s.faces ? kM3dFacesWide : 1, M3dFacesTall());
}

int M3dFaceTakes(const M3dWorld *w, int x, int y, int layer) { return !w->flat && M3dFaceCovers(w, x, y, layer); }

int M3dFaceCovers(const M3dWorld *w, int x, int y, int layer)
{
    if (!s.faces || !s.bytes || x < 0 || y < 0 || x >= w->w || y >= w->h) return 0;
    const size_t i = (size_t)y * (size_t)w->w + (size_t)x;
    /* The room before may have been smaller, and this one takes nothing. */
    return i >> 2 < s.bytes && s.takes[i >> 2] >> ((i & 3) * 2 + (size_t)layer) & 1;
}

int M3dFaceBlade(const M3dWorld *w, int x, int y, int dot)
{
    if (!s.blades || w->flat) return 0;
    const size_t i = (size_t)y * (size_t)w->w + (size_t)x;
    const int is = s.blade[i >> 2] >> (i & 3) * 2 & 3;
    return is && !s.airy[is >> 1][dot & 127];
}

int M3dFaceSedge(const M3dWorld *w, int cell) { return s.blades && !w->flat && s.sedge[cell]; }

int M3dFaceHas(const M3dWorld *w, int x, int y, int layer)
{
    if (!s.faces || w->flat || x < 0 || y < 0 || x >= w->w || y >= w->h) return 0;
    const size_t i = (size_t)y * (size_t)w->w + (size_t)x;
    return i >> 2 < s.built_bytes && s.built[i >> 2] >> ((i & 3) * 2 + (size_t)layer) & 1;
}

int M3dFacesFlame(const M3dWorld *w, float *x, float *row, float *h)
{
    int found = 0, hidden = 0, gone = 0;
    const M3dFaceSaid *moved = NULL;
    for (int i = 0; i < s.faces; i++) {
        const Face *f = &s.face[i];
        const M3dFaceSaid *d = f->said;
        gone = gone || (!(d->how & kFaceUnseen) && *x >= (float)(f->x - f->dx) && *x < (float)(f->x - f->dx + f->w) && *row >= (float)(f->y - f->dy) && *row < (float)(f->y - f->dy + f->h) && Hidden(w, f));
        const float up = (float)d->at[0][1] - *row;
        if (d->how & kFaceUnseen || !(d->how & 1) || d->paint[2] || d->at[0][2] <= d->at[3][2] || d->at[0][1] != d->at[3][1] || d->at[1][1] != d->at[2][1] || d->at[0][1] != d->at[1][1]) continue;
        if (d->paint[0] | d->paint[1]) { if (!moved && Shows(d, *x - d->paint[0], *row - d->paint[1])) moved = d, hidden = hidden || Hidden(w, &s.face[i]); continue; }
        if (up <= *h || !Shows(d, *x, *row)) continue;
        *h = up, found = 1, hidden = Hidden(w, &s.face[i]);
    }
    if (hidden || (gone && !found && !moved)) return -1;
    /* At its own place nothing shows it any more. */
    if (found || !moved || !M3dFaceTakes(w, (int)*x, (int)*row, 0)) return found;
    *x -= moved->paint[0], *row -= moved->paint[1], *h = (float)moved->at[0][1] - *row;
    return 1;
}

/* How far ahead the room has shifted this row of a layer by itself: the front rows of a crowd pass by faster than the ring. */
static int Ahead(const M3dWorld *w, int layer, int y)
{
    int b = w->bands - 1;
    while (b >= 0 && y < w->band[b].y) b--;
    return b < 0 ? 0 : w->band[b].shift[layer];
}

/* The graphics of the animated tiles under a face, and what is shifted of it, as one number. */
static uint32_t Look(const M3dWorld *w, const Face *f, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2)
{
    uint32_t is = 0;
    const int x0 = f->x - f->dx, y0 = f->y - f->dy;
    if (f->said->how & kFaceUnseen) return 0;
    for (int cy = y0 >> 4; cy <= (y0 + f->h - 1) >> 4; cy++)
        for (int cx = x0 >> 4; cx <= (x0 + f->w - 1) >> 4; cx++) {
            const int cell = cy * w->cells_w + cx;
            if (cx < 0 || cy < 0 || cx >= w->cells_w || cy >= w->cells_h || !w->moving[cell]) continue;
            if (f->said->how & 1) is = is * 31 + M3dGraphicHash(vram, tiles1, w->bg1[cell]);
            if (f->said->how & 2) is = is * 31 + M3dGraphicHash(vram, tiles2, w->bg2[cell]);
            is |= 1;
        }
    for (int y = f->y; w->bands && y < f->y + f->h; y++)
        for (int layer = 0; layer < 2; layer++) if (f->said->how & (1 << layer) && Ahead(w, layer, y)) is = (is * 31 + (uint32_t)Ahead(w, layer, y)) | 1;
    return is;
}

enum { kDay = 128, kFront = 256, kSmall = 512, kLeaves = 1024 };      /* in `s.dot`: beside the number of the colour. kFront: the game draws it over people */
enum { kUnder1 = 128 };
/* Which colours are air: their numbers, not the colours, for in a fade all are alike. */
static void Airy(const M3dWorld *w, const M3dFaceSaid *d, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, uint8_t air[128])
{
    memset(air, 0, 128), air[0] = 1;
    for (int k = 0; k < kM3dFaceAir && d->how & kFaceOutline; k++) {
        const int x = d->air[2 * k], y = d->air[2 * k + 1], cell = (y >> 4) * w->cells_w + (x >> 4);
        if (x >= 0 && y >= 0 && x < w->w && y < w->h) air[M3dWorldDot(vram, d->how & 2 ? tiles2 : tiles1, (d->how & 2 ? w->bg2 : w->bg1)[cell], x & 15, y & 15) & 127] = 1;
    }
}

static void Read(const M3dWorld *w, const Face *f, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2)
{
    /* Of both layers, cut out: a fire on BG2 with iron on BG1 before it. What stands behind the flames shines through them dark, and only through them. */
    const int how = (int)f->said->how, through = how & kFaceOutline && (how & 3) == 3;
    uint8_t air[128];
    if (how & kFaceBlades) return;
    Airy(w, f->said, vram, tiles1, tiles2, air);
    for (int y = 0; y < f->h && !(how & kFaceUnseen); y++) {
        const int py = f->y - f->dy + y, line = (py >> 4) * w->cells_w, one = Ahead(w, 0, py), two = Ahead(w, 1, py);
        for (int x = 0; x < f->w; x++) {
            const int px = f->x - f->dx + x, x1 = one ? ((px + one) % w->w + w->w) % w->w : px, x2 = two ? ((px + two) % w->w + w->w) % w->w : px;       /* its map goes round */
            int dot = 0, front = 0, small = 0, leaves = 0, first = 0, under = 0;
            if (px >= 0 && py >= 0 && px < w->w && py < w->h) {
                if (how & 1) dot = M3dWorldDot(vram, tiles1, w->bg1[line + (x1 >> 4)], x1 & 15, py & 15), front = w->bg1[line + (x1 >> 4)] & 0x2000, leaves = w->hung[line + (x1 >> 4)] & 1;
                /* Round a post in the water its tile has the water's colour: the game does not show that, and here one looks past the post. */
                if (dot && dot == w->backing[line + (x1 >> 4)] && w->bg1[line + (x1 >> 4)]) dot = 0;
                small = dot && s.blades && s.sedge[line + (x1 >> 4)], first = dot != 0;
                if ((!dot || through) && how & 2) {
                    const int below = M3dWorldDot(vram, tiles2, w->bg2[line + (x2 >> 4)], x2 & 15, py & 15);
                    if (through && below & 127 && air[below & 127]) dot = 0;
                    else if (!dot) dot = below, front = w->bg2[line + (x2 >> 4)] & 0x2000, leaves = w->hung[line + (x2 >> 4)] & 2;
                }
                if (air[dot & 127]) dot = 0;
                /* What lies behind it in the other layer: the game may let it shine through (the stones over the ravine of 0x05). */
                if (dot && !through) {
                    const uint16_t t1 = w->bg1[line + (x1 >> 4)], t2 = w->bg2[line + (x2 >> 4)];
                    const int mine = first, over = t1 & 0x2000 || !(t2 & 0x2000);
                    if (mine && over) under = M3dWorldDot(vram, tiles2, t2, x2 & 15, py & 15) & 127;
                    else if (!mine && !(how & 1) && !over) { under = M3dWorldDot(vram, tiles1, t1, x1 & 15, py & 15) & 127; under = under && under != w->backing[line + (x1 >> 4)] ? under | kUnder1 : 0; }
                }
            }
            s.under[(size_t)(f->v + y) * kM3dFacesWide + (size_t)(f->u + x)] = (uint8_t)under;
            s.dot[(size_t)(f->v + y) * kM3dFacesWide + (size_t)(f->u + x)] = (uint16_t)(dot & 127 ? (dot & 127) | (how & kFaceDay ? kDay : small ? kSmall : leaves ? kLeaves : front ? kFront : 0) : 0);
        }
    }
}

static unsigned s_time;          /* frames, for the shimmer */

/* Magical faces: their own colour strong, what lies behind them faint, both added as the game does; slow waves of brightness and a thin bright line now and then. */
static void Shine(M3dTexture *t, const M3dColours *c)
{
    const uint8_t *b = c->brightness;
    const float time = (float)(s_time % 36000);
    for (int i = 0; i < s.faces; i++) {
        const Face *f = &s.face[i];
        if (!(f->said->how & kFaceMagic)) continue;
        for (int y = 0; y < f->h; y++)
            for (int x = 0; x < f->w; x++) {
                const size_t o = (size_t)(f->v + y) * kM3dFacesWide + (size_t)(f->u + x);
                if (!s.dot[o]) continue;
                const float px = (float)(f->x - f->dx + x), py = (float)(f->y - f->dy + y), line = sinf((px + 0.6f * py) * 0.028f - time * 0.035f);
                const float much = 1.35f + 0.18f * sinf(time * 0.045f + px * 0.05f - py * 0.03f), spark = powf(fmaxf(line, 0), 40) * 70;
                const uint16_t own = c->cgram[s.dot[o] & 127], below = s.under[o] ? c->cgram[s.under[o] & 127] : 0;
                uint32_t out = 0;
                for (int k = 0; k < 3; k++) {
                    const float v = much * (float)b[own >> (5 * k) & 31] + 0.8f * (float)b[below >> (5 * k) & 31] + spark * (float)b[31] / 255;
                    out |= (uint32_t)fminf(v, 255) << (16 - 8 * k);
                }
                t->argb[o] = M3dAs(out | 0xFF000000u, kM3dIsMagic);
            }
    }
}

int M3dFacesMagic(const M3dWorld *w, int scroll_x, int scroll_y, const uint16_t *cgram)
{
    enum { kFirst = 0xD0000, kApart = 48, kMost = 8 };
    int any = 0, lights = 0;
    float at[kMost][2];
    s_time++;
    for (int i = 0; i < s.faces; i++) {
        const Face *f = &s.face[i];
        if (!(f->said->how & kFaceMagic)) continue;
        any = 1;
        const int16_t (*p)[3] = f->said->at;
        const float x = (float)(p[0][0] + p[2][0]) / 2, z = (float)(p[0][1] + p[2][1]) / 2, y = (float)(p[0][2] + p[2][2]) / 2;
        int near = x < (float)scroll_x - 120 || x > (float)scroll_x + 376 || z < (float)scroll_y - 60 || z > (float)scroll_y + 300 || lights == kMost;
        for (int k = 0; k < lights && !near; k++) near = fabsf(at[k][0] - x) + fabsf(at[k][1] - z) < kApart;
        if (near || w->flat || !s.dot) continue;
        /* The colour it has most of, as bright as the picture is now. */
        float sum[3] = { 0 };
        for (int k = 0; k < f->h; k += 3) for (int q = 0; q < f->w; q += 3) {
            const int dot = s.dot[(size_t)(f->v + k) * kM3dFacesWide + (size_t)(f->u + q)] & 127;
            const uint16_t v = dot ? cgram[dot] : 0;
            for (int j = 0; j < 3; j++) sum[j] += (float)(v >> (5 * j) & 31);
        }
        const float most = fmaxf(sum[0], fmaxf(sum[1], sum[2]));
        if (most < 1) continue;
        at[lights][0] = x, at[lights][1] = z;
        M3dLightSeen(kFirst + i, kLightGlow, x, y + 14, z, 0.34f * sum[0] / most, 0.34f * sum[1] / most, 0.34f * sum[2] / most, 100), lights++;
    }
    return any;
}

void M3dFacesPaint(const M3dWorld *w, M3dTexture *t, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const M3dColours *c)
{
    const size_t n = (size_t)kM3dFacesWide * (size_t)s.tall;
    if (!s.faces || t->h < s.tall) return;
    const int fresh = s.read != w->measured;
    /* All rows of a room have the same colours between their blades, and all tips. */
    for (int i = 0, had = 0; i < s.faces && fresh && s.blades && had < 3; i++) {
        const M3dFaceSaid *d = s.face[i].said;
        const int k = (d->how & kFaceTakes) != 0;
        if (d->how & kFaceBlades && !(had >> k & 1)) Airy(w, d, vram, tiles1, tiles2, s.airy[k]), had |= 1 << k;
    }
    if (fresh) {
        if (n > s.dots) free(s.dot), free(s.under), s.dot = calloc(n, sizeof *s.dot), s.under = calloc(n, 1), s.dots = s.dot && s.under ? n : 0;         /* no face covers all of it */
        if (!s.dots) { s.faces = s.bars = 0; return; }
        for (int i = 0; i < s.faces; i++) Read(w, &s.face[i], vram, tiles1, tiles2), s.look[i] = Look(w, &s.face[i], vram, tiles1, tiles2);
        s.read = w->measured;
    }
    int news = 0;
    for (int i = 0; i < s.faces && !fresh; i++) {
        const uint32_t is = s.look[i] || w->bands ? Look(w, &s.face[i], vram, tiles1, tiles2) : 0;
        if (is != s.look[i]) Read(w, &s.face[i], vram, tiles1, tiles2), s.look[i] = is, news = 1;
    }
    const int math = c->cgadsub << 8 | c->sub, mixes = (c->cgadsub & 1 && c->sub & 2) || (c->cgadsub & 2 && c->sub & 1);
    if (!fresh && !news && s.painted == t->argb && s.math == math && !memcmp(s.brightness, c->brightness, sizeof s.brightness) && !memcmp(s.cgram, c->cgram, sizeof s.cgram)) { Shine(t, c); return; }
    memcpy(s.cgram, c->cgram, sizeof s.cgram), memcpy(s.brightness, c->brightness, sizeof s.brightness), s.painted = t->argb, s.math = math;
    uint32_t colour[kLeaves + kDay] = { 0 };
    for (int i = 1; i < 128; i++) {
        const uint16_t v = c->cgram[i];
        const uint8_t *b = c->brightness;
        colour[i] = M3dAs(0xFF000000u | (uint32_t)b[v & 31] << 16 | (uint32_t)b[v >> 5 & 31] << 8 | b[v >> 10 & 31], kM3dIsThing), colour[kDay + i] = M3dAs(colour[i], kM3dIsDay), colour[kFront + i] = M3dAs(colour[i], kM3dIsFront), colour[kSmall + i] = M3dAs(colour[i], kM3dIsSmall), colour[kLeaves + i] = M3dAs(colour[i], kM3dIsCrown);
    }
    for (size_t i = 0; i < n; i++) t->argb[i] = colour[s.dot[i]];
    for (size_t i = 0; mixes && i < n; i++) if (s.under[i]) {
        const uint16_t own = c->cgram[s.dot[i] & 127], below = c->cgram[s.under[i] & 127];
        const uint16_t v = s.under[i] & kUnder1 ? M3dThrough(c, 2, own, below, 1) : M3dThrough(c, 1, own, below, 2);
        const uint8_t *b = c->brightness;
        /* Only its colour changes: what it is made of (alpha) stays. */
        if (v != own) t->argb[i] = (t->argb[i] & 0xFF000000u) | (uint32_t)b[v & 31] << 16 | (uint32_t)b[v >> 5 & 31] << 8 | b[v >> 10 & 31];
    }
    Shine(t, c);
}

/* Where to cut a side of this length: at every end of the paint, and nothing longer than kSpan. How many pieces; `at` their ends. */
static int Cuts(float length, float paint, float at[], int most)
{
    int n = 0;
    at[0] = 0;
    while (at[n] < length - 0.01f && n + 1 < most) {
        const float turn = paint > 0 ? (floorf(at[n] / paint + 0.001f) + 1) * paint : length;
        at[n + 1] = fminf(fminf(at[n] + kSpan, turn), length), n++;
    }
    return n;
}

static float Chance(int a, int b)
{
    const uint32_t v = ((uint32_t)a * 0x9E3779B1u ^ (uint32_t)b * 0x85EBCA6Bu) * 0xC2B2AE35u;
    return (float)((v ^ v >> 15) & 0xFFFF) / 65535;
}

/* The same, but it changes slowly along the row: one number every `step` pixels, and between them what lies between. */
static float Drift(float x, int row, float step)
{
    const int at = M3dFloor(x / step);
    const float t = x / step - (float)at, a = Chance(at, row), b = Chance(at + 1, row);
    return a + (b - a) * t * t * (3 - 2 * t);
}

/* A row of blades: every few pixels a tip and the gap beside it, and tufts that lean to us or away. A place moves along the line of sight only (as far to the south as up), so
 * seen as the game sees it every dot stays where it is drawn. What the gaps leave out is on the mat or the row behind; a row whose dots left the sheets has no gaps. Dark at the root, and that
 * a little below the mat: one that begins in front of it hangs over the edge of a bank. */
static void Row(M3dModel *m, const M3dFaceSaid *d)
{
    enum { kHalf = 3 };          /* half a blade's width */
    const float x0 = d->at[0][0], x1 = d->at[1][0];
    const int row = d->at[3][1];
    M3dVertex was[2] = { { 0 } };
    for (float x = x0;;) {
        const int k = M3dFloor(x / kHalf), whole = (d->how & kFaceTakes) != 0;
        const float along = (x - x0) / (x1 - x0), gap = whole ? 0 : (k & 1 ? 0.12f * Chance(k, row) : 0.18f + 0.34f * Chance(k, row)) + 0.22f * Drift(x, row + 7, 11), lean = 7 * Drift(x, row, 13) - 2.5f, root = fminf(3 * Drift(x, row + 3, 9) - 1, -0.6f);
        M3dVertex v[2];
        for (int low = 0; low < 2; low++) {
            float at[3];
            Between(d->at, along, low ? 1 : gap, at);
            const float by = low ? root : root + (lean - root) * (1 - gap);
            v[low] = (M3dVertex){ at[0], at[2] + by, at[1] + by, at[0], at[1] - at[2], low ? 0.78f : 1.14f };
        }
        if (x > x0) M3dQuad(m, was[0], v[0], v[1], was[1]);
        if (x >= x1) break;
        was[0] = v[0], was[1] = v[1], x = fminf((float)((k + 1) * kHalf), x1);
    }
}

/* The blades are the drawing at its own place, on the sheet of what stands on its own: as many as there are, they need no paint of theirs. */
void M3dBladesModel(const M3dWorld *w, M3dModel *m, int texture)
{
    if (w->flat || !s.blades) return;
    M3dBeginMesh(m, texture, 0);
    m->mesh[m->meshes - 1].lit = 1;
    /* The southernmost row first: whatever it hides need not be painted. */
    for (int i = s.faces; i-- > 0;) {
        const Face *f = &s.face[i];
        const uint32_t how = f->said->how;
        if (!(how & kFaceBlades) || f->x >= w->x + w->view_w || f->x + f->w <= w->x || f->y >= w->y + w->view_h || f->y + f->h <= w->y) continue;
        m->now = how & kFaceAdorns ? how & kFaceBone ? kM3dWidget : kM3dAdorns : how & kFaceBone ? kM3dBone : kM3dUnsaid, Row(m, f->said);
    }
    m->now = kM3dUnsaid;
}

static void Model(const M3dWorld *w, M3dModel *m, int texture)
{
    enum { kMostCuts = 256 };
    static const float kMargin = 48, kFar = 400, kEdge = 0.04f, kDim = 0.62f;        /* kFar: a far country below a balcony is drawn small, much more of it fits into the picture */
    M3dBeginMesh(m, texture, 0);
    m->mesh[m->meshes - 1].lit = 1;
    const int first = m->vertices;
    for (int i = 0; i < s.faces; s.face[i++].end = (m->vertices - first) / 3) {
        const Face *f = &s.face[i];
        const M3dFaceSaid *d = f->said;
        float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f, a[kMostCuts], b[kMostCuts];
        for (int k = 0; k < 4; k++) {
            const float x = d->at[k][0], y = (float)(d->at[k][1] - d->at[k][2]);
            x0 = fminf(x0, x), x1 = fmaxf(x1, x), y0 = fminf(y0, y), y1 = fmaxf(y1, y);
        }
        const float margin = d->how & kFaceDay ? kFar : kMargin;
        if (d->how & (kFaceUnseen | kFaceBlades) || x1 < (float)w->x - margin || x0 > (float)(w->x + w->view_w) + margin || y1 < (float)w->y - margin || y0 > (float)(w->y + w->view_h) + margin) continue;
        const float wide = fmaxf(Long(d->at[0], d->at[1]), Long(d->at[3], d->at[2])), tall = fmaxf(Long(d->at[0], d->at[3]), Long(d->at[1], d->at[2]));
        const int shown = !d->paint[2], whole = shown || d->how & kFaceStretch, na = Cuts(wide, whole ? 0 : (float)f->w, a, kMostCuts), nb = Cuts(tall, whole ? 0 : (float)f->h, b, kMostCuts);
        m->now = d->how & kFaceAdorns ? d->how & kFaceBone ? kM3dWidget : kM3dAdorns : d->how & kFaceBone ? kM3dBone : kM3dUnsaid;
        for (int q = 0; q < nb; q++)
            for (int p = 0; p < na; p++) {
                M3dVertex v[4];
                for (int k = 0; k < 4; k++) {
                    const float s0 = a[p + (k == 1 || k == 2)], t0 = b[q + (k > 1)];
                    float at[3], u, r;
                    Between(d->at, s0 / wide, t0 / tall, at);
                    if (shown) u = at[0] + (float)(d->paint[0] - f->x), r = at[1] - at[2] + (float)(d->paint[1] - f->y);
                    else if (whole) u = s0 / wide * (float)f->w, r = t0 / tall * (float)f->h;
                    else {
                        /* Every second piece is mirrored, so that the paint goes on without a seam. */
                        const int turn = (int)floorf((a[p] + a[p + 1]) / 2 / (float)f->w), down = (int)floorf((b[q] + b[q + 1]) / 2 / (float)f->h), mirror = !(d->how & kFaceStraight);
                        u = s0 - (float)(turn * f->w), r = t0 - (float)(down * f->h);
                        if (mirror && turn & 1) u = (float)f->w - u;
                        if (mirror && down & 1) r = (float)f->h - r;
                    }
                    /* At its very edge a face would show a line of its neighbour in the sheet. */
                    u = M3dClamp(u, kEdge, (float)f->w - kEdge), r = M3dClamp(r, kEdge, (float)f->h - kEdge);
                    v[k] = (M3dVertex){ at[0], at[2], at[1], u + (float)f->u, r + (float)f->v, (d->how & kFaceBlack) == kFaceBlack ? 0 : d->how & kFaceDim ? kDim : 1 };
                }
                M3dQuad(m, v[0], v[1], v[2], v[3]);
            }
    }
    m->now = kM3dUnsaid;
}

void M3dFacesModel(const M3dWorld *w, M3dModel *m, int texture)
{
    if (!w->flat && s.faces) Model(w, m, texture);
}

const M3dModel *M3dFacesFlat(const M3dWorld *w, const M3dTexture *paint, int *made)
{
    static M3dModel m;
    static struct { int room, measured, x, y, w, h; } was = { .room = -1 };
    static int times;
    if (!w->flat || !s.faces || !paint->argb || paint->h < s.tall) return NULL;
    if (was.room != w->room || was.measured != w->measured || was.x != w->x || was.y != w->y || was.w != w->view_w || was.h != w->view_h) {
        was.room = w->room, was.measured = w->measured, was.x = w->x, was.y = w->y, was.w = w->view_w, was.h = w->view_h;
        m.vertices = m.meshes = m.named = 0, m.failed = 0;
        Model(w, &m, 0), times++;
    }
    *made = times;
    m.texture[0] = *paint;      /* lent: m.textures stays 0, so nobody frees it */
    return m.failed || !m.vertices ? NULL : &m;
}

int M3dFacesHow(int triangle)
{
    static int i;      /* one asks for one after the other */
    if (i >= s.faces || (i && triangle < s.face[i - 1].end)) i = 0;
    while (i < s.faces && triangle >= s.face[i].end) i++;
    return i < s.faces ? s.face[i].said->how : 0;
}

int M3dFacesBar(void) { return s.bars; }

uint64_t M3dFacesBetween(const float lo[3], const float hi[3], const float to[3])
{
    uint64_t which = 0;
    for (int i = 0; i < s.bars; i++) {
        const Bar *b = &s.bar[i];
        float at = 0, half = 0, there = 0;
        int past = 0;       /* it stands beside every way from the box to the light */
        for (int k = 0; k < 3; k++) past |= b->hi[k] < fminf(lo[k], to[k]) || b->lo[k] > fmaxf(hi[k], to[k]);
        if (past) continue;
        for (int k = 0; k < 3; k++) at += b->n[k] * ((lo[k] + hi[k]) / 2 - b->a[k]), half += fabsf(b->n[k]) * (hi[k] - lo[k]) / 2, there += b->n[k] * (to[k] - b->a[k]);
        if (there > 0 ? at - half < 0 : at + half > 0) which |= (uint64_t)1 << i;
    }
    return which;
}

float M3dFacesClear(uint64_t which, float px, float py, float pz, float dx, float dy, float dz, float far)
{
    static const float kBeside[5][2] = { { 0, 0 }, { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }, kNear = 3, kShade = 0.88f;
    float clear = 1;
    for (int i = 0; s.dot && i < s.bars; i++) {
        const Bar *b = &s.bar[i];
        if (!(which >> i & 1)) continue;
        const float towards = b->n[0] * dx + b->n[1] * dy + b->n[2] * dz, qx = b->a[0] - px, qy = b->a[1] - py, qz = b->a[2] - pz;
        if (fabsf(towards) < 1e-4f) continue;
        const float t = (b->n[0] * qx + b->n[1] * qy + b->n[2] * qz) / towards;
        if (t < kNear || t > far) continue;
        const float hx = dx * t - qx, hy = dy * t - qy, hz = dz * t - qz, he = hx * b->e[0] + hy * b->e[1] + hz * b->e[2], hg = hx * b->g[0] + hy * b->g[1] + hz * b->g[2];
        const float u = (he * b->gg - hg * b->eg) / b->det, v = (hg * b->ee - he * b->eg) / b->det;
        if (u < -0.05f || v < -0.05f || u > 1.05f || v > 1.05f) continue;
        /* The further off, the softer. */
        const Face *f = b->f;
        const float soft = fminf(0.4f + t * 0.007f, 1.6f);
        int covered = 0;
        for (int k = 0; k < 5; k++) {
            const int x = M3dFloor(u * (float)f->w + kBeside[k][0] * soft), y = M3dFloor(v * (float)f->h + kBeside[k][1] * soft);
            if (x >= 0 && y >= 0 && x < f->w && y < f->h) covered += s.dot[(size_t)(f->v + y) * kM3dFacesWide + (size_t)(f->u + x)] != 0;
        }
        clear *= 1 - kShade * (float)covered / 5;
    }
    return clear;
}
