/*
 * 3D maps, the flights: the shapes everything on the land is built of (soe_maps3d_mason.h).
 */
#include "soe_maps3d_mason.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_model.h"

static int Grow(void **p, int *room, int need, size_t size)
{
    if (need <= *room) return 1;
    const int more = need * 2 > 4096 ? need * 2 : 4096;
    void *q = realloc(*p, (size_t)more * size);
    if (!q) return 0;
    *p = q, *room = more;
    return 1;
}

int M3dMasonBegin(M3dMason *m, M3dLand *l, float x, float z, float turn, float until)
{
    if (l->marks == kMaxMarks) return 0;
    M3dMark *k = &l->mark[l->marks++];
    *k = (M3dMark){ .x = x, .z = z, .until = until, .first = l->mark_triangles, .dots = l->mark_dots };
    *m = (M3dMason){ .l = l, .mark = k, .x = x, .z = z, .c = cosf(turn), .s = sinf(turn), .up = M3dLandUp(l->up, x, z), .first = l->faces };
    return 1;
}

static M3dMarkDot Placed(const M3dMason *m, const float p[3])
{
    return (M3dMarkDot){ m->x + p[0] * m->c - p[2] * m->s, m->up + p[1], m->z + p[0] * m->s + p[2] * m->c };
}

static int Dot(M3dMason *m, M3dMarkDot d)
{
    M3dLand *l = m->l;
    if (!Grow((void **)&l->mark_dot, &l->mark_dot_room, l->mark_dots + 1, sizeof *l->mark_dot)) return 0;
    l->mark_dot[l->mark_dots++] = d;
    m->mark->reach = M3dMost(m->mark->reach, sqrtf((d.x - m->x) * (d.x - m->x) + (d.z - m->z) * (d.z - m->z))), m->mark->top = M3dMost(m->mark->top, d.up);
    return m->mark->dot_count++;
}

/* The same face as one just made is that one: a wall has hundreds of teeth. */
static int Face(M3dMason *m, M3dFace f)
{
    M3dLand *l = m->l;
    for (int i = l->faces - 1; i >= m->first && i >= l->faces - 8; i--) if (!memcmp(&l->face[i], &f, sizeof f)) return i;
    if (l->faces >= 0xFFFE || !Grow((void **)&l->face, &l->face_room, l->faces + 1, sizeof *l->face)) return 0;
    l->face[l->faces] = f;
    return l->faces++;
}

static void Tri(M3dMason *m, int a, int b, int c, int face)
{
    M3dLand *l = m->l;
    if (!Grow((void **)&l->mark_triangle, &l->mark_triangle_room, l->mark_triangles + 1, sizeof *l->mark_triangle)) return;
    l->mark_triangle[l->mark_triangles++] = (M3dMarkTriangle){ { (uint16_t)a, (uint16_t)b, (uint16_t)c }, (uint16_t)face };
    m->mark->count++;
}

static M3dFace FaceOf(const M3dMason *m, const float n[3], const M3dStuff *of, float cx, float cz, float round)
{
    const float one = 1 / sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    M3dFace f;
    memset(&f, 0, sizeof f);
    for (int i = 0; i < 3; i++) f.n[i] = n[i] * one;
    f.colour = of->colour, f.other = of->other, f.look = of->look, f.cut = of->cut, f.shade = of->shade, f.dense = of->dense > 0 ? of->dense : 8, f.hang = of->hang, f.low = m->up;
    if (of->look == kFaceShow) f.cx = m->x, f.cz = m->z;
    else if (round > 0) f.round = (uint8_t)M3dClamp(round * 2 + 0.5f, 1, 255), f.cx = cx, f.cz = cz;
    else if (of->look != kFacePaint) f.cx = cx, f.cz = cz;
    return f;
}

