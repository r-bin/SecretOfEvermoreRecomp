/*
 * 3D maps, the flights: camera and mesh (docs/renderer/flight.md).
 *
 * The game draws the ground as a plane through a camera without any pitch: a line of the screen shows it at H / (line - level)
 * map dots a screen dot. H, the level and the focal length follow from the registers and from what the engine steers by, so our camera
 * is the game's, and whatever lies at height 0 is drawn exactly where the game draws it. Its horizon is not where that plane
 * ends but where its band of haze begins; the ground here sinks away so that it ends there. The game knows no mountains: over high land and
 * high walls our camera climbs, along a hill of its own that is smooth (M3dGroundLift), and never flies into anything.
 *
 * The land is a mesh of pieces of 32x32 dots, finer nearby; trees are cards that face us. What hides what is settled first, with nothing
 * but a distance and a face per dot; soe_maps3d_ground.c then colours each dot once, and where one thing ends before another the picture is
 * smoothed along the edge.
 */
#include "soe_maps3d_flight.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_model.h"

enum { kPiece = 32, kLevels = 4, kPieceDots = kPiece + 1, kMaxPieces = 1600, kNoFace = 0, kMaxStands = 14000 };
#define kPerDot (9972.0f)             /* $7F:0000: how many map dots a screen dot is, x 256 x 256 */
#define kNearest 4.0f
#define kClear 13.0f                  /* how far the camera stays above all there is */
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

/* Over high land the camera climbs, gently: it begins to before it has to. */
static float Lifted(const M3dLand *l, const M3dEye *e, float high)
{
    const float need = M3dMost(M3dGroundLift(l, e->x + e->ahead[0] * 6, e->z + e->ahead[2] * 6), M3dGroundLift(l, e->x, e->z)) + kClear - high, soft = 3.0f;
    return need > soft * 6 ? high + need : high + soft * logf(1 + expf(need / soft));
}

static int EyeOf(M3dEye *e, const M3dLand *l, const M3dFlightView *v, int wide, int scale)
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
        e->x = (float)mx - ahead[0] * high, e->z = (float)my - ahead[2] * high;
        e->tilt = v->depth ? (float)(d->roll - 15) * 0.0081f : 0;        /* more than 15 to the left: that wing goes down, and the horizon rises there */
        const float c = 1 / sqrtf(1 + e->tilt * e->tilt), s = e->tilt * c;
        for (int i = 0; i < 3; i++) e->ahead[i] = ahead[i], e->right[i] = right[i] * c, e->down[i] = right[i] * s;
        e->right[1] = s, e->down[1] = -c;
        e->sky_line = 106 + d->line + d->sky;        /* line + 73 + 1, scrolled by 32 + sky ($80:E293, $14C8) */
        e->dip = ((float)(d->line + 73) - cy) / f;
        e->up = v->depth ? Lifted(l, e, high) : high;
        const float edge = 4 * e->up / (3 * e->dip);
        e->bend = v->depth ? e->up / (3 * edge * edge * edge * edge) : 0, e->brim = v->depth ? edge * 1.6f : 4000;
        e->relief = v->depth ? 1 : 0;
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

typedef M3dSpot Spot;
typedef struct Piece { int x, z, level, first, columns; float far, top, bottom; } Piece;

typedef struct Mesh {
    const M3dShot *shot;
    Piece piece[kMaxPieces];
    int pieces, spots, spot_room, mark_spots;
    Spot *spot, *mark_spot;          /* of the land; of the marks, as M3dLand.mark_dot lists them */
    int mark[kMaxMarks];
    float mark_x[kMaxMarks], mark_z[kMaxMarks], mark_top[kMaxMarks], mark_bottom[kMaxMarks];
    int marks;
    M3dStand stand[kMaxStands];
    int stands;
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

/* Every card in sight, as far as the land goes: none of them grows or shrinks or comes out of nothing. */
static void FindStands(Mesh *m, const M3dLand *l)
{
    const M3dEye *e = &m->shot->eye;
    const float reach = e->split ? M3dLeast(e->brim, kLandSize / 2 - 20) : e->up * (float)e->w / e->f * 0.75f + 20;
    const int plot = kLandSize / kPlots, x0 = M3dFloor((e->x - reach) / (float)plot), x1 = M3dFloor((e->x + reach) / (float)plot), z0 = M3dFloor((e->z - reach) / (float)plot), z1 = M3dFloor((e->z + reach) / (float)plot);
    m->stands = 0;
    for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) {
        const int at = (z & (kPlots - 1)) * kPlots + (x & (kPlots - 1)), first = l->plot[at], last = l->plot[at + 1];
        const float dx = ((float)x + 0.5f) * (float)plot - e->x, dz = ((float)z + 0.5f) * (float)plot - e->z;
        if (first == last || dx * dx + dz * dz > (reach + 12) * (reach + 12) || !InSight(e, dx, dz, 12, 26)) continue;
        for (int i = first; i < last && m->stands < kMaxStands; i++) m->stand[m->stands++].card = i;
    }
}

