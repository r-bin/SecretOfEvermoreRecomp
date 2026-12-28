/*
 * 3D maps, basins (docs/renderer/pipes.md): the deep vessels the half pipes run into and out of.
 *
 * In the picture one is a flat ring round a black hole. It is a vessel with a round-cornered rim as wide as a pipe's flange, a wall down to the rock outside, a wall
 * down into the dark inside, and water that falls from the end of every pipe that runs into it. Where a pipe passes its rim there is no rim, and its walls end below
 * the pipe: nothing is open between the two. The graphics of its four corners say where one is (soe_maps3d_forms.inc), so no room is named here.
 */
#include "soe_maps3d_props.h"

#include <math.h>

#include "soe_maps3d_forms.inc"

enum { kCell = 16, kMost = 24, kRound = 32 /* its corners */, kRoundSouth = 23, kSide = 384 /* points round it */ };
#define kRim 7.5f
#define kBottom 2.0f             /* so far above the ground it ends in the dark */

typedef struct Basin { float x0, x1, z0, z1, h, ground; } Basin;       /* its rim in the picture, how high it is, and the rock it stands on */
static struct { Basin of[kMost]; int n; } s;

static int In(const uint32_t *list, int n, uint32_t graphic)
{
    for (int i = 0; i < n; i++) if (list[i] == graphic) return 1;
    return 0;
}
#define KNOWN(list, graphic) In(list, (int)(sizeof(list) / sizeof *(list)), graphic)

int M3dBasinsFind(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1)
{
    enum { kWide = 10, kTall = 14, kFar = 240 };
    const int cw = w->cells_w, ch = w->cells_h, gw = w->nodes_w;
    s.n = 0;
    for (int c = 0; c < cw * ch && s.n < kMost; c++) {
        const int cx = c % cw, cy = c / cw;
        int east = 0, south = 0;
        if (!w->bg1[c] || !KNOWN(kBasinNorth, M3dGraphicHash(vram, tiles1, w->bg1[c]))) continue;
        for (int k = 3; k < kWide && !east && cx + k < cw; k++) if (w->bg1[c + k] && KNOWN(kBasinNorth, M3dGraphicHash(vram, tiles1, w->bg1[c + k]))) east = cx + k;
        if (!east) continue;
        for (int k = 2; k < kTall && !south && cy + k < ch; k++) if (w->bg1[c + k * cw] && KNOWN(kBasinSouth, M3dGraphicHash(vram, tiles1, w->bg1[c + k * cw]))) south = cy + k;
        Basin b = { (float)(cx * kCell) + 0.7f, (float)((east + 1) * kCell) - 0.7f, (float)(cy * kCell) + 0.7f, (float)(south * kCell + kRoundSouth) - 0.7f, 0, 0 };
        /* A pipe is laid over its southern rim: it goes on to below that. */
        for (int down = 2 * kCell; !south && down < kFar; down += 4) if (M3dGutterBelow(w, (b.x0 + b.x1) / 2, b.z0 + (float)down) >= 0) { b.z1 = b.z0 + (float)down + 10; break; }
        if (b.z1 < b.z0 + 2 * kCell) continue;
        /* Its rim and the rock beside it, all along its sides: a pipe may cover either. */
        b.ground = b.h = w->low[(cy * 4 + 10) * gw + cx * 4 + 1];
        for (int y = cy * 4 + 9; y < (int)b.z1 / kM3dNode - 6; y++)
            for (int k = 0; k < 2; k++) {
                const int x = k ? (east + 1) * 4 : cx * 4 - 1, out = x + (k ? 2 : -2);
                b.h = fmaxf(b.h, fmaxf(w->low[y * gw + x + (k ? -2 : 2)], w->high[y * gw + x + (k ? -2 : 2)]));
                if (out >= 0 && out < gw) b.ground = fminf(b.ground, w->low[y * gw + out]);
            }
        if (b.h < b.ground + 16) continue;
        s.of[s.n++] = b, c += east - cx;
    }
    return s.n;
}

/* So far around its rim, 0 to 1, a point of its outline, `in` dots inside of it. */
static void Outline(const Basin *b, int corner, float turn, float in, float *x, float *z)
{
    static const float kFlat = 2 / 1.8f;       /* its corners are a little fuller than a circle's are */
    const int east = corner == 1 || corner == 2, south = corner >= 2;
    const float rx = kRound - in, rz = (south ? kRoundSouth : kRound) - in, a = turn * 3.14159265f / 2, along = powf(fmaxf(0, sinf(a)), kFlat), up = powf(fmaxf(0, cosf(a)), kFlat);
    /* turn 0: at its northern or southern edge; 1: at its side */
    *x = east ? b->x1 - in - rx + rx * along : b->x0 + in + rx - rx * along;
    *z = south ? b->z1 - in - rz + rz * up : b->z0 + in + rz - rz * up;
}

