/*
 * 3D maps, the tiny flowers in the grass (docs/renderer/props.md, "Tiny flowers"). They are a few dots each, painted into the ground, so on the floor they were nothing but a
 * pattern. Here each is a thing of its own that stands a finger high over the grass: it stirs in the wind, gives way to whoever walks past, and lies flat for a while where
 * somebody trod on it. What it covered is the grass beside it.
 */
#include "soe_maps3d_props.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { kMaxMasks = 64, kMaxBlossoms = 24 /* of a tile */, kMaxWalkers = 24 };

/* The graphics that have them, by layer, and which of their sixteen colours are flowers (a bit each). */
static const struct { uint32_t is; uint8_t ground; uint16_t of; } kKinds[] = {
    { 0xF3987B89, 1, 0x0002 }, { 0x25B35BFD, 1, 0x0002 },                                   /* the jungle's, pale yellow in moss */
    { 0xB2AB8D0D, 0, 0xFFFE }, { 0xC93F28D7, 0, 0xFFFE },                                   /* the swamp's, blue, alone on the front layer */
    { 0x0876733A, 1, 0xE000 }, { 0x0A65C8C2, 1, 0xE000 }, { 0x24628CE5, 1, 0xE000 }, { 0x77983DD7, 1, 0xE000 }, { 0x8AC6F264, 1, 0xE000 }, { 0xBE81A0DB, 1, 0xE000 }, { 0xCCBE8919, 1, 0xE000 },      /* violet and white ones in the dark wood */
};

typedef struct Mask { uint16_t word; uint8_t ground, blossoms; uint16_t body[16]; uint8_t fill[256]; struct { uint8_t x0, y0, x1, y1; } blossom[kMaxBlossoms]; } Mask;
static Mask s_mask[kMaxMasks];
/* down: how flat it lies, 0 to 1; lean: how far its top is pushed aside, in pixels; rest: frames until it rises again; at: its place in the model, -1: not in it. */
typedef struct Petal { int16_t x, y; uint8_t wide, tall; uint16_t rest; float ground, down, lean, away; int at; } Petal;
static Petal *s_petal;
static struct { float x, row, dx; int here; } s_walker[kMaxWalkers];
static uint8_t *s_at;            /* per cell: mask + 1 */
static size_t s_cells;
static int s_masks, s_petals, s_room_for;
static unsigned s_tick;

static int MaskOf(const uint16_t *vram, uint32_t tiles, uint16_t word, int ground, uint16_t of)
{
    uint8_t dot[256], group[256] = { 0 }, todo[256];
    int n = 0;
    while (n < s_masks && (s_mask[n].word != word || s_mask[n].ground != ground)) n++;
    if (n < s_masks) return n + 1;
    if (n == kMaxMasks) return 0;
    Mask *m = &s_mask[s_masks++];
    memset(m, 0, sizeof *m), m->word = word, m->ground = (uint8_t)ground;
    for (int i = 0; i < 256; i++) dot[i] = (uint8_t)(of >> (M3dWorldDot(vram, tiles, word, i & 15, i >> 4) & 15) & 1);
    for (int s = 0; s < 256; s++) {
        int end = 1, x0 = 15, x1 = 0, y0 = 15, y1 = 0;
        if (!dot[s] || group[s] || m->blossoms == kMaxBlossoms) continue;
        todo[0] = (uint8_t)s, group[s] = 1;
        for (int q = 0; q < end; q++) {
            const int x = todo[q] & 15, y = todo[q] >> 4;
            if (x < x0) x0 = x;
            if (x > x1) x1 = x;
            if (y < y0) y0 = y;
            if (y > y1) y1 = y;
            for (int b = y - 1; b <= y + 1; b++) for (int a = x - 1; a <= x + 1; a++)
                if (a >= 0 && b >= 0 && a < 16 && b < 16 && dot[b * 16 + a] && !group[b * 16 + a]) group[b * 16 + a] = 1, todo[end++] = (uint8_t)(b * 16 + a);
        }
        for (int q = 0; q < end; q++) m->body[todo[q] >> 4] |= (uint16_t)(1 << (15 - (todo[q] & 15)));
        m->blossom[m->blossoms].x0 = (uint8_t)x0, m->blossom[m->blossoms].x1 = (uint8_t)(x1 + 1), m->blossom[m->blossoms].y0 = (uint8_t)y0, m->blossom[m->blossoms++].y1 = (uint8_t)(y1 + 1);
    }
    /* The heart between four petals is its own too. */
    for (int i = 17; i < 239; i++) if (!dot[i] && dot[i - 1] && dot[i + 1] && dot[i - 16] && dot[i + 16] && (i & 15) && (i & 15) < 15) m->body[i >> 4] |= (uint16_t)(1 << (15 - (i & 15)));
    /* Below each dot the grass goes on: the nearest one that is no flower. */
    for (int i = 0; i < 256; i++) {
        int best = 1 << 20;
        for (int k = 0; k < 256; k++) {
            const int dx = (k & 15) - (i & 15), dy = (k >> 4) - (i >> 4), far = dx * dx + dy * dy;
            if (far < best && !(m->body[k >> 4] >> (15 - (k & 15)) & 1)) best = far, m->fill[i] = (uint8_t)k;
        }
    }
    return s_masks;
}

