/*
 * 3D maps, debugging: the game's collision where it lies in the room (docs/renderer/bones.md, "Collision"). It is what the room's shape has to
 * agree with: a wall's foot runs along its border, a widget stands on red cells, a floor is green.
 *
 *   surface    on every dot where one sees a floor itself: green where the Boy can walk, red where he cannot, down to half and slanting cells
 *   cells      each cell's square a dot inside its border, in the same two colours; faint in the rock, far from any floor
 *   border     between the two, one line per plane, in the colours of the map editor: 0 blue, 1 red, 2 green, 3 purple
 *   specials   drift (cyan, an arrow the way it carries), what another plane sees through (purple), a gate for some (white, dashed)
 *
 * All of it lies on the floor at its own height, and what stands before it leaves dashes.
 */
#include "soe_maps3d_bones.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_debug_overlay.h"
#include "soe_maps3d_light.h"

enum { kCell = 16, kOwn = -1 };
static const uint32_t kWalks = 0x3BE06A, kBlocks = 0xFF4A3D, kDrift = 0x00BCD4, kThrough = 0x9C27B0, kGate = 0xEBEBEB;
static const uint32_t kPlane[4] = { 0x00AAFF, 0xEB1919, 0x00FFAA, 0xBE5AFF };      /* the map editor's */

static int WordAt(const M3dWorld *w, int cx, int cy) { return cx < 0 || cy < 0 || cx >= w->cells_w || cy >= w->cells_h ? -1 : w->collision[cy * w->cells_w + cx]; }
static int PlaneOf(int word) { return word >> 4 & 3; }

/* Is this dot of the map in the way for someone on `plane`; kOwn: on the cell's own. Outside the room everything is. */
static int Solid(const M3dWorld *w, int x, int row, int plane)
{
    const int word = WordAt(w, x >> 4, row >> 4);
    return word < 0 || x < 0 || row < 0 || SoeCollisionSolid(SoeCollisionFrom(word, plane == kOwn ? PlaneOf(word) : plane), x & 15, row & 15);
}

/* What does not change from frame to frame, found once per measuring of the room. */
static struct {
    int room, cells, nodes, planes;      /* planes: those one can walk on somewhere, as bits */
    unsigned measured;
    float *level[4];             /* per node and plane: the floor's height */
    uint8_t *far;                /* per cell: how far from anything one can walk on, in cells, 3 for more: rock nobody comes near is no news */
} s = { .room = -1 };

static int Far(const M3dWorld *w, int cx, int cy)
{
    for (int d = 0; d < 3; d++)
        for (int y = cy - d; y <= cy + d; y++)
            for (int x = cx - d; x <= cx + d; x++) {
                const int word = WordAt(w, x, y);
                if (word >= 0 && SoeCollisionFrom(word, PlaneOf(word)) != 15) return d;
            }
    return 3;
}

static int Remember(const M3dWorld *w)
{
    const int cells = w->cells_w * w->cells_h, nodes = w->nodes_w * w->nodes_h;
    if (s.room == w->room && s.measured == w->measured && s.nodes >= nodes) return 1;
    if (nodes > s.nodes || cells > s.cells) {
        int ok = 1;
        for (int p = 0; p < 4; p++) free(s.level[p]), s.level[p] = malloc((size_t)nodes * sizeof(float)), ok &= s.level[p] != NULL;
        free(s.far), s.far = malloc((size_t)cells), ok &= s.far != NULL;
        s.nodes = ok ? nodes : 0, s.cells = ok ? cells : 0;
        if (!ok) { s.room = -1; return 0; }
    }
    s.room = w->room, s.measured = w->measured, s.planes = 0;
    for (int i = 0; i < cells; i++) {
        const int plane = PlaneOf(w->collision[i]);
        if (SoeCollisionFrom(w->collision[i], plane) != 15) s.planes |= 1 << plane;
        s.far[i] = (uint8_t)Far(w, i % w->cells_w, i / w->cells_w);
    }
    for (int p = 0; p < 4; p++) for (int i = 0; i < nodes; i++) s.level[p][i] = M3dWorldLevelOn(w, i % w->nodes_w * kM3dNode + 2, i / w->nodes_w * kM3dNode + 2, p);
    return 1;
}

