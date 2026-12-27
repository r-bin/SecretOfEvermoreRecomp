/*
 * 3D maps, the flights: the two places people built into rock (docs/renderer/flight.md, *Landmarks*). Crustacia: a ship hung before a cliff, and the homes in the
 * cliff itself, doorways under little tiled roofs on ledges, with ladders between them. And the tower Ebon Keep's machine is launched from: on a foot of its own
 * beyond a wooden bridge, beside the fire pit where one lands.
 */
#include "soe_maps3d_mason.h"

#include <math.h>

#include "soe_maps3d_model.h"

static const M3dStuff kRock = kMadeOf(kCutGreyRock, 122, 9), kLedge = kMadeOf(kCutGravel, 112, 9), kLog = kMadeOf(kCutLog, 140, 16), kTiles = kMadeOf(kCutRoofOrange, 142, 13), kUnder = kPainted(kBrowns + 6, 100), kBeam = kPainted(kFlames + 4, 104), kTub = kMadeOf(kCutBoards, 84, 20), kHoop = kPainted(kBlacks + 1, 128);

/* ---- Crustacia ---- */

static void Barrel(M3dMason *m, float x, float z, float up)
{
    const M3dStep step[] = { { 0.34f, up, NULL }, { 0.46f, up + 0.30f, &kTub }, { 0.47f, up + 0.42f, &kHoop }, { 0.47f, up + 0.75f, &kTub }, { 0.46f, up + 0.87f, &kHoop }, { 0.34f, up + 1.2f, &kTub } };
    M3dTurned(m, x, z, 1, 8, step, 6, &kTub);
}

/* Two rails and their rungs, leaning on the rock. */
static void Ladder(M3dMason *m, float x, float z0, float low, float z1, float top)
{
    for (int side = -1; side <= 1; side += 2) { const float a[3] = { x + (float)side * 0.55f, low - 0.2f, z0 }, b[3] = { x + (float)side * 0.55f, top + 0.7f, z1 }; M3dBeam(m, a, b, 0.11f, 0.11f, &kUnder); }
    const int n = M3dFloor((top - low) / 0.75f);
    for (int i = 0; i <= n; i++) { const float t = ((float)i + 0.4f) / ((float)n + 0.8f), a[3] = { x - 0.7f, low + (top - low) * t, z0 + (z1 - z0) * t + 0.08f }, b[3] = { x + 0.7f, a[1], a[2] }; M3dBeam(m, a, b, 0.13f, 0.13f, &kBeam); }
}

/* A shelf of rock that stands out of the cliff, from west to east of the doorstep, thinner below. */
static void Shelf(M3dMason *m, float west, float east, float up)
{
    enum { kEdge = 12 };
    M3dWay top[kEdge], low[kEdge];
    for (int i = 0; i < kEdge; i++) {
        const float a = (float)i * 6.2831853f / kEdge, c = cosf(a), s = sinf(a), mid = (west + east) * 0.5f, half = (east - west) * 0.5f, r = 1 + 0.10f * sinf((float)i * 2.4f + west);
        top[i] = (M3dWay){ mid + half * r * (c < 0 ? -1.0f : 1.0f) * sqrtf(fabsf(c)), -1.6f + 3.0f * r * (s < 0 ? -1.0f : 1.0f) * sqrtf(fabsf(s)) };
        low[i] = (M3dWay){ mid + (top[i].x - mid) * 0.86f, top[i].z * 0.55f - 2.0f };
    }
    M3dRing(m, low, up - 2.0f, top, up, kEdge, &kRock), M3dLid(m, top, up, kEdge, &kLedge);
}

