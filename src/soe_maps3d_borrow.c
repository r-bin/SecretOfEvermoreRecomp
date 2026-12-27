/*
 * 3D maps, the flights: models of the rooms, set up in the world (docs/renderer/flight.md, *Landmarks*). Many a landmark has been built before, for its own
 * room: the winged beast of the square, the ship in the cliff, the clock tower, the gate with its gargoyles, the pyramid. Here they come out of the rooms' tables
 * (soe_maps3d_shapes.inc), smaller, and with their own paint: a point (x, row z, height h) of a room is painted at (x, z - h) of its picture.
 */
#include "soe_maps3d_mason.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_faces.h"
#include "soe_maps3d_model.h"

static uint16_t HangAdd(M3dLand *l, const M3dHang *h)
{
    if (l->hangs == l->hang_room) {
        const int more = l->hang_room ? l->hang_room * 2 : 1024;
        M3dHang *p = more <= 0x10000 ? realloc(l->hang, (size_t)more * sizeof *p) : NULL;
        if (!p) return 0;
        l->hang = p, l->hang_room = more;
    }
    l->hang[l->hangs] = *h;
    return (uint16_t)l->hangs++;
}

M3dLoan M3dBorrow(M3dMason *m, M3dCut cut, float x, float z, float h, float per, int light)
{
    const M3dSheet *s = &kM3dSheet[cut];
    const M3dHang all = { .u = { per * m->c, 0, per * m->s, x - (float)s->x }, .v = { -per * m->s, -per, per * m->c, z - h - (float)s->y }, .per = per, .cut = (uint8_t)cut };
    return (M3dLoan){ m, { .look = kFaceShow, .shade = (uint8_t)light, .hang = HangAdd(m->l, &all) }, x, z, h, per };
}

static void Ours(const M3dLoan *b, const float room[3], float to[3]) { to[0] = (room[0] - b->x) / b->per, to[1] = (room[2] - b->h) / b->per, to[2] = (room[1] - b->z) / b->per; }

/* A picture whose dots (u, v) at three corners are known. The corners are the mason's own. */
static M3dHang Spanned(const M3dMason *m, const float *p[3], const float uv[3][2], M3dCut cut)
{
    M3dHang h = { .cut = (uint8_t)cut };
    float a[3], b[3], n[3], x[3], y[3];
    for (int k = 0; k < 3; k++) a[k] = p[1][k] - p[0][k], b[k] = p[2][k] - p[0][k];
    for (int k = 0; k < 3; k++) { const int i = (k + 1) % 3, j = (k + 2) % 3; n[k] = a[i] * b[j] - a[j] * b[i]; }
    const float one = 1 / M3dMost(M3dDot3(n, n), 1e-9f);
    for (int k = 0; k < 3; k++) { const int i = (k + 1) % 3, j = (k + 2) % 3; x[k] = (b[i] * n[j] - b[j] * n[i]) * one, y[k] = (n[i] * a[j] - n[j] * a[i]) * one; }
    for (int w = 0; w < 2; w++) {
        float g[3], *to = w ? h.v : h.u;
        for (int k = 0; k < 3; k++) g[k] = (uv[1][w] - uv[0][w]) * x[k] + (uv[2][w] - uv[0][w]) * y[k];
        to[0] = g[0] * m->c - g[2] * m->s, to[1] = g[1], to[2] = g[0] * m->s + g[2] * m->c, to[3] = uv[0][w] - M3dDot3(g, p[0]);
        h.per = M3dMost(h.per, sqrtf(M3dDot3(g, g)));
    }
    return h;
}

void M3dLoanSided(const M3dLoan *b, const float at[4][3])
{
    float p[4][3];
    for (int k = 0; k < 4; k++) Ours(b, at[k], p[k]);
    M3dFourSided(b->m, p[0], p[1], p[2], p[3], &b->of);
}

