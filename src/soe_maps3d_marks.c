/*
 * 3D maps, the flights: what stands on the land (docs/renderer/flight.md, *Landmarks*). Found by the tiles they are drawn with,
 * so every map that uses them has them. A mark is seen from above in the drawing: that picture stays its roof, and its walls take
 * one of its colours. Heights are ours; the camera flies at 30 to 48.
 */
#include "soe_maps3d_flight.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_model.h"

enum { kWallAcross = 0x02, kWallDown = 0x18, kSquareTower = 0x10, kRoundTower = 0x07, kArena = 0x80, kKeep = 0x28, kPyramid = 0x09, kBug = 0x7E, kFirePit = 0x47, kBridge = 0x23, kChess = 0x03, kPool = 0x20 };
enum { kGreys = 32, kBrowns = 40, kPurples = 64, kFlames = 72, kSands = 88, kBlacks = 96 };       /* rows of CGRAM, light to dark */
#define kAlways 1e9f
#define kNearOnly 170.0f                /* battlements and the like */

typedef struct Way { float x, z; } Way;

/* ---- making them ---- */

static int Grow(void **p, int *room, int need, size_t size)
{
    if (need <= *room) return 1;
    const int more = need * 2 > 4096 ? need * 2 : 4096;
    void *q = realloc(*p, (size_t)more * size);
    if (!q) return 0;
    *p = q, *room = more;
    return 1;
}

static M3dMark *Begin(M3dLand *l, float x, float z, float until)
{
    if (l->marks == kMaxMarks) return NULL;
    M3dMark *m = &l->mark[l->marks++];
    *m = (M3dMark){ .x = x, .z = z, .until = until, .first = l->mark_triangles, .dots = l->mark_dots };
    return m;
}

static int Dot(M3dLand *l, float x, float up, float z)
{
    M3dMark *m = &l->mark[l->marks - 1];
    if (!Grow((void **)&l->mark_dot, &l->mark_dot_room, l->mark_dots + 1, sizeof *l->mark_dot)) return 0;
    l->mark_dot[l->mark_dots++] = (M3dMarkDot){ x, up, z };
    m->reach = M3dMost(m->reach, sqrtf((x - m->x) * (x - m->x) + (z - m->z) * (z - m->z))), m->top = M3dMost(m->top, up);
    return m->dot_count++;
}

static int Face(M3dLand *l, float nx, float ny, float nz, int colour, M3dFaceLook look, int shade)
{
    if (l->faces >= 0xFFFE || !Grow((void **)&l->face, &l->face_room, l->faces + 1, sizeof *l->face)) return 0;
    const float n = 1 / sqrtf(nx * nx + ny * ny + nz * nz);
    l->face[l->faces] = (M3dFace){ { nx * n, ny * n, nz * n }, (uint8_t)colour, (uint8_t)look, (uint8_t)shade };
    return l->faces++;
}

static void Tri(M3dLand *l, int a, int b, int c, int face)
{
    if (!Grow((void **)&l->mark_triangle, &l->mark_triangle_room, l->mark_triangles + 1, sizeof *l->mark_triangle)) return;
    l->mark_triangle[l->mark_triangles++] = (M3dMarkTriangle){ { (uint16_t)a, (uint16_t)b, (uint16_t)c }, (uint16_t)face };
    l->mark[l->marks - 1].count++;
}

/* Four corners, clockwise as one looks at it; its direction from them. */
static void Quad(M3dLand *l, const float a[3], const float b[3], const float c[3], const float d[3], int colour, M3dFaceLook look, int shade)
{
    const float u[3] = { c[0] - a[0], c[1] - a[1], c[2] - a[2] }, v[3] = { d[0] - b[0], d[1] - b[1], d[2] - b[2] };
    const float n[3] = { v[1] * u[2] - v[2] * u[1], v[2] * u[0] - v[0] * u[2], v[0] * u[1] - v[1] * u[0] };
    if (n[0] * n[0] + n[1] * n[1] + n[2] * n[2] < 1e-9f) return;
    const int f = Face(l, n[0], n[1], n[2], colour, look, shade), i = Dot(l, a[0], a[1], a[2]), j = Dot(l, b[0], b[1], b[2]), k = Dot(l, c[0], c[1], c[2]), m = Dot(l, d[0], d[1], d[2]);
    Tri(l, i, j, k, f), Tri(l, i, k, m, f);
}

