/*
 * 3D maps, blocks and cutouts (docs/renderer/props.md): a table, a slab, and what stands on or beside it.
 *
 * On the room's two sheets a table top waved and its chairs hung like cloth. A block is a cuboid with the drawing on its top and its front. A
 * cutout is a drawing that stands upright, as thick as wood. Both are named by a line of the room (soe_maps3d_rough.inc); signs are found by their graphic.
 */
#include "soe_maps3d_props.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* The upper board, the lower one and the post of a sign in the woods, on BG2 with the leaves around it: those are the first six colours. */
static const uint32_t kSign[3] = { 0xDB1CD9C3, 0x83BF3A83, 0x906942B8 };
static const uint32_t kPost = 0x906942B8;
enum { kMaxBlocks = 64, kMaxCards = 96, kMaxFaces = 32, kLeafColours = 6, kThick = 2, kDoorDeep = 16 /* pixels of wall round a doorway */, kStep = 16 };
enum { kMaxTubes = 24, kTubeNodes = 768, kLeastRadius = 8, kOnWall = -1, kHangsFree = 8, kNearFloor = 6 /* cells */ };      /* kOnWall: a cutout's v, it hangs just before the wall; a pipe higher than kHangsFree above the floor stands on none */
typedef struct Rect { int x0, y0, x1, y1, h, sign; float ground; int tube, colours, wall, ball; float mid; int light; } Rect;      /* light: a cutout with a `Shine` of the same size is light, a laser gate: no thickness, no shadow;  tube: its number + 1; ball: it is round all over, as tall as its box, 2 its left half is behind a wall, 3 its right one; mid: the column of its middle; colours of a block: how many rows from its foot are a doorway */
/* A pipe is as thick as it is painted: a rectangle is as wide as its pipe, or a net of the usual thin ones. */
static int Radius(const Rect *r) { return r->ball ? (r->y1 - r->y0) / 2 : r->x1 - r->x0 == 48 && r->y1 - r->y0 > 48 ? 24 : kLeastRadius; }
static float s_swell[kMaxTubes][kTubeNodes];      /* per corner of a tube's net: how far it comes towards us */
static uint8_t s_drawn[kMaxTubes][kTubeNodes];    /* per square: something of it is drawn there */
static Rect s_block[kMaxBlocks], s_card[kMaxCards], s_face[kMaxFaces];      /* s_face: a wall that is named (Face) */
static int s_blocks, s_cards, s_faces, s_hall;       /* s_hall: how high the walls of a hall are (soe_maps3d_hall.c) */

static int In(const Rect *r, int x, int y) { return x >= r->x0 && x < r->x1 && y >= r->y0 && y < r->y1; }

static const Rect *BlockAt(int x, int y)
{
    for (int n = 0; n < s_blocks; n++) if (In(&s_block[n], x, y)) return &s_block[n];
    return NULL;
}

static const Rect *CardAt(int x, int y)
{
    for (int n = 0; n < s_cards; n++) if (In(&s_card[n], x, y)) return &s_card[n];
    return NULL;
}

/* Where something flies before a pipe, the pipe is on BG2; before a block BG2 shows the block. */
static int Painted(const M3dWorld *w, const Rect *r, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, int x, int y)
{
    if (x < r->x0 || x >= r->x1) return 0;
    if (y < r->y0 || y >= r->y1) y = y < r->y0 ? r->y0 : r->y1 - 1;          /* its ends are cut, not round */
    const uint16_t one = w->bg1[(y >> 4) * w->cells_w + (x >> 4)], two = w->bg2[(y >> 4) * w->cells_w + (x >> 4)];
    return (r->colours >> (one >> 10 & 7) & 1 && M3dWorldDot(vram, tiles1, one, x, y)) || (!BlockAt(x, y) && r->colours >> (two >> 10 & 7) & 1 && M3dWorldDot(vram, tiles2, two, x, y));
}

/* A bend ends within a square, and the dots of its rim stayed on the wall as a fringe. */
static uint8_t Drawn(const M3dWorld *w, const Rect *r, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, int x, int y)
{
    int any = 0;
    for (int k = 0; k < kM3dNode * kM3dNode && !any && x < r->x1 && y < r->y1; k++) any = Painted(w, r, vram, tiles1, tiles2, x + k % kM3dNode, y + k / kM3dNode);
    return (uint8_t)any;
}

