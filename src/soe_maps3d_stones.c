/*
 * 3D maps: what lies about in a desert (docs/renderer/props.md, *Loose stones*). Pebbles, skulls, ribs, flat boulders and upright rocks are drawings on BG1 with
 * nothing else in their tiles, so a sheet lifted by tiles pulled them up into the air in a slope. Here each piece that hangs together is a body of its own on
 * its own lowest row; the upright rock has a level top and a round front. The dunes are a drawing on BG2, four tiles by four: the sand itself rises to their crest.
 */
#include "soe_maps3d_world.h"
#include "soe_maps3d_props.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* Tiles full of them: three kinds of rubble, a flat boulder (two tiles), a skull, ribs. */
static const uint32_t kLoose[] = { 0x120962A5, 0x274C2E57, 0x5BF6B493, 0xF7F0ACF9, 0x81F39504, 0x13E8B8B0, 0xD41C5A41 };
/* The upright rock, two tiles by three. */
static const uint32_t kUpright[6] = { 0x1AFA71BC, 0xB3273654, 0xFEF308B1, 0xFB1EDADD, 0xB877AEFB, 0x2405DE2B };
/* The dune, row by row; it is always drawn mirrored. */
static const uint32_t kDune[16] = { 0x7880BFFC, 0x0B081B1D, 0x42F6AC93, 0x85C856C6, 0x27CC1023, 0x2F1637E5, 0xF2D74116, 0x3F7B8D32,
                                    0x264E796D, 0x78BC68DA, 0xD435F405, 0x94A7BDFD, 0x51D6AA57, 0x37230D38, 0xF841D6F1, 0x7206D545 };
enum { kMaxCells = 1500, kMaxPieces = 3000, kMaxRocks = 200, kMaxDunes = 4000, kWide = 64 /* no piece is wider */, kLoneDots = 3, kRockWide = 32, kRockTall = 48 };

typedef struct Piece { int16_t x0, y0, x1, y1; uint8_t foot[kWide]; uint8_t most; float deep, ground; } Piece;      /* foot: per column the row below its lowest dot, counted from y0 */
static struct { int cell, part; uint16_t of[256]; uint8_t far[256]; } s_loose[kMaxCells];      /* per dot: its piece + 1, and how far from its outline */
static Piece s_piece[kMaxPieces];
static struct { int16_t x, y; float ground; } s_rock[kMaxRocks];
static struct { int cell, part; } s_dune[kMaxDunes];
static int s_cells, s_pieces, s_rocks, s_dunes;
static int16_t *s_at;            /* per cell of the room: which of s_loose + 1; below 0: a rock's */
static int s_room_w, s_room_cells;

int M3dStony(uint32_t graphic)
{
    for (size_t i = 0; i < sizeof kLoose / sizeof *kLoose; i++) if (graphic == kLoose[i]) return 1;
    for (int i = 0; i < 6; i++) if (graphic == kUpright[i]) return 2 + i;
    return 0;
}

int M3dDuneTile(uint32_t graphic)
{
    for (int i = 0; i < 16; i++) if (graphic == kDune[i]) return i + 1;
    return 0;
}

void M3dStonesBegin(const M3dWorld *w)
{
    const int cells = w->cells_w * w->cells_h;
    if (cells > s_room_cells) free(s_at), s_at = malloc((size_t)cells * sizeof *s_at), s_room_cells = s_at ? cells : 0;
    if (s_at) memset(s_at, 0, (size_t)cells * sizeof *s_at);
    s_room_w = w->cells_w, s_cells = s_pieces = s_rocks = s_dunes = 0;
}

/* `part`: what M3dStony said. */
void M3dStonesAt(int cell, int part) { if (s_at && s_cells < kMaxCells) s_loose[s_cells].cell = cell, s_loose[s_cells].part = part, s_at[cell] = (int16_t)++s_cells; }
void M3dDunesAt(int cell, int part) { if (s_dunes < kMaxDunes) s_dune[s_dunes].cell = cell, s_dune[s_dunes++].part = part - 1; }

