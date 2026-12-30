/*
 * 3D maps, debugging: what each triangle of a room is part of (docs/renderer/bones.md).
 *
 *   bone      floors, walls, rock: the shape a room is judged by
 *   adorns    a flower, a hide on the floor, something that hangs on a wall: nobody walks into it
 *   widget    a gourd, a hut, a table, a torch, a painted animal: it stands in the room and is in the way
 *   roofs     leaves and cloth over our heads: the graphics docs/3d/tiles/ calls canopy (M3dHangs), whatever body they have become
 *
 * Bodies of their own say it while they are built (M3dModel.now). In the two sheets the graphic says it (docs/3d/tiles/, M3dSays): a wall's foot is a wall, however
 * it was built. Only what nobody described is told by its node's class. Between adorns and widget the game's own collision decides: a thing one walks into is a
 * widget. Where that is wrong a room's folder says better (docs/3d/rooms/, soe_maps3d_kinds.inc).
 */
#include "soe_maps3d_parts.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_props.h"

/* What a rectangle of the picture shows, room by room: written by tools/renderer/rooms/pages.mts from the rooms' folders. */
typedef struct Kind { uint8_t room, part; int16_t x0, y0, x1, y1; } Kind;
static const Kind kKinds[] = {
#include "soe_maps3d_kinds.inc"
    { 0xFF, 0, 0, 0, 0, 0 }
};

static struct {
    uint8_t *node[2];            /* per node of BG2 and of BG1: what the thing there is; 0: nothing of that sort */
    uint8_t *lies[2];            /* the same, 1: it is only paint there, on a floor or a wall that stays when it is hidden */
    int32_t *under[2];           /* per cell: the cell with plain floor, and with plain wall, that is shown for a hidden thing; -1 none, -2 nobody asked */
    int *todo, nodes;
    uint32_t *tone;
    int tones;
    uint64_t toned;
} s;

/* ---- how it lies ------------------------------------------------------------------------------ */

M3dSlant M3dSlantOf(float degrees) { return degrees < 6 ? kM3dLevel : degrees < 25 ? kM3dGentle : degrees < 65 ? kM3dSlope : degrees < 84 ? kM3dLeans : kM3dUpright; }

float M3dAngleOf(const M3dVertex *v, float normal[3])
{
    const float ax = v[1].x - v[0].x, ay = v[1].y - v[0].y, az = v[1].z - v[0].z, bx = v[2].x - v[0].x, by = v[2].y - v[0].y, bz = v[2].z - v[0].z;
    const float nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx, n = sqrtf(nx * nx + ny * ny + nz * nz);
    if (n < 1e-3f) return -1;
    /* Towards the viewer, who stands in the south and looks down. */
    const float to = ny + nz >= 0 ? 1 : -1;
    normal[0] = to * nx / n, normal[1] = to * ny / n, normal[2] = to * nz / n;
    return acosf(M3dClamp(fabsf(ny) / n, 0, 1)) * 57.29578f;
}

/* Level ground is dark, an upright wall is blue, and what is neither has the colours of a warning: in a room somebody built it is one. */
uint32_t M3dSlantColour(M3dSlant slant)
{
    static const uint32_t kColour[kM3dSlants] = { 0x30343F, 0x5E7A33, 0xC79A22, 0xD04A22, 0x2C86B4 };
    return kColour[slant];
}

/* ---- things that are bumps in the sheets ------------------------------------------------------- */

static int Solid(const M3dWorld *w, int cell) { return !(w->collision[cell] & 0x2000) && (w->collision[cell] & 15); }

int M3dLoose(const M3dWorld *w, int x0, int y0, int x1, int y1)
{
    for (int y = y0 < 0 ? 0 : y0; y < y1 && y < w->h; y += 8)
        for (int x = x0 < 0 ? 0 : x0; x < x1 && x < w->w; x += 8) if (Solid(w, (y >> 4) * w->cells_w + (x >> 4))) return kM3dWidget;
    return kM3dAdorns;
}