/* A globe is round however much of it shows. What is drawn beside its circle (a knob, its foot) is as thin as a pipe. */
static void Round(const M3dWorld *w, Rect *r, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2)
{
    const int across = (r->x1 - r->x0) / kM3dNode + 1, down = (r->y1 - r->y0) / kM3dNode + 1;
    const float radius = (float)Radius(r), cy = (float)(r->y0 + r->y1) / 2;
    r->mid = (float)(r->x0 + r->x1) / 2;
    if (across * down > kTubeNodes) { r->tube = 0; return; }
    /* Half of it: from the farthest dot of its middle rows inwards. */
    int far = r->ball == 2 ? r->x0 : r->x1;
    for (int y = (int)cy - 4; r->ball > 1 && y < (int)cy + 4; y++)
        for (int x = r->x0; x < r->x1; x++) if ((r->ball == 2 ? x >= far : x < far) && Painted(w, r, vram, tiles1, tiles2, x, y)) far = r->ball == 2 ? x + 1 : x;
    if (r->ball > 1) r->mid = r->ball == 2 ? (float)far - radius : (float)far + radius;
    for (int i = 0; i < across * down; i++) {
        const int x = r->x0 + i % across * kM3dNode, y = r->y0 + i / across * kM3dNode;
        const float dx = (float)x - r->mid, dy = (float)y - cy, d2 = dx * dx + dy * dy;
        s_swell[r->tube - 1][i] = d2 < radius * radius ? sqrtf(radius * radius - d2) : 0;
        s_drawn[r->tube - 1][i] = Drawn(w, r, vram, tiles1, tiles2, x, y);
    }
}

/* The gleam that runs over a brass globe was taken for a fire. */
int M3dBlockBrass(const M3dEmitter *e)
{
    for (int n = 0; n < s_cards; n++) if (s_card[n].ball && (e->kind == kEmitFlame || e->kind == kEmitStill) && In(&s_card[n], (e->x0 + e->x1) / 2, (e->y0 + e->y1) / 2)) return 1;
    return 0;
}

/* A pipe swells with the distance to its outline, as a circle does: so a bend is round too. */
static void Swell(const M3dWorld *w, Rect *r, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2)
{
    const int across = (r->x1 - r->x0) / kM3dNode + 1, down = (r->y1 - r->y0) / kM3dNode + 1;
    const int radius = Radius(r), wide = 2 * radius + 1;
    if (across * down > kTubeNodes) { r->tube = 0; return; }
    for (int i = 0; i < across * down; i++) {
        const int x = r->x0 + i % across * kM3dNode, y = r->y0 + i / across * kM3dNode;
        int least = radius * radius;
        for (int k = 0; k < wide * wide; k++) {
            const int dx = k % wide - radius, dy = k / wide - radius, d = dx * dx + dy * dy;
            if (d < least && !Painted(w, r, vram, tiles1, tiles2, x + dx, y + dy)) least = d;
        }
        const float in = (float)radius - sqrtf((float)least);
        s_swell[r->tube - 1][i] = sqrtf((float)(radius * radius) - in * in);
        s_drawn[r->tube - 1][i] = Drawn(w, r, vram, tiles1, tiles2, x, y);
    }
}

