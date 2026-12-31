/*
 * 3D maps: the iron spikes on the walls of the pyramid's mazes and of the palace's court, with a rod from each to the next (docs/renderer/props.md, *Spikes on a wall*).
 * The game draws them half on BG1, before the floor behind the wall, half on the stone they stand on, whichever layer has that: on the sheets they bent with the coping,
 * on cards they were paper. Here their graphics say where each one stands. It is a round body on its own drawn foot, on top of the wall, the rod is round, and the stone
 * below goes on without them.
 */
#include "soe_maps3d_world.h"
#include "soe_maps3d_props.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* In all of these graphics the stone has the colours 1 to 6 and the iron the others. */
enum { kIron = 7, kTall = 21 /* rows from its foot to its tip */, kFootRow = 8 /* of the coping's tile */, kStep = 16, kRodUp = 12, kMaxSpikes = 1600, kMaxRods = 2400, kAround = 8, kRodAround = 6 };
/* across: where the foot is, in half dots from the tile's left side, 0: it has none. along: it stands in a row that runs from north to south. air: so many columns are empty
 * but for the iron. */
typedef struct Kind { uint32_t graphic; uint8_t across, along, air; } Kind;
static const Kind kKinds[] = {
    { 0x60134724, 0, 0, 16 }, { 0xBC0E28FA, 0, 0, 16 }, { 0x1E225727, 0, 0, 16 }, { 0xB453C6CA, 0, 0, 16 }, { 0xC2129CA5, 0, 0, 16 }, { 0xD0776432, 0, 0, 16 },      /* upper halves */
    { 0x988F5A1D, 17, 0, 0 }, { 0xDB2933B5, 17, 0, 0 }, { 0xAA1DA8DA, 17, 0, 0 }, { 0x20D2E68E, 17, 0, 0 }, { 0x9BEDF8AF, 17, 0, 0 },                                 /* on a coping from west to east */
    { 0x77F0CC38, 32, 1, 0 }, { 0x50AD4A17, 32, 1, 0 }, { 0x939EA692, 32, 1, 0 }, { 0x788AE99E, 32, 1, 8 },                                                          /* from north to south, the western half of the stone */
    { 0x9F50A3DF, 0, 1, 0 }, { 0x7DAC19C3, 0, 1, 0 }, { 0xF6B360F1, 0, 1, 0 }, { 0xD7FD04C3, 0, 1, 0 }, { 0x54FE56EA, 0, 1, 0 },                                     /* and the eastern */
};
enum { kKindsAll = sizeof kKinds / sizeof *kKinds, kUppers = 6, kAir = 255 };

/* row: per row from the foot up the piece of the drawing that is its iron there: its row, its first dot and the one after its last. */
typedef struct Spike { float x, y, h; int8_t along, over; int16_t row[kTall]; float from[kTall], to[kTall]; } Spike;
typedef struct SpikeRod { int16_t a, b; float x, row; int across; } SpikeRod;      /* its paint: from this dot on, `across`: along the row, else one place for all of it */
static Spike s_spike[kMaxSpikes];
static SpikeRod s_rod[kMaxRods];
static int s_spikes, s_rods, s_cells_w, s_cells_h;
static uint8_t *s_kind[2];       /* per layer and cell: which of kKinds + 1 */
static size_t s_room;
static uint8_t s_fill[kKindsAll][256];      /* per dot of iron the column whose stone goes on there, or kAir */

int M3dSpikesAny(void) { return s_spikes; }

/* Is this the stone one of them stands on? It is the wall's, and stays when they are hidden. */
int M3dSpikesFoot(int cell) { return s_spikes && cell >= 0 && cell < s_cells_w * s_cells_h && (s_kind[0][cell] > kUppers || s_kind[1][cell] > kUppers); }

/* Do they stand in the layer in front here? One sees what lies behind them. */
int M3dSpikesHere(int cell) { return s_spikes && cell >= 0 && cell < s_cells_w * s_cells_h && s_kind[0][cell]; }

static int IsIron(int layer, int cell, int dot) { return s_kind[layer][cell] && (dot & 15) >= kIron; }

