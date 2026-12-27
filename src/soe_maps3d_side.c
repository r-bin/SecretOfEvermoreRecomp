/*
 * 3D maps: the sides nobody painted (docs/renderer/sides.md).
 *
 * The game shows a wall, a pillar, a machine from the south only. Seen with depth its western and eastern side comes into the picture, and the
 * sheet (soe_maps3d_world.c) would draw four painted dots out over all of it: streaks. A side gets the paint of a front instead, dot for dot as large
 * as the game draws it: of the front that is nearest to it and has its palette and its colours.
 *
 * The fronts lie in one texture, one below the other, each mirrored so that it can go on for ever.
 */
#include "soe_maps3d_world.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { kFronts = 24, kWide = 20 /* nodes */, kRows = 128, kPeriod = 2 * kWide * kM3dNode, kMargin = 96, kLeastWide = 4, kLeastTall = 5 /* nodes */, kMany = 1024 };
enum { kNamed = 1000 };          /* Front.wall of a place a line of soe_maps3d_rough.inc names */
enum { kDrop = 8 };              /* pixels within one node: from here on it is a side */
enum { kBelow = 128, kAbove = 256 };      /* pixels of depth a profile goes on past the window: ground lies so low, a wall stands so high */
#define kDeep -1e6f              /* nothing is there */
static const float kDim = 0.8f;

/* share: how much of its paint has which colour of the palette; wall: it reaches the top of what it stands in */
typedef struct Front { int area, x, y, n, tall, key, wall; int16_t foot[kWide]; float share[16]; } Front;
typedef struct Set { M3dVertex v[4]; int layer; } Set;      /* layer: 0 a front of the atlas; else the map's own picture, BG2 (1) or BG1 (2) */

static struct {
    Front front[kFronts];
    int fronts;
    unsigned found, read;        /* w->measured when they were looked for, and read */
    uint16_t cgram[128];
    uint8_t brightness;
    uint8_t *dot;                /* per dot of the texture: its colour */
    uint8_t *wall;               /* per node, asked in squares: the hall's wall round about, + 2; 1: none; 0: nobody asked yet */
    uint8_t *mine;               /* per node: the front its side takes, + 1; 0xFF: none; 0: nobody asked yet */
    uint8_t *lit;                /* per node: how bright its picture is; 0: nobody asked yet */
    int outside[128];            /* how many nodes of what lies around the hall have which colour */
    size_t nodes;
    Set *set;                    /* the sides of this model */
    int sets, held, room, blank; /* held: how many there is room for; blank: the texture is new, nothing is painted on it yet */
    const M3dRough *slab[8];     /* floors that float */
    int slabs;
    const uint16_t *vram;
    uint32_t tiles1, tiles2;
} s;

static float HeightOf(const M3dWorld *w, int i) { return w->cover[i] ? w->high[i] : w->low[i]; }

static int IsStone(const M3dWorld *w, int i) { return w->marks[i] & kM3dStone; }

static int KeyOf(const M3dWorld *w, int i)
{
    const int cell = (i / w->nodes_w >> 2) * w->cells_w + (i % w->nodes_w >> 2);
    return (w->cover[i] ? w->bg1[cell] : w->bg2[cell]) >> 10 & 7;
}

/* Part of something that faces us: it climbs a row for every row of the picture. */
static int Faces(const M3dWorld *w, int i)
{
    const int south = i + w->nodes_w, cell = (i / w->nodes_w >> 2) * w->cells_w + (i % w->nodes_w >> 2);
    if (w->walk[i] || south >= w->nodes_w * w->nodes_h || w->moving[cell] || w->tinted[i] || (w->cover[i] ? w->over[i] : w->ground[i]) == kM3dFoliage) return 0;
    return fabsf(HeightOf(w, i) - (w->walk[south] ? w->level[south] : HeightOf(w, south)) - kM3dNode) < 1;
}

static int DotAt(const M3dWorld *w, int x, int y)
{
    const int cell = (y >> 4) * w->cells_w + (x >> 4), dot = M3dWorldDot(s.vram, s.tiles1, w->bg1[cell], x & 15, y & 15);
    return (dot && !M3dWorldShade(w, dot & 127) ? dot : M3dWorldDot(s.vram, s.tiles2, w->bg2[cell], x & 15, y & 15)) & 127;
}

/* How much of the paint between these nodes has which colour of the palette. The largest share. */
static float Shares(const M3dWorld *w, int x0, int y0, int x1, int y1, int key, float share[16])
{
    int n = 0;
    float most = 0;
    memset(share, 0, 16 * sizeof *share);
    for (int y = y0 * kM3dNode; y < y1 * kM3dNode; y++)
        for (int x = x0 * kM3dNode; x < x1 * kM3dNode; x++, n++) {
            const int dot = DotAt(w, x, y);
            if (dot >> 4 == key) share[dot & 15]++;
        }
    for (int k = 0; k < 16; k++) share[k] /= (float)(n ? n : 1), most = fmaxf(most, share[k]);
    return most;
}

/* Of what stands on this foot nothing climbs on above the front: it is the wall itself, no bed or chest before it. */
static int ToTheTop(const M3dWorld *w, int x, int foot, int tall)
{
    enum { kRim = 4 };       /* nodes: a wall's edge has a paint of its own */
    int y = foot - tall, more = 0;
    while (y > 0 && more <= kRim && Faces(w, y * w->nodes_w + x)) y--, more++;
    return more <= kRim;
}

static float Alike(const float a[16], const float b[16])
{
    float sum = 0;
    for (int c = 0; c < 16; c++) sum += fminf(a[c], b[c]);
    return sum;
}

static int Larger(const void *a, const void *b) { return ((const Front *)b)->area - ((const Front *)a)->area; }

