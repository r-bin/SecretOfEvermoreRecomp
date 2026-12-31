/*
 * 3D maps, plants (docs/renderer/props.md, "Leaves that stand out"): ferns, fans of leaves and weeds that are painted into a thicket or into the ground. In the
 * sheet they were a pattern on a mat, however high the mat rose. So their leaves are taken out and stand over it, arched back as they are drawn; what they covered
 * is filled with whole leaves, or with earth.
 */
#include "soe_maps3d_props.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { kMaxPlants = 512, kMaxMasks = 250, kMost = 3 /* tiles one way */, kStep = 4, kEnds = kMost * 16 / kStep + 1, kEarth = 9 /* in the palette of the leaves they come first, earth and petals from here on */ };

/* `is`: the tiles of each row; one of them, at (ax, ay), says that it is this plant. `gaps`: dots from this colour on lie between its leaves and stay below.
 * It stands on the row `foot` and rises by `rise`. `round`: only what lies in an ellipse is its own, for the leaves behind it have the same colours. `stiff`: dry
 * stalks, that do not bow: an upright cutout whose head leans a little towards us. */
typedef struct Kind { uint8_t layer, cols, rows, ax, ay, gaps, round; float foot, rise; uint32_t is[kMost][6]; uint8_t stiff; } Kind;
static const Kind kKinds[] = {
    { 1, 3, 3, 1, 0, 6, 1, 46, 24, { { 0x88014E26, 0xA8A9E7C2, 0x21FDF2B2 }, { 0xCAFF7658, 0xE1D72FCE, 0x6A2CE012 }, { 0x16A96E18, 0xFE8F4980, 0x58F9A207, 0x12D7B9DB, 0x7EBCB475, 0x5B5629E1 } } },     /* the crown of a great fern */
    { 1, 2, 2, 0, 0, 5, 1, 31, 15, { { 0x170F51D7, 0xA9F3F9F1 }, { 0x9EF1F580, 0x044231F8 } } },                                    /* a fan of light leaves */
    { 1, 2, 2, 0, 1, kEarth, 1, 30, 17, { { 0x2858B2B9, 0x57086AEA, 0xBD4E2FE2, 0x2818F0E5 }, { 0x92A5A29D, 0xFDD3ABAB } } },       /* the dark fern */
    { 0, 2, 2, 0, 0, 16, 0, 31, 20, { { 0x150AE03C, 0x6A03649E }, { 0x8B739D13, 0x5978104B } } },                                   /* a bush of broad leaves */
    { 0, 1, 2, 0, 0, 16, 0, 31, 26, { { 0x575090D4 }, { 0xD10237DA } } },                                                           /* a weed two tiles high */
    { 0, 2, 2, 0, 1, 16, 0, 31, 34, { { 0x2B04349A, 0xE5DFB024 }, { 0x8F435640, 0x976A782F } }, 1 } };                              /* a dry weed: a few stalks with a head of seeds */
enum { kKindsN = sizeof kKinds / sizeof *kKinds, kInFront = kKindsN, kInGround, kOnEarth };
/* Weeds, a tile each: alone on the front layer, painted into the ground, or into a piece of earth on the front layer. */
static const Kind kWeed[3] = { { 0, 1, 1, 0, 0, 16, 0, 15, 13, { { 0 } } }, { 1, 1, 1, 0, 0, kEarth, 0, 15, 13, { { 0 } } }, { 0, 1, 1, 0, 0, kEarth, 0, 15, 13, { { 0 } } } };
static const uint32_t kWeeds[] = { 0x062156AA, 0x23EAF27D, 0x33F5F590, 0x39184F6C, 0x791E9ACD, 0x8C66CBEB, 0x93558498, 0x99F7DAED, 0x9DEAFF12, 0xA176D97B, 0xAD0F45A9, 0xAFE49D84, 0xBE06FC6F,
    0xBE588B07, 0xC3C682C8, 0xD8779006, 0xD9957447, 0xDA1F900E, 0xE07E43A9, 0xE15602DA };

