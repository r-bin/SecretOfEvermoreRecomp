/*
 * 3D maps, indoors (docs/renderer/README.md §5): a floor, the wall around it, and what stands on the floor. The outline
 * and the wall's height are measured per pixel column from the room with its furniture carried out. A thing whose shape
 * nobody knows stays the flat picture it is.
 */
#include "soe_maps3d_model.h"
#include "soe_maps3d_props.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { kMaxWidth = kM3dMaxCells * 16, kRingMax = kMaxWidth + 8, kBodyTurn = 32 };

/* Per column from x0 to x0 + n - 1: the wall's foot, the room's front edge, and whether the wall is drawn whole. */
typedef struct Shell { int x0, n, height, clean0, clean1; float back[kMaxWidth], front[kMaxWidth]; uint8_t whole[kMaxWidth]; } Shell;

static int ByValue(const void *a, const void *b)
{
    const float d = *(const float *)a - *(const float *)b;
    return d < 0 ? -1 : d > 0;
}

static float Median(const float *v, int n)
{
    float sorted[kMaxWidth];
    memcpy(sorted, v, (size_t)n * sizeof *v);
    qsort(sorted, (size_t)n, sizeof *sorted, ByValue);
    return sorted[n >> 1];
}

/* A median and then a mean over 2r+1 values: outliers go, steps become slopes. */
static void Smooth(float *v, int n, int r)
{
    float m[kMaxWidth];
    for (int i = 0; i < n; i++) {
        const int a = i > r ? i - r : 0, b = i + r + 1 < n ? i + r + 1 : n;
        m[i] = Median(v + a, b - a);
    }
    for (int i = 0; i < n; i++) {
        const int a = i > r ? i - r : 0, b = i + r + 1 < n ? i + r + 1 : n;
        float sum = 0;
        for (int k = a; k < b; k++) sum += m[k];
        v[i] = sum / (float)(b - a);
    }
}

static int IsColour(int dot, int row, unsigned colours) { return dot && dot >> 4 == row && (colours >> (dot & 15) & 1); }

static int MeasureShell(Shell *sh, const M3dScene *s, const M3dProfile *p)
{
    float tall[kMaxWidth], full[kMaxWidth], middle[kMaxWidth];
    int n = 0;
    for (int x = 16; x < s->w - 16; x++) {
        int top = -1, foot = -1, edge = -1, w_back = -1;
        for (int y = 0; y < s->h; y++) {
            const int wall = IsColour(s->dots2[y * s->w + x], p->wall.row, p->wall.colours);
            if (wall) { if (top < 0) top = y; foot = y; }
            if (M3dOpen(s, x, y)) edge = y;
            /* Ignore interior furniture notches when tracing the outer hut wall perimeter:
             * start the northern wall at the first painted floor pixel (or collision if painted floor is missing). */
            if (w_back < 0 && (IsColour(M3dCleanDot(s, x, y), p->ground.row, p->ground.colours) || (foot >= 0 && y > foot))) w_back = y;
        }
        /* Match the southern curved wall 100% to the walkable collision boundary,
         * and keep the northern curved wall smooth around the hut without wrapping behind the pots/gourds. */
        if (edge < 0) continue;
        if (w_back < 0) { for (int y = 0; y <= edge; y++) if (M3dOpen(s, x, y)) { w_back = y; break; } }
        if (w_back < 0 || edge <= w_back) continue;
        if (!n) sh->x0 = x;
        for (; n < x - sh->x0; n++) tall[n] = tall[n - 1], sh->back[n] = sh->back[n - 1], sh->front[n] = sh->front[n - 1];
        const int draw_foot = foot >= 0 ? foot : w_back;
        const int draw_top = top >= 0 && top <= draw_foot ? top : (w_back > 76 ? w_back - 76 : 0);
        tall[n] = (float)(draw_foot + 1 - draw_top);
        sh->back[n] = (float)(foot >= 0 ? foot + 1 : w_back);
        sh->front[n] = (float)(edge + 1);
        n++;
    }
    if (n < 64) return 0;
    sh->n = n;
    int count = 0;
    for (int i = n / 4 + 1; i < n - n / 4; i++) middle[count++] = tall[i];
    sh->height = (int)roundf(Median(middle, count));
    if (sh->height < 64) sh->height = 76;
    for (int i = 0; i < n; i++) full[i] = tall[i] >= (float)(sh->height - 6);
    Smooth(full, n, 4);
    int from = n, to = -1;
    for (int i = 0; i < n; i++) if (full[i] > 0.5f) { if (from == n) from = i; to = i; }
    for (int i = 0; i < n; i++) sh->whole[i] = i >= from && i <= to;
    Smooth(sh->back, n, 4);
    /* Do NOT smooth or shrink sh->front inward: it must stay 100% outside the bottom collision boundary. */

    /* The clean stretch, repeated where the game shows no wall: the longest run without a window's glow or a steep turn. */
    int start = 0;
    sh->clean0 = sh->clean1 = 0;
    for (int i = 0; i < n; i++) {
        int lit = 0;
        for (int k = 0; k < s->parts; k++)
            lit |= s->part[k].kind == kPartLight && sh->x0 + i >= (s->part[k].x0 & ~15) - 16 && sh->x0 + i < (s->part[k].x1 | 15) + 17;
        if ((i > 2 && fabsf(sh->back[i] - sh->back[i - 2]) > 3) || !sh->whole[i] || lit) { start = i + 1; continue; }
        if (i - start > sh->clean1 - sh->clean0) sh->clean0 = start, sh->clean1 = i;
    }
    return sh->height >= 16 && sh->clean1 > sh->clean0;
}