/* The doorway: two logs with bands of iron, a steep little roof that comes out of the rock between them, darkness behind. window: which side it is on, 0 none. */
static void Porch(M3dMason *m, float up, int window)
{
    const float w = 1.72f, eaves = up + 2.75f, ridge = up + 4.7f, front = 0.55f, back = -3.4f;
    M3dBox(m, -2.5f, -5.5f, 2.5f, -1.0f, up - 1, up + 4.0f, &kRock, &kRock);
    M3dPictureOn(m, kCutDoorway, -1.35f, -0.94f, 1.35f, -0.94f, up - 0.05f, up + 3.6f, 118, 0);
    for (int side = -1; side <= 1; side += 2) {
        const float s = (float)side, x = s * w;
        const M3dStep log[] = { { 0.42f, up - 0.2f, NULL }, { 0.42f, up + 3.15f, &kLog } };
        M3dTurned(m, x, 0.15f, 1, 9, log, 2, &kTiles);
        /* One slope of the roof, its underside and its edge. */
        const float a[3] = { 0, ridge, back }, b[3] = { 0, ridge, front }, c[3] = { s * 1.62f, eaves, front }, d[3] = { s * 1.62f, eaves, back }, b2[3] = { 0, ridge - 0.36f, front }, c2[3] = { s * 1.55f, eaves - 0.36f, front }, a2[3] = { 0, ridge - 0.36f, back }, d2[3] = { s * 1.55f, eaves - 0.36f, back };
        if (side < 0) M3dFourSided(m, a, b, c, d, &kTiles), M3dFourSided(m, b, c, c2, b2, &kUnder), M3dFourSided(m, b2, a2, d2, c2, &kUnder), M3dFourSided(m, c, b, b2, c2, &kUnder);
        else M3dFourSided(m, b, a, d, c, &kTiles), M3dFourSided(m, b, c, c2, b2, &kUnder), M3dFourSided(m, a2, b2, c2, d2, &kUnder);
        /* The gable over the door is dark wood. */
        const float mid[3] = { 0, ridge - 0.5f, -0.5f }, corner[3] = { s * 1.5f, eaves - 0.3f, -0.5f }, sill[3] = { 0, eaves - 0.1f, -0.5f };
        if (side < 0) M3dThreeSided(m, mid, sill, corner, &kUnder); else M3dThreeSided(m, mid, corner, sill, &kUnder);
    }
    if (!window) return;
    const float at = (float)window * 4.1f;
    M3dBox(m, at - 1.25f, -5.5f, at + 1.25f, -1.3f, up - 1, up + 3.3f, &kRock, &kRock);
    M3dPictureOn(m, kCutPane, at - 0.72f, -1.24f, at + 0.72f, -1.24f, up + 0.7f, up + 2.3f, 128, 1);
    const float a[3] = { at - 0.95f, up + 3.05f, -1.3f }, b[3] = { at + 0.95f, up + 3.05f, -1.3f }, c[3] = { at + 0.95f, up + 2.35f, -0.65f }, d[3] = { at - 0.95f, up + 2.35f, -0.65f };
    M3dFourSided(m, a, b, c, d, &kTiles), M3dBox(m, at - 0.95f, -1.3f, at + 0.95f, -0.65f, up + 2.2f, up + 2.36f, &kUnder, NULL);
}

/* A home at x, so high over the sea: where the cliff is that high. */
static int HomeAt(M3dMason *m, M3dLand *l, float x, float up, float *at)
{
    float z = 704;
    while (z > 664 && M3dLandUp(l->up, x, z) < up) z -= 0.5f;
    if (z <= 664 || !M3dMasonBegin(m, l, x, z + 1.2f, 0, kAlways)) return 0;
    *at = up - m->up;
    return 1;
}

/* The ground before the cliff, and how far south of the doorstep it is reached. */
static void Ladders(M3dMason *m, const M3dLand *l, float x, float from, float to)
{
    float z = 1.2f;
    while (z < 9 && M3dLandUp(l->up, m->x + x, m->z + z + 0.8f) - m->up < to - (from - to) * 0.02f - 0.4f + (z > 4 ? 3 : 0)) z += 0.5f;
    Ladder(m, x, z + 1.2f, to, 1.0f, from);
}

