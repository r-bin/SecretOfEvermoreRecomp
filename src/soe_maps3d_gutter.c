/*
 * 3D maps, half pipes (docs/renderer/pipes.md): a pipe cut in half along its length, in every room that draws one.
 *
 * Two riveted flanges, and between them a round trough as thin as a sheet of metal: round below as well. It was a painted floor, and where it is laid over a drop a
 * block down to the ground. The graphics say what is a pipe, and which of its tiles are its bed (soe_maps3d_forms.inc), so no room is named here. The beds that touch
 * are its middle line; every piece of it (straight, bend, crossing, end) is put together from the two profiles, that of a pipe going north and that of one going east.
 *
 * Where the game lets one pass below another it is a whole pipe: a second half screwed on top of the first, hollow, from one open end to the next one that faces it. There
 * is no room for both. It goes straight on through the half pipe, which is a cheat: it ends at that one's outside and begins again behind it, and in the trough is nothing of it.
 */
#include "soe_maps3d_props.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_forms.inc"

/* A pipe is three cells wide with its bed in the middle one. In dots from the corner of those three by three cells: where its middle runs, and its southern edge.
 * One that runs east is drawn a little narrower than one that runs north. */
enum { kCell = 16, kWide = 48, kMidX = 24, kMidZ = 20, kSouthEdge = 36, kFlange = 8 };
#define kHalfX 16.0f
#define kHalfZ 12.0f
#define kDeep 14.0f
#define kFull 9.5f               /* so far below the flange stands the water */
#define kThick 2.0f
enum { kNorth = 1, kEast = 2, kSouth = 4, kWest = 8 };       /* where it goes on */
enum { kDrop = 20, kLeast = 2 };             /* so far above the ground it has air below; fewer beds in a row are something else: the great pipe one comes out of */

typedef struct Bed { uint8_t is, arms, open, wet, high, whole, below, basin, falls, lip, out, behind, twice; short clean; float h, wall; int from; } Bed;      /* is: a bed; open: its ends without a rim; high: there is air below it; from: the cell whose ground goes on below, or -1; whole: no bed, a whole pipe's; below: a bed below the top of one's northern mouth, painted like the one behind it; basin, falls: a basin's paint, the water that falls into it; clean: from this row of the room on its paint is no longer the dark of a mouth, or 0; wall: where the wall stands that it comes out of */
enum { kMaxTubes = 24, kMaxCuts = 3, kPast = 96 /* so far they go on past the room's edge: as the ground does */ };
/* Another one that lies along it and touches it, from there to there. One that lies south of it is painted over it. */
typedef struct Twin { float from, to; } Twin;
/* A whole pipe: does it go north; the corner of its three cells; from where to where along it, in dots of the room; the pipes it goes through; its open ends, 1 the northern or western, 2 the other; is there
 * air below it; first: where its triangles begin in the model, or -1; bed: the half pipe's last piece before each open end; by: who lies along its northern and its southern side. */
typedef struct Tube { int north, cuts, mouth, high, x0, y0, x1, y1, first, bed[2]; float x, row, a, b, h, edge, out, cut[kMaxCuts][2]; Twin by[2]; } Tube;
static struct {
    Bed *bed;
    uint8_t *layer, *node;       /* per cell: the sheet that has its paint, 1 or 2; per node: a M3dGutterNode */
    float *deep;                 /* per node: how far below the flange, or -1 */
    int cells, nodes, any, tubes, metal, water;      /* metal, water: the palettes they are painted with, or -1 */
    struct { float x, y, z; int known; } eye;      /* from where one looks at them */
    Tube tube[kMaxTubes];
} s;

static int In(const uint32_t *list, int n, uint32_t graphic)
{
    int a = 0, b = n - 1;
    while (a <= b) {
        const int m = (a + b) / 2;
        if (list[m] == graphic) return 1;
        if (list[m] < graphic) a = m + 1; else b = m - 1;
    }
    return 0;
}
#define KNOWN(list, graphic) In(list, (int)(sizeof(list) / sizeof *(list)), graphic)

int M3dGutterNode(int node) { return s.any && node < s.nodes ? s.node[node] : 0; }
int M3dGuttersAny(void) { return s.any; }
int M3dGutterHides(int cell) { return s.any && cell < s.cells && (s.bed[cell].whole || s.bed[cell].below) && !s.bed[cell].out; }
int M3dGutterInside(const M3dWorld *w, float x, float row)
{
    static const uint8_t kGoes[8] = { kNorth, 0, kEast, 0, 0, kWest, 0, kSouth };
    if (!s.any || x < 0 || row < 0 || x >= (float)w->w || row >= (float)w->h) return 0;
    const int cell = (int)row / kCell * w->cells_w + (int)x / kCell, word = w->ways ? w->ways[cell] : w->collision[cell], goes = word & 0x2000 && (word & 15) >= 8 ? kGoes[(word & 15) - 8] : 0;
    for (int k = 0; k < s.tubes; k++) {
        const Tube *t = &s.tube[k];
        const float along = t->north ? row : x, across = t->north ? x - t->x - kMidX : row - t->row - kMidZ;
        if (along < t->a || along > t->b || fabsf(across) > (t->north ? kHalfX : kHalfZ)) continue;
        /* In the bed of one it goes through both ways lie on one cell. The game opens one at a time: the one the current runs along now. */
        if (s.bed[cell].is && !(goes & (t->north ? kNorth | kSouth : kEast | kWest))) continue;
        return s.bed[t->bed[0] >= 0 ? t->bed[0] : t->bed[1]].wet ? 2 : 1;
    }
    return 0;
}

float M3dGutterMouth(float x, float row, int east)
{
    float least = 1e6f;
    for (int k = 0; s.any && k < s.tubes; k++) {
        const Tube *t = &s.tube[k];
        if (east && t->north) continue;
        const float along = t->north ? row : x, across = t->north ? x - t->x - kMidX : row - t->row - kMidZ, off = along < t->a ? t->a - along : along > t->b ? along - t->b : 0;
        if (off < least && fabsf(across) <= (t->north ? kHalfX : kHalfZ)) least = off;
    }
    return least;
}
int M3dGutterIn(int node) { return s.any && node < s.nodes && s.deep[node] >= 0; }

static float Round(float t, float deep) { return t >= 1 ? 0 : deep * sqrtf(1 - t * t); }

/* How deep it is so far from its middle, in the quarter that lies east or west, south or north of it. *north: the profile of the pipe that goes north rules there. */
static float Depth(int arms, float dx, float dz, int east, int south, float more, int *north)
{
    const float x = Round(fabsf(dx) / (kHalfX + more), kDeep + more), z = Round(fabsf(dz) / (kHalfZ + more), kDeep + more);
    const int side = arms & (east ? kEast : kWest), way = arms & (south ? kSouth : kNorth);
    /* Where both go on, one trough is cut into the other; at the outer corner of a bend both end at each other. */
    *north = side && way ? x >= z : side || way ? way != 0 : x <= z;
    return *north ? x : z;
}

/* One that goes straight on needs no more than its own cell; all others the whole square. */
static int Straight(int arms) { return arms == (kNorth | kSouth) ? 1 : arms == (kEast | kWest) ? 2 : 0; }
typedef struct Place { float x0, x1, z0, z1; } Place;
static Place Reach(int arms)
{
    const int along = Straight(arms);
    if (along == 1) return (Place){ 0, kWide, kCell, 2 * kCell };
    if (along == 2) return (Place){ kCell, 2 * kCell, 0, kSouthEdge };
    return (Place){ 0, kWide, 0, arms & kSouth ? kWide : kSouthEdge };
}

static int Beside(int cw, int ch, int c, int k)
{
    const int x = c % cw + (k == 1) - (k == 3), y = c / cw + (k == 2) - (k == 0);
    return x >= 0 && y >= 0 && x < cw && y < ch ? y * cw + x : -1;
}

/* This piece lies within the square of a bend or a crossing beside it. */
static int Covered(int cw, int ch, int c)
{
    if (!Straight(s.bed[c].arms)) return 0;
    for (int k = 0; k < 4; k++) {
        const int n = Beside(cw, ch, c, k);
        if (s.bed[c].arms & 1 << k && n >= 0 && s.bed[n].is && !Straight(s.bed[n].arms)) return 1;
    }
    return 0;
}

float M3dGutterBelow(const M3dWorld *w, float x, float row)
{
    const int cw = w->cells_w, ch = w->cells_h, cx = (int)x / kCell, cy = (int)row / kCell;
    float most = -1;
    for (int k = 0; k < 9; k++) {
        const int bx = cx + k % 3 - 1, by = cy + k / 3 - 1, c = by * cw + bx;
        if (bx < 0 || by < 0 || bx >= cw || by >= ch || !s.bed[c].is || !s.bed[c].high || Covered(cw, ch, c)) continue;
        const float dx = x - (float)((bx - 1) * kCell), dz = row - (float)((by - 1) * kCell);
        const Place p = Reach(s.bed[c].arms);
        int north;
        if (dx >= p.x0 && dx <= p.x1 && dz >= p.z0 && dz <= p.z1) most = fmaxf(most, fmaxf(kThick, Depth(s.bed[c].arms, dx - kMidX, dz - kMidZ, dx > kMidX, dz > kMidZ, kThick, &north)));
    }
    return most;
}

int M3dGutterEnd(const M3dWorld *w, int at, M3dPipeEnd *e)
{
    const int cw = w->cells_w;
    for (; at < cw * w->cells_h * 4; at++) {
        const int c = at / 4, k = at & 3, cx = c % cw, cy = c / cw;
        const Bed *b = &s.bed[c];
        if (!b->is || !(b->open & 1 << k)) continue;
        *e = (M3dPipeEnd){ (float)(k == 1 ? (cx + 1) * kCell : k == 3 ? cx * kCell : cx * kCell + 8), (float)(k == 0 ? cy * kCell : k == 2 ? (cy + 1) * kCell : (cy - 1) * kCell + kMidZ), b->h, kFull, (k == 1) - (k == 3), (k == 2) - (k == 0), b->wet };
        return at + 1;
    }
    return 0;
}

/* The upper half of a whole pipe is as wide as its flange is drawn: of two that lie side by side, two cells apart, each touches the other. */
#define kWholeX 22.0f
#define kWholeZ 16.0f
#define kUp 17.0f

/* In the water of one that runs east, half or whole: the way out of a whole one begins inside. */
int M3dGutterEast(const M3dWorld *w, float x, float row)
{
    if (!s.any || x < 0 || row < 0 || x >= (float)w->w || row >= (float)w->h) return 0;
    const Bed *b = &s.bed[(int)row / kCell * w->cells_w + (int)x / kCell];
    return (b->is && b->wet && b->arms == (kEast | kWest)) || M3dGutterMouth(x, row, 1) <= 0;
}