/* One storey between two outlines of n corners, the lower and the upper; clockwise seen from above. */
static void Ring(M3dLand *l, const Way *low, float low_up, const Way *high, float high_up, int n, int colour, M3dFaceLook look, int shade)
{
    for (int i = 0; i < n; i++) {
        const int j = (i + 1) % n;
        const float a[3] = { high[j].x, high_up, high[j].z }, b[3] = { high[i].x, high_up, high[i].z }, c[3] = { low[i].x, low_up, low[i].z }, d[3] = { low[j].x, low_up, low[j].z };
        Quad(l, a, b, c, d, colour, look, shade);
    }
}

static void Lid(M3dLand *l, const Way *w, float up, int n, int colour, M3dFaceLook look, int shade)
{
    const int f = Face(l, 0, 1, 0, colour, look, shade);
    int first = 0, before = 0;
    for (int i = 0; i < n; i++) {
        const int d = Dot(l, w[i].x, up, w[i].z);
        if (!i) first = d;
        if (i > 1) Tri(l, first, before, d, f);
        before = d;
    }
}

static void Box(M3dLand *l, float x0, float z0, float x1, float z1, float low, float top, int side, M3dFaceLook side_look, int roof, M3dFaceLook roof_look)
{
    const Way w[4] = { { x0, z0 }, { x1, z0 }, { x1, z1 }, { x0, z1 } };
    Ring(l, w, low, w, top, 4, side, side_look, 128);
    Lid(l, w, top, 4, roof, roof_look, 128);
}

static void Round(Way *w, int n, float x, float z, float rx, float rz)
{
    for (int i = 0; i < n; i++) { const float a = (float)i * 6.2831853f / (float)n; w[i] = (Way){ x + cosf(a) * rx, z + sinf(a) * rz }; }
}

/* The ground below, its lowest and highest. */
static void Ground(const M3dLand *l, float x0, float z0, float x1, float z1, float *low, float *high)
{
    *low = 1e9f, *high = -1e9f;
    for (float z = z0; z <= z1; z += 1) for (float x = x0; x <= x1; x += 1) { const float u = M3dLandUp(l->up, x, z); *low = M3dLeast(*low, u), *high = M3dMost(*high, u); }
}

/* For the shadows. */
static void Raise(M3dLand *l, float x0, float z0, float x1, float z1, float up, int round)
{
    const float cx = (x0 + x1) * 0.5f, cz = (z0 + z1) * 0.5f, rx = (x1 - x0) * 0.5f, rz = (z1 - z0) * 0.5f;
    for (int z = M3dFloor(z0); z < M3dCeil(z1); z++) for (int x = M3dFloor(x0); x < M3dCeil(x1); x++) {
        const float dx = ((float)x + 0.5f - cx) / rx, dz = ((float)z + 0.5f - cz) / rz;
        if (round && dx * dx + dz * dz > 1) continue;
        float *s = &l->solid[M3dLandAt(x, z)];
        *s = M3dMost(*s, up);
    }
}

/* ---- walls and towers ---- */

/* Teeth along two edges of a wall or round a square roof. */
static void Battlements(M3dLand *l, float x0, float z0, float x1, float z1, float up, int four)
{
    const float cx = (x0 + x1) * 0.5f, cz = (z0 + z1) * 0.5f;
    if (!Begin(l, cx, cz, kNearOnly)) return;
    const int across = x1 - x0 >= z1 - z0;
    for (int side = 0; side < (four ? 4 : 2); side++) {
        const int along_x = side < 2 ? across : !across;
        const float from = along_x ? x0 : z0, to = along_x ? x1 : z1, at = along_x ? (side & 1 ? z1 - 0.7f : z0) : (side & 1 ? x1 - 0.7f : x0);
        for (float t = from + 0.15f; t < to - 0.5f; t += 2) {
            if (along_x) Box(l, t, at, t + 1.05f, at + 0.7f, up, up + 1, kGreys + 2, kFacePaint, kGreys, kFacePaint);
            else Box(l, at, t, at + 0.7f, t + 1.05f, up, up + 1, kGreys + 2, kFacePaint, kGreys, kFacePaint);
        }
    }
}