/* The fronts of the room, the largest first: columns side by side whose feet lie in one row, or nearly, all of one palette. */
/* plain: with more than this of one colour it is black, and no wall. */
static void Find(const M3dWorld *w, float plain, int least_wide, int least_tall)
{
    const int gw = w->nodes_w, gh = w->nodes_h, most = kRows / kM3dNode;
    uint8_t *tall = calloc((size_t)(gw * gh), 1);        /* per node that is the foot of a front: how many nodes it goes up */
    Front *all = malloc(kMany * sizeof *all);
    int n = 0;
    s.fronts = 0;
    for (int x = 0; tall && all && x < gw; x++)
        for (int y = gh - 2; y > 0; y--) {
            const int foot = y, key = KeyOf(w, y * gw + x);
            int up = 0;
            while (y >= 0 && up < most && Faces(w, y * gw + x) && KeyOf(w, y * gw + x) == key) up++, y--;
            if (up >= least_tall) tall[foot * gw + x] = (uint8_t)up;
            if (up) y++;
        }
    for (int y = 1; tall && all && y < gh; y++)
        for (int x = 0; x < gw; x++) {
            if (!tall[y * gw + x]) continue;
            Front f = { .x = x, .y = y, .tall = most, .key = KeyOf(w, y * gw + x) };
            for (int at = y; x + f.n < gw && f.n < kWide; f.n++) {
                int next = -1;
                for (int d = 0; d < 5 && next < 0; d++) {
                    const int r = at + (d & 1 ? (d + 1) / 2 : -d / 2);
                    if (r > 0 && r < gh && tall[r * gw + x + f.n] && KeyOf(w, r * gw + x + f.n) == f.key) next = r;
                }
                if (next < 0) break;
                const int up = tall[next * gw + x + f.n], low = up < f.tall ? up : f.tall;
                if (f.n >= kLeastWide && (f.n + 1) * low < f.n * f.tall) break;       /* a lower piece beside it would cost more than it brings */
                f.tall = low, at = next, f.foot[f.n] = (int16_t)((next + 1) * kM3dNode);
            }
            f.area = f.n * f.tall;
            for (int k = 0; k < f.n; k++) f.wall += ToTheTop(w, x + k, f.foot[k] / kM3dNode - 1, tall[(f.foot[k] / kM3dNode - 1) * gw + x + k]);
            f.wall = 2 * f.wall > f.n;
            if (f.n < least_wide || n == kMany || Shares(w, x, f.foot[0] / kM3dNode - f.tall, x + f.n, f.foot[0] / kM3dNode, f.key, f.share) > plain) continue;
            all[n++] = f, x += f.n - 1;
        }
    if (n) qsort(all, (size_t)n, sizeof *all, Larger);
    /* Places where a line of soe_maps3d_rough.inc says: that is what the sides are made of. */
    int next = 0;
    for (const M3dRough *l; (l = M3dRoughOf(w->room, &next));) {
        if (l->kind != kRoughSide || s.fronts == kFronts) continue;
        Front *f = &s.front[s.fronts++];
        *f = (Front){ .x = l->x0 / kM3dNode, .y = l->y1 / kM3dNode - 1, .n = (l->x1 - l->x0) / kM3dNode, .tall = (l->y1 - l->y0) / kM3dNode, .key = KeyOf(w, (l->y1 / kM3dNode - 1) * gw + l->x0 / kM3dNode), .wall = kNamed };
        if (f->n > kWide) f->n = kWide;
        if (f->tall > most) f->tall = most;
        for (int k = 0; k < f->n; k++) f->foot[k] = (int16_t)l->y1;
        f->area = f->n * f->tall, Shares(w, f->x, f->y + 1 - f->tall, f->x + f->n, f->y + 1, f->key, f->share);
    }
    /* The largest of every palette, then whatever is large, the walls before all else. Outside a hall only what a line names: a tree, a pipe or a roof of
     * the open country would get the side of some rock. */
    for (int turn = 0, seen = 0; w->halls && turn < 2; turn++)
        for (int i = 0; i < n && s.fronts < kFronts; i++) {
            if (!all[i].area || (!turn && (seen >> all[i].key & 1 || !all[i].wall))) continue;
            s.front[s.fronts++] = all[i], seen |= 1 << all[i].key, all[i].area = 0;
        }
    free(tall);
    free(all);
}

/* A hall's block shows its paint in its walls only, its top is black. Its sides are of what most of the walls round about are of, and of one front
 * wherever that is the same. */
static int WallOf(const M3dWorld *w, int i)
{
    enum { kSame = 8 };          /* nodes: one answer for all of them */
    static const float kNear = 24, kKin = 0.6f;
    const int gw = w->nodes_w, x = i % gw & -kSame, y = i / gw & -kSame, first = y * gw + x;
    if (s.wall[first]) return s.wall[first] - 2;
    float best = 0;
    int is = -1;
    for (int k = 0; k < s.fronts && s.front[k].wall == kNamed; k++) {
        const float dx = (float)(x - s.front[k].x), dy = (float)(y - s.front[k].y), near = 1e6f / (1 + dx * dx + dy * dy);
        if (near > best) best = near, is = k;
    }
    if (is >= 0) { s.wall[first] = (uint8_t)(is + 2); return is; }
    for (int k = 0; k < s.fronts; k++) {
        float value = 0;
        if (!s.front[k].wall) continue;
        for (int j = 0; j < s.fronts; j++) {
            const Front *f = &s.front[j];
            if (!f->wall || f->key != s.front[k].key) continue;
            const float kin = Alike(f->share, s.front[k].share), dx = (float)(x + kSame / 2) - (float)f->x - (float)f->n / 2, dy = (float)(y + kSame / 2) - (float)f->y;
            if (kin >= kKin) value += (float)f->area * kin / (1 + (dx * dx + dy * dy) / (kNear * kNear));
        }
        if (value > best * 1.05f) best = value, is = k;
    }
    s.wall[first] = (uint8_t)(is + 2);
    return is;
}

