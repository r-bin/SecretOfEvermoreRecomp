/*
 * 3D maps, the flights: the two beasts (docs/renderer/flight.md, *Landmarks*), the great bug in its tar and the stone dog of Nobilia. Both have a body one can fly
 * round. The dog is its room's own model. The bug is made to the measure of its room's drawing: a point (x, row z, height h) of a room is painted at (x, z - h), so the
 * picture laid back over the body is what one sees in the game. Where the room never shows it, from behind and below, it has scales of its own.
 */
#include "soe_maps3d_mason.h"

#include <math.h>

#include "soe_maps3d_model.h"

/* ---- the great bug of Bugmuck ---- */

/* Its shell row by row of the picture: from where to where it reaches, and how high its back is (as the room's own model has it: docs/renderer/giants.md). */
typedef struct Row { int16_t y, west, east, high; } Row;
static const Row kShell[] = {
    { 92, 976, 1010, 50 }, { 112, 952, 1034, 62 }, { 140, 934, 1052, 70 }, { 172, 922, 1064, 76 }, { 196, 908, 1078, 80 }, { 222, 896, 1090, 86 }, { 260, 884, 1102, 92 }, { 310, 880, 1106, 97 }, { 360, 880, 1106, 101 },
    { 420, 880, 1106, 104 }, { 480, 876, 1110, 104 }, { 530, 864, 1122, 104 }, { 590, 852, 1134, 104 }, { 632, 850, 1136, 104 }, { 652, 850, 1136, 112 }, { 690, 842, 1144, 119 }, { 730, 824, 1162, 124 }, { 775, 816, 1170, 127 },
    { 820, 816, 1170, 128 }, { 850, 816, 1170, 126 }, { 880, 818, 1168, 100 }, { 905, 832, 1154, 74 }, { 930, 852, 1134, 48 }, { 955, 886, 1100, 22 }, { 974, 930, 1056, 2 },
};

enum { kMiddle = 993, kWaist = 640, kBugX = 624, kBugY = 80 };      /* the middle of it in the room; where its picture begins */
#define kBugPer 42.0f                                               /* its room's dots to one of the world */

static void BugAt(float x, float row, float h, float to[3]) { to[0] = (x - kMiddle) / kBugPer, to[1] = h / kBugPer, to[2] = (row + h - kWaist) / kBugPer; }
static M3dRib BugRib(float x, float row, float h, float thick) { M3dRib r = { .wide = thick / kBugPer, .tall = thick / kBugPer }; BugAt(x, row, h, r.at); return r; }

static void Shell(M3dMason *m, const M3dHide *of)
{
    enum { kRows = sizeof kShell / sizeof *kShell, kAcross = 18 };
    float was[kAcross + 1][3], is[kAcross + 1][3];
    for (int i = 0; i < kRows; i++) {
        const Row *r = &kShell[i];
        const float mid = (float)(r->west + r->east) * 0.5f, half = (float)(r->east - r->west) * 0.5f;
        for (int j = 0; j <= kAcross; j++) {
            /* Round from side to side, with a keel along its back and the plates' edges down its flanks. */
            const float u = -cosf((float)j * 3.14159265f / kAcross), dome = powf(M3dMost(1 - u * u, 0), 0.40f), keel = 5 * M3dMost(1 - fabsf(u) * 7, 0) + (j % 3 == 1 ? 2.5f : 0);
            BugAt(mid + u * half, (float)r->y, (float)r->high * dome + keel * M3dLeast((float)r->high / 60, 1), is[j]);
        }
        for (int j = 0; j < kAcross; j++) {
            const float out[3] = { is[j][0] * 0.35f, 1, i > 18 ? 1.5f : 0.1f };
            if (i) M3dHideSided(m, was[j], was[j + 1], is[j + 1], is[j], out, of);
            else {
                /* Its face goes down to the tar. */
                const float a[3] = { is[j][0], -0.6f, is[j][2] + 0.5f }, b[3] = { is[j + 1][0], -0.6f, is[j + 1][2] + 0.5f }, north[3] = { 0, 0, -1 };
                M3dHideSided(m, is[j], is[j + 1], b, a, north, of);
            }
        }
        for (int j = 0; j <= kAcross; j++) for (int k = 0; k < 3; k++) was[j][k] = is[j][k];
    }
}

static void Thorn(M3dMason *m, float x, float row, float h, float to_x, float to_row, float to_h, float thick, const M3dHide *of)
{
    const M3dRib rib[3] = { BugRib(x, row, h, thick), BugRib(x * 0.45f + to_x * 0.55f, row * 0.45f + to_row * 0.55f, h * 0.4f + to_h * 0.6f, thick * 0.6f), BugRib(to_x, to_row, to_h, thick * 0.08f) };
    M3dSleeve(m, rib, 3, 6, of);
}