void M3dPetalsFind(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2)
{
    static uint8_t kind[2][0x400];      /* per tile: 1 not one of them, else which one + 2; 0 not asked yet */
    const int cw = w->cells_w, cells = cw * w->cells_h;
    s_masks = s_petals = 0;
    if ((size_t)cells > s_cells) free(s_at), s_at = malloc((size_t)cells), s_cells = s_at ? (size_t)cells : 0;
    if (!s_cells) return;
    memset(s_at, 0, (size_t)cells), memset(kind, 0, sizeof kind), memset(s_walker, 0, sizeof s_walker);
    if (w->veil) return;
    for (int c = 0; c < cells; c++) for (int k = w->apart; k < 2; k++) {
        const uint16_t word = k ? w->bg2[c] : w->bg1[c];
        const uint32_t tiles = k ? tiles2 : tiles1;
        uint8_t *is = &kind[k][word & 0x3FF];
        if (!*is) {
            const uint32_t hash = M3dGraphicHash(vram, tiles, word);
            *is = 1;
            for (size_t n = 0; n < sizeof kKinds / sizeof *kKinds; n++) if (kKinds[n].is == hash && kKinds[n].ground == k) *is = (uint8_t)(n + 2);
        }
        if (*is < 2 || s_at[c]) continue;
        s_at[c] = (uint8_t)MaskOf(vram, tiles, word, k, kKinds[*is - 2].of);
        if (!s_at[c]) continue;
        const Mask *m = &s_mask[s_at[c] - 1];
        if (s_petals + m->blossoms > s_room_for) {
            Petal *more = realloc(s_petal, (size_t)(s_room_for + 1024) * sizeof *more);
            if (!more) { s_at[c] = 0; continue; }
            s_petal = more, s_room_for += 1024;
        }
        for (int b = 0; b < m->blossoms; b++)
            s_petal[s_petals++] = (Petal){ (int16_t)(c % cw * 16 + m->blossom[b].x0), (int16_t)(c / cw * 16 + m->blossom[b].y0), (uint8_t)(m->blossom[b].x1 - m->blossom[b].x0), (uint8_t)(m->blossom[b].y1 - m->blossom[b].y0), 0, 0, 0, 0, 0, -1 };
    }
}

int M3dPetalDot(int cell, int x, int y, int *fill)
{
    if (!s_cells || !s_at[cell]) return 0;
    const Mask *m = &s_mask[s_at[cell] - 1];
    if (!(m->body[y & 15] >> (15 - (x & 15)) & 1)) return 0;
    *fill = m->ground ? m->fill[(y & 15) * 16 + (x & 15)] : -1;
    return m->ground + 1;
}

int M3dPetalAt(int cell, int x, int y) { int fill; return M3dPetalDot(cell, x, y, &fill) != 0; }

void M3dPetalsStand(const M3dWorld *w)
{
    for (Petal *p = s_petal; p < s_petal + s_petals; p++) {
        const int x = (p->x + p->wide / 2) / kM3dNode, y = (p->y + p->tall) / kM3dNode;
        const int node = (y < w->nodes_h ? y : w->nodes_h - 1) * w->nodes_w + (x < w->nodes_w ? x : w->nodes_w - 1);
        p->ground = w->described && w->meant[node] & 4 ? w->high[node] : w->low[node];      /* land that is drawn on both layers lies as high as the front one */
    }
}