/* The front that is the side's own: near it, of its palette and of its colours. -1: none is alike. */
static int FrontOf(const M3dWorld *w, int i)
{
    static const float kFar = 170;
    if (s.mine[i]) return s.mine[i] == 0xFF ? -1 : s.mine[i] - 1;
    const int gw = w->nodes_w, x = i % gw, y = i / gw, key = KeyOf(w, i);
    float share[16], best = kFar;
    int is = w->halls && IsStone(w, i) ? WallOf(w, i) : -1;
    if (is >= 0) { s.mine[i] = (uint8_t)(is + 1); return is; }
    Shares(w, x > 1 ? x - 1 : 0, y > 1 ? y - 1 : 0, x + 2 < gw ? x + 2 : gw, y + 2 < w->nodes_h ? y + 2 : w->nodes_h, key, share);
    for (int k = 0; k < s.fronts; k++) {
        const Front *f = &s.front[k];
        const float dx = (float)(x < f->x ? f->x - x : x > f->x + f->n ? x - f->x - f->n : 0), dy = (float)(y < f->y - f->tall ? f->y - f->tall - y : y > f->y ? y - f->y : 0);
        const float far = fminf(sqrtf(dx * dx + dy * dy) * kM3dNode / 4, 60) - fminf((float)f->tall, 12) + (f->key == key ? 0 : 60.0f) + 80 * (1 - (f->key == key ? Alike(share, f->share) : 0));
        if (far < best) best = far, is = k;
    }
    s.mine[i] = (uint8_t)(is < 0 ? 0xFF : is + 1);
    return is;
}

int M3dSideTexture(M3dModel *m)
{
    s.blank = 1;
    return M3dAddPainted(m, 0, 0, kPeriod + kMargin, kFronts * kRows + 1);        /* the last row is black */
}

typedef struct Reading { const M3dWorld *w; int wide; } Reading;
static void ReadRows(int band, int bands, void *data)
{
    const Reading *r = data;
    for (int row = s.fronts * kRows * band / bands; row < s.fronts * kRows * (band + 1) / bands; row++) {
        const Front *f = &s.front[row / kRows];
        const int wide = f->n * kM3dNode, tall = f->tall * kM3dNode, b = (kRows - 1 - row % kRows) % (2 * tall), up = b < tall ? b : 2 * tall - 1 - b;
        for (int x = 0; x < r->wide; x++) {
            const int a = x % (2 * wide), px = a < wide ? a : 2 * wide - 1 - a;
            s.dot[(size_t)row * (size_t)r->wide + (size_t)x] = (uint8_t)DotAt(r->w, f->x * kM3dNode + px, f->foot[px / kM3dNode] - 1 - up);
        }
    }
}

static void Read(const M3dWorld *w, const M3dTexture *t) { M3dParallel(ReadRows, &(Reading){ w, t->w }); }

void M3dSidePaint(const M3dWorld *w, M3dModel *m, int texture, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const M3dColours *c)
{
    M3dTexture *t = &m->texture[texture];
    const size_t n = (size_t)t->w * (size_t)t->h, nodes = (size_t)w->nodes_w * (size_t)w->nodes_h;
    const int fresh = s.read != w->measured || s.room != w->room;
    s.vram = vram, s.tiles1 = tiles1, s.tiles2 = tiles2;
    if (fresh) {
        for (int x = 0; x < t->w; x++) t->argb[(size_t)(kFronts * kRows) * (size_t)t->w + (size_t)x] = 0xFF000000u;
        if (nodes > s.nodes) free(s.mine), free(s.wall), free(s.lit), s.mine = malloc(nodes), s.wall = malloc(nodes), s.lit = malloc(nodes), s.nodes = s.mine && s.wall && s.lit ? nodes : 0;
        if (!s.dot) s.dot = calloc(n, 1);
        s.fronts = 0, s.read = w->measured, s.room = w->room;
        if (!s.dot || !s.nodes) return;
        memset(s.mine, 0, nodes), memset(s.wall, 0, nodes), memset(s.lit, 0, nodes), memset(s.outside, 0, sizeof s.outside);
        for (int i = 0; w->halls && i < (int)nodes; i++) if (w->ground[i] == kM3dVoid || w->marks[i] & kM3dNowhere) s.outside[DotAt(w, i % w->nodes_w * kM3dNode + (i & 2) + 1, i / w->nodes_w * kM3dNode + 1)]++;
        /* A dark or a crowded hall has only poor ones. */
        Find(w, 0.92f, kLeastWide, kLeastTall);
        if (w->halls && !s.fronts) Find(w, 1, 2, 3);
        Read(w, t);
    }
    if (!s.fronts || (!fresh && !s.blank && s.brightness == c->brightness[31] && !memcmp(s.cgram, c->cgram, sizeof s.cgram))) return;
    memcpy(s.cgram, c->cgram, sizeof s.cgram), s.brightness = c->brightness[31], s.blank = 0;
    uint32_t colour[128];
    for (int i = 0; i < 128; i++) {
        const uint16_t v = c->cgram[i];
        const uint8_t *b = c->brightness;
        colour[i] = M3dAs(0xFF000000u | (uint32_t)b[v & 31] << 16 | (uint32_t)b[v >> 5 & 31] << 8 | b[v >> 10 & 31], kM3dIsGround);
    }
    for (size_t i = 0; i < (size_t)(s.fronts * kRows) * (size_t)t->w; i++) t->argb[i] = colour[s.dot[i]];
    /* Around the hall there is not always black: a dark pattern, a dark grey. What nobody sees of a wall has that colour. */
    enum { kDark = 48 };
    float sum[3] = { 0 }, all = 0;
    for (int i = 0; i < 128; i++) for (int k = 0; k < 3; k++) sum[k] += (float)s.outside[i] * (float)(colour[i] >> 8 * k & 255), all += k ? 0 : (float)s.outside[i];
    const uint32_t is = all > 0 && sum[0] + sum[1] + sum[2] < 3 * kDark * all ? M3dAs(0xFF000000u | (uint32_t)(sum[2] / all) << 16 | (uint32_t)(sum[1] / all) << 8 | (uint32_t)(sum[0] / all), kM3dIsGround) : 0xFF000000u;
    for (int x = 0; x < t->w; x++) t->argb[(size_t)(kFronts * kRows) * (size_t)t->w + (size_t)x] = is;
}