/* Where a card is seen. From above it lies on its back, its foot where it stands, just as in the rooms. */
static void Stand(const M3dShot *s, M3dStand *to)
{
    const M3dEye *e = &s->eye;
    const M3dCard *c = &s->land->card[to->card];
    const M3dSheet *sheet = &kM3dSheet[c->cut];
    const float x = e->x + M3dNearby(c->x - e->x), z = e->z + M3dNearby(c->z - e->z), tall = c->wide * (float)sheet->h / (float)sheet->w;
    const Spot foot = SpotOf(e, x, c->up, z);
    to->x1 = to->x0 = 0;
    if (foot.near <= 0 || (e->split && foot.near < 1 / e->brim)) return;
    const float dot = e->f * foot.near, wide = c->wide * dot, high = tall * dot, sway = c->wind ? (float)c->wind / 128 * (0.010f + (s->sky_now ? 0.03f * M3dLeast(s->sky_now->wind, 2) : 0)) * (0.5f + sinf(s->time * 1.9f + c->x * 0.19f + c->z * 0.13f)) : 0;
    to->x = foot.x, to->y = foot.y, to->near = e->split ? foot.near : SpotOf(e, x, c->up + tall * 0.7f, z).near;
    /* Upright is upright in the world: it leans with the horizon. */
    const float ux = e->split ? e->right[1] : 0, uy = e->split ? e->down[1] : -1, lean = 1 / sqrtf(1 + sway * sway);
    to->s = (ux - uy * sway) * lean, to->c = (-uy - ux * sway) * lean;
    to->per = (float)sheet->w / wide;
    const float left = -sheet->foot / to->per, right = wide + left, a = c->flip ? -right : left, b = c->flip ? -left : right;
    float bx0 = 1e9f, by0 = 1e9f, bx1 = -1e9f, by1 = -1e9f;
    for (int k = 0; k < 4; k++) {
        const float along = k & 1 ? b : a, up = k & 2 ? high : 0, px = foot.x + along * to->c + up * to->s, py = foot.y + along * to->s - up * to->c;
        bx0 = M3dLeast(bx0, px), bx1 = M3dMost(bx1, px), by0 = M3dLeast(by0, py), by1 = M3dMost(by1, py);
    }
    if (bx1 < 0 || by1 < 0 || bx0 > (float)e->w || by0 > (float)e->h) return;
    to->x0 = M3dCeil(M3dMost(bx0, 0) - 0.5f), to->x1 = M3dCeil(M3dLeast(bx1, (float)e->w) - 0.5f), to->y0 = M3dCeil(M3dMost(by0, 0) - 0.5f), to->y1 = M3dCeil(M3dLeast(by1, (float)e->h) - 0.5f);
    /* One light for all of it, as somebody would have drawn it. */
    to->sun = c->wide > 0 ? M3dGroundSun(s, x + s->sun[0] * c->wide * 0.4f, c->up + tall * 0.9f, z + s->sun[2] * c->wide * 0.4f) : 1;
}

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
    const int all = (kLandSize >> level) - 1, cx = x >> level, cz = z >> level, own = (cz & all) * (all + 1) + (cx & all);
    const float dx = (float)x - e->x, dz = (float)z - e->z, far = sqrtf(dx * dx + dz * dz + e->up * e->up), up = l->corner[level][own];
    if (level == kLevels - 1) return up;
    const float part = (far / LevelEnds(e, level) - 0.7f) / 0.3f;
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
    for (int i = band; i < m->stands; i += bands) Stand(m->shot, &m->stand[i]);
}

/* ---- drawing ---- */

/* Rows from top to bottom between its long side and the two short ones. Each side is always reckoned from its upper end, so two triangles that share
 * one agree on it to the bit, and no dot between them is left out. */
