/*
 * 3D maps, halls (docs/renderer/halls.md): rooms stamped into one block of stone. A line of soe_maps3d_rough.inc says how deep.
 *
 * The drawing shows of the block only the walls that face us; the rest is black, and black says nothing about a height. So everything between
 * the floors is as high as the block, whatever is painted there, and each wall ends at its floor. A passage hidden in the black is a floor like any other.
 */
#include "soe_maps3d_props.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { kLeastBlack = 64, kLeastFloor = 80, kWidest = 16 };       /* nodes: a pillar or an urn in the room is no part of the block */

#define kStep 10.0f              /* pixels: a lower one is a step, not a wall */

/* A wall that runs north to south is painted as a line, one or two nodes wide. Taken for a wall that faces us it would stand far in the south, where the
 * line ends, and leave a slit beside the floor. It is the edge of the block's top. */
static void Edges(M3dWorld *w, const uint8_t *stone, const int16_t *depth, int *face)
{
    enum { kLine = 2, kLeast = 4 };
    const int gw = w->nodes_w, gh = w->nodes_h;
    for (int x = kLine; x < gw - kLine; x++)
        for (int f = 1; f < gh; f++) {
            if (!w->walk[f * gw + x] || w->walk[(f - 1) * gw + x] || stone[(f - 1) * gw + x] != 1) continue;
            const float base = w->level[f * gw + x], top = base + depth[(f - 1) * gw + x] - 1;
            int rows = 0, beside = 0;
            for (int y = f - 1; y >= 0 && stone[y * gw + x] == 1 && w->low[y * gw + x] < top; y--) {
                const int i = y * gw + x;
                int hit = 0;
                for (int s = -1; s <= 1; s += 2) {
                    int open = 0, full = 0;
                    for (int k = 1; k <= kLine; k++) open |= w->walk[i - s * k] != 0, full |= stone[i + s * k] == 1 && w->low[i + s * k] >= top;
                    hit |= open && full;
                }
                face[rows++] = i, beside += hit;
            }
            if (beside < kLeast || beside * 3 < rows) continue;
            for (int k = 0; k < rows; k++) w->low[face[k]] = w->high[face[k]] = top + 1;
        }
}

/* A machine with a display or a heater in it is one upright piece on one foot, on whichever layer its parts are painted, however wide. */
static void Machines(M3dWorld *w, uint8_t *stone, const int16_t *depth, int *todo)
{
    enum { kSeen = 5 };
    const int gw = w->nodes_w, gh = w->nodes_h, n = gw * gh;
    for (int s = 0; s < n; s++) {
        if (stone[s] == 1 || stone[s] == kSeen || w->walk[s] || !(w->marks[s] & kM3dShining) || !depth[s]) continue;
        int end = 1, foot = 0;
        todo[0] = s, stone[s] = kSeen;
        for (int k = 0; k < end; k++) {
            const int i = todo[k], x = i % gw, near[4] = { x + 1 < gw ? i + 1 : -1, x ? i - 1 : -1, i + gw < n ? i + gw : -1, i - gw };
            if (!w->walk[i] && i / gw >= foot) foot = i / gw + 1;
            for (int d = 0; d < 4; d++) {
                const int o = near[d];
                if (o >= 0 && stone[o] != 1 && stone[o] != kSeen && (w->cover[o] || !w->walk[o]) && depth[o]) stone[o] = kSeen, todo[end++] = o;
            }
        }
        if (foot >= gh) continue;
        for (int k = 0; k < end; k++) {
            const int i = todo[k];
            const float ground = w->level[foot * gw + i % gw], up = ground + fminf(fmaxf(0, (float)((foot - i / gw) * kM3dNode)), depth[i] + 16);
            w->high[i] = up;
            if (!w->walk[i]) w->low[i] = up;
        }
    }
}

/* Column c of a wall ends within a node of this foot. */
static int SameFoot(const M3dWorld *w, int c, int foot)
{
    for (int y = foot - 1; y <= foot + 1; y++) if (y > 0 && y < w->nodes_h && w->walk[y * w->nodes_w + c] && !w->walk[(y - 1) * w->nodes_w + c]) return 1;
    return 0;
}

/* An open doorway in this column of a wall that ends at `foot`: the floor goes on through it, and the wall's upper part over it. */
static int Doorway(const M3dWorld *w, int c, int foot)
{
    enum { kTall = 24 };         /* nodes */
    for (int y = foot - 1; y >= 0 && y >= foot - kTall && w->walk[y * w->nodes_w + c]; y--) if (w->cover[y * w->nodes_w + c] && M3dBehindRim(w, y * w->nodes_w + c)) return 1;
    return 0;
}

/* A single node nobody can stand on, in the middle of a floor: the collision's rounding at a slant, not a wall. It stopped the counting of Proud(). */
static void Specks(M3dWorld *w)
{
    const int gw = w->nodes_w;
    for (int i = gw + 1; i + gw + 1 < gw * w->nodes_h; i++) if (!w->walk[i] && w->walk[i - gw] && w->walk[i + gw] && (w->walk[i - 1] || w->walk[i + 1])) w->walk[i] = 1;
}

static int IsWet(const M3dWorld *w, int i)
{
    const int c = i / w->nodes_w / 4 * w->cells_w + i % w->nodes_w / 4;
    return w->ground[i] == kM3dLiquid || (w->tile2[c] && w->tile2[c]->stands == kWater);
}

/* The water's edge: the game blocks a thin strip there so that nobody steps in. Small, nothing drawn over it, water on one side and dry floor on the other: that is a shore and
 * as level as both. Two hundred little walls stood along the lake of 0x4B. */