/* 1 in the open, darker towards the wall. Not round standing things: they throw their own shadow, and shade laid here stayed when they were hidden. */
static M3dVertex FloorPoint(const Shell *sh, float x, float z)
{
    const int i = (int)M3dClamp(roundf(x - (float)sh->x0), 0, (float)sh->n - 1);
    const float light = fminf(1, 0.55f + fmaxf(0, z - sh->back[i]) / 40);
    return (M3dVertex){ x, 0, z, x, z, light };
}

static void Floor(M3dModel *m, const M3dScene *s, const Shell *sh, const M3dProfile *p)
{
    const int t = M3dAddTexture(m, 0, 0, s->w, s->h);
    if (t < 0) return;
    const int32_t clean = (int32_t)(kM3dClean * M3dPixels(s));
    for (int y = 0; y < s->h; y++)
        for (int x = 0; x < s->w; x++) {
            /* A rug is paint on the floor. */
            const int o = y * s->w + x, part = s->part_of[(y >> 4) * s->cells_w + (x >> 4)] - 1;
            m->texture[t].source[o] = part >= 0 && s->part[part].kind == kPartFlat && s->dots1[o] ? o : clean + o;
        }
    const int bare = M3dAddTexture(m, 0, 0, s->w, s->h);      /* what is shown where the rug is hidden */
    if (bare >= 0) { m->plain = bare + 1; for (int32_t o = 0; o < s->w * s->h; o++) m->texture[bare].source[o] = clean + o; }
    M3dBeginMesh(m, t, 0);
    for (int i = 0; i + 1 < sh->n; i++) {
        const int x = sh->x0 + i, door = x >= p->door0 && x < p->door1;
        const float f0 = door ? (float)s->h : sh->front[i], f1 = door ? (float)s->h : sh->front[i + 1];
        const float b0 = sh->back[i], b1 = sh->back[i + 1];
        const int rows = (int)fmaxf(1, ceilf((f0 - b0) / 4));
        for (int k = 0; k < rows; k++) {
            const float a = (float)k / (float)rows, b = (float)(k + 1) / (float)rows, x0 = (float)x, x1 = x0 + 1;
            m->now = kM3dBone;
            for (int y = (int)(b0 + (f0 - b0) * a); y < b0 + (f0 - b0) * b && y < s->h; y++) {      /* with one dot of the rug in it, it is the rug */
                const int part = y >= 0 ? s->part_of[(y >> 4) * s->cells_w + (x >> 4)] - 1 : -1;
                if (part >= 0 && s->part[part].kind == kPartFlat && s->dots1[y * s->w + x]) m->now = kM3dAdorns;
            }
            M3dQuad(m, FloorPoint(sh, x0, b0 + (f0 - b0) * a), FloorPoint(sh, x1, b1 + (f1 - b1) * a),
                    FloorPoint(sh, x1, b1 + (f1 - b1) * b), FloorPoint(sh, x0, b0 + (f0 - b0) * b));
        }
    }
    /* South of where one walks the picture goes on, its rim and the black round it, and beyond the picture's end black as far as the southern wall. */
    M3dBeginMesh(m, t, 0);
    for (int i = 0; i + 1 < sh->n; i++) {
        const float x0 = (float)(sh->x0 + i), x1 = x0 + 1, h = (float)s->h, f0 = sh->front[i], f1 = sh->front[i + 1];
        if (x0 < p->door0 || x0 >= p->door1) M3dQuad(m, (M3dVertex){ x0, 0, f0, x0, f0, 1 }, (M3dVertex){ x1, 0, f1, x1, f1, 1 }, (M3dVertex){ x1, 0, h, x1, h, 1 }, (M3dVertex){ x0, 0, h, x0, h, 1 });
        const float to = fmaxf(f0, f1) + (float)sh->height + 2;
        if (to > h) M3dQuad(m, (M3dVertex){ x0, 0, h, 0, 0, 0 }, (M3dVertex){ x1, 0, h, 0, 0, 0 }, (M3dVertex){ x1, 0, to, 0, 0, 0 }, (M3dVertex){ x0, 0, to, 0, 0, 0 });
    }
}