void M3dShip(M3dLand *l, float x, float z)
{
    M3dMason m;
    const float mid = x + 8;
    float up, foot;
    if (HomeAt(&m, l, mid - 10.5f, 9.6f, &up)) {
        Shelf(&m, -6.4f, 3.6f, up), Porch(&m, up, -1), Barrel(&m, 2.9f, -0.6f, up), Barrel(&m, 3.0f, 0.5f, up), foot = M3dLandUp(l->up, m.x - 5.4f, m.z + 4) - m.up, Ladders(&m, l, -5.4f, up, foot);
        M3dMasonEnd(&m);
    }
    if (HomeAt(&m, l, mid + 10.0f, 9.9f, &up)) {
        Shelf(&m, -3.6f, 6.2f, up), Porch(&m, up, 1), Barrel(&m, -2.9f, 0.2f, up), Ladder(&m, 5.4f, 3.0f, up - 4.6f, 1.0f, up);
        M3dMasonEnd(&m);
    }
    if (HomeAt(&m, l, mid + 18.0f, 5.3f, &up)) {
        Shelf(&m, -5.4f, 4.6f, up), Porch(&m, up, 0), Barrel(&m, 3.2f, 0.3f, up), Barrel(&m, 3.3f, -0.8f, up), Barrel(&m, 2.4f, 0.8f, up), foot = M3dLandUp(l->up, m.x - 4.0f, m.z + 3.5f) - m.up, Ladders(&m, l, 4.2f, up, foot);
        M3dMasonEnd(&m);
    }
    /* The ship itself, the room's own model, and what they have unloaded. */
    if (!M3dMasonBegin(&m, l, mid, z + 11, 0, kAlways)) return;
    const M3dLoan b = M3dBorrow(&m, kCutShipAll, 368, 560, 30, 26, 158);
    M3dLoanFaces(&b, (M3dSpan){ 120, 400, 648, 630 }, 1);
    static const float kCargo[][3] = { { -6.0f, 1.0f, 0 }, { -5.0f, 1.8f, 1 }, { -4.3f, 0.7f, 0 }, { 4.6f, 1.0f, 1 }, { 5.6f, 0.6f, 0 }, { 5.3f, 1.8f, 0 }, { 6.6f, 1.5f, 1 } };
    static const M3dStuff kCrate = kMadeOf(kCutCrate, 118, 26);
    for (size_t i = 0; i < sizeof kCargo / sizeof *kCargo; i++) {
        const float cx = kCargo[i][0], cz = kCargo[i][1], on = M3dLandUp(l->up, m.x + cx, m.z + cz) - m.up - 0.1f;
        if (kCargo[i][2] > 0) M3dBox(&m, cx - 0.5f, cz - 0.5f, cx + 0.5f, cz + 0.5f, on, on + 1.05f, &kCrate, &kCrate); else Barrel(&m, cx, cz, on);
    }
    M3dMasonEnd(&m);
}

/* ---- the tower one is launched from ---- */

/* The room's dots: its yard ends at x 365, the bridge runs along row 455, the tower stands on 496..592 with its front on row 500. x, z: the gate in the yard's wall. */
void M3dLaunchTower(M3dLand *l, float x, float z)
{
    static const M3dStuff kWall = kMadeOf(kCutWallEbon, 122, 12), kCope = kMadeOf(kCutWallTown, 118, 12), kFlags = kMadeOf(kCutPaving, 96, 12), kDark = kMadeOf(kCutWallEbon, 70, 12), kColumn = kMadeOf(kCutPillars, 128, 18), kBoards = kMadeOf(kCutBridge, 124, 16), kTimber = kPainted(kFlames + 5, 108), kSoot = kPainted(kBlacks + 2, 90);
    const float per = 18;
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x, z, 0, kAlways)) return;
    const float yard = M3dLandUp(l->up, x - 6, z) - m.up + 0.4f;