void M3dBlocksFind(const M3dWorld *w, int room, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2)
{
    int next = 0, tubes = 0;
    s_blocks = s_cards = s_faces = s_hall = 0;
    M3dRodsForget();
    if (w->veil) return;
    for (const M3dRough *l; (l = M3dRoughOf(room, &next));) {
        if (l->kind == kRoughHall) s_hall = l->v > s_hall ? l->v : s_hall;
        const int wall = l->kind == kRoughCard && l->v == kOnWall;
        /* While a room changes, its number is new and the map in memory may still be the smaller one before. */
        const int ball = l->kind == kRoughBall;
        const Rect r = { l->x0, l->y0, l->x1 < w->w ? l->x1 : w->w, l->y1 < w->h ? l->y1 : w->h, wall ? 0 : ball ? l->v % 1000 : l->v, 0, 0, 0, l->colours, wall, ball ? 1 + l->v / 1000 : 0, 0 };
        if (r.x0 < 0 || r.y0 < 0 || r.x1 <= r.x0 || r.y1 <= r.y0) continue;
        if (l->kind == kRoughBlock && s_blocks < kMaxBlocks) s_block[s_blocks++] = r;
        if (l->kind == kRoughFace && s_faces < kMaxFaces) s_face[s_faces++] = r;
        if (l->kind == kRoughCard && s_cards < kMaxCards) s_card[s_cards++] = r;
        if ((l->kind == kRoughTube || r.ball) && s_cards < kMaxCards && tubes < kMaxTubes) {
            s_card[s_cards] = r, s_card[s_cards].tube = ++tubes;
            if (r.ball) Round(w, &s_card[s_cards++], vram, tiles1, tiles2);
            else Swell(w, &s_card[s_cards++], vram, tiles1, tiles2);
        }
    }
    next = 0;
    for (const M3dRough *l; (l = M3dRoughOf(room, &next));)
        for (int n = 0; n < s_cards && l->kind == kRoughShine; n++) s_card[n].light |= !s_card[n].tube && l->x0 == s_card[n].x0 && l->y0 == s_card[n].y0 && l->x1 == s_card[n].x1 && l->y1 == s_card[n].y1;
    for (int c = 0; c < w->cells_w * w->cells_h && s_cards < kMaxCards; c++) {
        const uint16_t word = w->bg2[c];
        if ((word >> 10 & 7) != 5) continue;
        const uint32_t is = M3dGraphicHash(vram, tiles2, word);
        if (is != kSign[0] && is != kSign[1]) continue;
        const int above = c - w->cells_w;
        if (is == kSign[1] && above >= 0 && M3dGraphicHash(vram, tiles2, w->bg2[above]) == kSign[0]) continue;       /* one sign with the board above */
        int down = c;
        while (down + w->cells_w < w->cells_w * w->cells_h) {
            const uint32_t below = M3dGraphicHash(vram, tiles2, w->bg2[down + w->cells_w]);
            if (below != kSign[1] && below != kPost) break;
            down += w->cells_w;
        }
        const int x = c % w->cells_w * 16;
        s_card[s_cards++] = (Rect){ x, c / w->cells_w * 16, x + 16, down / w->cells_w * 16 + 16, 0, 1, 0, 0, 0, 0, 0, 0 };
    }
}

static int OnTube(const Rect *r, int x, int y)
{
    const int across = (r->x1 - r->x0) / kM3dNode + 1, at = (y - r->y0) / kM3dNode * across + (x - r->x0) / kM3dNode;
    const float *swell = s_swell[r->tube - 1] + at;
    if (r->ball || s_drawn[r->tube - 1][at]) return s_drawn[r->tube - 1][at];
    return swell[0] > 0 || swell[1] > 0 || swell[across] > 0 || swell[across + 1] > 0;
}

int M3dBlockFace(int x, int y)
{
    for (int n = 0; n < s_faces; n++) if (In(&s_face[n], x, y)) return 1;
    return 0;
}

int M3dBlockNode(const M3dWorld *w, int node)
{
    const int x = node % w->nodes_w * kM3dNode, y = node / w->nodes_w * kM3dNode;
    if (BlockAt(x, y)) return 2;
    const Rect *card = CardAt(x, y);
    if (!card || card->wall || (card->tube && !OnTube(card, x, y))) return 0;       /* round a pipe and behind a flag the wall goes on */
    if (M3dBlockFace(x, y)) return 0;      /* and behind crates before a wall that is named: its foot was their upper edge */
    return card->tube && card->h > kHangsFree ? 3 : 2;
}

int M3dBlockCard(int x, int y) { const Rect *c = CardAt(x, y); return c && !c->wall && !c->tube && !c->sign; }

/* The wall behind a pipe that hangs: a pipe before it on BG1 often has another piece on BG2, and the wall goes on below both. */
static int Behind(const M3dWorld *w, const Rect *r, const uint16_t *vram, uint32_t tiles2, int x, int y)
{
    for (int cell = y >> 4, k = 0; cell + k < w->cells_h && k < 8; k++) {
        const uint16_t word = w->bg2[(cell + k) * w->cells_w + (x >> 4)];
        const int dot = M3dWorldDot(vram, tiles2, word, x, y);
        if (dot && !(r->colours >> (word >> 10 & 7) & 1)) return dot;
    }
    return 0;
}