static void Shores(M3dWorld *w, int *todo)
{
    enum { kMostShore = 100 };       /* nodes: a longer one has a rock in it */
    const int gw = w->nodes_w, n = gw * w->nodes_h;
    uint8_t *seen = calloc((size_t)n, 1);
    for (int s = 0; seen && s < n; s++) {
        if (seen[s] || w->walk[s]) continue;
        int end = 1, covered = 0, water = 0, dry = 0;
        todo[0] = s, seen[s] = 1;
        for (int k = 0; k < end; k++) {
            const int i = todo[k], x = i % gw;
            covered += w->cover[i] != 0, water += IsWet(w, i);
            /* The bank's tile may lie still, then what moves begins a cell or two further on; or it moves as a whole, and so far off is the first dry one. */
            for (int far = 4; far <= 8; far += 4) {
                const int to[4] = { x + far < gw ? i + far : -1, x >= far ? i - far : -1, i + far * gw < n ? i + far * gw : -1, i - far * gw };
                for (int d = 0; d < 4; d++) if (to[d] >= 0) { if (IsWet(w, to[d])) water++; else dry += w->walk[to[d]]; }
            }
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++) {
                    const int to = i + dy * gw + dx;
                    if (x + dx < 0 || x + dx >= gw || to < 0 || to >= n) continue;
                    if (w->walk[to]) { if (IsWet(w, to)) water++; else dry++; }
                    else if (!seen[to]) seen[to] = 1, todo[end++] = to;
                }
        }
        if (end <= kMostShore && water && dry && covered * 4 < end) for (int k = 0; k < end; k++) {
            const int i = todo[k];
            if (w->high[i] == w->low[i]) w->high[i] = w->level[i];
            w->walk[i] = 1, w->low[i] = w->level[i];
        }
    }
    free(seen);
}

/* A splinter: one or two columns whose foot lies further south than that of both their neighbours, however far. No wall is that thin, and no post before one: with its own foot it stood
 * in the room like a pole as high as the wall (0x64). How many rows it stands out; 0: it is wider. */
static int Splinter(const M3dWorld *w, int x, int foot)
{
    enum { kDeep = 32 };         /* nodes */
    const int gw = w->nodes_w;
    int wide = 1, least = kDeep;
    for (int s = 0; s < 2; s++)
        for (int d = 1, back = 0; !back; d++) {
            const int c = x + (s ? d : -d);
            if (c < 0 || c >= gw) return 0;
            while (back < kDeep && foot - 1 - back >= 0 && w->walk[(foot - 1 - back) * gw + c]) back++;
            if (back == kDeep || (back < 2 && ++wide > 2)) return 0;       /* a doorway, or the wall itself */
            if (back < 2) back = 0;
            else least = back < least ? back : least;
        }
    return least;
}

/* Walkable, or a barrier across the way, a card one cell deep at most: the floor goes on behind it (the laser gates of 0x7E). Taken for a wall it made the wall beside it stand out,
 * and that one's lowest piece lay on the ground. */
static int Open(const M3dWorld *w, int i)
{
    enum { kBar = 4 };
    const int gw = w->nodes_w;
    if (w->walk[i]) return 1;
    for (int k = 0; k <= kBar && i >= 0 && M3dBlockCard(i % gw * kM3dNode, i / gw * kM3dNode); k++, i -= gw) if (w->walk[i]) return 1;
    return 0;
}

/* A pot, a chair, a heap of stones before a wall is painted into it: the column it stands in has its foot further south, and with it the whole wall above
 * would step forward. How many rows it stands out from the wall beside it, on both its sides or on the one that is not the corner of the room; 0: it does
 * not, or it is too large for that. */
static int Proud(const M3dWorld *w, const uint8_t *slim, int x, int foot)
{
    enum { kWide = 16, kDeep = 8, kPost = 5, kCorner = 100 };      /* nodes */
    const int gw = w->nodes_w;
    int back[2] = { 0, 0 };
    for (int s = 0; s < 2; s++) {
        int posts = 0;      /* columns that stand out further still: the post of a bed, a bucket beside it */
        for (int d = 1; d <= kWide && !back[s]; d++) {
            const int c = x + (s ? d : -d);
            if (c < 0 || c >= gw) return 0;
            const uint8_t *stem = slim && foot > 0 && c > 0 && c + 1 < gw ? slim + (foot - 1) * gw + c : NULL;
            if (stem && (stem[-1] == 2 || stem[0] == 2 || stem[1] == 2)) continue;         /* a candlestick and its foot say nothing about the wall */
            while (back[s] <= kDeep && foot - 1 - back[s] >= 0 && Open(w, (foot - 1 - back[s]) * gw + c)) back[s]++;
            if (back[s] > kDeep && Doorway(w, c, foot)) { back[s] = 0; continue; }      /* the door is open: shut, its frame stood no other way */
            if (back[s] > kDeep) return 0;
            if (back[s] || SameFoot(w, c, foot)) continue;
            int on = 0;
            for (int y = foot; y <= foot + kDeep && y < w->nodes_h && !on; y++) on = w->walk[y * gw + c];
            if (on && ++posts > kPost) return 0;       /* the wall itself goes on, askew */
            if (!on) back[s] = kCorner;
        }
    }
    const int least = back[0] < back[1] ? back[0] : back[1];
    return least == kCorner ? 0 : least;
}