#define X(at) (((at) - 365) / per)
#define Z(at) (((at) - 455) / per)
#define U(h) ((h) / per + yard)
    /* The gate: a sill between two pillars. */
    for (int side = -1; side <= 1; side += 2) { const float c = (float)side * 2.6f; M3dBox(&m, -1.4f, c - 0.7f, 1.4f, c + 0.7f, yard - 4, yard + 3.2f, &kWall, &kCope); const M3dStep tip[] = { { 1.0f, yard + 3.2f, NULL }, { 0.05f, yard + 4.6f, &kCope } }; M3dTurned(&m, 0, c, 0.75f, 4, tip, 2, NULL); }
    M3dBox(&m, -1.6f, -2.0f, 1.4f, 2.0f, yard - 4, yard, &kWall, &kFlags);
    /* The bridge: boards, rails on posts, and the two long piers under it. */
    const float from = 1.2f, to = X(480) + 0.4f, wide = 1.75f;
    M3dBox(&m, from, -wide, to, wide, yard - 0.35f, yard, &kTimber, &kBoards);
    for (int side = -1; side <= 1; side += 2) {
        const float s = (float)side * (wide - 0.1f), a[3] = { from, yard + 1.1f, s }, b[3] = { to, yard + 1.1f, s }, c[3] = { from, yard - 0.6f, s }, d[3] = { to, yard - 0.6f, s };
        M3dBeam(&m, a, b, 0.14f, 0.14f, &kTimber), M3dBeam(&m, c, d, 0.24f, 0.24f, &kTimber);
        for (int i = 0; i < 5; i++) { const float at = from + (to - from) * ((float)i + 0.5f) / 5, p[3] = { at, yard - 0.2f, s }, q[3] = { at, yard + 1.2f, s }; M3dBeam(&m, p, q, 0.13f, 0.13f, &kTimber); }
        for (int i = 0; i < 2; i++) {
            const float at = from + (to - from) * (i ? 0.72f : 0.42f), p[3] = { at, -9, s * 0.8f }, q[3] = { at, yard - 0.5f, s * 0.8f }, r[3] = { at + (i ? 1.3f : -1.3f), yard - 0.7f, s * 0.8f }, k[3] = { at, yard - 2.4f, s * 0.8f };
            M3dBeam(&m, p, q, 0.24f, 0.24f, &kTimber), M3dBeam(&m, k, r, 0.15f, 0.15f, &kTimber);
        }
    }
    /* Its foot: a block of the castle's stone out of the rock, with a low wall round it and spikes at its corners. */
    const float west = X(480), east = X(608), north = Z(388), south = Z(520);
    M3dBox(&m, west, north, east, south, -11, yard, &kWall, &kFlags);
    M3dTeeth(&m, west, north, east, north + 0.7f, yard, 0, &kCope), M3dTeeth(&m, west, south - 0.7f, east, south, yard, 0, &kCope), M3dTeeth(&m, east - 0.7f, north, east, south, yard, 0, &kCope);
    for (int i = 0; i < 4; i++) { const M3dStep post[] = { { 0.55f, yard - 6, NULL }, { 0.55f, yard + 1.6f, &kWall }, { 0.75f, yard + 1.7f, &kCope }, { 0.04f, yard + 3.2f, &kCope } }; M3dTurned(&m, i & 1 ? west : east, i & 2 ? north : south, 1, 4, post, 4, NULL); }
    /* The shaft: round, of slender columns side by side all round it, dark towards the top. */
    const float cx = X(544), cz = Z(452), wide_r = 48 / per;
    const M3dStep core[] = { { wide_r - 0.35f, U(0), NULL }, { wide_r - 0.35f, U(300), &kDark } };
    M3dTurned(&m, cx, cz, 1, 18, core, 2, &kDark);
    enum { kFlutes = 18 };
    for (int i = 0; i < kFlutes; i++) {
        /* The front is left to the windows. */
        const float a = ((float)i + 0.5f) * 6.2831853f / kFlutes, px = cx + cosf(a) * (wide_r - 0.36f), pz = cz + sinf(a) * (wide_r - 0.36f), r = 0.47f;
        if (sinf(a) > 0.93f) continue;
        const M3dStep column[] = { { r + 0.16f, U(0), NULL }, { r + 0.16f, U(9), &kColumn }, { r, U(13), &kColumn }, { r, U(286), &kColumn }, { r * 0.4f, U(300), &kDark } };
        M3dTurned(&m, px, pz, 1, 8, column, 5, NULL);
    }
    /* Three pointed windows one over the other, with their sills, stand out of it; a lamp behind each at night. */
    const float half = 19 / per, face = cz + wide_r + 0.10f;
    M3dBox(&m, cx - half, cz, cx + half, face, U(0), U(284), &kColumn, &kDark);
    M3dPictureOnPart(&m, kCutLaunch, cx - half, face + 0.03f, cx + half, face + 0.03f, U(0), U(276), (const float[4]){ 525 - 440, 224 - 40, 38, 276 }, 134, 0);
    for (int i = 0; i < 3; i++) { const float top = 218 - (float)i * 64; M3dPictureOnPart(&m, kCutLaunch, X(534), face + 0.06f, X(554), face + 0.06f, U(top - 34), U(top), (const float[4]){ 534 - 440, 500 - 40 - top, 20, 34 }, 134, 1); }
    /* Its crown: a dark collar, a drum on it with two stumps and a low dome. */
    const M3dStep crown[] = { { wide_r - 0.1f, U(280), NULL }, { wide_r + 0.05f, U(296), &kDark }, { wide_r + 0.05f, U(326), &kDark }, { wide_r - 0.35f, U(331), &kDark }, { 1.95f, U(331), &kDark }, { 1.95f, U(346), &kDark } };
    M3dTurned(&m, cx, cz, 1, 18, crown, 6, &kDark);
    const M3dStep dome[] = { { 1.15f, U(344), NULL }, { 1.15f, U(356), &kDark }, { 0.85f, U(362), &kDark } };
    M3dTurned(&m, cx, cz - 0.5f, 1, 14, dome, 3, &kDark);
    for (int side = -1; side <= 1; side += 2) M3dBox(&m, cx + (float)side * 1.5f - 0.35f, cz - 0.7f, cx + (float)side * 1.5f + 0.35f, cz + 0.4f, U(344), U(357), &kDark, &kDark);
    /* The launching tube: a barrel that leans out of the crown to the south, halfway up to the sky; copper towards its mouth, a chain round that, and embers within. */
    enum { kRound = 20 };
    const float slant = 0.7071068f, from_up = U(296), mouth = 3.9f, out_r = 28 / per, in_r = 23.5f / per;
