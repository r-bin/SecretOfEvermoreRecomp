/*
 * 3D maps, the flights: camera and mesh (docs/renderer/flight.md).
 *
 * The game draws the ground as a plane through a camera without any pitch: a line of the screen shows it at H / (line - level)
 * map dots a screen dot. H, the level and the focal length follow from the registers and from what the engine steers by, so our camera
 * is the game's, and whatever lies at height 0 is drawn exactly where the game draws it. Its horizon is not where that plane
 * ends but where its band of haze begins; the ground here sinks away so that it ends there.
 *
 * The land is a mesh of pieces of 32x32 dots, finer nearby. What it hides is settled first, with nothing but a distance and a
 * face per dot; soe_maps3d_ground.c then colours each dot once.
 */
#include "soe_maps3d_flight.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_model.h"

enum { kPiece = 32, kLevels = 4, kPieceDots = kPiece + 1, kMaxPieces = 1600, kNoFace = 0 };
#define kPerDot (9972.0f)             /* $7F:0000: how many map dots a screen dot is, x 256 x 256 */
#define kNearest 6.0f
#define kLensAbove 330.0f              /* seen from above the game has no perspective; this much */

M3dDials M3dReadDials(const uint8_t *wram)
{
    return (M3dDials){ wram[0xBB], wram[0xB9] | wram[0xBA] << 8, (int16_t)(wram[0x14B8] | wram[0x14B9] << 8), wram[0x14C6], wram[0x14C8] };
}

/* ---- the camera ---- */

static int Signed13(int v) { return ((v & 0x1FFF) ^ 0x1000) - 0x1000; }

/* How far the matrix of the last line is from what these dials give. */
static float Misses(const M3dDials *d, const int *matrix)
{
    if (d->step <= 0) return 1e9f;
    const float turn = (float)d->heading * 6.2831853f / 256, wide = kPerDot / ((float)(223 - 60 - d->line) * (float)d->step / 256 + 9);
    return fabsf(sinf(turn) * wide - (float)matrix[0]) + fabsf(-cosf(turn) * wide - (float)matrix[1]);
}

static int EyeOf(M3dEye *e, const M3dFlightView *v, int wide, int scale)
{
    const int *m = v->matrix, mx = Signed13(m[4]), my = Signed13(m[5]), side = (wide - kFlightWide) / 2;
    const float cx = (float)(mx - Signed13(m[6])), lines = (float)(my - Signed13(m[7]) - 1);
    float cy, f;
    memset(e, 0, sizeof *e);
    e->split = v->split, e->w = wide * scale, e->h = kFlightLines * scale, e->scale = scale, e->side = side;
    if (v->split) {
        const M3dDials *d = &v->dials[Misses(&v->dials[1], m) < Misses(&v->dials[0], m)];
        if (d->step <= 0) return 0;
        /* The heading is the matrix's own: 256 to a turn. */
        const float turn = roundf(atan2f((float)m[0], (float)-m[1]) * 256 / 6.2831853f) * 6.2831853f / 256, high = kPerDot / (float)d->step;
        const float ahead[3] = { cosf(turn), 0, -sinf(turn) }, right[3] = { sinf(turn), 0, cosf(turn) };
        cy = (float)(60 + d->line) - 9 * 256 / (float)d->step, f = lines - cy;
        if (f < 40) return 0;
        e->x = (float)mx - ahead[0] * high, e->z = (float)my - ahead[2] * high, e->up = high;
        e->tilt = v->depth ? (float)(15 - d->roll) * 0.0081f : 0;
        const float c = 1 / sqrtf(1 + e->tilt * e->tilt), s = e->tilt * c;
        for (int i = 0; i < 3; i++) e->ahead[i] = ahead[i], e->right[i] = right[i] * c, e->down[i] = right[i] * s;
        e->right[1] = s, e->down[1] = -c;
        e->sky_line = 106 + d->line + d->sky;        /* line + 73 + 1, scrolled by 32 + sky ($80:E293, $14C8) */
        e->dip = ((float)(d->line + 73) - cy) / f;
        const float edge = 4 * high / (3 * e->dip);
        e->bend = v->depth ? high / (3 * edge * edge * edge * edge) : 0, e->brim = v->depth ? edge * 1.6f : 4000;
        e->relief = v->depth ? M3dLeast(1, high / 34) : 0;
    } else {
        const float dot = sqrtf((float)(m[0] * m[0] + m[2] * m[2])) / 256;
        if (dot < 0.02f) return 0;
        cy = lines, f = kLensAbove;
        e->x = (float)mx, e->z = (float)my, e->up = dot * f;
        e->right[0] = (float)m[0] / 256 / dot, e->right[2] = (float)m[2] / 256 / dot, e->down[0] = (float)m[1] / 256 / dot, e->down[2] = (float)m[3] / 256 / dot;
        e->ahead[1] = -1, e->brim = 1e5f;
        e->relief = v->depth ? M3dLeast(1, e->up / 90) : 0;
    }
    e->cx = (cx + (float)side + 0.5f) * (float)scale, e->cy = (cy + 0.5f) * (float)scale, e->f = f * (float)scale;
    return 1;
}