/* The upper layer covers this cell, and one can walk below it. */
static int Covered(const M3dWorld *w, int cell, int walk)
{
    const int at = cell / w->cells_w * 4 * w->nodes_w + cell % w->cells_w * 4;
    for (int k = 0; k < 16; k++) { const int i = at + (k >> 2) * w->nodes_w + (k & 3); if (!w->cover[i] || !w->walk[i] != !walk) return 0; }
    return 1;
}

/* A pillar's foot under a strip of the wall's top, with hidden floor on both sides: nobody sees it. As stone it was a tooth between two gaps. */
static void HiddenFeet(M3dWorld *w)
{
    for (int c = 1; c + 1 < w->cells_w * w->cells_h; c++) {
        if (c % w->cells_w == 0 || c % w->cells_w == w->cells_w - 1 || !Covered(w, c, 0) || !Covered(w, c - 1, 1) || !Covered(w, c + 1, 1)) continue;
        const int at = c / w->cells_w * 4 * w->nodes_w + c % w->cells_w * 4;
        for (int k = 0; k < 16; k++) { const int i = at + (k >> 2) * w->nodes_w + (k & 3); w->walk[i] = 1, w->level[i] = w->level[i - (k & 3) - 1], w->low[i] = w->low[i - (k & 3) - 1], w->high[i] = w->high[i - (k & 3) - 1]; }
    }
}

/* Behind a rail that runs askew one cannot walk up to its foot, though BG2 paints the floor on until there. Taken for the rail's own stone these scraps of floor stood upright behind it as
 * ragged teeth (the banisters of 0x5E). South of a floor, what BG2 paints like floor one walks on elsewhere is floor; what BG1 has there stands before it. */
static void FloorGoesOn(M3dWorld *w, uint8_t *stone, uint8_t *hangs)
{
    enum { kKinds = 0x2000, kDeep = 10, kAside = 2 /* nodes */ };
    static uint16_t walked[kKinds], all[kKinds];
    const int gw = w->nodes_w, cw = w->cells_w, cells = cw * w->cells_h;
    uint8_t *part = calloc((size_t)cells, 1);       /* per cell: one can walk on some of it */
    if (!part) return;
    memset(walked, 0, sizeof walked), memset(all, 0, sizeof all);
    for (int c = 0; c < cells; c++) {
        int open = 0;
        for (int k = 0; k < 16; k++) { const int i = (c / cw * 4 + (k >> 2)) * gw + c % cw * 4 + (k & 3); open += w->walk[i] && !w->cover[i], part[c] |= w->walk[i]; }
        all[w->bg2[c] % kKinds]++, walked[w->bg2[c] % kKinds] = (uint16_t)(walked[w->bg2[c] % kKinds] + (open == 16));
    }
    for (int i = gw; i < gw * w->nodes_h; i++) {
        if (stone[i] != 1 || !w->walk[i - gw]) continue;
        /* Askew: the floor ends in another row right beside it. */
        int askew = 0, end = i;
        for (int d = -kAside; d <= kAside; d++) {
            const int x = i % gw + d, o = i + d;
            if (d && x >= 0 && x < gw) askew |= w->walk[o] ? !w->walk[o + gw < gw * w->nodes_h ? o + gw : o] : !w->walk[o - gw] && o >= 2 * gw && w->walk[o - 2 * gw];
        }
        if (!askew) continue;
        for (; end < gw * w->nodes_h && stone[end] == 1 && end - i <= kDeep * gw; end += gw) {
            const int cell = (end / gw >> 2) * cw + (end % gw >> 2), kind = w->bg2[cell] % kKinds;
            if (w->ground[end] == kM3dVoid || walked[kind] < 2 || walked[kind] * 3 < all[kind]) break;
            if (!w->cover[end] && !part[cell]) break;               /* the top of a southern wall may be the same grating as the floor (0x54) */
        }
        if (end - i > kDeep * gw) continue;           /* a wall on BG1 with a floor under all of it */
        for (int k = i; k < end; k += gw) {
            const int flat = !w->cover[k];
            w->low[k] = w->level[k] = w->level[i - gw], stone[k] = 4;
            if (flat) w->high[k] = w->low[k], hangs[k] = 0;
        }
    }
    free(part);
}

/* What BG1 draws over a floor nobody sees, black itself or with nothing but black below it, and with raised stone south of it: the top of the block goes on there. On the floor
 * the black above a pillar was a torn sheet, and a grating lay there a second time. Painted rims and what hangs over a real floor stay where they are. */
/* BG2 paints this cell in one colour: that is no floor. */
static int Blank(const M3dWorld *w, const uint16_t *vram, uint32_t tiles2, int cell)
{
    const int first = M3dWorldDot(vram, tiles2, w->bg2[cell], 0, 0);
    for (int k = 1; k < 256; k++) if (M3dWorldDot(vram, tiles2, w->bg2[cell], k & 15, k >> 4) != first) return 0;
    return 1;
}

static const uint8_t *s_blank;      /* per cell: BG2 is all one colour there */
/* Or whoever walks there goes behind it: the pipe along the wall's northern edge, the wall over a door's way through. Lying on the floor he walked over it. */
static int Dark(const M3dWorld *w, int i) { return (w->walk[i] && M3dBehindRim(w, i)) || (w->walk[i] && w->cover[i] && (w->plain[i] & kM3dBlackNode || w->ground[i] == kM3dVoid || s_blank[i / w->nodes_w / 4 * w->cells_w + i % w->nodes_w / 4])); }
/* A way goes through a wall under its upper part: a hatch, open or shut. Measured from the way's own floor that part stood further back than the wall beside it, by as much as the hatch
 * is deep. It is one front with the wall on both its sides, and with its own sill below it where the hatch is shut. What is
 * as high as the block already is no sill: barrels before the south wall. */