static int Slot(int x, int y)
{
    if (x < 0 || y < 0 || x >= s_room_w * 16) return -1;
    const int cell = (y >> 4) * s_room_w + (x >> 4);
    return cell < s_room_cells && s_at[cell] > 0 ? s_at[cell] - 1 : -1;
}
static int Of(int x, int y) { const int s = Slot(x, y); return s < 0 ? 0 : s_loose[s].of[(y & 15) * 16 + (x & 15)]; }
static int Far(int x, int y, int piece) { const int s = Slot(x, y), at = (y & 15) * 16 + (x & 15); return s < 0 || s_loose[s].of[at] != piece ? 0 : s_loose[s].far[at]; }

/* Whatever hangs together with this dot. Two stones that touch are one. */
static void Gather(int x0, int y0)
{
    static int16_t todo[4096][2];
    if (s_pieces == kMaxPieces) return;
    const int id = s_pieces + 1;
    Piece *p = &s_piece[s_pieces];
    int n = 1, dots = 0;
    *p = (Piece){ .x0 = (int16_t)x0, .y0 = (int16_t)y0, .x1 = (int16_t)(x0 + 1), .y1 = (int16_t)(y0 + 1) };
    todo[0][0] = (int16_t)x0, todo[0][1] = (int16_t)y0, s_loose[Slot(x0, y0)].of[(y0 & 15) * 16 + (x0 & 15)] = (uint16_t)id;
    for (; dots < n; dots++) {
        const int x = todo[dots][0], y = todo[dots][1];
        for (int k = 0; k < 9; k++) {
            const int a = x + k % 3 - 1, b = y + k / 3 - 1, s = Slot(a, b), at = (b & 15) * 16 + (a & 15);
            if (s < 0 || s_loose[s].of[at] != 0xFFFF || n == 4096 || abs(a - x0) >= kWide / 2 || b - y0 >= 200) continue;
            s_loose[s].of[at] = (uint16_t)id, todo[n][0] = (int16_t)a, todo[n++][1] = (int16_t)b;
            if (a < p->x0) p->x0 = (int16_t)a;
            if (a >= p->x1) p->x1 = (int16_t)(a + 1);
            if (b < p->y0) p->y0 = (int16_t)b;
            if (b >= p->y1) p->y1 = (int16_t)(b + 1);
        }
    }
    s_pieces++;
    /* How far each dot is from the outline, there and back; and where each column stands, evened out over its neighbours: a boulder's foot is no comb. */
    for (int turn = 0; turn < 2; turn++)
        for (int k = 0; k < (p->x1 - p->x0) * (p->y1 - p->y0); k++) {
            const int i = turn ? (p->x1 - p->x0) * (p->y1 - p->y0) - 1 - k : k, x = p->x0 + i % (p->x1 - p->x0), y = p->y0 + i / (p->x1 - p->x0), d = turn ? 1 : -1;
            if (Of(x, y) != id) continue;
            uint8_t *far = &s_loose[Slot(x, y)].far[(y & 15) * 16 + (x & 15)];
            const int near[4] = { Far(x + d, y, id) + 3, Far(x, y + d, id) + 3, Far(x + d, y + d, id) + 4, Far(x - d, y + d, id) + 4 };
            if (!turn) *far = 255;
            for (int q = 0; q < 4; q++) if (near[q] < *far) *far = (uint8_t)near[q];
            if (turn && *far > p->most) p->most = *far;
        }
    uint8_t low[kWide];
    for (int x = p->x0; x < p->x1; x++) { int y = p->y1; while (y > p->y0 && Of(x, y - 1) != id) y--; low[x - p->x0] = (uint8_t)(y - p->y0); }
    for (int x = 0; x < p->x1 - p->x0; x++) {
        int most = 0;
        for (int d = -6; d <= 6; d++) if (x + d >= 0 && x + d < p->x1 - p->x0 && low[x + d] > most) most = low[x + d];
        p->foot[x] = (uint8_t)most;
    }
    const int wide = p->x1 - p->x0, tall = p->y1 - p->y0;
    p->deep = fminf(8, 0.42f * (float)(wide < tall ? wide : tall));
    if (dots < kLoneDots) p->deep = 0;
}

