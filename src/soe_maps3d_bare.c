/*
 * 3D maps, debugging: the room without what adorns it, or without what stands in it (docs/renderer/bones.md, "Hidden, a part leaves plain ground").
 *
 * A thing that is hidden is no hole to be patched. It is a map object in one more state (soe_maps3d_objects.c): where it was drawn the room's grid gets the tiles this room has in such a
 * place, and the room is measured as the game would have it then. So the ground goes on below a hut with its own height, paint, light and waves, nothing throws a shadow or a mirror
 * image any more, and whatever reads the room agrees. The game's own memory stays as it is: all of this is done to a copy.
 *
 * Which tile belongs there the room says itself: the kind of ground that lies beside the thing, and of that the tile the artist put beside such neighbours elsewhere in this room.
 */
#include "soe_maps3d_faces.h"
#include "soe_maps3d_parts.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_props.h"

enum { kRam = 0x20000, kGrid = 0x10000, kStamp = 8 /* bytes: BG1, BG2, collision, and one more */, kNoOrder = 0xDFFF /* a word without the bit that puts it over people */ };
enum { kCellsW = 0x08EE };      /* WRAM: how many cells the grid is wide, and high */
enum { kGone1 = 1, kGone2 = 2, kLaid1 = 4, kLaid2 = 8 };
/* What a tile is as ground: nothing one could lay, a floor, a liquid, a wall, a piece of something larger (leaves, a bank, a cliff), or one plain colour: the nothing round a room. */
enum { kNoGround, kFloorTile, kWetTile, kWallTile, kPieceTile, kVoidTile, kGrounds };

typedef struct Cell { uint16_t word[2], way; } Cell;      /* BG1, BG2; what one may do there */
typedef struct Tile { uint16_t word, way; uint8_t is, open; int many, laid; float near; int by[4][kGrounds] /* what kind of ground lies on each side of it, how often */; } Tile;

static struct {
    int room, cells, wide, active, found;      /* found: how often, so that whoever remembers something knows it is old */
    unsigned off;
    Cell *was, *now;             /* the room's cells as the game has them, and without the things */
    uint8_t *gone;               /* per cell: kGone1 ... */
    uint8_t *ram, *shut;         /* the copy; per node: nobody could walk there; 2: now one could, but not yet */
    float *level;                /* per node: the height of its floor in the room with its things, also below a hut; NAN: none */
    int nodes;
    uint8_t *up;                 /* per node, 1: the ground laid here is lifted off the net, as that beside it is */
    uint8_t *says[2];            /* per cell: what BG2's and BG1's graphic was (M3dSays) */
    uint16_t *place;             /* per cell: where its new stamp lies in the copy; 0: it keeps its own */
} s = { .room = -1 };

static uint16_t Word(const uint8_t *ram, uint32_t at) { return (uint16_t)(ram[at & (kRam - 1)] | ram[(at + 1) & (kRam - 1)] << 8); }
static void Put(uint8_t *ram, uint32_t at, uint16_t v) { ram[at] = (uint8_t)v, ram[at + 1] = (uint8_t)(v >> 8); }

/* ---- which tiles lie side by side in this room -------------------------------------------------- */

enum { kPairs = 1 << 15, kTiles = 2048 };
static struct { uint32_t pair; int many; } s_pair[2][kPairs];      /* side by side, and one above the other */
static Tile s_tile[kTiles];
static int s_tiles;

static int *PairAt(int down, uint16_t a, uint16_t b)
{
    const uint32_t pair = (uint32_t)a << 16 | b;
    uint32_t at = (pair * 0x9E3779B1u) >> 17;
    for (int k = 0; k < 64; k++, at = (at + 1) & (kPairs - 1)) {
        if (!s_pair[down][at].many) s_pair[down][at].pair = pair;
        if (s_pair[down][at].pair == pair) return &s_pair[down][at].many;
    }
    static int full;
    return full = 0, &full;
}

static int IndexOf(uint16_t word) { for (int i = 0; i < s_tiles; i++) if (s_tile[i].word == word) return i; return -1; }

/* The dots of 64 a word draws in its cell. */
static int Draws(const uint16_t *vram, uint32_t tiles, uint16_t word)
{
    int n = 0;
    for (int k = 0; k < 64; k++) n += M3dWorldDot(vram, tiles, word, k % 8 * 2 + (k >> 3 & 1), k / 8 * 2) != 0;
    return n;
}

static int Plain(const uint16_t *vram, uint32_t tiles, uint16_t word)
{
    const int first = M3dWorldDot(vram, tiles, word, 0, 0);
    for (int k = 1; k < 64; k++) if (M3dWorldDot(vram, tiles, word, k % 8 * 2 + (k >> 3 & 1), k / 8 * 2) != first) return 0;
    return 1;
}

static int GroundOf(const M3dWorld *w, int layer, int cell)
{
    const M3dTile *t = (layer ? w->tile2 : w->tile1)[cell];
    const int says = w->says[!layer][cell];
    if (says == kSaysAdorns || says == kSaysShade || says == kSaysStands) return kNoGround;
    if (t && t->stands == kWater && t != &kM3dShoreTile) return kWetTile;
    return says == kSaysFloor ? kFloorTile : says == kSaysWall ? kWallTile : kPieceTile;
}

/* ---- what lies there now ------------------------------------------------------------------------ */

typedef struct Job {
    const M3dWorld *w;
    int layer, cw, ch;
    uint8_t *unknown;            /* per cell: a tile has to be found for it */
    uint8_t *mute;               /* per cell: what lies there says nothing of its neighbours */
    const uint8_t *kept;         /* per cell: the layers a face of the room itself is painted from */
    uint16_t *word;              /* per cell, without its order; 0xFFFF: nothing laid yet */
    uint8_t *ground;             /* per cell: kFloorTile ... */
} Job;