void M3dSide3(const M3dShot *s, const Spot *a, const Spot *b, const Spot *c, uint32_t face, int y0, int y1)
{
    const Spot *up = a, *mid = b, *low = c, *t;
    if (up->y > mid->y) t = up, up = mid, mid = t;
    if (mid->y > low->y) t = mid, mid = low, low = t;
    if (up->y > mid->y) t = up, up = mid, mid = t;
    if (low->y < (float)y0 || up->y > (float)y1 || a->near <= 0 || b->near <= 0 || c->near <= 0) return;
    const float abx = b->x - a->x, aby = b->y - a->y, acx = c->x - a->x, acy = c->y - a->y, area = abx * acy - aby * acx;
    if (area <= 0) return;                                               /* its back */
    const int first = M3dCeil(M3dMost(up->y, (float)y0) - 0.5f), last = M3dCeil(M3dLeast(low->y, (float)y1) - 0.5f), w = s->eye.w;
    if (first >= last || M3dMost(a->x, M3dMost(b->x, c->x)) < 0 || M3dLeast(a->x, M3dLeast(b->x, c->x)) > (float)w) return;
    const float abn = b->near - a->near, acn = c->near - a->near, per = 1 / area, across = (abn * acy - acn * aby) * per, downward = (acn * abx - abn * acx) * per;
    const float all = (low->x - up->x) / (low->y - up->y), upper = mid->y > up->y ? (mid->x - up->x) / (mid->y - up->y) : 0, lower = low->y > mid->y ? (low->x - mid->x) / (low->y - mid->y) : 0;
    float *near = s->near + (size_t)first * (size_t)w;
    uint32_t *of = s->face + (size_t)first * (size_t)w;
    for (int y = first; y < last; y++, near += w, of += w) {
        const float row = (float)y + 0.5f, one = up->x + (row - up->y) * all, two = row < mid->y ? up->x + (row - up->y) * upper : mid->x + (row - mid->y) * lower;
        const int x0 = M3dCeil(M3dMost(M3dLeast(one, two), 0) - 0.5f), x1 = M3dCeil(M3dLeast(M3dMost(one, two), (float)w) - 0.5f);
        float d = a->near + (row - a->y) * downward + ((float)x0 + 0.5f - a->x) * across;
        for (int x = x0; x < x1; x++, d += across) if (d > near[x]) near[x] = d, of[x] = face;
    }
}

/* Only where there is something on it. */
static void DrawStand(const M3dShot *s, int which, int y0, int y1)
{
    const M3dStand *t = &s->stand[which];
    const M3dCard *card = &s->land->card[t->card];
    const M3dSheet *sheet = &kM3dSheet[card->cut];
    int size = 0;
    while (size < sheet->sizes - 1 && t->per > (float)(2 << size) * 0.8f) size++;
    const float k = 1 / (float)(1 << size), per = t->per * k, foot = sheet->foot * k, side = card->flip ? -per : per;
    const int w = (sheet->w + (1 << size) - 1) >> size, h = (sheet->h + (1 << size) - 1) >> size, from = t->y0 > y0 ? t->y0 : y0, to = t->y1 < y1 ? t->y1 : y1;
    const uint32_t *dot = sheet->dot[size];
    for (int y = from; y < to; y++) {
        float *near = s->near + (size_t)y * (size_t)s->eye.w;
        uint32_t *face = s->face + (size_t)y * (size_t)s->eye.w;
        const float dy = (float)y + 0.5f - t->y;
        float dx = (float)t->x0 + 0.5f - t->x, u = foot + (dx * t->c + dy * t->s) * side, v = (float)sheet->h * k - (dx * t->s - dy * t->c) * per;
        const float du = t->c * side, dv = -t->s * per;
        for (int x = t->x0; x < t->x1; x++, u += du, v += dv) {
            if (near[x] >= t->near || u < 0 || v < 0) continue;
            const int iu = (int)u, iv = (int)v;
            if (iu < w && iv < h && dot[iv * w + iu] >> 31) near[x] = t->near, face[x] = kCardFace | (uint32_t)which;
        }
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
            M3dSide3(s, &m->mark_spot[q->dot[0] + k->dots], &m->mark_spot[q->dot[1] + k->dots], &m->mark_spot[q->dot[2] + k->dots], (uint32_t)q->face + 1, y0, y1);
        }
    }
    for (int i = 0; i < m->stands; i++) if (m->stand[i].x1 > m->stand[i].x0 && m->stand[i].y0 < y1 && m->stand[i].y1 > y0) DrawStand(s, i, y0, y1);
    for (int i = 0; i < m->pieces; i++) {
        const Piece *p = &m->piece[i];
        if (p->bottom < (float)y0 || p->top > (float)y1) continue;
        const int n = p->columns;
        for (int z = 0; z < n - 1; z++) {
            const Spot *a = m->spot + p->first + z * n, *b = a + n;
            for (int x = 0; x < n - 1; x++) {
                M3dSide3(s, &a[x], &a[x + 1], &b[x], kNoFace, y0, y1);
                M3dSide3(s, &a[x + 1], &b[x + 1], &b[x], kNoFace, y0, y1);
            }
        }
    }
    M3dGroundBand(s, y0, y1);
}