static int IsThing(int surface) { return surface == kM3dThing || surface == kM3dDecor || surface == kM3dCreature || surface == kM3dGlow || surface == kM3dFixture; }

static int CellOf(const M3dWorld *w, int node) { return (node / w->nodes_w >> 2) * w->cells_w + (node % w->nodes_w >> 2); }
/* Is what one sees at a node of this layer canopy? docs/3d/tiles/ says so of every graphic there is; w->over and w->ground only guess by what hangs in the air, and a house's roof does too. */
static int Hangs(const M3dWorld *w, int layer, int i)
{
    return !(layer && !w->cover[i]) && w->hung[CellOf(w, i)] >> !layer & 1;
}

/* Nodes of one layer that hang together and are things, as one body each: widget where it is in somebody's way, a floor being beside it; else it only adorns. What lies
 * flat is paint: a hide, a stain. Water, a pit, the stone a hall is stamped into and a plateau are the room's own shape, whatever tiles they are painted with. */
static void Bodies(const M3dWorld *w, int layer)
{
    enum { kNone, kFlat, kStands, kTold = 4, kWhole = 8 };
    enum { kRug = 96 * 96 / (kM3dNode * kM3dNode) };      /* a flat piece larger than this, or one nobody walks on, is the ground itself; one that stands and is twice as large is a wall or a cliff */
    const int gw = w->nodes_w, n = gw * w->nodes_h;
    const uint8_t *is = layer ? w->over : w->ground;
    const float *top = layer ? w->high : w->low;
    uint8_t *out = s.node[layer], *lies = s.lies[layer];
#define SAYS(i) (w->apart && layer ? kSaysNothing : w->says[layer][CellOf(w, i)])
#define GUESS(i) (!IsThing(is[i]) || (w->halls && w->marks[i] & (kM3dStone | kM3dNowhere)) || top[i] - w->level[i] < -3 ? kNone : top[i] - w->level[i] > 3 ? kStands : is[i] == kM3dFixture ? kNone : kFlat)
#define KIND(i) (layer && !w->cover[i] ? kNone : SAYS(i) == kSaysNothing ? GUESS(i) : SAYS(i) < kSaysAdorns ? kNone : (SAYS(i) == kSaysStands ? kWhole : kTold) | (top[i] - w->level[i] > 3 ? kStands : kFlat))
    memset(out, 0, (size_t)n), memset(lies, 0, (size_t)n);
    if (layer && w->apart) return;      /* a sheet that drifts over the room: Name says what it is */
    for (int i = 0; i < n; i++) if (Hangs(w, layer, i)) out[i] = kM3dRoofs;
    for (int first = 0; first < n; first++) {
        const int kind = KIND(first);
        if (out[first] || kind == kNone) continue;
        int end = 0, solid = 0, free = 0, wall = 0, level = 0, off = 0;
        s.todo[end++] = first, out[first] = kM3dPlug;
        for (int k = 0; k < end; k++) {
            const int i = s.todo[k], x = i % gw, beside[4] = { x ? i - 1 : -1, x + 1 < gw ? i + 1 : -1, i - gw, i + gw < n ? i + gw : -1 };
            solid += Solid(w, (i / gw >> 2) * w->cells_w + (x >> 2));
            for (int b = 0; b < 4; b++) {
                const int o = beside[b];
                if (o < 0) continue;
                /* It goes on in a wall of the hall at the wall's own height: a piece of it. */
                wall += w->halls && w->marks[o] & kM3dStone && top[i] - w->level[i] > 32 && fabsf(M3dHallTop(w, o) - top[i]) < 2;
                if (!out[o] && KIND(o) == kind) { out[o] = kM3dPlug, s.todo[end++] = o; continue; }
                if (KIND(o) == kind) continue;
                if (b != 2 && w->walk[o] && KIND(o) == kNone) free++;      /* a floor behind it says little: a wall's rim has one too */
                if (b < 2) { if (fabsf(top[o] - top[i]) < 4) level++; else off++; }      /* the wall goes on beside it as high as here: painted on it, or hung there */
            }
        }
        const int says = kind & (kTold | kWhole), stands = (kind & 3) == kStands;
        const uint8_t part = says == kWhole ? kM3dWidget : says ? free && solid * 4 > end ? kM3dWidget : kM3dAdorns
            : !stands ? end > kRug || solid * 2 > end ? kM3dBone : kM3dAdorns : end > 2 * kRug || wall > 3 ? kM3dBone : free && solid * 4 > end ? kM3dWidget : kM3dAdorns;
        for (int k = 0; k < end; k++) out[s.todo[k]] = part, lies[s.todo[k]] = !stands || level > off;
    }
#undef KIND
#undef GUESS
#undef SAYS
}

