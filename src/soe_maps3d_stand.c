/*
 * 3D maps, the flights: bodies in the picture (soe_maps3d_bodies.h). Every card of the land that is in sight is a stand: near ones are drawn as they are built, far
 * ones as the small picture of the same body, and between two finenesses the dots go over one by one. What was seen of a leaf (its place in the
 * picture, its light) is noted beside the distance, so that each dot is coloured once.
 */
#include "soe_maps3d_bodies.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_read.h"

enum { kMaxStands = 14000, kFar = kFineness, kShares = 16, kWhich = 14 /* bits */, kRanks = 256 };
#define kFineFrom 96.0f                 /* dots of the picture a thing is wide where the fine one begins, and the coarse one */
#define kCoarseFrom 20.0f

/* near, and the rest times near: that is straight across the picture. */
typedef struct Corner { float x, y, near, u, v, light; } Corner;

static struct {
    M3dStand stand[kMaxStands], sorted[kMaxStands];
    int stands, corners, room;
    Corner *corner;
} s_all;

/* ---- which ---- */

/* As far as the land goes: none of them grows or shrinks or comes out of nothing. The near ones first, they hide the rest. */
void M3dStandsFind(M3dShot *s)
{
    const M3dEye *e = &s->eye;
    const M3dLand *l = s->land;
    const float reach = e->split ? M3dLeast(e->brim, kLandSize / 2 - 20) : e->up * (float)e->w / e->f * 0.75f + 20;
    const int plot = kLandSize / kPlots, x0 = M3dFloor((e->x - reach) / (float)plot), x1 = M3dFloor((e->x + reach) / (float)plot), z0 = M3dFloor((e->z - reach) / (float)plot), z1 = M3dFloor((e->z + reach) / (float)plot);
    int first_of[kRanks + 1] = { 0 };
    s_all.stands = s_all.corners = 0, s->stand = s_all.sorted;
    if (!s->view->depth) return;
    for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) {
        const int at = (z & (kPlots - 1)) * kPlots + (x & (kPlots - 1)), first = l->plot[at], last = l->plot[at + 1];
        const float dx = ((float)x + 0.5f) * (float)plot - e->x, dz = ((float)z + 0.5f) * (float)plot - e->z;
        if (first == last || dx * dx + dz * dz > (reach + 12) * (reach + 12) || !M3dInSight(e, dx, dz, 12, 26)) continue;
        for (int i = first; i < last && s_all.stands < kMaxStands; i++) {
            const float cx = M3dNearby(l->card[i].x - e->x), cz = M3dNearby(l->card[i].z - e->z), far = sqrtf(cx * cx + cz * cz);
            const int rank = (int)M3dLeast(far / (reach + 14) * kRanks, kRanks - 1);
            s_all.stand[s_all.stands++] = (M3dStand){ .card = i, .x0 = rank };
            first_of[rank + 1]++;
        }
    }
    for (int i = 0; i < kRanks; i++) first_of[i + 1] += first_of[i];
    for (int i = 0; i < s_all.stands; i++) s_all.sorted[first_of[s_all.stand[i].x0]++] = s_all.stand[i];
}

/* How it is shown: rep[0] on `part` of kShares dots, rep[1] on the others. */
static void Choose(M3dStand *to, const M3dBody *b, float wide)
{
    static const float kFrom[2] = { kFineFrom, kCoarseFrom };
    to->rep[0] = to->rep[1] = b->stays ? kCoarse : kFar, to->part = kShares;
    for (int i = 0; i < 2; i++) {
        const float over = wide / kFrom[i];
        if (over <= 0.84f || (i && b->stays)) continue;
        to->rep[0] = (uint8_t)i;
        to->part = over >= 1.16f ? kShares : (uint8_t)((over - 0.84f) / 0.32f * kShares + 0.5f);
        if (to->part < kShares) to->rep[1] = (uint8_t)(i + 1);
        return;
    }
}