static float LevelAt(const M3dWorld *w, int x, int row, int plane)
{
    const int gx = x / kM3dNode, gy = row / kM3dNode;
    return x < 0 || row < 0 || gx >= w->nodes_w || gy >= w->nodes_h ? 0 : s.level[plane][gy * w->nodes_w + gx];
}

static M3dPoint On(float x, float row, float level) { return (M3dPoint){ x, level + 0.4f, row + level }; }

static uint32_t Dimmed(uint32_t c, float k)
{
    return (uint32_t)((float)(c >> 16 & 255) * k) << 16 | (uint32_t)((float)(c >> 8 & 255) * k) << 8 | (uint32_t)((float)(c & 255) * k);
}

/* Every dot of the floor one sees, by the cell it lies on. A dot's depth says where in the world it is (M3dProject, the other way round). */
typedef struct Sheet { const M3dWorld *w; const M3dSlate *c; uint32_t walks, blocks, drift; } Sheet;
static void Surface(int band, int bands, void *data)
{
    static const float kNear = 2.5f, kStrength = 0.34f;
    const Sheet *t = data;
    const M3dWorld *w = t->w;
    const M3dSlate *c = t->c;
    const M3dCamera *k = c->camera;
    for (int y = c->h * band / bands; y < c->h * (band + 1) / bands; y++)
        for (int x = 0; x < c->w; x++) {
            const size_t o = (size_t)y * (size_t)c->w + (size_t)x;
            if (c->id[o] != kM3dRoom || c->depth[o] >= 1e8f || c->depth[o] < 1) continue;
            const float deep = c->depth[o], toward = (k->distance > 0 ? k->distance : 4096.0f) - deep, s = k->distance > 0 ? k->scale * k->distance / deep : k->scale;
            const float wx = k->x + ((float)x + 0.5f - k->half_w) / s, row = k->z + ((float)y + 0.5f - k->half_h) / s, sum = toward + 2 * k->level + k->z, up = (sum - row) / 2;
            const int ix = (int)floorf(wx), iy = (int)floorf(row), word = WordAt(w, ix >> 4, iy >> 4);
            if (word < 0 || ix < 0 || iy < 0) continue;
            const float level = LevelAt(w, ix, iy, PlaneOf(word));
            if (k->distance > 0 && fabsf(up - level) > kNear) continue;
            const int solid = Solid(w, ix, iy, kOwn);
            M3dBlend(&c->out[o], word & 0x2000 && !solid ? t->drift : solid ? t->blocks : t->walks, kStrength);
        }
}

/* A level each for the corners of a cell: a stair climbs within one. */
static void Levels(const M3dWorld *w, int cx, int cy, int plane, float out[4])
{
    for (int k = 0; k < 4; k++) out[k] = LevelAt(w, cx * kCell + (k == 1 || k == 2 ? kCell - 1 : 0), cy * kCell + (k > 1 ? kCell - 1 : 0), plane);
    float low = 1e9f, high = -1e9f;
    for (int k = 0; k < 4; k++) low = fminf(low, out[k]), high = fmaxf(high, out[k]);
    if (high - low > kCell * 1.5f) for (int k = 0; k < 4; k++) out[k] = LevelAt(w, cx * kCell + 8, cy * kCell + 8, plane);      /* on two floors: it lies on one */
}

static void Square(const M3dSlate *c, int cx, int cy, const float level[4], float in, uint32_t colour, float strength, float hidden, float width)
{
    const float x0 = (float)(cx * kCell) + in, x1 = (float)((cx + 1) * kCell) - in, y0 = (float)(cy * kCell) + in, y1 = (float)((cy + 1) * kCell) - in;
    const M3dPoint p[4] = { On(x0, y0, level[0]), On(x1, y0, level[1]), On(x1, y1, level[2]), On(x0, y1, level[3]) };
    for (int k = 0; k < 4; k++) M3dStroke(c, p[k], p[(k + 1) & 3], colour, strength, hidden, width, 3);
}