/* What goes on where the iron was: the nearest stone in its row, mirrored, so that no edge is drawn twice. */
static void Fills(int kind, const uint16_t *vram, uint32_t tiles, uint16_t word)
{
    const Kind *k = &kKinds[kind];
    for (int y = 0; y < 16; y++) {
        uint8_t dot[16];
        for (int x = 0; x < 16; x++) dot[x] = (uint8_t)(M3dWorldDot(vram, tiles, word & 0x3FF, x, y) & 15);
        for (int x = 0; x < 16; x++) {
            int best = kAir;
            for (int d = 1; d < 16 && best == kAir && x >= k->air; d++)
                for (int e = -1; e < 2 && best == kAir; e += 2) {
                    const int edge = x + e * d, in = edge + e * (d - 1);
                    if (edge >= k->air && edge < 16 && dot[edge] && dot[edge] < kIron) best = in >= k->air && in < 16 && dot[in] && dot[in] < kIron ? in : edge;
                }
            s_fill[kind][y * 16 + x] = (uint8_t)best;
        }
    }
}

typedef struct Drawing { const M3dWorld *w; const uint16_t *vram; uint32_t tiles[2]; } Drawing;

static int IronAt(const Drawing *d, int x, int y)
{
    if (x < 0 || y < 0 || x >= d->w->w || y >= d->w->h) return 0;
    const int cell = (y >> 4) * d->w->cells_w + (x >> 4), one = M3dWorldDot(d->vram, d->tiles[0], d->w->bg1[cell], x, y);
    if (one) return IsIron(0, cell, one);
    return IsIron(1, cell, M3dWorldDot(d->vram, d->tiles[1], d->w->bg2[cell], x, y));
}

/* How wide its iron is drawn, row by row. Where another one before it or a wall above hides it, the next row below. */
static void Outline(const Drawing *d, Spike *s)
{
    static const float kMost = 4;
    const int foot = (int)s->y, mid = (int)floorf(s->x);
    for (int k = 0; k < kTall; k++) {
        const int y = foot - k;
        int x0 = mid, x1 = mid;
        if (!IronAt(d, x0, y) && IronAt(d, x0 - 1, y)) x0--, x1--;
        const int here = IronAt(d, x0, y);
        while (here && (float)(x0 - 1) >= s->x - kMost && IronAt(d, x0 - 1, y)) x0--;
        while (here && (float)(x1 + 1) < s->x + kMost && IronAt(d, x1 + 1, y)) x1++;
        s->row[k] = (int16_t)y, s->from[k] = (float)x0, s->to[k] = (float)x1 + 1;
        if (!here && k) s->row[k] = s->row[k - 1], s->from[k] = s->from[k - 1], s->to[k] = s->to[k - 1];
    }
}

static void Join(const Drawing *d, int a, int b)
{
    const Spike *p = &s_spike[a], *q = &s_spike[b];
    const float dx = q->x - p->x, dy = q->y - p->y;
    if (s_rods == kMaxRods) return;
    if (!p->along && !q->along) {        /* beside each other, and the rod is drawn */
        if (fabsf(dy) > 1 || dx < 12 || dx > 20 || !IronAt(d, (int)(p->x + dx / 2), (int)p->y - kRodUp)) return;
        s_rod[s_rods++] = (SpikeRod){ (int16_t)a, (int16_t)b, p->x, p->y - kRodUp, 1 };
    } else if (p->along && q->along) {
        if (fabsf(dx) > 1 || fabsf(dy - kStep) > 1) return;
        s_rod[s_rods++] = (SpikeRod){ (int16_t)a, (int16_t)b, p->x, p->y - kRodUp + kStep / 2, 0 };
    } else if (fabsf(dx) > 4 && fabsf(dx) < 12 && fabsf(dy - kStep) <= 1) {        /* round a corner; painted as the rod beside the one of the two that stands in the row */
        const Spike *in = p->along ? q : p;
        const int east = IronAt(d, (int)in->x + 6, (int)in->y - kRodUp);
        s_rod[s_rods++] = (SpikeRod){ (int16_t)a, (int16_t)b, in->x + (east ? 6.0f : -6.0f), in->y - kRodUp, 0 };
    }
}