/* One stretch of wall, from point a to point b on the ground. */
typedef struct Stretch { float xa, za, xb, zb, along, length; int drawn; } Stretch;

static M3dVertex WallPoint(const Shell *sh, const Stretch *w, float t, float y)
{
    const float x = w->xa + (w->xb - w->xa) * t, z = w->za + (w->zb - w->za) * t;
    /* A soft light from the north-west keeps the round shape readable. */
    const float facing = ((w->zb - w->za) * 0.35f + (w->xb - w->xa) * 0.65f) / w->length;
    const float light = (0.8f + 0.2f * facing) * (0.7f + 0.3f * fminf(1, y / 24));
    if (w->drawn) return (M3dVertex){ x, y, z, x, z - y, light };
    const float span = (float)(sh->clean1 - sh->clean0), wave = fmodf(w->along + w->length * t, 2 * span);
    const float c = (float)sh->clean0 + (wave < span ? wave : 2 * span - wave);
    return (M3dVertex){ x, y, z, (float)sh->x0 + c, sh->back[(int)roundf(c)] - y, light };
}

static void Black(M3dModel *m, float xa, float za, float xb, float zb, float cap)
{
    for (float y = 0; y < cap; y += 8) {
        const float hi = fminf(y + 8, cap);
        M3dQuad(m, (M3dVertex){ xa, y, za, 0.5f, 0.5f, 0 }, (M3dVertex){ xa, hi, za, 0.5f, 0.5f, 0 }, (M3dVertex){ xb, hi, zb, 0.5f, 0.5f, 0 }, (M3dVertex){ xb, y, zb, 0.5f, 0.5f, 0 });
    }
}