static void OverWays(M3dWorld *w, const uint8_t *stone, const int16_t *depth, uint8_t *hangs, uint8_t *front)
{
    enum { kWide = 12, kAlike = 8 };         /* nodes; pixels */
    const int gw = w->nodes_w, n = gw * w->nodes_h;
#define OVER(i) (w->walk[i] && depth[i] && M3dBehindRim(w, i))
    for (int s = 0; s < n; s++) {
        if (!OVER(s) || s % gw == 0 || OVER(s - 1)) continue;
        int end = s;
        while (end - s <= kWide && end % gw != gw - 1 && OVER(end)) end++;
        if (OVER(end) || stone[s - 1] != 1 || stone[end] != 1 || fabsf(w->high[s - 1] - w->high[end]) > kAlike) continue;
        for (int i = s; i < end; i++) w->high[i] = w->high[s - 1] + (w->high[end] - w->high[s - 1]) * (float)(i - s + 1) / (float)(end - s + 1), hangs[i] = 0, front[i] = 1;
    }
    for (int i = n - gw - 1; i >= 0; i--) {
        const int o = i + gw;
        if (front[i] || !OVER(i) || w->high[o] <= w->level[o] + kStep || (!front[o] && w->high[o] + kStep >= w->level[i] + depth[i]) || !(OVER(o) ? front[o] : stone[o] == 1)) continue;
        w->high[i] = fmaxf(w->high[i], fminf(w->level[i] + depth[i], w->high[o] + kM3dNode)), hangs[i] = 0, front[i] = 1;
    }
#undef OVER
}

static void Crowns(M3dWorld *w, const uint8_t *stone, const int16_t *depth, int *todo, uint8_t *hangs, const uint16_t *vram, uint32_t tiles2)
{
    const int gw = w->nodes_w, n = gw * w->nodes_h, cells = w->cells_w * w->cells_h;
    uint8_t *seen = calloc((size_t)n, 1), *blank = calloc((size_t)cells, 1);
    if (!seen || !blank) { free(seen), free(blank); return; }
    for (int c = 0; c < cells; c++) blank[c] = (uint8_t)Blank(w, vram, tiles2, c);
    s_blank = blank;
    for (int s = 0; s < n; s++) {
        if (seen[s] || !depth[s] || !Dark(w, s) || w->high[s] > w->level[s] + kStep) continue;
        int end = 1, south = 0, raised = 0;
        float front = 0;         /* the row on the ground where the front south of it stands: a painted row and its height add up to it */
        todo[0] = s, seen[s] = 2;
        for (int k = 0; k < end; k++) {
            const int i = todo[k], x = i % gw, near[4] = { i + gw < n ? i + gw : -1, x + 1 < gw ? i + 1 : -1, x ? i - 1 : -1, i - gw };
            if (near[0] >= 0 && !w->walk[near[0]]) {
                south++;
                if (stone[near[0]] == 1 && w->high[near[0]] > w->level[i] + (float)depth[i] / 2) raised++, front = fmaxf(front, (float)(near[0] / gw * kM3dNode) + w->high[near[0]]);
            }
            /* Its edge is not black all through: two nodes more. */
            for (int d = 0; d < 4 && (Dark(w, i) || seen[i] == 2); d++) if (near[d] >= 0 && !seen[near[d]] && w->walk[near[d]] && w->cover[near[d]] && depth[near[d]]) seen[near[d]] = (uint8_t)(Dark(w, i) ? 2 : 1), todo[end++] = near[d];
        }
        if (raised * 4 < south * 3 || !raised) continue;
        for (int k = 0; k < end; k++) {
            /* No further south than the front right below it: as high as the hall in every row it jutted out before a pillar, and one looked through the slit between them (0x72). */
            const int i = todo[k];
            int below = i + gw;
            while (below < n && seen[below] && w->walk[below]) below += gw;
            const int own = below < n && !w->walk[below] && stone[below] == 1 && w->high[below] > w->level[i] + (float)depth[i] / 2;
            w->high[i] = fminf(w->level[i] + depth[i], (own ? (float)(below / gw * kM3dNode) + w->high[below] : front) - (float)(i / gw * kM3dNode)), hangs[i] = 0;
        }
    }
    /* And where nothing but black lies below the raised top, the block is solid: one looked in beneath it. */
    for (int i = 0; i < n; i++) if (depth[i] && !w->walk[i] && w->cover[i] && w->ground[i] == kM3dVoid && w->high[i] > w->level[i] + (float)depth[i] / 2 && w->low[i] < w->high[i]) w->low[i] = w->high[i];
    s_blank = NULL;
    free(seen), free(blank);
}

/* A candlestick stands on the floor before the wall and is drawn on the upper layer, with the whole wall below it: it keeps its own height (StandOnFloor).
 * Pressed onto the wall it bent where the floor ends, and its flame burned inside the wall. Wider things are painted into the wall, as before. */