/* Where one is seen: its box in the picture, and its small picture's place. */
static void Look(const M3dShot *s, M3dStand *to)
{
    const M3dEye *e = &s->eye;
    const M3dCard *c = &s->land->card[to->card];
    const M3dBody *b = &kM3dBody[c->cut];
    const float x = e->x + M3dNearby(c->x - e->x), z = e->z + M3dNearby(c->z - e->z), tall = b->tall * c->wide;
    const M3dSpot foot = M3dSpotOf(e, x, c->up, z), mid = M3dSpotOf(e, x, c->up + tall * 0.6f, z);
    to->x1 = to->x0 = 0, to->corners = 0;
    if (b->tall <= 0 || foot.near <= 0 || mid.near <= 0 || (e->split && foot.near < 1 / e->brim)) return;
    const float dot = e->f * foot.near, wide = c->wide * dot, angle = (float)c->turn * (6.2831853f / 256), reach = b->reach * wide + 2, high = tall * dot * (e->split ? 1 : 0.35f) + 2;
    const float bx0 = foot.x - reach - (e->split ? high * fabsf(e->right[1]) : high), bx1 = foot.x + reach + (e->split ? high * fabsf(e->right[1]) : high);
    const float by0 = foot.y - (e->split ? high + reach * 0.6f : high + reach), by1 = foot.y + (e->split ? reach * 0.8f : high + reach);
    if (bx1 < 0 || by1 < 0 || bx0 > (float)e->w || by0 > (float)e->h) return;
    to->turn_c = cosf(angle), to->turn_s = sinf(angle);
    to->near = foot.near, to->per = 1 / wide;
    Choose(to, b, wide);
    if (e->split) {
        /* Upright is upright in the world: it leans with the horizon. */
        to->x = foot.x, to->y = foot.y, to->s = e->right[1], to->c = -e->down[1];
    } else {
        to->x = mid.x, to->y = mid.y, to->near = mid.near;
        to->c = e->right[0] * to->turn_c + e->right[2] * to->turn_s, to->s = e->down[0] * to->turn_c + e->down[2] * to->turn_s;
    }
    to->sway = c->wind ? (float)c->wind / 128 * (0.012f + (s->sky_now ? 0.035f * M3dLeast(s->sky_now->wind, 2) : 0)) * (0.5f + sinf(s->time * 1.9f + c->x * 0.19f + c->z * 0.13f)) : 0;
    to->x0 = M3dCeil(M3dMost(bx0, 0) - 0.5f), to->x1 = M3dCeil(M3dLeast(bx1, (float)e->w) - 0.5f), to->y0 = M3dCeil(M3dMost(by0, 0) - 0.5f), to->y1 = M3dCeil(M3dLeast(by1, (float)e->h) - 0.5f);
    for (int k = 0; k < 2; k++) if (to->rep[k] != kFar && (!k || to->part < kShares)) to->corners += b->level[to->rep[k]].count;
    /* One light for all the leaves of one, as somebody would have drawn it. */
    to->sun = M3dGroundSun(s, x + s->sun[0] * c->wide * 0.4f, c->up + tall * 0.9f, z + s->sun[2] * c->wide * 0.4f);
}

void M3dStandsLook(const M3dShot *s, int band, int bands)
{
    for (int i = band; i < s_all.stands; i += bands) Look(s, &s_all.sorted[i]);
}

/* Between the two: room for their corners. */
int M3dStandsRoom(void)
{
    int all = 0;
    for (int i = 0; i < s_all.stands; i++) s_all.sorted[i].first = all, all += s_all.sorted[i].corners;
    if (all > s_all.room) {
        free(s_all.corner);
        s_all.corner = malloc((size_t)all * 5 / 4 * sizeof *s_all.corner);
        s_all.room = s_all.corner ? all * 5 / 4 : 0;
    }
    return s_all.corner || !all;
}

void M3dStandsPlace(const M3dShot *s, int band, int bands)
{
    const M3dEye *e = &s->eye;
    for (int i = band; i < s_all.stands; i += bands) {
        const M3dStand *t = &s_all.sorted[i];
        if (!t->corners) continue;
        const M3dCard *c = &s->land->card[t->card];
        const M3dBody *b = &kM3dBody[c->cut];
        const float x = e->x + M3dNearby(c->x - e->x), z = e->z + M3dNearby(c->z - e->z), k = c->wide, bent = t->sway / M3dMost(b->tall, 0.1f);
        Corner *to = s_all.corner + t->first;
        for (int r = 0; r < 2; r++) {
            if (t->rep[r] == kFar || (r && t->part == kShares)) continue;
            const M3dBodyLevel *l = &b->level[t->rep[r]];
            const M3dBodyDot *d = kM3dBodyDot + l->dots;
            for (int n = 0; n < l->count; n++, d++, to++) {
                const float lean = bent * d->up * d->up;
                const M3dSpot p = M3dSpotOf(e, x + (d->x * t->turn_c - d->z * t->turn_s + lean) * k, c->up + d->up * k, z + (d->x * t->turn_s + d->z * t->turn_c + lean * 0.5f) * k);
                *to = (Corner){ p.x, p.y, p.near, d->u * p.near, d->v * p.near, d->light * p.near };
            }
        }
    }
}