/* The ring at the end of one that runs east, as the picture has it, from its southern flange up to its top. */
void M3dGutterRing(const M3dCamera *c, float x, float row, M3dPipeRing *ring)
{
    enum { kNear = 28 };         /* as far as somebody is wide, and a little */
    float least = kNear;
    ring->way = 0;
    for (int k = 0; s.any && k < s.tubes; k++) {
        const Tube *t = &s.tube[k];
        if (t->north || fabsf(row - t->row - kMidZ) > kHalfZ) continue;
        for (int end = 0; end < 2; end++) {
            const float at = end ? t->b : t->a, off = fabsf(x - at);
            if (!(t->mouth & 1 << end) || off >= least) continue;
            least = off, ring->way = end ? -1 : 1;
            for (int i = 0; i < kM3dRingPoints; i++) {
                const float turn = 1.5707963f * (float)i / (kM3dRingPoints - 1);
                float depth;
                M3dProject(c, at, t->h + kUp * sinf(turn), t->row + kMidZ + kWholeZ * cosf(turn) + t->h, &ring->x[i], &ring->y[i], &depth);
            }
        }
    }
}
int M3dRingHides(const M3dPipeRing *ring, float x, float y)
{
    if (!ring->way) return 0;
    int i = 0;
    while (i < kM3dRingPoints - 2 && y < ring->y[i + 1]) i++;
    const float part = M3dClamp((ring->y[i] - y) / fmaxf(0.01f, ring->y[i] - ring->y[i + 1]), 0, 1);
    return (x - ring->x[i] - (ring->x[i + 1] - ring->x[i]) * part) * (float)ring->way > 0;
}

static int FindBeds(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2)
{
    const int cw = w->cells_w, ch = w->cells_h, cells = cw * ch;
    int any = 0, *todo = malloc((size_t)cells * sizeof *todo);
    for (int c = 0; todo && c < cells; c++) {
        const uint32_t one = w->bg1[c] ? M3dGraphicHash(vram, tiles1, w->bg1[c]) : 0, two = w->bg2[c] ? M3dGraphicHash(vram, tiles2, w->bg2[c]) : 0;
        /* Rubble that lies in a pipe is on BG1, and the pipe on BG2. */
        s.bed[c].whole = (uint8_t)KNOWN(kTubes, one), s.bed[c].lip = (uint8_t)KNOWN(kLips, one), s.bed[c].behind = !s.bed[c].whole && KNOWN(kTubes, two), s.bed[c].twice = KNOWN(kTroughs, one) && KNOWN(kTroughs, two);      /* the same pipe on both sheets */
        s.layer[c] = KNOWN(kTroughs, one) ? 1 : !s.bed[c].whole && KNOWN(kTroughs, two) ? 2 : 0;
        /* Water of BG2 before a BG1 that has nothing of it there: it runs into a whole pipe. */
        if (s.layer[c] == 2 && (w->bg2[c] & 0x2000) && !(w->bg1[c] & 0x2000)) s.layer[c] = 1;
        if (s.layer[c]) s.metal = (s.layer[c] == 1 ? w->bg1[c] : w->bg2[c]) & 7 << 10;
        s.bed[c].is = s.layer[c] && (KNOWN(kBeds, one) || (KNOWN(kBeds, two) && !KNOWN(kTroughs, one)));
    }
    /* Only its water is painted there, and its flanges on both sides. */
    for (int c = cw; todo && c < cells - cw; c++)
        if (!s.layer[c] && !s.bed[c].whole && s.bed[c - cw].whole && s.bed[c + cw].is && c % cw && s.layer[c - 1] && s.layer[c + 1] && !s.bed[c - 1].is && !s.bed[c + 1].is) s.bed[c].is = s.layer[c] = 1;
    for (int c = 0; todo && c < cells; c++) {
        if (s.bed[c].is != 1) continue;
        int n = 1, whole = 0;
        todo[0] = c, s.bed[c].is = 2;
        for (int k = 0; k < n; k++) for (int d = 0; d < 4; d++) {
            const int o = Beside(cw, ch, todo[k], d);
            if (o >= 0 && s.bed[o].is == 1) s.bed[o].is = 2, todo[n++] = o;
            whole |= o >= 0 && s.bed[o].whole;
        }
        for (int k = 0; n < kLeast && !whole && k < n; k++) s.bed[todo[k]].is = 0;
        any |= n >= kLeast || whole;
    }
    free(todo);
    for (int c = 0; any && c < cells; c++) {
        Bed *b = &s.bed[c];
        if (!b->is) continue;
        int arms = 0, ends = 0;
        for (int k = 0; k < 4; k++) { const int o = Beside(cw, ch, c, k); if (o >= 0 && s.bed[o].is) arms |= 1 << k; }
        if (arms && !(arms & (arms - 1))) {      /* one neighbour: it ends here. Closed where there is a rim */
            const int across = (arms << 2 | arms >> 2) & 15, k = across == kNorth ? 0 : across == kEast ? 1 : across == kSouth ? 2 : 3, o = Beside(cw, ch, c, k);
            if (o < 0 || !s.layer[o]) arms |= across, ends = across;
        }
        b->arms = (uint8_t)arms, b->open = (uint8_t)ends;
    }
    return any;
}

/* Can one stand on what BG2 has there: no metal, no water, no plain colour, and of 64 dots so many holes at most: the edge of a floor has some. */
static int IsGround(const M3dWorld *w, const uint16_t *vram, uint32_t tiles2, int c, int holes)
{
    enum { kPalette = 7 << 10 };
    const uint16_t word = w->bg2[c], first = M3dWorldDot(vram, tiles2, word, 0, 0);
    int plain = 1;
    for (int k = 0; k < 64 && holes >= 0; k++) { const uint16_t dot = M3dWorldDot(vram, tiles2, word, (k & 7) * 2, (k >> 3) * 2); holes -= !dot, plain &= dot == first; }
    return holes >= 0 && !plain && (word & kPalette) != s.metal && (word & kPalette) != s.water;
}

/* Has BG1 a gap there, at least a row of dots wide: one sees what BG2 has. */
static int Open(const uint16_t *vram, uint32_t tiles1, uint16_t word)
{
    int n = 0;
    for (int k = 0; k < kCell * kCell && n < kCell; k++) n += !M3dWorldDot(vram, tiles1, word, k & 15, k >> 4);
    return n >= kCell;
}

/* Under a pipe BG2 has what the artist needed there or forgot: metal of other pipes, one plain colour, lava in the middle of the crust. From the side one sees it, so the ground
 * beside it goes on there: the nearest cell of it that no pipe covers, or -1 where what is painted fits one that is shown as near. any: a pipe's own cell, always. */
static int Leftover(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, int c, int any)
{
    enum { kPalette = 7 << 10, kFar = 12, kLevel = 8, kHoles = 12 };
    const int cw = w->cells_w, ch = w->cells_h, gw = w->nodes_w, cx = c % cw, cy = c / cw, good = !any && IsGround(w, vram, tiles2, c, kHoles);
    if (!any && !s.bed[c].whole && (w->bg2[c] & kPalette) == s.water) return -1;
    float high = any ? s.bed[c].h : -1e6f, h, ground;
    int hangs = any, found = -1;
    /* as high as the pipe that covers it, whichever part of the cell that is */
    for (int k = 0; k < 9 && !any; k++) {
        const int x = cx + k % 3 - 1, y = cy + k / 3 - 1, o = y * cw + x;
        if (x >= 0 && y >= 0 && x < cw && y < ch && (s.bed[o].is || s.bed[o].whole || s.bed[o].basin)) high = fmaxf(high, s.bed[o].h), hangs |= s.bed[o].high || s.bed[o].basin;
    }
    /* One in the floor hides what is painted there in the game's picture and here. And of what the game shows, a row is enough: it is meant so. */
    if (good && (!hangs || Open(vram, tiles1, w->bg1[c]))) return -1;
    for (int far = 1; far < kFar && found < 0; far++)
        for (int k = 0; k < 4; k++) {
            const int x = cx + (k == 0 ? -far : k == 1 ? far : 0), y = cy + (k == 2 ? -far : k == 3 ? far : 0), o = y * cw + x, n = (y * 4 + 2) * gw + x * 4 + 2;
            if (x < 0 || y < 0 || x >= cw || y >= ch || s.layer[o] || s.bed[o].whole || M3dBasinNode(0, (float)(x * kCell + 8), (float)(y * kCell + 8), &h, &ground) || !IsGround(w, vram, tiles2, o, 0)) continue;
            /* The ground of one that hangs lies below it, that of one in the floor beside it, and there rock is none. */
            if (hangs ? w->low[n] > high - kDrop : fabsf(w->low[n] - high) > kLevel || w->marks[n] & kM3dStone) continue;
            if (good && !((w->bg2[o] ^ w->bg2[c]) & kPalette)) return -1;
            if (found < 0) found = o;
        }
    return found;
}

static int Drawn(const uint16_t *vram, uint32_t tiles, uint16_t word)
{
    int n = 0;
    for (int k = 0; k < 16; k++) n += M3dWorldDot(vram, tiles, word, (k & 3) * 4 + 1, (k >> 2) * 4 + 1) != 0;
    return n > 8;
}
/* The palette of the water in this room's pipes, or -1. It is on BG2, and in front of the metal, which shines through it; what lies there behind a dry one is the floor. */
static int WaterIn(const M3dWorld *w, const uint16_t *vram, uint32_t tiles2)
{
    enum { kFront = 0x2000 };
    for (int c = 0; c < w->cells_w * w->cells_h; c++)
        if (s.bed[c].is && s.layer[c] == 1 && !s.bed[c].twice && (w->bg2[c] & kFront) && !(w->bg1[c] & kFront) && Drawn(vram, tiles2, w->bg2[c])) return w->bg2[c] & 7 << 10;
    return -1;
}

/* Is there a drop below it? Then its ground is that of the nearest flange's cell. */
static void FindGround(const M3dWorld *w, const uint16_t *vram, uint32_t tiles2)
{
    const int cw = w->cells_w, ch = w->cells_h, gw = w->nodes_w, water = s.water = WaterIn(w, vram, tiles2);
    for (int c = 0; c < cw * ch; c++) {
        Bed *b = &s.bed[c];
        b->from = -1;
        if (!b->is) continue;
        const int cx = c % cw, cy = c / cw, mid = (cy * 4 + 2) * gw + cx * 4 + 2;
        b->h = fabsf(w->level[mid] - w->low[mid]) < 2 || fabsf(w->level[mid] - w->high[mid]) < 2 ? w->level[mid] : w->low[mid] /* on something nobody walks on */, b->wet = s.layer[c] == 1 && !b->twice && (w->bg2[c] & 7 << 10) == water && Drawn(vram, tiles2, w->bg2[c]), b->high = 0;
        for (int far = 1; far < 3 && b->from < 0; far++)
            for (int k = 0; k < (2 * far + 1) * (2 * far + 1) && b->from < 0; k++) {
                static const signed char kNear[9] = { 3, 5, 1, 7, 0, 2, 6, 8, 4 };       /* west and east first: the ground's drawing goes on */
                const int at = far == 1 ? kNear[k] : k, x = cx + at % (2 * far + 1) - far, y = cy + at / (2 * far + 1) - far, o = y * cw + x, n = (y * 4 + 2) * gw + x * 4 + 2;
                if (x >= 0 && y >= 0 && x < cw && y < ch && !s.bed[o].is && w->low[n] < b->h - kDrop) b->from = o, b->high = 1;
            }
    }
}