/* A head on a stem: it looks up, a little to the south, and is lit as the grass is. Drawn there it covers just the dots it was painted on. Trodden down it lies on the grass, darker. */
static void Draw(M3dModel *m, const Petal *p, float wind)
{
    const float up = 1 - p->down, u0 = p->x, v0 = p->y, u1 = u0 + p->wide, v1 = v0 + p->tall, low = p->ground + 0.7f + 3.8f * up, high = low + p->tall * 0.4f * up,
        side = wind * up + p->lean * (1 - 0.3f * p->down), back = 1.5f * p->down, light = 1.05f - 0.45f * p->down;
    M3dQuad(m, (M3dVertex){ u0 + side, high, v0 + high + back, u0, v0, light }, (M3dVertex){ u1 + side, high, v0 + high + back, u1, v0, light },
            (M3dVertex){ u1 + side, low, v1 + low, u1, v1, light }, (M3dVertex){ u0 + side, low, v1 + low, u0, v1, light });
}

void M3dPetalsModel(const M3dWorld *w, M3dModel *m)
{
    m->now = kM3dAdorns;
    for (Petal *p = s_petal; p < s_petal + s_petals; p++) {
        p->at = -1;
        if (p->x >= w->x + w->view_w || p->x + p->wide <= w->x || p->y >= w->y + w->view_h || p->y + p->tall <= w->y) continue;
        p->at = m->vertices, Draw(m, p, 0);
        if (m->failed) p->at = -1;
    }
}

void M3dPetalsTouch(int who, float x, float row, int here)
{
    if (who < 0 || who >= kMaxWalkers) return;
    if (here && s_walker[who].here && fabsf(x - s_walker[who].x) > 0.01f) s_walker[who].dx = x > s_walker[who].x ? 1.0f : -1.0f;
    s_walker[who].x = x, s_walker[who].row = row, s_walker[who].here = here;
}

/* Each frame: who is near, what the wind does. The corners in the model move, nothing is built anew. */
void M3dPetalsMove(const M3dWorld *w, M3dModel *m)
{
    enum { kUnder = 7, kBeside = 13, kRest = 480 /* frames */, kLonger = 240 /* some of them so much */ };
    const float t = (float)(s_tick++ % 100000) / 60;
    for (Petal *p = s_petal; !w->flat && p < s_petal + s_petals; p++) {
        if (p->at < 0 || p->at + 6 > m->vertices) continue;
        const float x = p->x + p->wide * 0.5f, row = (float)(p->y + p->tall);
        float lean = 0, trod = 0;
        for (int i = 0; i < kMaxWalkers; i++) {
            if (!s_walker[i].here) continue;
            const float dx = x - s_walker[i].x, dy = (row - s_walker[i].row) * 1.5f, far = sqrtf(dx * dx + dy * dy);
            if (far < kUnder) trod = 1, lean = 1.5f * (s_walker[i].dx < 0 ? -1.0f : 1.0f);
            else if (far < kBeside) lean = (dx < 0 ? -2.2f : 2.2f) * (kBeside - far) / (kBeside - kUnder);
        }
        if (trod > 0) p->rest = (uint16_t)(kRest + (p->x * 37 + p->y * 53) % kLonger), p->away = lean; else if (p->rest) p->rest--;
        const float down = p->rest ? 1.0f : 0.0f, to = p->rest ? p->away : lean;
        p->down += (down - p->down) * (down > p->down ? 0.45f : 0.012f), p->lean += (to - p->lean) * 0.2f;
        /* A gust runs over the meadow from the west; between two gusts they hardly stir. */
        const float gust = 0.5f + 0.5f * sinf(t * 0.7f - x * 0.012f - row * 0.004f), wind = (0.25f + 1.1f * gust * gust) * sinf(t * 3.1f - x * 0.05f + row * 0.09f);
        const int vertices = m->vertices, meshes = m->meshes, count = m->mesh[meshes - 1].count;
        const uint8_t now = m->now;
        m->vertices = p->at, m->now = m->part[p->at / 3];
        Draw(m, p, wind);
        m->vertices = vertices, m->mesh[meshes - 1].count = count, m->now = now;
    }
}