/* ---- drawing ---- */

/* Which of sixteen shares a dot belongs to: neighbours are far apart. */
static const uint8_t kShare[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };

static inline int SizeOf(const M3dSheet *sheet, float per)
{
    int size = 0;
    while (size < sheet->sizes - 1 && per > (float)(2 << size) * 0.8f) size++;
    return size;
}

/* One side of a body, both of its faces if it has two. from, to: the shares it gets. */
static void Side(const M3dShot *s, const M3dSheet *sheet, int size, int how, const Corner *a, const Corner *b, const Corner *c, uint32_t face, int from, int to, int y0, int y1)
{
    /* Most of its sides lie in another band. */
    if ((a->y < (float)y0 && b->y < (float)y0 && c->y < (float)y0) || (a->y > (float)y1 && b->y > (float)y1 && c->y > (float)y1) || a->near <= 0 || b->near <= 0 || c->near <= 0) return;
    float area = (b->x - a->x) * (c->y - a->y) - (b->y - a->y) * (c->x - a->x);
    if (area < 0) {
        if (!(how & kBothSides)) return;
        const Corner *t = b;
        b = c, c = t, area = -area;
    }
    if (area < 1e-4f) return;
    const Corner *up = a, *mid = b, *low = c, *t;
    if (up->y > mid->y) t = up, up = mid, mid = t;
    if (mid->y > low->y) t = mid, mid = low, low = t;
    if (up->y > mid->y) t = up, up = mid, mid = t;
    const int first = M3dCeil(M3dMost(up->y, (float)y0) - 0.5f), last = M3dCeil(M3dLeast(low->y, (float)y1) - 0.5f), w = s->eye.w;
    if (first >= last || M3dMost(a->x, M3dMost(b->x, c->x)) < 0 || M3dLeast(a->x, M3dLeast(b->x, c->x)) > (float)w) return;
    const float abx = b->x - a->x, aby = b->y - a->y, acx = c->x - a->x, acy = c->y - a->y, per = 1 / area;
#define Slopes(q, across, downward) const float across = ((b->q - a->q) * acy - (c->q - a->q) * aby) * per, downward = ((c->q - a->q) * abx - (b->q - a->q) * acx) * per
    Slopes(near, nx, ny); Slopes(u, ux, uy); Slopes(v, vx, vy); Slopes(light, lx, ly);
#undef Slopes
    const float all = (low->x - up->x) / (low->y - up->y), upper = mid->y > up->y ? (mid->x - up->x) / (mid->y - up->y) : 0, lower = low->y > mid->y ? (low->x - mid->x) / (low->y - mid->y) : 0;
    const float k = 1 / (float)(1 << size), most_u = (float)sheet->w - 0.01f, most_v = (float)sheet->h - 0.01f;
    const int sw = (sheet->w + (1 << size) - 1) >> size, holes = how & kWithHoles, whole = !from && to == kShares;
    const uint32_t *dot = sheet->dot[size];
    for (int y = first; y < last; y++) {
        const float row = (float)y + 0.5f, one = up->x + (row - up->y) * all, two = row < mid->y ? up->x + (row - up->y) * upper : mid->x + (row - mid->y) * lower;
        const int x0 = M3dCeil(M3dMost(M3dLeast(one, two), 0) - 0.5f), x1 = M3dCeil(M3dLeast(M3dMost(one, two), (float)w) - 0.5f);
        if (x0 >= x1) continue;
        float *near = s->near + (size_t)y * (size_t)w;
        uint32_t *of = s->face + (size_t)y * (size_t)w, *leaf = s->leaf + (size_t)y * (size_t)w;
        const uint8_t *share = kShare[y & 3];
        const float px = (float)x0 + 0.5f - a->x, py = row - a->y;
        float n = a->near + px * nx + py * ny;
        const float u = a->u + px * ux + py * uy, v = a->v + px * vx + py * vy, l = a->light + px * lx + py * ly;
        for (int x = x0; x < x1; x++, n += nx) {
            /* Three of four lie behind something: nothing else is worked out for those. */
            if (n <= near[x] || (!whole && (share[x & 3] < from || share[x & 3] >= to))) continue;
            const float i = (float)(x - x0), far = 1 / n, tu = M3dClamp((u + i * ux) * far, 0, most_u), tv = M3dClamp((v + i * vx) * far, 0, most_v);
            if (holes && !(dot[(int)(tv * k) * sw + (int)(tu * k)] >> 31)) continue;
            near[x] = n, of[x] = face, leaf[x] = (uint32_t)(tu * 16) << 20 | (uint32_t)(tv * 16) << 8 | (uint32_t)M3dClamp((l + i * lx) * far * 128, 0, 255);
        }
    }
}