typedef struct Point { float ox, oz, ix, iz, arc; } Point;       /* on its outer edge, on its inner edge, how far round it is */

/* Clockwise from its north-western corner's side. */
static int Points(const Basin *b, Point *p)
{
    enum { kTurn = 6, kStep = 4 };
    int n = 0;
    for (int corner = 0; corner < 4; corner++) {
        for (int k = 0; k <= kTurn; k++) {
            const float t = (float)(corner & 1 ? k : kTurn - k) / kTurn;
            Outline(b, corner, t, 0, &p[n].ox, &p[n].oz), Outline(b, corner, t, kRim, &p[n].ix, &p[n].iz), n++;
        }
        Point to, *from = &p[n - 1];
        const int next = (corner + 1) & 3;
        Outline(b, next, next & 1 ? 0.0f : 1.0f, 0, &to.ox, &to.oz), Outline(b, next, next & 1 ? 0.0f : 1.0f, kRim, &to.ix, &to.iz);
        /* The straight edge in between, in steps of the grid the pipes are laid on. */
        const float a = corner & 1 ? from->oz : from->ox, e = corner & 1 ? to.oz : to.ox, way = e > a ? 1.0f : -1.0f;
        for (float at = way > 0 ? floorf(a / kStep + 1) * kStep : ceilf(a / kStep - 1) * kStep; (e - at) * way > 0.5f && n < kSide - kTurn - 2; at += way * kStep, n++) {
            p[n] = p[n - 1];
            if (corner & 1) p[n].oz = p[n].iz = at; else p[n].ox = p[n].ix = at;
        }
    }
    p[n++] = p[0];
    p[0].arc = 0;
    for (int i = 1; i < n; i++) p[i].arc = p[i - 1].arc + hypotf(p[i].ox - p[i - 1].ox, p[i].oz - p[i - 1].oz);
    return n;
}

int M3dBasinAt(float x, float row)
{
    for (int k = 0; k < s.n; k++) {
        const Basin *b = &s.of[k];
        if (x < b->x0 || x > b->x1 || row < b->z0 || row > b->z1) continue;
        const float rz = row < b->z0 + kRound ? kRound : kRoundSouth;
        const float dx = fmaxf(0, fmaxf(b->x0 + kRound - x, x - (b->x1 - kRound))) / kRound, dz = fmaxf(0, fmaxf(b->z0 + kRound - row, row - (b->z1 - kRoundSouth))) / rz;
        if (powf(dx, 1.8f) + powf(dz, 1.8f) <= 1) return k + 1;
    }
    return 0;
}

int M3dBasinNode(int within, float x, float row, float *h, float *ground)
{
    for (int k = 0; k < s.n; k++) {
        const Basin *b = &s.of[k];
        if (x < b->x0 - 1 || x > b->x1 + 1 || row < b->z0 - 1 || row > b->z1 + (within ? 0 : 24)) continue;
        *h = b->h, *ground = b->ground;
        return k + 1;
    }
    return 0;
}

static float Folded(float t, float width) { const float r = fmodf(t, 2 * width); return r < width ? r : 2 * width - r; }

/* The water that falls from the end of a pipe: the game painted it falling. */
void M3dPipeFall(M3dModel *m, const M3dPipeEnd *e, float ground)
{
    enum { kParts = 5, kLong = 42 };
    const float half = 6.5f, from = e->h - e->water, all = from - ground;
    M3dVertex last[2];
    for (int i = 0; i <= kParts; i++) {
        const float t = (float)i / kParts, out = 9 * sqrtf(t), y = from - all * t;
        M3dVertex now[2];
        for (int k = 0; k < 2; k++) {
            const float o = k ? half : -half;
            now[k] = e->dz ? (M3dVertex){ e->x + o, y, e->row + (float)e->dz * out + e->h, e->x + o, e->row + 1 + kLong * t, 1 }
                           : (M3dVertex){ e->x + (float)e->dx * out, y, e->row + o + e->h, e->x + (float)e->dx * (5 + 6 * t) + o * 0.35f, e->row - 1 + kLong * t, 1 };
        }
        if (i) M3dQuad(m, last[0], last[1], now[1], now[0]);
        last[0] = now[0], last[1] = now[1];
    }
}