void M3dSideBegin(void) { s.sets = 0; }

/* Room for so many sides more. */
static int Hold(int more)
{
    if (s.sets + more <= s.held) return 1;
    const int held = (s.sets + more) * 2;
    Set *grown = realloc(s.set, (size_t)held * sizeof *grown);
    if (!grown) return 0;
    s.set = grown, s.held = held;
    return 1;
}

static M3dVertex Between(const M3dVertex *a, const M3dVertex *b, float t)
{
    return (M3dVertex){ a->x + (b->x - a->x) * t, a->y + (b->y - a->y) * t, a->z + (b->z - a->z) * t, 0, 0, kDim };
}

/* A wall seen from here is black: from the black outside, and from the way through a wall, below its upper part and in the hatch. */
static int Unseen(const M3dWorld *w, int i)
{
    enum { kHatch = 8 };         /* nodes */
    const int gw = w->nodes_w, n = gw * w->nodes_h;
    if (w->marks[i] & (kM3dNowhere | kM3dWay) || (i >= gw && w->marks[i - gw] & kM3dWay)) return 1;       /* the edge of the front, too: a face of a dot or two */
    int above = 0, below = 0;
    for (int k = 1; k <= kHatch && w->walk[i]; k++) above |= i - k * gw >= 0 && w->marks[i - k * gw] & kM3dWay, below |= i + k * gw < n && w->marks[i + k * gw] & kM3dWay;
    return above && below;
}

/* The piece of the sheet between two heights, from its higher edge a0 a1 to its lower one b0 b1: cut where the paint is used up and comes back mirrored.
 * Front kBlack: see Unseen. */
enum { kBlack = -1 };
static int Drop(const M3dVertex *a0, const M3dVertex *a1, const M3dVertex *b0, const M3dVertex *b1, float ground, int east, int front)
{
    enum { kPiece = 64 };
    const float drop = fmaxf(fabsf(a0->y - b0->y), fabsf(a1->y - b1->y));
    const int pieces = (int)ceilf(drop / kPiece);
    if (!Hold(pieces)) return 0;
    for (int k = 0; k < pieces; k++) {
        const float t0 = (float)k / (float)pieces, t1 = (float)(k + 1) / (float)pieces;
        Set *q = &s.set[s.sets++];
        q->layer = 0;
        q->v[0] = Between(a0, b0, t0), q->v[1] = Between(a1, b1, t0), q->v[2] = Between(a1, b1, t1), q->v[3] = Between(a0, b0, t1);
        /* Along the outline, whichever way it bends: past the western side southward, and northward past the eastern one. */
        float at[4], from = 1e9f, middle = 0;
        for (int i = 0; i < 4; i++) at[i] = q->v[i].x + (east ? -q->v[i].z : q->v[i].z), from = fminf(from, at[i]), middle += (q->v[i].y - ground) / 4;
        const float turn = floorf(fmaxf(middle, 0) / kRows), start = floorf(from / kPeriod) * kPeriod;
        for (int i = 0; i < 4; i++) {
            const float up = M3dClamp(q->v[i].y - ground - turn * kRows, 0, kRows);
            q->v[i].u = fminf(at[i] - start, kPeriod + kMargin - 0.5f);
            if (front == kBlack) { q->v[i].u = 0.5f, q->v[i].v = kFronts * kRows + 0.5f; continue; }
            q->v[i].v = (float)(front * kRows) + ((int)turn & 1 ? fminf(up + 0.5f, kRows - 0.5f) : fmaxf(kRows - 0.5f - up, 0.5f));
        }
    }
    return 1;
}

/* A square of the sheet whose corners (north-west, north-east, south-east, south-west) lie at very different heights is a side. 1: it is taken. */
int M3dSide(const M3dWorld *w, int gx, int gy, const M3dVertex v[4])
{
    const float west = fmaxf(v[0].y - v[1].y, v[3].y - v[2].y), east = fmaxf(v[1].y - v[0].y, v[2].y - v[3].y);
    const float north = fmaxf(v[0].y - v[3].y, v[1].y - v[2].y) - kM3dNode, south = fmaxf(v[3].y - v[0].y, v[2].y - v[1].y);
    const float most = fmaxf(fmaxf(west, east), fmaxf(north, south));
    if (w->flat || !s.fronts || most < kDrop) return 0;
    const int along = most == west || most == east, gw = w->nodes_w;
    /* What it is made of the higher ground beside it says. */
    int high = gy * gw + gx;
    for (int k = -1; k <= 1; k++) {
        const int x = along ? gx + k : gx, y = along ? gy : gy + k;
        if (x >= 0 && y >= 0 && x < gw && y < w->nodes_h && HeightOf(w, y * gw + x) > HeightOf(w, high) + 1) high = y * gw + x;
    }
    if ((w->cover[high] ? w->over[high] : w->ground[high]) == kM3dFoliage) return 0;
    const int front = w->moving[(high / gw >> 2) * w->cells_w + (high % gw >> 2)] ? -1 : FrontOf(w, high), to_east = v[0].y + v[3].y > v[1].y + v[2].y;
    if (front < 0) return 0;
    const float ground = fminf(w->level[high], fminf(fminf(v[0].y, v[1].y), fminf(v[2].y, v[3].y)));
    if (most == west) return Drop(&v[0], &v[3], &v[1], &v[2], ground, to_east, front);
    if (most == east) return Drop(&v[1], &v[2], &v[0], &v[3], ground, to_east, front);
    if (most == south) return Drop(&v[3], &v[2], &v[0], &v[1], ground, to_east, front);
    return Drop(&v[0], &v[1], &v[3], &v[2], ground, to_east, front);
}

