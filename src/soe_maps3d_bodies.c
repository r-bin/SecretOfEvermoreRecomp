/*
 * 3D maps, the flights: the shapes bodies are made of (soe_maps3d_bodies.h), and the small pictures of them that stand far away.
 */
#include "soe_maps3d_bodies.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_model.h"

enum { kMostDots = 40000, kMostSides = 40000 };

M3dBody kM3dBody[kCuts];
static M3dBodyDot *s_dot;
static M3dBodySide *s_side;
const M3dBodyDot *kM3dBodyDot;
const M3dBodySide *kM3dBodySide;
static int s_dots, s_sides;
static M3dBodyLevel *s_at;

float M3dDie(int salt)
{
    uint32_t h = (uint32_t)salt * 0xCB1AB31Fu ^ 0x9E3779B9u;
    h = (h ^ h >> 13) * 0x5BD1E995u;
    return (float)((h ^ h >> 15) & 0xFFFF) / 65535.0f;
}

void M3dBodyBegin(M3dCut name, int fineness)
{
    s_at = &kM3dBody[name].level[fineness];
    *s_at = (M3dBodyLevel){ .first = s_sides, .dots = s_dots };
}

int M3dBodyDotAt(float x, float up, float z, float u, float v, float light)
{
    if (s_dots == kMostDots) return 0;
    s_dot[s_dots++] = (M3dBodyDot){ x, up, z, u, v, light };
    return s_at->count++;
}

void M3dBodySideOf(int a, int b, int c, M3dCut cut, int how)
{
    if (s_sides == kMostSides) return;
    const M3dBodyDot *d = s_dot + s_at->dots, *p = d + a, *q = d + b, *r = d + c;
    const float u[3] = { q->x - p->x, q->up - p->up, q->z - p->z }, v[3] = { r->x - p->x, r->up - p->up, r->z - p->z };
    const float n[3] = { v[1] * u[2] - v[2] * u[1], v[2] * u[0] - v[0] * u[2], v[0] * u[1] - v[1] * u[0] }, len = sqrtf(M3dDot3(n, n));
    if (len < 1e-7f) return;
    s_side[s_sides++] = (M3dBodySide){ { (uint16_t)a, (uint16_t)b, (uint16_t)c }, (uint8_t)cut, (uint8_t)how, { n[0] / len, n[1] / len, n[2] / len }, sqrtf(fabsf((q->u - p->u) * (r->v - p->v) - (q->v - p->v) * (r->u - p->u)) / len) };
    s_at->sides++;
}

M3dRect M3dPieceOf(M3dCut cut, float x0, float y0, float x1, float y1)
{
    const float x = (float)kM3dSheet[cut].x, y = (float)kM3dSheet[cut].y;
    return (M3dRect){ x + x0, y + y0, x + x1, y + y1 };
}

static M3dRect Within(M3dCut cut, M3dRect r)
{
    const M3dSheet *s = &kM3dSheet[cut];
    if (r.x1 <= r.x0) return (M3dRect){ 0, 0, (float)s->w, (float)s->h };
    return (M3dRect){ r.x0 - (float)s->x, r.y0 - (float)s->y, r.x1 - (float)s->x, r.y1 - (float)s->y };
}

/* ---- leaves ---- */

void M3dTuft(M3dCut cut, M3dRect r, const float at[3], const float facing[3], float size, float bulge, float light, int corners)
{
    const M3dRect p = Within(cut, r);
    const float flat = sqrtf(facing[0] * facing[0] + facing[2] * facing[2]), all = sqrtf(flat * flat + facing[1] * facing[1]);
    float n[3] = { facing[0] / all, facing[1] / all, facing[2] / all }, side[3] = { 1, 0, 0 };
    if (flat > 0.02f * all) side[0] = facing[2] / flat, side[2] = -facing[0] / flat;
    const float up[3] = { n[1] * side[2] - n[2] * side[1], n[2] * side[0] - n[0] * side[2], n[0] * side[1] - n[1] * side[0] };
    const float cu = (p.x0 + p.x1) * 0.5f, cv = (p.y0 + p.y1) * 0.5f, hu = (p.x1 - p.x0) * 0.5f, hv = (p.y1 - p.y0) * 0.5f, tall = size * hv / hu;
    const int mid = M3dBodyDotAt(at[0] + n[0] * bulge, at[1] + n[1] * bulge, at[2] + n[2] * bulge, cu, cv, light);
    int first = 0, before = 0;
    for (int i = 0; i <= corners; i++) {
        int d = first;
        if (i < corners) {
            const float a = ((float)i + 0.5f) * 6.2831853f / (float)corners, far = corners == 4 ? 1.4142f : 1.06f, c = cosf(a) * far, s = sinf(a) * far;
            float q[3];
            for (int k = 0; k < 3; k++) q[k] = at[k] + side[k] * c * size * 0.5f + up[k] * s * tall * 0.5f - n[k] * bulge * 0.7f;
            /* Leaves are lit from above: a tuft is darker at its lower edge. */
            d = M3dBodyDotAt(q[0], q[1], q[2], M3dClamp(cu + c * hu, p.x0, p.x1), M3dClamp(cv - s * hv, p.y0, p.y1), light * (0.88f + 0.14f * s));
        }
        if (!i) first = d; else M3dBodySideOf(mid, d, before, cut, kBothSides | kWithHoles);
        before = d;
    }
}

