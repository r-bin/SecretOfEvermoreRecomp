/*
 * 3D maps, over and under (docs/3d/tunnels.md): the game leads people over each other. Each cell lies on one of four planes, and one that is open to the others leaves
 * everybody on his own: that is a bridge with a way below it, and a rock whose northern rim is painted over whoever walks behind it. The sheets know one floor for each
 * place, so whoever passed beneath stood on the roof for a step, and whoever walked over it fell through.
 *
 * On one plane the game's floor never ends at once. So each plane's floor is cut where it tears, and a piece that is only there because something else is painted over
 * the place takes the height of the floor it is torn from. Pieces with floor of their own keep it: stairs, steps, ledges.
 */
#include "soe_maps3d_world.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_debug_overlay.h"

enum { kTear = 9 /* pixels from node to node; a stair climbs less */, kCrumb = 16 /* nodes: a cell; nobody stands on less */, kSmall = 96, kEven = 60 };
typedef struct Piece { int first, count, own, off, near, other; } Piece;      /* own: nodes that are this plane's floor for sure; off: where one sees another height; near: the own nodes of the widest piece beside it, or beyond another that is painted */

static int WordOf(const M3dWorld *w, int i) { return w->collision[(i / w->nodes_w >> 2) * w->cells_w + (i % w->nodes_w >> 2)]; }
static int PlaneOf(int word) { return word >> 4 & 3; }
static int Passes(int word) { return word & 0x40; }
static int Open(const M3dWorld *w, int i, int plane)
{
    const int word = WordOf(w, i);
    return (Passes(word) || PlaneOf(word) == plane) && !SoeCollisionSolid(SoeCollisionFrom(word, plane), (i % w->nodes_w & 3) * kM3dNode + 2, (i / w->nodes_w & 3) * kM3dNode + 2);
}
/* The upper layer is painted over somebody of this plane here ($8F:C773). */
static int Behind(const M3dWorld *w, int i, int plane)
{
    const int cell = (i / w->nodes_w >> 2) * w->cells_w + (i % w->nodes_w >> 2), word = w->collision[cell], by = plane - PlaneOf(word);
    return w->cover[i] && w->bg1[cell] & 0x2000 && (by > 0 || (!by && !(word & 0x1000)));
}
static int Own(const M3dWorld *w, int i, int plane) { return !Passes(WordOf(w, i)) && Open(w, i, plane) && !Behind(w, i, plane); }
static int Beside(const M3dWorld *w, int i, int out[4])
{
    const int x = i % w->nodes_w;
    int n = 0;
    if (x) out[n++] = i - 1;
    if (x + 1 < w->nodes_w) out[n++] = i + 1;
    if (i >= w->nodes_w) out[n++] = i - w->nodes_w;
    if (i + w->nodes_w < w->nodes_w * w->nodes_h) out[n++] = i + w->nodes_w;
    return n;
}

/* Is it no floor of its own, but what is painted over this plane's floor, or a crumb of another's? */
static int Painted(const Piece *p)
{
    if (p->near <= 4 * p->own) return 0;
    return p->own * 2 <= kCrumb || p->count <= kCrumb || (p->own <= kSmall && (p->other || p->off * 2 >= p->count));
}