/* ---- the block of a hall: every column of nodes is a profile over the depth ------------------- */

/* What stands or lies under open sky at each pixel of depth: how high, and which node it is. */
typedef struct Profile { float *h; int *of; int from, n; } Profile;

/* What one sees of the block, on whichever layer it is painted. Of a pillar or an arch before it: the ground under it. */
float M3dHallTop(const M3dWorld *w, int i) { return w->cover[i] && IsStone(w, i) ? w->high[i] : w->low[i]; }

/* A height at a corner of node i, `only` where that is set; height NULL: of what one sees of the block. Of the four nodes round the corner those count
 * that hang together with this one, side by side: a wall and the pillar a step before it are two surfaces, and every row says the same about it. Beside straight stairs
 * lies another level, however near a step of theirs comes to it: over the steps a platform would hang together with the floor below. */
static int Steps(const M3dWorld *w, int i) { return (w->collision[(i / w->nodes_w >> 2) * w->cells_w + (i % w->nodes_w >> 2)] & 0x200F) == 0x2000; }
float M3dHallCorner(const M3dWorld *w, const float *height, const uint8_t *only, int i, int cx, int cy)
{
    static const float kCut = 10;
    static const int kBeside[4] = { 1, 0, 3, 2 }, kAlong[4] = { 2, 3, 0, 1 };
    const int gw = w->nodes_w, own = (i / gw == cy) * 2 + (i % gw == cx);
    float h[4], sum = 0;
    int is[4], step[4] = { 0 }, in = 1 << own, n = 0;
    for (int k = 0; k < 4; k++) {
        const int x = cx - 1 + (k & 1), y = cy - 1 + (k >> 1), o = y * gw + x;
        is[k] = x >= 0 && y >= 0 && x < gw && y < w->nodes_h && (!only || only[o]);
        h[k] = !is[k] ? 0 : height ? height[o] : M3dHallTop(w, o);
        step[k] = is[k] && Steps(w, o);
    }
    is[own] = 1, h[own] = height ? height[i] : M3dHallTop(w, i);
    for (int turn = 0; turn < 3; turn++)
        for (int k = 0; k < 4; k++) {
            if (!(in >> k & 1)) continue;
            if (is[kBeside[k]] && fabsf(h[k] - h[kBeside[k]]) <= kCut && step[k] == step[kBeside[k]]) in |= 1 << kBeside[k];
            if (is[kAlong[k]] && fabsf(h[k] - h[kAlong[k]]) <= kCut) in |= 1 << kAlong[k];
        }
    for (int k = 0; k < 4; k++) if (in >> k & 1) sum += h[k], n++;
    return sum / (float)n;
}

static void Raise(Profile *p, float z0, float z1, float h0, float h1, int node)
{
    const float slope = z1 > z0 ? (h1 - h0) / (z1 - z0) : 0;
    for (int z = (int)ceilf(z0 - 0.5f) - p->from; z < p->n; z++) {
        const float at = (float)(z + p->from) + 0.5f, h = h0 + (at - z0) * slope;
        if (at >= z1) return;
        if (z >= 0 && h > p->h[z]) p->h[z] = h, p->of[z] = node;
    }
}

/* A floor that floats has no side: seen from beside or below its edge there is the lower floor. That goes on under it from its southern edge, painted as the first rows south of it
 * are: they lie in its shadow, too. Behind the stairs, where another drawing begins, as beside them. */
static float Under(const M3dWorld *w, const M3dRough *l) { return w->low[l->y1 / kM3dNode * w->nodes_w + l->x0 / kM3dNode]; }
static void Slabs(const M3dWorld *w)
{
    enum { kDeep8 = 8 };         /* rows */
    int next = 0;
    s.slabs = 0;
    for (const M3dRough *l; (l = M3dRoughOf(w->room, &next));) {
        if (l->kind != kRoughSlab || s.slabs == (int)(sizeof s.slab / sizeof *s.slab)) continue;
        s.slab[s.slabs++] = l;
        const float h = Under(w, l);
        for (int x0 = l->x0, x1; x0 < l->x1; x0 = x1) {
            const int first = l->y1 / kM3dNode * w->nodes_w, steps = w->ground[first + x0 / kM3dNode] == kM3dStairs;
            for (x1 = x0 + kM3dNode; x1 < l->x1 && (w->ground[first + x1 / kM3dNode] == kM3dStairs) == steps && (!steps || x1 - x0 < 32);) x1 += kM3dNode;
            const float u0 = (float)(steps ? l->x0 : x0), u1 = u0 + (float)(x1 - x0);
            for (int k = 0; (k + 1) * kDeep8 <= l->y1 - l->y0 && Hold(1); k++) {
                const float south = (float)(l->y1 - k * kDeep8) + h, v = (float)l->y1 + 0.1f, near = k & 1 ? v + kDeep8 : v, far = k & 1 ? v : v + kDeep8;
                Set *q = &s.set[s.sets++];
                q->layer = 1;
                q->v[0] = (M3dVertex){ (float)x0, h, south - kDeep8, u0, far, 1 }, q->v[1] = (M3dVertex){ (float)x1, h, south - kDeep8, u1, far, 1 };
                q->v[2] = (M3dVertex){ (float)x1, h, south, u1, near, 1 }, q->v[3] = (M3dVertex){ (float)x0, h, south, u0, near, 1 };
            }
        }
    }
}

