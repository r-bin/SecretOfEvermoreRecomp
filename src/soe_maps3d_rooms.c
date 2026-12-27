/*
 * 3D maps, the flights: a room's picture (soe_maps3d_rooms.h). The format is described in everscript-vscode's docs/map-format; this reads what a
 * picture needs of it: the size, the palettes, the tile graphics, the grid of metatiles and what each of them puts on the two layers. In the rooms
 * themselves the same comes out of WRAM and VRAM (soe_maps3d_scene.c); in a flight none of them is loaded.
 */
#include "soe_maps3d_rooms.h"

#include <stdlib.h>
#include <string.h>

enum { kRooms = 127, kRoomList = 0x1FFDE7, kGraphicList = 0x2E0000, kPalettes = 0x1CC322, kWindow = 0x1000, kMostCells = 128 * 128, kMostTiles = 512, kMostMeta = 4096, kTile = 128 };

typedef struct Rom { const uint8_t *at; size_t size; } Rom;
static unsigned R8(Rom r, size_t at) { return at < r.size ? r.at[at] : 0; }
static unsigned R16(Rom r, size_t at) { return R8(r, at) | R8(r, at + 1) << 8; }
static size_t FileOf(Rom r, size_t at) { return (R16(r, at) | (size_t)R8(r, at + 2) << 16) & 0x3FFFFF; }

/* ---- the two packings ---- */

typedef struct Bits { Rom r; size_t at; int bit; } Bits;
static unsigned Take(Bits *b, int n)
{
    unsigned v = 0;
    for (; n > 0; n--) { v = v << 1 | (R8(b->r, b->at) >> (7 - b->bit) & 1); if (++b->bit == 8) b->bit = 0, b->at++; }
    return v;
}
static unsigned Peek(Bits b, int n) { return Take(&b, n); }

size_t M3dUnpack(const uint8_t *rom, size_t size, size_t at, uint8_t *out, size_t room)
{
    uint8_t window[kWindow] = { 0 };
    unsigned to = 0;
    size_t n = 0;
    Bits b = { { rom, size }, at, 0 };
    while (n < room && b.at < size) {
        if (Take(&b, 1)) { out[n++] = window[to] = (uint8_t)Take(&b, 8), to = (to + 1) & (kWindow - 1); continue; }
        const unsigned token = Take(&b, 16);
        if (!(token >> 4)) break;
        unsigned from = (token >> 4) - 1;
        for (unsigned i = 0; i < (token & 15) + 2 && n < room; i++) out[n++] = window[to] = window[from & (kWindow - 1)], from++, to = (to + 1) & (kWindow - 1);
    }
    return n;
}

/* The grid of metatiles: each cell guessed from what followed its neighbours before. next: right of it, below it, and the ones before those. */
typedef struct Guess { uint16_t below, right, below2, right2; } Guess;
static int Grid(Rom r, size_t at, int w, int h, unsigned first, uint16_t *grid)
{
    Guess *g = malloc(kMostMeta * sizeof *g);
    if (!g) return 0;
    for (int i = 0; i < kMostMeta; i++) g[i] = (Guess){ (uint16_t)i, (uint16_t)i, (uint16_t)i, (uint16_t)i };
    Bits b = { r, at, 0 };
    unsigned next = first, count = first, mask = 1, above = 0, left = 0;
    int wide = 0, ok = 1;
    for (unsigned t = first; t; t >>= 1) mask <<= 1, wide++;
    for (int i = 0; i < w * h && ok; i++) {
        const unsigned op = Peek(b, 5);
        unsigned v;
        if (op >= 16) Take(&b, 1), v = g[above].below;
        else if (op >= 8) Take(&b, 2), v = Take(&b, wide);
        else if (op >= 6) { Take(&b, 4), v = next++; if (++count & mask) mask <<= 1, wide++; }
        else if (op == 5) Take(&b, 5), v = g[left].right2;
        else if (op == 4) Take(&b, 5), v = g[above].below2;
        else Take(&b, 3), v = g[left].right;
        if (v >= kMostMeta) { ok = 0; break; }
        grid[i] = (uint16_t)v;
        if (i >= w) { Guess *a = &g[above]; if (v != a->below2) a->below2 = a->below; a->below = (uint16_t)v; }
        Guess *l = &g[left];
        if (v != l->right2) l->right2 = l->right;
        l->right = (uint16_t)v, left = v;
        if (i + 1 >= w) above = grid[i + 1 - w];
    }
    free(g);
    return ok;
}

/* ---- one tile of 16x16 dots ---- */