/* All of a pipe is as high as its lowest piece: where it runs into a whole pipe the ground had part of that one's round back. */
static void Even(const M3dWorld *w)
{
    enum { kSame = 16 };
    const int cw = w->cells_w, ch = w->cells_h;
    /* And all of it lies in the floor or none: in the floor where most of it does, though a piece runs along a drop. */
    int *todo = malloc((size_t)(cw * ch) * sizeof *todo);
    for (int c = 0; todo && c < cw * ch; c++) if (s.bed[c].is == 2) {
        int n = 1, high = 0;
        todo[0] = c, s.bed[c].is = 1;
        for (int k = 0; k < n; k++) for (int d = 0; d < 4; d++) {
            const int o = Beside(cw, ch, todo[k], d);
            if (o >= 0 && s.bed[o].is == 2) s.bed[o].is = 1, todo[n++] = o;
        }
        for (int k = 0; k < n; k++) high += s.bed[todo[k]].high;
        if (high * 2 > n) continue;
        /* Its flange lies on the ground beside it: on the height most of that has. Measured in its own bed it was the round back of the whole pipe it runs into. */
        enum { kOff = 32 };
        int many[2 * kOff + 1] = { 0 }, best = kOff;
        const float at = s.bed[c].h;
        for (int k = 0; k < n; k++) for (int d = 0; d < 4; d++) {
            const int one = Beside(cw, ch, todo[k], d), o = one >= 0 ? Beside(cw, ch, one, d) : -1;
            if (o < 0 || s.layer[o] || s.bed[o].whole || s.layer[one] == 0) continue;
            const int i = (o / cw * 4 + 2) * w->nodes_w + o % cw * 4 + 2;
            const float off = w->low[i] - at;
            if (w->walk[i] && !(w->marks[i] & kM3dStone) && fabsf(off) < kSame) many[kOff + (int)lroundf(off)]++;
        }
        for (int k = 0; k <= 2 * kOff; k++) if (many[k] > many[best]) best = k;
        for (int k = 0; k < n; k++) s.bed[todo[k]].high = 0, s.bed[todo[k]].from = -1, s.bed[todo[k]].h = many[best] ? at + (float)(best - kOff) : s.bed[todo[k]].h;
    }
    free(todo);
    for (int more = 1; more;) {
        more = 0;
        for (int c = 0; c < cw * ch; c++)
            for (int k = 0; s.bed[c].is && k < 4; k++) {
                const int o = Beside(cw, ch, c, k);
                if (o >= 0 && s.bed[o].is && s.bed[o].h < s.bed[c].h && s.bed[o].h > s.bed[c].h - kSame) s.bed[c].h = s.bed[o].h, more = 1;
            }
    }
}

static int IsWhole(int c) { return s.bed[c].whole || s.bed[c].behind; }      /* on either sheet */
/* A pipe comes out of a wall: its whole half is painted on the wall and over its top, a short trough goes on before it, and one sees its rounded lip from the south. The room has a
 * hole there, as wide as the pipe: the wall is made whole again with what is painted beside it, and the pipe hangs before it, everywhere as high. */
static void FromWalls(M3dWorld *w)
{
    enum { kHang = 32, kHighest = 48, kFoot = 4, kSide = 2, kBehind = 24, kMouth = 10 /* so far south of its first cell the whole half ends, a little before the wall */ };
    const int cw = w->cells_w, ch = w->cells_h, gw = w->nodes_w;
    for (int c = cw; c < cw * (ch - kFoot); c++) {
        const int cx = c % cw, last = c - cw;
        int first = last;
        if (!s.bed[c].lip || !s.bed[last].is) continue;
        while (first >= cw && s.bed[first - cw].is) first -= cw;
        if (first < cw || !s.bed[first - cw].whole) continue;
        /* Others join it on its way to a basin: it belongs to a net of pipes and to no wall. */
        int joined = 0;
        for (int o = first; o <= last; o += cw) joined |= s.bed[o].arms & (kEast | kWest);
        if (joined) continue;
        int top = first - cw;
        while (top >= cw && cx && cx + 1 < cw && (IsWhole(top - cw) || IsWhole(top - cw - 1) || IsWhole(top - cw + 1))) top -= cw;
        /* The wall goes on as it is beside the pipe, on the side it is taller. */
        const int mid = (first / cw - 1) * 4 * gw + 2, west = cx >= kSide ? cx - kSide : -1, east = cx + kSide < cw ? cx + kSide : -1;
        if (west < 0 && east < 0) continue;
        const int best = east < 0 || (west >= 0 && w->low[mid + west * 4] >= w->low[mid + east * 4]) ? west : east, wet = s.bed[last].wet;
        const float base = w->low[(c / cw + kFoot) * 4 * gw - gw + cx * 4 + 2];
        int foot = first / cw * 4;
        while (foot < c / cw * 4 + 8 && w->low[foot * gw + best * 4 + 2] > base + 1) foot++;
        const float high = M3dClamp((float)(foot * kM3dNode - first / cw * kCell - kMouth), kHang, kHighest);
        /* Behind the hole the wall began anew. */
        for (int y = top / cw * 4 - 1; y >= 0 && y > top / cw * 4 - kBehind; y--)
            for (int x = (cx - 1) * 4; x < (cx + 2) * 4; x++) if (x >= 0 && x < gw && w->low[y * gw + x] < w->low[y * gw + best * 4 + 2] - 1) w->low[y * gw + x] = w->high[y * gw + x] = w->low[y * gw + best * 4 + 2];
        for (int cy = top / cw; cy <= c / cw + (wet ? 2 : 0); cy++)
            for (int k = -1; k < 2; k++) {
                const int o = cy * cw + cx + k, from = cy * cw + (k < 0 && west >= 0 ? west : k > 0 && east >= 0 ? east : best);
                if (cx + k < 0 || cx + k >= cw) continue;
                if (o < first) s.bed[o].is = 0, s.bed[o].whole = 1;
                s.bed[o].out = 1, s.bed[o].from = from, s.bed[o].falls = wet && !k && o > last;
                for (int n = 0; n < 16; n++) {
                    const int i = (cy * 4 + (n >> 2)) * gw + (cx + k) * 4 + (n & 3), at = (cy * 4 + (n >> 2)) * gw + from % cw * 4 + (n & 3);
                    w->low[i] = w->high[i] = w->low[at], w->cover[i] = 0, w->ground[i] = w->ground[at];
                    if (!s.bed[o].is) w->level[i] = w->level[at];
                    w->marks[i] = (uint8_t)((w->marks[i] & ~kM3dStone) | (w->marks[at] & kM3dStone));
                    if (w->edged) w->edged[i] = 0;
                }
            }
        for (int o = first; o <= last; o += cw) s.bed[o].h = base + high, s.bed[o].wall = (float)(foot * kM3dNode) + base, s.bed[o].high = 1, s.bed[o].arms = kNorth | kSouth, s.bed[o].open = (uint8_t)((o == first ? kNorth : 0) | (o == last ? kSouth : 0));
    }
}

/* How high the ground is below a node of one that is laid over a drop: some of its cells were taken for a wall down to it. */
static float Ground(const M3dWorld *w, int i)
{
    enum { kFar = 16 };
    const int gw = w->nodes_w, x = i % gw, y = i / gw;
    if (w->low[i] < w->level[i] - kDrop) return w->low[i];
    for (int far = 1; far < kFar; far++)
        for (int k = 0; k < 4; k++) {
            const int nx = x + (k == 0 ? far : k == 1 ? -far : 0), ny = y + (k == 2 ? far : k == 3 ? -far : 0), n = ny * gw + nx;
            if (nx >= 0 && ny >= 0 && nx < gw && ny < w->nodes_h && w->low[n] < w->level[i] - kDrop) return w->low[n];
        }
    return w->low[i];
}

/* From every open end that a whole pipe begins at, to the open end that faces it, or on to the room's edge. */
static void FindTubes(const M3dWorld *w)
{
    enum { kLong = 20, kOut = 8 /* one that comes out of a wall shows some of its round top */ };
    const int cw = w->cells_w, ch = w->cells_h;
    s.tubes = 0;
    for (int c = 0; c < cw * ch; c++)
        for (int k = 0; k < 4 && s.tubes < kMaxTubes; k++) {
            const int first = s.bed[c].is && s.bed[c].open & 1 << k ? Beside(cw, ch, c, k) : -1, back = (k + 2) & 3, north = k == 0 || k == 2;
            if (first < 0 || !s.bed[first].whole) continue;
            Tube t = { .north = north, .h = s.bed[c].h };
            int at = first, end = -1, last = first;
            for (int far = 0; far < kLong && at >= 0 && end < 0; far++, at = Beside(cw, ch, at, k)) {
                if (s.bed[at].whole && !s.bed[at].is) last = at;
                else if (!s.bed[at].is && !s.layer[at] && !s.bed[at].behind) break;      /* nor a flange of the one it passes below */
                if (!s.bed[at].is) continue;
                if (s.bed[at].open & 1 << back) { end = at; break; }
                const int across = north ? kEast | kWest : kNorth | kSouth, dot = (north ? at / cw : at % cw) * kCell - kCell;
                if ((s.bed[at].arms & across) != across || t.cuts == kMaxCuts) break;
                t.cut[t.cuts][0] = (float)dot, t.cut[t.cuts++][1] = (float)(dot + (north ? kSouthEdge : kWide));
            }
            if (end >= 0 && end < c) continue;       /* found from its other end */
            /* No other end faces it: it runs out of the room, or into a wall. A pipe it passes below has it on its other side again. */
            const int out = end < 0 && at < 0;
            while (end < 0 && !out && t.cuts && (north ? k == 2 ? (float)(last / cw * kCell) < t.cut[t.cuts - 1][1] : (float)(last / cw * kCell) >= t.cut[t.cuts - 1][0] : k == 1 ? (float)(last % cw * kCell) < t.cut[t.cuts - 1][1] : (float)(last % cw * kCell) >= t.cut[t.cuts - 1][0])) t.cuts--;
            const int cx = c % cw, cy = c / cw;
            t.x = (float)(north ? (cx - 1) * kCell : 0), t.row = (float)(north ? 0 : (cy - 1) * kCell), t.high = s.bed[c].high, t.edge = (float)(north ? w->h : w->w);
            /* At its southern end one looks into it, and sees a piece of the half pipe through the opening. At its northern one its top, a cell high, is drawn over the
             * half pipe's last cell. */
            const int west = Beside(cw, ch, c, 3), east = Beside(cw, ch, c, 1);
            s.bed[c].below = k == 2 && ((west >= 0 && s.bed[west].whole) || (east >= 0 && s.bed[east].whole));
            const int from = (north ? cy : cx) * kCell, to = end >= 0 ? (north ? end / cw * kCell + 12 : end % cw * kCell) : out ? (k == 1 ? w->w + kPast : k == 2 ? w->h + kPast : -kPast) : (north ? last / cw : last % cw) * kCell + (k == 1 || k == 2 ? kCell : 0);
            if (k == 1 || k == 2) t.a = (float)(from + kCell), t.b = (float)to;
            else t.out = s.bed[c].out ? kOut : 0, t.a = (float)to, t.b = (float)(from + (north ? 12 : 0)) + t.out;      /* its open end is the southern or the eastern one */
            t.mouth = (end >= 0 ? 3 : k == 1 || k == 2 ? 1 : 2), t.first = -1;
            t.bed[k == 1 || k == 2 ? 0 : 1] = c, t.bed[k == 1 || k == 2 ? 1 : 0] = end;
            /* The game paints a southern mouth black, and what comes out of it dark for a cell: from there on its paint is good. */
            const int out_of = !north ? -1 : k == 0 ? c : end, one = out_of >= 0 ? Beside(cw, ch, out_of, 2) : -1, two = one >= 0 ? Beside(cw, ch, one, 2) : -1;
            if (one >= 0 && s.bed[one].is) s.bed[out_of].clean = s.bed[one].clean = (short)(one / cw * kCell + (two >= 0 && Straight(s.bed[two].arms) && !Covered(cw, ch, two) ? kCell : kCell / 2));
            t.x0 = north ? (int)t.x : (int)t.a, t.x1 = north ? (int)t.x + kWide : (int)t.b, t.y0 = north ? (int)t.a - kCell : (int)t.row - kCell, t.y1 = north ? (int)t.b : (int)t.row + kWide;
            s.tube[s.tubes++] = t;
        }
    for (int k = 0; k < s.tubes; k++)
        for (int o = 0; o < s.tubes; o++) {
            enum { kRing = 5 /* its ring stands out so far */ };
            Tube *a = &s.tube[k], *b = &s.tube[o];
            const Twin both = { fmaxf(a->a, b->a - kRing), fminf(a->b, b->b + kRing) };
            if (!a->north && !b->north && b->row - a->row == 2 * kCell && both.to > both.from) a->by[1] = b->by[0] = both;
        }
}