void M3dBasinsModel(const M3dWorld *w, M3dModel *m)
{
    static Point p[kSide];
    for (int k = 0; k < s.n; k++) {
        const Basin *b = &s.of[k];
        const float x0 = floorf(b->x0), z0 = floorf(b->z0), deep = b->h - b->ground - kBottom, mx = (b->x0 + b->x1) / 2, mz = (b->z0 + b->z1) / 2;
        if (b->x1 <= (float)w->x || b->z1 + b->h <= (float)w->y || b->x0 >= (float)(w->x + w->view_w) || b->z0 >= (float)(w->y + w->view_h)) continue;
        const int n = Points(b, p);
        for (int i = 0; i + 1 < n; i++) {
            const Point *q[2] = { &p[i], &p[i + 1] };
            const float ox = (q[0]->ox + q[1]->ox) / 2, oz = (q[0]->oz + q[1]->oz) / 2, ix = (q[0]->ix + q[1]->ix) / 2, iz = (q[0]->iz + q[1]->iz) / 2;
            const int over = M3dGutterBelow(w, ox, oz) >= 0, over_in = M3dGutterBelow(w, ix, iz) >= 0, north = iz < b->z0 + kRound && !over_in && M3dGutterBelow(w, ix, iz + deep * 0.6f) < 0 && M3dGutterBelow(w, ix, iz + deep) < 0;       /* where a pipe comes in from the side its paint is not the wall's */
            M3dVertex rim[4], out[4], in[4], dark[3];
            for (int j = 0; j < 2; j++) {
                const Point *a = q[j];
                /* Its wall has the paint of the northern one, that the game shows: beside the corner, where no water falls. */
                const float u = x0 + 19 + Folded(a->arc, 8), face = fabsf(q[1]->ox - q[0]->ox) > fabsf(q[1]->oz - q[0]->oz) ? oz > mz ? 0.8f : 0.45f : 0.6f;
                /* a hair off the middle of the step: what is asked is this step's pipe, not that beside it */
                const float below = over ? fmaxf(0, M3dGutterBelow(w, a->ox + (ox - a->ox) * 0.02f, a->oz + (oz - a->oz) * 0.02f)) : 0, below_in = over_in ? fmaxf(0, M3dGutterBelow(w, a->ix + (ix - a->ix) * 0.02f, a->iz + (iz - a->iz) * 0.02f)) : 0;
                rim[j] = (M3dVertex){ a->ox, b->h, a->oz + b->h, a->ox, a->oz, 1 }, rim[3 - j] = (M3dVertex){ a->ix, b->h, a->iz + b->h, a->ix, a->iz, 1 };
                out[j] = (M3dVertex){ a->ox, b->h - below, a->oz + b->h, u, z0 + 9 + below / 3, face }, out[3 - j] = (M3dVertex){ a->ox, b->ground, a->oz + b->h, u, z0 + 25, face * 0.6f };
                in[j] = (M3dVertex){ a->ix, b->h - below_in, a->iz + b->h, north ? a->ix : u, north ? a->iz + 0.5f + below_in : z0 + 10 + below_in, 1 };
                in[3 - j] = (M3dVertex){ a->ix, b->h - deep, a->iz + b->h, north ? a->ix : u, north ? a->iz + 0.5f + fminf(deep, 46) : z0 + 46, 0.5f };
                dark[j] = (M3dVertex){ a->ix, b->h - deep, a->iz + b->h, x0 + 24, z0 + 44, 0.1f };
            }
            if (!over || !over_in) M3dQuad(m, rim[0], rim[1], rim[2], rim[3]);
            M3dQuad(m, out[0], out[1], out[2], out[3]), M3dQuad(m, in[0], in[1], in[2], in[3]);
            dark[2] = (M3dVertex){ mx, b->h - deep, mz + b->h, x0 + 24, z0 + 44, 0.1f };
            M3dTriangle(m, dark[0], dark[1], dark[2]);
        }
        M3dPipeEnd e;
        for (int at = 0; (at = M3dGutterEnd(w, at, &e)) != 0;) if (e.wet && M3dBasinAt(e.x + (float)e.dx * 4, e.row + (float)e.dz * 4) == k + 1) M3dPipeFall(m, &e, b->ground + kBottom);
    }
}

/* It stops light. */
void M3dBasinsStand(M3dWorld *w)
{
    const int gw = w->nodes_w;
    for (int k = 0; k < s.n; k++) {
        const Basin *b = &s.of[k];
        for (int y = (int)b->z0 / kM3dNode; y <= (int)b->z1 / kM3dNode; y++)
            for (int x = (int)b->x0 / kM3dNode; x <= (int)b->x1 / kM3dNode; x++) {
                const int z = y + (int)b->h / kM3dNode;
                if (x >= gw || z >= w->nodes_h || M3dBasinAt((float)(x * kM3dNode + 2), (float)(y * kM3dNode + 2)) != k + 1) continue;
                w->top[z * gw + x] = fmaxf(w->top[z * gw + x], b->h), w->top_down[z * gw + x] = fmaxf(w->top_down[z * gw + x], b->h), w->tallest = fmaxf(w->tallest, b->h);
            }
    }
}