static void Slim(const M3dWorld *w, uint8_t *slim, const uint8_t *hangs, int *todo)
{
    enum { kWide = 5, kTall = 6 };       /* nodes */
    const int gw = w->nodes_w, n = gw * w->nodes_h;
    for (int s = 0; s < n; s++) {
        if (slim[s] || hangs[s] != kM3dFree || !w->cover[s]) continue;
        int end = 1, x0 = gw, x1 = 0, y0 = n, y1 = 0;
        todo[0] = s, slim[s] = 1;
        for (int k = 0; k < end; k++) {
            const int i = todo[k], x = i % gw, y = i / gw, near[4] = { x + 1 < gw ? i + 1 : -1, x ? i - 1 : -1, i + gw < n ? i + gw : -1, i - gw };
            x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1, y0 = y < y0 ? y : y0, y1 = y > y1 ? y : y1;
            for (int d = 0; d < 4; d++) if (near[d] >= 0 && !slim[near[d]] && hangs[near[d]] == kM3dFree && w->cover[near[d]]) slim[near[d]] = 1, todo[end++] = near[d];
        }
        const int is = x1 - x0 < kWide && y1 - y0 >= kTall;
        for (int k = 0; k < end; k++) slim[todo[k]] = is ? 2 : 1;
    }
}

/* The black around a room is often open to the collision, though no way leads there. Taken for a floor it made the wall south of the room a front that rises from the black, as high as
 * its strip is painted: 32 pixels, where the wall in the north has 112. A room is a box: both are as high, and the strip is the wall's top. So we have to know a place that is black
 * and has no painted floor in it (none). A hidden passage is black too, but it leads somewhere: to a floor, or to a cell that is stepped on. */
enum { kNone = 2 };
static void Nowhere(M3dWorld *w, const int16_t *depth, uint8_t *none, int *todo)
{
    enum { kStepOn = 0x4000, kLevels = 320, kSeen = 1 };
    /* As the game's collision has it: a line that levels a corridor's edge joined it with the black beside it. */
#define OPEN(i) M3dWorldStands(w, (i) % gw * kM3dNode + 2, (i) / gw * kM3dNode + 2)
    const int gw = w->nodes_w, n = gw * w->nodes_h;
    int count[kLevels + 1] = { 0 }, usual = 0;
    for (int s = 0; s < n; s++) {
        if (none[s] || !depth[s] || !OPEN(s)) continue;
        int end = 1, black = 0, floor = 0, door = 0;
        todo[0] = s, none[s] = kSeen;
        for (int k = 0; k < end; k++) {
            const int i = todo[k], x = i % gw, near[4] = { x + 1 < gw ? i + 1 : -1, x ? i - 1 : -1, i + gw < n ? i + gw : -1, i - gw };
            if (w->plain[i] & kM3dBlackNode) black++; else floor += !w->cover[i];
            door |= w->collision[(i / gw >> 2) * w->cells_w + (x >> 2)] & kStepOn;
            for (int d = 0; d < 4; d++) if (near[d] >= 0 && !none[near[d]] && OPEN(near[d])) none[near[d]] = kSeen, todo[end++] = near[d];
        }
        const int is = !door && black >= kLeastBlack && black * 2 > end && floor * 50 <= end;
        for (int k = 0; k < end; k++) {
            const int at = (int)M3dClamp(w->level[todo[k]], 0, kLevels);
            if (is) none[todo[k]] = kNone; else if (++count[at] > count[usual]) usual = at;
        }
    }
    for (int i = 0; i < n; i++) if (none[i] == kNone) w->level[i] = w->low[i] = w->high[i] = (float)usual;
    w->outside = (float)usual;
#undef OPEN
}

static int Black(const M3dWorld *w, int i) { return w->ground[i] == kM3dVoid || w->plain[i] & kM3dBlackNode; }
/* A side door leads through a wall that runs north to south: the picture shows no front above it, only the wall's black top. So the way is not this column's foot. */
static int TopGoesOn(const M3dWorld *w, const uint8_t *stone, int i, int deep)
{
    int black = 0, all = 0;
    for (int at = i; all < deep / kM3dNode && at >= 0 && stone[at] == 1; at -= w->nodes_w) all++, black += Black(w, at);
    return all * kM3dNode * 2 >= deep && black * 4 >= all * 3;           /* a short piece is a parapet of its own */
}