/* What a room's folder says of a place in the picture; 0: nothing. */
static int Said(int room, float x, float row)
{
    int part = 0;
    for (const Kind *k = kKinds; k->room != 0xFF; k++) if (k->room == room && x >= k->x0 && x < k->x1 && row >= k->y0 && row < k->y1) part = k->part;
    return part;
}
static int Speaks(int room) { for (const Kind *k = kKinds; k->room != 0xFF; k++) if (k->room == room) return 1; return 0; }

static int NodeAt(const M3dWorld *w, float x, float row)
{
    const int gx = (int)floorf(x / kM3dNode), gy = (int)floorf(row / kM3dNode);
    return gx < 0 || gy < 0 || gx >= w->nodes_w || gy >= w->nodes_h ? -1 : gy * w->nodes_w + gx;
}

/* The faces of a described room (soe_maps3d_faces.c) that touch, as one body each: small, and off the walls, it is a widget. */
enum { kMostFaces = 24576 };
typedef struct Body { float x0, y0, z0, x1, y1, z1; int parent; } Body;
static Body s_body[kMostFaces];
static int Root(int i) { while (s_body[i].parent != i) i = s_body[i].parent = s_body[s_body[i].parent].parent; return i; }

static void Faces(const M3dWorld *w, M3dModel *m, const M3dMesh *mesh)
{
    static const float kTouch = 1.5f, kWide = 96, kHigh = 112;
    static int of[kMostFaces];
    int bodies = 0;
    /* Pieces of one face follow each other: a run whose boxes touch is one to begin with. */
    for (int k = mesh->first; k < mesh->first + mesh->count; k += 3) {
        const M3dVertex *v = &m->vertex[k];
        Body b = { 1e9f, 1e9f, 1e9f, -1e9f, -1e9f, -1e9f, 0 };
        for (int c = 0; c < 3; c++) b.x0 = fminf(b.x0, v[c].x), b.x1 = fmaxf(b.x1, v[c].x), b.y0 = fminf(b.y0, v[c].y), b.y1 = fmaxf(b.y1, v[c].y), b.z0 = fminf(b.z0, v[c].z), b.z1 = fmaxf(b.z1, v[c].z);
        int hit = -1;
        for (int i = 0; i < bodies; i++) {
            Body *o = &s_body[i];
            if (o->parent != i || b.x0 > o->x1 + kTouch || b.x1 < o->x0 - kTouch || b.y0 > o->y1 + kTouch || b.y1 < o->y0 - kTouch || b.z0 > o->z1 + kTouch || b.z1 < o->z0 - kTouch) continue;
            Body *to = o;
            if (hit >= 0) to = &s_body[hit], o->parent = hit, b = (Body){ fminf(b.x0, o->x0), fminf(b.y0, o->y0), fminf(b.z0, o->z0), fmaxf(b.x1, o->x1), fmaxf(b.y1, o->y1), fmaxf(b.z1, o->z1), 0 };
            else hit = i;
            *to = (Body){ fminf(b.x0, to->x0), fminf(b.y0, to->y0), fminf(b.z0, to->z0), fmaxf(b.x1, to->x1), fmaxf(b.y1, to->y1), fmaxf(b.z1, to->z1), hit };
        }
        if (hit < 0 && bodies < kMostFaces) hit = bodies, b.parent = bodies, s_body[bodies++] = b;
        if ((k - mesh->first) / 3 < kMostFaces) of[(k - mesh->first) / 3] = hit < 0 ? 0 : hit;
    }
    /* What is painted where a face stands says more than its size: a gate between two posts is as wide as a house, and all three touch. A run of triangles is one face, seen from the south or from above. */
    static uint8_t told[kMostFaces];
    for (int first = 0, all = mesh->count / 3; first < all && first < kMostFaces;) {
        int end = first, stands = 0, room = 0;
        const M3dVertex *f = &m->vertex[mesh->first + first * 3];
        float n0[3];
        const float a0 = M3dAngleOf(f, n0);
        for (; end < all && end < kMostFaces; end++) {
            const M3dVertex *v = &m->vertex[mesh->first + end * 3];
            float n[3];
            if (end > first && (M3dAngleOf(v, n) < 0 || a0 < 0 || n[0] * n0[0] + n[1] * n0[1] + n[2] * n0[2] < 0.98f || fabsf((v[0].x - f[0].x) * n0[0] + (v[0].y - f[0].y) * n0[1] + (v[0].z - f[0].z) * n0[2]) > 1.5f)) break;
            const int at = NodeAt(w, (v[0].x + v[1].x + v[2].x) / 3, (v[0].z - v[0].y + v[1].z - v[1].y + v[2].z - v[2].y) / 3);
            if (at < 0) continue;
            const int cell = CellOf(w, at), says = w->says[1][cell] && w->bg1[cell] ? w->says[1][cell] : w->says[0][cell];
            if (says == kSaysStands) stands++; else if (says && says != kSaysAdorns) room++;
        }
        memset(told + first, a0 >= 0 && n0[2] + n0[1] > 0.5f && stands * 3 > (stands + room) * 2, (size_t)(end - first));
        first = end;
    }
    for (int k = mesh->first; k < mesh->first + mesh->count; k += 3) {
        const int i = (k - mesh->first) / 3;
        if (m->part[k / 3] != kM3dUnsaid) continue;        /* somebody said it of the face itself */
        if (i >= kMostFaces || !bodies) { m->part[k / 3] = kM3dBone; continue; }
        if (told[i]) { m->part[k / 3] = kM3dWidget; continue; }
        const Body *b = &s_body[Root(of[i])];
        const int small = b->x1 - b->x0 <= kWide && b->z1 - b->z0 <= kWide && b->y1 - b->y0 <= kHigh, flat = b->y1 - b->y0 < 3;
        m->part[k / 3] = (uint8_t)(!small || flat ? kM3dBone : M3dLoose(w, (int)b->x0, (int)(b->z0 - b->y0), (int)b->x1, (int)(b->z1 - b->y0)));
    }
}