/* The upright rock is one only when all of it is there: round pillars are put together from the same tiles. */
static void FindRocks(const M3dWorld *w)
{
    const int cw = w->cells_w;
    for (int s = 0; s < s_cells; s++) {
        const int c = s_loose[s].cell;
        int whole = s_loose[s].part == 2 && !(w->bg1[c] & 0xC000) && c % cw + 1 < cw && c / cw + 2 < w->cells_h && s_rocks < kMaxRocks;
        for (int q = 0; whole && q < 6; q++) { const int k = s_at[c + q % 2 + q / 2 * cw]; whole = k > 0 && s_loose[k - 1].part == 2 + q && !(w->bg1[c + q % 2 + q / 2 * cw] & 0xC000); }
        int open = 0;
        for (int q = 0; whole && q < 20; q++) {
            const int x = c % cw - 1 + q % 4, y = c / cw - 1 + q / 4;
            if (x >= 0 && y >= 0 && x < cw && y < w->cells_h && (q % 4 == 0 || q % 4 == 3 || q < 4 || q >= 16)) open += M3dWorldStands(w, x * 16 + 8, y * 16 + 8);
        }
        if (open < 7) continue;       /* of 14 round it: leaning on a cliff it is a part of that */
        s_rock[s_rocks].x = (int16_t)(c % cw * 16), s_rock[s_rocks++].y = (int16_t)(c / cw * 16);
        for (int q = 0; q < 6; q++) s_at[c + q % 2 + q / 2 * cw] = -1;
    }
    for (int s = 0; s < s_cells; s++) if (s_loose[s].part >= 2 && s_at[s_loose[s].cell] > 0) s_at[s_loose[s].cell] = 0;
}

/* The same drawings are painted into cliffs, where they are rock like everything round them: loose is what lies where one can walk, or has that round it. */
static void OnlyOnGround(const M3dWorld *w)
{
    static int16_t todo[kMaxCells];
    static uint8_t met[kMaxCells];
    const int cw = w->cells_w;
    memset(met, 0, sizeof met);
    for (int from = 0; from < s_cells; from++) {
        if (met[from] || s_at[s_loose[from].cell] <= 0) continue;
        int n = 1, open = 0, round = 0;
        todo[0] = (int16_t)from, met[from] = 1;
        for (int k = 0; k < n; k++) {
            const int c = s_loose[todo[k]].cell, x = c % cw, y = c / cw, next[4][2] = { { x - 1, y }, { x + 1, y }, { x, y - 1 }, { x, y + 1 } };
            if (M3dWorldStands(w, x * 16 + 8, y * 16 + 8)) open += 4;
            for (int q = 0; q < 4; q++) {
                if (next[q][0] < 0 || next[q][1] < 0 || next[q][0] >= cw || next[q][1] >= w->cells_h) continue;
                const int is = s_at[next[q][1] * cw + next[q][0]];
                if (is <= 0) round++, open += M3dWorldStands(w, next[q][0] * 16 + 8, next[q][1] * 16 + 8);
                else if (!met[is - 1]) met[is - 1] = 1, todo[n++] = (int16_t)(is - 1);
            }
        }
        if (open < round) for (int k = 0; k < n; k++) s_at[s_loose[todo[k]].cell] = 0;
    }
    int kept = 0;
    for (int s = 0; s < s_cells; s++) if (s_at[s_loose[s].cell]) { s_loose[kept] = s_loose[s]; if (s_at[s_loose[kept].cell] > 0) s_at[s_loose[kept].cell] = (int16_t)(kept + 1); kept++; }
    s_cells = kept;
}