/* The slab a node is part of; NULL: none, or the stairs before it. */
static const M3dRough *SlabAt(const M3dWorld *w, int i)
{
    const int x = i % w->nodes_w * kM3dNode, y = i / w->nodes_w * kM3dNode;
    for (int k = 0; k < s.slabs; k++) if (x >= s.slab[k]->x0 && x < s.slab[k]->x1 && y >= s.slab[k]->y0 && y < s.slab[k]->y1) return w->ground[i] != kM3dStairs && fabsf(w->low[i] - w->level[i]) < 1 ? s.slab[k] : NULL;
    return NULL;
}

/* The column gx along its western or eastern edge. Where the block begins south of a floor, the floor goes on until there (M3dHallGaps). */
enum { kThick = 4, kLeans = 4 /* so far a front may stand north of the edge of its top: a face that meets it begins inside it */ };
static void Read1(const M3dWorld *w, Profile *p, int gx, int cx)
{
    const int first = w->y / kM3dNode > w->north ? w->y / kM3dNode : w->north, end = (w->y + w->view_h) / kM3dNode;
    float was = 0, at = -1;
    int solid = 1;
    for (int z = 0; z < p->n; z++) p->h[z] = kDeep, p->of[z] = -1;
    for (int gy = first; gy < end; gy++) {
        const int i = gy * w->nodes_w + gx;
        const M3dRough *slab = s.slabs ? SlabAt(w, i) : NULL;
        const float h0 = slab ? Under(w, slab) : M3dHallCorner(w, NULL, NULL, i, cx, gy), h1 = slab ? h0 : M3dHallCorner(w, NULL, NULL, i, cx, gy + 1), z0 = (float)(gy * kM3dNode) + h0, z1 = (float)((gy + 1) * kM3dNode) + h1;
        if (gy == first) at = (float)p->from, was = h0;          /* north of the picture the block goes on */
        if (z0 > at) {
            const int floor = gy == first || h0 < was || M3dHallFloor(w, i, first) >= 0;
            Raise(p, at, z0, floor ? was : h0, floor ? was : h0, gy > first && floor ? i - w->nodes_w : i);
        }
        /* What only climbs, with no top behind it, is as thin as its paint: it has no side. */
        const int climbs = fabsf(h1 - h0) > 2 * fabsf(z1 - z0);
        if (!climbs) solid = 1;
        else if (gy > first && z0 > at + kThick) solid = 0;
        if (solid) Raise(p, z0, z1, h0, h1, i);
        was = h1, at = z1;
    }
    /* A foot or a step that only climbs leaves a slit a few pixels deep: what lies before it goes on below it. */
    for (int z = 1; z < p->n; z++) {
        int n = 0;
        while (z + n < p->n && p->of[z + n] < 0) n++;
        if (n && n <= kThick && z + n < p->n && p->of[z - 1] >= 0) for (int k = 0; k < n; k++) p->h[z + k] = fminf(p->h[z - 1], p->h[z + n]), p->of[z + k] = p->of[z - 1];
        z += n;
    }
}

static int FrontFor(const M3dWorld *w, int i)
{
    const int is = FrontOf(w, i);
    return is < 0 ? 0 : is;
}

/* A wall that steps back a little, the side of a pillar: its own paint goes round the corner, mirrored, dot beside dot. Up from the front, whose foot
 * lies at depth `front`, z0 to z1; the solid stands west of the edge x or east of it. 0: that paint is not all there. */
static int Round(const M3dWorld *w, const Profile *up, const Profile *down, float x, int west, int from, int z1, int front)
{
    const int gw = w->nodes_w, z0 = from - kLeans;
    for (int turn = 0; turn < 2; turn++)       /* first only look whether it goes */
        for (int z = z0, n; z < z1; z += n) {
            n = kM3dNode - ((z % kM3dNode) + kM3dNode) % kM3dNode;
            if (z + n > z1) n = z1 - z;
            const int here = (z > from ? z : from) - up->from;
            const float h = up->h[here], g = down->h[here];
            const int gx = (int)(west ? x - 1 - (float)(front - z - n) : x + (float)(front - z - n)) / kM3dNode, tall = (int)ceilf(h - g);
            if (gx < 0 || gx >= gw) return 0;
            int foot = front - (int)g;        /* where this column's paint begins: a dot or two beside the edge it may stand further back */
            while (foot > 0 && front - (int)g - foot < 2 * kM3dNode && ((foot - 1) / kM3dNode >= w->nodes_h || w->walk[(foot - 1) / kM3dNode * gw + gx])) foot--;
            for (int at = 0, m; at < tall; at += m) {
                const int row = foot - at - 1, gy = row / kM3dNode;
                if (row < 0 || gy >= w->nodes_h || w->walk[gy * gw + gx]) return 0;
                const int cover = w->cover[gy * gw + gx] != 0;
                for (m = 1; at + m < tall && row - m >= 0 && (w->cover[(row - m) / kM3dNode * gw + gx] != 0) == cover; m++) {}
                if (!turn) continue;
                const float y0 = g + (float)at, y1 = fminf(y0 + (float)m, h), side = west ? -1.0f : 1.0f;
                for (int layer = 1; layer <= 1 + cover; layer++) {
                    if (!Hold(1)) return 0;
                    Set *q = &s.set[s.sets++];
                    q->layer = layer;
                    const float px = x - side * (layer == 2 ? 0.1f : 0);
                    for (int k = 0; k < 4; k++) {
                        const float at_z = (float)(k == 1 || k == 2 ? z + n : z), at_y = k < 2 ? y1 : y0;
                        q->v[k] = (M3dVertex){ px, at_y, at_z, x + side * ((float)front - at_z), (float)foot - (at_y - g), 0.9f };
                    }
                }
            }
        }
    return 1;
}