/* ---- the pieces ---- */

typedef struct Spot { float x, y, near; } Spot;     /* near 0: behind the picture */
typedef struct Piece { int x, z, level, first, columns; float far, top, bottom; } Piece;

typedef struct Mesh {
    const M3dShot *shot;
    Piece piece[kMaxPieces];
    int pieces, spots, spot_room, mark_spots;
    Spot *spot, *mark_spot;          /* of the land; of the marks, as M3dLand.mark_dot lists them */
    int mark[kMaxMarks];
    float mark_x[kMaxMarks], mark_z[kMaxMarks], mark_top[kMaxMarks], mark_bottom[kMaxMarks];
    int marks;
} Mesh;

static float LevelEnds(const M3dEye *e, int level) { return 0.19f * e->f * (float)(1 << level) * 3 / (float)e->scale; }

static Spot SpotOf(const M3dEye *e, float x, float up, float z)
{
    const float dx = x - e->x, dz = z - e->z, far = dx * dx + dz * dz, dy = up * e->relief - e->bend * far * far - e->up;
    const float ahead = dx * e->ahead[0] + dy * e->ahead[1] + dz * e->ahead[2];
    if (ahead < kNearest) return (Spot){ 0, 0, 0 };
    const float near = 1 / ahead;
    return (Spot){ e->cx + e->f * near * (dx * e->right[0] + dy * e->right[1] + dz * e->right[2]), e->cy + e->f * near * (dx * e->down[0] + dy * e->down[1] + dz * e->down[2]), near };
}

float M3dSeenAt(const M3dEye *e, float x, float up, float z, float *sx, float *sy)
{
    const Spot s = SpotOf(e, x - kLandSize * roundf((x - e->x) / kLandSize), up, z - kLandSize * roundf((z - e->z) / kLandSize));
    *sx = s.x, *sy = s.y;
    return s.near;
}

/* A ball at a place of the map: is any of it in the picture? */
static int InSight(const M3dEye *e, float dx, float dz, float up, float reach)
{
    const float d[3] = { dx, up - e->up, dz }, ahead = M3dDot3(d, e->ahead), wide = (float)e->w * 0.5f / e->f;
    if (ahead < -reach) return 0;
    const float x = fabsf(M3dDot3(d, e->right) + (e->cx - (float)e->w * 0.5f) / e->f * ahead), lean = 1 / sqrtf(1 + wide * wide);
    if ((x - ahead * wide) * lean > reach) return 0;
    const float low = ((float)e->h - e->cy) / e->f, high = e->cy / e->f, y = M3dDot3(d, e->down);
    return (y - ahead * low) / sqrtf(1 + low * low) < reach && (-y - ahead * high) / sqrtf(1 + high * high) < reach;
}

static int ByFar(const void *a, const void *b) { const float d = ((const Piece *)a)->far - ((const Piece *)b)->far; return (d > 0) - (d < 0); }