/* Who steps into one or out of it does not leap. Its near side is hidden behind its flange, so between two rows of the picture lies its whole depth: the way in it climbs
 * early, four dots a node, to whatever one may walk on beside it. And before one that comes out of a wall it climbs from the floor to its bed. */
static void Ramps(M3dWorld *w)
{
    enum { kSteps = 5, kClimb = 6 };
    const int cw = w->cells_w, gw = w->nodes_w, gh = w->nodes_h;
    for (int n = 0; n < kSteps; n++)
        for (int i = 0; i < gw * gh; i++) {
            const int x = i % gw, y = i / gw, beside[4] = { x ? i - 1 : i, x + 1 < gw ? i + 1 : i, y ? i - gw : i, y + 1 < gh ? i + gw : i };
            if (s.deep[i] <= 0 || !w->walk[i] || s.bed[(y >> 2) * cw + (x >> 2)].out) continue;
            for (int k = 0; k < 4; k++) if (w->walk[beside[k]]) w->level[i] = fmaxf(w->level[i], w->level[beside[k]] - kM3dNode);
        }
    for (int c = 0; c < cw * w->cells_h; c++) {
        const int x0 = c % cw * 4, y0 = c / cw * 4;
        if (!s.bed[c].is || !s.bed[c].out || !(s.bed[c].open & kSouth)) continue;
        const float bed = w->level[(y0 + 2) * gw + x0 + 1];
        for (int y = y0 + 3; y < y0 + 4 + kClimb && y < gh; y++)
            for (int x = x0 - kClimb; x < x0 + 4 + kClimb; x++) {
                if (x < 0 || x >= gw || !w->walk[y * gw + x] || (y < y0 + 4 && s.node[y * gw + x])) continue;
                const float dx = (float)(x < x0 ? x0 - x : x > x0 + 3 ? x - x0 - 3 : 0), dy = (float)(y - y0 - 3), up = bed * (1 - sqrtf(dx * dx + dy * dy) / (kClimb + 1));
                w->level[y * gw + x] = fmaxf(w->level[y * gw + x], up);
            }
    }
}

void M3dGutters(M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2)
{
    const int cw = w->cells_w, ch = w->cells_h, gw = w->nodes_w, gh = w->nodes_h;
    M3dPipeEnd e;
    s.any = 0;
    if (cw * ch > s.cells || gw * gh > s.nodes) {
        free(s.bed), free(s.layer), free(s.node), free(s.deep);
        s.bed = malloc((size_t)(cw * ch) * sizeof *s.bed), s.layer = malloc((size_t)(cw * ch)), s.node = malloc((size_t)(gw * gh)), s.deep = malloc((size_t)(gw * gh) * sizeof *s.deep);
        s.cells = s.bed && s.layer && s.node && s.deep ? cw * ch : 0, s.nodes = s.cells ? gw * gh : 0;
    }
    if (!s.cells || w->apart || w->veil) return;
    memset(s.bed, 0, (size_t)(cw * ch) * sizeof *s.bed), memset(s.node, 0, (size_t)(gw * gh));
    for (int i = 0; i < gw * gh; i++) s.deep[i] = -1;
    if (!FindBeds(w, vram, tiles1, tiles2)) return;
    s.any = 1;
    FindGround(w, vram, tiles2);
    Even(w);
    FromWalls(w);
    M3dBasinsFind(w, vram, tiles1);
    for (int c = 0; c < cw * ch; c++) {
        const Bed *b = &s.bed[c];
        if (!b->is || Covered(cw, ch, c)) continue;
        const Place p = Reach(b->arms);
        const int x0 = (c % cw - 1) * 4, y0 = (c / cw - 1) * 4;
        for (int y = (int)p.z0 / 4; y < (int)p.z1 / 4; y++)
            for (int x = (int)p.x0 / 4; x < (int)p.x1 / 4; x++) {
                const int nx = x0 + x, ny = y0 + y, i = ny * gw + nx;
                const float dx = (float)(x * 4 + 2 - kMidX), dz = (float)(y * 4 + 2 - kMidZ);
                int north;
                if (nx < 0 || ny < 0 || nx >= gw || ny >= gh) continue;
                const float deep = Depth(b->arms, dx, dz, dx > 0, dz > 0, 0, &north);
                s.deep[i] = fmaxf(s.deep[i], b->wet ? fminf(deep, kFull) : deep);
                const int layer = s.layer[(ny >> 2) * cw + (nx >> 2)];
                if (layer) s.node[i] = b->high ? kM3dPipeOver : layer == 1 ? kM3dPipe : kM3dPipeUnder;
                if (layer && s.deep[i] >= 0) w->level[i] = b->h;
            }
        /* The front of its southern flange is drawn below the edge. */
        for (int y = kSouthEdge / 4; !(b->arms & kSouth) && y < (b->high ? kWide : kSouthEdge + 4) / 4; y++)
            for (int x = (int)p.x0 / 4; x < (int)p.x1 / 4; x++) {
                const int nx = x0 + x, ny = y0 + y, layer = nx >= 0 && nx < gw && ny >= 0 && ny < gh ? s.layer[(ny >> 2) * cw + (nx >> 2)] : 0;
                if (layer == (b->high ? 1 : 2) && !s.node[ny * gw + nx]) s.node[ny * gw + nx] = b->high ? kM3dPipeOver : kM3dPipeUnder;
            }
    }
    /* The shade it throws is on BG1 and shines through the ground before it: it lies on that. It took the pipe's height, a row of bars in the air. */
    for (int c = 0; c < cw * ch; c++) {
        int shade = (w->bg2[c] & 0x2000) && !(w->bg1[c] & 0x2000) && !s.layer[c];
        for (int k = 0; k < 64 && shade; k++) shade = M3dWorldDot(vram, tiles2, w->bg2[c], (k & 7) * 2, (k >> 3) * 2) != 0;
        for (int k = 0; shade && k < 16; k++) {
            const int i = (c / cw * 4 + (k >> 2)) * gw + c % cw * 4 + (k & 3);
            if (!s.node[i] && w->high[i] > w->low[i] + kDrop) w->high[i] = w->low[i];
        }
    }
    /* So does the last row of its front, that has holes. */
    for (int i = gw; i < gw * gh; i++) if (!s.node[i] && w->cover[i] && s.node[i - gw] == kM3dPipeOver && w->high[i] > w->low[i] + kDrop) w->high[i] = w->low[i];
    /* A basin: its paint is its body's, and the rock goes on below. */
    for (int i = 0; i < gw * gh; i++) {
        const int c = (i / gw >> 2) * cw + (i % gw >> 2);
        float h, ground;
        if (s.node[i] || !M3dBasinNode(0, (float)(i % gw * kM3dNode + 2), (float)(i / gw * kM3dNode + 2), &h, &ground)) continue;
        s.node[i] = kM3dBasin, s.bed[c].basin = 1, s.bed[c].h = s.bed[c].is ? s.bed[c].h : h;
        w->low[i] = w->high[i] = ground, w->cover[i] = 0;
    }
    FindTubes(w);
    for (int c = 0; c < cw * ch; c++) if (s.bed[c].whole) {
        const int x = c % cw * kCell + 8, y = c / cw * kCell + 8;
        const Tube *t = NULL;
        for (int k = 0; k < s.tubes && !t; k++) if (x >= s.tube[k].x0 && x < s.tube[k].x1 && y >= s.tube[k].y0 && y < s.tube[k].y1 + 4) t = &s.tube[k];
        s.bed[c].whole = t != NULL;
        for (int k = 0; t && k < 16; k++) {
            const int i = (c / cw * 4 + (k >> 2)) * gw + c % cw * 4 + (k & 3);
            const float ground = Ground(w, i);
            if (s.node[i]) continue;
            if (s.bed[c].out) { s.node[i] = kM3dPipeOver; continue; }
            if (w->edged) w->edged[i] = 0;
            w->level[i] = t->h - kFull, w->low[i] = w->high[i] = t->high ? ground : t->h, w->cover[i] = 0;
            /* It is hollow: one that lies in the floor has no floor in it. */
            const float side = (float)(t->north ? x - 6 + (k & 3) * 4 : y - 6 + (k >> 2) * 4) - (t->north ? t->x + kMidX : t->row + kMidZ), at = (float)(t->north ? y - 6 + (k >> 2) * 4 : x - 6 + (k & 3) * 4);
            s.node[i] = !t->high && at > t->a && at < t->b && fabsf(side) < (t->north ? kHalfX : kHalfZ) ? kM3dPipe : kM3dPipeOver;
        }
        if (t) s.layer[c] = 1, s.bed[c].high = (uint8_t)t->high, s.bed[c].h = t->h;
    }
    for (int c = 0; c < cw * ch; c++) {
        Bed *b = &s.bed[c];
        if (b->out || (b->is ? !b->high : !b->basin && !b->whole && s.layer[c] != 1)) continue;
        const int from = Leftover(w, vram, tiles1, tiles2, c, b->is || (b->basin && M3dBasinAt((float)(c % cw * kCell + 8), (float)(c / cw * kCell + 8))));
        if (from >= 0 || !b->is) b->from = from;
    }
    for (int at = 0; (at = M3dGutterEnd(w, at, &e)) != 0;)
        for (int k = 0; k < 4; k++) {        /* the water that falls from it is new every frame */
            const int c = ((int)e.row + e.dz * (8 + k * kCell) + (e.dx ? k * kCell : 0)) / kCell * cw + ((int)e.x + e.dx * 8) / kCell;
            if (e.wet && c >= 0 && c < cw * ch && s.bed[c].basin) s.bed[c].falls = 1;
        }
    /* Who walks in it stands in its bed. A row of the picture shows the first thing on the line of sight: so deep down, it is as far north. */
    for (int i = 0; i < gw * gh; i++) {
        const int x = i % gw, y = i / gw, cell = (y >> 2) * cw + (x >> 2), k = (y & 3) * gw + (x & 3);
        if (!s.node[i] || s.node[i] == kM3dBasin || s.bed[cell].whole) continue;
        float down = 0;
        for (int t = 0; t <= (int)kDeep; t++) {
            const int up = y - (t + 2) / kM3dNode;
            const float there = up >= 0 ? fmaxf(0, s.deep[s.bed[(up >> 2) * cw + (x >> 2)].whole ? i : up * gw + x]) : 0;      /* behind a mouth its bed goes on */
            down = (float)t;
            if ((float)t + 0.5f >= there) { down = fminf(down, there); break; }
        }
        const float ground = s.node[i] == kM3dPipeOver ? Ground(w, i) : 0;
        /* Whoever builds the walls beside one in the floor finds the floor as high as its flange. */
        if (s.node[i] == kM3dPipe || (s.node[i] == kM3dPipeUnder && !w->cover[i] && s.deep[i] >= 0)) w->low[i] = w->high[i] = w->level[i], w->marks[i] &= (uint8_t)~kM3dStone;
        w->level[i] -= down;
        const Bed *b = &s.bed[cell];
        if (s.node[i] != kM3dPipeOver || b->out) continue;
        if (b->is && b->from >= 0) {      /* the water is on BG2, and the ground below it was never painted */
            const int o = (b->from / cw * 4) * gw + b->from % cw * 4 + k;
            w->ground[i] = w->ground[o];
        }
        s.deep[i] = fmaxf(s.deep[i], 0), w->low[i] = w->high[i] = ground, w->cover[i] = 0;
    }
    Ramps(w);
}