static int Beside(const Job *j, int c, int d)
{
    const int x = c % j->cw, y = c / j->cw;
    return d == 0 ? (x ? c - 1 : -1) : d == 1 ? (x + 1 < j->cw ? c + 1 : -1) : d == 2 ? (y ? c - j->cw : -1) : y + 1 < j->ch ? c + j->cw : -1;
}
/* How often this tile lies so beside what cell c has on side d; -1: nothing is known there. */
static int Fits(const Job *j, int c, int d, uint16_t word)
{
    const int o = Beside(j, c, d);
    if (o < 0 || j->word[o] == 0xFFFF || j->mute[o]) return -1;
    return *PairAt(d >> 1, d & 1 ? word : j->word[o], d & 1 ? j->word[o] : word);
}
/* What speaks against a tile there: neighbours it never has. Half as much where at least their kind lies on that side of it, as earth does below the foot of leaves. */
static float Suits(const Job *j, int c, int tile, int *never)
{
    const Tile *t = &s_tile[tile];
    float sum = logf(t->near + 0.001f);
    *never = 0;
    for (int d = 0; d < 4; d++) {
        const int many = Fits(j, c, d, t->word);
        if (many < 0) continue;
        const int next = IndexOf(j->word[Beside(j, c, d)]), kind = next < 0 ? kNoGround : s_tile[next].is;
        int all = 0;
        for (int k = kFloorTile; k < kGrounds; k++) all += t->by[d][k];
        *never += many ? 0 : t->by[d][kind] && t->by[d][kind] * 4 >= all ? 1 : 2, sum += logf((float)many + 0.05f);
    }
    return sum;
}

/* The kind of ground a cell of the thing belongs to: that of the nearest cell beside the thing. What stands before a wall is wall in its rows, and floor at its feet: so sideways is
 * nearer than up and down. Something that stands on a floor never grew out of the leaves behind it (`stands`). */
static int KindOf(const Job *j, int c, int stands)
{
    enum { kFar = 14 };
    const int x0 = c % j->cw, y0 = c / j->cw;
    int best = kNoGround, near = 1 << 20;
    for (int y = y0 - kFar; y <= y0 + kFar; y++)
        for (int x = x0 - kFar; x <= x0 + kFar; x++) {
            const int o = y * j->cw + x, far = abs(x - x0) + 2 * abs(y - y0);
            if (x < 0 || y < 0 || x >= j->cw || y >= j->ch || j->unknown[o] || j->mute[o] || !j->ground[o]) continue;
            const int d = far + (stands && j->ground[o] == kPieceTile ? 3 * kFar : 0);
            if (d < near) near = d, best = j->ground[o];
        }
    return best;
}

/* How near to c each tile lies: the ground of this place comes before that of another one in the room, and the earth at a thing's foot before the slabs a few steps away. */
static void Near(const Job *j, int c)
{
    enum { kFar = 12 };
    const int x0 = c % j->cw, y0 = c / j->cw;
    for (int i = 0; i < s_tiles; i++) s_tile[i].near = 0;
    for (int y = y0 - kFar; y <= y0 + kFar; y++)
        for (int x = x0 - kFar; x <= x0 + kFar; x++) {
            const int o = y * j->cw + x;
            if (x < 0 || y < 0 || x >= j->cw || y >= j->ch || j->unknown[o] || j->mute[o]) continue;
            const int t = IndexOf(j->word[o]);
            const float d = (float)((x - x0) * (x - x0) + (y - y0) * (y - y0));
            if (t >= 0) s_tile[t].near += 1 / (d * sqrtf(d));
        }
}

/* What touches the thing from cell x of row y outwards; kNoGround: nobody knows. */
static int Touches(const Job *j, int x, int y, int step)
{
    for (int k = 0; k < 4 && x >= 0 && x < j->cw; k++, x += step) if (!j->unknown[y * j->cw + x] && !j->mute[y * j->cw + x]) return j->ground[y * j->cw + x];
    return kNoGround;
}

/* A thicket, a cliff, a wall that ends at a hut on its left and on its right goes on behind it: from the place where it ends on one side straight over to where it ends on the other. Ground
 * one could walk on behind the thing stays ground. */
static void Behind(const Job *j, uint8_t *kind)
{
    const int n = j->cw * j->ch;
    int *todo = malloc((size_t)n * sizeof *todo), *row = malloc((size_t)j->ch * 2 * sizeof *row);
    uint8_t *done = calloc((size_t)n, 1);
    for (int first = 0; todo && row && done && first < n; first++) {
        if (!j->unknown[first] || done[first]) continue;
        int end = 0, top = first / j->cw, last = top, ends[2] = { -1, -1 };
        for (int y = 0; y < j->ch; y++) row[2 * y] = j->cw, row[2 * y + 1] = -1;
        todo[end++] = first, done[first] = 1;
        for (int k = 0; k < end; k++) {
            const int x = todo[k] % j->cw, y = todo[k] / j->cw;
            if (x < row[2 * y]) row[2 * y] = x;
            if (x > row[2 * y + 1]) row[2 * y + 1] = x;
            if (y > last) last = y;
            for (int d = 0; d < 4; d++) { const int o = Beside(j, todo[k], d); if (o >= 0 && j->unknown[o] && !done[o]) done[o] = 1, todo[end++] = o; }
        }
        for (int side = 0; side < 2; side++) for (int y = top; y <= last; y++) {
            const int is = Touches(j, row[2 * y + side], y, side ? 1 : -1);
            if (is == kPieceTile || is == kWallTile) ends[side] = y; else if (is == kFloorTile || is == kWetTile) break;
        }
        if (ends[0] < 0 || ends[1] < 0) continue;
        for (int k = 0; k < end; k++) {
            const int x = todo[k] % j->cw, y = todo[k] / j->cw, x0 = row[2 * y], x1 = row[2 * y + 1], a = Touches(j, x0, y, -1), b = Touches(j, x1, y, 1), way = j->w->ways[todo[k]];
            const float at = x1 > x0 ? (float)(x - x0) / (float)(x1 - x0) : 0.5f;
            if ((float)y > (float)ends[0] + (float)(ends[1] - ends[0]) * at || !(way & 15) || way & 0x2000) continue;
            const int is = at < 0.5f ? a : b, other = at < 0.5f ? b : a;
            kind[todo[k]] = (uint8_t)(is == kPieceTile || is == kWallTile ? is : other == kPieceTile || other == kWallTile ? other : kind[todo[k]]);
        }
    }
    free(todo), free(row), free(done);
}