/* Is this cell drawn by the stones? After M3dStonesFind. */
int M3dStonesHave(int cell) { return s_at && s_at[cell] != 0; }

void M3dStonesFind(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1)
{
    const int cw = w->cells_w;
    if (!s_at) return;
    FindRocks(w), OnlyOnGround(w);
    for (int s = 0; s < s_cells; s++) for (int k = 0; k < 256; k++) s_loose[s].far[k] = 0, s_loose[s].of[k] = M3dWorldDot(vram, tiles1, w->bg1[s_loose[s].cell], k & 15, k >> 4) ? 0xFFFF : 0;
    for (int s = 0; s < s_cells; s++) {
        const int c = s_loose[s].cell;
        for (int k = 0; s_at[c] > 0 && k < 256; k++) if (s_loose[s].of[k] == 0xFFFF) Gather(c % cw * 16 + (k & 15), c / cw * 16 + (k >> 4));
    }
}

/* ---- where they stand ---- */

/* The dune's crest from its upper end to its lower one, in dots of the drawing, and how high the sand is there. */
static const float kCrest[][3] = { { 50, 1, 0 }, { 43, 3, 4 }, { 38, 8, 8 }, { 36.5f, 17, 11 }, { 34, 26, 11 }, { 29, 32, 10 }, { 23, 36, 9.5f }, { 22, 42, 9.5f }, { 24.5f, 49, 8 }, { 30, 55, 5.5f }, { 38, 59, 2.5f }, { 50, 62, 0 } };
static float DuneAt(float x, float y)
{
    float best = INFINITY, side = 0, high = 0;
    for (size_t i = 0; i + 1 < sizeof kCrest / sizeof *kCrest; i++) {
        const float *a = kCrest[i], *b = kCrest[i + 1], dx = b[0] - a[0], dy = b[1] - a[1], t = M3dClamp(((x - a[0]) * dx + (y - a[1]) * dy) / (dx * dx + dy * dy), 0, 1);
        const float ox = x - a[0] - t * dx, oy = y - a[1] - t * dy, off = ox * ox + oy * oy;
        if (off < best) best = off, side = dx * oy - dy * ox, high = a[2] + (b[2] - a[2]) * t;
    }
    /* Long and gentle against the wind, short and steep behind the crest. */
    const float kWind = 24, kLee = 17, t = 1 - fminf(1, sqrtf(best) / (side > 0 ? kWind : kLee));
    return high * t * t * (3 - 2 * t);
}

static void Stops(M3dWorld *w, float x0, float x1, float z0, float z1, float top)
{
    for (int z = (int)(z0 / kM3dNode + 0.5f); (float)z < z1 / kM3dNode; z++)
        for (int x = (int)(x0 / kM3dNode + 0.5f); (float)x < x1 / kM3dNode; x++) {
            const int i = z * w->nodes_w + x;
            if (z < 0 || x < 0 || z >= w->nodes_h || x >= w->nodes_w) continue;
            w->top[i] = fmaxf(w->top[i], top), w->top_down[i] = fmaxf(w->top_down[i], top), w->tallest = fmaxf(w->tallest, top);
        }
}

/* Between the top of the upright rock and its front, and its foot: rows of the drawing, every fourth column. */
static const float kEdge[9] = { 11, 12, 13.5f, 16.5f, 17, 14, 11, 9, 9 }, kFoot[9] = { 38, 41, 44, 45.5f, 45.5f, 45, 43.5f, 41, 38 }, kTop[9] = { 11, 9, 3, 2, 6.5f, 5, 3.5f, 9, 9 };
static float Along(const float row[9], float x) { const float a = M3dClamp(x / 4, 0, 7.999f); const int i = (int)a; return row[i] + (row[i + 1] - row[i]) * (a - (float)i); }