/* ---- all of a model ---------------------------------------------------------------------------- */

static int Memory(const M3dWorld *w)
{
    const int n = w->nodes_w * w->nodes_h;
    if (n <= s.nodes) return 1;
    for (int k = 0; k < 2; k++) {
        free(s.node[k]), s.node[k] = malloc((size_t)n), free(s.lies[k]), s.lies[k] = malloc((size_t)n);
        free(s.under[k]), s.under[k] = malloc((size_t)n * sizeof **s.under);
    }
    free(s.todo), s.todo = malloc((size_t)n * sizeof *s.todo);
    s.nodes = s.node[0] && s.node[1] && s.lies[0] && s.lies[1] && s.under[0] && s.under[1] && s.todo ? n : 0;
    return s.nodes != 0;
}

/* Plain ground, or plain wall, of the same sheet to show where a thing was taken away: the nearest cell of it, for a wall one in the same row, as walls are painted in courses.
 * In a tuft's tile the sand round the blades goes with them, so it is the whole tile that is laid anew. -1: there is none near. */
static int Under(const M3dWorld *w, int layer, int cell, int wall)
{
    enum { kFar = 14 };
    int32_t *memo = &s.under[layer][wall ? cell + w->cells_w * w->cells_h : cell];
    if (*memo > -2) return *memo;
    const int cw = w->cells_w, cx = cell % cw, cy = cell / cw;
    int best = -1, far = kFar * kFar + 1;
    const float *top = layer ? w->high : w->low;
    const int at = (cy * 4 + 1) * w->nodes_w + cx * 4 + 1;
    for (int y = wall ? cy : cy - kFar; y <= (wall ? cy : cy + kFar); y++)
        for (int x = cx - kFar; x <= cx + kFar; x++) {
            /* A cell past the piece that is built now has no paint. */
            if (x < 0 || y < 0 || x >= cw || y >= w->cells_h || x * 16 < w->x || (x + 1) * 16 > w->x + w->view_w || y * 16 < w->y || (y + 1) * 16 > w->y + w->view_h) continue;
            const int c = y * cw + x, node = (y * 4 + 1) * w->nodes_w + x * 4 + 1, d = (x - cx) * (x - cx) + (y - cy) * (y - cy);
            if (d >= far || w->says[layer][c] != (wall ? kSaysWall : kSaysFloor) || (!layer && w->bg1[c] && w->cover[node]) || (layer && !w->cover[node])) continue;
            if (wall && fabsf(top[node] - top[at]) > 3) continue;
            far = d, best = c;
        }
    return *memo = best;
}