/* The wall all the way round. The game shows the back of it only, painted; in the south one looks over it into the hut. */
static void Wall(M3dModel *m, const M3dScene *s, const Shell *sh, const M3dProfile *p)
{
    static float ring[kRingMax][2];
    int points = 0;
    const int n = sh->n;
    const float left = (float)sh->x0, right = (float)(sh->x0 + n - 1);
#define PUT(X, Z) (ring[points][0] = (X), ring[points][1] = (Z), points++)
    for (int i = 0; i < n; i += 2) PUT(left + (float)i, sh->back[i]);
    PUT(right, sh->back[n - 1]);
    const int seen = points;
    for (int i = n - 1; i >= 0; i -= 2) PUT(left + (float)i, sh->front[i]);
    PUT(left, sh->front[0]);
    PUT(ring[0][0], ring[0][1]);
#undef PUT
    const int t = M3dAddTexture(m, 0, 0, s->w, s->h);
    if (t < 0) return;
    const int32_t clean = (int32_t)(kM3dClean * M3dPixels(s));
    for (int32_t o = 0; o < s->w * s->h; o++) m->texture[t].source[o] = clean + o;
    /* Black that covers whoever stands behind it. */
    const int tb = M3dAddTexture(m, 0, 0, 2, 2);
    if (tb >= 0) {
        const int32_t bg2 = (int32_t)(kM3dBg2 * M3dPixels(s));
        int32_t solid_o = bg2 + 16;
        for (int32_t o = 0; o < s->w * s->h; o++) if (s->dots2[o]) { solid_o = bg2 + o; break; }
        for (int k = 0; k < 4; k++) m->texture[tb].source[k] = solid_o;
    }
    M3dBeginMesh(m, t, 0);
    float along = 0, met[2] = { 0, 0 };      /* the hide's place at both southern corners, east and west */
    for (int i = 0; i + 1 < points; i++) {
        Stretch w = { ring[i][0], ring[i][1], ring[i + 1][0], ring[i + 1][1], along, 0, 0 };
        w.length = hypotf(w.xb - w.xa, w.zb - w.za);
        if (i == points - 2) met[1] = along;
        along += w.length;
        if (i == seen - 1) met[0] = along;
        if (w.length <= 0 || (i >= seen && i != points - 2)) continue;      /* the last one closes the ring in the west */
        const int c0 = i * 2 < n ? i * 2 : n - 1, c1 = i * 2 + 2 < n ? i * 2 + 2 : n - 1;
        w.drawn = i + 1 < seen && w.length < 5 && sh->whole[c0] && sh->whole[c1];
        const int steps = w.drawn ? 1 : (int)fmaxf(1, ceilf(w.length / 4));
        for (int k = 0; k < steps; k++) {
            const float a = (float)k / (float)steps, b = (float)(k + 1) / (float)steps;
            for (float y = 0; y < (float)sh->height; y += 8) {
                const float lo = y, hi = y + 8 < (float)sh->height ? y + 8 : (float)sh->height;
                M3dQuad(m, WallPoint(sh, &w, a, lo), WallPoint(sh, &w, a, hi), WallPoint(sh, &w, b, hi), WallPoint(sh, &w, b, lo));
            }
        }
    }
    /* Beside the hidden floor the side walls go on in their own hide and lose their light on the way to the southern wall, as the game lets them end in the dark. */
    const float cap = (float)sh->height, turn[2][2] = { { ring[seen][0], ring[seen][1] }, { ring[points - 2][0], ring[points - 2][1] } };
    for (int k = 0; k < 2; k++) {
        const Stretch w = k ? (Stretch){ turn[k][0], turn[k][1] + cap, turn[k][0], turn[k][1], met[k] - cap, cap, 0 } : (Stretch){ turn[k][0], turn[k][1], turn[k][0], turn[k][1] + cap, met[k], cap, 0 };
        for (float a = 0; a < 1; a += 1 / 16.0f) for (float y = 0; y < cap; y += 8) {
            const float b = a + 1 / 16.0f, hi = fminf(y + 8, cap);
            M3dVertex v[4] = { WallPoint(sh, &w, a, y), WallPoint(sh, &w, a, hi), WallPoint(sh, &w, b, hi), WallPoint(sh, &w, b, y) };
            for (int c = 0; c < 4; c++) { const float in = k ? c == 0 || c == 1 ? a : b : c == 0 || c == 1 ? 1 - a : 1 - b; v[c].light *= in * in; }
            M3dQuad(m, v[0], v[1], v[2], v[3]);
        }
    }
    /* The southern wall: as high as the others and black, for nobody drew it. It stands as far south of the way's end as it is high, so its upper edge lies in the picture where the floor
     * ends. Right at the way's end it was 32 high, and cut the round floor off in two straight steps beside the way out. */
    M3dBeginMesh(m, tb >= 0 ? tb : t, 0);
    for (int i = seen; i + 1 < points - 1; i++) {
        const float xa = ring[i][0], za = ring[i][1] + cap, xb = ring[i + 1][0], zb = ring[i + 1][1] + cap;
        if ((xa + xb) / 2 >= (float)p->door0 && (xa + xb) / 2 <= (float)p->door1) continue;
        Black(m, xa, za, xb, zb, cap);
    }
}