/* 0: neither. 1: a cutout's dot, *under the one behind it. 2: a block's. 3: a cutout's dot of BG2 that shines through BG1. 4: the same, just before the wall. */
int M3dBlockDot(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, int x, int y, int one, int two, int *under)
{
    const Rect *card = CardAt(x, y);
    const int cw = w->cells_w, row = (y >> 4) * cw;
    if (card && card->sign && (two & 15) > kLeafColours) {
        *under = two & ~15 | 1;
        for (int d = 1; d < 16; d++)
            for (int s = -1; s < 2; s += 2) {
                const int at = (x & 15) + s * d, dot = at >= 0 && at < 16 ? M3dWorldDot(vram, tiles2, w->bg2[row + (x >> 4)], at, y) : 0;
                if (dot && (dot & 15) <= kLeafColours) { *under = dot; return 1; }
            }
        return 1;
    }
    if (card && card->tube && card->h > kHangsFree && !BlockAt(x, y) && (one ? card->colours >> (one >> 4) & 1 : two && card->colours >> (two >> 4) & 1)) {
        *under = Behind(w, card, vram, tiles2, x, y);
        return 1;
    }
    if (card && card->tube && two && !BlockAt(x, y) && card->colours >> (two >> 4) & 1) {
        const int at = x >= 16 ? x - 16 : x + 16, dot = CardAt(at, y) ? 0 : M3dWorldDot(vram, tiles2, w->bg2[row + (at >> 4)], at, y);
        *under = dot;
        return 1;
    }
    if (card && card->wall && one && two && card->colours >> (two >> 4) & 1 && !(card->colours >> (one >> 4) & 1)) { *under = one; return 4; }
    if (card && card->wall && !one && two && card->colours >> (two >> 4) & 1) {
        /* Painted on the wall itself: the stone beside it goes on behind it. */
        for (int k = 1; k < 8; k++) {
            const int at = x + (k & 1 ? -16 : 16) * ((k + 1) / 2);
            if (at < 0 || at >= w->w || CardAt(at, y)) continue;
            *under = M3dWorldDot(vram, tiles2, w->bg2[row + (at >> 4)], at, y);
            return 1;
        }
        *under = two;
        return 1;
    }
    if (card && !card->sign && !card->tube && !card->wall && card->h > 0 && one && card->colours >> (one >> 4) & 1) {
        /* A statue on its plinth: behind it the artist put filler, the ground goes on as beside it. */
        *under = two;
        /* Floor of its own there, the same as right above or below the thing (behind a torch at a pillar): it stays, whatever carpet lies beside it.
         * At the head of a great column the same stone is filler: it hung in the chasm as a plate (0x29). */
        const int up = (card->y0 >> 4) - 1, down = (card->y1 + 15) >> 4, col = x >> 4;
        for (int k = 0; k < 2 && two; k++)
            if ((up - k >= 0 && (y >> 4) - up < kNearFloor && w->bg2[(up - k) * cw + col] == w->bg2[row + col]) || (down + k < w->cells_h && down - (y >> 4) < kNearFloor && w->bg2[(down + k) * cw + col] == w->bg2[row + col])) return 1;
        for (int k = 1; k < 10; k++) {
            const int at = x + (k & 1 ? -16 : 16) * ((k + 1) / 2);
            if (at < 0 || at >= w->w || CardAt(at, y)) continue;
            const int dot = M3dWorldDot(vram, tiles2, w->bg2[row + (at >> 4)], at, y);
            if (dot) { *under = dot; break; }
        }
        return 1;
    }
    /* Something on BG2 before a carpet that BG1 paints once more: the flame of a torch at a free pillar. */
    if (card && !card->sign && !card->tube && !card->wall && card->h > 0 && two && card->colours >> (two >> 4) & 1) { *under = one ? one : two; return one ? 3 : 1; }
    /* Round the painted glow that carpet lies on the floor and nothing else, a pillar on the wall. */
    if (card && !card->sign && !card->tube && (card->wall || card->h > 0) && one && card->colours >> (w->bg2[row + (x >> 4)] >> 10 & 7) & 1 && !M3dWorldDot(vram, tiles2, w->bg2[row + (x >> 4)], x, y)) return 2;
    if (card && !card->sign && one && (!card->colours || card->colours >> (one >> 4) & 1)) {
        if (card->light && two) { *under = two; return 1; }
        /* The artist left out of BG2 what a thing hides: the tile beside it has it, if it has something on BG1 at all. */
        for (int k = 0; k < 4; k++) {
            static const signed char way[4] = { -16, 16, -32, 32 };
            const int at = x + way[k];
            if (at < 0 || at >= w->w || CardAt(at, y)) continue;
            const int dot = M3dWorldDot(vram, tiles1, w->bg1[row + (at >> 4)], at, y);
            *under = dot ? dot : two;
            return 1;
        }
        *under = two;
        return 1;
    }
    const Rect *b = BlockAt(x, y);
    /* The front of a doorway is a cutout: open where BG1 has no arch, and the floor of BG2 stays on the ground. */
    if (b && b->colours && y >= b->y1 - abs(b->h) && (one || y < b->y1 - b->colours)) { *under = two; return 1; }
    return b ? 2 : 0;
}