#define Tube(p, along, a, r) const float p[3] = { cx + cosf(a) * (r), from_up + slant * (along) + slant * sinf(a) * (r), cz + slant * (along) - slant * sinf(a) * (r) }
    static const M3dStuff kEmber = kPainted(kFlames + 4, 132), kDeep = kPainted(kFlames + 6, 84), kRust = kMadeOf(kCutRoofOrange, 66, 16), kLink = kMadeOf(kCutRoofOrange, 124, 20), kGap = kMadeOf(kCutRoofOrange, 74, 20);
    for (int i = 0; i < kRound; i++) {
        const float a0 = (float)i * 6.2831853f / kRound, a1 = a0 + 6.2831853f / kRound, mid = (a0 + a1) * 0.5f, out[3] = { cosf(mid), slant * sinf(mid), -slant * sinf(mid) }, in[3] = { -out[0], -out[1], -out[2] }, axis[3] = { 0, slant, slant };
        static const struct { float from, to; int inside; } kPart[4] = { { -0.5f, 2.6f, 0 }, { 2.6f, 3.9f, 0 }, { 3.9f, 2.5f, 1 }, { 2.5f, 0.8f, 1 } };
        const M3dHide paint[4] = { { .other = kSoot }, { .other = kRust }, { .other = kEmber }, { .other = kDeep } };
        for (int k = 0; k < 4; k++) {
            const float r = kPart[k].inside ? in_r : out_r;
            Tube(a, kPart[k].from, a0, r); Tube(b, kPart[k].to, a0, r); Tube(c, kPart[k].to, a1, r); Tube(d, kPart[k].from, a1, r);
            M3dHideSided(&m, a, b, c, d, kPart[k].inside ? in : out, &paint[k]);
        }
        Tube(e, mouth, a0, out_r); Tube(f, mouth, a1, out_r); Tube(g, mouth, a1, in_r); Tube(h, mouth, a0, in_r);
        M3dHideSided(&m, e, f, g, h, axis, &paint[1]);
        const float heart[3] = { cx, from_up + slant * 0.8f, cz + slant * 0.8f }; Tube(p, 0.8f, a0, in_r); Tube(q, 0.8f, a1, in_r);
        const M3dHide black = { .other = kSoot };
        M3dHideSided(&m, heart, p, q, heart, axis, &black);
        /* Links of the chain, thick and thin by turns. */
        const float ring = (out_r + in_r) * 0.5f + 0.05f;
        Tube(u, mouth + 0.06f, a0 + 0.03f, ring); Tube(v, mouth + 0.06f, a1 - 0.03f, ring);
        M3dBeam(&m, u, v, i & 1 ? 0.19f : 0.13f, i & 1 ? 0.19f : 0.13f, i & 1 ? &kLink : &kGap);
    }
#undef Tube
#undef X
#undef Z
#undef U
    M3dMasonEnd(&m);
}