/* Where solid and open meet, in halves of a cell's side and across cells that are solid in part. Drawn at the height of the open side. */
static void Border(const M3dWorld *w, const M3dSlate *c, int plane, int cx, int cy, float fade)
{
    const int x = cx * kCell, y = cy * kCell, word = WordAt(w, cx, cy);
    const uint32_t colour = Dimmed(kPlane[plane], fade);
    const float width = 0.8f * (float)c->scale;
    float own[4];
    Levels(w, cx, cy, plane, own);
    for (int way = 0; way < 2; way++) {         /* its eastern side, its southern side */
        const int nx = cx + !way, ny = cy + way;
        float next[4];
        Levels(w, nx, ny, plane, next);
        for (int half = 0; half < 2; half++) {
            const int at = half * 8 + 4;
            const int mine = way ? Solid(w, x + at, y + 15, plane) : Solid(w, x + 15, y + at, plane), its = way ? Solid(w, x + at, y + 16, plane) : Solid(w, x + 16, y + at, plane);
            if (mine == its) continue;
            const float *l = mine ? next : own, a = way ? l[mine ? 0 : 3] : l[mine ? 0 : 1], b = way ? l[mine ? 1 : 2] : l[mine ? 3 : 2];
            const float from = a + (b - a) * (float)half / 2, to = a + (b - a) * (float)(half + 1) / 2;
            if (way) M3dStroke(c, On((float)(x + half * 8), (float)(y + 16), from), On((float)(x + half * 8 + 8), (float)(y + 16), to), colour, 1, 0.6f, width, 3);
            else M3dStroke(c, On((float)(x + 16), (float)(y + half * 8), from), On((float)(x + 16), (float)(y + half * 8 + 8), to), colour, 1, 0.6f, width, 3);
        }
    }
    if (word < 0) return;
    /* Within the cell: along the diagonal, or half way. */
    static const int8_t kAcross[16][4] = {
        [1] = { 16, 0, 0, 16 }, [5] = { 16, 0, 0, 16 }, [10] = { 16, 0, 0, 16 }, [14] = { 16, 0, 0, 16 }, [2] = { 0, 0, 16, 16 }, [6] = { 0, 0, 16, 16 }, [9] = { 0, 0, 16, 16 }, [13] = { 0, 0, 16, 16 },
        [3] = { 0, 8, 16, 8 }, [4] = { 0, 8, 16, 8 }, [11] = { 0, 8, 16, 8 }, [12] = { 0, 8, 16, 8 }, [7] = { 8, 0, 8, 16 }, [8] = { 8, 0, 8, 16 },
    };
    const int8_t *l = kAcross[SoeCollisionFrom(word, plane) & 15];
    if (!l[0] && !l[1] && !l[2] && !l[3]) return;
    const float mid = (own[0] + own[1] + own[2] + own[3]) / 4;
    M3dStroke(c, On((float)(x + l[0]), (float)(y + l[1]), mid), On((float)(x + l[2]), (float)(y + l[3]), mid), colour, 1, 0.6f, width, 3);
}

/* Which way a cell with bit 13 carries whoever stands on it ($8FAD9F); 2: up or down along this slant, as one walks. 0: it is only always free. */
static int Carries(int word, float *dx, float *dy)
{
    static const int8_t kWay[16][2] = { [1] = { 1, -1 }, [2] = { 1, 1 }, [8] = { 0, -1 }, [9] = { 1, -1 }, [10] = { 1, 0 }, [11] = { 1, 1 }, [12] = { -1, -1 }, [13] = { -1, 0 }, [14] = { -1, 1 }, [15] = { 0, 1 } };
    *dx = kWay[word & 15][0], *dy = kWay[word & 15][1];
    return !(word & 0x2000) || (*dx == 0 && *dy == 0) ? 0 : (word & 15) < 3 ? 2 : 1;
}