int M3dHalls(M3dWorld *w, int room, uint8_t *hangs, const uint16_t *vram, uint32_t tiles2)
{
    const int gw = w->nodes_w, gh = w->nodes_h, n = gw * gh;
    int next = 0, any = 0;
    for (const M3dRough *l; (l = M3dRoughOf(room, &next));) any |= l->kind == kRoughHall;
    if (!any) return 0;
    HiddenFeet(w), Specks(w);
    uint8_t *stone = calloc((size_t)n, 1), *slim = calloc((size_t)n, 1), *none = calloc((size_t)n, 1), *way = calloc((size_t)n, 1);
    int16_t *depth = calloc((size_t)n, sizeof *depth);
    int *todo = malloc((size_t)n * sizeof *todo);
    if (todo) Shores(w, todo);
    if (slim && todo) Slim(w, slim, hangs, todo);
    next = 0;
    for (const M3dRough *l; stone && depth && todo && (l = M3dRoughOf(room, &next));) {
        if (l->kind != kRoughHall) continue;
        const int x1 = l->x1 ? l->x1 : w->w, y1 = l->y1 ? l->y1 : w->h;
        for (int y = l->y0 / kM3dNode; y < y1 / kM3dNode && y < gh; y++)
            for (int x = l->x0 / kM3dNode; x < x1 / kM3dNode && x < gw; x++) depth[y * gw + x] = l->v;
    }
    if (none && depth && todo) Nowhere(w, depth, none, todo);
    /* A flame moves, so its tile was taken for floor: a floor smaller than a doorway is none. */
    for (int s = 0; stone && depth && todo && s < n; s++) {
        if (stone[s] || !w->walk[s] || !depth[s]) continue;
        int end = 1;
        todo[0] = s, stone[s] = 3;
        for (int k = 0; k < end; k++) {
            const int i = todo[k], x = i % gw, near[4] = { x + 1 < gw ? i + 1 : -1, x ? i - 1 : -1, i + gw < n ? i + gw : -1, i - gw };
            for (int d = 0; d < 4; d++) if (near[d] >= 0 && !stone[near[d]] && w->walk[near[d]]) stone[near[d]] = 3, todo[end++] = near[d];
        }
        if (end < kLeastFloor) for (int k = 0; k < end; k++) w->walk[todo[k]] = 0;
    }
    for (int i = 0; stone && i < n; i++) stone[i] = 0;
    for (int s = 0; stone && depth && todo && s < n; s++) {
        if (stone[s] || w->walk[s] || !depth[s]) continue;
        int end = 1, black = 0;
        todo[0] = s, stone[s] = 1;
        for (int k = 0; k < end; k++) {
            const int i = todo[k], x = i % gw, near[4] = { x + 1 < gw ? i + 1 : -1, x ? i - 1 : -1, i + gw < n ? i + gw : -1, i - gw };
            black += w->ground[i] == kM3dVoid || !x || x == gw - 1 || i < gw || i + gw >= n;      /* the map's edge is as good */
            for (int d = 0; d < 4; d++) if (near[d] >= 0 && !stone[near[d]] && !w->walk[near[d]] && depth[near[d]]) stone[near[d]] = 1, todo[end++] = near[d];
        }
        if (black < kLeastBlack) for (int k = 0; k < end; k++) stone[todo[k]] = 2;
    }
    for (int x = 0; stone && depth && todo && x < gw; x++) {
        int foot = -1, way = 0, dark = 0, south = -1, sill = -1;            /* a way below the wall's top: its rows, the black ones, the wall's foot south of it, and its own floor */
        for (int y = gh - 1; y >= 0; y--) {
            const int i = y * gw + x;
            if (w->walk[i]) {
                if (!way && w->cover[i] && y + 1 < gh && stone[i + gw] == 1) south = foot, way = 1, dark = 0;
                way = way && w->cover[i] ? way + 1 : 0, dark += Black(w, i), foot = y, sill = -1;
                continue;
            }
            if (way && dark * 2 >= way && stone[i] == 1 && TopGoesOn(w, stone, i, depth[i])) sill = foot, foot = south;
            way = 0;
            if (!depth[i]) { foot = y; continue; }                  /* the block ends here, and what stands on its edge stands upright */
            if (stone[i] != 1) continue;
            /* What stands before the wall at its foot stays on the ground, and what is painted of it above that on the wall. A bucket may stand before a bed. */
            if (foot == y + 1 && !M3dBlockFace(x * kM3dNode, y * kM3dNode) && (w->walk[foot * gw + x] || stone[foot * gw + x] == 4))
                for (int out = Splinter(w, x, foot), n = out ? out : Proud(w, slim, x, foot); n > 0; n--, foot--) {
                    const int o = (foot - 1) * gw + x;
                    w->low[o] = w->high[o] = w->level[o] = w->level[foot * gw + x], hangs[o] = 0, stone[o] = 4;
                }
            if (foot >= 0 && y >= foot) continue;
            const float up = foot < 0 || (none && none[foot * gw + x] == kNone) ? depth[i] : (float)((foot - y) * kM3dNode), base = foot < 0 ? w->level[i] : w->level[foot * gw + x];      /* top and front stand on one floor, or the top juts out */
            w->low[i] = fmaxf(base, sill < 0 ? base : w->level[sill * gw + x]) + fminf(up, depth[i]);
            if (slim && slim[i] == 2 && w->high[i] > w->low[i]) continue;
            w->high[i] = w->low[i], hangs[i] = 0;
        }
    }
    if (stone && depth && todo) FloorGoesOn(w, stone, hangs), Edges(w, stone, depth, todo);
    /* A pillar in the room is one piece on one foot: column by column its drawing had several. What lies on the floor stays there. */
    for (int s = 0; stone && depth && todo && s < n; s++) {
        if (stone[s] == 1 || stone[s] == 4 || !w->cover[s] || !depth[s]) continue;
        int end = 1, foot = 0, x0 = gw, x1 = 0, upright = 0, sunken = 0;
        todo[0] = s, stone[s] = 4;
        for (int k = 0; k < end; k++) {
            const int i = todo[k], x = i % gw, y = i / gw, near[4] = { x + 1 < gw ? i + 1 : -1, x ? i - 1 : -1, i + gw < n ? i + gw : -1, i - gw };
            foot = y >= foot ? y + 1 : foot, x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1;
            upright |= w->high[i] > w->level[i] + kStep, sunken |= w->high[i] < w->level[i] - kStep;
            for (int d = 0; d < 4; d++) if (near[d] >= 0 && stone[near[d]] != 1 && stone[near[d]] != 4 && w->cover[near[d]] && depth[near[d]]) stone[near[d]] = 4, todo[end++] = near[d];
        }
        if ((!upright && !sunken) || x1 - x0 >= kWidest || foot >= gh) continue;
        /* It lies below its own floor and south of it is the block: it is the head of a pillar one sees from behind and stands on the block's edge. The floor goes on below. */
        const int at = foot * gw + (x0 + x1) / 2, edge = sunken && !w->walk[at] && stone[at] == 1;
        if (!upright && !edge) continue;
        const float base = edge ? w->low[at] : w->level[at];
        for (int k = 0; k < end; k++) {
            const float up = (float)((foot - todo[k] / gw) * kM3dNode);
            w->high[todo[k]] = base + fminf(up, depth[todo[k]] + 16), hangs[todo[k]] = 0;
            if (edge && w->walk[todo[k]]) w->low[todo[k]] = w->level[todo[k]];
        }
    }
    if (stone && depth && todo && way) Machines(w, stone, depth, todo), OverWays(w, stone, depth, hangs, way), Crowns(w, stone, depth, todo, hangs, vram, tiles2);
    for (int i = 0; stone && i < n; i++) w->marks[i] = (uint8_t)((w->marks[i] & ~(kM3dStone | kM3dNowhere | kM3dWay)) | (stone[i] == 1 && !(slim && slim[i] == 2)) | (none && none[i] == kNone ? kM3dNowhere : 0) | (way && way[i] ? kM3dWay : 0));       /* what one sees of the block is the wall, not the candlestick */
    w->halls = stone && depth && todo;
    free(stone), free(slim), free(none), free(way), free(depth), free(todo);
    return 1;
}