void M3dBlockShade(M3dWorld *w, int x0, int x1, float z0, float z1, float top)
{
    for (int z = (int)floorf(z0 / kM3dNode); (float)(z * kM3dNode) < z1; z++)
        for (int x = x0 / kM3dNode; x < (x1 + kM3dNode - 1) / kM3dNode; x++) {
            const int i = z * w->nodes_w + x;
            if (z < 0 || z >= w->nodes_h || x < 0 || x >= w->nodes_w) continue;
            w->top[i] = fmaxf(w->top[i], top), w->top_down[i] = fmaxf(w->top_down[i], top);
        }
    w->tallest = fmaxf(w->tallest, top);
}

/* What light meets of a pipe: a rod along its middle, or a row of balls where it bends; of a globe, the globe. `z`: its back. */
static void Rods(const Rect *r, float base, float z)
{
    const int across = (r->x1 - r->x0) / kM3dNode + 1, down = (r->y1 - r->y0) / kM3dNode + 1, radius = Radius(r), wide = r->x1 - r->x0, tall = r->y1 - r->y0;
    const float *swell = s_swell[r->tube - 1];
    if (r->ball) { M3dRodAdd(r->mid, base + (float)tall / 2, z, r->mid, base + (float)tall / 2, z, (float)radius); return; }
    const int stands = wide <= 2 * radius && tall > wide, lies = tall <= 2 * radius && wide > tall;
    int first = -1, last = -1;
    float thick = 0;
    for (int i = 0; i < across * down; i++) {
        const int x = i % across, y = i / across;
        const float in = (float)radius - sqrtf(fmaxf(0, (float)(radius * radius) - swell[i] * swell[i]));       /* how far from its outline */
        if ((stands && x != across / 2) || (lies && y != down / 2) || in < 2) continue;
        if (stands || lies) { if (first < 0) first = stands ? y : x; last = stands ? y : x, thick = fmaxf(thick, in); }
        else if (!(x & 1) && !(y & 1) && in > 0.7f * (float)radius) M3dRodAdd((float)(r->x0 + x * kM3dNode), base + (float)(tall - y * kM3dNode), z, (float)(r->x0 + x * kM3dNode), base + (float)(tall - y * kM3dNode), z, in);
    }
    if (last <= first) return;
    const float a = (float)(first * kM3dNode) + (first ? thick : 0), b = (float)(last * kM3dNode) - (last + 1 < (stands ? down : across) ? thick : 0), mid = (float)(stands ? wide : tall) / 2;
    if (stands) M3dRodAdd((float)r->x0 + mid, base + (float)tall - a, z, (float)r->x0 + mid, base + (float)tall - b, z, thick);
    else M3dRodAdd((float)r->x0 + a, base + mid, z, (float)r->x0 + b, base + mid, z, thick);
}