/* What is shown where a hidden thing was. Paint on a floor or a wall: the same surface with plain paint of its kind. A thing that stood: the floor below it, as high as one stands there; its front layer
 * needs none, the ground goes on beneath it. Without plain paint near, and in a room made by hand, a grey plug on the floor. */
static void Plug(const M3dWorld *w, M3dModel *m, int first, int texture)
{
    M3dVertex v[3];
    memcpy(v, &m->vertex[first], sizeof v);
    const float x = (v[0].x + v[1].x + v[2].x) / 3, row = (v[0].z - v[0].y + v[1].z - v[1].y + v[2].z - v[2].y) / 3;
    const int at = w ? NodeAt(w, x, row) : -1, stays = at >= 0 && s.lies[texture][at], cell = at >= 0 ? CellOf(w, at) : 0;
    const int wall = stays && fabsf((texture ? w->high : w->low)[at] - w->level[at]) > 6, from = at >= 0 ? Under(w, texture, cell, wall) : -1;
    if (texture && !(stays && from >= 0)) return;
    if (wall && from < 0) return;      /* the raster fills it in the colour of a plug, as it stands */
    if (!stays) {
        const float level = w ? M3dWorldLevel(w, (int)x, (int)row) : v[0].y;
        for (int c = 0; c < 3; c++) { const float to = v[c].z - v[c].y; v[c].y = level, v[c].z = to + level, v[c].light = 1; }
    }
    if (from >= 0) {      /* by where the dots lie in the picture: a side that was given paint of its own has other ones */
        const float dx = (float)((from % w->cells_w - cell % w->cells_w) * 16), dy = (float)((from / w->cells_w - cell / w->cells_w) * 16);
        const float x0 = (float)(from % w->cells_w * 16), y0 = (float)(from / w->cells_w * 16);
        for (int c = 0; c < 3; c++) v[c].u = M3dClamp(v[c].x + dx, x0, x0 + 16), v[c].v = M3dClamp(v[c].z - v[c].y + dy, y0, y0 + 16);
    }
    if (m->meshes == m->named_meshes || m->mesh[m->meshes - 1].texture != texture) M3dBeginMesh(m, texture, 0);
    m->now = from >= 0 ? kM3dLaid : kM3dPlug;
    M3dTriangle(m, v[0], v[1], v[2]);
}