static void TwoStreams(Rom r, size_t at, uint8_t *out)
{
    size_t data = at + (R8(r, at) & 0x7F), order = at + 1;
    int n = 0, low = 0;
#define Order() (low ^= 1, low ? R8(r, order) >> 4 : R8(r, order++) & 15)
    while (n < kTile) {
        unsigned which = R8(r, data++);
        for (int bit = 0; bit < 8 && n < kTile; bit++, which <<= 1) {
            const unsigned a = n ? out[n - 2] : 0, b = n ? out[n - 1] : 0;
            unsigned x = 0, y = 0, times = 1;
            if (!(which & 0x80)) x = R8(r, data), y = R8(r, data + 1), data += 2;
            else {
                const unsigned mode = Order();
                switch (mode) {
                case 0: case 1: case 2: case 3: x = mode & 1 ? 255 : 0, y = mode & 2 ? 255 : 0; break;
                case 4: case 5: x = R8(r, data++), y = mode & 1 ? 255 : 0; break;
                case 6: case 7: x = mode & 1 ? 255 : 0, y = R8(r, data++); break;
                case 8: x = y = R8(r, data++); break;
                case 13: x = a, y = R8(r, data++); break;
                case 14: x = R8(r, data++), y = b; break;
                case 15: x = R8(r, data++), y = x ^ 255; break;
                default: x = a, y = b, times = mode - 8; if (mode == 12) times += Order(); break;
                }
            }
            for (; times && n < kTile; times--) out[n++] = (uint8_t)x, out[n++] = (uint8_t)y;
        }
    }
#undef Order
}

static void TileOf(Rom r, unsigned id, uint8_t *out)
{
    const size_t at = FileOf(r, kGraphicList + id * 3u);
    const unsigned info = R8(r, at);
    if (info & 0x80) { TwoStreams(r, at, out); return; }
    unsigned word[kTile / 2] = { 0 }, n = 0, last = 0;
    size_t from = at + 1;
    if (info & 0x40) {
        const unsigned lead = R8(r, at + 1);
        from = at + 2;
        if (lead & 0x80) { for (last = R16(r, from); n < (lead & 0x3F); n++) word[n] = last; from += 2; } else n = lead & 0x3F;
    }
    for (unsigned i = 0; i <= (info & 0x3F) && n < kTile / 2; i++, from += 2) word[n++] = last = R16(r, from);
    while (n < kTile / 2) word[n++] = last;
    for (int i = 0; i < kTile / 2; i++) out[i * 2] = (uint8_t)word[i], out[i * 2 + 1] = (uint8_t)(word[i] >> 8);
}

static unsigned Dot(const uint8_t *tile, int x, int y)
{
    const uint8_t *b = tile + ((x >> 3) + (y >> 3) * 2) * 32 + (y & 7) * 2;
    const int bit = 7 - (x & 7);
    return (b[0] >> bit & 1u) | (b[1] >> bit & 1u) << 1 | (b[16] >> bit & 1u) << 2 | (b[17] >> bit & 1u) << 3;
}

/* ---- the picture ---- */

enum { kLate = 0x2000, kMirrored = 0x4000, kUpended = 0x8000 };

typedef struct Room {
    int w, h, metas, tiles;
    unsigned shown, under, math;
    uint16_t grid[kMostCells], bg[2][kMostMeta], id[kMostTiles];
    uint16_t colour[8][16];
    uint8_t tile[kMostTiles][kTile];
} Room;

/* A block of the file: how long, how packed, how much comes out of it. */
static size_t Block(Rom r, size_t at, uint8_t *out, size_t most, size_t *next)
{
    const size_t want = R16(r, at + 3);
    *next = at + 2 + R16(r, at);
    if (want > most) return 0;
    if (R8(r, at + 2) == 3) return M3dUnpack(r.at, r.size, at + 5, out, want);
    if (R8(r, at + 2)) return 0;
    for (size_t i = 0; i < want; i++) out[i] = (uint8_t)R8(r, at + 5 + i);
    return want;
}