static float Long(const float *a, const float *b) { return sqrtf((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); }

int M3dCutPast(const M3dSheet *s, float x, float y, float dark)
{
    const int u = M3dFloor(x), v = M3dFloor(y);
    if (u < 0 || v < 0 || u >= s->w || v >= s->h) return 1;
    const uint32_t c = s->dot[0][(size_t)v * (size_t)s->w + (size_t)u];
    if ((float)((c & 255) + (c >> 8 & 255) * 2 + (c >> 16 & 255)) < dark * 4) return 1;
    return (c & 255) * 2 > (c >> 16 & 255) * 3 && (c & 255) * 4 > (c >> 8 & 255) * 5;
}

static int Past(const M3dSheet *s, const float at[4][3])
{
    float x = -(float)s->x, y = -(float)s->y;
    for (int k = 0; k < 4; k++) x += at[k][0] * 0.25f, y += (at[k][1] - at[k][2]) * 0.25f;
    return x >= 0 && y >= 0 && x < (float)s->w && y < (float)s->h && M3dCutPast(s, x, y, 0);
}

void M3dLoanFaces(const M3dLoan *b, M3dSpan in, int both)
{
    const M3dCut cut = (M3dCut)b->m->l->hang[b->of.hang].cut;
    const M3dSheet *sheet = &kM3dSheet[cut];
    const M3dFaceSaid *f;
    for (int next = 0; (f = M3dShapeFace(sheet->room, &next)) != NULL;) {
        float at[4][3], p[4][3];
        int is = !(f->how & kFaceUnseen);
        for (int k = 0; k < 4; k++) {
            is &= f->at[k][0] >= in.x0 && f->at[k][0] <= in.x1 && f->at[k][1] >= in.z0 && f->at[k][1] <= in.z1;
            for (int c = 0; c < 3; c++) at[k][c] = f->at[k][c];
            Ours(b, at[k], p[k]);
        }
        if (!is || (both && !f->paint[0] && !f->paint[1] && !f->paint[2] && Past(sheet, at))) continue;
        M3dStuff of = b->of, other = of;
        if (f->paint[2] || f->paint[0] || f->paint[1]) {
            /* It has paint from elsewhere: each half of it its own, as they need not lie in one plane. */
            const float wide = M3dMost(Long(at[0], at[1]), Long(at[3], at[2])), tall = M3dMost(Long(at[0], at[3]), Long(at[1], at[2])), w = f->paint[2], h = f->paint[3];
            float uv[4][2];
            for (int k = 0; k < 4; k++) {
                const int right = k == 1 || k == 2, low = k > 1;
                if (!f->paint[2]) uv[k][0] = at[k][0] + f->paint[0] - (float)sheet->x, uv[k][1] = at[k][1] - at[k][2] + f->paint[1] - (float)sheet->y;
                else if (f->how & kFaceStretch) uv[k][0] = (float)f->paint[0] - (float)sheet->x + (right ? w : 0), uv[k][1] = (float)f->paint[1] - (float)sheet->y + (low ? h : 0);
                else uv[k][0] = right ? wide : 0, uv[k][1] = low ? tall : 0;
            }
            M3dHang one = Spanned(b->m, (const float *[3]){ p[0], p[1], p[2] }, (const float[3][2]){ { uv[0][0], uv[0][1] }, { uv[1][0], uv[1][1] }, { uv[2][0], uv[2][1] } }, cut);
            M3dHang two = Spanned(b->m, (const float *[3]){ p[0], p[2], p[3] }, (const float[3][2]){ { uv[0][0], uv[0][1] }, { uv[2][0], uv[2][1] }, { uv[3][0], uv[3][1] } }, cut);
            if (f->paint[2] && !(f->how & kFaceStretch)) one.fold = two.fold = f->how & kFaceStraight ? 2 : 1, one.x = two.x = (float)(f->paint[0] - sheet->x), one.y = two.y = (float)(f->paint[1] - sheet->y), one.w = two.w = w, one.h = two.h = h;
            of.hang = HangAdd(b->m->l, &one), other.hang = HangAdd(b->m->l, &two);
        }
        M3dThreeSided(b->m, p[0], p[1], p[2], &of), M3dThreeSided(b->m, p[0], p[2], p[3], &other);
        if (both) M3dThreeSided(b->m, p[0], p[2], p[1], &of), M3dThreeSided(b->m, p[0], p[3], p[2], &other);
    }
}

void M3dLoanShapes(const M3dLoan *b, M3dSpan in)
{
    M3dSolid s;
    for (int next[2] = { 0, 0 }; M3dShapeSolid(kM3dSheet[b->m->l->hang[b->of.hang].cut].room, next, &s);) {
        float p[kM3dSolidCorners][3], turn = 0;
        int is = 1;
        for (int k = 0; k < s.corners; k++) is &= s.at[k][0] >= (float)in.x0 && s.at[k][0] <= (float)in.x1 && s.at[k][1] >= (float)in.z0 && s.at[k][1] <= (float)in.z1, Ours(b, s.at[k], p[k]);
        if (!is) continue;
        /* Seen from the south and above: whichever way round its corners were written down. */
        for (int k = 0; k < s.corners; k++) { const float *a = s.at[k], *c = s.at[(k + 1) % s.corners]; turn += a[0] * (c[1] - c[2]) - c[0] * (a[1] - a[2]); }
        for (int k = 1; k + 1 < s.corners; k++) if (turn > 0) M3dThreeSided(b->m, p[0], p[k], p[k + 1], &b->of); else M3dThreeSided(b->m, p[0], p[k + 1], p[k], &b->of);
    }
}

void M3dPictured(M3dMason *m, M3dCut cut, const float a[3], const float b[3], const float c[3], const float d[3], const float part[4], int light, int lamp)
{
    const M3dSheet *s = &kM3dSheet[cut];
    const float x = part ? part[0] : 0, y = part ? part[1] : 0, w = part ? part[2] : (float)s->w, h = part ? part[3] : (float)s->h;
    const M3dHang all = Spanned(m, (const float *[3]){ a, b, d }, (const float[3][2]){ { x, y }, { x + w, y }, { x, y + h } }, cut);
    const M3dStuff of = { .look = kFaceShow, .shade = (uint8_t)light, .other = lamp ? kYellow : 0, .hang = HangAdd(m->l, &all) };
    M3dFourSided(m, a, b, c, d, &of);
}

void M3dHung(M3dMason *m, M3dCut cut, const float *p[4], const float at[4], int light)
{
    const float per = at[2];
    const M3dHang all = { .u = { per * m->c, 0, per * m->s, at[0] }, .v = { -per * m->s, -per * at[3], per * m->c, at[1] }, .per = per, .cut = (uint8_t)cut };
    /* A thing has hundreds of faces under one picture. */
    const M3dHang *last = m->l->hangs ? &m->l->hang[m->l->hangs - 1] : NULL;
    const M3dStuff of = { .look = kFaceShow, .shade = (uint8_t)light, .hang = last && !memcmp(last, &all, sizeof all) ? (uint16_t)(m->l->hangs - 1) : HangAdd(m->l, &all) };
    M3dFourSided(m, p[0], p[1], p[2], p[3], &of);
}

void M3dPictureOnPart(M3dMason *m, M3dCut cut, float x0, float z0, float x1, float z1, float low, float top, const float part[4], int light, int lamp)
{
    const float a[3] = { x0, top, z0 }, b[3] = { x1, top, z1 }, c[3] = { x1, low, z1 }, d[3] = { x0, low, z0 };
    M3dPictured(m, cut, a, b, c, d, part, light, lamp);
}

void M3dPictureOn(M3dMason *m, M3dCut cut, float x0, float z0, float x1, float z1, float low, float top, int light, int lamp) { M3dPictureOnPart(m, cut, x0, z0, x1, z1, low, top, NULL, light, lamp); }