static void Lay(Job *j, const uint8_t *stands)
{
    enum { kOnce = 6 };
    const int n = j->cw * j->ch;
    uint8_t *kind = calloc((size_t)n, 1), *now = calloc((size_t)n, 1);
    int left = 0;
    for (int c = 0; kind && now && c < n; c++) if (j->unknown[c]) j->word[c] = 0xFFFF, kind[c] = (uint8_t)KindOf(j, c, stands[c]), left += kind[c] != kNoGround;
    if (kind && now) {
        Behind(j, kind), left = 0;
        for (int c = 0; c < n; c++) left += kind[c] != kNoGround;
    }
    /* From the thing's border inwards, each cell with what its known neighbours ask for. The earth at its foot goes on up to the leaves behind it, so what lies beside its own kind comes first. */
    while (kind && now && left > 0) {
        int laid = 0, most = 0;
        for (int c = 0; c < n; c++) {
            now[c] = 0;
            if (!j->unknown[c] || j->word[c] != 0xFFFF || !kind[c]) continue;
            for (int d = 0; d < 4; d++) {
                const int o = Beside(j, c, d), next = o < 0 || j->mute[o] || j->word[o] == 0xFFFF ? -1 : IndexOf(j->word[o]);
                if (next >= 0 && now[c] < 2) now[c] = s_tile[next].is == kind[c] ? 2 : 1;
            }
            if (now[c] > most) most = now[c];
        }
        for (int c = 0; c < n; c++) {
            if (!now[c] || now[c] < most) continue;
            int best = -1, never;
            float suited = -1e9f;
            Near(j, c);
            for (int i = 0; i < s_tiles; i++) {
                if (s_tile[i].is != kind[c] || (!(s_tile[i].near > 0) && kind[c] != kPieceTile)) continue;
                float suits = Suits(j, c, i, &never);
                if (kind[c] == kWallTile && !*PairAt(0, s_tile[i].word, s_tile[i].word)) suits -= kOnce;      /* a wall goes on with the stone that goes on beside itself, not with somebody's window */
                suits -= logf(1 + 2 * (float)s_tile[i].laid / (float)s_tile[i].many);      /* a flower the artist put somewhere twice does not stand here six times */
                if (suits > suited) suited = suits, best = i;
            }
            left--, laid++;
            if (best < 0) kind[c] = 0; else j->word[c] = s_tile[best].word, s_tile[best].laid++;
        }
        if (!laid) break;
    }
    /* Where leaves, a bank or a rock's foot end at the new ground, and the room has a tile that goes between the two, that one. */
    for (int pass = 0; kind && now && pass < 3; pass++)
        for (int c = 0; c < n; c++) {
            if (!j->unknown[c] || j->word[c] == 0xFFFF) continue;
            int never, best = -1, least;
            const int own = IndexOf(j->word[c]);
            if (own < 0) continue;
            Near(j, c);
            float most = Suits(j, c, own, &least);
            if (!least) continue;
            for (int i = 0; i < s_tiles; i++) {
                if (!s_tile[i].is) continue;
                const float suits = Suits(j, c, i, &never);
                if (never < least || (never == least && best >= 0 && suits > most)) least = never, most = suits, best = i;
            }
            if (best >= 0) j->word[c] = s_tile[best].word;
        }
    free(kind), free(now);
}

/* A herb, a stain, a skull drawn with the ground round it was painted over a tile of plain floor, dot for dot: the room's floor that agrees with most of what is left of it. 0: too little is,
 * or it is one colour only: a dark board is no asphalt. */
static int Below(const Job *j, int c, const uint16_t *vram, uint32_t tiles, const uint16_t *cgram, uint16_t *word)
{
    enum { kLeft = 12 /* dots of 64 */, kOthers = 6 /* of them in other colours than the first */, kNever = 8 /* so many dots does a neighbour cost that such a tile never has: the rim of
                                                                                                             * a path agreed with a few more dots of a weed than the plain earth all round it */ };
    const uint16_t thing = s.was[c].word[1];
    int most = kLeft - 1, best = -(1 << 20);
    for (int i = 0; i < s_tiles; i++) {
        int open = s_tile[i].is == kFloorTile;
        for (int d = 0; d < 4; d++) open &= s_tile[i].by[d][kFloorTile] > 0;      /* the dark streak at a cliff's foot has no floor behind it anywhere */
        if (!open) continue;
        int same = 0, first = -1, others = 0;
        for (int k = 0; k < 64 && same + 64 - k >= kLeft; k++) {
            const int x = k % 8 * 2 + (k >> 3 & 1), y = k / 8 * 2, a = M3dWorldDot(vram, tiles, thing, x, y), b = M3dWorldDot(vram, tiles, s_tile[i].word, x, y);
            if (!a || !b || cgram[a] != cgram[b]) continue;
            if (first < 0) first = cgram[a];
            same++, others += cgram[a] != first;
        }
        if (same < kLeft || others < kOthers) continue;
        int suits = same;
        for (int d = 0; d < 4; d++) {
            const int o = Beside(j, c, d);
            if (o >= 0 && !j->unknown[o] && !j->mute[o] && !*PairAt(d >> 1, d & 1 ? s_tile[i].word : j->word[o], d & 1 ? j->word[o] : s_tile[i].word)) suits -= kNever;
        }
        if (suits > best) best = suits, most = same, *word = s_tile[i].word;
    }
    return most >= kLeft;
}