/* The small picture. Only where there is something on it. */
static void Small(const M3dShot *s, int which, int from, int to, int y0, int y1)
{
    const M3dStand *t = &s_all.sorted[which];
    const M3dBody *b = &kM3dBody[s->land->card[t->card].cut];
    const int view = s->eye.split ? kFromBeside : kFromAbove;
    const M3dSheet *sheet = &b->far[view];
    const float all = kM3dFarWide * t->per;
    const int size = SizeOf(sheet, all);
    const float k = 1 / (float)(1 << size), per = all * k;
    const int w = (sheet->w + (1 << size) - 1) >> size, h = (sheet->h + (1 << size) - 1) >> size, first = t->y0 > y0 ? t->y0 : y0, last = t->y1 < y1 ? t->y1 : y1;
    const uint32_t *dot = sheet->dot[size];
    for (int y = first; y < last; y++) {
        float *near = s->near + (size_t)y * (size_t)s->eye.w;
        uint32_t *face = s->face + (size_t)y * (size_t)s->eye.w;
        const uint8_t *share = kShare[y & 3];
        const float dy = (float)y + 0.5f - t->y;
        float dx = (float)t->x0 + 0.5f - t->x, u = sheet->foot * k + (dx * t->c + dy * t->s) * per, v = ((float)sheet->h - b->sole[view]) * k - (dx * t->s - dy * t->c) * per;
        const float du = t->c * per, dv = -t->s * per;
        for (int x = t->x0; x < t->x1; x++, u += du, v += dv) {
            if (near[x] >= t->near || u < 0 || v < 0 || share[x & 3] < from || share[x & 3] >= to) continue;
            const int iu = (int)u, iv = (int)v;
            if (iu < w && iv < h && dot[iv * w + iu] >> 31) near[x] = t->near, face[x] = kCardFace | (uint32_t)which;
        }
    }
}

/* Is anything of it to be seen in this band? What stands before it has been drawn already; in a wood that is most of it. */
static int Hidden(const M3dShot *s, const M3dStand *t, float reach, int y0, int y1)
{
    const float nearest = t->near / M3dMost(1 - t->near * reach, 0.05f);
    const int first = t->y0 > y0 ? t->y0 : y0, last = t->y1 < y1 ? t->y1 : y1;
    for (int y = first; y < last; y++) {
        const float *near = s->near + (size_t)y * (size_t)s->eye.w;
        int open = 0;
        for (int x = t->x0; x < t->x1; x++) open |= near[x] < nearest;
        if (open) return 0;
    }
    return 1;
}

void M3dStandsDraw(const M3dShot *s, int y0, int y1)
{
    const M3dEye *e = &s->eye;
    const float wide = 1 / e->f;
    for (int i = 0; i < s_all.stands; i++) {
        const M3dStand *t = &s_all.sorted[i];
        if (t->x1 <= t->x0 || t->y0 >= y1 || t->y1 <= y0) continue;
        const M3dCard *c = &s->land->card[t->card];
        const M3dBody *b = &kM3dBody[c->cut];
        if (Hidden(s, t, b->reach * c->wide * (e->split ? 1.6f : 3), y0, y1)) continue;
        /* Where the eye is as the body sees it: what looks away from there need not be asked for its place in the picture. */
        const float ex = M3dNearby(e->x - c->x), ez = M3dNearby(e->z - c->z), eu = e->up - c->up - b->tall * c->wide * 0.6f, off = 1 / sqrtf(ex * ex + ez * ez + eu * eu), blur = c->wide * off * 0.7f;
        const float eye[3] = { e->split ? (ex * t->turn_c + ez * t->turn_s) * off : 0, e->split ? eu * off : 1, e->split ? (ez * t->turn_c - ex * t->turn_s) * off : 0 };
        const Corner *at = s_all.corner + t->first;
        for (int r = 0; r < 2; r++) {
            const int from = r ? t->part : 0, to = r ? kShares : t->part;
            if (from >= to) continue;
            if (t->rep[r] == kFar) { Small(s, i, from, to, y0, y1); continue; }
            const M3dBodyLevel *l = &b->level[t->rep[r]];
            const float dot = wide / (t->near * c->wide);                               /* widths to a dot of the picture */
            for (int n = l->first; n < l->first + l->sides; n++) {
                const M3dBodySide *f = &kM3dBodySide[n];
                const float to_us = M3dDot3(f->n, eye);
                if (to_us < (f->how & kOfCrown ? -0.30f : f->how & kBothSides ? -2 : -0.05f) - blur) continue;
                const M3dSheet *sheet = &kM3dSheet[f->cut];
                Side(s, sheet, f->how & kWithHoles ? SizeOf(sheet, dot * f->dense) : 0, f->how, &at[f->dot[0]], &at[f->dot[1]], &at[f->dot[2]], kCardFace | (uint32_t)(n + 1) << kWhich | (uint32_t)i, from, to, y0, y1);
            }
            at += l->count;
        }
    }
}