/* The part's own pixels, and one pixel around them so a rounded side never samples a hole. */
static int PartTexture(M3dModel *m, const M3dScene *s, int part)
{
    const M3dPart *q = &s->part[part];
    const int x0 = q->x0 - 1, y0 = q->y0 - 1, w = q->x1 - x0 + 2, h = q->y1 - y0 + 2;
    const int t = M3dAddTexture(m, x0, y0, w, h);
    static const int near[5][2] = { { 0, 0 }, { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
    for (int y = 0; t >= 0 && y < h; y++)
        for (int x = 0; x < w; x++)
            for (int k = 0; k < 5; k++) {
                const int px = x0 + x + near[k][0], py = y0 + y + near[k][1];
                if (!M3dHasDot(s, part, px, py)) continue;
                m->texture[t].source[y * w + x] = py * s->w + px;
                break;
            }
    return t;
}

typedef struct Body { float x, foot, squash; } Body;

static M3dVertex BodyPoint(const Body *b, float h, float r, int k)
{
    const float a = (float)k / kBodyTurn * 6.2831853f, si = sinf(a), co = cosf(a);
    const float x = b->x + r * si, z = b->foot + r * co * b->squash;
    return (M3dVertex){ x, h, z, x, z - h, (0.88f + 0.12f * (co - si * 0.5f)) * (0.75f + 0.25f * fminf(1, h / 8)) };
}

/* A standing thing as a turned body: its outline gives the radius at every height, and it is as deep as the artist drew
 * it, so the game's camera sees the game's picture. */
static void Turned(M3dModel *m, const M3dScene *s, int part, const M3dShape *shape)
{
    const M3dPart *q = &s->part[part];
    const float middle = (float)(q->x0 + q->x1 + 1) / 2;
    float half[kMaxWidth], radius[kMaxWidth];
    for (int y = q->y0; y <= q->y1; y++) {
        float r = 0;
        for (int x = q->x0; x <= q->x1; x++) if (M3dHasDot(s, part, x, y)) r = fmaxf(r, fabsf((float)x + 0.5f - middle) + 0.5f);
        half[y - q->y0] = r;
    }
    /* The drawn bottom is the front of the base circle, so the base's middle lies `squash` radii above it. */
    int base = q->y1, top = q->y0;
    while (base > q->y0 && (float)base + shape->squash * half[base - q->y0] > (float)(q->y1 + 1)) base--;
    if (shape->flat_top) while (top < base && (float)top - shape->squash * half[top - q->y0] < (float)q->y0) top++;
    const int n = base - top + 1;
    for (int h = 0; h < n; h++) radius[h] = half[base - h - q->y0];
    Smooth(radius, n, 1);

    const Body b = { middle, (float)base + 0.5f, shape->squash };
    M3dBeginMesh(m, PartTexture(m, s, part), 0);
    m->now = kM3dWidget;
    for (int k = 0; k < kBodyTurn; k++) {
        for (int h = 0; h + 1 < n; h++)
            M3dQuad(m, BodyPoint(&b, (float)h, radius[h], k), BodyPoint(&b, (float)h, radius[h], k + 1),
                    BodyPoint(&b, (float)(h + 1), radius[h + 1], k + 1), BodyPoint(&b, (float)(h + 1), radius[h + 1], k));
        for (int r = 0; shape->flat_top && r < 4; r++) {
            const float a = radius[n - 1] * (float)r / 4, c = radius[n - 1] * (float)(r + 1) / 4, h = (float)(n - 1);
            M3dQuad(m, BodyPoint(&b, h, a, k), BodyPoint(&b, h, c, k), BodyPoint(&b, h, c, k + 1), BodyPoint(&b, h, a, k + 1));
        }
    }
}

/* A thing nobody told us the shape of: the picture itself, standing on its lowest row. */
static void Card(M3dModel *m, const M3dScene *s, int part)
{
    const M3dPart *q = &s->part[part];
    const float z = (float)(q->y1 + 1), x0 = (float)q->x0, x1 = (float)(q->x1 + 1);
    M3dBeginMesh(m, PartTexture(m, s, part), 0);
    m->now = kM3dWidget;
    if (M3dIsGourd(q->graphic)) { M3dGourd(m, (float)(q->x0 & ~15), (float)(q->y0 & ~15), 0); return; }
    for (float y = 0; y < z - (float)q->y0; y += 8) {
        const float up = fminf(y + 8, z - (float)q->y0);
        M3dQuad(m, (M3dVertex){ x0, y, z, x0, z - y, 1 }, (M3dVertex){ x0, up, z, x0, z - up, 1 },
                (M3dVertex){ x1, up, z, x1, z - up, 1 }, (M3dVertex){ x1, y, z, x1, z - y, 1 });
    }
}

int M3dBuildInterior(M3dModel *m, const M3dScene *s, const M3dProfile *p)
{
    static Shell shell;
    if (!MeasureShell(&shell, s, p)) return 0;
    /* Keep the southern floor/wall boundary strictly outside the walkable collision. */
    for (int i = 0; i < shell.n; i++) {
        shell.front[i] = fmaxf(shell.front[i], shell.back[i] + 1);
    }
    for (int i = 0; i < s->parts; i++) {
        if (s->part[i].kind != kPartStanding) continue;
        const M3dShape *shape = M3dShapeOf(s->part[i].graphic);
        if (shape) Turned(m, s, i, shape);
        else Card(m, s, i);
    }
    Floor(m, s, &shell, p);
    Wall(m, s, &shell, p);
    return !m->failed;
}