/* All tiles of a layer and how they lie beside each other. */
static void Learn(const Job *j)
{
    const M3dWorld *w = j->w;
    s_tiles = 0;
    memset(s_pair, 0, sizeof s_pair);
    for (int c = 0; c < j->cw * j->ch; c++) {
        if (j->unknown[c] || j->mute[c]) continue;
        int t = IndexOf(j->word[c]);
        if (t < 0 && s_tiles < kTiles) s_tile[t = s_tiles++] = (Tile){ .word = j->word[c], .way = s.was[c].way, .is = j->ground[c] };
        if (t >= 0) {
            const int open = !s.gone[c] && (!(w->ways[c] & 15) || w->ways[c] & 0x2000);      /* not the way over a porch that is hidden */
            s_tile[t].many++;
            if (open && !s_tile[t].open) s_tile[t].open = 1, s_tile[t].way = w->ways[c];
        }
        for (int d = 0; d < 4; d++) {
            const int o = Beside(j, c, d);
            if (o < 0 || j->unknown[o] || j->mute[o]) continue;
            if (d & 1) ++*PairAt(d >> 1, j->word[c], j->word[o]);
            if (t >= 0) s_tile[t].by[d][j->ground[o]]++;
        }
    }
}

enum { kSome = 8, kHalf = 32 /* dots of 64 */ };
/* What lies below a thing on the layer in front was not made to be seen: a dark square under a doorway, whatever filled the gap. It counts where it goes on from the ground beside the thing as
 * ground does elsewhere in the room. Behind a row of spikes one always saw it (0x0B). */
static void Unseen(const Job *j, const uint8_t *over)
{
    const int n = j->cw * j->ch;
    uint8_t *below = calloc((size_t)n, 1);
    int *todo = malloc((size_t)n * sizeof *todo), end = 0;
    for (int c = 0; below && todo && c < n; c++) {
        below[c] = !j->unknown[c] && !j->mute[c] && !(j->kept[c] & kGone2) && s.gone[c] & kGone1 && over[c] >= (j->ground[c] == kFloorTile ? kSome : kHalf) && !M3dSpikesHere(c);
        if (below[c]) j->mute[c] = 1; else if (!j->unknown[c] && !j->mute[c]) todo[end++] = c;
    }
    Learn(j);
    for (int k = 0; k < end; k++) for (int d = 0; d < 4; d++) {
        const int o = Beside(j, todo[k], d);
        if (o >= 0 && below[o] && *PairAt(d >> 1, j->word[d & 1 ? todo[k] : o], j->word[d & 1 ? o : todo[k]]) > (j->ground[o] == kFloorTile)) below[o] = 0, j->mute[o] = 0, todo[end++] = o;
    }
    for (int c = 0; below && todo && c < n; c++) if (below[c]) j->unknown[c] = 1, j->mute[c] = 0;
    free(below), free(todo);
}

/* A square of leaves that ends at the new ground as leaves never do belonged to the thing as well. 1: there was one. */
static int Squares(const Job *j, const uint8_t *over)
{
    int any = 0;
    for (int c = 0; c < j->cw * j->ch; c++) {
        if (j->unknown[c] || j->kept[c] & kGone2 || !(s.gone[c] & kGone1) || !over[c]) continue;
        int never = 0, laid = 0;
        const int own = IndexOf(j->word[c]);
        for (int d = 0; d < 4; d++) { const int o = Beside(j, c, d); laid |= o >= 0 && j->unknown[o]; }
        if (laid && own >= 0) Suits(j, c, own, &never);
        if (never > 1) j->unknown[c] = 1, any = 1;
    }
    return any;
}

/* The layer in front is empty round most things: then it is empty where they were. Only what stands before something painted there leaves that behind. Thing by thing. */
static void Unpainted(const Job *j, const uint8_t *over, uint16_t empty, int can)
{
    const int n = j->cw * j->ch;
    int *todo = malloc((size_t)n * sizeof *todo);
    uint8_t *done = calloc((size_t)n, 1);
    for (int first = 0; todo && done && can && first < n; first++) {
        if (!j->unknown[first] || done[first]) continue;
        int end = 0, ring = 0, full = 0;
        todo[end++] = first, done[first] = 1;
        for (int k = 0; k < end; k++) for (int d = 0; d < 4; d++) {
            const int o = Beside(j, todo[k], d);
            if (o < 0) continue;
            if (!j->unknown[o]) ring++, full += over[o] > 56 && !(j->w->hung[o] & 1) && !M3dSpikesFoot(o) && !(j->w->tile1[o] && j->w->tile1[o]->stands == kWater);      /* the stone below a spike was painted, and nothing of it behind the spike */
            else if (!done[o]) done[o] = 1, todo[end++] = o;
        }
        if (full * 2 <= ring) for (int k = 0; k < end; k++) s.now[todo[k]].word[0] = empty, s.gone[todo[k]] |= kLaid1, j->unknown[todo[k]] = 0, j->mute[todo[k]] = 1;
    }
    free(todo), free(done);
}