static void Name(const M3dWorld *w, M3dModel *m)
{
    const int speaks = Speaks(w->room);
    for (int layer = 0; layer < 2; layer++) Bodies(w, layer);
    for (int i = 0; i < m->meshes; i++) {
        const M3dMesh *mesh = &m->mesh[i];
        if (mesh->texture == 7) Faces(w, m, mesh);
        for (int k = mesh->first; k < mesh->first + mesh->count; k += 3) {
            const M3dVertex *v = &m->vertex[k];
            const float x = (v[0].x + v[1].x + v[2].x) / 3, row = (v[0].z - v[0].y + v[1].z - v[1].y + v[2].z - v[2].y) / 3;
            uint8_t *part = &m->part[k / 3];
            if (*part == kM3dUnsaid) {
                const int sheet = mesh->texture == 1, at = NodeAt(w, x, row);
                *part = kM3dBone;
                if (sheet && w->apart) *part = kM3dRoofs;      /* leaves that scroll by themselves hang over all of it, whatever their graphics are elsewhere */
                else if (mesh->texture < 2 && at >= 0 && s.node[sheet][at]) *part = s.node[sheet][at];
                else if (mesh->texture < 2 && at >= 0 && w->outdoors && !w->described && w->says[sheet][CellOf(w, at)] == kSaysWall && (!sheet || w->cover[at])) ;      /* a cliff in the shade of something: the shade alone adorns */
                else {      /* the side of a thing, or where the sheet climbs up to it: the upper corners lie on that thing's border. A wall behind a crown is none of its sides */
                    const M3dVertex *top = v[0].y >= v[1].y && v[0].y >= v[2].y ? v : v[1].y >= v[2].y ? v + 1 : v + 2;
                    const float low = fminf(v[0].y, fminf(v[1].y, v[2].y));
                    for (int side = -1; side <= 1 && top->y - low > 2 && *part == kM3dBone; side += 2)
                        for (int k2 = 0; k2 < 4 && *part == kM3dBone; k2++) {
                            const int l = k2 & 1, on = NodeAt(w, top->x + (float)(2 * side), top->z - top->y + (k2 & 2 ? 1 : -1));
                            if (on >= 0 && s.node[l][on] && (s.node[l][on] != kM3dRoofs || l == sheet) && (!l || w->cover[on]) && fabsf((l ? w->high : w->low)[on] - top->y) < 6) *part = s.node[l][on];
                        }
                }
            }
            /* A crown that became a body of its own, or a face somebody made: what is painted on it says that it hangs. The front layer keeps its graphic where the body took the paint away (cover is 0). */
            if (mesh->texture == 3 || mesh->texture == 7) {
                const int at = NodeAt(w, x, row);
                if (at >= 0 && ((!w->apart && w->hung[CellOf(w, at)] & 1) || Hangs(w, w->cover[at] && !w->apart, at))) *part = kM3dRoofs;
            }
            const int said = speaks ? Said(w->room, x, row) : 0;
            if (!said) continue;
            /* The rectangle round a wall has the awning over it too, and the one round a widget has floor. */
            const int at = NodeAt(w, x, row);
            if (*part == kM3dRoofs && at >= 0 && w->hung[CellOf(w, at)]) continue;
            const float y = (v[0].y + v[1].y + v[2].y) / 3;
            if (said == kM3dWidget && mesh->texture < 2 && at >= 0 && w->walk[at] && fabsf(y - w->level[at]) < 2) continue;
            *part = (uint8_t)said;
        }
    }
}

void M3dPartsFind(const M3dWorld *w, M3dModel *m, M3dShow show)
{
    const unsigned was = m->hidden | m->glass;
    const int fresh = !m->named;
    m->hidden = (show.adorns == kM3dPartHidden ? 1u << kM3dAdorns : 0) | (show.widgets == kM3dPartHidden ? 1u << kM3dWidget : 0) | (show.roofs == kM3dPartHidden ? 1u << kM3dRoofs : 0);
    m->glass = show.roofs == kM3dPartMarked ? 1u << kM3dRoofs : 0;
    if (!m->vertices || (w && !Memory(w))) { m->hidden = m->glass = 0; return; }
    if (fresh) {
        if (w) Name(w, m);
        else for (int k = 0; k < m->vertices / 3; k++) if (m->part[k] == kM3dUnsaid) m->part[k] = kM3dBone;
        m->named = m->vertices, m->named_meshes = m->meshes;
    }
    const unsigned off = m->hidden | m->glass;       /* the floor goes on under both */
    if (!fresh && was == off) return;
    m->vertices = m->named, m->meshes = m->named_meshes;
    if (w && off) for (int k = 0; k < 2; k++) for (int c = 0; c < 2 * w->cells_w * w->cells_h; c++) s.under[k][c] = -2;
    for (int sheet = 0; sheet < (w ? 2 : 1); sheet++) for (int i = 0; !(w && w->flat) && off && i < m->named_meshes; i++) {
        if (w ? m->mesh[i].texture != sheet : sheet) continue;
        for (int k = m->mesh[i].first; k < m->mesh[i].first + m->mesh[i].count; k += 3) if (off >> m->part[k / 3] & 1 && (w || m->part[k / 3] == kM3dAdorns)) Plug(w, m, k, m->mesh[i].texture);
    }
}