void M3dSpikesFind(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2)
{
    const size_t cells = (size_t)w->cells_w * (size_t)w->cells_h;
    const Drawing d = { w, vram, { tiles1, tiles2 } };
    uint8_t filled[kKindsAll] = { 0 };
    static uint8_t is[0x400], looked[0x400];
    s_spikes = s_rods = 0;
    if (w->apart || w->veil) return;
    if (cells > s_room) { for (int k = 0; k < 2; k++) free(s_kind[k]), s_kind[k] = malloc(cells); s_room = s_kind[0] && s_kind[1] ? cells : 0; }
    if (cells > s_room) return;
    s_cells_w = w->cells_w, s_cells_h = w->cells_h;
    for (int layer = 0; layer < 2; layer++) {
        const uint16_t *map = layer ? w->bg2 : w->bg1;
        memset(looked, 0, sizeof looked);
        for (size_t c = 0; c < cells; c++) {
            const int slot = map[c] & 0x3FF;
            if (!looked[slot]) {
                const uint32_t graphic = M3dGraphicHash(vram, d.tiles[layer], map[c]);
                looked[slot] = 1, is[slot] = 0;
                for (int k = 0; k < kKindsAll && !is[slot]; k++) if (graphic == kKinds[k].graphic) is[slot] = (uint8_t)(k + 1);
                if (is[slot] && !filled[is[slot] - 1]) filled[is[slot] - 1] = 1, Fills(is[slot] - 1, vram, d.tiles[layer], map[c]);
            }
            s_kind[layer][c] = map[c] & 0x8000 ? 0 : is[slot];
            const Kind *k = s_kind[layer][c] ? &kKinds[s_kind[layer][c] - 1] : NULL;
            if (!k || !k->across || s_spikes == kMaxSpikes) continue;
            const float in = (float)k->across / 2;
            Spike s = { .x = (float)(c % (size_t)w->cells_w * 16) + (map[c] & 0x4000 ? 16 - in : in), .y = (float)(c / (size_t)w->cells_w * 16) + kFootRow + 0.5f, .along = (int8_t)k->along, .over = (int8_t)!layer };
            int known = 0;
            for (int n = 0; n < s_spikes && !known; n++) known = fabsf(s_spike[n].x - s.x) < 1 && fabsf(s_spike[n].y - s.y) < 1;      /* two halves of one stone, or both layers */
            if (!known) s_spike[s_spikes++] = s;
        }
    }
    for (int n = 0; n < s_spikes; n++) Outline(&d, &s_spike[n]);
    /* Where its rod forks to both sides that is drawn over the last one of a row: it is painted like the one before it. */
    for (int n = 0; n < s_spikes; n++) {
        Spike *s = &s_spike[n];
        const int cell = (int)s->y / 16 * w->cells_w + ((int)s->x - 1) / 16, kind = s_kind[0][cell];
        for (int o = 0; s->along && kind && kKinds[kind - 1].air == 8 && o < s_spikes; o++)
            if (fabsf(s_spike[o].x - s->x) < 1 && fabsf(s_spike[o].y + kStep - s->y) < 1) memcpy(s->row, s_spike[o].row, sizeof s->row), memcpy(s->from, s_spike[o].from, sizeof s->from), memcpy(s->to, s_spike[o].to, sizeof s->to);
    }
    for (int a = 0; a < s_spikes; a++) for (int b = 0; b < s_spikes; b++) if (a != b && s_spike[b].y > s_spike[a].y - 2 && s_spike[b].y < s_spike[a].y + 20 && fabsf(s_spike[b].x - s_spike[a].x) < 21) Join(&d, a, b);
}

/* Each stands on the stone it is drawn on, as high as most of its southern edge is: at the rim the net already goes down to the wall's foot, and a card that a room had for a row
 * of them lifted what lies behind. */
void M3dSpikesStand(const M3dWorld *w)
{
    for (int n = 0; n < s_spikes; n++) {
        Spike *s = &s_spike[n];
        const int x0 = (int)floorf(s->x / kM3dNode + 0.5f) - 2, y = (int)s->y / 16 * (16 / kM3dNode) + 3;
        float all[4], best = 0;
        int end = 0, most = 0;
        for (int k = 0; k < 4; k++) {
            const int x = x0 + k, i = y * w->nodes_w + x;
            if (x >= 0 && x < w->nodes_w && y < w->nodes_h) all[end++] = fmaxf(w->high[i], w->low[i]);
        }
        for (int k = 0; k < end; k++) {
            int same = 0;
            for (int j = 0; j < end; j++) same += fabsf(all[j] - all[k]) < 1;
            if (same > most) most = same, best = all[k];
        }
        s->h = best;
    }
}