/* A mushroom among leaves of the layer in front: the artist left a gap in them and painted it with its leaves on the layer behind (0x07). All that lies round it behind is covered, so nothing
 * is known there; the leaves close over it, and below them it is as below the others. */
static void Leaves(const Job *j, int c, const uint8_t *over)
{
    int covered = 0, sides = 0, from = -1;
    for (int d = 0; d < 4; d++) {
        const int o = Beside(j, c, d);
        if (o < 0) continue;
        sides++;
        if (!j->unknown[o] && !(s.gone[o] & kGone1) && over[o] > 32) covered++, from = o;
    }
    if (covered < 2 || covered * 4 < sides * 3) return;
    j->word[c] = s.was[from].word[1] & kNoOrder, s.gone[c] |= kGone1;
}

/* A word whose tile draws nothing. */
static int Empty(const uint16_t *vram, uint32_t tiles, uint16_t *word)
{
    for (int k = 0; k < 0x3EF; k++) if (!(k & 1) && !(k & 16) && !Draws(vram, tiles, (uint16_t)k)) { *word = (uint16_t)k; return 1; }
    return 0;
}

static int NodeCell(const M3dWorld *w, int i) { return (i / w->nodes_w >> 2) * w->cells_w + (i % w->nodes_w >> 2); }

static int Memory(int cells)
{
    if (!s.ram && !(s.ram = malloc(kRam))) return 0;
    if (cells * 16 > s.nodes) free(s.shut), free(s.level), free(s.up), s.shut = malloc((size_t)cells * 16), s.up = calloc((size_t)cells, 16), s.level = malloc((size_t)cells * 16 * sizeof *s.level), s.nodes = s.shut && s.level && s.up ? cells * 16 : 0;
    if (!s.nodes) return 0;
    if (cells <= s.cells) return 1;
    free(s.was), free(s.now), free(s.gone), free(s.place), free(s.says[0]), free(s.says[1]);
    s.was = malloc((size_t)cells * sizeof *s.was), s.now = malloc((size_t)cells * sizeof *s.now), s.gone = malloc((size_t)cells), s.place = malloc((size_t)cells * sizeof *s.place), s.says[0] = malloc((size_t)cells), s.says[1] = malloc((size_t)cells);
    s.cells = s.was && s.now && s.gone && s.place && s.says[0] && s.says[1] ? cells : 0;
    return s.cells != 0;
}

/* The dark below a wall is where the wall goes down, whatever lies at its rim: 1 for each cell of it on BG2. */
static uint8_t *Depths(const M3dWorld *w, const uint8_t *gone)
{
    const int cw = w->cells_w, n = cw * w->cells_h;
    uint8_t *deep = calloc((size_t)n, 1);
    for (int more = deep != NULL; more;) {
        more = 0;
        for (int c = cw; c < n; c++) {
            if (deep[c] || w->says[0][c] != kSaysShade) continue;
            deep[c] = (w->says[0][c - cw] == kSaysWall && !(gone[c - cw] & kGone2)) || deep[c - cw] || (c % cw && deep[c - 1]) || (c % cw + 1 < cw && deep[c + 1]) || (c + cw < n && deep[c + cw]);
            more |= deep[c];
        }
    }
    return deep;
}

/* What is one with a hidden thing goes with it: its painted shadow, the crown on its trunk. */
static void Along(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint8_t *over, uint8_t *gone, uint8_t *stands)
{
    const int cw = w->cells_w, n = cw * w->cells_h;
    static uint8_t crown[2][0x400];
    uint8_t *deep = Depths(w, gone);
    for (int k = 0; k < 0x800; k++) crown[k >> 10][k & 0x3FF] = (uint8_t)M3dHangsOn(M3dGraphicHash(vram, k >> 10 ? tiles2 : tiles1, (uint16_t)(k & 0x3FF)));
    for (int more = 1; more;) {
        more = 0;
        for (int c = 0; c < n; c++) for (int k = 0; k < 2; k++) {
            const int tree = M3dTreeAt(c), crowned = !(k == 0 && w->apart) && crown[k][(k ? w->bg2 : w->bg1)[c] & 0x3FF];
            if (gone[c] >> k & 1 || (k && deep && deep[c]) || (!tree && !crowned && w->says[!k][c] != kSaysShade)) continue;
            int near = 0;
            for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
                const int o = c + y * cw + x;
                if (c % cw + x < 0 || c % cw + x >= cw || o < 0 || o >= n || !gone[o]) continue;
                near |= tree ? M3dTreeAt(o) == tree && (k ? w->says[0][c] != kSaysFloor : over[c] > 0) : crowned ? stands[o] : 1;
            }
            if (near) gone[c] |= (uint8_t)(1 << k), stands[c] |= tree || crowned, more = 1;
        }
    }
    free(deep);
}

static int MapCell(const M3dWorld *w, const uint8_t *ram, int c)
{
    const M3dRough *endless = M3dEndlessOf(s.room);      /* not w->room: whoever wants the room measured anew has cleared that */
    return endless ? M3dEndlessCell(endless, ram, ram[kCellsW], Word(ram, kCellsW + 2), c % w->cells_w, c / w->cells_w) : c;
}