/* There it goes through another one, and nothing of it is left. */
static int Through(const Tube *t, float at)
{
    for (int k = 0; k < t->cuts; k++) if (at > t->cut[k][0] && at < t->cut[k][1]) return 1;
    return 0;
}

/* It stops light, but for what falls into it. */
void M3dGuttersStand(M3dWorld *w)
{
    if (s.any) M3dBasinsStand(w);
    const int cw = w->cells_w, gw = w->nodes_w;
    for (int k = 0; s.any && k < s.tubes; k++) {
        const Tube *t = &s.tube[k];
        for (int y = t->y0 >> 2; y < t->y1 >> 2; y++)
            for (int x = t->x0 >> 2; x < t->x1 >> 2; x++) {
                const float at = (float)(t->north ? y : x) * kM3dNode + 2, side = (float)(t->north ? x : y) * kM3dNode + 2 - (t->north ? t->x + kMidX : t->row + kMidZ);
                const float top = t->h + Round(fabsf(side) / (t->north ? kWholeX : kWholeZ), kUp);
                const int z = y + (int)t->h / kM3dNode;
                if (x < 0 || y < 0 || x >= gw || z >= w->nodes_h || at < t->a || at > t->b || fabsf(side) > (t->north ? kWholeX : kWholeZ) || Through(t, at)) continue;
                w->top[z * gw + x] = fmaxf(w->top[z * gw + x], top), w->top_down[z * gw + x] = fmaxf(w->top_down[z * gw + x], top), w->tallest = fmaxf(w->tallest, top);
            }
    }
    for (int c = 0; s.any && c < cw * w->cells_h; c++) {
        const Bed *b = &s.bed[c];
        if (!b->is || !b->high || Covered(cw, w->cells_h, c)) continue;
        const Place p = Reach(b->arms);
        for (int y = (int)p.z0 / 4; y < (int)p.z1 / 4; y++)
            for (int x = (int)p.x0 / 4; x < (int)p.x1 / 4; x++) {
                const int nx = (c % cw - 1) * 4 + x, ny = (c / cw - 1) * 4 + y, z = ny + (int)b->h / kM3dNode;
                if (nx < 0 || ny < 0 || nx >= gw || z >= w->nodes_h) continue;
                const float top = b->h - fmaxf(0, s.deep[ny * gw + nx]);
                w->top[z * gw + nx] = fmaxf(w->top[z * gw + nx], top), w->top_down[z * gw + nx] = fmaxf(w->top_down[z * gw + nx], top);
            }
        w->tallest = fmaxf(w->tallest, b->h);
    }
}

/* ---- its paint: what the room's two sheets have there, put together on one of its own ---- */

static uint32_t Shown(const M3dColours *c, uint16_t v)
{
    return 0xFF000000u | (uint32_t)c->brightness[v & 31] << 16 | (uint32_t)c->brightness[v >> 5 & 31] << 8 | c->brightness[v >> 10 & 31];
}
static uint32_t Colour(const M3dColours *c, int dot) { return Shown(c, c->cgram[dot & 127]); }

void M3dGuttersPaint(const M3dWorld *w, M3dModel *m, int texture, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const M3dColours *c, const uint8_t *need, const uint8_t *seen)
{
    if (!s.any || w->flat) return;
    enum { kFront = 0x2000 };
    M3dTexture *own = &m->texture[texture];
    for (int k = 0; k < kM3dPipeDark * kM3dPipeDark; k++) own->argb[(size_t)(w->view_h + k / kM3dPipeDark) * (size_t)w->view_w + (size_t)(k % kM3dPipeDark)] = M3dAs(0xFF000000u, kM3dIsGround);
    for (int cy = w->y >> 4; cy < (w->y + w->view_h) >> 4; cy++)
        for (int cx = w->x >> 4; cx < (w->x + w->view_w) >> 4; cx++) {
            const int cell = cy * w->cells_w + cx, wet = s.bed[cell].is && s.bed[cell].wet, from = s.bed[cell].from;
            /* The window over the room moves, and what an older one left here is no pipe's. */
            for (int k = 0; need[cell] && k < kCell; k++) memset(&own->argb[(size_t)(cy * kCell + k - w->y) * (size_t)w->view_w + (size_t)(cx * kCell - w->x)], 0, kCell * sizeof *own->argb);
            if (!(s.layer[cell] || s.bed[cell].basin || s.bed[cell].out) || !(need[cell] || (seen[cell] && ((wet && w->water) || s.bed[cell].falls)))) continue;
            for (int k = 0; k < kCell * kCell; k++) {
                const int x = cx * kCell + (k & 15), y = cy * kCell + (k >> 4), node = s.node[y / kM3dNode * w->nodes_w + x / kM3dNode];
                if (!node && (from < 0 || !need[cell])) continue;
                const size_t o = (size_t)(y - w->y) * (size_t)w->view_w + (size_t)(x - w->x);
                uint32_t *under = &m->texture[0].argb[o], *over = &m->texture[1].argb[o], *dot = &own->argb[o], fill = *under;
                if (from >= 0) {
                    const int dot2 = M3dWorldDot(vram, tiles2, w->bg2[from], x, y);      /* a wall may be on either sheet, and before it on the upper one lies something else */
                    fill = Colour(c, dot2 || !s.bed[cell].out ? dot2 : M3dWorldDot(vram, tiles1, w->bg1[from], x, y));
                }
                if (s.bed[cell].out && !wet) {
                    const int dot1 = s.bed[cell].falls || s.bed[cell].behind ? 0 : M3dWorldDot(vram, tiles1, w->bg1[cell], x, y);
                    *dot = M3dAs(Colour(c, dot1 ? dot1 : s.bed[cell].whole && !s.bed[cell].behind ? 0 : M3dWorldDot(vram, tiles2, w->bg2[cell], x, y)), kM3dIsGround);
                    if (s.bed[cell].whole && !s.bed[cell].behind && !dot1) *dot = 0;
                    if (need[cell]) *over = 0, *under = fill;
                    continue;
                }
                if (!node) { *under = M3dAs(fill, kM3dIsGround); continue; }
                /* As the game has it: for the rest of the room some of its dark dots are a shadow, and gone from here. */
                const int front = (w->bg2[cell] & kFront) && !(w->bg1[cell] & kFront) && M3dWorldDot(vram, tiles2, w->bg2[cell], x, y);
                const int own1 = s.layer[cell] == 1 && !front ? M3dWorldDot(vram, tiles1, w->bg1[cell], x, y) : 0;
                if (node == kM3dBasin) {
                    const int one = M3dWorldDot(vram, tiles1, w->bg1[cell], x, y), two = M3dWorldDot(vram, tiles2, w->bg2[cell], x, y);
                    /* The falling water shines through the sheet before it. */
                    const uint16_t v = one && front && c->cgadsub & 3 ? M3dThrough(c, 2, c->cgram[two & 127], c->cgram[one & 127], 1) : c->cgram[(one && !front ? one : two) & 127];
                    *dot = (one && !front) || M3dBasinAt((float)x + 0.5f, (float)y + 0.5f) ? M3dAs(Shown(c, v), kM3dIsGround) : 0;
                    if (need[cell]) *over = 0, *under = fill;
                    continue;
                }
                if (s.bed[cell].whole) *dot = own1 ? M3dAs(Colour(c, own1), kM3dIsGround) : 0;
                else if (need[cell] && !own1 && s.bed[cell].behind) *dot = M3dAs(Colour(c, M3dWorldDot(vram, tiles2, w->bg2[cell], x, y)), kM3dIsGround);      /* the whole pipe below this one's flange */
                else if (need[cell]) *dot = M3dAs(own1 ? Colour(c, own1) : node == kM3dPipeOver && !wet && (w->bg2[cell] & 7 << 10) != s.metal ? 0 : *under, kM3dIsGround);      /* the sides of a mouth are on BG2 */
                /* The moving water is painted anew every frame, over what we left there. */
                else if (own1 == 0 && *under != fill) *dot = M3dAs(*under, kM3dIsGround);
                /* A flange painted on the top of the block before it: the stone goes on there. */
                if (node == kM3dPipeUnder && w->low[y / kM3dNode * w->nodes_w + x / kM3dNode] > w->level[y / kM3dNode * w->nodes_w + x / kM3dNode] + kDrop) {
                    if (need[cell] && y + kFlange < w->h) *under = Colour(c, M3dWorldDot(vram, tiles2, w->bg2[((y + kFlange) >> 4) * w->cells_w + cx], x, y + kFlange));
                    continue;
                }
                if (s.layer[cell] == 1) *over = 0;
                *under = node == kM3dPipeOver ? fill : *dot ? *dot : *under;
            }
        }
}

/* ---- its body ---- */

/* water: from its middle to its edge, of the half width; 0: dry; past: drawn once more so far past the room's edge, dim, its paint turned round (back) so that it goes on; into: it goes on
 * that way inside a whole pipe, which begins at `mouth`. */