static void Quad(M3dMason *m, const float a[3], const float b[3], const float c[3], const float d[3], const M3dStuff *of, float round, float rx, float rz)
{
    const M3dMarkDot p[4] = { Placed(m, a), Placed(m, b), Placed(m, c), Placed(m, d) };
    const float u[3] = { p[2].x - p[0].x, p[2].up - p[0].up, p[2].z - p[0].z }, v[3] = { p[3].x - p[1].x, p[3].up - p[1].up, p[3].z - p[1].z };
    const float n[3] = { v[1] * u[2] - v[2] * u[1], v[2] * u[0] - v[0] * u[2], v[0] * u[1] - v[1] * u[0] };
    if (n[0] * n[0] + n[1] * n[1] + n[2] * n[2] < 1e-9f) return;
    const float axis[3] = { rx, 0, rz };
    const M3dMarkDot at = Placed(m, axis);
    const int f = Face(m, FaceOf(m, n, of, round > 0 ? at.x : (p[0].x + p[1].x + p[2].x + p[3].x) * 0.25f, round > 0 ? at.z : (p[0].z + p[1].z + p[2].z + p[3].z) * 0.25f, round));
    const int i = Dot(m, p[0]), j = Dot(m, p[1]), k = Dot(m, p[2]), o = Dot(m, p[3]);
    Tri(m, i, j, k, f), Tri(m, i, k, o, f);
}
void M3dFourSided(M3dMason *m, const float a[3], const float b[3], const float c[3], const float d[3], const M3dStuff *of) { Quad(m, a, b, c, d, of, 0, 0, 0); }

void M3dThreeSided(M3dMason *m, const float a[3], const float b[3], const float c[3], const M3dStuff *of)
{
    const M3dMarkDot p[3] = { Placed(m, a), Placed(m, b), Placed(m, c) };
    const float u[3] = { p[1].x - p[0].x, p[1].up - p[0].up, p[1].z - p[0].z }, v[3] = { p[2].x - p[0].x, p[2].up - p[0].up, p[2].z - p[0].z };
    const float n[3] = { v[1] * u[2] - v[2] * u[1], v[2] * u[0] - v[0] * u[2], v[0] * u[1] - v[1] * u[0] };
    if (n[0] * n[0] + n[1] * n[1] + n[2] * n[2] < 1e-9f) return;
    const int f = Face(m, FaceOf(m, n, of, (p[0].x + p[1].x + p[2].x) / 3, (p[0].z + p[1].z + p[2].z) / 3, 0)), i = Dot(m, p[0]), j = Dot(m, p[1]), k = Dot(m, p[2]);
    Tri(m, i, j, k, f);
}

static void Ring(M3dMason *m, const M3dWay *low, float low_up, const M3dWay *high, float high_up, int n, const M3dStuff *of, float round, float rx, float rz)
{
    for (int i = 0; i < n; i++) {
        const int j = (i + 1) % n;
        const float a[3] = { high[j].x, high_up, high[j].z }, b[3] = { high[i].x, high_up, high[i].z }, c[3] = { low[i].x, low_up, low[i].z }, d[3] = { low[j].x, low_up, low[j].z };
        Quad(m, a, b, c, d, of, round, rx, rz);
    }
}
void M3dRing(M3dMason *m, const M3dWay *low, float low_up, const M3dWay *high, float high_up, int n, const M3dStuff *of) { Ring(m, low, low_up, high, high_up, n, of, 0, 0, 0); }

void M3dLid(M3dMason *m, const M3dWay *w, float up, int n, const M3dStuff *of)
{
    static const float kUp[3] = { 0, 1, 0 };
    float x = 0, z = 0;
    for (int i = 0; i < n; i++) x += w[i].x / (float)n, z += w[i].z / (float)n;
    const float mid[3] = { x, up, z };
    const M3dMarkDot at = Placed(m, mid);
    const int f = Face(m, FaceOf(m, kUp, of, at.x, at.z, 0));
    int first = 0, before = 0;
    for (int i = 0; i < n; i++) {
        const float p[3] = { w[i].x, up, w[i].z };
        const int d = Dot(m, Placed(m, p));
        if (!i) first = d;
        if (i > 1) Tri(m, first, before, d, f);
        before = d;
    }
}