/* The new cells' stamps lie where the grid names none, from the bank's end down: the room's own are at its beginning. */
static int Stamps(const M3dWorld *w, const uint8_t *ram)
{
    const int n = w->cells_w * w->cells_h, map = ram[kCellsW] * Word(ram, kCellsW + 2);
    uint8_t *used = calloc(kGrid / kStamp, 1);
    uint16_t *made = malloc((size_t)n * sizeof *made);      /* cells, the first of each sort */
    int makes = 0;
    if (used && made) {
        for (int i = 0; i < map; i++) used[Word(ram, kGrid + 2u * (uint32_t)i) / kStamp] = used[(Word(ram, kGrid + 2u * (uint32_t)i) + kStamp - 1) / kStamp & (kGrid / kStamp - 1)] = 1;
        int at = kGrid / kStamp - 2;
        for (int c = 0; c < n; c++) {
            s.place[c] = 0;
            if (!memcmp(&s.now[c], &s.was[c], sizeof *s.now)) continue;
            for (int k = 0; k < makes && !s.place[c]; k++) if (!memcmp(&s.now[c], &s.now[made[k]], sizeof *s.now)) s.place[c] = s.place[made[k]];
            if (s.place[c]) continue;
            while (at * kStamp > 2 * map + 0x100 && used[at]) at--;
            if (at * kStamp <= 2 * map + 0x100) break;
            s.place[c] = (uint16_t)(at-- * kStamp), made[makes++] = (uint16_t)c;
        }
    }
    const int ok = used && made;
    free(used), free(made);
    return ok;
}

/* The cell whose ground one sees in c: where the description says which ground lies there in the light (`clean`), what is painted there is the shade or the foot of a thing, and no tile to lay
 * elsewhere (the golden foot of the coffins, on the walls of 0x55). Not where a face of the room itself was painted there: below a wall lies floor, but wall is what one sees (`kept`). */
static int Twin(const M3dWorld *w, int c)
{
    const int i = (c / w->cells_w * w->nodes_w + c % w->cells_w) * 4, to = w->beside[i] && !(w->meant[i] & 4) ? NodeCell(w, i + w->beside[i]) : c;
    return to >= 0 && to < w->cells_w * w->cells_h ? to : c;
}

/* Somebody named the ground below the thing that stands here, and only for that (`under`). It counts where a widget stood and no other face is seen there: an adornment hangs before a roof
 * or a wall, and that stays (the pennants before the houses of 0x62). */
static int Named(const M3dWorld *w, int c)
{
    const int i = (c / w->cells_w * w->nodes_w + c % w->cells_w) * 4;
    return w->beside[i] && !(w->meant[i] & (4 | 16 | 128)) && !(s.gone[c] & kM3dGoneBefore);
}

void M3dBareFind(const M3dWorld *w, const M3dModel *m, unsigned off, const uint8_t *ram, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint16_t *cgram)
{
    const int cw = w->cells_w, ch = w->cells_h, n = cw * ch;
    s.active = 0, s.room = -1;
    if (!Memory(n)) return;
    uint8_t *unknown = malloc((size_t)n), *mute = malloc((size_t)n), *ground = malloc((size_t)n), *stands = calloc((size_t)n, 1), *over = malloc((size_t)n), *kept = calloc((size_t)n, 1);
    uint16_t *word = malloc((size_t)n * sizeof *word), empty = 0;
    if (unknown && mute && ground && stands && over && kept && word) {
        for (int c = 0; c < n; c++) s.was[c] = (Cell){ { w->bg1[c], w->bg2[c] }, w->ways[c] };
        memcpy(s.now, s.was, (size_t)n * sizeof *s.now), memcpy(s.says[0], w->says[0], (size_t)n), memcpy(s.says[1], w->says[1], (size_t)n);
        for (int c = 0; c < n; c++) over[c] = (uint8_t)(w->apart || w->veil ? 0 : Draws(vram, tiles1, s.was[c].word[0]));
        M3dPartsGone(w, m, off, over, s.gone, stands);
        for (int c = 0; c < n; c++) if (off >> kM3dWidget & 1 && w->huts) s.gone[c] |= w->hutted[c], stands[c] |= w->hutted[c] != 0;
        Along(w, vram, tiles1, tiles2, over, s.gone, stands);
        M3dFacesKeep(w, kept);
        for (int c = 0; c < n; c++) s.gone[c] &= (uint8_t)~(over[c] ? kept[c] : kept[c] | kGone1);      /* nothing in front that could go */
        for (int i = 0; i < 16 * n; i++) { const int hut = w->hutted[NodeCell(w, i)]; s.shut[i] = isnan(s.level[i]) || hut; if (hut) s.level[i] = w->level[i]; }
        /* Where the description names the ground below the thing (`clean`), that ground lies there: nothing has to be guessed. */
        for (int c = 0; c < n; c++) {
            const int from = (s.gone[c] & (kGone2 | kM3dGoneOwn) || (s.gone[c] && stands[c] && Named(w, c))) && !(kept[c] & kGone2) ? Twin(w, c) : c;
            if (from != c && !(s.gone[from] & (kGone2 | kM3dGoneOwn))) s.now[c].word[1] = s.was[from].word[1], s.gone[c] |= kGone2 | kLaid2;
        }
        for (int c = 0; c < n; c++) s.gone[c] &= (uint8_t)~(kM3dGoneOwn | kM3dGoneBefore);
        const int bare1 = Empty(vram, tiles1, &empty);
        for (int layer = 1; layer >= 0; layer--) {
            Job j = { w, layer, cw, ch, unknown, mute, kept, word, ground };
            const uint8_t bit = layer ? kGone2 : kGone1;
            for (int c = 0; c < n; c++) {
                const int two = Draws(vram, tiles2, s.was[c].word[1]);
                word[c] = s.was[c].word[layer] & kNoOrder, ground[c] = (uint8_t)GroundOf(w, layer, c);
                if (ground[c] == kPieceTile && Plain(vram, layer ? tiles2 : tiles1, word[c])) ground[c] = kVoidTile;
                unknown[c] = s.gone[c] & bit;
                if (layer && !unknown[c] && s.gone[c] & kGone1 && two < 64 && !(kept[c] & kGone2)) unknown[c] = 1;      /* nothing was painted below it */
                mute[c] = layer ? over[c] > 32 && !(s.gone[c] & kGone1) : w->hung[c] & 1;
                if (layer && !(kept[c] & kGone2) && Twin(w, c) != c && (!unknown[c] || s.gone[c] & kLaid2)) word[c] = s.was[Twin(w, c)].word[1] & kNoOrder, ground[c] = (uint8_t)GroundOf(w, 1, Twin(w, c)), unknown[c] = 0;
                if (!unknown[c] && !ground[c]) mute[c] = 1;
            }
            if (layer) Unseen(&j, over);
            else Unpainted(&j, over, empty, bare1);
            Learn(&j);
            for (int c = 0; layer && c < n; c++) {
                uint16_t below;
                if (unknown[c] && s.gone[c] & kGone2 && w->says[0][c] >= kSaysAdorns && w->says[0][c] != kSaysShade && KindOf(&j, c, stands[c]) == kFloorTile && Below(&j, c, vram, tiles2, cgram, &below)) word[c] = below, s.now[c].word[1] = below, s.gone[c] |= kLaid2, unknown[c] = 0;
            }
            Lay(&j, stands);
            for (int turn = 0; layer && turn < 4 && Squares(&j, over); turn++) Lay(&j, stands);
            for (int c = 0; layer && bare1 && c < n; c++) if (unknown[c] && word[c] == 0xFFFF && !over[c]) Leaves(&j, c, over);
            for (int c = 0; c < n; c++) if (unknown[c] && word[c] != 0xFFFF) s.now[c].word[layer] = word[c], s.gone[c] |= layer ? kLaid2 : kLaid1;
            if (!layer) continue;
            for (int c = 0; c < n; c++) {      /* the way over it is the one such ground has */
                if (!s.gone[c]) continue;
                const int t = IndexOf(s.now[c].word[1] & kNoOrder);
                if (t >= 0 && (stands[c] || s.gone[c] & kLaid2)) s.now[c].way = (uint16_t)((s.was[c].way & ~0x200F) | (s_tile[t].way & 0x200F));
            }
        }
        s.wide = cw, s.room = w->room, s.off = off, s.active = Stamps(w, ram), s.found++;
    }
    free(unknown), free(mute), free(ground), free(stands), free(over), free(kept), free(word);
}