static void Specials(const M3dSlate *c, int cx, int cy, int word, const float level[4], float fade)
{
    const float mx = (float)(cx * kCell + 8), my = (float)(cy * kCell + 8), at = (level[0] + level[2]) / 2, thin = 0.5f * (float)c->scale;
    float dx, dy;
    if (word & 0x2000) Square(c, cx, cy, level, 2.5f, Dimmed(kDrift, fade), 0.8f, 0.3f, thin);
    for (int ends = Carries(word, &dx, &dy); ends > 0; ends--, dx = -dx, dy = -dy) {
        const float n = 5 / hypotf(dx, dy), ex = mx + dx * n, ey = my + dy * n;
        M3dStroke(c, On(mx - dx * n, my - dy * n, at), On(ex, ey, at), Dimmed(0xFFFFFF, fade), 0.9f, 0.3f, thin, 3);
        for (int s = -1; s <= 1; s += 2) M3dStroke(c, On(ex, ey, at), On(ex - (dx * n + (float)s * dy * n) * 0.5f, ey - (dy * n - (float)s * dx * n) * 0.5f, at), Dimmed(0xFFFFFF, fade), 0.9f, 0.3f, thin, 3);
    }
    if (word & 0x0040) Square(c, cx, cy, level, 3.5f, Dimmed(kThrough, fade), 0.9f, 0.4f, thin);
    const int gate = word & 0x0100 ? word >> 8 & 15 : 0;
    if (gate != 3 && gate != 5 && gate != 7) return;
    const float in = 1.5f, side = kCell - 2 * in, x0 = (float)(cx * kCell) + in, y0 = (float)(cy * kCell) + in;
    for (float t = 0; t < side; t += 4) {
        const float e = fminf(t + 2, side);
        M3dStroke(c, On(x0 + t, y0, level[0]), On(x0 + e, y0, level[0]), Dimmed(kGate, fade), 1, 0.4f, thin, 3), M3dStroke(c, On(x0 + t, y0 + side, level[3]), On(x0 + e, y0 + side, level[3]), Dimmed(kGate, fade), 1, 0.4f, thin, 3);
        M3dStroke(c, On(x0, y0 + t, level[0]), On(x0, y0 + e, level[0]), Dimmed(kGate, fade), 1, 0.4f, thin, 3), M3dStroke(c, On(x0 + side, y0 + t, level[1]), On(x0 + side, y0 + e, level[1]), Dimmed(kGate, fade), 1, 0.4f, thin, 3);
    }
}

void M3dCollisionDraw(const M3dWorld *w, const M3dSlate *c, float fade)
{
    enum { kPast = 6 };          /* cells: what stands high is drawn far up, and its foot is below the picture */
    const M3dCamera *k = c->camera;
    const float half_x = k->half_w / k->scale, half_y = k->half_h / k->scale;
    int x0 = (int)(k->x - half_x) / kCell - kPast, x1 = (int)(k->x + half_x) / kCell + kPast, y0 = (int)(k->z - half_y) / kCell - kPast, y1 = (int)(k->z + half_y) / kCell + kPast;
    x0 = x0 < 0 ? 0 : x0, y0 = y0 < 0 ? 0 : y0, x1 = x1 >= w->cells_w ? w->cells_w - 1 : x1, y1 = y1 >= w->cells_h ? w->cells_h - 1 : y1;
    if (!Remember(w)) return;
    Sheet sheet = { w, c, Dimmed(kWalks, fade), Dimmed(kBlocks, fade), Dimmed(kDrift, fade) };
    M3dParallel(Surface, &sheet);
    for (int pass = 0; pass < 2; pass++)        /* red below green: beside each other the walkable one counts */
        for (int cy = y0; cy <= y1; cy++)
            for (int cx = x0; cx <= x1; cx++) {
                const int word = WordAt(w, cx, cy), solid = SoeCollisionFrom(word, PlaneOf(word)) == 15;
                if (solid == pass) continue;
                const int far = solid ? s.far[cy * w->cells_w + cx] : 0;
                const float strength = far >= 3 ? 0.12f : far == 2 ? 0.3f : 0.62f;
                float level[4];
                Levels(w, cx, cy, PlaneOf(word), level);
                Square(c, cx, cy, level, 0.9f, Dimmed(solid ? kBlocks : kWalks, fade), strength, strength * 0.7f, 0.36f * (float)c->scale);
            }
    for (int plane = 0; plane < 4; plane++)
        for (int cy = y0; s.planes >> plane & 1 && cy <= y1; cy++) for (int cx = x0; cx <= x1; cx++) Border(w, c, plane, cx, cy, fade);
    for (int cy = y0; cy <= y1; cy++)
        for (int cx = x0; cx <= x1; cx++) {
            const int word = WordAt(w, cx, cy);
            float level[4];
            if (!(word & 0x2140)) continue;
            Levels(w, cx, cy, PlaneOf(word), level);
            Specials(c, cx, cy, word, level, fade);
        }
}