void M3dBox(M3dMason *m, float x0, float z0, float x1, float z1, float low, float top, const M3dStuff *side, const M3dStuff *roof)
{
    const M3dWay w[4] = { { x0, z0 }, { x1, z0 }, { x1, z1 }, { x0, z1 } };
    M3dRing(m, w, low, w, top, 4, side);
    if (roof) M3dLid(m, w, top, 4, roof);
}

static void Round(M3dWay *w, int n, float x, float z, float rx, float rz)
{
    for (int i = 0; i < n; i++) { const float a = ((float)i + 0.5f) * 6.2831853f / (float)n; w[i] = (M3dWay){ x + cosf(a) * rx, z + sinf(a) * rz }; }
}

void M3dTurned(M3dMason *m, float x, float z, float deep, int sides, const M3dStep *step, int steps, const M3dStuff *lid)
{
    enum { kMost = 40 };
    M3dWay a[kMost], b[kMost];
    for (int i = 0; i < steps; i++) {
        Round(b, sides, x, z, M3dMost(step[i].wide, 0.02f), M3dMost(step[i].wide * deep, 0.02f));
        if (i) Ring(m, a, step[i - 1].up, b, step[i].up, sides, step[i].of, M3dMost(M3dMost(step[i - 1].wide, step[i].wide), 0.3f), x, z);
        memcpy(a, b, sizeof a);
    }
    if (lid) M3dLid(m, a, step[steps - 1].up, sides, lid);
}

void M3dStepped(M3dMason *m, float x0, float z0, float x1, float z1, const M3dStep *step, int steps, const M3dStuff *lid)
{
    M3dWay a[4], b[4];
    for (int i = 0; i < steps; i++) {
        const float in = step[i].wide;
        const M3dWay w[4] = { { x0 + in, z0 + in }, { x1 - in, z0 + in }, { x1 - in, z1 - in }, { x0 + in, z1 - in } };
        memcpy(b, w, sizeof b);
        if (i) M3dRing(m, a, step[i - 1].up, b, step[i].up, 4, step[i].of);
        memcpy(a, b, sizeof a);
    }
    if (lid) M3dLid(m, a, step[steps - 1].up, 4, lid);
}

/* The ridge runs along x; `over` is how far the roof stands out. */
void M3dGable(M3dMason *m, float x0, float z0, float x1, float z1, float low, float eaves, float ridge, float over, const M3dStuff *wall, const M3dStuff *roof)
{
    const float mid = (z0 + z1) * 0.5f, fall = (ridge - eaves) / (mid - z0) * over, l = x0 - over * 0.7f, r = x1 + over * 0.7f, thick = 0.22f;
    M3dBox(m, x0, z0, x1, z1, low, eaves, wall, NULL);
    for (int end = 0; end < 2; end++) {
        const float x = end ? x1 : x0, a[3] = { x, ridge, mid }, b[3] = { x, eaves, end ? z0 : z1 }, c[3] = { x, eaves, end ? z1 : z0 };
        M3dThreeSided(m, a, b, c, wall);
    }
    for (int side = 0; side < 2; side++) {
        const float e = side ? z1 + over : z0 - over, y = eaves - fall;
        const float tl[3] = { side ? l : r, ridge + thick, mid }, tr[3] = { side ? r : l, ridge + thick, mid }, br[3] = { side ? r : l, y + thick, e }, bl[3] = { side ? l : r, y + thick, e };
        M3dFourSided(m, tl, tr, br, bl, roof);
        /* Its edge, all round, and what one sees of it from below. */
        const float br2[3] = { br[0], y, e }, bl2[3] = { bl[0], y, e }, tl2[3] = { tl[0], ridge, mid }, tr2[3] = { tr[0], ridge, mid };
        M3dFourSided(m, bl, br, br2, bl2, roof), M3dFourSided(m, br, tr, tr2, br2, roof), M3dFourSided(m, tl, bl, bl2, tl2, roof), M3dFourSided(m, tr2, tl2, bl2, br2, roof);
    }
}