void M3dSpikesTake(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, int x, int y, int *one, int *two)
{
    const int cell = (y >> 4) * s_cells_w + (x >> 4);
    if (x < 0 || y < 0 || (x >> 4) >= s_cells_w || (y >> 4) >= s_cells_h) return;
    for (int layer = 0; layer < 2; layer++) {
        int *dot = layer ? two : one;
        if (!IsIron(layer, cell, *dot)) continue;
        const uint16_t word = layer ? w->bg2[cell] : w->bg1[cell];
        const int turned = word & 0x4000 ? 15 : 0, from = s_fill[s_kind[layer][cell] - 1][(y & 15) * 16 + ((x & 15) ^ turned)];
        *dot = from == kAir ? 0 : M3dWorldDot(vram, layer ? tiles2 : tiles1, word, from ^ turned, y) & 0x7F;
    }
}

int M3dSpikesDot(int x, int y, int one, int two)
{
    const int cell = (y >> 4) * s_cells_w + (x >> 4);
    if (x < 0 || y < 0 || (x >> 4) >= s_cells_w || (y >> 4) >= s_cells_h || !(s_kind[0][cell] | s_kind[1][cell])) return 0;
    return one ? IsIron(0, cell, one) ? one : 0 : IsIron(1, cell, two) ? two : 0;
}

int M3dSpikesRow(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, int x0, int y0, int x1, int y1)
{
    int iron = 0, all = 0;
    for (int y = y0 > 0 ? y0 : 0; s_spikes && y < y1 && y < w->h; y++)
        for (int x = x0 > 0 ? x0 : 0; x < x1 && x < w->w; x++) {
            const int cell = (y >> 4) * w->cells_w + (x >> 4), dot = M3dWorldDot(vram, tiles1, w->bg1[cell], x, y);
            all += dot != 0, iron += dot && IsIron(0, cell, dot);
        }
    return iron * 2 > all;
}

/* ---- bodies ---- */

/* From the foot up: the height and the radius. A thick belly just over the foot, then a long thin tip. */
static const float kForm[][2] = { { 0, 2.0f }, { 1, 2.9f }, { 3, 3.5f }, { 5, 3.4f }, { 8, 2.8f }, { 11, 2.3f }, { 14, 1.6f }, { 18, 1.0f }, { 21.5f, 0.05f } };
enum { kRings = sizeof kForm / sizeof *kForm };

static float Form(float up)
{
    for (int k = 0; k + 1 < kRings; k++) if (up < kForm[k + 1][0]) return kForm[k][1] + (kForm[k + 1][1] - kForm[k][1]) * M3dClamp((up - kForm[k][0]) / (kForm[k + 1][0] - kForm[k][0]), 0, 1);
    return 0;
}

static M3dVertex On(const Spike *s, int ring, int n)
{
    const float up = kForm[ring][0], r = kForm[ring][1], turn = (float)n * 6.2831853f / kAround, x = s->x + r * cosf(turn);
    const int k = up < kTall - 1 ? (int)up : kTall - 1;
    return (M3dVertex){ x, s->h + up, s->y + s->h - r * sinf(turn), M3dClamp(x, s->from[k] + 0.1f, s->to[k] - 0.1f), (float)s->row[k] + 0.5f, sinf(turn) > 0.1f ? 0.8f : 1 };
}