static int Plane(M3dWorld *w, int plane, const float *floor, int *piece, int *todo)
{
    const int n = w->nodes_w * w->nodes_h;
    int pieces = 0, room = 0, used = 0, torn = 0, by[4];
    Piece *all = NULL;
    for (int i = 0; i < n; i++) piece[i] = -1;
    for (int s = 0; s < n; s++) {
        if (piece[s] >= 0 || !Open(w, s, plane)) continue;
        if (pieces == room) {
            Piece *more = realloc(all, (size_t)(room = room ? 2 * room : 64) * sizeof *all);
            if (!more) { free(all); return 0; }
            all = more;
        }
        Piece *p = &all[pieces];
        *p = (Piece){ .first = used };
        todo[used++] = s, piece[s] = pieces;
        for (int k = p->first; k < used; k++) {
            const int i = todo[k];
            p->own += Own(w, i, plane), p->off += fabsf((w->cover[i] ? w->high[i] : w->low[i]) - floor[i]) > kTear;
            for (int d = Beside(w, i, by); d--;) {
                const int o = by[d], to = PlaneOf(WordOf(w, o));
                if (piece[o] < 0 && fabsf(floor[o] - floor[i]) <= kTear && Open(w, o, plane)) piece[o] = pieces, todo[used++] = o;
                if (!p->other && to != plane && fabsf(w->level[o] - floor[i]) <= kTear && Own(w, o, to)) p->other = 1;
            }
        }
        p->count = used - p->first, pieces++;
    }
    for (int more = pieces > 1; more;) {
        more = 0;
        for (int k = 0; k < used; k++)
            for (int d = Beside(w, todo[k], by); d--;) {
                const int a = piece[todo[k]], b = piece[by[d]];
                if (b < 0 || b == a) continue;
                const int wide = Painted(&all[b]) && all[b].near > all[b].own ? all[b].near : all[b].own;
                if (wide > all[a].near) all[a].near = wide, more = 1;
            }
    }
    float *own = NULL;
    for (int p = 0; p < pieces; p++) torn += Painted(&all[p]);
    if (torn && (own = malloc((size_t)n * sizeof *own)) != NULL) {
        /* The nearest height first, from the edge inward; then evened out, so a bridge between two heights leans. */
        int kept = 0, reached = 0;
        for (int p = 0; p < pieces; p++) if (Painted(&all[p])) { for (int k = 0; k < all[p].count; k++) todo[kept++] = todo[all[p].first + k]; all[p].first = -1; }
        int *way = malloc((size_t)(kept + 1) * sizeof *way);
        for (int i = 0; i < n; i++) own[i] = piece[i] >= 0 && all[piece[i]].first < 0 ? NAN : floor[i];
        for (int k = 0; way && k < kept; k++) {
            for (int d = Beside(w, todo[k], by); d-- && isnan(own[todo[k]]);) if (piece[by[d]] >= 0 && all[piece[by[d]]].first >= 0) own[todo[k]] = floor[by[d]], way[reached++] = todo[k];
        }
        for (int k = 0; k < reached; k++) for (int d = Beside(w, way[k], by); d--;) if (isnan(own[by[d]])) own[by[d]] = own[way[k]], way[reached++] = by[d];
        for (int turn = 0; turn < kEven; turn++)
            for (int k = 0; k < reached; k++) {
                float sum = 0;
                int many = 0;
                for (int d = Beside(w, way[k], by); d--;) if (piece[by[d]] >= 0) sum += own[by[d]], many++;
                own[way[k]] = sum / (float)many;
            }
        for (int k = 0; k < kept; k++) if (isnan(own[todo[k]])) own[todo[k]] = floor[todo[k]];
        free(way);
    }
    w->own[plane] = own;
    free(all);
    return own != NULL;
}

void M3dTunnels(M3dWorld *w)
{
    const size_t n = (size_t)(w->nodes_w * w->nodes_h);
    int next = 0, said = 0;
    for (int p = 0; p < 4; p++) free(w->own[p]), w->own[p] = NULL;
    for (const M3dRough *l; (l = M3dRoughOf(w->room, &next));) said |= l->kind == kRoughPlane;
    int *piece = malloc(n * sizeof *piece), *todo = malloc(n * sizeof *todo);
    float *floor = said ? malloc(n * sizeof *floor) : NULL;
    int planes = 0;
    for (int c = 0; c < w->cells_w * w->cells_h; c++) if (!Passes(w->collision[c])) planes |= 1 << PlaneOf(w->collision[c]);
    for (int p = 0; piece && todo && (floor || !said) && p < 4; p++) {
        if (!(planes >> p & 1)) continue;
        for (size_t i = 0; said && i < n; i++) floor[i] = Open(w, (int)i, p) ? M3dWorldLevelOn(w, (int)(i % (size_t)w->nodes_w) * kM3dNode + 2, (int)(i / (size_t)w->nodes_w) * kM3dNode + 2, p) : w->level[i];
        Plane(w, p, said ? floor : w->level, piece, todo);
    }
    free(piece), free(todo), free(floor);
}