static int ReadRoom(Room *m, Rom r, int room)
{
    static const size_t kMost = kMostMeta * 6;
    const size_t head = FileOf(r, kRoomList + (size_t)room * 4);
    m->w = (int)R8(r, head + 2), m->h = (int)R8(r, head + 3), m->shown = R8(r, head + 4), m->under = R8(r, head + 5), m->math = R8(r, head + 6);
    if (!m->w || !m->h || m->w * m->h > kMostCells) return 0;
    size_t at = head + 0x0F + R16(r, head + 0x0D);              /* past both lists of triggers */
    at += 2 + R16(r, at);
    const int families = (int)R8(r, at);
    memset(m->colour, 0, sizeof m->colour);
    for (int i = 0; i < families && i < 7; i++) for (int c = 0; c < 16; c++) m->colour[i + 1][c] = (uint16_t)R16(r, kPalettes + R16(r, at + 1 + (size_t)i * 2) * 32u + (size_t)c * 2);
    at += 1 + (size_t)families * 2;
    at += 1 + (size_t)R8(r, at) * 3;                            /* what cycles its colours */
    uint8_t *out = malloc(kMost);
    if (!out) return 0;
    size_t next, got = Block(r, at, out, kMost, &next);
    unsigned sum = 0;
    m->tiles = 0;
    for (size_t i = 0; i + 1 < got && m->tiles < kMostTiles; i += 2) sum += out[i] | (unsigned)out[i + 1] << 8, m->id[m->tiles++] = (uint16_t)sum;
    int ok = got > 0;
    /* Tiles that move, as they begin. */
    at = next;
    const size_t moving = at + 3;
    for (unsigned i = 0; i < R8(r, at) && m->tiles < kMostTiles; i++) m->id[m->tiles++] = (uint16_t)R16(r, moving + R16(r, moving + i * 4 + 2) + 1);
    at = moving + R16(r, at + 1);
    at += 1 + (size_t)R8(r, at) * 2;                            /* its objects */
    const size_t grid = at, more = at + 2 + R16(r, at), known = R16(r, more);
    ok = ok && R8(r, grid + 2) == 7 && R16(r, grid + 3) == (unsigned)(m->w * m->h * 2) && Grid(r, grid + 5, m->w, m->h, known ? R8(r, more + 2) : 0, m->grid);
    got = ok ? Block(r, more + 2 + known, out, kMost, &next) : 0;
    m->metas = (int)(got / 6);
    for (int k = 0; k < 2; k++) for (int i = 0; i < m->metas; i++) { const uint8_t *b = out + (k * m->metas + i) * 2; m->bg[k][i] = (uint16_t)(b[0] | b[1] << 8); }
    free(out);
    for (int i = 0; ok && i < m->tiles; i++) TileOf(r, m->id[i], m->tile[i]);
    return ok && m->metas > 0;
}

static void Wide(uint16_t c, int *bgr) { for (int i = 0; i < 3; i++) { const int v = c >> (10 - i * 5) & 31; bgr[i] = v << 3 | v >> 2; } }

int M3dPageOf(M3dPage *p, const uint8_t *rom, size_t size, int room)
{
    memset(p, 0, sizeof *p);
    if (!rom || room < 0 || room >= kRooms || size < kGraphicList + 0x10000) return 0;
    Room *m = malloc(sizeof *m);
    if (!m) return 0;
    if (!ReadRoom(m, (Rom){ rom, size }, room) || !(p->dot = malloc((size_t)(m->w * m->h) * 256 * sizeof *p->dot))) { free(m); return 0; }
    p->w = m->w * 16, p->h = m->h * 16;
    for (int cz = 0; cz < m->h; cz++) for (int cx = 0; cx < m->w; cx++) {
        const int meta = m->grid[cz * m->w + cx];
        unsigned word[2] = { 0, 0 };
        const uint8_t *tile[2] = { NULL, NULL };
        for (int k = 0; k < 2; k++) {
            word[k] = meta < m->metas ? m->bg[k][meta] : 0;
            const int of = (int)((word[k] >> 5 & 31) * 8 + (word[k] >> 1 & 15));
            if (of < m->tiles) tile[k] = m->tile[of];
        }
        /* Which layer is before the other: a cell that says so on the first, on the second, then the first, then the second. */
        const int second = !(word[0] & kLate) && (word[1] & kLate);
        for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
            unsigned ink[2];
            for (int k = 0; k < 2; k++) {
                const unsigned c = tile[k] ? Dot(tile[k], word[k] & kMirrored ? 15 - x : x, word[k] & kUpended ? 15 - y : y) : 0;
                ink[k] = c ? (k ? 0 : 128) | (word[k] >> 10 & 7) << 4 | c : 0;
            }
            uint8_t *to = p->dot[(cz * 16 + y) * p->w + cx * 16 + x];
            int top = -1;
            for (int i = 0; i < 2 && top < 0; i++) { const int k = i ^ second; if (ink[k] && (m->shown >> k & 1)) top = k; }
            if (top < 0) { memset(to, 0, 4); continue; }
            int c[3], d[3];
            Wide(m->colour[ink[top] >> 4 & 7][ink[top] & 15], c);
            const int below = top ^ 1;
            if ((m->math >> top & 1) && ink[below] && (m->under >> below & 1)) {
                Wide(m->colour[ink[below] >> 4 & 7][ink[below] & 15], d);
                for (int i = 0; i < 3; i++) { const int v = m->math & 0x80 ? c[i] - d[i] : m->math & 0x40 ? (c[i] + d[i]) >> 1 : c[i] + d[i]; c[i] = v < 0 ? 0 : v > 255 ? 255 : v; }
            }
            for (int i = 0; i < 3; i++) to[i] = (uint8_t)c[i];
            to[3] = (uint8_t)ink[top];
        }
    }
    free(m);
    return 1;
}

void M3dPageFree(M3dPage *p) { free(p->dot); memset(p, 0, sizeof *p); }