static void RodModel(M3dModel *m, const SpikeRod *r)
{
    static const float kThick = 1.4f;
    const Spike *a = &s_spike[r->a], *b = &s_spike[r->b];
    if (fabsf(a->h - b->h) > kRodUp) return;
    const float ax = b->x - a->x, ay = b->h - a->h, az = b->y + b->h - a->y - a->h, flat = sqrtf(ax * ax + az * az) + 1e-3f, sx = -az / flat, sz = ax / flat;      /* level, square to its way */
    M3dVertex v[2][kRodAround];
    for (int n = 0; n < kRodAround; n++) {
        const float turn = (float)n * 6.2831853f / kRodAround, out = kThick * cosf(turn), up = kThick * sinf(turn);
        for (int e = 0; e < 2; e++) {
            const float t = (float)e, x = a->x + ax * t + sx * out, h = a->h + kRodUp + ay * t + up, z = a->y + a->h + az * t + sz * out;
            v[e][n] = (M3dVertex){ x, h, z, r->across ? r->x + ax * t : r->x + 0.6f * cosf(turn), r->row + 0.5f + (r->across ? -up : 0), up < -0.5f ? 0.75f : 1 };
        }
    }
    for (int n = 0; n < kRodAround; n++) { const int to = (n + 1) % kRodAround; M3dQuad(m, v[0][to], v[1][to], v[1][n], v[0][n]); }
}

void M3dSpikesModel(const M3dWorld *w, M3dModel *m, int texture)
{
    static const float kMargin = 24;
    if (w->flat || !s_spikes) return;
    M3dBeginMesh(m, texture, 1), m->now = kM3dAdorns;
    const float x0 = (float)w->x, y0 = (float)w->y, x1 = (float)(w->x + w->view_w), y1 = (float)(w->y + w->view_h);
    for (int n = 0; n < s_spikes; n++) {
        const Spike *s = &s_spike[n];
        if (s->x < x0 + 4 || s->x > x1 - 4 || s->y - kTall < y0 || s->y > y1 - 1) continue;
        for (int k = 0; k + 1 < kRings; k++)
            for (int i = 0; i < kAround; i++) M3dQuad(m, On(s, k + 1, i), On(s, k + 1, i + 1), On(s, k, i + 1), On(s, k, i));
    }
    for (int n = 0; n < s_rods; n++) {
        const Spike *a = &s_spike[s_rod[n].a];
        if (a->x > x0 + kMargin && a->x < x1 - kMargin && a->y > y0 + kMargin && a->y < y1 - kMargin) RodModel(m, &s_rod[n]);
    }
}

/* ---- their shadow ---- */

float M3dSpikesClear(float px, float py, float pz, float dx, float dy, float dz, float far)
{
    static const float kShade = 0.88f, kNear = 3, kReach = 24;
    float clear = 1;
    if (dy <= 0.01f) return 1;
    for (int n = 0; n < s_spikes; n++) {
        const Spike *s = &s_spike[n];
        const float z = s->y + s->h, low = (s->h - py) / dy, top = (s->h + kTall - py) / dy;
        if (top < kNear || low > far) continue;
        const float t = M3dClamp((s->x - px) * dx + (z - pz) * dz, fmaxf(low, kNear) * (dx * dx + dz * dz), fminf(top, far) * (dx * dx + dz * dz)) / fmaxf(dx * dx + dz * dz, 1e-4f);
        const float ox = px + dx * t - s->x, oz = pz + dz * t - z, off2 = ox * ox + oz * oz;
        if (off2 > kReach * kReach) continue;
        const float soft = fminf(0.4f + t * 0.012f, 1.6f), off = sqrtf(off2);
        clear *= 1 - kShade * M3dClamp((Form(py + dy * t - s->h) + soft - off) / (2 * soft), 0, 1);
    }
    for (int n = 0; n < s_rods; n++) {
        const Spike *a = &s_spike[s_rod[n].a], *b = &s_spike[s_rod[n].b];
        const float t = (a->h + kRodUp - py) / dy, x = px + dx * t, z = pz + dz * t, az = a->y + a->h, ex = b->x - a->x, ez = b->y + b->h - az, long2 = ex * ex + ez * ez;
        if (t < kNear || t > far || long2 < 1 || fabsf(x - a->x) > kReach || fabsf(z - az) > kReach) continue;
        const float s = M3dClamp(((x - a->x) * ex + (z - az) * ez) / long2, 0, 1), ox = x - a->x - ex * s, oz = z - az - ez * s, soft = fminf(0.4f + t * 0.012f, 1.6f);
        clear *= 1 - kShade * M3dClamp((1.4f + soft - sqrtf(ox * ox + oz * oz)) / (2 * soft), 0, 1);
    }
    return clear;
}