static void Wall(M3dLand *l, float x0, float z0, float x1, float z1)
{
    float low, high;
    Ground(l, x0, z0, x1, z1, &low, &high);
    if (!Begin(l, (x0 + x1) * 0.5f, (z0 + z1) * 0.5f, kAlways)) return;
    Box(l, x0, z0, x1, z1, low - 1, high + 4.6f, kGreys + 3, kFaceBrick, 0, kFaceTop);
    Raise(l, x0, z0, x1, z1, high + 4.6f, 0);
    Battlements(l, x0, z0, x1, z1, high + 4.6f, 0);
}

/* A run of wall tiles is one wall. */
static void Walls(M3dLand *l)
{
    for (int pass = 0; pass < 2; pass++) for (int a = 0; a < kLandTiles; a++) for (int b = 0; b < kLandTiles; b++) {
        int run = 0;
        for (; b + run < kLandTiles && l->tile[pass ? (b + run) * kLandTiles + a : a * kLandTiles + b + run] == (pass ? kWallDown : kWallAcross); run++) {}
        if (!run) continue;
        const float from = (float)(b * 8), to = (float)((b + run) * 8), at = (float)(a * 8);
        if (pass) Wall(l, at + 2, from, at + 6, to); else Wall(l, from, at + 2, to, at + 6);
        b += run;
    }
}

static void SquareTower(M3dLand *l, float x, float z)
{
    float low, high;
    Ground(l, x + 1, z + 1, x + 7, z + 7, &low, &high);
    if (!Begin(l, x + 4, z + 4, kAlways)) return;
    const float top = high + 7.5f;
    Box(l, x + 0.8f, z + 0.8f, x + 7.2f, z + 7.2f, low - 1, top, kGreys + 3, kFaceBrick, 0, kFaceTop);
    /* The orange dots at its corners are lamps. */
    for (int k = 0; k < 4; k++) {
        const float lx = x + (k & 1 ? 6.4f : 0.6f), lz = z + (k & 2 ? 6.4f : 0.6f);
        Box(l, lx, lz, lx + 1, lz + 1, top - 2.6f, top - 1.2f, kFlames, kFaceGlow, kFlames, kFaceGlow);
    }
    Raise(l, x + 0.8f, z + 0.8f, x + 7.2f, z + 7.2f, top, 0);
    Battlements(l, x + 0.8f, z + 0.8f, x + 7.2f, z + 7.2f, top, 1);
}

static void RoundTower(M3dLand *l, float x, float z)
{
    enum { kSides = 10 };
    Way wall[kSides], eaves[kSides], tip[kSides];
    float low, high;
    Ground(l, x + 1, z + 1, x + 7, z + 7, &low, &high);
    if (!Begin(l, x + 4, z + 4, kAlways)) return;
    Round(wall, kSides, x + 4, z + 4, 3.3f, 3.3f), Round(eaves, kSides, x + 4, z + 4, 3.8f, 3.8f), Round(tip, kSides, x + 4, z + 4, 0.05f, 0.05f);
    Ring(l, wall, low - 1, wall, high + 9, kSides, kGreys + 3, kFaceBrick, 128);
    Ring(l, wall, high + 9, eaves, high + 9.8f, kSides, kPurples + 1, kFacePaint, 128);
    Ring(l, eaves, high + 9.8f, tip, high + 15, kSides, kBrowns + 1, kFacePaint, 128);
    Raise(l, x + 0.5f, z + 0.5f, x + 7.5f, z + 7.5f, high + 11, 1);
}

/* ---- the big ones ---- */

typedef struct Step { float in, up; int look, colour; } Step;       /* how far inside the outline, and how high */

/* A thing of storeys over a rectangle, from outside in. */
static void Storeys(M3dLand *l, float x0, float z0, float x1, float z1, const Step *s, int n, int roof)
{
    float low, high;
    Ground(l, x0, z0, x1, z1, &low, &high);
    if (!Begin(l, (x0 + x1) * 0.5f, (z0 + z1) * 0.5f, kAlways)) return;
    Way a[4], b[4];
    for (int i = 0; i < n; i++) {
        const float in = s[i].in;
        const Way w[4] = { { x0 + in, z0 + in }, { x1 - in, z0 + in }, { x1 - in, z1 - in }, { x0 + in, z1 - in } };
        memcpy(b, w, sizeof b);
        if (i) Ring(l, a, i == 1 ? low - 1 : high + s[i - 1].up, b, high + s[i].up, 4, s[i].colour, (M3dFaceLook)s[i].look, 128);
        Raise(l, x0 + in, z0 + in, x1 - in, z1 - in, high + s[i].up, 0);
        memcpy(a, b, sizeof a);
    }
    if (roof) Lid(l, a, high + s[n - 1].up, 4, 0, kFaceTop, 128);
}