void M3dCrownOf(const M3dCrown *c)
{
    const int first = s_sides;
    /* Evenly over a ball, the golden angle apart. */
    for (int i = 0; i < c->many; i++) {
        const float y = 1 - (1 - c->lowest) * ((float)i + 0.35f) / (float)c->many, r = sqrtf(M3dMost(0, 1 - y * y)), a = (float)i * 2.39996f + 0.4f;
        const float n[3] = { cosf(a) * r, y, sinf(a) * r }, off = 0.9f + 0.2f * M3dDie(i * 7 + 3), at[3] = { c->x + n[0] * c->wide * off, c->up + n[1] * c->tall * off, c->z + n[2] * c->wide * off };
        const float facing[3] = { n[0], n[1] + 0.25f, n[2] };
        M3dTuft(c->cut, c->r, at, facing, c->size * (0.88f + 0.26f * M3dDie(i * 5 + 1)), c->size * 0.16f, 0.80f + 0.32f * M3dSmoothstep((y + 0.7f) / 1.7f), c->corners);
    }
    /* The dark within. */
    const M3dRect p = Within(c->cut, c->r);
    const float cu = (p.x0 + p.x1) * 0.5f, cv = (p.y0 + p.y1) * 0.5f, hu = (p.x1 - p.x0) * 0.3f, hv = (p.y1 - p.y0) * 0.3f;
    enum { kAround = 7, kRows = 3 };
    int ring[kRows][kAround];
    for (int j = 0; j < kRows; j++) for (int i = 0; i < kAround; i++) {
        const float a = ((float)i + 0.5f * (float)(j & 1)) * 6.2831853f / kAround, h = -0.75f + 0.75f * (float)j, r = j == 1 ? 0.98f : 0.62f;
        ring[j][i] = M3dBodyDotAt(c->x + cosf(a) * r * c->wide, c->up + h * c->tall, c->z + sinf(a) * r * c->wide, cu + cosf(a * 2) * hu, cv - h * hv, 0.42f + 0.10f * h);
    }
    const int top = M3dBodyDotAt(c->x, c->up + c->tall * 0.95f, c->z, cu, cv - hv, 0.55f), under = M3dBodyDotAt(c->x, c->up - c->tall * 0.95f, c->z, cu, cv + hv, 0.25f);
    for (int i = 0; i < kAround; i++) {
        const int n = (i + 1) % kAround;
        for (int j = 0; j + 1 < kRows; j++) M3dBodySideOf(ring[j][i], ring[j][n], ring[j + 1][i], c->cut, kBothSides), M3dBodySideOf(ring[j][n], ring[j + 1][n], ring[j + 1][i], c->cut, kBothSides);
        M3dBodySideOf(ring[kRows - 1][i], ring[kRows - 1][n], top, c->cut, kBothSides), M3dBodySideOf(ring[0][n], ring[0][i], under, c->cut, kBothSides);
    }
    for (int i = first; i < s_sides; i++) s_side[i].how |= kOfCrown;
}