void M3dLamp(M3dMason *m, float x, float up, float z, float size, M3dFireKind kind)
{
    const M3dMarkDot at = Placed(m, (const float[3]){ x, up, z });
    if (m->l->lamps < kMaxLamps) m->l->lamp[m->l->lamps++] = (M3dFire){ at.x, at.up, at.z, size, kind };
}

void M3dTorch(M3dMason *m, float x, float up, float z, float out_x, float out_z)
{
    static const M3dStuff kIron = kPainted(kBlacks, 128), kEmber = kPainted(kFlames + 3, 128);
    const float ax = x + out_x * 0.55f, az = z + out_z * 0.55f, a[3] = { x, up - 0.35f, z }, b[3] = { ax, up - 0.08f, az }, c[3] = { x, up - 0.95f, z };
    M3dBeam(m, a, b, 0.055f, 0.05f, &kIron), M3dBeam(m, c, b, 0.045f, 0.045f, &kIron);
    const M3dStep basket[] = { { 0.07f, up - 0.12f, NULL }, { 0.14f, up, &kIron }, { 0.21f, up + 0.24f, &kIron }, { 0.15f, up + 0.24f, &kIron } };
    M3dTurned(m, ax, az, 1, 6, basket, 4, &kEmber);
    M3dLamp(m, ax, up + 0.22f, az, 0.34f, kFireTorch);
}

/* Four sides, `thick` at its beginning and `thin` at its end. */
void M3dBeam(M3dMason *m, const float from[3], const float to[3], float thick, float thin, const M3dStuff *of)
{
    const float d[3] = { to[0] - from[0], to[1] - from[1], to[2] - from[2] }, flat = sqrtf(d[0] * d[0] + d[2] * d[2]), len = sqrtf(flat * flat + d[1] * d[1]);
    if (len < 1e-3f) return;
    float side[3] = { 1, 0, 0 };
    if (flat > len * 0.05f) side[0] = -d[2] / flat, side[2] = d[0] / flat;
    const float up[3] = { (side[1] * d[2] - side[2] * d[1]) / len, (side[2] * d[0] - side[0] * d[2]) / len, (side[0] * d[1] - side[1] * d[0]) / len };
    float a[4][3], b[4][3];
    for (int i = 0; i < 4; i++) {
        const float s = i == 0 || i == 3 ? -1.0f : 1.0f, t = i < 2 ? 1.0f : -1.0f;
        for (int k = 0; k < 3; k++) a[i][k] = from[k] + (side[k] * s + up[k] * t) * thick, b[i][k] = to[k] + (side[k] * s + up[k] * t) * thin;
    }
    for (int i = 0; i < 4; i++) { const int j = (i + 1) & 3; M3dFourSided(m, a[i], b[i], b[j], a[j], of); }
    M3dFourSided(m, b[1], b[0], b[3], b[2], of);
    M3dFourSided(m, a[0], a[1], a[2], a[3], of);
}