typedef struct Piece { const M3dWorld *w; M3dModel *m; const Bed *b; int c; float x, row, water, past_x, past_z, dim, mouth, wall; int into, back; } Piece;

static float Folded(float t, float width) { const float r = fmodf(t, 2 * width); return r < width ? r : 2 * width - r; }

/* Where the paint of the trough's inside lies, in dots of the square. The game shows of a pipe that goes east the northern half, and the southern one behind its
 * flange never: that has the northern one's, mirrored. */
static void Inside(const Piece *p, float x, float z, float deep, int north, int bare, float *u, float *v)
{
    const float dx = x - kMidX, dz = z - kMidZ, side = fabsf(dx), way = fabsf(dz), wx = p->water * kHalfX, wz = p->water * kHalfZ;
    *u = x, *v = z;
    if (deep <= 0) {      /* the flange */
        *u = M3dClamp(x, 1.5f, kWide - 2);
        if (z < kFlange && !(p->b->arms & kNorth)) *v = fmaxf(z, 3);
        else if (bare && z >= kMidZ + kHalfZ - 0.01f && z <= kSouthEdge + 0.01f) *v = kFlange - (z - kMidZ - kHalfZ);
        return;
    }
    if (p->water > 0 && deep >= kFull - 0.01f) {      /* the water: drawn a cell wide */
        const float in_x = side <= wx ? side / wx * 7.9f : 8 + (side - wx) / (kMidX - wx) * kCell, half = dz < 0 ? kMidZ : kWide - kMidZ, in_z = way <= wz ? way / wz * 7.9f : 8 + (way - wz) / (half - wz) * kCell;
        const int along = Straight(p->b->arms);
        if (along != 2) *u = kMidX + (dx < 0 ? -in_x : in_x);
        if (along != 1) *v = kMidX + (dz < 0 ? -in_z : in_z);
        return;
    }
    if (north) { if (p->water > 0) { const float in = 8 + 8 * M3dClamp((kHalfX - side) / (kHalfX - wx), 0, 0.99f); *u = dx < 0 ? in : kWide - in; } return; }
    if (p->water > 0) *v = 8 + 8 * M3dClamp((kHalfZ - way) / (kHalfZ - wz), 0, 0.99f);
    else *v = fminf((dz < 0 ? z : 2 * kMidZ - z) + deep, 2 * kCell - 0.1f);
}

/* How much light is left so far inside a whole pipe. One looks two dozen dots in, then the vault hides the rest. */
static float Dusk(float in) { return in <= 0 ? 1 : fmaxf(0.1f, 1 - 0.9f * M3dSmoothstep(in / 32)); }

/* The inside of a whole pipe: as wide as the trough that goes on in it, and its metal is as thick at the flange as the ring is drawn. */
#define kInX 13.0f
#define kInZ 14.0f

/* One that comes out of a wall has no room for its inside: the wall stands close behind its ring. So what lies deeper is pushed towards the eye, onto a plane before the wall, and looks
 * the same from there: a dot nearer, a dot higher. What the vault hides ends at the vault. up: over the flange; side: from its middle. */
static void BeforeWall(float wall, float side, float *up, float *z)
{
    enum { kBefore = 4 };
    const float beyond = wall > 0 ? wall + kBefore - *z : 0, part = side / kHalfX;
    if (beyond <= 0) return;
    *up = fminf(*up + beyond, kInX * sqrtf(fmaxf(0, 1 - part * part))), *z = wall + kBefore - 0.01f * beyond;
}

static M3dVertex At(const Piece *p, float x, float z, float deep, float u, float v, float light)
{
    const M3dWorld *w = p->w;
    const int south = p->c + w->cells_w, north = p->into & (kNorth | kSouth);
    if (p->b->below || (v >= 2 * kCell && south < w->cells_w * w->cells_h && s.bed[south].below)) v -= kCell;
    if (p->back) { if (north) v = kWide - v; else u = kWide - u; }
    if (deep > 0 && p->row + v < p->b->clean) v = p->b->clean - p->row + Folded(p->b->clean - p->row - v, p->b->clean % kCell ? kCell / 2 : kCell);
    const float here = north ? p->row + z + p->past_z : p->x + x + p->past_x;
    if (p->into) light *= Dusk(p->into == kNorth || p->into == kWest ? p->mouth - here : here - p->mouth);
    float up = -deep, at = p->row + z + p->past_z + p->b->h;
    BeforeWall(p->wall, x - kMidX, &up, &at);
    return (M3dVertex){ p->x + x + p->past_x, p->b->h + up, at, M3dClamp(p->x + u, 0, (float)w->w), M3dClamp(p->row + v, 0, (float)w->h), light * (1 - p->dim) };
}

static void Corner3(const Piece *p, const float x[3], const float z[3], int below)
{
    const float mx = (x[0] + x[1] + x[2]) / 3, mz = (z[0] + z[1] + z[2]) / 3, more = below ? kThick : 0;
    const int east = mx > kMidX, south = mz > kMidZ, arms = p->b->arms;
    int north, no;
    const float mid = Depth(arms, mx - kMidX, mz - kMidZ, east, south, more, &north);
    const int cw = p->w->cells_w, at = p->c + cw + (int)(mx / kCell) - 1, bare = at >= cw * p->w->cells_h || !s.layer[at];
    M3dVertex q[3];
    for (int k = 0; k < 3; k++) {
        float deep = Depth(arms, x[k] - kMidX, z[k] - kMidZ, east, south, more, &no), u, v, light = 1;
        if (!below) {
            if (p->water > 0) deep = fminf(deep, kFull);
            Inside(p, x[k], z[k], mid <= 0 ? 0 : p->water > 0 && mid >= kFull ? kFull : fminf(fmaxf(deep, 0.01f), p->water > 0 ? kFull - 0.02f : kDeep), north, bare, &u, &v);
        } else {      /* nobody painted it from below: the metal of its wall, darker the further it turns away */
            const float in = kFlange + 0.5f + Folded(deep + (north ? kHalfX + more - fabsf(x[k] - kMidX) : kHalfZ + more - fabsf(z[k] - kMidZ)), 7);
            deep = fmaxf(deep, kThick), u = north ? in : x[k], v = north ? z[k] : in, light = 0.60f - 0.34f * deep / (kDeep + more);
        }
        q[k] = At(p, x[k], z[k], deep, u, v, light);
    }
    M3dTriangle(p->m, q[0], q[1], q[2]);
}

/* The lines across one half of a pipe, from its middle outwards, in parts of the half width. */
static int Lines(const Piece *p, int below, float half, float lo, float hi, float *out)
{
    static const float kDry[5] = { 0.309f, 0.588f, 0.809f, 0.951f, 1 };
    const float wet[4] = { p->water, 0.87f, 0.97f, 1 }, *part = p->water > 0 && !below ? wet : kDry;
    const int parts = p->water > 0 && !below ? 4 : 5;
    float all[16];
    int n = 0, k = 0;
    for (int i = parts - 1; i >= 0; i--) all[n++] = -part[i] * half;
    all[n++] = 0;
    for (int i = 0; i < parts; i++) all[n++] = part[i] * half;
    out[k++] = lo;
    for (int i = 0; i < n; i++) if (all[i] > lo + 0.01f && all[i] < hi - 0.01f) out[k++] = all[i];
    out[k++] = hi;
    return k;
}

static void Surface(const Piece *p, const Place *r, int below)
{
    float x[24], z[24];
    const float more = below ? kThick : 0;
    const int along = Straight(p->b->arms), nx = along == 2 ? 2 : Lines(p, below, kHalfX + more, r->x0 - kMidX, r->x1 - kMidX, x);
    int nz = along == 1 ? 2 : Lines(p, below, kHalfZ + more, r->z0 - kMidZ, kSouthEdge - kMidZ, z);
    if (along == 2) x[0] = r->x0 - kMidX, x[1] = r->x1 - kMidX;
    if (along == 1) z[0] = r->z0 - kMidZ, z[1] = r->z1 - kMidZ;
    if (along == 1 && p->b->clean) z[2] = z[1], z[1] = (z[0] + z[1]) / 2, nz = 3;      /* where its paint turns round */
    if (!along && r->z1 > kSouthEdge) z[nz++] = r->z1 - kMidZ;
    for (int j = 0; j + 1 < nz; j++)
        for (int i = 0; i + 1 < nx; i++) {
            const float a = x[i] + kMidX, b = x[i + 1] + kMidX, c = z[j] + kMidZ, d = z[j + 1] + kMidZ;
            /* Where two troughs meet the crease runs from the middle to the corner: the triangles share it. */
            if ((x[i] + x[i + 1] > 0) == (z[j] + z[j + 1] > 0)) Corner3(p, (float[3]){ a, b, b }, (float[3]){ c, c, d }, below), Corner3(p, (float[3]){ a, b, a }, (float[3]){ c, d, d }, below);
            else Corner3(p, (float[3]){ a, b, a }, (float[3]){ c, c, d }, below), Corner3(p, (float[3]){ b, b, a }, (float[3]){ c, d, d }, below);
        }
}

/* The flange's outer edge, as thick as the metal; of one in the floor down into the ground, which may lie a little lower there. */
static void Edge(const Piece *p, float xa, float za, float xb, float zb, float u, float v)
{
    const float ua = xa == xb ? u : xa, ub = xa == xb ? u : xb, va = xa == xb ? za : v, vb = xa == xb ? zb : v;
    const float thick = p->b->high ? kThick : kDeep;
    M3dQuad(p->m, At(p, xa, za, 0, ua, va, 0.85f), At(p, xb, zb, 0, ub, vb, 0.85f), At(p, xb, zb, thick, ub, vb, 0.6f), At(p, xa, za, thick, ua, va, 0.6f));
}

static void Edges(const Piece *p, const Place *r)
{
    const int arms = p->b->arms;
    if (!(arms & kNorth)) Edge(p, r->x0, 0, r->x1, 0, 0, 5);
    if (!(arms & kSouth)) Edge(p, r->x0, kSouthEdge, r->x1, kSouthEdge, 0, 5);
    for (int side = 0; side < 2; side++) {
        const float x = side ? kWide : 0, from = arms & (side ? kEast : kWest) ? kSouthEdge : r->z0;
        if (Straight(arms) != 2 && from < r->z1) Edge(p, x, from, x, r->z1, side ? kWide - 4 : 4, 0);
    }
}