typedef struct Plant { int16_t x, y; uint8_t kind; uint16_t mine; /* a bit per tile */ float rise, ground[kEnds][kEnds]; } Plant;
static Plant s_plant[kMaxPlants];
static struct { uint16_t word, body[16]; uint8_t kind, part; } s_mask[kMaxMasks];
static uint8_t *s_at;            /* per cell: mask + 1 */
static uint16_t *s_below;        /* per cell: the word that goes on below it */
static size_t s_cells;
static int s_plants, s_masks;
static uint8_t s_whole[0x400];   /* per tile of BG2: 1 leaves from edge to edge, 2 anything else without a gap, 3 neither; 0 not asked yet */

static const Kind *KindOf(int kind) { return kind < kKindsN ? &kKinds[kind] : &kWeed[kind - kKindsN]; }

static int Bare(const uint16_t *vram, uint32_t tiles, uint16_t word)
{
    for (int i = 0; i < 256; i++) if (!M3dWorldDot(vram, tiles, word, i & 15, i >> 4)) return 1;
    return 0;
}

static int Whole(const uint16_t *vram, uint32_t tiles, uint16_t word)
{
    uint8_t *is = &s_whole[word & 0x3FF];
    for (int i = 0, leaves = 1; !*is && i < 256; i++) {
        const int dot = M3dWorldDot(vram, tiles, word, i & 15, i >> 4) & 15;
        if (dot >= kEarth) leaves = 0;
        if (!dot) *is = 3; else if (i == 255) *is = leaves ? 1 : 2;
    }
    return *is;
}

/* Of the tiles round a cell that show nothing but leaves (or floor), the one there is most of. -1: none. */
static int Near(const M3dWorld *w, const uint16_t *vram, uint32_t tiles2, int cell, int leaves)
{
    enum { kReach = 4, kMostWords = 24 };
    const int cw = w->cells_w, cx = cell % cw, cy = cell / cw;
    int n = 0, best = -1, most = 0, count[kMostWords], word[kMostWords];
    for (int y = cy - kReach; y <= cy + kReach; y++) for (int x = cx - kReach; x <= cx + kReach; x++) {
        const int c = y * cw + x;
        if (x < 0 || y < 0 || x >= cw || y >= w->cells_h || s_at[c] || w->says[0][c] != (leaves ? kSaysLeaves : kSaysFloor) || w->grass[c]) continue;
        if (Whole(vram, tiles2, w->bg2[c]) != (leaves ? 1 : 2)) continue;
        int k = 0;
        while (k < n && word[k] != w->bg2[c]) k++;
        if (k == kMostWords) continue;
        if (k == n) word[n] = w->bg2[c], count[n++] = 0;
        if (++count[k] > most) most = count[k], best = word[k];
    }
    return best;
}

/* Which dots are its leaves: of nine dots most are. So the single bright dots of what is behind it go, and single gaps close. What is left in crumbs goes too. */
static void Leaves(const Kind *k, const uint8_t *dot, uint8_t *is)
{
    enum { kLeast = 10 };
    const int wide = k->cols * 16, tall = k->rows * 16, n = wide * tall;
    static uint8_t group[kMost * 16 * kMost * 16];
    static int16_t todo[kMost * 16 * kMost * 16];
    for (int i = 0; i < n; i++) {
        const float a = ((float)(i % wide) + 0.5f) * 2 / (float)wide - 1, b = ((float)(i / wide) + 1.5f) * 2 / (float)tall - 1;
        is[i] = dot[i] && dot[i] < k->gaps && (!k->round || a * a + b * b < 1.05f);
    }
    memcpy(group, is, (size_t)n);
    for (int i = 0; k->gaps <= kEarth && i < n; i++) {
        int of9 = 0;
        for (int y = i / wide - 1; y <= i / wide + 1; y++) for (int x = i % wide - 1; x <= i % wide + 1; x++) if (x >= 0 && y >= 0 && x < wide && y < tall) of9 += group[y * wide + x];
        is[i] = dot[i] && dot[i] < kEarth && of9 >= 5;
    }
    memset(group, 0, (size_t)n);
    for (int s = 0; s < n; s++) {
        int end = 1;
        if (!is[s] || group[s]) continue;
        todo[0] = (int16_t)s, group[s] = 1;
        for (int q = 0; q < end; q++)
            for (int y = todo[q] / wide - 1; y <= todo[q] / wide + 1; y++) for (int x = todo[q] % wide - 1; x <= todo[q] % wide + 1; x++)
                if (x >= 0 && y >= 0 && x < wide && y < tall && is[y * wide + x] && !group[y * wide + x]) group[y * wide + x] = 1, todo[end++] = (int16_t)(y * wide + x);
        if (end < kLeast) for (int q = 0; q < end; q++) is[todo[q]] = 0;
    }
}