void M3dFrond(M3dCut cut, const float at[3], float turn, float length, float rise, float fall, float wide, int parts, float light)
{
    const M3dSheet *sheet = &kM3dSheet[cut];
    const float dx = cosf(turn), dz = sinf(turn), step = length / (float)parts, w = (float)sheet->w - 1, h = (float)sheet->h;
    float p[3] = { at[0], at[1], at[2] };
    int rib = 0, left = 0, right = 0;
    for (int i = 0; i <= parts; i++) {
        const float t = (float)i / (float)parts, hang = 0.55f + 0.25f * t, u = t * w, lit = light * (0.74f + 0.30f * t);
        const float out = wide * cosf(hang), down = wide * sinf(hang);
        const int r = M3dBodyDotAt(p[0], p[1], p[2], u, 0, lit * 1.05f);
        const int l = M3dBodyDotAt(p[0] + dz * out, p[1] - down, p[2] - dx * out, u, h, lit * 0.9f), o = M3dBodyDotAt(p[0] - dz * out, p[1] - down, p[2] + dx * out, u, h, lit * 0.9f);
        if (i) {
            M3dBodySideOf(rib, left, r, cut, kBothSides | kWithHoles), M3dBodySideOf(left, l, r, cut, kBothSides | kWithHoles);
            M3dBodySideOf(rib, r, right, cut, kBothSides | kWithHoles), M3dBodySideOf(right, r, o, cut, kBothSides | kWithHoles);
        }
        rib = r, left = l, right = o;
        const float next = rise + (fall - rise) * (t + 0.5f / (float)parts);
        p[0] += dx * cosf(next) * step, p[2] += dz * cosf(next) * step, p[1] += sinf(next) * step;
    }
}

/* ---- round things, blocks and figures ---- */

/* Where round it a corner shows which column: the front is the south. */
static float Column(float a, float left, float right)
{
    const float s = cosf(a), part = acosf(M3dClamp(s, -1, 1)) / 3.14159265f;            /* 0 in the east, 1 in the west, the same before and behind */
    return right + (left - right) * part;
}

void M3dHoops(M3dCut cut, const M3dHoop *h, int hoops, int corners, int how)
{
    const M3dSheet *sheet = &kM3dSheet[cut];
    enum { kMost = 24 };
    int was[kMost], is[kMost];
    for (int j = 0; j < hoops; j++) {
        for (int i = 0; i < corners; i++) {
            const float a = (float)i * 6.2831853f / (float)corners;
            is[i] = M3dBodyDotAt(h[j].x + cosf(a) * h[j].wide, h[j].up, h[j].z + sinf(a) * h[j].deep, Column(a, h[j].left - (float)sheet->x, h[j].right - (float)sheet->x), h[j].y - (float)sheet->y, h[j].light);
        }
        for (int i = 0; i < corners && j; i++) { const int n = (i + 1) % corners; M3dBodySideOf(was[i], was[n], is[i], cut, how), M3dBodySideOf(was[n], is[n], is[i], cut, how); }
        memcpy(was, is, sizeof was);
    }
}

void M3dHoopLid(M3dCut cut, const M3dHoop *h, int corners, M3dRect r, float light, int how)
{
    const M3dRect p = Within(cut, r);
    const float cu = (p.x0 + p.x1) * 0.5f, cv = (p.y0 + p.y1) * 0.5f, hu = (p.x1 - p.x0) * 0.5f, hv = (p.y1 - p.y0) * 0.5f;
    int first = 0, before = 0;
    for (int i = 0; i < corners; i++) {
        const float a = (float)i * 6.2831853f / (float)corners;
        const int d = M3dBodyDotAt(h->x + cosf(a) * h->wide, h->up, h->z + sinf(a) * h->deep, cu + cosf(a) * hu, cv + sinf(a) * hv, light);
        if (!i) first = d;
        if (i > 1) M3dBodySideOf(first, before, d, cut, how);
        before = d;
    }
}

void M3dSlab(M3dCut cut, float x0, float z0, float x1, float z1, float low, float high, M3dRect side, M3dRect top, float light)
{
    const M3dRect s = Within(cut, side), t = Within(cut, top);
    const float x[5] = { x0, x1, x1, x0, x0 }, z[5] = { z1, z1, z0, z0, z1 };
    for (int i = 0; i < 4; i++) {
        const int a = M3dBodyDotAt(x[i], high, z[i], s.x0, s.y0, light), b = M3dBodyDotAt(x[i + 1], high, z[i + 1], s.x1, s.y0, light), c = M3dBodyDotAt(x[i + 1], low, z[i + 1], s.x1, s.y1, light), d = M3dBodyDotAt(x[i], low, z[i], s.x0, s.y1, light);
        M3dBodySideOf(a, b, c, cut, kBuilt), M3dBodySideOf(a, c, d, cut, kBuilt);
    }
    const int a = M3dBodyDotAt(x0, high, z0, t.x0, t.y0, light), b = M3dBodyDotAt(x1, high, z0, t.x1, t.y0, light), c = M3dBodyDotAt(x1, high, z1, t.x1, t.y1, light), d = M3dBodyDotAt(x0, high, z1, t.x0, t.y1, light);
    M3dBodySideOf(a, b, c, cut, kBuilt), M3dBodySideOf(a, c, d, cut, kBuilt);
}