/* As the 2D map has it, its head to the north. Its legs are hollow tubes as thick as a room, bristling above, with a rail of scales in front, thorns round the knee. */
void M3dBug(M3dLand *l, float x, float z)
{
    static const float kLeg[3][3] = { { 408, 706, 646 }, { 488, 712, 650 }, { 585, 778, 640 } };        /* the row of its tube, where its knee and where its foot is */
    static const float kFoot[3] = { 430, 552, 716 };
    static const M3dHide kScales = { kCutBug, kMiddle - kBugX, kWaist - kBugY, kBugPer, 150, kMadeOf(kCutScales, 140, 30) }, kTube = { kCutBug, kMiddle - kBugX, kWaist - kBugY, kBugPer, 150, kMadeOf(kCutScales, 140, 30), 34 }, kLimb = { .other = kMadeOf(kCutScales, 138, 34) }, kHorn = { .other = kPainted(kSands + 3, 118) };
    M3dMason m;
    if (!M3dMasonBegin(&m, l, x + 8.0f, z + 9.5f, 0, kAlways)) return;
    m.up -= 0.3f;
    Shell(&m, &kScales);
    for (int side = -1; side <= 1; side += 2) {
#define X(at) (side < 0 ? (float)(at) : 2.0f * kMiddle - (float)(at))
        for (int i = 0; i < 3; i++) {
            const float row = kLeg[i][0], knee = kLeg[i][1], foot = kLeg[i][2];
            const M3dRib tube[] = { BugRib(X(905), row, 66, 30), BugRib(X(860), row, 70, 30), BugRib(X((860 + knee) / 2), row, 74, 29), BugRib(X(knee + 30), row, 80, 31), BugRib(X(knee), row + 2, 84, 38), BugRib(X(knee - 28), row + 8, 78, 29) };
            M3dSleeve(&m, tube, 6, 10, &kTube);
            const M3dRib shin[] = { BugRib(X(knee - 14), row + 6, 80, 29), BugRib(X(knee * 0.6f + foot * 0.4f), row * 0.6f + kFoot[i] * 0.4f, 50, 25), BugRib(X(knee * 0.2f + foot * 0.8f), row * 0.2f + kFoot[i] * 0.8f, 14, 19), BugRib(X(foot), kFoot[i], -16, 7) };
            M3dSleeve(&m, shin, 4, 8, &kLimb);
            /* Thorns round the knee, and the bristles over the tube. */
            Thorn(&m, X(knee - 6), row - 22, 104, X(knee - 22), row - 40, 134, 11, &kHorn), Thorn(&m, X(knee + 22), row - 20, 100, X(knee + 26), row - 40, 126, 9, &kHorn), Thorn(&m, X(knee - 22), row, 92, X(knee - 54), row - 14, 108, 10, &kHorn);
            Thorn(&m, X(knee + 4), row + 22, 74, X(knee - 4), row + 48, 78, 12, &kHorn);
            for (int k = 0; k < 6; k++) { const float at = knee + 44 + (float)k * (840 - knee) / 6; Thorn(&m, X(at), row - 22, 92, X(at - 3), row - 34, 108, 5, &kLimb); }
        }
        /* The horns that meet over its brow, its jaws, the eyes, and the thorns down its back. */
        const M3dRib horn[] = { BugRib(X(958), 136, 72, 13), BugRib(X(944), 118, 80, 11), BugRib(X(945), 98, 88, 8), BugRib(X(956), 84, 94, 2) }, jaw[] = { BugRib(X(938), 186, 52, 13), BugRib(X(914), 160, 52, 12), BugRib(X(898), 146, 52, 9), BugRib(X(872), 138, 50, 9), BugRib(X(858), 142, 46, 3) };
        const M3dRib eye[] = { BugRib(X(938), 150, 60, 4), BugRib(X(944), 158, 66, 17), BugRib(X(955), 172, 68, 19), BugRib(X(962), 182, 68, 6) };
        M3dSleeve(&m, horn, 4, 7, &kHorn), M3dSleeve(&m, jaw, 5, 7, &kScales), M3dSleeve(&m, eye, 4, 8, &kScales);
        for (int k = 0; k < 9; k++) { const float row = 262 + (float)k * 62, h = k < 6 ? 98.0f : 118.0f; Thorn(&m, X(958), row, h, X(950), row - 6, h + 20, 7, &kHorn); }
        for (int k = 0; k < 3; k++) Thorn(&m, X(908 - k * 5), 236 + (float)k * 40, 60, X(884 - k * 5), 226 + (float)k * 40, 84, 11, &kHorn);
#undef X
    }
    M3dMasonEnd(&m);
}

/* ---- the stone dog of Nobilia ---- */

/* The very model of its square, 0x08, a twelfth as large: plinth, stairs and dog out of the rooms' table (docs/3d-models/stone-dog.md). Its middle line there is 352, and the middle of its plinth row 330. */
void M3dStoneDog(M3dMason *m, float up)
{
    M3dMason own = *m;
    own.up += up;
    const M3dLoan b = M3dBorrow(&own, kCutStoneDog, 352, 330, 0, 12.5f, 176);
    M3dLoanFaces(&b, (M3dSpan){ 300, 268, 404, 392 }, 0);
    m->first = own.first;
}