void M3dBlocksStand(M3dWorld *w)
{
    M3dRodsForget();
    /* What is a shadow only: from one dot of the drawing to another, in the plane that stands on the ground row v, or level, v - kLevelRod high; as thick as its colours say. */
    enum { kLevelRod = 5000 };
    int next = 0;
    for (const M3dRough *l; !w->veil && (l = M3dRoughOf(w->room, &next));) {
        const float high = (float)(l->v - kLevelRod);
        if (l->kind != kRoughRod) continue;
        if (l->v < kLevelRod / 2) M3dRodAdd(l->x0, (float)(l->v - l->y0), l->v, l->x1, (float)(l->v - l->y1), l->v, l->colours);
        else M3dRodAdd(l->x0, high, (float)l->y0 + high, l->x1, high, (float)l->y1 + high, l->colours);
    }
    for (int n = 0; n < s_blocks; n++) {
        Rect *b = &s_block[n];
        const int high = abs(b->h);
        b->ground = M3dWorldLevel(w, b->x0 + 8, b->y1 + 4 < w->h ? b->y1 + 4 : w->h - 1);
        for (int y = b->y0; y < b->y1; y += kM3dNode)
            for (int x = b->x0; x < b->x1; x += kM3dNode) {
                const int i = y / kM3dNode * w->nodes_w + x / kM3dNode;
                w->low[i] = w->high[i] = b->ground, w->level[i] = b->ground + (b->h < 0 && y < b->y1 - high ? (float)high : 0);
            }
        /* A piece of a hall's wall reaches the ceiling as the rest of it does: window light lay on it as a grey plate. */
        b->wall = s_hall && !w->outdoors && high >= s_hall;
        const float tallest = fmaxf(w->tallest, b->ground + (float)high);
        if (!b->colours) M3dBlockShade(w, b->x0, b->x1, (float)(b->y0 + high) + b->ground, (float)b->y1 + b->ground, b->wall ? kM3dCeiling : b->ground + (float)high);
        w->tallest = tallest;
    }
    for (int n = 0; n < s_cards; n++) {
        Rect *c = &s_card[n];
        c->ground = 0;
        if (c->wall) {
            /* Its foot is as high as the wall is there, and three pixels before it. */
            float most = 0;
            for (int x = c->x0 / kM3dNode; x < c->x1 / kM3dNode; x++) {
                const int i = (c->y1 - 1) / kM3dNode * w->nodes_w + x;
                most = fmaxf(most, w->cover[i] ? w->high[i] : w->low[i]);
            }
            c->ground = most - (float)(kM3dNode - 3);
            /* A flame on BG2 that shines through a pillar on BG1: what moves was taken for a thing before the wall behind that pillar, and the pillar had a kink. */
            for (int y = c->y0; y < c->y1; y += kM3dNode)
                for (int x = c->x0; x < c->x1; x += kM3dNode) {
                    const int i = y / kM3dNode * w->nodes_w + x / kM3dNode, cell = (y >> 4) * w->cells_w + (x >> 4);
                    if (w->cover[i] && c->colours >> (w->bg2[cell] >> 10 & 7) & 1 && !(c->colours >> (w->bg1[cell] >> 10 & 7) & 1)) w->low[i] = w->high[i];
                }
            continue;
        }
        int on = 0;
        for (int k = 0; k < s_blocks && !on; k++) if (In(&s_block[k], c->x0, c->y1 - 1)) c->ground = s_block[k].ground, on = 1;
        if (!on) c->ground = M3dWorldLevel(w, (c->x0 + c->x1) / 2, c->y1 + 2 < w->h ? c->y1 + 2 : w->h - 1);
        for (int y = c->y0; y < c->y1 && !on && !c->tube; y += kM3dNode)
            for (int x = c->x0; x < c->x1; x += kM3dNode) {
                const int i = y / kM3dNode * w->nodes_w + x / kM3dNode;
                if (!CardAt(x, y) || M3dBlockNode(w, i) != 2) continue;
                if (M3dGutterNode(i)) { w->high[i] = w->low[i]; continue; }      /* a pipe goes on below it */
                w->low[i] = w->high[i] = c->ground, w->level[i] = c->ground;
            }
        const float foot = (float)(c->y1 + c->h) + c->ground;
        /* What a pipe hides stays behind it. */
        for (int y = c->y0; y < c->y1 && c->tube; y += kM3dNode)
            for (int x = c->x0; x < c->x1; x += kM3dNode) {
                const int i = y / kM3dNode * w->nodes_w + x / kM3dNode;
                const float most = foot - (float)(y + kM3dNode) - 4;
                if (!OnTube(c, x, y)) continue;
                w->low[i] = fminf(w->low[i], most), w->high[i] = fminf(w->high[i], most);
            }
        if (c->tube) Rods(c, c->ground + (float)c->h, foot);
        /* What hangs high and is wider than tall (a rope over a river) is no wall: it throws no shadow of one. */
        else if (!c->light && (c->h < 32 || c->y1 - c->y0 > c->x1 - c->x0))
            M3dBlockShade(w, c->x0 + 4, c->x1 - 4, foot - 4, foot, c->ground + (float)(c->h + c->y1 - c->y0) * 0.8f);
    }
}