/* ---- the finished picture ---- */

static uint32_t *s_rough;                     /* as it was before its edges were smoothed */

static void KeepBand(int band, int bands, void *data)
{
    const M3dShot *s = data;
    const size_t w = (size_t)s->eye.w, y0 = (size_t)(s->eye.h * band / bands), y1 = (size_t)(s->eye.h * (band + 1) / bands);
    memcpy(s_rough + y0 * w, s->out + y0 * w, (y1 - y0) * w * 4);
}

static inline int Light8(uint32_t c) { return (int)((c >> 16 & 255) * 5 + (c >> 8 & 255) * 9 + (c & 255) * 2) >> 4; }

static uint32_t RoughAt(const M3dEye *e, float x, float y)
{
    const int ix = M3dFloor(x), iy = M3dFloor(y);
    if (ix < 0 || iy < 0 || ix + 1 >= e->w || iy + 1 >= e->h) return s_rough[(size_t)(iy < 0 ? 0 : iy >= e->h ? e->h - 1 : iy) * (size_t)e->w + (size_t)(ix < 0 ? 0 : ix >= e->w ? e->w - 1 : ix)];
    const uint32_t *a = s_rough + (size_t)iy * (size_t)e->w + ix, *b = a + e->w, kx = (uint32_t)((x - (float)ix) * 256);
    return M3dMix4(M3dMix4(a[0], a[1], kx), M3dMix4(b[0], b[1], kx), (uint32_t)((y - (float)iy) * 256));
}

/* Where one thing ends before another, a dot takes the mean along the edge. */
static void SmoothBand(const M3dShot *s, int y0, int y1)
{
    const M3dEye *e = &s->eye;
    const int w = e->w;
    for (int y = y0 < 1 ? 1 : y0; y < y1 && y < e->h - 1; y++) {
        const float *near = s->near + (size_t)y * (size_t)w;
        const uint32_t *face = s->face + (size_t)y * (size_t)w, *c = s_rough + (size_t)y * (size_t)w;
        uint32_t *out = s->out + (size_t)y * (size_t)w;
        for (int x = 1; x < w - 1; x++) {
            const float n = near[x], step = n * 0.045f;
            const int edge = fabsf(near[x + 1] - n) > step || fabsf(near[x - 1] - n) > step || fabsf(near[x + w] - n) > step || fabsf(near[x - w] - n) > step
                || (n > 0 && (face[x] | face[x + 1] | face[x + w]) && (face[x] != face[x + 1] || face[x] != face[x + w] || face[x] != face[x - 1] || face[x] != face[x - w]));
            if (!edge) continue;
            const int nw = Light8(c[x - w - 1]), ne = Light8(c[x - w + 1]), sw = Light8(c[x + w - 1]), se = Light8(c[x + w + 1]), lo = nw + ne - sw - se, hi = nw + sw - ne - se, own = Light8(c[x]);
            const int least = nw < ne ? nw : ne, less = sw < se ? sw : se, most = nw > ne ? nw : ne, more = sw > se ? sw : se, dark = least < less ? least : less, light = most > more ? most : more;
            if ((light > own ? light : own) - (dark < own ? dark : own) < 8) continue;
            const int al = lo < 0 ? -lo : lo, ah = hi < 0 ? -hi : hi;
            const float k = 1 / ((float)(al < ah ? al : ah) + 6), dx = M3dClamp(-(float)lo * k, -4, 4), dy = M3dClamp((float)hi * k, -4, 4);
            const uint32_t one = M3dMix4(RoughAt(e, (float)x - dx * 0.17f, (float)y - dy * 0.17f), RoughAt(e, (float)x + dx * 0.17f, (float)y + dy * 0.17f), 128);
            const uint32_t two = M3dMix4(one, M3dMix4(RoughAt(e, (float)x - dx * 0.5f, (float)y - dy * 0.5f), RoughAt(e, (float)x + dx * 0.5f, (float)y + dy * 0.5f), 128), 128);
            const int far = Light8(two);
            out[x] = far < (dark < own ? dark : own) || far > (light > own ? light : own) ? one : two;
        }
    }
}