void M3dHideSided(M3dMason *m, const float a[3], const float b[3], const float c[3], const float d[3], const float out[3], const M3dHide *of)
{
    const float u[3] = { c[0] - a[0], c[1] - a[1], c[2] - a[2] }, v[3] = { d[0] - b[0], d[1] - b[1], d[2] - b[2] };
    float n[3] = { v[1] * u[2] - v[2] * u[1], v[2] * u[0] - v[0] * u[2], v[0] * u[1] - v[1] * u[0] };
    const float is = M3dDot3(n, out), len = sqrtf(M3dDot3(n, n)), one = (is < 0 ? -1.0f : 1.0f) / M3dMost(len, 1e-6f);
    const float *q[4] = { a, is < 0 ? d : b, c, is < 0 ? b : d };
    if (len < 1e-5f) return;
    int seen = of->per > 0 && (n[1] * 0.70f + n[2] * 0.71f) * one > 0.30f;
    for (int k = 0; k < 4 && seen; k++) seen = !M3dCutPast(&kM3dSheet[of->cut], q[k][0] * of->per + of->x, (q[k][2] - q[k][1]) * of->per + of->y, of->dark);
    if (seen) M3dHung(m, of->cut, q, (float[4]){ of->x, of->y, of->per, 1 }, of->light);
    else M3dFourSided(m, q[0], q[1], q[2], q[3], &of->other);
}

void M3dSleeve(M3dMason *m, const M3dRib *rib, int ribs, int sides, const M3dHide *of)
{
    enum { kMost = 20 };
    float was[kMost][3], is[kMost][3];
    for (int i = 0; i < ribs; i++) {
        const float *from = rib[i ? i - 1 : 0].at, *to = rib[i < ribs - 1 ? i + 1 : i].at, d[3] = { to[0] - from[0], to[1] - from[1], to[2] - from[2] };
        const float flat = sqrtf(d[0] * d[0] + d[2] * d[2]), len = M3dMost(sqrtf(flat * flat + d[1] * d[1]), 1e-4f);
        float side[3] = { 1, 0, 0 };
        if (flat > len * 0.05f) side[0] = -d[2] / flat, side[2] = d[0] / flat;
        const float up[3] = { (side[1] * d[2] - side[2] * d[1]) / len, (side[2] * d[0] - side[0] * d[2]) / len, (side[0] * d[1] - side[1] * d[0]) / len };
        for (int j = 0; j < sides; j++) {
            const float a = ((float)j + 0.5f) * 6.2831853f / (float)sides, c = cosf(a) * rib[i].wide, s = sinf(a) * rib[i].tall;
            for (int k = 0; k < 3; k++) is[j][k] = rib[i].at[k] + side[k] * c + up[k] * s;
        }
        for (int j = 0; j < sides; j++) {
            const int o = (j + 1) % sides;
            if (i) {
                float out[3];
                for (int k = 0; k < 3; k++) out[k] = was[j][k] + was[o][k] + is[j][k] + is[o][k] - 2 * (rib[i].at[k] + rib[i - 1].at[k]);
                M3dHideSided(m, was[j], is[j], is[o], was[o], out, of);
            }
            if (!i || i == ribs - 1) { const float out[3] = { i ? d[0] : -d[0], i ? d[1] : -d[1], i ? d[2] : -d[2] }; M3dHideSided(m, rib[i].at, is[j], is[o], rib[i].at, out, of); }
        }
        memcpy(was, is, sizeof was);
    }
}

void M3dTeeth(M3dMason *m, float x0, float z0, float x1, float z1, float up, int four, const M3dStuff *of)
{
    const int across = x1 - x0 >= z1 - z0;
    const float w = 0.62f;
    for (int side = 0; side < (four ? 4 : 2); side++) {
        const int along_x = side < 2 ? across : !across;
        const float from = along_x ? x0 : z0, to = along_x ? x1 : z1, at = along_x ? (side & 1 ? z1 - w : z0) : (side & 1 ? x1 - w : x0);
        const int n = M3dFloor((to - from) / 1.8f + 0.5f);
        const float step = (to - from) / (float)(n < 1 ? 1 : n);
        /* A low wall, and the teeth on it. */
        if (along_x) M3dBox(m, from, at, to, at + w, up, up + 0.45f, of, of); else M3dBox(m, at, from, at + w, to, up, up + 0.45f, of, of);
        for (int i = 0; i < n; i++) {
            const float t = from + step * ((float)i + 0.22f), u = t + step * 0.56f;
            if (along_x) M3dBox(m, t, at, u, at + w, up + 0.45f, up + 1.25f, of, of); else M3dBox(m, at, t, at + w, u, up + 0.45f, up + 1.25f, of, of);
        }
    }
}