void M3dSwollen(M3dCut cut, M3dRect r, float x, float low, float z, float per, float thick, int cell)
{
    enum { kMost = 48, kReach = 14 };
    const M3dSheet *s = &kM3dSheet[cut];
    const M3dRect p = Within(cut, r);
    const int nx = (int)((p.x1 - p.x0) / (float)cell + 0.99f), ny = (int)((p.y1 - p.y0) / (float)cell + 0.99f);
    static int at[2][kMost][kMost];
    if (nx >= kMost || ny >= kMost) return;
#define Has(u, v) ((u) >= 0 && (v) >= 0 && (u) < s->w && (v) < s->h && (float)(u) >= p.x0 && (float)(u) < p.x1 && s->dot[0][(v) * s->w + (u)] >> 31)
    for (int j = 0; j <= ny; j++) for (int i = 0; i <= nx; i++) {
        const float u = M3dLeast(p.x0 + (float)(i * cell), p.x1), v = M3dLeast(p.y0 + (float)(j * cell), p.y1);
        /* The nearest dot outside it says how thick it is here. */
        float near = kReach * kReach;
        for (int b = -kReach; b <= kReach; b++) for (int a = -kReach; a <= kReach; a++) if ((float)(a * a + b * b) < near && (float)((int)v + b) < p.y1 && !Has((int)u + a, (int)v + b)) near = (float)(a * a + b * b);
        const float in = sqrtf(near) / kReach, swell = thick * sqrtf(M3dMost(0, 1 - (1 - in) * (1 - in))) + 0.004f;
        for (int side = 0; side < 2; side++) at[side][j][i] = M3dBodyDotAt(x + (u - (p.x0 + p.x1) * 0.5f) * per, low + (p.y1 - v) * per, z + (side ? -swell : swell), u, v, side ? 0.86f : 1);
    }
    for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) for (int side = 0; side < 2; side++) {
        const int a = at[side][j][i], b = at[side][j][i + 1], c = at[side][j + 1][i + 1], d = at[side][j + 1][i];
        if (side) M3dBodySideOf(b, a, d, cut, kBuilt | kWithHoles), M3dBodySideOf(b, d, c, cut, kBuilt | kWithHoles);
        else M3dBodySideOf(a, b, c, cut, kBuilt | kWithHoles), M3dBodySideOf(a, c, d, cut, kBuilt | kWithHoles);
    }
#undef Has
}

/* ---- the small pictures ---- */