/* Is a round tower within three tiles? Then the stepped roof is a castle's keep, else a temple. */
static int IsCastle(const M3dLand *l, int tx, int tz)
{
    for (int z = -3; z <= 5; z++) for (int x = -3; x <= 5; x++) if (l->tile[((tz + z) & (kLandTiles - 1)) * kLandTiles + ((tx + x) & (kLandTiles - 1))] == kRoundTower) return 1;
    return 0;
}

static void Keep(M3dLand *l, int tx, int tz)
{
    static const Step kTemple[] = { { 0.5f, 0, 0, 0 }, { 3, 4.5f, kFaceTop, 0 }, { 6, 4.5f, kFaceTop, 0 }, { 8, 9, kFaceTop, 0 } };
    static const Step kSmall[] = { { 0.5f, 0, 0, 0 }, { 3, 3.6f, kFaceTop, 0 }, { 5, 3.6f, kFaceTop, 0 }, { 6, 6, kFaceTop, 0 } };
    static const Step kCastle[] = { { 1.5f, 0, 0, 0 }, { 1.7f, 11, kFaceBrick, kGreys + 2 }, { 6, 11, kFaceTop, 0 }, { 6.2f, 17, kFaceBrick, kGreys + 1 } };
    int wide = 1, deep = 1;
    while (wide < 4 && l->tile[tz * kLandTiles + ((tx + wide) & (kLandTiles - 1))] != 0x2A) wide++;
    while (deep < 4 && l->tile[((tz + deep) & (kLandTiles - 1)) * kLandTiles + tx] != 0x38) deep++;
    const float x0 = (float)(tx * 8), z0 = (float)(tz * 8), x1 = x0 + (float)(wide + 1) * 8, z1 = z0 + (float)(deep + 1) * 8;
    if (!IsCastle(l, tx, tz)) { Storeys(l, x0, z0, x1, z1, wide > 1 ? kTemple : kSmall, 4, 1); return; }
    Storeys(l, x0, z0, x1, z1, kCastle, 4, 1);
    float low, high;
    Ground(l, x0, z0, x1, z1, &low, &high);
    Battlements(l, x0 + 1.7f, z0 + 1.7f, x1 - 1.7f, z1 - 1.7f, high + 11, 1);
    Battlements(l, x0 + 6.2f, z0 + 6.2f, x1 - 6.2f, z1 - 6.2f, high + 17, 1);
}

static void Pyramid(M3dLand *l, float x, float z)
{
    static const Step kSteps[] = { { 0, 0, 0, 0 }, { 2, 4, kFaceTop, 0 }, { 4, 4, kFaceTop, 0 }, { 7.6f, 11, kFaceTop, 0 } };
    Storeys(l, x, z, x + 16, z + 16, kSteps, 4, 1);
}

/* The arena, drawn over 4 x 3 tiles: a wall round it, rows of seats down to the sand. */
static void Arena(M3dLand *l, float x, float z)
{
    enum { kSides = 28 };
    const float cx = x + 16.2f, cz = z + 12, size[5] = { 1, 0.99f, 0.86f, 0.62f, 0.6f }, up[5] = { -1, 7, 7, 1.4f, 0 };
    float low, high;
    Way ring[5][kSides];
    Ground(l, x + 2, z + 2, x + 30, z + 22, &low, &high);
    if (!Begin(l, cx, cz, kAlways)) return;
    for (int i = 0; i < 5; i++) Round(ring[i], kSides, cx, cz, 13.6f * size[i], 9.6f * size[i]);
    Ring(l, ring[0], low - 1, ring[1], high + up[1], kSides, kGreys + 2, kFaceBrick, 128);
    for (int i = 1; i < 4; i++) Ring(l, ring[i], high + up[i], ring[i + 1], high + up[i + 1], kSides, 0, kFaceTop, 128);
    for (int i = 0; i < kLandDots; i++) if (abs(i % kLandSize - (int)cx) < 16 && abs(i / kLandSize - (int)cz) < 12) {
        const float dx = ((float)(i % kLandSize) + 0.5f - cx) / 13.6f, dz = ((float)(i / kLandSize) + 0.5f - cz) / 9.6f, r = sqrtf(dx * dx + dz * dz);
        if (r < 1) l->solid[i] = M3dMost(l->solid[i], high + (r > 0.86f ? 7 : r > 0.62f ? 1.4f + (r - 0.62f) / 0.24f * 5.6f : 0));
    }
}