void M3dGroundUnder(const M3dLand *l, float x0, float z0, float x1, float z1, float *low, float *high)
{
    *low = 1e9f, *high = -1e9f;
    for (float z = z0; z <= z1; z += 1) for (float x = x0; x <= x1; x += 1) { const float u = M3dLandUp(l->up, x, z); *low = M3dLeast(*low, u), *high = M3dMost(*high, u); }
}

/* Everything that looks up, laid into the map of heights. */
void M3dMasonEnd(M3dMason *m)
{
    M3dLand *l = m->l;
    const M3dMarkDot *dot = l->mark_dot + m->mark->dots;
    for (int t = m->mark->first; t < m->mark->first + m->mark->count; t++) {
        const M3dMarkTriangle *q = &l->mark_triangle[t];
        const M3dMarkDot a = dot[q->dot[0]], b = dot[q->dot[1]], c = dot[q->dot[2]];
        const float area = (b.x - a.x) * (c.z - a.z) - (b.z - a.z) * (c.x - a.x);
        if (area < 1e-4f) continue;                                    /* its back, or upright */
        const int x0 = M3dFloor(M3dLeast(a.x, M3dLeast(b.x, c.x)) * 2), x1 = M3dCeil(M3dMost(a.x, M3dMost(b.x, c.x)) * 2), z0 = M3dFloor(M3dLeast(a.z, M3dLeast(b.z, c.z)) * 2), z1 = M3dCeil(M3dMost(a.z, M3dMost(b.z, c.z)) * 2);
        for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) {
            const float px = ((float)x + 0.5f) * 0.5f, pz = ((float)z + 0.5f) * 0.5f;
            const float v = ((px - a.x) * (c.z - a.z) - (pz - a.z) * (c.x - a.x)) / area, w = ((b.x - a.x) * (pz - a.z) - (b.z - a.z) * (px - a.x)) / area;
            if (v < -0.01f || w < -0.01f || v + w > 1.01f) continue;
            float *s = &l->solid[(size_t)(z & (kSolidSize - 1)) * kSolidSize + (size_t)(x & (kSolidSize - 1))];
            *s = M3dMost(*s, a.up + (b.up - a.up) * v + (c.up - a.up) * w);
        }
    }
}

void M3dLimb(M3dMason *m, const M3dRib *rib, int ribs, int sides, const M3dStuff *of)
{
    enum { kMost = 40, kParts = 3 };
    M3dRib all[kMost];
    int n = 0;
    for (int i = 0; i + 1 < ribs; i++) for (int k = 0; k < kParts && n < kMost - 1; k++) {
        /* Between two of them a curve that also knows the ones beyond. */
        const M3dRib *p = &rib[i ? i - 1 : 0], *a = &rib[i], *b = &rib[i + 1], *q = &rib[i + 2 < ribs ? i + 2 : ribs - 1];
        const float t = (float)k / kParts, t2 = t * t, t3 = t2 * t, w[4] = { -0.5f * t3 + t2 - 0.5f * t, 1.5f * t3 - 2.5f * t2 + 1, -1.5f * t3 + 2 * t2 + 0.5f * t, 0.5f * t3 - 0.5f * t2 };
#define Mix(f) (p->f * w[0] + a->f * w[1] + b->f * w[2] + q->f * w[3])
        all[n++] = (M3dRib){ { Mix(at[0]), Mix(at[1]), Mix(at[2]) }, M3dMost(Mix(wide), 0.01f), M3dMost(Mix(tall), 0.01f) };
#undef Mix
    }
    all[n++] = rib[ribs - 1];
    const M3dHide hide = { .other = *of };
    M3dSleeve(m, all, n, sides, &hide);
}