/* A plant whose upper left tile is this cell. */
static void Grow(const M3dWorld *w, const uint16_t *vram, const uint32_t tiles[2], const uint32_t (*hash)[0x400], const uint8_t *taken, int cell, int kind)
{
    const Kind *k = KindOf(kind);
    const uint16_t *map = k->layer ? w->bg2 : w->bg1;
    const int cw = w->cells_w, wide = k->cols * 16;
    static uint8_t dot[kMost * 16 * kMost * 16], is[kMost * 16 * kMost * 16];
    int mine = 0;
    if (s_plants == kMaxPlants) return;
    for (int q = 0; q < k->cols * k->rows; q++) {
        const int at = cell + q / k->cols * cw + q % k->cols;
        int known = kind >= kKindsN;
        for (int t = 0; t < 6; t++) known |= hash[k->layer][map[at] & 0x3FF] == k->is[q / k->cols][t];
        if (known && !s_at[at] && !taken[at]) mine |= 1 << q;
        for (int i = 0; i < 256; i++) dot[(q / k->cols * 16 + (i >> 4)) * wide + q % k->cols * 16 + (i & 15)] = (uint8_t)(M3dWorldDot(vram, tiles[k->layer], map[at], i & 15, i >> 4) & 15);
    }
    if (kind && mine != (1 << k->cols * k->rows) - 1) return;     /* only of a crown it is worth having a part */
    Leaves(k, dot, is);
    for (int q = 0; q < k->cols * k->rows; q++) {
        const int at = cell + q / k->cols * cw + q % k->cols;
        int m = 0, earth = 0;
        if (!(mine >> q & 1)) continue;
        while (m < s_masks && (s_mask[m].word != map[at] || s_mask[m].kind != kind || s_mask[m].part != q)) m++;
        if (m == kMaxMasks) { mine &= ~(1 << q); continue; }
        if (m == s_masks) {
            memset(&s_mask[m], 0, sizeof *s_mask), s_mask[m].word = map[at], s_mask[m].kind = (uint8_t)kind, s_mask[m].part = (uint8_t)q, s_masks++;
            for (int i = 0; i < 256; i++) if (is[(q / k->cols * 16 + (i >> 4)) * wide + q % k->cols * 16 + (i & 15)]) s_mask[m].body[i >> 4] |= (uint16_t)(1 << (15 - (i & 15)));
        }
        s_at[at] = (uint8_t)(m + 1);
        for (int i = 0; i < 256; i++) earth += dot[(q / k->cols * 16 + (i >> 4)) * wide + q % k->cols * 16 + (i & 15)] >= kEarth;
        s_below[at] = (uint16_t)(k->gaps == kEarth && earth > 8);       /* for now: is it earth */
    }
    s_plant[s_plants].x = (int16_t)(cell % cw * 16), s_plant[s_plants].y = (int16_t)(cell / cw * 16), s_plant[s_plants].kind = (uint8_t)kind, s_plant[s_plants++].mine = (uint16_t)mine;
}

/* A tile of floor in the middle of a thicket, wholly under a rock of the front layer: a slip nobody could see. The rock stands up and shows it. The leaves beside it
 * go on there: their word, else 0xFFFF. */
static uint16_t Lost(const M3dWorld *w, const uint16_t *vram, const uint32_t tiles[2], int c)
{
    const int cw = w->cells_w, x = c % cw, near[4] = { c - 1, c + 1, c + cw, c - cw };
    int round = 0, from = -1;
    if (w->apart || w->says[0][c] != kSaysFloor || !x || x + 1 == cw || c < cw || c + cw >= cw * w->cells_h || Bare(vram, tiles[0], w->bg1[c])) return 0xFFFF;
    for (int k = 3; k >= 0; k--) if (w->says[0][near[k]] == kSaysLeaves) round++, from = near[k];
    if (round < 3) return 0xFFFF;
    w->says[0][c] = kSaysLeaves;
    return w->bg2[from];
}