/* How high a cutout or the front of a block is where this dot of it is painted; h stays where neither is. */
void M3dBlockFront(float x, float y, float *h)
{
    const Rect *c = CardAt((int)x, (int)y), *b = BlockAt((int)x, (int)y);
    if (c && !c->tube) *h = c->ground + (float)(c->h + c->y1) - y;
    else if (b) *h = b->ground + fminf((float)abs(b->h), (float)b->y1 - y);
}

/* The floor behind a cutout of light, painted in the same place, is no lamp itself. */
int M3dBlockBehindLight(float x, float row, float y)
{
    const Rect *c = CardAt((int)x, (int)row);
    return c && c->light && y < c->ground + (float)(c->h + c->y1) - row - 2;
}

static int Seen(const M3dWorld *w, const Rect *r) { return r->x0 < w->x + w->view_w && r->x1 > w->x && r->y0 < w->y + w->view_h && r->y1 > w->y; }

/* A face of the drawing, in pieces: x from .. to, rows from .. to; `flat` on top at height h, else upright on the row z. */
static void Face(M3dModel *m, const Rect *r, int y0, int y1, int level, float h, float z, float light)
{
    for (int y = y0; y < y1; y += kStep)
        for (int x = r->x0; x < r->x1; x += kStep) {
            const int xe = x + kStep < r->x1 ? x + kStep : r->x1, ye = y + kStep < y1 ? y + kStep : y1;
            const float a = level ? h : h + (float)(y1 - y), b = level ? h : h + (float)(y1 - ye), za = level ? (float)y + h : z, zb = level ? (float)ye + h : z;
            M3dQuad(m, (M3dVertex){ (float)x, a, za, (float)x, (float)y, light }, (M3dVertex){ (float)xe, a, za, (float)xe, (float)y, light },
                    (M3dVertex){ (float)xe, b, zb, (float)xe, (float)ye, light }, (M3dVertex){ (float)x, b, zb, (float)x, (float)ye, light });
        }
}

/* Its top begins as far south as it is high. What lies before it no picture shows: the floor goes on, mirrored, as it does before the rest of the wall
 * (M3dHallGaps). The black of the top lay there once more, grey in the light of a window. */
static void Before(const M3dWorld *w, M3dModel *m, const Rect *b, float g, float top)
{
    enum { kMost = 16 };         /* nodes of floor that are taken */
    for (int x = b->x0; x < b->x1; x += kM3dNode) {
        int run = 0;
        while (run < kMost && b->y0 / kM3dNode > run && fabsf(w->low[(b->y0 / kM3dNode - run - 1) * w->nodes_w + x / kM3dNode] - g) < 1) run++;
        const float leg = (float)(run * kM3dNode), end = (float)b->y0 + g, x0 = (float)x, x1 = x0 + kM3dNode, y = g + 0.5f;
        const float deep = b->colours ? (float)(b->y1 - b->colours - b->y0) : top - g;      /* the floor of a doorway is painted */
        for (float from = 0, to; run && from < deep; from = to) {
            const float turns = floorf(from / leg), in = from - turns * leg, back = (int)turns & 1 ? -1 : 1, va = (float)b->y0 - (back > 0 ? in : leg - in);
            to = fminf(fminf(from + kStep, deep), (turns + 1) * leg);
            const float vb = va - back * (to - from);
            M3dQuad(m, (M3dVertex){ x0, y, end + from, x0, va, 1 }, (M3dVertex){ x1, y, end + from, x1, va, 1 }, (M3dVertex){ x1, y, end + to, x1, vb, 1 }, (M3dVertex){ x0, y, end + to, x0, vb, 1 });
        }
    }
}