/* ---- the colour ---- */

M3dColour M3dStandDot(const M3dShot *s, const M3dLook *k, uint32_t face, uint32_t leaf, float x, float y)
{
    const M3dStand *t = &s->stand[face & ((1u << kWhich) - 1)];
    const M3dCard *card = &s->land->card[t->card];
    const M3dBody *b = &kM3dBody[card->cut];
    const int side = (int)((face & ~kCardFace) >> kWhich) - 1;
    const float up = M3dClamp((k->up / M3dMost(s->eye.relief, 0.05f) - card->up) / (b->tall * card->wide), 0, 1);
    M3dColour c;
    float lit = 0.86f, light = 1;
    if (side < 0) {
        const int view = s->eye.split ? kFromBeside : kFromAbove;
        const M3dSheet *sheet = &b->far[view];
        const float per = kM3dFarWide * t->per, dx = x - t->x, dy = y - t->y;
        const M3dFour ink = M3dSheetAt(sheet, sheet->foot + (dx * t->c + dy * t->s) * per, (float)sheet->h - b->sole[view] - (dx * t->s - dy * t->c) * per, per);
        c = M3dTinted(M3dScaled(M3dInk(ink), 255 / M3dMost(M3dByteAt(ink, 3), 90)), s->tint[sheet->row]);
    } else {
        const M3dBodySide *f = &kM3dBodySide[side];
        const M3dSheet *sheet = &kM3dSheet[f->cut];
        const M3dFour ink = M3dSheetAt(sheet, (float)(leaf >> 20) * (1.0f / 16), (float)(leaf >> 8 & 0xFFF) * (1.0f / 16), k->wide / card->wide * f->dense);
        c = M3dTinted(M3dScaled(M3dInk(ink), 255 / M3dMost(M3dByteAt(ink, 3), 90)), s->tint[sheet->row]), light = (float)(leaf & 255) * (1.0f / 128);
        const float n[3] = { f->n[0] * t->turn_c - f->n[2] * t->turn_s, f->n[1], f->n[0] * t->turn_s + f->n[2] * t->turn_c };
        if (f->how & kBuilt) return M3dStoneLit(s, k, M3dScaled(c, light * (float)card->light * (1.0f / 128)), n);
        lit = M3dClamp(0.76f + 0.32f * M3dDot3(n, s->sun), 0.5f, 1.08f);
    }
    c = M3dScaled(c, light * (float)card->light * (kM3dBright / 128));
    if (s->wet > 0) c = M3dScaled(c, 1 - 0.30f * s->wet);
    const float white = M3dSnowed(s, k);
    if (white > 0) {
        /* On the leaves that are drawn light, more the higher they are: the drawing stays. */
        const float pale = M3dLeast((c.b + 2 * c.g + c.r) * (1.0f / 420), 1), lies = M3dClamp((up * 0.8f + pale * 1.1f - 0.45f) * 1.8f, 0, 1) * M3dLeast(white * 1.3f, 1);
        c = M3dMixed(c, (M3dColour){ 130 + 95 * pale, 122 + 92 * pale, 114 + 92 * pale }, lies * 0.85f);
    }
    /* The pictures have light and shade of their own; ours only says how much of it there is. */
    const float sky = 0.78f + 0.24f * up, sun = 0.28f + 0.78f * t->sun * lit;
    return (M3dColour){ c.b * (s->sky_rgb[0] * sky + s->sun_rgb[0] * sun), c.g * (s->sky_rgb[1] * sky + s->sun_rgb[1] * sun), c.r * (s->sky_rgb[2] * sky + s->sun_rgb[2] * sun) };
}