void M3dPlantsFind(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint8_t *taken)
{
    static uint32_t hash[2][0x400];
    static uint8_t looked[2][0x400];
    const uint32_t tiles[2] = { tiles1, tiles2 };
    const int cw = w->cells_w, cells = cw * w->cells_h;
    s_plants = s_masks = 0;
    if ((size_t)cells > s_cells) {
        free(s_at), free(s_below);
        s_at = malloc((size_t)cells), s_below = malloc((size_t)cells * sizeof *s_below), s_cells = s_at && s_below ? (size_t)cells : 0;
    }
    if (!s_cells) return;
    memset(s_at, 0, (size_t)cells), memset(looked, 0, sizeof looked), memset(s_whole, 0, sizeof s_whole);
    if (w->veil) return;
    for (int c = 0; c < cells; c++)
        for (int k = w->apart; k < 2; k++) {
            const uint16_t word = k ? w->bg2[c] : w->bg1[c], slot = word & 0x3FF;
            if (!looked[k][slot]) looked[k][slot] = 1, hash[k][slot] = M3dGraphicHash(vram, tiles[k], word);
        }
    for (int c = 0; c < cells; c++)
        for (int k = w->apart; k < 2; k++) {
            const uint16_t word = k ? w->bg2[c] : w->bg1[c];
            const uint32_t is = hash[k][word & 0x3FF];
            if (word & 0x8000 || w->says[!k][c] == kSaysNothing) continue;
            for (int f = 0; f < kKindsN; f++) {
                const Kind *p = &kKinds[f];
                const int x = c % cw - (word & 0x4000 ? p->cols - 1 - p->ax : p->ax), y = c / cw - p->ay;
                if (is == p->is[p->ay][0] && k == p->layer && x >= 0 && y >= 0 && x + p->cols <= cw && y + p->rows <= w->cells_h) Grow(w, vram, tiles, hash, taken, y * cw + x, f);
            }
            for (size_t f = 0; f < sizeof kWeeds / sizeof *kWeeds; f++) if (is == kWeeds[f] && !s_at[c]) Grow(w, vram, tiles, hash, taken, c, k ? kInGround : Bare(vram, tiles1, word) ? kInFront : kOnEarth);
        }
    for (int c = 0; c < cells; c++) if (!s_at[c]) s_below[c] = Lost(w, vram, tiles, c);
    for (int c = 0; c < cells; c++) if (s_at[c]) {
        const Kind *k = KindOf(s_mask[s_at[c] - 1].kind);
        s_below[c] = (uint16_t)(k->layer || k->gaps == kEarth ? Near(w, vram, tiles2, c, !s_below[c]) : -1);      /* below what stands alone on the front layer the other one goes on */
    }
}

int M3dPlantAt(int cell) { return s_cells && s_at[cell]; }

int M3dPlantDot(int cell, int x, int y)
{
    if (!s_cells || !s_at[cell]) return 0;
    const int m = s_at[cell] - 1;
    return s_mask[m].body[y & 15] >> (15 - (x & 15)) & 1 ? KindOf(s_mask[m].kind)->layer + 1 : 0;
}

int M3dPlantShades(int cell) { return s_cells && s_at[cell] && s_mask[s_at[cell] - 1].kind < kKindsN && !kKinds[s_mask[s_at[cell] - 1].kind].stiff; }

int M3dWeedAt(int cell) { return s_cells && s_at[cell] && s_mask[s_at[cell] - 1].kind > kInFront; }

int M3dPlantBelow(int cell) { return s_cells && s_below[cell] != 0xFFFF ? s_below[cell] : -1; }

int M3dLeavesNear(const M3dWorld *w, const uint16_t *vram, uint32_t tiles2, int cell) { return s_cells ? Near(w, vram, tiles2, cell, 1) : -1; }

/* ---- where they stand ---- */

