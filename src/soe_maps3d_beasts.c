/*
 * 3D maps, the flights: the two beasts (docs/renderer/flight.md, *Landmarks*), the great bug in its tar and the stone dog of Nobilia. Both have a body one can fly
 * round, made to the measure of their rooms' drawing: a point (x, row z, height h) of a room is painted at (x, z - h), so the picture laid back over the body is what
 * one sees in the game. Where the room never shows them, from behind and below, they have their own scales and stone.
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

enum { kDogMiddle = 352, kDogRow = 330 };
#define kDogPer 12.5f

static M3dRib DogRib(float x, float z, float h, float wide, float tall) { return (M3dRib){ { (x - kDogMiddle) / kDogPer, h / kDogPer, (z - kDogRow) / kDogPer }, wide / kDogPer, tall / kDogPer }; }

/* It crouches on a throne, its hind feet on the two walls and its knees up beside its back, leans forward on its straight fore legs and holds its long head
 * low between them, the ears up. Places and heights are dots of its room, 0x08: what lies on row y there is at z - h = y. */
void M3dStoneDog(M3dMason *m, float up)
{
    static const M3dStuff kStone = kMadeOf(kCutStrataTop, 122, 8), kPale = kMadeOf(kCutStrataTop, 184, 8), kDim = kMadeOf(kCutStrataTop, 70, 8), kSocket = kPainted(kBlacks + 1, 90), kBricks = kMadeOf(kCutPink, 104, 14), kSide = kMadeOf(kCutWallNobilia, 74, 14), kTread = kMadeOf(kCutPink, 128, 14);
    M3dMason own = *m;
    own.up += up;
#define X(x) (((float)(x) - kDogMiddle) / kDogPer)
#define Z(z) (((float)(z) - kDogRow) / kDogPer)
#define U(h) ((float)(h) / kDogPer)
#define Limb(rib, sides, of) M3dLimb(&own, rib, (int)(sizeof(rib) / sizeof *(rib)), sides, of)
    /* The seat, the platform before it, the steps up to it. */
    const M3dStep plinth[] = { { 0, -0.4f, NULL }, { 0.12f, U(10), &kSide }, { 0.12f, U(12), &kBricks } };
    M3dStepped(&own, X(302), Z(272), X(402), Z(372), plinth, 3, &kBricks);
    M3dBox(&own, X(318), Z(280), X(386), Z(338), 0, U(26), &kSide, &kBricks);
    for (int i = 0; i < 5; i++) M3dBox(&own, X(337), Z(368), X(367), Z(392.0f - (float)i * 5), -0.4f, U(2.4f * (float)(i + 1)), &kSide, &kTread);
    for (int side = -1; side <= 1; side += 2) {
        const float s = (float)side;
#define S(x) ((float)kDogMiddle + s * (float)(x))
        /* A wall beside it, its top falling to the front, and the block it ends in. */
        const float back = X(S(48)), back_in = X(S(30)), low_out = X(S(50));
        const float a[3] = { back, U(50), Z(276) }, b[3] = { back_in, U(50), Z(276) }, c[3] = { back_in, U(27), Z(360) }, d[3] = { back, U(27), Z(360) }, e[3] = { low_out, U(10), Z(274) }, f[3] = { back_in, U(10), Z(276) }, g[3] = { back_in, U(10), Z(366) }, h[3] = { low_out, U(10), Z(368) };
        const M3dHide bricks = { .other = kBricks }, dark = { .other = kSide };
        M3dHideSided(&own, a, b, c, d, (const float[3]){ 0, 1, 0 }, &bricks), M3dHideSided(&own, a, d, h, e, (const float[3]){ s, 0, 0 }, &dark), M3dHideSided(&own, b, c, g, f, (const float[3]){ -s, 0, 0 }, &dark);
        M3dHideSided(&own, a, b, f, e, (const float[3]){ 0, 0, -1 }, &dark), M3dHideSided(&own, d, c, g, h, (const float[3]){ 0, 0, 1 }, &bricks);
        /* Hind leg: the thigh from the hip up to the knee, the shin down behind it, a foot with three claws on the wall. */
        const M3dRib thigh[] = { DogRib(S(8), 290, 42, 9, 13), DogRib(S(16), 300, 56, 11, 15), DogRib(S(21), 316, 72, 10, 12), DogRib(S(23), 330, 82, 8, 9), DogRib(S(24), 337, 82, 4, 5) };
        const M3dRib shin[] = { DogRib(S(24), 334, 80, 5, 6), DogRib(S(26), 328, 66, 7, 8), DogRib(S(28), 320, 52, 5, 6), DogRib(S(30), 317, 44, 4, 5), DogRib(S(31), 324, 41, 6, 4), DogRib(S(32), 334, 38, 6, 3) };
        Limb(thigh, 10, &kStone), Limb(shin, 8, &kStone);
        for (int i = -1; i <= 1; i++) { const M3dRib claw[] = { DogRib(S(32.0f + (float)i * 4), 332, 38, 2.2f, 2.6f), DogRib(S(33.0f + (float)i * 5), 339, 37, 1.9f, 2.2f), DogRib(S(33.0f + (float)i * 5.5f), 345, 32, 0.4f, 0.5f) }; Limb(claw, 5, &kPale); }
        /* Fore leg: shoulder, elbow, a ring of pale stone round the shin, the paw. */
        const M3dRib fore[] = { DogRib(S(9), 330, 84, 9, 11), DogRib(S(17), 341, 82, 10, 12), DogRib(S(21), 348, 68, 8, 9), DogRib(S(22), 352, 56, 6.5f, 7), DogRib(S(23), 356, 46, 5.5f, 5.5f), DogRib(S(23), 359, 30, 5, 5), DogRib(S(23), 361, 18, 6, 6), DogRib(S(23), 362, 13, 6, 5) };
        const M3dRib ring[] = { DogRib(S(22.8f), 356, 48, 6.6f, 6.6f), DogRib(S(23), 358, 36, 6.4f, 6.4f) }, cuff[] = { DogRib(S(23), 359.4f, 31, 6.8f, 6.8f), DogRib(S(23), 360, 27, 6.8f, 6.8f) }, paw[] = { DogRib(S(23), 356, 16, 5, 4), DogRib(S(23), 364, 17, 8, 5), DogRib(S(23), 370, 15, 8, 3.5f) };
        const M3dHide pale = { .other = kPale };
        Limb(fore, 10, &kStone), M3dSleeve(&own, ring, 2, 10, &pale), M3dSleeve(&own, cuff, 2, 10, &pale), Limb(paw, 8, &kStone);
        for (int i = -1; i <= 1; i++) { const M3dRib claw[] = { DogRib(S(23.0f + (float)i * 5), 366, 16, 2.4f, 2.8f), DogRib(S(23.0f + (float)i * 5.4f), 374, 15.5f, 2, 2.2f), DogRib(S(23.0f + (float)i * 5.6f), 379, 12, 0.4f, 0.4f) }; Limb(claw, 5, &kPale); }
        /* An ear: three faces, pale outside, hollow and dark to the front. */
        const float tip[3] = { X(S(12)), U(117), Z(344) }, in[3] = { X(S(3.5f)), U(97), Z(350) }, out[3] = { X(S(13)), U(92), Z(352) }, rear[3] = { X(S(8)), U(94), Z(340) }, hollow[3] = { X(S(8.4f)), U(97), Z(349) };
        const float front[3] = { 0, 0.2f, 1 }, outer[3] = { s, 0, -0.5f }, inner[3] = { -s, 0, -0.5f };
        const M3dHide pale_ear = { .other = kPale }, dim = { .other = kDim };
        M3dHideSided(&own, tip, in, hollow, tip, front, &dim), M3dHideSided(&own, tip, hollow, out, tip, front, &dim), M3dHideSided(&own, tip, out, rear, tip, outer, &pale_ear), M3dHideSided(&own, tip, rear, in, tip, inner, &pale_ear);
        /* Brow, the eye under it, the cheek. */
        const M3dRib brow[] = { DogRib(S(2), 366, 96, 2, 1.6f), DogRib(S(6), 364.5f, 99, 3, 2.4f), DogRib(S(11), 359, 98, 2.4f, 2.4f), DogRib(S(14), 353, 95, 1, 1) }, eye[] = { DogRib(S(4), 366.5f, 92.5f, 1.4f, 1.6f), DogRib(S(7), 366, 93.5f, 2.4f, 2.2f), DogRib(S(10), 363, 93.5f, 1, 1) };
        Limb(brow, 6, &kPale), Limb(eye, 6, &kSocket);
#undef S
    }
    /* The back, high between the knees; the chest, deep and narrow below; neck and head; the tail round the seat. */
    const M3dRib body[] = { DogRib(352, 282, 34, 8, 10), DogRib(352, 292, 46, 16, 18), DogRib(352, 306, 62, 18, 20), DogRib(352, 320, 74, 18, 19), DogRib(352, 334, 82, 17, 16), DogRib(352, 345, 84, 12, 12) };
    const M3dRib chest[] = { DogRib(352, 336, 80, 15, 12), DogRib(352, 346, 66, 14, 11), DogRib(352, 349, 50, 11, 9), DogRib(352, 347, 36, 7, 7), DogRib(352, 343, 26, 3, 4) };
    const M3dRib head[] = { DogRib(352, 336, 88, 10, 10), DogRib(352, 346, 93, 12, 9), DogRib(352, 355, 94, 12.5f, 8), DogRib(352, 362, 92, 10.5f, 7.4f), DogRib(352, 369, 88.5f, 7.6f, 6.6f), DogRib(352, 377, 84, 6, 5.6f), DogRib(352, 384, 80, 5.4f, 4.6f), DogRib(352, 387, 78, 3.4f, 3) };
    const M3dRib nose[] = { DogRib(352, 381, 85, 2.4f, 1.6f), DogRib(352, 386, 82, 4, 2.6f), DogRib(352, 389.5f, 78.6f, 3, 2.4f), DogRib(352, 391, 77, 1, 1) }, jaw[] = { DogRib(352, 362, 83, 6.4f, 3.4f), DogRib(352, 374, 77.6f, 4.6f, 2.8f), DogRib(352, 383, 74, 3.4f, 2) };
    const M3dRib tail[] = { DogRib(352, 284, 36, 4, 4), DogRib(353, 276, 30, 3.6f, 3.6f), DogRib(359, 271, 20, 3.2f, 3.2f), DogRib(368, 268, 14, 2.8f, 2.8f), DogRib(380, 267, 13, 1, 1) };
    Limb(body, 14, &kStone), Limb(chest, 12, &kDim), Limb(head, 12, &kStone), Limb(nose, 8, &kPale), Limb(jaw, 8, &kDim), Limb(tail, 7, &kStone);
#undef Limb
#undef X
#undef Z
#undef U
    m->first = own.first;
}