/* The ground's net ends a node before a pipe that lies in the floor: a strip of nothing. The floor goes on up to the flange, in its own paint, from as high as it lies there. */
static float Beyond(const Piece *p, float x, float z)
{
    enum { kSmall = 6 };      /* more is a wall, which closes itself */
    const int nx = (int)(p->x + x) >> 2, nz = (int)(p->row + z) >> 2;
    if (nx < 0 || nz < 0 || nx >= p->w->nodes_w || nz >= p->w->nodes_h) return p->b->h;
    const float low = p->w->low[nz * p->w->nodes_w + nx];
    return fabsf(low - p->b->h) <= kSmall ? low : p->b->h;
}
/* outer: the side on which the floor lies. */
static void Strip(const Piece *p, float xa, float za, float xb, float zb, int outer)
{
    enum { kStep = 4 };
    const int along = outer == kNorth || outer == kSouth;
    const float from = along ? xa : za, to = along ? xb : zb;
    if (xb <= xa || zb <= za) return;
    for (float at = from; at < to; at += kStep) {
        const float next = fminf(at + kStep, to), x[2] = { along ? at : xa, along ? next : xb }, z[2] = { along ? za : at, along ? zb : next };
        M3dVertex q[4];
        for (int k = 0; k < 4; k++) {
            const int east = k == 1 || k == 2, south = k > 1, out = along ? south == (outer == kSouth) : east == (outer == kEast);
            const float mid = (at + next) / 2, y = out ? Beyond(p, along ? mid : outer == kEast ? xb + 1 : xa - 1, along ? outer == kSouth ? zb + 1 : za - 1 : mid) : p->b->h - 0.05f;
            q[k] = (M3dVertex){ p->x + x[east], y, p->row + z[south] + y, p->x + x[east], p->row + z[south], 1 };
        }
        M3dQuad(p->m, q[0], q[1], q[2], q[3]);
    }
}
static void Margins(const Piece *p, const Place *r, int ends)
{
    enum { kOn = 4 };
    const int arms = p->b->arms;
    if (!(arms & kNorth)) Strip(p, r->x0, -kOn, r->x1, 0, kNorth);
    if (!(arms & kSouth)) Strip(p, r->x0, kSouthEdge, r->x1, kSouthEdge + kOn, kSouth);
    for (int side = 0; side < 2; side++) {
        const float from = arms & (side ? kEast : kWest) ? kSouthEdge : r->z0;
        if (Straight(arms) != 2) Strip(p, side ? kWide : -kOn, from, side ? kWide + kOn : 0, r->z1, side ? kEast : kWest);
    }
    if (ends & kNorth) Strip(p, 0, kCell - kOn, kWide, kCell, kNorth);
    if (ends & kSouth) Strip(p, 0, 2 * kCell, kWide, 2 * kCell + kOn, kSouth);
    if (ends & kWest) Strip(p, kCell - kOn, 0, kCell, kSouthEdge, kWest);
    if (ends & kEast) Strip(p, 2 * kCell, 0, 2 * kCell + kOn, kSouthEdge, kEast);
}

/* An open end: one sees how thin it is, and where water runs in it, that. In the floor its mouth is dark. */
static void End(const Piece *p, int way)
{
    const int along = way == kNorth || way == kSouth, first = way == kNorth || way == kWest;
    const float half = along ? kHalfX : kHalfZ, mid = along ? kMidX : kMidZ, at = first ? kCell : 2 * kCell;
    float t[24];
    const Piece dry = { .w = p->w, .m = p->m, .b = p->b, .c = p->c, .x = p->x, .row = p->row };
    const int n = Lines(&dry, 0, half, -half, half, t);
    for (int i = 0; i + 1 < n; i++) {
        M3dVertex in[2], out[2], up[2];
        for (int k = 0; k < 2; k++) {
            const float o = t[i + k], deep = Round(fabsf(o) / half, kDeep), below = fmaxf(kThick, Round(fabsf(o) / (half + kThick), kDeep + kThick)), x = along ? mid + o : at, z = along ? at : mid + o;
            const float u = along ? 4 : first ? at + 1 : at - 1, v = along ? (first ? at + 1 : at - 1) : 5, level = p->b->high ? fminf(deep, kFull) : 0;
            const float wu = along ? kMidX + o / half * 7 : u, wv = along ? v : kMidX + o / half * 7;
            in[k] = At(p, x, z, deep, u, v, 0.8f), out[k] = At(p, x, z, below, u, v, 0.6f);
            up[k] = At(p, x, z, level, p->b->high ? wu : u, p->b->high ? wv : v, p->b->high ? 0.8f : 0.1f);
            if (!p->b->high) in[k].light = 0.1f;
            /* In the floor its water runs out over the edge. */
            if (!p->b->high && p->b->wet) up[k] = At(p, x, z, 0, wu, wv, 1), in[k] = At(p, x, z, deep, wu, wv, 1);
        }
        if (p->b->high) M3dQuad(p->m, in[0], in[1], out[1], out[0]);
        if (p->b->wet || !p->b->high) M3dQuad(p->m, up[0], up[1], in[1], in[0]);
    }
}

/* Where the paint of a whole pipe lies along it. Past the room's edge its own last dots there and back, never those of the half pipe it came from. */
static float Along(const Tube *t, float v)
{
    enum { kRing = 18 };
    if (v < 0) return Folded(-v, fmaxf(4, t->b - kRing));
    return v < t->edge ? v : t->edge - 0.5f - Folded(v - t->edge, fmaxf(4, t->edge - t->a - kRing));
}

/* From one end of it to where it goes through another one, or on from there. mid: the middle of the pipe it goes through, at either end, or 0. */
typedef struct Stretch { float a, b, mid[2]; } Stretch;
static Stretch Part(const Tube *t, int k)
{
    const float mid = t->north ? kMidZ : kMidX;
    return (Stretch){ k ? t->cut[k - 1][1] : t->a, k < t->cuts ? t->cut[k][0] : t->b, { k ? t->cut[k - 1][0] + mid : 0, k < t->cuts ? t->cut[k][0] + mid : 0 } };
}

/* Where it ends at the one it goes through. Its upper half stands higher than that one's flange: cut off straight it would lie over the water south of it, and north of it show a hole.
 * So it is cut along the line on which one looks past the edge of the flange: seen from there it goes straight on below it, as in the game's picture, wherever the camera is. Its
 * lower half ends at the round outside of the trough. */
static float CutAt(const Tube *t, float edge, float mid, float angle)
{
    const float up = sinf(angle);
    if (up < -0.01f) return mid + (edge < mid ? -1 : 1) * ((t->north ? kHalfZ : kHalfX) + kThick) * fabsf(cosf(angle));
    const float over = fmaxf(60, s.eye.y - t->h), aside = !s.eye.known ? t->north : M3dClamp((t->north ? s.eye.z - t->h - edge : s.eye.x - edge) / over, -2, 2);
    return edge + aside * up * kUp;
}

/* A point of it, `part` of the way along a stretch. angle: 0 its eastern or southern flange, a half turn over the top the other one, more: from below. covered: the pipe beside it is
 * painted over it here (Twin), so what is missing is what lies above it once more, in the shade as the lower half of the others is. */
static M3dVertex Skin(const Tube *t, const Stretch *r, float part, float angle, int covered)
{
    const float side = cosf(angle), up = sinf(angle), from = r->mid[0] ? CutAt(t, r->a, r->mid[0], angle) : r->a, to = r->mid[1] ? CutAt(t, r->b, r->mid[1], angle) : r->b, at = from + (to - from) * part;
    const int over = up > -0.01f;
    const float light = (over ? 1 : 0.6f + 0.34f * up) * (1 - fmaxf(0, fmaxf(-at, at - t->edge)) / kPast);
    const float half = over ? t->north ? kWholeX : kWholeZ : (t->north ? kHalfX : kHalfZ) + kThick, y = t->h + up * (over ? kUp : kDeep + kThick);
    /* Its paint goes from edge to edge, however far the cut leans. South of the other one the game paints that one's front first. */
    enum { kFront = 8, kMiddle = 14 };
    const float shift = over && t->north ? up * kHalfX : 0, first = r->mid[0] ? r->a + (t->north ? kFront : 0) + 0.5f : r->a - shift, last = r->mid[1] ? r->b - 0.5f : r->b - (r->b == t->b ? t->out : 0) - shift;
    const float along = Along(t, first + (last - first) * part);
    if (t->north) return (M3dVertex){ t->x + kMidX + half * side, y, at + t->h, t->x + kMidX + 22.4f * side, along, light };
    /* Drawn from its side: its back edge above the flange behind it, below the dark line round the drawing, its front down to the flange before it. */
    const float turn = angle * 4 / 3.14159265f;
    float v = !over ? 31.5f - 7 * -up : turn < 3 ? 31.5f - 44 * turn / 3 : -12.5f + 13 * (turn - 3);
    const float hidden = covered ? fmaxf(0, v - kMiddle) : 0;
    if (covered) v = kMiddle - hidden * 0.7f;
    return (M3dVertex){ at, y, t->row + kMidZ + half * side + t->h, along, t->row + v, light * (1 - 0.38f * fminf(1, hidden / 7) - 0.015f * hidden) };
}

static void Whole(M3dModel *m, const Tube *t)
{
    enum { kRound = 20, kStep = 6, kHidden = 3 /* so many of its twenty strips the other one's drawing covers, and all below */ };
    const float kTurn = 2 * 3.14159265f;
    for (int c = 0; c <= t->cuts; c++) {
        const Stretch r = Part(t, c);
        const int n = (int)ceilf((r.b - r.a) / kStep);
        for (int i = 0; i < n; i++) {
            const float a = (float)i / (float)n, b = (float)(i + 1) / (float)n, mid = r.a + (r.b - r.a) * (a + b) / 2;
            for (int k = 0; k < kRound; k++) {
                const int covered = mid > t->by[1].from && mid < t->by[1].to && (k < kHidden || k >= kRound / 2);
                M3dQuad(m, Skin(t, &r, a, kTurn * (float)k / kRound, covered), Skin(t, &r, b, kTurn * (float)k / kRound, covered), Skin(t, &r, b, kTurn * (float)(k + 1) / kRound, covered), Skin(t, &r, a, kTurn * (float)(k + 1) / kRound, covered));
            }
            /* The flange the two halves are screwed together with. Where another pipe touches it there is none. */
            for (int side = 0; side < 2; side++) {
                if (mid > t->by[side].from && mid < t->by[side].to) continue;
                const float in = t->north ? kHalfX : kHalfZ, out = t->north || !side ? t->north ? kMidX : kMidZ : kSouthEdge - kMidZ + 1.5f, way = side ? 1 : -1;
                for (int low = 0; low < 2; low++) {
                    M3dVertex q[4];
                    for (int k = 0; k < 4; k++) {
                        const float at = r.a + (r.b - r.a) * (k & 1 ? b : a), o = way * (k & 2 ? out : in), y = t->h - (low ? kThick : 0), paint = Along(t, at);
                        q[k] = t->north ? (M3dVertex){ t->x + kMidX + o, y, at + t->h, t->x + (side ? 46 : 2), paint, low ? 0.35f : 0.8f }
                                        : (M3dVertex){ at, y, t->row + kMidZ + o + t->h, paint, t->row + (k & 2 ? 37.5f : 33), low ? 0.35f : 1 };
                    }
                    M3dQuad(m, q[0], q[1], q[3], q[2]);
                }
            }
        }
    }
}