static int FindPieces(Mesh *m, const M3dLand *l)
{
    const M3dEye *e = &m->shot->eye;
    const float reach = e->split ? e->brim : e->up * (float)e->w / e->f * 0.75f + 60;
    const int x0 = M3dFloor((e->x - reach) / kPiece), x1 = M3dFloor((e->x + reach) / kPiece), z0 = M3dFloor((e->z - reach) / kPiece), z1 = M3dFloor((e->z + reach) / kPiece);
    m->pieces = m->spots = 0;
    for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) {
        const int all = kLandSize / kPiece - 1;
        if (!l->rises[(z & all) * (all + 1) + (x & all)]) continue;       /* nothing but sea */
        const float dx = ((float)x + 0.5f) * kPiece - e->x, dz = ((float)z + 0.5f) * kPiece - e->z, far = M3dMost(0, sqrtf(dx * dx + dz * dz) - kPiece * 0.7072f), from = sqrtf(far * far + e->up * e->up);
        if (far > e->brim || !InSight(e, dx, dz, 12, kPiece * 0.7072f + 16)) continue;
        if (m->pieces == kMaxPieces) break;
        Piece *p = &m->piece[m->pieces++];
        *p = (Piece){ .x = x * kPiece, .z = z * kPiece, .far = far };
        while (p->level < kLevels - 1 && from > LevelEnds(e, p->level)) p->level++;
        p->columns = (kPiece >> p->level) + 1;
    }
    qsort(m->piece, (size_t)m->pieces, sizeof *m->piece, ByFar);
    for (int i = 0; i < m->pieces; i++) m->piece[i].first = m->spots, m->spots += m->piece[i].columns * m->piece[i].columns;
    /* The marks stand round the world like everything else: the nearest of their images. */
    m->marks = 0;
    for (int i = 0; i < l->marks; i++) {
        const M3dMark *k = &l->mark[i];
        const float dx = k->x - e->x - kLandSize * roundf((k->x - e->x) / kLandSize), dz = k->z - e->z - kLandSize * roundf((k->z - e->z) / kLandSize);
        const float until = M3dLeast(k->until * e->f / (float)e->scale / 193, e->brim);
        if (dx * dx + dz * dz + e->up * e->up > until * until || !InSight(e, dx, dz, k->top * 0.5f, k->reach + k->top)) continue;
        m->mark_x[m->marks] = e->x + dx - k->x, m->mark_z[m->marks] = e->z + dz - k->z, m->mark[m->marks++] = i;
    }
    if (m->spots > m->spot_room) {
        free(m->spot);
        m->spot = malloc((size_t)m->spots * sizeof *m->spot);
        m->spot_room = m->spot ? m->spots : 0;
    }
    if (l->mark_dots > m->mark_spots) {
        free(m->mark_spot);
        m->mark_spot = malloc((size_t)l->mark_dots * sizeof *m->mark_spot);
        m->mark_spots = m->mark_spot ? l->mark_dots : 0;
    }
    return (m->spot || !m->spots) && (m->mark_spot || !l->mark_dots);
}

/* Height of a corner on a level: the farther it is, the more it takes from the next one, so neither a seam nor a jump shows. */
static float CornerUp(const M3dLand *l, const M3dEye *e, int x, int z, int level)
{
    const int all = (kLandSize >> level) - 1, cx = x >> level, cz = z >> level;
    const float up = l->corner[level][(cz & all) * (all + 1) + (cx & all)];
    if (level == kLevels - 1) return up;
    const float dx = (float)x - e->x, dz = (float)z - e->z, ends = LevelEnds(e, level), part = (sqrtf(dx * dx + dz * dz + e->up * e->up) / ends - 0.7f) / 0.3f;
    if (part <= 0) return up;
    const int half = all >> 1, x0 = cx >> 1, z0 = cz >> 1, x1 = x0 + (cx & 1), z1 = z0 + (cz & 1);
    const float *next = l->corner[level + 1];
#define At(a, b) next[((b) & half) * (half + 1) + ((a) & half)]
    /* Halfway along the coarse mesh's own edges, its diagonal too. */
    const float coarse = (cx & cz & 1) ? (At(x1, z0) + At(x0, z1)) * 0.5f : (At(x0, z0) + At(x1, z1)) * 0.5f;
#undef At
    return up + (coarse - up) * M3dLeast(part, 1);
}