/* A limb: a thin box from one point to another. */
static void Limb(M3dLand *l, const float from[3], const float to[3], float thick, int colour)
{
    const float dx = to[0] - from[0], dz = to[2] - from[2], flat = 1 / M3dMost(sqrtf(dx * dx + dz * dz), 0.01f), sx = -dz * flat * thick, sz = dx * flat * thick;
    const float a[3] = { from[0] + sx, from[1], from[2] + sz }, b[3] = { from[0], from[1] + thick * 1.4f, from[2] }, c[3] = { from[0] - sx, from[1], from[2] - sz };
    const float d[3] = { to[0] + sx * 0.5f, to[1], to[2] + sz * 0.5f }, e[3] = { to[0], to[1] + thick * 0.7f, to[2] }, f[3] = { to[0] - sx * 0.5f, to[1], to[2] - sz * 0.5f };
    Quad(l, b, e, d, a, colour, kFacePaint, 128);
    Quad(l, e, b, c, f, colour, kFacePaint, 128);
}

/* The great bug in its pool of tar, 2 x 2 tiles: four pairs of legs, a shell, a head to the north with its horns. */
static void Bug(M3dLand *l, float x, float z)
{
    enum { kSides = 10 };
    static const float kLeg[4][4] = { { -3.4f, -3.6f, -7.6f, -5 }, { -4.8f, -0.6f, -7.9f, 1.2f }, { -4.6f, 2.2f, -6.6f, 5 }, { -2.6f, 3.6f, -4.6f, 6.6f } };       /* knee and foot */
    const float cx = x + 8, cz = z + 8.4f, tar = M3dLandUp(l->up, cx - 6, cz);
    Way ring[4][kSides];
    if (!Begin(l, cx, cz, kAlways)) return;
    static const float kShell[4][2] = { { 1, 1.4f }, { 0.94f, 3.6f }, { 0.6f, 5.4f }, { 0.1f, 6.1f } };
    for (int i = 0; i < 4; i++) Round(ring[i], kSides, cx, cz + 0.6f, 2.9f * kShell[i][0], 4.4f * kShell[i][0]);
    for (int i = 0; i < 3; i++) Ring(l, ring[i], tar + kShell[i][1], ring[i + 1], tar + kShell[i + 1][1], kSides, kGreys + 3 - i, kFacePaint, 128);
    for (int i = 0; i < 4; i++) Round(ring[i], kSides, cx, cz - 5, 1.8f * kShell[i][0], 1.9f * kShell[i][0]);
    for (int i = 0; i < 3; i++) Ring(l, ring[i], tar + kShell[i][1] * 0.8f + 0.4f, ring[i + 1], tar + kShell[i + 1][1] * 0.8f + 0.4f, kSides, kGreys + 2 - (i > 0), kFacePaint, 128);
    for (int side = -1; side <= 1; side += 2) {
        for (int i = 0; i < 4; i++) {
            const float s = (float)side, hip[3] = { cx - s * 2, tar + 3, cz + kLeg[i][1] * 0.6f }, knee[3] = { cx + s * kLeg[i][0], tar + 7 - (float)i * 0.6f, cz + kLeg[i][1] }, foot[3] = { cx + s * kLeg[i][2], tar - 0.5f, cz + kLeg[i][3] };
            Limb(l, hip, knee, 0.6f, kGreys + 2), Limb(l, knee, foot, 0.8f, kGreys + 1);
        }
        const float root[3] = { cx + (float)side * 0.8f, tar + 4, cz - 6.4f }, tip[3] = { cx + (float)side * 1.5f, tar + 5.6f, cz - 9.4f };
        Limb(l, root, tip, 0.5f, kGreys);
    }
    Raise(l, cx - 3, cz - 4, cx + 3, cz + 5, tar + 5, 1);
}