static void FinishBand(int band, int bands, void *data)
{
    const M3dShot *s = data;
    const int y0 = s->eye.h * band / bands, y1 = s->eye.h * (band + 1) / bands;
    if (s->view->depth) SmoothBand(s, y0, y1), M3dFires(s, y0, y1), M3dGale(s, y0, y1, 0);
    M3dCraft(s, y0, y1);
    if (s->view->depth) M3dGale(s, y0, y1, 1);
}

/* ---- light and air ---- */

/* The map is painted with the light from the north-west, and level ground in the sun has just its painted colour: whatever the hour and the weather
 * are, both parts of the light are counted against that. The hours are the rooms' own (soe_maps3d_weather.c). */
static void Light(M3dShot *s)
{
    static const float kOwn[3] = { -0.60f, 0.52f, -0.608f }, kDrawn[3] = { 1, 0.97f, 0.88f };
    const M3dSky *k = s->sky_now;
    static M3dLighting l;
    memset(&l, 0, sizeof l);
    /* From straight above every shadow is to be seen, so it is lighter there: together as light as the drawing. */
    l.ambient = s->eye.split ? 0.57f : 0.61f, l.sun = s->eye.split ? 0.43f : 0.53f, l.power = 1, l.clouds = 0.42f;
    if (k) M3dSkyLight(&l);
    else for (int c = 0; c < 3; c++) l.sun_rgb[c] = kDrawn[c], l.sky_rgb[c] = 1;
    const int drawn = !k || k->wish.sun == kSunDrawn;
    s->sun[0] = drawn ? kOwn[0] : l.sun_x, s->sun[1] = drawn ? kOwn[1] : M3dMost(l.sun_y, 0.2f), s->sun[2] = drawn ? kOwn[2] : -l.sun_z;
    const float one = 1 / sqrtf(M3dDot3(s->sun, s->sun)), high = drawn ? 1 : M3dLeast(l.sun_y / 0.78f, 1.1f);
    for (int c = 0; c < 3; c++) s->sun[c] *= one, s->sun_rgb[2 - c] = l.sun * l.sun_rgb[c] / kDrawn[c] * high, s->sky_rgb[2 - c] = l.ambient * l.sky_rgb[c] + 0.55f * l.flash;
    s->clouds = l.clouds, s->night = k ? k->night : 0, s->lamps = 0.4f + 0.6f * s->night, s->wet = k ? k->wet : 0, s->white = k ? k->white : 0, s->cover = k ? k->cover : 0;
    s->white_all = k && k->wish.weather == kWeatherSnow;
}

/* How fast the world goes by. */
static void Pace(M3dShot *s)
{
    static float x, z, speed, way;
    static unsigned number;
    const unsigned gone = s->view->number - number;
    const float dx = M3dNearby(s->eye.x - x), dz = M3dNearby(s->eye.z - z), far = sqrtf(dx * dx + dz * dz);
    if (gone > 0 && gone < 8 && far < 6.0f * (float)gone) speed += (far * 60 / (float)gone - speed) * 0.12f, way += far;
    else if (gone) speed = 0;
    x = s->eye.x, z = s->eye.z, number = s->view->number;
    s->speed = speed, s->drift = way;
    s->pace[0] = far > 1e-3f ? dx / far * speed : 0, s->pace[1] = far > 1e-3f ? dz / far * speed : 0;
}

/* What the air adds: the game's glow by lines below its horizon, moved to the distances these lines show of the sea. Rain, snow and blown sand
 * take the view as well. */