/* Where a floor breaks off, a platform or a step, what is below has nothing of the hall's wall: the floor's painted rim, its last dots, goes down to the lower floor.
 * a: the edge's two ends, b: the points below them; `x`, `y`: where the rim lies in the drawing, seen from the edge. */
static int Rim(const M3dWorld *w, int node, const M3dVertex a[2], const M3dVertex b[2], float x, float y)
{
    static const float kLow = 32;
    const float drop = fmaxf(a[0].y - b[0].y, a[1].y - b[1].y), dots = fmaxf(2, drop / 2.9f);      /* smeared to three times its length at most */
    if (!w->walk[node] || fabsf(a[0].y - w->level[node]) > 1 || drop > kLow) return 0;
    for (int layer = 1; layer <= 1 + (w->cover[node] != 0); layer++) {
        if (!Hold(1)) return 0;
        Set *q = &s.set[s.sets++];
        q->layer = layer;
        for (int k = 0; k < 4; k++) {
            const M3dVertex *top = &a[k == 1 || k == 2], *v = k < 2 ? top : &b[k == 2];
            const float in = k < 2 ? dots : 0.1f;
            q->v[k] = (M3dVertex){ v->x + (layer == 2 ? 0.1f * -x : 0), v->y, v->z + (layer == 2 ? 0.1f * -y : 0), top->x + x * in, top->z - top->y + y * in, kDim };
        }
    }
    return 1;
}

/* How bright a node of the picture is, 1 to 255. */
static int Bright(const M3dWorld *w, int at)
{
    if (!s.lit[at]) {
        int sum = 0;
        for (int k = 0; k < 4; k++) { const uint16_t v = s.cgram[DotAt(w, at % w->nodes_w * kM3dNode + (k & 1) * 2 + 1, at / w->nodes_w * kM3dNode + (k >> 1) * 2 + 1)]; sum += (v & 31) + (v >> 5 & 31) + (v >> 10 & 31); }
        s.lit[at] = (uint8_t)(1 + sum * 254 / (4 * 93));
    }
    return s.lit[at];
}

/* How high above its foot the wall is painted at all whose foot lies next to node i: south of it for the block's top, north of it for a floor. 0: not to be said. A cave's rock ends in a
 * dark rim and then in nothing, well below the block's top: a side of clear rock that went on up there stood before the black as a spike (0x64, 0x30). A door is dark too,
 * so what counts is the highest place that is nearly as bright as that rock. */
static float Painted(const M3dWorld *w, int i, float tall, int front)
{
    enum { kLeastTall = 32, kMean = 4 /* nodes: the pattern of the dark has bright dots too */ };
    const int gw = w->nodes_w, n = gw * w->nodes_h;
    const Front *f = &s.front[front];
    int foot = i;
    if (w->walk[i]) { while (foot >= gw && w->walk[foot - gw]) foot -= gw; if (foot < gw) return 0; }
    else { while (foot < n && !w->walk[foot]) foot += gw; if (foot >= n) return 0; }
    float rock = 0;
    for (int k = 0; k < 16; k++) { const uint16_t v = s.cgram[f->key << 4 | k]; rock += f->share[k] * (float)((v & 31) + (v >> 5 & 31) + (v >> 10 & 31)); }
    rock *= 254.0f / 93;
    for (int up = (int)tall / kM3dNode; up >= kLeastTall / kM3dNode; up--) {
        int sum = 0;
        for (int k = 0; k < kMean; k++) { const int at = foot - (up - k) * gw; if (at >= 0 && !w->walk[at]) sum += Bright(w, at); }
        if ((float)sum > rock * 0.72f * kMean) return (float)(up * kM3dNode);
    }
    return 0;
}