void M3dGuttersAim(M3dModel *m, const M3dCamera *c)
{
    const int end = m->vertices, count = m->meshes ? m->mesh[m->meshes - 1].count : 0, now = m->now;
    if (!s.any || c->distance <= 0 || !end) return;
    s.eye.known = 1, s.eye.x = c->x, s.eye.y = c->level + c->distance / 2, s.eye.z = c->z + s.eye.y;
    for (int k = 0; k < s.tubes; k++) {
        const Tube *t = &s.tube[k];
        if (!t->cuts || t->first < 0 || t->first >= end) continue;
        m->vertices = t->first, m->now = m->part[t->first / 3];
        Whole(m, t);
    }
    m->vertices = end, m->mesh[m->meshes - 1].count = count, m->now = (uint8_t)now;
}

/* The ring at its open end. */
static void Ring(M3dModel *m, const Tube *t, float at)
{
    enum { kRound = 10 };
    const float kHalfTurn = 3.14159265f, wide = t->north ? kWholeX : kWholeZ, mid = t->north ? t->x + kMidX : t->row + kMidZ, in = at == t->a ? 1.0f : -1.0f;
    M3dVertex ring[2][kRound + 1];
    for (int k = 0; k <= kRound; k++) {
        const float side = cosf(kHalfTurn * (float)k / kRound), up = fmaxf(0, sinf(kHalfTurn * (float)k / kRound));
        for (int r = 0; r < 2; r++) {
            const float o = side * (r ? t->north ? kHalfX : kHalfZ : wide), y = up * (r ? t->north ? kInX : kInZ : kUp);
            ring[r][k] = t->north ? (M3dVertex){ mid + o, t->h + y, at + t->h, mid + o * 22.4f / wide, at - t->out - y * kHalfX / kUp, 1 } : (M3dVertex){ at, t->h + y, mid + o + t->h, at + in, t->row + (r == 0 ? 6 : 10), 0.8f };
        }
    }
    for (int k = 0; k < kRound; k++) M3dQuad(m, ring[0][k], ring[0][k + 1], ring[1][k + 1], ring[1][k]);
}

/* It is hollow: behind its ring the trough goes on with its water, a vault over it, less and less lit, and only where nobody looks any more it is dark. p: the half pipe's last piece before it. */
static void Hollow(const Piece *p, const Tube *t, int second)
{
    enum { kRound = 20, kFar = 48, kStep = 8 };
    const float bu = (float)p->w->x + kM3dPipeDark / 2, bv = (float)(p->w->y + p->w->view_h) + kM3dPipeDark / 2, kTurn = 2 * 3.14159265f;
    const float end = second ? t->b : t->a, way = second ? -1 : 1, to = t->cuts ? second ? t->cut[t->cuts - 1][1] : t->cut[0][0] : t->mouth == 3 ? (t->a + t->b) / 2 : second ? t->a : t->b, all = fabsf(to - end), far = fminf(kFar, all);
    /* What it goes through may cut its shell off on a slant (CutAt): the inside ends below that. */
    const float slant = !t->cuts ? 0 : t->north ? second ? 1.6f : 0 : 1;
    const float half = t->north ? kHalfX : kHalfZ, tall = t->north ? kInX : kInZ, mid = t->north ? t->x + kMidX : t->row + kMidZ;
    Bed bed = *p->b;
    bed.arms = t->north ? kNorth | kSouth : kEast | kWest, bed.below = 0;
    Piece in = *p;
    const Place r = Reach(bed.arms);
    in.b = &bed;
    for (int n = 1; (float)((n - 1) * kCell) < far; n++) {
        in.past_x = t->north ? 0 : way * (float)(n * kCell), in.past_z = t->north ? way * (float)(n * kCell) : 0, in.back = n & 1;
        Surface(&in, &r, 0);
    }
    const float clean = t->north ? fmaxf(p->row + kCell, bed.clean) + 1 : p->x + kCell + 1;
    for (float d = 0; d < far; d += kStep)
        for (int k = 0; k < kRound / 2; k++) {
            M3dVertex q[4];
            for (int i = 0; i < 4; i++) {
                const float angle = kTurn * (float)(k + (i == 1 || i == 2)) / kRound, up = fmaxf(0, sinf(angle)), side = cosf(angle), deep = fminf(fminf(far, all - up * kUp * slant), d + (i > 1 ? kStep : 0)), at = end + way * deep, along = clean + Folded(deep, kCell - 2), light = Dusk(deep + fabsf(p->mouth - end)) * (1 - 0.3f * up);
                float high = up * tall, z = at + t->h;
                BeforeWall(in.wall, side * half, &high, &z);
                q[i] = t->north ? (M3dVertex){ mid + side * half, t->h + high, z, t->x + (side < 0 ? 8 + 7.9f * up : kWide - 8 - 7.9f * up), along, light }
                                : (M3dVertex){ at, t->h + up * tall, mid + side * half + t->h, along, t->row + 8 + 7.9f * up, light };
            }
            M3dQuad(p->m, q[0], q[1], q[2], q[3]);
        }
    M3dVertex dark[3];
    for (int k = 0; k < kRound; k++) {
        for (int i = 0; i < 3; i++) {
            const float angle = kTurn * (float)(k + i) / kRound, side = i < 2 ? cosf(angle) * half : 0, up = i < 2 ? sinf(angle) : 0, y = t->h + up * (up > 0 ? tall : kDeep), at = end + way * fminf(far, all - fmaxf(0, up) * kUp * slant);
            float high = y - t->h, z = at + t->h;
            BeforeWall(in.wall, side, &high, &z);
            dark[i] = t->north ? (M3dVertex){ mid + side, t->h + high, z, bu, bv, 1 } : (M3dVertex){ at, y, mid + side + t->h, bu, bv, 1 };
        }
        M3dTriangle(p->m, dark[0], dark[1], dark[2]);
    }
}

/* Beyond this end the rock or the wall begins, higher than its flange. */
static int IntoWall(const M3dWorld *w, int c, int k)
{
    enum { kHigher = 10 };
    const int o = Beside(w->cells_w, w->cells_h, c, k), up = o < 0 ? 0 : (int)s.bed[c].h / kM3dNode;
    if (o < 0 || s.bed[c].out || s.bed[o].basin || s.bed[o].whole) return 0;
    const int x = o % w->cells_w * 4 + (k == 1 ? 3 : k == 3 ? 0 : 2), z = o / w->cells_w * 4 + (k == 2 ? 3 : k == 0 ? 0 : 2) + up;
    return z < w->nodes_h && w->top[z * w->nodes_w + x] > s.bed[c].h + kHigher;
}

void M3dGuttersModel(const M3dWorld *w, M3dModel *m, int texture)
{
    enum { kPours = 10 /* so much earlier it is dark in one that pours out of a wall: the game shows its water before black, and paints nothing else of its inside */ };
    const int cw = w->cells_w, ch = w->cells_h;
    if (!s.any || w->flat) return;
    M3dBeginMesh(m, texture, 0);
    if (m->failed) return;
    m->now = kM3dBone, m->mesh[m->meshes - 1].lit = 1, s.eye.known = 0;
    for (int k = 0; k < s.tubes; k++) {
        Tube *t = &s.tube[k];
        t->first = -1;
        if (t->x1 <= w->x || t->y1 <= w->y || t->x0 >= w->x + w->view_w || t->y0 >= w->y + w->view_h) continue;
        t->first = m->vertices;
        Whole(m, t);
        if (t->mouth & 1) Ring(m, t, t->a);
        if (t->mouth & 2) Ring(m, t, t->b);
    }
    for (int c = 0; c < cw * ch; c++) {
        const Bed *b = &s.bed[c];
        const int x = (c % cw - 1) * kCell, y = (c / cw - 1) * kCell;
        if (!b->is || Covered(cw, ch, c) || x + kWide <= w->x || y + kWide <= w->y || x >= w->x + w->view_w || y >= w->y + w->view_h) continue;
        Piece p = { .w = w, .m = m, .b = b, .c = c, .x = (float)x, .row = (float)y, .water = b->wet ? sqrtf(1 - kFull * kFull / (kDeep * kDeep)) : 0 };
        const Place r = Reach(b->arms);
        const Tube *whole = NULL;
        for (int k = 0; b->open && k < s.tubes; k++) for (int n = 0; n < 2; n++) if (s.tube[k].mouth & 1 << n && s.tube[k].bed[n] == c)
            whole = &s.tube[k], p.mouth = n ? whole->b : whole->a, p.into = whole->north ? n ? kNorth : kSouth : n ? kWest : kEast, p.wall = whole->out > 0 ? b->wall : 0;
        const int second = whole && p.mouth == whole->b;
        if (p.wall > 0 && b->wet) p.mouth += kPours;
        if (whole) Hollow(&p, whole, second);
        /* It goes on past the room's edge for as long as the ground does. */
        int out = -1;
        for (int k = 0; k < 4; k++) if (b->open & 1 << k && Beside(cw, ch, c, k) < 0) out = k;
        for (int k = 0; k <= (out >= 0 ? kPast / kCell : 0); k++) {
            p.past_x = (float)(((out == 1) - (out == 3)) * k * kCell), p.past_z = (float)(((out == 2) - (out == 0)) * k * kCell), p.dim = (float)(k * kCell) / (kPast + kCell);
            Surface(&p, &r, 0);
            if (b->high) Surface(&p, &r, 1);
            Edges(&p, &r);
        }
        p.past_x = p.past_z = p.dim = 0;
        for (int k = 0; k < 4; k++) if (b->open & 1 << k && k != out) {
            const int on = Beside(cw, ch, c, k);
            if (on >= 0 && s.bed[on].whole) continue;      /* a whole pipe goes on: its mouth is there */
            if (!IntoWall(w, c, k)) { End(&p, 1 << k); continue; }
            /* It goes on into the wall, and into the dark. */
            for (int n = 1; n < 3; n++) p.past_x = (float)(((k == 1) - (k == 3)) * n * kCell), p.past_z = (float)(((k == 2) - (k == 0)) * n * kCell), p.dim = n == 1 ? 0.5f : 0.95f, Surface(&p, &r, 0);
            p.past_x = p.past_z = p.dim = 0;
        }
    }
    M3dPipeEnd e;
    for (int at = 0; (at = M3dGutterEnd(w, at, &e)) != 0;) if (e.wet && e.dz > 0 && s.bed[(at - 1) / 4].out) M3dPipeFall(m, &e, w->low[((at - 1) / 4 / cw + 4) * 4 * w->nodes_w - w->nodes_w + (int)e.x / kM3dNode]);
    M3dBasinsModel(w, m);
    M3dBeginMesh(m, 0, 0);
    for (int c = 0; c < cw * ch; c++) {
        const Bed *b = &s.bed[c];
        const int x = (c % cw - 1) * kCell, y = (c / cw - 1) * kCell;
        if (!b->is || b->high || Covered(cw, ch, c) || x + kWide <= w->x || y + kWide <= w->y || x >= w->x + w->view_w || y >= w->y + w->view_h) continue;
        const Piece p = { .w = w, .m = m, .b = b, .c = c, .x = (float)x, .row = (float)y };
        const Place r = Reach(b->arms);
        int ends = 0;
        for (int k = 0; k < 4; k++) { const int on = Beside(cw, ch, c, k); if (b->open & 1 << k && on >= 0 && !s.bed[on].whole && !IntoWall(w, c, k)) ends |= 1 << k; }
        Margins(&p, &r, ends);
    }
}