void M3dStonesStand(M3dWorld *w)
{
    const int gw = w->nodes_w, cw = w->cells_w;
    /* The floor goes on under all of it, as it is south of it. */
    for (int s = s_cells - 1; s >= 0; s--) {
        int c = s_loose[s].cell, below = c;
        while (below / cw + 1 < w->cells_h && s_at[below]) below += cw;
        const float level = M3dWorldLevel(w, c % cw * 16 + 8, below / cw * 16 + 2);
        for (int k = 0; k < 16; k++) { const int i = (c / cw * 4 + (k >> 2)) * gw + c % cw * 4 + (k & 3); w->low[i] = w->high[i] = w->level[i] = level; }
    }
    for (int d = 0; d < s_dunes; d++)
        for (int k = 0; k < 16; k++) {
            const int c = s_dune[d].cell, i = (c / cw * 4 + (k >> 2)) * gw + c % cw * 4 + (k & 3);
            const float up = DuneAt((float)((s_dune[d].part & 3) * 16 + (k & 3) * 4 + 2), (float)((s_dune[d].part >> 2) * 16 + (k >> 2) * 4 + 2));
            w->low[i] += up, w->high[i] += up, w->level[i] += up;
        }
    for (int n = 0; n < s_pieces; n++) {
        Piece *p = &s_piece[n];
        const int mid = (p->x0 + p->x1) / 2, foot = p->y0 + p->foot[mid - p->x0];
        p->ground = M3dWorldLevel(w, mid, foot < w->h ? foot : w->h - 1);
        /* A pebble is smaller than the net is fine: it would lie in its own shadow. */
        if (p->y1 - p->y0 >= 9 && p->x1 - p->x0 >= 9) Stops(w, p->x0, p->x1, (float)foot + p->ground - 2 * p->deep, (float)foot + p->ground - p->deep / 2, p->ground + 0.55f * (float)p->foot[mid - p->x0]);
    }
    for (int n = 0; n < s_rocks; n++) {
        const int x = s_rock[n].x, y = s_rock[n].y;
        const float ground = s_rock[n].ground = M3dWorldLevel(w, x + 16, y + kRockTall + 2 < w->h ? y + kRockTall + 2 : w->h - 1);
        for (int k = 1; k < 7; k++) {
            const float at = (float)k * 4 + 2, foot = Along(kFoot, at), up = foot - Along(kEdge, at);
            Stops(w, (float)x + at - 2, (float)x + at + 2, (float)y + Along(kTop, at) + up + ground, (float)y + foot + ground, ground + up);
        }
    }
}

int M3dStonesNode(const M3dWorld *w, int node) { return s_at && s_room_w == w->cells_w && s_at[node / w->nodes_w / 4 * w->cells_w + node % w->nodes_w / 4] ? 2 : 0; }

/* ---- bodies ---- */

/* As a gourd's (soe_maps3d_props.c): moved back along the line of sight a dot stays where it was drawn, and the belly comes no nearer than the foot. */
static M3dVertex PiecePoint(const Piece *p, int id, int x, int y)
{
    const float far = (float)(Far(x - 1, y - 1, id) + Far(x, y - 1, id) + Far(x - 1, y, id) + Far(x, y, id)) / 4, in = fminf(1, far / (float)p->most), round = sqrtf(1 - (1 - in) * (1 - in));
    const int column = x - p->x0 < p->x1 - p->x0 ? x - p->x0 : p->x1 - p->x0 - 1;
    const float up = (float)(p->y0 + p->foot[column] - y), back = fminf(p->deep * (1 - round), fmaxf(up, 0));
    return (M3dVertex){ (float)x, p->ground + fmaxf(up, 0) - back, (float)y + up + p->ground - back, (float)x, (float)y, 0.95f + 0.2f * round };
}