static uint32_t Shaded(uint32_t c, float k)
{
    uint32_t out = 0;
    for (int b = 0; b < 24; b += 8) out |= (uint32_t)fminf(255, (float)(c >> b & 255) * k) << b;
    return out;
}

void M3dPartsTone(const M3dWorld *w, M3dModel *m, int bones, M3dShow show, uint64_t stamp)
{
    const uint64_t now = ((stamp * 64 + (uint64_t)(((show.adorns * kM3dPartShows + show.widgets) * kM3dPartShows + show.roofs) * 2 + (bones != 0))) << 1 | 1) + (uint64_t)m->vertices * 0x9E3779B97F4A7C15u;
    m->tone = NULL;
    if (!bones && show.adorns == kM3dPartNormal && show.widgets == kM3dPartNormal && show.roofs == kM3dPartNormal) return;
    if (m->vertices / 3 > s.tones) {
        free(s.tone), s.tone = malloc((size_t)m->vertices / 3 * sizeof *s.tone), s.tones = s.tone ? m->vertices / 3 : 0, s.toned = 0;
        if (!s.tones) return;
    }
    m->tone = s.tone;
    if (s.toned == now) return;
    s.toned = now;
    for (int i = 0; i < m->vertices / 3; i++) {
        float n[3] = { 0, 1, 0 };
        const M3dVertex *v = &m->vertex[3 * i];
        const int part = m->part[i], mark = (part == kM3dAdorns ? show.adorns : part == kM3dRoofs ? show.roofs : part == kM3dWidget ? show.widgets : kM3dPartNormal) == kM3dPartMarked;
        const float angle = M3dAngleOf(v, n);
        /* A light from the south-west, so that the two sides of a corner differ. */
        const float light = 0.62f + 0.16f * n[1] + 0.32f * fmaxf(0, n[2]) - 0.14f * n[0];
        uint32_t c = mark ? part == kM3dWidget ? kM3dWidgetColour : part == kM3dRoofs ? kM3dRoofsColour : kM3dAdornsColour : 0;
        if (part == kM3dPlug) c = kM3dPlugColour;
        if (!bones) { s.tone[i] = c ? Shaded(c, part == kM3dPlug ? 1 : 0.4f + 0.7f * light) | (part == kM3dPlug ? 0xD0000000u : 0xA0000000u) : 0; continue; }
        if (mark) { s.tone[i] = Shaded(c, light * 0.75f) | 0xFF000000u; continue; }
        const M3dSlant slant = M3dSlantOf(angle);
        float k = slant == kM3dLevel ? 1 : light;
        if (slant == kM3dLevel && w && part != kM3dPlug && part != kM3dLaid) {      /* ground nobody walks on is darker than a floor, the top of a wall black */
            const int at = NodeAt(w, (v[0].x + v[1].x + v[2].x) / 3, (v[0].z - v[0].y + v[1].z - v[1].y + v[2].z - v[2].y) / 3);
            if (at < 0 || !w->walk[at]) k = at >= 0 && (v[0].y + v[1].y + v[2].y) / 3 > w->level[at] + 8 ? 0.28f : 0.68f;
        }
        s.tone[i] = Shaded(part == kM3dPlug ? M3dSlantColour(kM3dLevel) : M3dSlantColour(slant), k) | 0xFF000000u;
    }
}