/* The floor that ends at the northern edge of this node: its last node. The block's top may be on BG1, with the ground under it: then the floor ends
 * further north. -1: there is a wall's foot, and the picture goes on with the block at once. */
int M3dHallFloor(const M3dWorld *w, int own, int first)
{
    const int gw = w->nodes_w;
    int near = own - gw;
    const float h = M3dHallTop(w, near);
    while (near / gw > first && !w->walk[near] && w->cover[near] && fabsf(w->low[near] - h) < 1) near -= gw;
    if (w->walk[near] && fabsf(w->low[near] - h) < 1) return near;
    return w->marks[own] & kM3dStone && w->marks[own - gw] & kM3dStone ? -1 : own - gw;
}

/* South of a floor the block's top begins as far away as it is high: raised any nearer it would hide the floor. What lies between, no picture shows;
 * from beside it one looks in there. The floor goes on: its last rows mirrored, there and back again. Where the picture is black south of the floor it stays
 * black: carpets lay there a second time. */
static void Gaps(const M3dWorld *w, M3dModel *m, int texture, int pipes)
{
    enum { kMost = 16, kRim = 6 };         /* nodes of floor that are taken; so far north of the block its rim may reach over black */
    const int gw = w->nodes_w, first = w->y / kM3dNode > w->north ? w->y / kM3dNode : w->north;
    M3dBeginMesh(m, texture, 0);
    for (int gy = first + 1; gy < (w->y + w->view_h) / kM3dNode; gy++)
        for (int gx = w->x / kM3dNode; gx < (w->x + w->view_w) / kM3dNode; gx++) {
            const int own = gy * gw + gx;
            const float h = M3dHallTop(w, own - gw), l = M3dHallCorner(w, NULL, NULL, own - gw, gx, gy), r = M3dHallCorner(w, NULL, NULL, own - gw, gx + 1, gy);
            const float to_l = M3dHallCorner(w, NULL, NULL, own, gx, gy) - l, to_r = M3dHallCorner(w, NULL, NULL, own, gx + 1, gy) - r, all = fmaxf(to_l, to_r);
            if (gx < w->west || gx >= w->east || fminf(to_l, to_r) < -0.5f || all < 0.5f) continue;
            int near = M3dHallFloor(w, own, first), run = 1;
            if (near < 0 || pipes != (M3dGutterNode(near) != 0)) continue;
            const int floor = w->walk[near];
            if (pipes) {
                const float x0 = (float)(gx * kM3dNode), x1 = x0 + kM3dNode, row = (float)(gy * kM3dNode), a = M3dGutterIn(own) ? kM3dNode : 0;
                if (a < all) M3dQuad(m, (M3dVertex){ x0, l, row + l + a, x0, row + a, 1 }, (M3dVertex){ x1, r, row + r + a, x1, row + a, 1 },
                                     (M3dVertex){ x1, r, row + r + to_r, x1, row + to_r, 1 }, (M3dVertex){ x0, l, row + l + to_l, x0, row + to_l, 1 });
                continue;
            }
            int black = -1;
            for (int k = 0, i = own; k < kRim && i >= 0 && black < 0 && (i >= near || !w->walk[i]); k++, i -= gw) if (w->plain[i] & kM3dBlackNode) black = i;
            near = (black < 0 ? near : black) / gw;
            while (run < kMost && black < 0 && near - run >= first && !w->walk[(near - run) * gw + gx] == !floor && fabsf(M3dHallTop(w, (near - run) * gw + gx) - h) < 1) run++;
            const float x0 = (float)(gx * kM3dNode), x1 = x0 + kM3dNode, end = (float)(near + 1) * kM3dNode, leg = (float)(run * kM3dNode), z = (float)(gy * kM3dNode);
            for (int k = 0; (float)k * leg < all; k++) {
                const float a = (float)k * leg, b = fminf(a + leg, all), va = k & 1 ? end - leg : end, vb = k & 1 ? va + b - a : va - b + a;
                M3dQuad(m, (M3dVertex){ x0, l, z + l + to_l * a / all, x0, va, 1 }, (M3dVertex){ x1, r, z + r + to_r * a / all, x1, va, 1 },
                        (M3dVertex){ x1, r, z + r + to_r * b / all, x1, vb, 1 }, (M3dVertex){ x0, l, z + l + to_l * b / all, x0, vb, 1 });
            }
        }
}

void M3dHallGaps(const M3dWorld *w, M3dModel *m, int texture)
{
    if (!w->halls || w->flat) return;
    Gaps(w, m, texture, 0);
    /* A pipe in the floor does not go on: the block's own paint lies beside it, as it does in the game, on whichever sheet it is. */
    if (M3dGuttersAny()) Gaps(w, m, 1, 1), Gaps(w, m, texture, 1);
}