/* A point of the rock: `row` of its drawing in column x. Its front stands on its foot, its top is level. */
static M3dVertex RockPoint(int n, float x, float row, float light)
{
    const float foot = Along(kFoot, x), edge = Along(kEdge, x), up = fmaxf(0, row > edge ? foot - row : foot - edge), z = row + up;
    return (M3dVertex){ (float)s_rock[n].x + x, s_rock[n].ground + up, (float)s_rock[n].y + z + s_rock[n].ground, (float)s_rock[n].x + x, (float)s_rock[n].y + row, light };
}

static void Rock(M3dModel *m, int n)
{
    for (int x = 0; x < kRockWide; x += 4) {
        const float a = (float)x, b = (float)(x + 4);
        /* The front turns away towards its sides. */
        const float la = 1 - 0.22f * fabsf(a / 16 - 1) * fabsf(a / 16 - 1), lb = 1 - 0.22f * fabsf(b / 16 - 1) * fabsf(b / 16 - 1);
        const float ea = Along(kEdge, a), eb = Along(kEdge, b);
        M3dQuad(m, RockPoint(n, a, 0, 1), RockPoint(n, b, 0, 1), RockPoint(n, b, eb, 1), RockPoint(n, a, ea, 1));
        for (int k = 0; k < 4; k++) {
            const float t = (float)k / 4, u = (float)(k + 1) / 4;
            M3dQuad(m, RockPoint(n, a, ea + (kRockTall - ea) * t + 0.01f, la), RockPoint(n, b, eb + (kRockTall - eb) * t + 0.01f, lb), RockPoint(n, b, eb + (kRockTall - eb) * u, lb), RockPoint(n, a, ea + (kRockTall - ea) * u, la));
        }
    }
    /* The two sides nobody drew, from the front's edge back to where the top ends: the front's own strokes beside the edge, darker. */
    for (int side = 0; side < 2; side++) {
        const float x = side ? 26 : 4, in = side ? -5 : 5, foot = Along(kFoot, x), edge = Along(kEdge, x), up = foot - edge, back = fmaxf(4, (edge - Along(kTop, x)) + 3), X = (float)s_rock[n].x, Y = (float)s_rock[n].y, G = s_rock[n].ground;
        const M3dVertex v[4] = { { X + x, G + up, Y + foot + G, X + x, Y + edge, 0.72f }, { X + x + in * 0.3f, G + up, Y + foot + G - back, X + x + in, Y + edge, 0.55f },
                                 { X + x + in * 0.3f, G, Y + foot + G - back, X + x + in, Y + foot - 2, 0.55f }, { X + x, G, Y + foot + G, X + x, Y + foot - 2, 0.72f } };
        M3dQuad(m, v[0], v[1], v[2], v[3]);
    }
}

void M3dStonesModel(const M3dWorld *w, M3dModel *m)
{
    const int x1 = w->x + w->view_w, y1 = w->y + w->view_h;
    for (int n = 0; n < s_pieces; n++) {
        const Piece *p = &s_piece[n];
        if (p->x0 >= x1 || p->x1 <= w->x || p->y0 >= y1 || p->y1 <= w->y) continue;
        for (int y = p->y0; y < p->y1; y += 2) for (int x = p->x0; x < p->x1; x += 2) {
            const int r = x + 2 < p->x1 ? x + 2 : p->x1, b = y + 2 < p->y1 ? y + 2 : p->y1;
            if (Of(x, y) != n + 1 && Of(r - 1, y) != n + 1 && Of(x, b - 1) != n + 1 && Of(r - 1, b - 1) != n + 1) continue;
            M3dQuad(m, PiecePoint(p, n + 1, x, y), PiecePoint(p, n + 1, r, y), PiecePoint(p, n + 1, r, b), PiecePoint(p, n + 1, x, b));
        }
    }
    for (int n = 0; n < s_rocks; n++)
        if (s_rock[n].x < x1 && s_rock[n].x + kRockWide > w->x && s_rock[n].y < y1 && s_rock[n].y + kRockTall > w->y) Rock(m, n);
}