/* Seen from the side a little from above, or straight from above; without perspective, each dot the nearest there is. */
static int Portray(M3dBody *b, int view)
{
    const M3dBodyLevel *l = &b->level[kFine];
    const float k = kM3dFarWide, dip = 0.34f, c = cosf(dip), s = sinf(dip);
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
#define SeenX(d) ((d)->x * k)
#define SeenY(d) ((view == kFromAbove ? (d)->z : (d)->z * s - (d)->up * c) * k)
#define SeenNear(d) (view == kFromAbove ? (d)->up : (d)->z * c + (d)->up * s)
    for (int i = 0; i < l->count; i++) { const M3dBodyDot *d = &s_dot[l->dots + i]; x0 = M3dLeast(x0, SeenX(d)), x1 = M3dMost(x1, SeenX(d)), y0 = M3dLeast(y0, SeenY(d)), y1 = M3dMost(y1, SeenY(d)); }
    const int left = M3dFloor(x0), top = M3dFloor(y0), w = M3dCeil(x1) - left + 1, h = M3dCeil(y1) - top + 1;
    M3dSheet *to = &b->far[view];
    free(to->dot[0]);
    memset(to, 0, sizeof *to);
    float *near = malloc((size_t)(w * h) * sizeof *near);
    uint32_t *out = to->dot[0] = calloc((size_t)(w * h), sizeof *out);
    if (!near || !out) { free(near); return 0; }
    for (int i = 0; i < w * h; i++) near[i] = -1e9f;
    int row = 0;
    for (int i = l->first; i < l->first + l->sides; i++) {
        const M3dBodySide *f = &s_side[i];
        const M3dSheet *sheet = &kM3dSheet[f->cut];
        const M3dBodyDot *p = &s_dot[l->dots + f->dot[0]], *q = &s_dot[l->dots + f->dot[1]], *r = &s_dot[l->dots + f->dot[2]];
        const float ax = SeenX(p) - (float)left, ay = SeenY(p) - (float)top, bx = SeenX(q) - (float)left, by = SeenY(q) - (float)top, cx = SeenX(r) - (float)left, cy = SeenY(r) - (float)top;
        const float area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
        if (fabsf(area) < 1e-3f || (area < 0 && !(f->how & kBothSides))) continue;
        row = sheet->row;
        for (int y = M3dFloor(M3dLeast(ay, M3dLeast(by, cy))); y <= M3dFloor(M3dMost(ay, M3dMost(by, cy))); y++) for (int x = M3dFloor(M3dLeast(ax, M3dLeast(bx, cx))); x <= M3dFloor(M3dMost(ax, M3dMost(bx, cx))); x++) {
            const float px = (float)x + 0.5f - ax, py = (float)y + 0.5f - ay, v = (px * (cy - ay) - py * (cx - ax)) / area, g = ((bx - ax) * py - (by - ay) * px) / area, e = 1 - v - g;
            if (v < 0 || g < 0 || e < 0 || x < 0 || y < 0 || x >= w || y >= h) continue;
            const float d = SeenNear(p) * e + SeenNear(q) * v + SeenNear(r) * g, lit = p->light * e + q->light * v + r->light * g;
            const int tu = (int)M3dClamp(p->u * e + q->u * v + r->u * g, 0, (float)sheet->w - 1), tv = (int)M3dClamp(p->v * e + q->v * v + r->v * g, 0, (float)sheet->h - 1);
            const uint32_t ink = sheet->dot[0][tv * sheet->w + tu];
            if (d <= near[y * w + x] || ((f->how & kWithHoles) && !(ink >> 31))) continue;
            near[y * w + x] = d;
            uint32_t packed = 0xFF000000u;
            for (int n = 0; n < 24; n += 8) packed |= (uint32_t)M3dLeast((float)(ink >> n & 255) * lit, 255) << n;
            out[y * w + x] = packed;
        }
    }
    free(near);
#undef SeenX
#undef SeenY
#undef SeenNear
    to->w = w, to->h = h, to->row = row, to->foot = -(float)left, b->sole[view] = (float)(top + h);
    return M3dSheetHalves(to);
}

typedef struct Portraying { uint8_t bad[kM3dBands]; } Portraying;
static void PortrayBand(int band, int bands, void *data)
{
    Portraying *p = data;
    for (int i = band; i < kCuts; i += bands) for (int v = 0; v < kFarViews; v++) if (kM3dBody[i].tall > 0 && !kM3dBody[i].stays && !Portray(&kM3dBody[i], v)) p->bad[band] = 1;
}

static void Measure(M3dBody *b)
{
    const M3dBodyLevel *l = &b->level[kFine];
    for (int i = 0; i < l->count; i++) { const M3dBodyDot *d = &s_dot[l->dots + i]; b->tall = M3dMost(b->tall, d->up), b->reach = M3dMost(b->reach, sqrtf(d->x * d->x + d->z * d->z)); }
}

int M3dBodiesMake(const uint8_t *rom)
{
    static const uint8_t *made;
    static int good;
    if (made == rom && rom) return good;
    if (!s_dot) s_dot = malloc(kMostDots * sizeof *s_dot);
    if (!s_side) s_side = malloc(kMostSides * sizeof *s_side);
    if (!s_dot || !s_side || !M3dFloraLeaves()) return 0;
    kM3dBodyDot = s_dot, kM3dBodySide = s_side;
    s_dots = s_sides = 0;
    for (int i = 0; i < kCuts; i++) kM3dBody[i].tall = kM3dBody[i].reach = 0, memset(kM3dBody[i].level, 0, sizeof kM3dBody[i].level);
    for (int f = 0; f < kFineness; f++) M3dFloraShape(f), M3dFigureShape(f);
    for (int i = 0; i < kCuts; i++) Measure(&kM3dBody[i]);
    static Portraying p;
    memset(&p, 0, sizeof p);
    M3dParallel(PortrayBand, &p);
    made = rom, good = s_dots < kMostDots && s_sides < kMostSides;
    for (int i = 0; i < kM3dBands; i++) good &= !p.bad[i];
    return good;
}