/* The way over a river, as high as the banks beside it. */
static void Bridge(M3dLand *l, float x, float z)
{
    float low, high, other;
    Ground(l, x - 3, z + 2, x, z + 6, &low, &high), Ground(l, x + 8, z + 2, x + 11, z + 6, &low, &other);
    high = M3dMost(high, other) + 1;
    if (!Begin(l, x + 4, z + 4, kAlways)) return;
    Box(l, x - 1, z + 2, x + 9, z + 6, high - 1.4f, high, kGreys + 3, kFaceBrick, 0, kFaceTop);
    Battlements(l, x - 1, z + 2, x + 9, z + 6, high, 0);
    Raise(l, x - 1, z + 2, x + 9, z + 6, high, 0);
}

/* A board of 2 x 2 tiles on its rock. */
static void Chessboard(M3dLand *l, float x, float z)
{
    float low, high;
    Ground(l, x, z, x + 16, z + 16, &low, &high);
    if (!Begin(l, x + 8, z + 8, kAlways)) return;
    Box(l, x, z, x + 16, z + 16, low - 1, high + 0.8f, kGreys + 3, kFacePaint, 0, kFaceTop);
    Raise(l, x, z, x + 16, z + 16, high + 0.8f, 0);
}

/* A round basin: its rim, the water stays the land's. */
static void Pool(M3dLand *l, float x, float z)
{
    enum { kSides = 12 };
    Way out[kSides], in[kSides];
    float low, high;
    Ground(l, x, z, x + 8, z + 8, &low, &high);
    if (!Begin(l, x + 4, z + 4, kAlways)) return;
    Round(out, kSides, x + 4, z + 4, 3.9f, 3.9f), Round(in, kSides, x + 4, z + 4, 2.6f, 2.6f);
    Ring(l, out, low - 1, out, high + 1.8f, kSides, kBrowns + 2, kFacePaint, 128);
    Ring(l, out, high + 1.8f, in, high + 1.8f, kSides, 0, kFaceTop, 128);
    Ring(l, in, high + 1.8f, in, low, kSides, kBrowns + 4, kFacePaint, 128);
}

/* A place to land: stones round a fire. The flame itself is drawn anew every picture. */
static void FirePit(M3dLand *l, float x, float z)
{
    const float cx = x + 4, cz = z + 4, up = M3dLandUp(l->up, cx, cz);
    if (l->fires < kMaxFires) l->fire[l->fires++] = (M3dFire){ cx, up + 0.4f, cz, 2.6f, 0 };
    if (!Begin(l, cx, cz, kNearOnly)) return;
    for (int i = 0; i < 8; i++) {
        const float a = (float)i * 0.7854f, sx = cx + cosf(a) * 2.1f, sz = cz + sinf(a) * 2.1f;
        Box(l, sx - 0.5f, sz - 0.5f, sx + 0.5f, sz + 0.5f, up - 0.6f, up + 0.8f, kGreys + 2 + (i & 1), kFacePaint, kGreys + 1, kFacePaint);
    }
}

void M3dLandMarks(M3dLand *l)
{
    l->marks = l->faces = l->mark_dots = l->mark_triangles = 0;
    Walls(l);
    for (int i = 0; i < kLandTiles * kLandTiles; i++) {
        const int tx = i % kLandTiles, tz = i / kLandTiles, t = l->tile[i];
        const float x = (float)(tx * 8), z = (float)(tz * 8);
        if (t == kSquareTower) SquareTower(l, x, z);
        else if (t == kRoundTower) RoundTower(l, x, z);
        else if (t == kKeep) Keep(l, tx, tz);
        else if (t == kPyramid) Pyramid(l, x, z);
        else if (t == kArena) Arena(l, x, z);
        else if (t == kBug) Bug(l, x, z);
        else if (t == kBridge) Bridge(l, x, z);
        else if (t == kPool) Pool(l, x, z);
        else if (t == kFirePit) FirePit(l, x, z);
        else if (t == kChess && tx && tz && l->tile[i - 1] != kChess && l->tile[i - kLandTiles] != kChess) Chessboard(l, x, z);
    }
}
