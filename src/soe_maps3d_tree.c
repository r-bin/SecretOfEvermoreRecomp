/*
 * 3D maps, trees and woods (docs/renderer/props.md): a crown and its trunk stand upright on the trunk's foot.
 *
 * The artists painted crowns partly on BG1, partly on BG2, so on the room's two sheets they tore into squares. But a room's trees have
 * a palette of their own: a line of the room (kRoughTree, soe_maps3d_rough.inc) says where one stands and in which colours. A wood is one
 * line too, with the height of its rows: they stand one behind the other. Behind a tree the ground beside it goes on.
 */
#include "soe_maps3d_props.h"
#include "soe_maps3d_faces.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { kMaxTrees = 120, kCell = 16, kFar = 12, kRim = 2, kOver = 32, kLeaf = 2, kGraphic = 0x3FF, kPast = 96 /* pixels past the border, as in Border */ };      /* kRim: so near to its edge a wood shows the ground */
typedef struct Tree { int x0, y0, x1, y1, colours, wood, part, over; float ground; } Tree;      /* part: v below 0, one of several lines along a crown's outline; over: how far its leaves go on up there in another's */
static Tree s_tree[kMaxTrees];
static int s_trees, s_cells;
static uint8_t *s_of;         /* per cell: its tree + 1 */
static int32_t *s_ground;     /* per cell of a tree: the cell whose ground goes on behind it, or -1 */
static uint8_t *s_deep;       /* per cell of a wood: how many dots it is from open ground, 255 at most; 0: no wood */

static int Coloured(int colours, uint16_t word) { return colours >> (word >> 10 & 7) & 1; }

static int Empty(const uint16_t *vram, uint32_t tiles, uint16_t word)
{
    for (int k = 0; k < kCell * kCell; k++) if (M3dWorldDot(vram, tiles, word, k & 15, k >> 4)) return 0;
    return 1;
}

static void Plant(const M3dWorld *w, const Tree *t, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2)
{
    if (s_trees >= kMaxTrees) return;
    s_tree[s_trees++] = *t;
    for (int y = t->y0 / kCell; y * kCell < t->y1 && y < w->cells_h; y++)
        for (int x = t->x0 / kCell; x * kCell < t->x1 && x < w->cells_w; x++) {
            const int c = y * w->cells_w + x, one = !Empty(vram, tiles1, w->bg1[c]);
            if (s_of[c] || !(one ? Coloured(t->colours, w->bg1[c]) : Coloured(t->colours, w->bg2[c]) && !Empty(vram, tiles2, w->bg2[c]))) continue;
            s_of[c] = (uint8_t)s_trees;
        }
}

static int Ground(const M3dWorld *w, int c, int colours, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2)
{
    if (w->tile2[c] && w->tile2[c]->stands == kWater) return 0;      /* a tree on a bank stood on squares of river */
    if (w->faced && M3dFaceTakes(w, c % w->cells_w * kCell + kCell / 2, c / w->cells_w * kCell + kCell / 2, 1)) return 0;      /* a wall's top, not ground */
    if (M3dHedgeLeaves(vram, tiles2, w->bg2[c])) return 0;      /* a green square lay under the crowns */
    return !s_of[c] && !Coloured(colours, w->bg2[c]) && !Empty(vram, tiles2, w->bg2[c]) && Empty(vram, tiles1, w->bg1[c]);
}

/* The ground at a tree's foot, nearest to this cell's column: a crown that reaches over a path stands on the grass all the same. -1: there is none. */
static int AtFoot(const M3dWorld *w, const Tree *t, int cx, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2)
{
    for (int far = 0; far <= kFar; far++)
        for (int k = 0; k < 4; k++) {
            const int x = cx + (k & 1 ? far : -far), y = t->y1 / kCell - 1 + (k >> 1), c = y * w->cells_w + x;
            if (x * kCell >= t->x0 && x * kCell < t->x1 && y >= 0 && y < w->cells_h && Ground(w, c, t->colours, vram, tiles1, tiles2)) return c;
        }
    return -1;
}