static void Rows(const Spot *s, int n, float *top, float *bottom)
{
    *top = 1e9f, *bottom = -1e9f;
    for (int i = 0; i < n; i++) if (s[i].near > 0) *top = M3dLeast(*top, s[i].y), *bottom = M3dMost(*bottom, s[i].y);
}

static void PlaceBand(int band, int bands, void *data)
{
    Mesh *m = data;
    const M3dEye *e = &m->shot->eye;
    const M3dLand *l = m->shot->land;
    for (int i = band; i < m->pieces; i += bands) {
        Piece *p = &m->piece[i];
        Spot *s = m->spot + p->first;
        for (int z = 0; z < p->columns; z++) for (int x = 0; x < p->columns; x++) {
            const int wx = p->x + (x << p->level), wz = p->z + (z << p->level);
            s[z * p->columns + x] = SpotOf(e, (float)wx, CornerUp(l, e, wx, wz, p->level), (float)wz);
        }
        Rows(s, p->columns * p->columns, &p->top, &p->bottom);
    }
    for (int i = band; i < m->marks; i += bands) {
        const M3dMark *k = &l->mark[m->mark[i]];
        for (int d = k->dots; d < k->dots + k->dot_count; d++) {
            const M3dMarkDot *p = &l->mark_dot[d];
            m->mark_spot[d] = SpotOf(e, p->x + m->mark_x[i], p->up, p->z + m->mark_z[i]);
        }
        Rows(m->mark_spot + k->dots, k->dot_count, &m->mark_top[i], &m->mark_bottom[i]);
    }
}

/* ---- drawing ---- */

static void Edge(const Spot *a, const Spot *b, float y, float *lo, float *hi)
{
    if (a->y > b->y) { const Spot *t = a; a = b, b = t; }
    if (!(a->y <= y && y < b->y)) return;
    const float x = a->x + (y - a->y) * (b->x - a->x) / (b->y - a->y);
    *lo = M3dLeast(*lo, x), *hi = M3dMost(*hi, x);
}

static void Triangle(const M3dShot *s, const Spot *a, const Spot *b, const Spot *c, int face, int y0, int y1)
{
    if (a->near <= 0 || b->near <= 0 || c->near <= 0) return;
    const float abx = b->x - a->x, aby = b->y - a->y, acx = c->x - a->x, acy = c->y - a->y, area = abx * acy - aby * acx;
    if (area <= 0) return;                                               /* its back */
    const float top = M3dLeast(a->y, M3dLeast(b->y, c->y)), bottom = M3dMost(a->y, M3dMost(b->y, c->y));
    if (bottom < (float)y0 || top > (float)y1 || M3dMost(a->x, M3dMost(b->x, c->x)) < 0 || M3dLeast(a->x, M3dLeast(b->x, c->x)) > (float)s->eye.w) return;
    const float abn = b->near - a->near, acn = c->near - a->near, per = 1 / area, across = (abn * acy - acn * aby) * per, downward = (acn * abx - abn * acx) * per;
    const int first = M3dCeil(M3dMost(top, (float)y0) - 0.5f), last = M3dCeil(M3dLeast(bottom, (float)y1) - 0.5f);
    for (int y = first < y0 ? y0 : first; y < last; y++) {
        const float row = (float)y + 0.5f;
        float lo = 1e9f, hi = -1e9f;
        Edge(a, b, row, &lo, &hi), Edge(b, c, row, &lo, &hi), Edge(c, a, row, &lo, &hi);
        const int x0 = M3dCeil(M3dMost(lo, 0) - 0.5f), x1 = M3dCeil(M3dLeast(hi, (float)s->eye.w) - 0.5f);
        float *near = s->near + (size_t)y * (size_t)s->eye.w, d = a->near + (row - a->y) * downward + ((float)x0 + 0.5f - a->x) * across;
        uint16_t *of = s->face + (size_t)y * (size_t)s->eye.w;
        for (int x = x0; x < x1; x++, d += across) if (d > near[x]) near[x] = d, of[x] = (uint16_t)face;
    }
}