static int Hides(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, int cell)
{
    for (int k = 0; k < 256; k++) if (!M3dWorldDot(vram, tiles1, w->bg1[cell], k & 15, k >> 4)) return 0;
    return 1;
}

/* BG2 paints nothing here: void, not floor. */
static int Empty2(const M3dWorld *w, const uint16_t *vram, uint32_t tiles2, int cell)
{
    for (int k = 0; k < 256; k++) if (M3dWorldDot(vram, tiles2, w->bg2[cell], k & 15, k >> 4)) return 0;
    return 1;
}

/* Behind a free pillar the artist left the wall it was copied from: the game never shows it, but in 3D the pillar's top leans away and it lies on the
 * floor. What BG1 hides wholly and nobody sees on an open floor anywhere in the room is painted like the nearest open floor. Below the pillar itself it
 * stays behind the pillar. Where the picture is black north of the wall it is black behind it too, unless the floor goes on beside it on both
 * sides: the pillar stands free. */
void M3dHallBehind(M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2)
{
    enum { kFar = 8, kWide = 3 /* cells */, kWords = 0x2000, kOften = 4 /* cells: fewer, and it is a doorway's */, kShade = 12 /* nodes */ };
    static const int kWay[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    const int cw = w->cells_w, ch = w->cells_h, gw = w->nodes_w;
    uint8_t *floor = calloc((size_t)(cw * ch), 1), *free_of = calloc((size_t)(gw * w->nodes_h), 1), seen[kWords] = { 0 };       /* free_of: the floor goes on beside it, it is no wall */
    if (!free_of) { free(floor); return; }
    for (int c = 0; floor && c < cw * ch; c++) {
        const int n = c / cw * 4 * gw + c % cw * 4;
        int open = !w->moving[c] && !Empty2(w, vram, tiles2, c);
        for (int k = 0; k < 16 && open; k++) { const int i = n + (k >> 2) * gw + (k & 3); open = w->walk[i] && !w->cover[i]; }
        uint8_t *often = &seen[w->bg2[c] & (kWords - 1)];
        if (open) floor[c] = 1, *often = (uint8_t)(*often + (*often < kOften));
    }
    for (int c = 0; floor && c < cw * ch; c++) {
        const int n = c / cw * 4 * gw + c % cw * 4, word = w->bg2[c] & (kWords - 1);
        /* Open floor on both sides: a pillar, no wall. */
        int west = 0, east = 0;
        for (int d = 1; d <= kWide; d++) west |= c % cw >= d && floor[c - d], east |= c % cw + d < cw && floor[c + d];
        /* BG2 has the floor there itself: it stays, though what hides it is black. */
        for (int k = 0; k < 16 && west && east && !w->moving[c] && seen[word] >= kOften; k++) {
            const int i = n + (k >> 2) * gw + (k & 3);
            if (w->cover[i] && w->walk[i] && w->high[i] >= w->low[i] + kStep) w->meant[i] |= 16, w->beside[i] = 0, free_of[i] = 1;
        }
        const int empty2 = Empty2(w, vram, tiles2, c);
        int has_raised_cover = 0;
        for (int k = 0; empty2 && k < 16 && !has_raised_cover; k++) {
            const int i = n + (k >> 2) * gw + (k & 3);
            has_raised_cover = w->walk[i] && w->cover[i] && w->high[i] >= w->low[i] + kStep && !(w->plain[i] & kM3dBlackNode);
        }
        if (w->moving[c] || seen[word] >= kOften || (!has_raised_cover && (!w->cover[n + gw + 1] || !Hides(w, vram, tiles1, c)))) continue;
        int to = -1;
        for (int d = 1; d <= kFar && to < 0; d++)
            for (int k = 0; k < 4 && to < 0; k++) {
                const int x = c % cw + d * kWay[k][0], y = c / cw + d * kWay[k][1];
                if (x >= 0 && y >= 0 && x < cw && y < ch && floor[y * cw + x] && seen[w->bg2[y * cw + x] & (kWords - 1)] >= kOften) to = y * cw + x;
            }
        for (int k = 0; k < 16; k++) {
            const int i = n + (k >> 2) * gw + (k & 3);
            if (has_raised_cover && !(w->walk[i] && w->cover[i] && w->high[i] >= w->low[i] + kStep && !(w->plain[i] & kM3dBlackNode))) continue;
            if (w->high[i] < w->low[i] + kStep && w->walk[i]) continue;
            if (!w->walk[i]) w->low[i] = fminf(w->low[i], w->high[i] - 1);
            else if (to >= 0) w->meant[i] |= 16, w->beside[i] = ((to / cw - c / cw) * gw + to % cw - c % cw) * 4, free_of[i] = (west && east) || to / cw == c / cw || (has_raised_cover && !(w->plain[i] & kM3dBlackNode));
        }
    }
    for (int i = 0; i < gw * w->nodes_h; i++) {
        if (!w->cover[i] || w->high[i] < w->low[i] + kStep || free_of[i] || M3dHiddenFree(w, i / gw / 4 * cw + i % gw / 4, i % gw * kM3dNode + 2)) continue;
        for (int k = 1, at = i - gw; k <= kShade && at >= 0 && w->cover[at]; k++, at -= gw) if (w->plain[at] & kM3dBlackNode) { w->meant[i] |= 48; break; }
    }
    free(floor), free(free_of);
}