static void Mist(M3dShot *s)
{
    const M3dEye *e = &s->eye;
    s->mist_from = 1 / M3dMost(e->brim, 1);
    memset(s->mist, 0, sizeof s->mist), memset(s->fog, 0, sizeof s->fog);
    if (!e->split) return;
    const float horizon = powf(e->up / (3 * M3dMost(e->bend, 1e-20f)), 0.25f);
    const M3dSky *k = s->sky_now;
    const float thick = k ? 0.34f * k->rain + 0.18f * k->storm + 0.55f * k->snow + 0.75f * k->sand + 0.05f * k->cover : 0, dust = k ? k->sand : 0;
    s->fog_rgb = s->haze[2];
    const M3dColour sand = { 104 * (s->sky_rgb[0] + s->sun_rgb[0]), 166 * (s->sky_rgb[1] + s->sun_rgb[1]), 208 * (s->sky_rgb[2] + s->sun_rgb[2]) };
    s->fog_rgb = (M3dColour){ s->fog_rgb.b + (sand.b - s->fog_rgb.b) * dust, s->fog_rgb.g + (sand.g - s->fog_rgb.g) * dust, s->fog_rgb.r + (sand.r - s->fog_rgb.r) * dust };
    /* So does the horizon behind it. */
    for (int i = 0; i < kHaze && dust > 0; i++) { const float part = dust * M3dClamp(1.1f - (float)i / kHaze, 0, 1); s->haze[i] = (M3dColour){ s->haze[i].b + (sand.b - s->haze[i].b) * part, s->haze[i].g + (sand.g - s->haze[i].g) * part, s->haze[i].r + (sand.r - s->haze[i].r) * part }; }
    for (int i = 0; i <= kMists; i++) {
        const float near = s->mist_from + (float)i / kMists * (1.0f / 60 - s->mist_from), far = M3dLeast(1 / near, horizon);
        const float lines = M3dClamp(e->f / (float)e->scale * ((e->up + e->bend * far * far * far * far) / far - e->dip), 0, kHaze);
        const int at = M3dFloor(lines);
        const float part = lines - (float)at;
        const M3dColour none = { 0, 0, 0 }, a = at < kHaze ? s->glow[at] : none, b = at + 1 < kHaze ? s->glow[at + 1] : none;
        s->mist[i] = (M3dColour){ a.b + (b.b - a.b) * part, a.g + (b.g - a.g) * part, a.r + (b.r - a.r) * part };
        const float deep = M3dMost(1 / near - 40, 0) / 150;
        s->fog[i] = 1 - expf(-thick * deep * (0.5f + deep));
    }
}

int M3dFlightDraw(const M3dFlightView *v, uint32_t *out, int wide, int scale)
{
    static M3dLand land;
    static Mesh mesh;
    static M3dShot shot;
    static size_t room;
    static float *near;
    static uint32_t *face;
    if (!M3dCutsMake(v->rom, v->rom_size) || !M3dLandOf(&land, v->vram) || !M3dGrainMake()) return 0;
    shot.view = v, shot.land = &land, shot.out = out, shot.time = (float)(v->number % 216000) / 60;
    M3dGroundLight(&shot);
    if (!EyeOf(&shot.eye, &land, v, wide, scale)) return 0;
    const size_t dots = (size_t)shot.eye.w * (size_t)shot.eye.h;
    if (dots > room) {
        free(near), free(face), free(s_rough);
        near = malloc(dots * sizeof *near), face = malloc(dots * sizeof *face), s_rough = malloc(dots * sizeof *s_rough);
        room = near && face && s_rough ? dots : 0;
        if (!room) return 0;
    }
    shot.near = near, shot.face = face;
    mesh.shot = &shot;
    Pace(&shot);
    M3dGaleBegin(&shot);
    Light(&shot);
    if (v->depth && !M3dShadeMake(&land, shot.sun)) return 0;
    M3dSeaBegin(&shot);
    M3dSkyRead(&shot);
    M3dCraftRead(&shot);
    Mist(&shot);
    M3dGaleFill(&shot);
    if (!FindPieces(&mesh, &land)) return 0;
    FindStands(&mesh, &land), shot.stand = mesh.stand;
    if (!v->depth) mesh.pieces = mesh.marks = mesh.stands = 0;
    M3dParallel(PlaceBand, &mesh);
    M3dParallel(DrawBand, &mesh);
    if (v->depth) M3dParallel(KeepBand, &shot);
    M3dParallel(FinishBand, &shot);
    return 1;
}