/* A cell beside a tree that is nothing but ground. Of those that lie about as near as the nearest: leaves if they are as near as anything (a tree in the
 * undergrowth stood on squares of sand), else one to walk on before a wall or a box, then the one whose drawing the room has most often: plain
 * floor, not the border of a carpet. */
static int GroundOf(const M3dWorld *w, int cell, const int *often, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint16_t *cgram)
{
    const Tree *t = &s_tree[s_of[cell] - 1];
    const int cx = cell % w->cells_w, cy = cell / w->cells_w, most = t->wood ? kRim : kFar;
    int best[2] = { -1, -1 }, points[2] = { 0 }, first[2] = { kFar + 1, kFar + 1 }, last = most;
    if (!Coloured(t->colours, w->bg2[cell]) && !Empty(vram, tiles2, w->bg2[cell])) return cell;
    if (t->part) { const int at = AtFoot(w, t, cx, vram, tiles1, tiles2); if (at >= 0) return at; }
    for (int far = 1; far <= last; far++)
        for (int k = 0; k < 4; k++) {
            static const signed char dx[4] = { -1, 1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
            const int x = cx + dx[k] * far, y = cy + dy[k] * far, c = y * w->cells_w + x;
            if (x < 0 || y < 0 || x >= w->cells_w || y >= w->cells_h || !Ground(w, c, t->colours, vram, tiles1, tiles2)) continue;
            const int walked = (w->collision[c] & 15) != 15, leaves = !walked && M3dLeafy(vram, tiles2, w->bg2[c], cgram);      /* sand is as green */
            const int mine = often[w->bg2[c] & kGraphic] + (walked << 20);
            if (best[0] < 0 && best[1] < 0) last = far + kRim < most ? far + kRim : most;
            if (best[leaves] < 0) first[leaves] = far;
            if (best[leaves] < 0 || mine > points[leaves]) best[leaves] = c, points[leaves] = mine;
        }
    return best[first[1] <= first[0]];
}

void M3dTreesFind(const M3dWorld *w, int room, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint16_t *cgram)
{
    const int cells = w->cells_w * w->cells_h;
    int next = 0, any = 0;
    s_trees = 0;
    if (w->veil || w->apart) return;
    for (const M3dRough *l; (l = M3dRoughOf(room, &next));) any |= l->kind == kRoughTree;
    if (!any) return;
    if (cells > s_cells) free(s_of), free(s_ground), free(s_deep), s_of = malloc((size_t)cells), s_ground = malloc((size_t)cells * sizeof *s_ground), s_deep = malloc((size_t)cells), s_cells = s_of && s_ground && s_deep ? cells : 0;
    if (!s_cells) return;
    memset(s_of, 0, (size_t)cells);
    /* A tree before the woods: what a wood's line covers too is its own. */
    for (int wood = 0; wood < 2; wood++) {
        next = 0;
        for (const M3dRough *l; (l = M3dRoughOf(room, &next));) {
            if (l->kind != kRoughTree || (l->v > 0) != wood) continue;
            const int foot = (l->y1 + kCell - 1) & -kCell;      /* whole cells: a dot below the foot would lie under the ground */
            for (int y1 = foot; y1 > l->y0; y1 -= wood ? l->v : foot)
                Plant(w, &(Tree){ l->x0, wood && y1 - l->v > l->y0 ? y1 - l->v : l->y0, l->x1, y1, l->colours, wood, l->v < 0, l->v < 0 ? -1 - l->v : kOver, 0 }, vram, tiles1, tiles2);
        }
    }
    M3dTreesGround(w, vram, tiles1, tiles2, cgram);
}

void M3dTreesGround(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint16_t *cgram)
{
    const int cells = w->cells_w * w->cells_h;
    int often[kGraphic + 1] = { 0 };
    for (int c = 0; c < cells; c++) often[w->bg2[c] & kGraphic]++;
    for (int c = 0; c < cells && s_trees; c++) if (s_of[c]) s_ground[c] = GroundOf(w, c, often, vram, tiles1, tiles2, cgram);
    /* Twice over the map, there and back: a cell is as deep as the least of its neighbours and a step. */
    for (int c = 0; c < cells && s_trees; c++) s_deep[c] = s_of[c] && s_tree[s_of[c] - 1].wood ? 255 : 0;
    for (int back = 0; back < 2 && s_trees; back++)
        for (int k = 0; k < cells; k++) {
            const int c = back ? cells - 1 - k : k, x = c % w->cells_w, y = c / w->cells_w, step = back ? 1 : -1;
            for (int dy = 0; dy < 2; dy++)
                for (int dx = -1; dx < 2; dx++) {
                    const int ox = x + dx, oy = y + dy * step, far = dx && dy ? 22 : 16;
                    if (!dy && dx != step) continue;
                    if (ox < 0 || oy < 0 || ox >= w->cells_w || oy >= w->cells_h) continue;
                    const int deep = s_deep[oy * w->cells_w + ox] + (s_deep[oy * w->cells_w + ox] ? far : far / 2);
                    if (deep < s_deep[c]) s_deep[c] = (uint8_t)deep;
                }
        }
    /* Too far from any ground to have found some: what the neighbour has that lies nearest to it. */
    enum { kTimes = 4 };
    for (int time = 0; time < kTimes && s_trees; time++)
        for (int k = 0; k < cells; k++) {
            const int c = time & 1 ? cells - 1 - k : k, x = c % w->cells_w;
            if (!s_deep[c] || s_ground[c] >= 0) continue;
            const int beside[4] = { x ? c - 1 : c, x + 1 < w->cells_w ? c + 1 : c, c >= w->cells_w ? c - w->cells_w : c, c + w->cells_w < cells ? c + w->cells_w : c };
            int best = -1;
            for (int b = 0; b < 4; b++) if (s_deep[beside[b]] && s_ground[beside[b]] >= 0 && (best < 0 || s_deep[beside[b]] < s_deep[best])) best = beside[b];
            if (best >= 0) s_ground[c] = s_ground[best];
        }
}

/* How much light falls on the ground below a wood. Seen past a crown's edge there is ground, and it grows dark inwards; the wood's own leaves lay there as a carpet with corners. */
float M3dTreeGloom(const M3dWorld *w, int x, int y)
{
    static const float kFrom = 4, kWidth = 28, kLeast = 0.3f;
    const float fx = (float)(x - 8) / kCell, fy = (float)(y - 8) / kCell;
    const int x0 = (int)floorf(fx), y0 = (int)floorf(fy);
    float deep = 0;
    for (int k = 0; k < 4; k++) {
        const int cx = x0 + (k & 1), cy = y0 + (k >> 1);
        const float part = (k & 1 ? fx - (float)x0 : 1 - fx + (float)x0) * (k >> 1 ? fy - (float)y0 : 1 - fy + (float)y0);
        deep += part * s_deep[(cy < 0 ? 0 : cy >= w->cells_h ? w->cells_h - 1 : cy) * w->cells_w + (cx < 0 ? 0 : cx >= w->cells_w ? w->cells_w - 1 : cx)];
    }
    return deep <= kFrom ? 1 : 1 - (1 - kLeast) * M3dSmoothstep((deep - kFrom) / kWidth);
}

int M3dTreeAt(int cell) { return s_trees ? s_of[cell] : 0; }

/* 1: a tree's dot, *under the ground behind it. 0: none. */
int M3dTreeDot(const M3dWorld *w, const uint16_t *vram, uint32_t tiles2, int x, int y, int one, int two, int *under)
{
    const int cell = (y >> 4) * w->cells_w + (x >> 4);
    if (!M3dTreeAt(cell)) return 0;
    const Tree *t = &s_tree[s_of[cell] - 1];
    if (!(one ? t->colours >> (one >> 4) & 1 : two && t->colours >> (two >> 4) & 1)) return 0;
    int from = s_ground[cell], dx = x & 15, dy = y & 15;
    /* Shade painted on that ground: the description says where the same ground lies in the light (`clean`). */
    const int of = from < 0 ? cell : from, node = (of / w->cells_w * 4 + dy / kM3dNode) * w->nodes_w + of % w->cells_w * 4 + dx / kM3dNode;      /* the cell it is borrowed from may lie in shade, too */
    if (!w->flat && w->beside[node] && ((w->described && w->meant[node] & 16) || (w->shadows && w->meant[node] & 128 /* a room described in part */))) {
        const int to = node + w->beside[node], cx = to % w->nodes_w, cy = to / w->nodes_w;
        from = (cy >> 2) * w->cells_w + (cx >> 2), dx = (cx & 3) * kM3dNode + x % kM3dNode, dy = (cy & 3) * kM3dNode + y % kM3dNode;
    }
    const int dot = from < 0 ? 0 : M3dWorldDot(vram, tiles2, w->bg2[from], dx, dy);
    *under = dot ? dot : two ? two : one;
    return 1;
}

/* What a tree that stands alone keeps off the light: a round crown over a thin trunk. As thin as its card it threw a slab of level stripes. `from`..`to`: one strip of it, so high. */
static void Crown(M3dWorld *w, const Tree *t, int from, int to, float high)
{
    enum { kTrunk = 4, kDeepest = 28 };
    const float mid = (float)(t->x0 + t->x1) / 2, rx = (float)(t->x1 - t->x0) / 2 - 4, rz = fminf(rx * 0.7f, kDeepest), z0 = (float)t->y1 + t->ground, low = t->ground + (high - t->ground) * 0.45f;
    for (int z = (int)(z0 - rz) / kM3dNode; z <= (int)(z0 + rz) / kM3dNode; z++)
        for (int x = from / kM3dNode; x < (to + kM3dNode - 1) / kM3dNode; x++) {
            if (z < 0 || z >= w->nodes_h || x < 0 || x >= w->nodes_w) continue;
            const float dx = ((float)(x * kM3dNode + 2) - mid) / rx, dz = ((float)(z * kM3dNode + 2) - z0) / rz, in = 1 - dx * dx - dz * dz;
            float *to_top = &w->crown[z * w->nodes_w + x];
            if (in > 0) *to_top = fmaxf(*to_top, low + (high - low) * sqrtf(in));
        }
    w->tallest = fmaxf(w->tallest, high);
    if (mid + kTrunk > (float)from && mid - kTrunk < (float)to) M3dBlockShade(w, (int)mid - kTrunk, (int)mid + kTrunk, z0 - 4, z0, low);
}

void M3dTreesFoot(M3dWorld *w)
{
    for (int n = 0; n < s_trees; n++) {
        Tree *t = &s_tree[n];
        t->ground = M3dWorldLevel(w, (t->x0 + t->x1) / 2, t->y1 + 2 < w->h ? t->y1 + 2 : w->h - 1);
    }
    for (int i = 0; s_trees && i < w->nodes_w * w->nodes_h; i++) {
        const int tree = s_of[(i / w->nodes_w >> 2) * w->cells_w + (i % w->nodes_w >> 2)];
        if (tree) w->low[i] = w->high[i] = w->level[i] = s_tree[tree - 1].ground;
    }
}

void M3dTreesStand(M3dWorld *w)
{
    for (int n = 0; n < s_trees; n++) {
        Tree *t = &s_tree[n];
        /* Shadow only where it is painted: the rows of a wood cross clearings and paths, too. */
        for (int x = t->x0 & -kCell; x < t->x1; x += kCell) {
            int y = t->y0 & -kCell;
            while (y < t->y1 && (x < 0 || y < 0 || x >= w->w || y >= w->h || s_of[(y >> 4) * w->cells_w + (x >> 4)] != n + 1)) y += kCell;
            if (y >= t->y1) continue;
            const int from = x > t->x0 + 8 ? x : t->x0 + 8, to = x + kCell < t->x1 - 8 ? x + kCell : t->x1 - 8;
            if (from >= to) continue;
            const float high = t->ground + (float)(t->y1 - y) * 0.8f;
            if (t->wood) M3dBlockShade(w, from, to, (float)t->y1 + t->ground - 4, (float)t->y1 + t->ground, high);
            else Crown(w, t, from, to, high);
        }
    }
}

static int Mine(const M3dWorld *w, int n, int x, int y)
{
    const int of = s_of[(y >> 4) * w->cells_w + (x >> 4)] - 1;
    if (of == n) return 1;
    if (of < 0 || y >= s_tree[n].y0) return 0;
    for (; y < s_tree[n].y0; y += kCell) if (!s_of[(y >> 4) * w->cells_w + (x >> 4)]) return 0;
    return s_of[(y >> 4) * w->cells_w + (x >> 4)] == n + 1;      /* the crown goes on up there, it is no other tree's trunk */
}

/* How far a crown's upper edge lies below its highest leaf, for each strip of kLeaf pixels: humps as wide as the painted ones, with single leaves on them. */
static float Ragged(int strip)
{
    enum { kHump = 32 / kLeaf };
    static const unsigned char kLeaves[] = { 0, 2, 1, 3, 1, 0, 2, 4, 1, 3, 0 };
    const float at = (float)(strip % kHump * 2 + 1 - kHump) / kHump;
    return at * at * 11 + kLeaves[strip % (int)sizeof kLeaves];
}

void M3dTreesModel(const M3dWorld *w, M3dModel *m)
{
    if (s_trees) M3dBeginMesh(m, 3, 0);
    for (int n = 0; n < s_trees; n++) {
        const Tree *t = &s_tree[n];
        if (t->x0 >= w->x + w->view_w || t->x1 <= w->x || t->y0 >= w->y + w->view_h || t->y1 <= w->y) continue;
        const float z = (float)t->y1 + t->ground;
        m->now = t->wood ? kM3dBone : kM3dWidget;      /* a wood is a wall */
        /* The leaves right over it, of whatever tree, once more: seen from the side no ground shows between two rows, no crown is cut. */
        for (int y = (t->y0 - t->over) & -kCell; y < t->y1; y += kCell)
            for (int x = t->x0 & -kCell; x < t->x1; x += kCell) {
                if (x < 0 || y < 0 || x >= w->w || y >= w->h || !Mine(w, n, x, y)) continue;
                const float a = t->ground + (float)(t->y1 - y), b = a - kCell, u0 = (float)x, u1 = u0 + kCell, v0 = (float)y, v1 = v0 + kCell;
                /* Where a row is cut off although the crown goes on, above or below, it ends in leaves and not in a straight line. */
                const int first = y == ((t->y0 - t->over) & -kCell) && y >= kCell && s_of[((y >> 4) - 1) * w->cells_w + (x >> 4)];
                const int last = y + kCell >= t->y1 && (y >> 4) + 1 < w->cells_h && s_of[((y >> 4) + 1) * w->cells_w + (x >> 4)], torn = first || last;
                for (int k = 0; k < (torn ? kCell / kLeaf : 1); k++) {
                    const float l = u0 + (float)(k * kLeaf), r = torn ? l + kLeaf : u1, d = first ? Ragged(x / kLeaf + k) : 0, e = last ? Ragged(x / kLeaf + k + 5) / 2 : 0;
                    M3dQuad(m, (M3dVertex){ l, a - d, z, l, v0 + d, 1 }, (M3dVertex){ r, a - d, z, r, v0 + d, 1 }, (M3dVertex){ r, b + e, z, r, v1 - e, 1 }, (M3dVertex){ l, b + e, z, l, v1 - e, 1 });
                    /* Past the room's border the ground goes on as in a mirror (Border), and so does what stands on it: a wood ended there in an upright cut, with bare ground beside it. */
                    for (int side = 0; side < 2; side++) {
                        const float edge = (float)((side ? w->east : w->west) * kM3dNode), l2 = 2 * edge - r, r2 = 2 * edge - l, far = side ? edge - l : r - edge, k2 = 1 - far / kPast;
                        if (w->flat || far <= 0 || far >= kPast) continue;
                        M3dQuad(m, (M3dVertex){ l2, a - d, z, r, v0 + d, k2 }, (M3dVertex){ r2, a - d, z, l, v0 + d, k2 }, (M3dVertex){ r2, b + e, z, l, v1 - e, k2 }, (M3dVertex){ l2, b + e, z, r, v1 - e, k2 });
                    }
                }
            }
    }
}