static void DrawBand(int band, int bands, void *data)
{
    const Mesh *m = data;
    const M3dShot *s = m->shot;
    const M3dLand *l = s->land;
    const int y0 = s->eye.h * band / bands, y1 = s->eye.h * (band + 1) / bands, w = s->eye.w;
    memset(s->near + (size_t)y0 * (size_t)w, 0, (size_t)(y1 - y0) * (size_t)w * sizeof *s->near);
    for (int i = 0; i < m->marks; i++) {
        if (m->mark_bottom[i] < (float)y0 || m->mark_top[i] > (float)y1) continue;
        const M3dMark *k = &l->mark[m->mark[i]];
        for (int t = k->first; t < k->first + k->count; t++) {
            const M3dMarkTriangle *q = &l->mark_triangle[t];
            Triangle(s, &m->mark_spot[q->dot[0] + k->dots], &m->mark_spot[q->dot[1] + k->dots], &m->mark_spot[q->dot[2] + k->dots], q->face + 1, y0, y1);
        }
    }
    for (int i = 0; i < m->pieces; i++) {
        const Piece *p = &m->piece[i];
        if (p->bottom < (float)y0 || p->top > (float)y1) continue;
        const int n = p->columns;
        for (int z = 0; z < n - 1; z++) {
            const Spot *a = m->spot + p->first + z * n, *b = a + n;
            for (int x = 0; x < n - 1; x++) {
                Triangle(s, &a[x], &a[x + 1], &b[x], kNoFace, y0, y1);
                Triangle(s, &a[x + 1], &b[x + 1], &b[x], kNoFace, y0, y1);
            }
        }
    }
    M3dGroundBand(s, y0, y1);
    if (s->view->depth) M3dFires(s, y0, y1);
    M3dCraft(s, y0, y1);
}

/* What the air adds: the game's glow by lines below its horizon, moved to the distances these lines show of the sea. */
static void Mist(M3dShot *s)
{
    const M3dEye *e = &s->eye;
    s->mist_from = 1 / M3dMost(e->brim, 1);
    memset(s->mist, 0, sizeof s->mist);
    if (!e->split) return;
    const float horizon = powf(e->up / (3 * M3dMost(e->bend, 1e-20f)), 0.25f);
    for (int i = 0; i <= kMists; i++) {
        const float near = s->mist_from + (float)i / kMists * (1.0f / 60 - s->mist_from), far = M3dLeast(1 / near, horizon);
        const float lines = M3dClamp(e->f / (float)e->scale * ((e->up + e->bend * far * far * far * far) / far - e->dip), 0, kHaze);
        const int at = M3dFloor(lines);
        const float part = lines - (float)at;
        const M3dColour none = { 0, 0, 0 }, a = at < kHaze ? s->glow[at] : none, b = at + 1 < kHaze ? s->glow[at + 1] : none;
        s->mist[i] = (M3dColour){ a.b + (b.b - a.b) * part, a.g + (b.g - a.g) * part, a.r + (b.r - a.r) * part };
    }
}

int M3dFlightDraw(const M3dFlightView *v, uint32_t *out, int wide, int scale)
{
    static M3dLand land;
    static Mesh mesh;
    static M3dShot shot;
    static size_t room;
    static float *near;
    static uint16_t *face;
    if (!M3dLandOf(&land, v->vram) || !EyeOf(&shot.eye, v, wide, scale)) return 0;
    const size_t dots = (size_t)shot.eye.w * (size_t)shot.eye.h;
    if (dots > room) {
        free(near), free(face);
        near = malloc(dots * sizeof *near), face = malloc(dots * sizeof *face);
        room = near && face ? dots : 0;
        if (!room) return 0;
    }
    shot.view = v, shot.land = &land, shot.out = out, shot.near = near, shot.face = face, shot.time = (float)(v->number % 216000) / 60;
    mesh.shot = &shot;
    M3dGroundLight(&shot);
    M3dSkyRead(&shot);
    M3dCraftRead(&shot);
    Mist(&shot);
    if (!FindPieces(&mesh, &land)) return 0;
    if (!v->depth) mesh.pieces = mesh.marks = 0;
    M3dParallel(PlaceBand, &mesh);
    M3dParallel(DrawBand, &mesh);
    return 1;
}