int M3dBareKnows(int room, unsigned off) { return s.active && s.room == room && s.off == off; }
void M3dBareForget(void) { s.active = 0; }

/* The game's memory with the room as it is without the things; NULL: it has changed where one stood, and has to be looked at again. */
const uint8_t *M3dBareRam(const M3dWorld *w, const uint8_t *ram)
{
    const int n = w->cells_w * w->cells_h;
    if (!s.active || w->cells_w != s.wide) { s.active = 0; return NULL; }
    memcpy(s.ram, ram, kRam);
    for (int c = 0; c < n; c++) {
        const int at = MapCell(w, ram, c);
        if (at < 0) continue;
        const uint32_t stamp = kGrid + Word(ram, kGrid + 2u * (uint32_t)at);
        const Cell is = { { Word(ram, stamp), Word(ram, stamp + 2) }, Word(ram, stamp + 4) };
        if (memcmp(&is, &s.was[c], sizeof is)) { if (s.gone[c]) { s.active = 0; return NULL; } s.was[c] = s.now[c] = is; }
    }
    for (int c = 0; c < n; c++) {
        const int at = s.place[c] ? MapCell(w, ram, c) : -1;
        if (at < 0) continue;
        Put(s.ram, kGrid + 2u * (uint32_t)at, s.place[c]);
        Put(s.ram, kGrid + s.place[c], s.now[c].word[0]), Put(s.ram, kGrid + s.place[c] + 2u, s.now[c].word[1]), Put(s.ram, kGrid + s.place[c] + 4u, s.now[c].way);
    }
    return s.ram;
}

/* For soe_maps3d_objects.c: what was hidden is an object in another state. */
void M3dBareChanged(const uint8_t *ram, int cells, uint8_t *changed, uint16_t *first)
{
    if (!s.active || ram != s.ram) return;
    for (int c = 0; c < cells && c < s.cells; c++) if (s.place[c]) changed[c] = kM3dOther | kM3dLooks, first[c] = s.was[c].way;
}

void M3dBareShut(M3dWorld *w)
{
    for (int i = 0; s.active && i < w->nodes_w * w->nodes_h; i++) if (s.shut[i] && w->walk[i] && M3dBareCell(w, NodeCell(w, i))) w->walk[i] = 0, s.shut[i] = 2;
}

/* The floors were found anew: without a gourd two of them are one, a threshold alone between shut places is taken for a rock's top, and the whole room starts from another zero. What one
 * walked on before stays as high as it was; where something stood it is as high as the floor beside it. */