/* What comes towards us rises as much, so from straight above it is where it was painted. */
static void Tube(M3dModel *m, const Rect *r, float base, float z)
{
    const int across = (r->x1 - r->x0) / kM3dNode + 1, down = (r->y1 - r->y0) / kM3dNode + 1;
    const float *swell = s_swell[r->tube - 1];
    for (int y = 0; y + 1 < down; y++)
        for (int x = 0; x + 1 < across; x++) {
            M3dVertex v[4];
            for (int k = 0; k < 4; k++) {
                const int cx = x + (k == 1 || k == 2), cy = y + (k >= 2), row = r->y0 + cy * kM3dNode;
                const float out = swell[cy * across + cx], px = (float)(r->x0 + cx * kM3dNode);
                const float to = r->ball ? 0.72f * out : out;        /* half up, half forward: as far from its middle as it is wide */
                v[k] = (M3dVertex){ px, base + (float)(r->y1 - row) + to, z + to, px, (float)row, 0.72f + 0.35f * out / (float)Radius(r) };
            }
            M3dQuad(m, v[0], v[1], v[2], v[3]);
        }
}

void M3dBlocksModel(const M3dWorld *w, M3dModel *m)
{
    if (s_blocks) M3dBeginMesh(m, 0, 0);
    for (int n = 0; n < s_blocks; n++) {
        const Rect *b = &s_block[n];
        const int high = abs(b->h);
        const float g = b->ground, top = g + (float)high;
        if (!Seen(w, b)) continue;
        m->now = b->h < 0 || b->wall || b->colours ? kM3dBone : kM3dWidget;      /* a floor, a wall with a door in it; or a table */
        Face(m, b, b->y0, b->y1 - high, 1, top, 0, 1);
        if (!b->colours && w->slits && !w->flat) M3dSlitFace(w, m, b->x0, b->y1 - high, b->x1, b->y1, (float)b->y1 + g);
        else if (!b->colours) Face(m, b, b->y1 - high, b->y1, 0, g, (float)b->y1 + g, 1);
        if (b->wall && !w->flat) Before(w, m, b, g, top);
        for (int side = 0; side < 2 && !w->flat; side++)
            for (int y = b->y0; y < b->y1 - high; y += kStep) {
                const int ye = y + kStep < b->y1 - high ? y + kStep : b->y1 - high;
                const float x = (float)(side ? b->x1 : b->x0), u = side ? x - 1.5f : x + 1.5f, v = (float)b->y1;        /* the front's last dots */
                M3dQuad(m, (M3dVertex){ x, top, (float)y + top, u, v - (float)high + 1, 0.6f }, (M3dVertex){ x, top, (float)ye + top, u, v - (float)high + 1, 0.6f },
                        (M3dVertex){ x, g, (float)ye + top, u, v - 1, 0.5f }, (M3dVertex){ x, g, (float)y + top, u, v - 1, 0.5f });
            }
    }
    int doors = 0;
    for (int n = 0; n < s_blocks; n++) doors += s_block[n].colours != 0;
    if (s_cards || doors) M3dBeginMesh(m, 3, 0);
    m->now = kM3dBone;
    for (int n = 0; n < s_blocks && doors; n++) {
        const Rect *b = &s_block[n];
        const int high = abs(b->h);
        if (!b->colours || !Seen(w, b)) continue;
        for (int d = 0; d <= kDoorDeep && (!d || !w->flat); d += 2) Face(m, b, b->y1 - high + (d ? 2 : 0), b->y1, 0, b->ground, (float)(b->y1 - d) + b->ground, d ? d == kDoorDeep ? 0.7f : 0.45f : 1);
    }
    for (int n = 0; n < s_cards; n++) {
        const Rect *c = &s_card[n];
        if (!Seen(w, c)) continue;
        const float base = c->ground + (float)c->h, z = (float)c->y1 + base;
        m->now = c->wall ? kM3dBone : M3dLoose(w, c->x0, c->y0, c->x1, c->y1);
        if (c->tube) { Tube(m, c, base, z); continue; }
        Face(m, c, c->y0, c->y1, 0, base, z, 1);
        for (int d = 1; d <= kThick && c->h <= 8 && !c->wall && !c->light && !w->flat; d++) Face(m, c, c->y0, c->y1, 0, base, z - (float)d, d == kThick ? 0.7f : 0.45f);
    }
}