/* How high over its bed: up at once, then more and more level, as a leaf bows; at its sides a little less. */
static float Lift(const Plant *p, int i, int j)
{
    const Kind *k = KindOf(p->kind);
    const float t = fmaxf(0, 1 - (float)(j * kStep) / k->foot), a = (float)(i * kStep) / ((float)k->cols * 8) - 1;
    if (k->stiff) return 0.5f + p->rise * t;
    return 1.5f + p->rise * t * (2 - t) * (1 - 0.15f * a * a);
}

/* Is there enough of it round one of its corners to keep light off? Between dry stalks it goes through. */
static int Dots(const M3dWorld *w, const Plant *p, int i, int j)
{
    int n = 0;
    for (int q = 0; q < kStep * kStep; q++) {
        const int x = p->x + i * kStep + q % kStep - kStep / 2, y = p->y + j * kStep + q / kStep - kStep / 2;
        n += y >= p->y && M3dPlantDot(y / 16 * w->cells_w + x / 16, x & 15, y & 15);
    }
    return n * 4 >= kStep * kStep;
}

void M3dPlantsStand(M3dWorld *w)
{
    const int gw = w->nodes_w;
    for (Plant *p = s_plant; p < s_plant + s_plants; p++) {
        const Kind *k = KindOf(p->kind);
        const int across = k->cols * 16 / kStep, down = k->rows * 16 / kStep;
        float top = 0;
        for (int j = 0; j <= down; j++) for (int i = 0; i <= across; i++) {
            const int x = (p->x + i * kStep) / kM3dNode, y = (p->y + j * kStep) / kM3dNode;
            top = fmaxf(top, p->ground[j][i] = w->low[(y < w->nodes_h ? y : w->nodes_h - 1) * gw + (x < gw ? x : gw - 1)]);
        }
        for (int i = 0; k->stiff && i < kEnds * kEnds; i++) p->ground[i / kEnds][i % kEnds] = p->ground[down - 1][across / 2];      /* it stands on its foot alone */
        p->rise = k->rise;
        if (w->apart) p->rise = fmaxf(0, fminf(p->rise, w->high[p->y / kM3dNode * gw + p->x / kM3dNode] - 3 - top));      /* below the sheet of leaves over such a room */
        for (int j = 0; j < down; j++) for (int i = 1; i < across; i++) {
            const float h = p->ground[j][i] + Lift(p, i, j) - 1;
            const int z = (int)((float)(p->y + j * kStep) + h) / kM3dNode, x = p->x / kM3dNode + i;
            if (z < 0 || z >= w->nodes_h || x >= gw || (k->stiff && !Dots(w, p, i, j))) continue;
            w->top[z * gw + x] = fmaxf(w->top[z * gw + x], h), w->top_down[z * gw + x] = fmaxf(w->top_down[z * gw + x], h), w->tallest = fmaxf(w->tallest, h);
        }
    }
}

static M3dVertex Point(const Plant *p, int i, int j)
{
    const float x = (float)(p->x + i * kStep), y = (float)(p->y + j * kStep), lift = Lift(p, i, j), h = p->ground[j][i] + lift;
    return (M3dVertex){ x, h, y + h, x, y, 0.9f + 0.3f * lift / (p->rise + 1.5f) };
}

void M3dPlantsModel(const M3dWorld *w, M3dModel *m)
{
    for (const Plant *p = s_plant; p < s_plant + s_plants; p++) {
        const Kind *k = KindOf(p->kind);
        if (p->x >= w->x + w->view_w || p->x + k->cols * 16 <= w->x || p->y >= w->y + w->view_h || p->y + k->rows * 16 <= w->y) continue;
        m->now = M3dLoose(w, p->x, p->y, p->x + k->cols * 16, p->y + k->rows * 16);
        for (int j = 0; j < k->rows * 16 / kStep; j++) for (int i = 0; i < k->cols * 16 / kStep; i++)
            if (p->mine >> (j * kStep / 16 * k->cols + i * kStep / 16) & 1) M3dQuad(m, Point(p, i, j), Point(p, i + 1, j), Point(p, i + 1, j + 1), Point(p, i, j + 1));
    }
}