void M3dBareOpen(M3dWorld *w)
{
    const int gw = w->nodes_w, n = gw * w->nodes_h;
    if (!s.active) {
        if (Memory(w->cells_w * w->cells_h)) for (int i = 0; i < n; i++) s.level[i] = w->walk[i] ? w->level[i] : NAN;
        return;
    }
    int *todo = malloc((size_t)n * sizeof *todo), end = 0;
    for (int i = 0; i < n; i++) if (!isnan(s.level[i]) && s.shut[i] != 1) s.shut[i] = s.shut[i] != 0, w->walk[i] = 1, w->level[i] = s.level[i];
    for (int i = 0; todo && i < n; i++) if (w->walk[i]) todo[end++] = i;
    for (int k = 0; k < end; k++) {
        const int i = todo[k], near[4] = { i + gw < n ? i + gw : -1, i % gw ? i - 1 : -1, i % gw + 1 < gw ? i + 1 : -1, i - gw };
        for (int d = 0; d < 4; d++) if (near[d] >= 0 && s.shut[near[d]] == 2) s.shut[near[d]] = 1, w->walk[near[d]] = 1, w->level[near[d]] = w->level[i], todo[end++] = near[d];
    }
    for (int i = 0; i < n; i++) if (s.shut[i] == 2) s.shut[i] = 1, w->walk[i] = 1;
    free(todo);
}

void M3dBareShape(M3dWorld *w)
{
    enum { kFar = 64 /* nodes */, kNoStep = 4 /* pixels a node: it climbs as a path does */ };
    const int gw = w->nodes_w, gh = w->nodes_h, cells = w->cells_w * w->cells_h;
    uint8_t *ground = s.active ? malloc((size_t)cells) : NULL;
    for (int c = 0; ground && c < cells; c++) ground[c] = M3dBareCell(w, c) ? 0 : (uint8_t)GroundOf(w, 1, c);
    for (int i = 0; ground && i < gw * gh; i++) {
        const int c = NodeCell(w, i), x0 = i % gw, y0 = i / gw, is = M3dBareCell(w, c) ? GroundOf(w, 1, c) : 0;
        s.up[i] = 0;
        if (is != kFloorTile && is != kWetTile) continue;      /* a sign hung on its wall, which stays where it is */
        int best = -1, near = 4 * kFar;
        for (int y = y0 - kFar / 3; y <= y0 + kFar / 3; y++) for (int x = x0 - kFar; x <= x0 + kFar; x++) {
            const int d = abs(x - x0) + 3 * abs(y - y0), o = y * gw + x;
            if (d < near && x >= 0 && y >= 0 && x < gw && y < gh && ground[NodeCell(w, o)] == is) near = d, best = o;
        }
        if (best < 0) continue;
        /* On a path, a rock whose top is lifted off the net the ground is up there, and what lies below is what they stand on. */
        if (w->meant[i] & w->meant[best] & 4 && fabsf(w->said[1][i] - w->said[1][best]) < kNoStep * (float)(1 + near)) { s.up[i] = 1; continue; }
        if (w->meant[i] & 8) w->cover[i] = 0;
        /* Where the description says which ground lies here in the light (`clean`), that one: what was laid may have shade painted on it, from a thing that is no longer there. */
        const int clean = w->beside[i] && !M3dBareCell(w, NodeCell(w, i + w->beside[i])) ? w->meant[i] & (16 | 128) : 0;
        w->meant[i] = (uint8_t)clean;
        if (!clean) w->beside[i] = 0;
        w->said[0][i] = w->said[1][i] = w->said[0][best];
        if (!w->terraces) w->level[i] = w->level[best];
    }
    free(ground);
}

/* The collision that is shown stays the game's. */
void M3dBareWays(M3dWorld *w) { for (int c = 0; s.active && c < w->cells_w * w->cells_h && c < s.cells; c++) w->ways[c] = s.was[c].way; }

int M3dBareUp(const M3dWorld *w, int node) { return M3dBareCell(w, NodeCell(w, node)) && s.up[node]; }
int M3dBareCell(const M3dWorld *w, int cell) { return s.active && s.room == w->room && cell >= 0 && cell < s.cells && s.place[cell]; }
/* A line that names a place where nearly all is hidden speaks of the thing: how high its porch is, that it is a ball. Lines of floors, slopes and cliffs speak of the room.
 * Asked often: remembered for each line. */
int M3dBareLine(const M3dRough *l)
{
    static struct { const M3dRough *line; int found, bare; } known[256];
    if (!s.active || s.room != l->room || (l->kind >= kRoughCliff && l->kind <= kRoughGrass) || l->kind == kRoughRampNorthWest || l->kind == kRoughRampNorthEast) return 0;
    const size_t at = (size_t)l / sizeof *l % 256;
    if (known[at].line == l && known[at].found == s.found) return known[at].bare;
    int in = 0, bare = 0;
    for (int y = l->y0 >> 4; y < (l->y1 + 15) >> 4; y++) for (int x = l->x0 >> 4; x < (l->x1 + 15) >> 4; x++) {
        const int c = y * s.wide + x;
        if (x >= 0 && x < s.wide && c >= 0 && c < s.cells) in++, bare += s.place[c] != 0;
    }
    known[at].line = l, known[at].found = s.found;
    return known[at].bare = bare * 4 > in * 3;      /* a stage with furniture on most of it stays as high as it is */
}

int M3dBareWay(const M3dWorld *w, int cell) { return M3dBareCell(w, cell) ? s.was[cell].way : w->collision[cell]; }
int M3dBareOff(const M3dWorld *w, int part) { return s.active && s.room == w->room && s.off >> part & 1; }
int M3dBareFace(const M3dWorld *w, float x, float row)
{
    const int cell = (int)floorf(row / 16) * w->cells_w + (int)floorf(x / 16);
    return M3dBareCell(w, cell) && s.gone[cell] & kM3dGoneFace;
}
int M3dBareSays(const M3dWorld *w, int layer, int cell) { return M3dBareCell(w, cell) && s.gone[cell] & kM3dGoneFace ? s.says[layer][cell] : w->says[layer][cell]; }