/* Upright between two columns, wherever the one is higher than the other. */
static void Cut(const M3dWorld *w, const Profile *l, const Profile *r, float x)
{
    enum { kMeets = 1, kShort = 40 /* pixels of depth */, kTall = 48 };
    int first = 0, last = 0, left = 0;       /* the whole side this piece belongs to */
    float far = 0, near = 0;
    for (int z = 0; z < l->n;) {
        const float d = l->h[z] - r->h[z];
        const Profile *up = d > 0 ? l : r, *down = d > 0 ? r : l;
        if (fabsf(d) < kMeets || up->of[z] < 0 || down->of[z] < 0) { z++; continue; }
        int end = z + 1;
        while (end < l->n && end - z <= kShort && up->of[end] >= 0 && down->of[end] >= 0 && up->h[end] - down->h[end] >= kMeets) end++;
        const int begins = z == 0 || fabsf(l->h[z - 1] - r->h[z - 1]) < kMeets;
        if (!Unseen(w, down->of[z]) && begins && end - z <= kShort && Round(w, up, down, x, d > 0, l->from + z, l->from + end, l->from + end)) { z = end; continue; }
        const int black = Unseen(w, down->of[z]), front = black ? kBlack : FrontFor(w, up->of[z]);
        const float rise = z + 1 < l->n ? up->h[z + 1] - up->h[z] : 0, fall = z + 1 < l->n ? down->h[z + 1] - down->h[z] : 0;
        int n = 1;
        while (z + n < l->n && up->of[z + n] >= 0 && down->of[z + n] >= 0 && up->h[z + n] - down->h[z + n] >= kMeets && Unseen(w, down->of[z + n]) == black && (black || FrontFor(w, up->of[z + n]) == front)
               && fabsf(up->h[z + n] - up->h[z] - (float)n * rise) < 0.1f && fabsf(down->h[z + n] - down->h[z] - (float)n * fall) < 0.1f) n++;
        const float over = n > 1 ? rise : 0, under = n > 1 ? fall : 0, z0 = (float)(l->from + z), z1 = z0 + (float)n, in = z0 - (begins ? kLeans : 0);
        const M3dVertex a[2] = { { x, up->h[z] - over / 2, in, 0, 0, kDim }, { x, up->h[z] + ((float)n - 0.5f) * over, z1, 0, 0, kDim } };
        const M3dVertex b[2] = { { x, down->h[z] - under / 2, in, 0, 0, kDim }, { x, down->h[z] + ((float)n - 0.5f) * under, z1, 0, 0, kDim } };
        if (black || !Rim(w, up->of[z], a, b, d > 0 ? -1 : 1, 0)) {
            const float ground = fminf(w->level[up->of[z]], fminf(b[0].y, b[1].y)), tall = fmaxf(a[0].y, a[1].y) - ground;
            /* From the wall behind to the front before it: as high as each of them is painted. */
            if (!black && tall >= kTall && (z >= last || (d > 0) != left)) {
                for (last = z + 1, left = d > 0; last < l->n && up->of[last] >= 0 && down->of[last] >= 0 && up->h[last] - down->h[last] >= kMeets;) last++;
                first = z, far = Painted(w, down->of[z], tall, front), near = Painted(w, up->of[last - 1], tall, front);
                if (far <= 0) far = near; else if (near <= 0) near = far;
            }
            const float at = far + (near - far) * (float)(z - first) / (float)(last - first), to = far + (near - far) * (float)(z + n - first) / (float)(last - first);
            if (!black && tall >= kTall && far > 0 && fminf(a[0].y - at, a[1].y - to) > ground + kM3dNode && ground + at > b[0].y && ground + to > b[1].y) {
                const M3dVertex c[2] = { { x, ground + at, a[0].z, 0, 0, kDim }, { x, ground + to, a[1].z, 0, 0, kDim } };
                Drop(&a[0], &a[1], &c[0], &c[1], ground, d > 0, kBlack), Drop(&c[0], &c[1], &b[0], &b[1], ground, d > 0, front);
            } else Drop(&a[0], &a[1], &b[0], &b[1], ground, d > 0, front);
        }
        z += n;
    }
}

/* Within a column: a wall whose paint ends before its foot goes on straight down, and so does the block's side that nobody sees. */
static void Ends(const M3dWorld *w, int gx, int gy)
{
    enum { kMeets = 1 };
    const int own = gy * w->nodes_w + gx, next = own + w->nodes_w;
    const float a0 = M3dHallCorner(w, NULL, NULL, own, gx, gy + 1), a1 = M3dHallCorner(w, NULL, NULL, own, gx + 1, gy + 1), b0 = M3dHallCorner(w, NULL, NULL, next, gx, gy + 1), b1 = M3dHallCorner(w, NULL, NULL, next, gx + 1, gy + 1);
    const int first = a0 + a1 > b0 + b1, high = first ? own : next;
    if (first && s.slabs && SlabAt(w, own)) return;
    if (fmaxf(fabsf(a0 - b0), fabsf(a1 - b1)) < kMeets) return;
    const float h0 = first ? a0 : b0, h1 = first ? a1 : b1, l0 = first ? b0 : a0, l1 = first ? b1 : a1, x = (float)(gx * kM3dNode), z = (float)((gy + 1) * kM3dNode);
    const M3dVertex a[2] = { { x, h0, z + h0, 0, 0, kDim }, { x + kM3dNode, h1, z + h1, 0, 0, kDim } }, b[2] = { { x, l0, z + h0, 0, 0, kDim }, { x + kM3dNode, l1, z + h1, 0, 0, kDim } };
    const int black = Unseen(w, first ? next : own);
    if (black || !first || !Rim(w, high, a, b, 0, -1)) Drop(&a[0], &a[1], &b[0], &b[1], fminf(w->level[high], fminf(l0, l1)), first, black ? kBlack : FrontFor(w, high));
}

/* A room with upright walls is a solid body: where two neighbours do not meet, a face closes it. */
void M3dSideJoins(const M3dWorld *w)
{
    if (!w->halls || w->flat || !s.fronts) return;
    Slabs(w);
    const int n = w->view_h + 2 * kBelow + kAbove, x0 = w->x / kM3dNode > w->west ? w->x / kM3dNode : w->west, x1 = (w->x + w->view_w) / kM3dNode < w->east ? (w->x + w->view_w) / kM3dNode : w->east;
    float *h = malloc(2 * (size_t)n * sizeof *h);
    int *of = malloc(2 * (size_t)n * sizeof *of);
    if (h && of)
        for (int gx = x0; gx < x1; gx++) {
            Profile l = { h, of, w->y - kBelow, n }, r = { h + n, of + n, w->y - kBelow, n };
            for (int gy = w->y / kM3dNode > w->north ? w->y / kM3dNode : w->north; gy + 1 < (w->y + w->view_h) / kM3dNode; gy++) Ends(w, gx, gy);
            if (gx + 1 >= x1) break;
            Read1(w, &l, gx, gx + 1), Read1(w, &r, gx + 1, gx + 1);
            Cut(w, &l, &r, (float)((gx + 1) * kM3dNode));
        }
    free(h), free(of);
}

void M3dSideEnd(M3dModel *m, int texture)
{
    static const int kNo = -1;
    for (int layer = 0; layer < 3; layer++) {
        int begun = kNo;
        for (int i = 0; i < s.sets; i++) {
            if (s.set[i].layer != layer) continue;
            if (begun == kNo) M3dBeginMesh(m, begun = layer ? layer - 1 : texture, 0);
            M3dQuad(m, s.set[i].v[0], s.set[i].v[1], s.set[i].v[2], s.set[i].v[3]);
        }
    }
}
