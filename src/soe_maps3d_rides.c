/*
 * 3D maps, rides (docs/renderer/props.md, Rides): the rope lift and the skeleton's ferry as bodies.
 *
 * The game draws each as one sprite from above and from the front at once: a dot (x, z, h) of the thing is painted at the row z - h, as everything in this game is.
 * So its shape is enough: every point of a surface takes the sprite's dot at (x, z - h), and seen from the game's own place the body is the sprite again. Nothing is
 * painted anew. A surface the drawing does not show (behind a post, below the rim) takes the nearest dot of the same part in the same row.
 *
 * One form is a list of parts, and a part is boards, walls, round wood or a flat card; the same list says what stops the light. All measures are the sprites' own dots from
 * the character's origin. A form is built once for each picture of the animation and kept.
 */
#include "soe_maps3d_rides.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_light.h"
#include "soe_maps3d_weather.h"
#include "soe_memory_sprites.h"

enum { kSide = 160, kMost = 4, kForms = 24, kCorners = 20, kPoints = 2400, kMostParts = 24, kMostRods = 16 };
enum { kWhole, kRower, kOars, kSheets };      /* the sprite taken apart: the thing itself, who rows it, his oars */

/* ---- what there is ---- */

typedef enum Shape { kNoRide, kLift, kNorthward, kSouthward } Shape;
/* The two records the animation shows together; dx, row: where the drawing lies from the first of its kind. Oars: from the hand to the tip on the right side, and how high the tip
 * is above the ground; the left one is its mirror image. */
typedef struct Kind { uint32_t body, shadow; Shape shape; int8_t dx, row, hand_x, hand_row, tip_x, tip_row, tip_high; } Kind;
static const Kind kKinds[] = {
    { 0, 0, kNoRide, 0, 0, 0, 0, 0, 0, 0 },
    { 0xD023C5, 0, kLift, 0, 0, 0, 0, 0, 0, 0 }, { 0xD02439, 0, kLift, 0, 0, 0, 0, 0, 0, 0 },
    /* At rest: the skull looks ahead, turns; the gangway comes out in three steps. */
#define NORTH(body, down) { body, down ? 0 : 0xD027CE, kNorthward, 0, down, 17, -31 + down, 54, -31 + down, 12 }
    NORTH(0xD027E3, 0), NORTH(0xD02861, 0), NORTH(0xD028E9, 0), NORTH(0xD0297B, 0), NORTH(0xD02A03, 0),
    NORTH(0xD024C7, 20), NORTH(0xD02554, 20), NORTH(0xD025EB, 20), NORTH(0xD0268C, 20), NORTH(0xD02723, 20),
#undef NORTH
#define SOUTH(body, hull) { body, hull, kSouthward, 0, 0, 16, 5, 53, 5, 12 }
    SOUTH(0xD02B04, 0xD02A9F), SOUTH(0xD02B64, 0xD02A9F), SOUTH(0xD02C3D, 0xD02BC4), SOUTH(0xD02D0C, 0xD02C9D), SOUTH(0xD02D0C, 0xD02D6C),
#undef SOUTH
    /* Rowing: the oars back, across, forward. */
    { 0xD02E04, 0xD02DEF, kNorthward, 1, -3, 19, -45, 45, -14, 1 }, { 0xD02EA5, 0xD02DEF, kNorthward, 1, -3, 17, -33, 54, -33, 9 }, { 0xD02F23, 0xD02DEF, kNorthward, 1, -3, 15, -25, 49, -61, 1 },
    { 0xD0302E, 0xD02FC9, kSouthward, 0, 9, 13, 26, 42, -4, 1 }, { 0xD030E4, 0xD03084, kSouthward, 0, 9, 16, 15, 54, 15, 9 }, { 0xD0319A, 0xD03144, kSouthward, 0, 9, 14, 5, 44, 34, 1 },
};

enum { kLeans = 20 };            /* of them: rowing north, the oars forward */

int M3dRideOf(uint32_t body, uint32_t shadow)
{
    for (int i = 1; i < (int)(sizeof kKinds / sizeof *kKinds); i++) if (kKinds[i].body == body && (!kKinds[i].shadow || kKinds[i].shadow == shadow)) return i;
    return 0;
}

/* ---- the forms ---- */

typedef struct Corner { float x, z; } Corner;
typedef struct Point3 { float x, y, z; } Point3;
/* A part takes its dots from this box of a sheet; cut: where the sheet has none, there is nothing. */
typedef struct Part { uint8_t sheet, cut; int8_t x0, y0, x1, y1; int first, count; } Part;
typedef struct Rod { Point3 a, b; float r; } Rod;
/* Convex, seen from above, from `low` to `high`; of a hull `in` is what is hollow, from the boards up. */
typedef struct Mass { int corners; Corner out[kCorners], in[kCorners]; float low, high, floor; int hollow; } Mass;
typedef struct Form {
    int kind;
    uint8_t palette;
    uint8_t dot[kSheets][kSide * kSide];
    Point3 point[kPoints];
    int points, parts, rods;
    Part part[kMostParts];
    Rod rod[kMostRods];
    Mass mass;
    float boards, reach, middle_y, middle_z;      /* reach: of a ball round the whole of it */
    Corner gang[2];              /* a gangway: its near and its far end, z of the two edges in the other pair */
    float gang_z[2], gang_high[2];
    float back, keel;            /* a boat: how far behind its origin it leaves the sand; 0: none. How wide it lies in it */
} Form;
static Form s_form[kForms];
static unsigned s_used[kForms], s_clock;

enum { kMid = kSide / 2 };       /* the origin in a sheet */
static uint8_t *At(Form *f, int sheet, int x, int y) { return x < -kMid || y < -kMid || x >= kMid || y >= kMid ? NULL : &f->dot[sheet][(y + kMid) * kSide + x + kMid]; }

static void Put(Form *f, Point3 a, Point3 b, Point3 c)
{
    if (f->points + 3 > kPoints) return;
    f->point[f->points++] = a, f->point[f->points++] = b, f->point[f->points++] = c;
    f->part[f->parts - 1].count += 3;
}
static void Four(Form *f, Point3 a, Point3 b, Point3 c, Point3 d) { Put(f, a, b, c), Put(f, a, c, d); }

static void Begin(Form *f, int sheet, int cut, int x0, int y0, int x1, int y1)
{
    if (f->parts < kMostParts) f->parts++;
    f->part[f->parts - 1] = (Part){ (uint8_t)sheet, (uint8_t)cut, (int8_t)x0, (int8_t)y0, (int8_t)x1, (int8_t)y1, f->points, 0 };
}

static void Band(Form *f, const Corner *a, float high, const Corner *b, float low, int n)
{
    for (int i = 0; i < n; i++) {
        const int k = (i + 1) % n;
        Four(f, (Point3){ a[i].x, high, a[i].z }, (Point3){ a[k].x, high, a[k].z }, (Point3){ b[k].x, low, b[k].z }, (Point3){ b[i].x, low, b[i].z });
    }
}
static void Lid(Form *f, const Corner *a, float high, int n)
{
    for (int i = 1; i + 1 < n; i++) Put(f, (Point3){ a[0].x, high, a[0].z }, (Point3){ a[i].x, high, a[i].z }, (Point3){ a[i + 1].x, high, a[i + 1].z });
}

/* Round wood from a to b, and what it takes of the light. */
static void Wood(Form *f, Point3 a, Point3 b, float r)
{
    enum { kFine = 16 };
    const int kRound = r > 3 ? kFine : 8;
    const float ex = b.x - a.x, ey = b.y - a.y, ez = b.z - a.z, len = sqrtf(ex * ex + ey * ey + ez * ez), dx = ex / len, dy = ey / len, dz = ez / len;
    /* Two ways across it: u is level, v the other one. */
    const float flat = sqrtf(dx * dx + dz * dz), ux = flat > 0.1f ? dz / flat : 1, uz = flat > 0.1f ? -dx / flat : 0;
    const float vx = dy * uz, vy = dz * ux - dx * uz, vz = -dy * ux;
    Point3 p[kFine + 1], q[kFine + 1];
    for (int i = 0; i <= kRound; i++) {
        const float t = 6.2831853f * (float)i / (float)kRound + 0.3927f, c = r * cosf(t), s = r * sinf(t);
        p[i] = (Point3){ a.x + c * ux + s * vx, a.y + s * vy, a.z + c * uz + s * vz }, q[i] = (Point3){ p[i].x + ex, p[i].y + ey, p[i].z + ez };
    }
    for (int i = 0; i < kRound; i++) Four(f, p[i], p[i + 1], q[i + 1], q[i]), Put(f, a, p[i], p[i + 1]), Put(f, b, q[i], q[i + 1]);
    if (f->rods < kMostRods) f->rod[f->rods++] = (Rod){ a, b, r };
}

/* ---- the lift: round boards, two posts, a beam with its braces, the wheel that runs on the rope ---- */

static void Lift(Form *f)
{
    enum { kAround = 20 };
    const float c = 1, high = 4, stands = 1.0f;           /* the middle of the drawing; the boards' thickness; the row of the posts */
    Corner deck[kAround];
    for (int i = 0; i < kAround; i++) { const float t = 6.2831853f * ((float)i + 0.5f) / kAround; deck[i] = (Corner){ c + 32 * cosf(t), stands + 14 * sinf(t) }; }
    Begin(f, kWhole, 0, -31, -17, 32, 13), Lid(f, deck, high, kAround), Band(f, deck, high, deck, 0, kAround);
    for (int side = -1; side <= 1; side += 2) {
        const float x = c + 28.5f * (float)side;
        const int x0 = side < 0 ? -30 : 27;
        Begin(f, kWhole, 0, x0, -55, x0 + 4, -4), Wood(f, (Point3){ x, high, stands }, (Point3){ x, 58, stands }, 2.6f);
        Begin(f, kWhole, 0, side < 0 ? -28 : 13, -57, side < 0 ? -12 : 29, -40), Wood(f, (Point3){ c + 15.5f * (float)side, 59, stands + 3 }, (Point3){ c + 27.5f * (float)side, 43.5f, stands + 3 }, 2.2f);
    }
    Begin(f, kWhole, 0, -31, -61, 32, -55), Wood(f, (Point3){ -31, 58.5f, stands }, (Point3){ 33, 58.5f, stands }, 2.6f);
    Begin(f, kWhole, 0, -4, -54, 5, -51), Wood(f, (Point3){ c, 54, stands - 1 }, (Point3){ c, 54, stands + 1 }, 4);
    for (int side = -1; side <= 1; side += 2) {
        const float x = c + 5.0f * (float)side;
        Begin(f, kWhole, 0, side < 0 ? -5 : 5, -72, side < 0 ? -4 : 6, -61), Wood(f, (Point3){ x, 60, stands }, (Point3){ x, 72.5f, stands }, 1);
    }
    /* The wheel stands along the rope, and one sees its flat side. */
    Begin(f, kWhole, 0, -5, -77, 6, -66), Wood(f, (Point3){ c, 72.5f, stands - 1.5f }, (Point3){ c, 72.5f, stands + 1.5f }, 6);
    f->mass = (Mass){ .corners = kAround, .low = 0, .high = high };
    memcpy(f->mass.out, deck, sizeof deck);
    f->boards = high, f->reach = 52, f->middle_y = 38, f->middle_z = stands;
}

/* ---- the ferry: a hull, one can look into it, its gunwale, the gangway, the skeleton and his two oars ---- */

static int Bones(uint8_t dot) { const int i = dot & 15; return dot && ((i >= 1 && i <= 3) || i == 5 || i == 6 || i == 12); }

/* How far a dot lies from an oar's middle; along: 0 at the hand, 1 at the tip. */
static float FromOar(const Kind *k, float x, float y, float *along)
{
    const float px = fabsf(x) - k->hand_x, py = y - k->hand_row, ex = (float)(k->tip_x - k->hand_x), ey = (float)(k->tip_row - k->hand_row), t = M3dClamp((px * ex + py * ey) / (ex * ex + ey * ey), 0, 1);
    const float ox = px - t * ex, oy = py - t * ey;
    *along = t;
    return sqrtf(ox * ox + oy * oy);
}

/* The skeleton and the oars are painted into the hull's own picture where the bow points north: he goes by the colours only bones have and by their outline, the oars by where they are.
 * What they cover of the hull another picture of it shows, the one where he leans back and his skull leaves the bow free (`other`); or it is as it is a few boards further down. */
static void TakeApart(Form *f, const Kind *k, const Form *other)
{
    uint8_t *const whole = f->dot[kWhole], *const rower = f->dot[kRower], *const oars = f->dot[kOars];
    static uint8_t is[kSide * kSide];
    enum { kIn = 23 };           /* no bone lies further from the middle; the gangway has their colours */
    memset(is, 0, sizeof is);
    for (int y = 0; y < kSide; y++) for (int x = 0; x < kSide; x++) if (abs(x - kMid - k->dx) <= kIn && Bones(rower[y * kSide + x])) is[y * kSide + x] = 1;
    for (int round = 0; round < 3; round++) for (int y = 1; y < kSide - 1; y++) for (int x = 1; x < kSide - 1; x++) {
        const int i = y * kSide + x, ink = rower[i] & 15;
        if (!rower[i] || is[i] || ink != (round < 2 ? 4 : 15)) continue;
        int rim = 0;             /* the gunwale has the shade of the skull's edge, and between lighter ones */
        for (int q = 0; q < 9 && round < 2; q++) { const int by = rower[i + (q / 3 - 1) * kSide + q % 3 - 1] & 15; rim |= by >= 7 && by <= 9; }
        for (int q = 0; q < 9 && !rim; q++) { const int by = is[i + (q / 3 - 1) * kSide + q % 3 - 1]; if (by == 1) { is[i] = round == 2 ? 2 : 1; break; } }
    }
    for (int y = 0; y < kSide; y++) for (int x = 0; x < kSide; x++) {
        const int i = y * kSide + x;
        if (!rower[i] || is[i]) continue;
        float along;
        const float off = FromOar(k, (float)(x - kMid - k->dx) + 0.5f, (float)(y - kMid) + 0.5f, &along);
        if (off < (along > 0.62f ? 4.2f : 1.9f) && along > 0.02f) oars[i] = rower[i];
        else if (k->shape == kNorthward) whole[i] = rower[i];
        rower[i] = 0;
    }
    /* Only the hull has no holes: where they were, the next board below. */
    if (k->shape != kNorthward) return;
    if (other) {
        const int dx = kKinds[kLeans].dx - k->dx, dy = kKinds[kLeans].row - k->row;
        for (int y = 0; y < kSide; y++) for (int x = kMid + k->dx - 24; x < kMid + k->dx + 24; x++) {
            const int i = y * kSide + x, ox = x + dx, oy = y + dy;
            if (!whole[i] && ox >= 0 && oy >= 0 && ox < kSide && oy < kSide) whole[i] = other->dot[kWhole][oy * kSide + ox];
        }
    }
    for (int x = kMid + k->dx - 24; x < kMid + k->dx + 24; x++) {
        int last = 0;
        for (int y = kMid + k->row + 7; y >= 0; y--) { const int i = y * kSide + x; if (whole[i]) last = whole[i]; else if (rower[i] || oars[i]) whole[i] = (uint8_t)last; }
    }
}

/* `by` further in, on every side. */
static void Inward(const Corner *a, Corner *b, int n, float by)
{
    for (int i = 0; i < n; i++) {
        const Corner p = a[(i + n - 1) % n], q = a[i], r = a[(i + 1) % n];
        const float ax = q.x - p.x, az = q.z - p.z, bx = r.x - q.x, bz = r.z - q.z, al = sqrtf(ax * ax + az * az), bl = sqrtf(bx * bx + bz * bz);
        /* The corners go round so that the inside is at the right: (-z, x). */
        const float nx = -az / al - bz / bl, nz = ax / al + bx / bl, less = fmaxf(0.5f * (nx * nx + nz * nz), 0.4f);
        b[i] = (Corner){ q.x + nx * by / less, q.z + nz * by / less };
    }
}

static void Ferry(Form *f, const Kind *k)
{
    /* The gunwale's outer edge on the right side, from the stern to the bow: as painted, so at the height of the gunwale. */
    static const Corner kNorth[] = { { 24, 11 }, { 24, -32 }, { 22, -37 }, { 19, -41.5f }, { 14, -47 }, { 9, -52 }, { 4, -55.5f } };
    static const Corner kSouth[] = { { 24, -21 }, { 24, 28 }, { 22, 31 }, { 19, 36 }, { 15, 41.5f }, { 11, 45 }, { 6, 48 }, { 1.5f, 49.5f } };
    const float high = 13, boards = 4, rim = 3.5f, x = k->dx, down = k->row + high;
    const int north = k->shape == kNorthward, n = north ? (int)(sizeof kNorth / sizeof *kNorth) : (int)(sizeof kSouth / sizeof *kSouth), all = 2 * n;
    const Corner *side = north ? kNorth : kSouth;
    Corner out[kCorners], in[kCorners], low[kCorners];
    for (int i = 0; i < n; i++) {
        /* Always the same way round. */
        const int a = north ? n - 1 - i : i, b = north ? n + i : all - 1 - i;
        out[a] = (Corner){ x + side[i].x, side[i].z + down }, out[b] = (Corner){ x - side[i].x, side[i].z + down };
    }
    Inward(out, in, all, rim);
    for (int i = 0; i < all; i++) low[i] = (Corner){ x + (out[i].x - x) * (north ? 0.77f : 0.88f), out[i].z };
    const int top = k->row + (north ? -59 : -21), end = k->row + (north ? 20 : 62), stern = k->row + (north ? 11 : -21);
    Begin(f, kWhole, 0, k->dx - 24, north ? stern - 4 : top, k->dx + 23, end), Band(f, out, high, low, 0, all);
    Begin(f, kWhole, 0, k->dx - 24, top, k->dx + 23, north ? stern : end), Band(f, out, high, in, high, all);
    Begin(f, kWhole, 0, k->dx - 20, top + 3, k->dx + 19, north ? stern - 4 : end), Band(f, in, high, in, boards, all), Lid(f, in, boards, all);
    f->mass = (Mass){ .corners = all, .low = 0, .high = high, .floor = boards, .hollow = 1 };
    memcpy(f->mass.out, out, sizeof out), memcpy(f->mass.in, in, sizeof in);
    f->boards = boards;

    /* He sits on his bench, flat as all people are. */
    const float sits = north ? boards : 8, z = k->row + (north ? -13 + boards : 35 + sits);
    Begin(f, kRower, 1, -kMid, -kMid, kMid - 1, kMid - 1);
    Four(f, (Point3){ x - 23, sits, z }, (Point3){ x + 23, sits, z }, (Point3){ x + 23, 62, z }, (Point3){ x - 23, 62, z });
    f->rod[f->rods++] = (Rod){ { x, sits + 4, z }, { x, sits + 24, z }, 5 }, f->rod[f->rods++] = (Rod){ { x, sits + 34, z }, { x, sits + 35, z }, 7 };

    /* An oar rests on the gunwale. The blade is as broad as it is painted. */
    const float lies = high + 1, sinks = (k->tip_high - lies) / (float)(k->tip_x - 24), hand = lies - sinks * (float)(24 - k->hand_x);
    const float ex = (float)(k->tip_x - k->hand_x), ey = (float)(k->tip_row - k->hand_row), len = sqrtf(ex * ex + ey * ey), ox = -ey / len * 4.5f, oy = ex / len * 4.5f;
    for (int s = -1; s <= 1; s += 2) {
        const float q = (float)s;
        Begin(f, kOars, 1, -kMid, -kMid, kMid - 1, kMid - 1);
#define OAR(px, py, h) (Point3){ x + q * (px), h, (py) + (h) }
        Four(f, OAR(k->hand_x + ox, k->hand_row + oy, hand), OAR(k->tip_x + ox, k->tip_row + oy, k->tip_high), OAR(k->tip_x - ox, k->tip_row - oy, k->tip_high), OAR(k->hand_x - ox, k->hand_row - oy, hand));
        const Point3 a = OAR(k->hand_x, k->hand_row, hand), b = OAR(k->tip_x, k->tip_row, k->tip_high), m = { a.x + (b.x - a.x) * 0.7f, a.y + (b.y - a.y) * 0.7f, a.z + (b.z - a.z) * 0.7f };
#undef OAR
        f->rod[f->rods++] = (Rod){ a, m, 0.9f }, f->rod[f->rods++] = (Rod){ m, b, 1.8f };
    }

    /* The gangway, as far as it is out: from the gunwale down to the ground on the right. */
    const int from = north ? 24 : 24, to = north ? 53 : 45;
    int far = 0;
    for (int gx = from; gx <= to; gx++) { const uint8_t *d = At(f, kWhole, gx + k->dx, k->row + (gx - from) / 2); if (d && *d) far = gx; }
    if (far > from + 3) {
        const float row0 = k->row + (north ? -17 : -15), slope = north ? 10.0f / 29 : 10.0f / 21, h0 = 11.5f, h1 = h0 - slope * (float)(far + 1 - from), z0 = row0 + h0, z1 = z0 + 25;
        Begin(f, kWhole, 1, k->dx + from, -kMid, k->dx + to, kMid - 1);
        Four(f, (Point3){ x + from, h0, z0 }, (Point3){ x + far + 1, h1, z0 }, (Point3){ x + far + 1, h1, z1 }, (Point3){ x + from, h0, z1 });
        for (int i = 0; i < 4; i++) {
            const float part = ((float)i + 0.5f) / 4, gx = x + from + part * (float)(far + 1 - from), h = h0 + (h1 - h0) * part - 2;
            f->rod[f->rods++] = (Rod){ { gx, h, z0 + 3 }, { gx, h, z1 - 3 }, (float)(far + 1 - from) / 9 };
        }
        f->gang[0] = (Corner){ x + from - 3, z0 }, f->gang[1] = (Corner){ x + far + 1, z1 }, f->gang_high[0] = h0, f->gang_high[1] = h1;
    }
    f->middle_z = (out[0].z + out[all / 2].z) / 2, f->middle_y = 18, f->reach = 68;
    f->back = north ? 11 + down : -21 + down, f->keel = 18;
}

static void Read(Form *f, const Kind *k)
{
    static uint8_t dot[kSoeSpriteSide * kSoeSpriteSide];
    for (int which = 0; which < 2; which++) {
        const uint32_t sprite = which ? k->shadow : k->body;
        uint8_t *to = f->dot[!which && k->shape != kLift ? kRower : kWhole];
        int x, y, w, h;
        if (!sprite || !SoeSpriteDots(sprite, f->palette, dot, &x, &y, &w, &h)) continue;
        for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) {
            const int px = x + c + kMid, py = y + r + kMid;
            if (dot[r * w + c] && px >= 0 && py >= 0 && px < kSide && py < kSide) to[py * kSide + px] = dot[r * w + c];
        }
    }
}

static const Form *FormOf(int kind, uint8_t palette)
{
    int old = 0;
    s_clock++;
    for (int i = 0; i < kForms; i++) {
        if (s_form[i].kind == kind && s_form[i].palette == palette) { s_used[i] = s_clock; return &s_form[i]; }
        if (s_used[i] < s_used[old]) old = i;
    }
    const Kind *k = &kKinds[kind];
    Form *f = &s_form[old];
    memset(f, 0, sizeof *f);
    f->kind = kind, f->palette = palette, s_used[old] = s_clock;
    Read(f, k);
    if (k->shape == kLift) { Lift(f); return f; }
    static Form lean;
    if (k->shape == kNorthward && (lean.kind != kLeans || lean.palette != palette)) memset(&lean, 0, sizeof lean), lean.kind = kLeans, lean.palette = palette, Read(&lean, &kKinds[kLeans]), TakeApart(&lean, &kKinds[kLeans], NULL);
    TakeApart(f, k, k->shape == kNorthward ? &lean : NULL), Ferry(f, k);
    return f;
}

/* ---- the frame's ---- */

static struct { M3dRide of; const Form *form; } s_ride[kMost];
static int s_rides, s_shown;

void M3dRidesBegin(void) { s_rides = s_shown = 0; }

void M3dRideSeen(const M3dRide *r)
{
    const int kind = M3dRideOf(r->body, r->shadow);
    if (!kind || s_rides >= kMost) return;
    s_ride[s_rides].of = *r, s_ride[s_rides++].form = FormOf(kind, r->palette), s_shown |= r->shown;
}

float M3dRideLevel(const M3dWorld *w, int x, int row, float floor)
{
    const M3dRough *up = NULL, *down = NULL;      /* the points of its way next to that row */
    int next = 0;
    for (const M3dRough *l; (l = M3dRoughOf(w->room, &next));) {
        if (l->kind != kRoughRide || x < l->x0 || x >= l->x1) continue;
        if (l->y0 <= row && (!up || l->y0 > up->y0)) up = l;
        if (l->y0 >= row && (!down || l->y0 < down->y0)) down = l;
    }
    if (!up || !down) return floor;
    return up == down ? up->v : (float)down->v + (float)(up->v - down->v) * (float)(down->y0 - row) / (float)(down->y0 - up->y0);
}

int M3dRideHangsOn(int x, int y0, int y1, float *plane)
{
    enum { kWheel = 78, kNear = 40, kAside = 2 };      /* its wheel lies so far above its boards; the ropes end round it */
    for (int i = 0; i < s_rides; i++) {
        const M3dRide *r = &s_ride[i].of;
        const float wheel = r->row - kWheel;
        if (kKinds[s_ride[i].form->kind].shape != kLift || fabsf((float)x - r->x) > kAside || (float)y0 > wheel - kNear || fabsf((float)y1 - wheel) > kNear) continue;
        *plane = r->row + r->level;
        return 1;
    }
    return 0;
}

static int Inside(const Corner *a, int n, float x, float z, float by)
{
    for (int i = 0; i < n; i++) {
        const Corner p = a[i], q = a[(i + 1) % n];
        const float ex = q.x - p.x, ez = q.z - p.z;
        if ((-ez * (x - p.x) + ex * (z - p.z)) < by * sqrtf(ex * ex + ez * ez)) return 0;
    }
    return 1;
}

int M3dRideCarries(float x, float row, float *level, float *boards)
{
    for (int i = 0; i < s_rides; i++) {
        const Form *f = s_ride[i].form;
        const float px = x - s_ride[i].of.x, dy = row - s_ride[i].of.row;
        *level = s_ride[i].of.level, *boards = f->boards;
        if (Inside(f->mass.hollow ? f->mass.in : f->mass.out, f->mass.corners, px, dy + f->boards, -1)) return 1;
        if (f->gang[1].x <= f->gang[0].x || px < f->gang[0].x || px > f->gang[1].x) continue;
        *boards = f->gang_high[0] + (f->gang_high[1] - f->gang_high[0]) * (px - f->gang[0].x) / (f->gang[1].x - f->gang[0].x);
        if (dy + *boards >= f->gang[0].z && dy + *boards <= f->gang[1].z) return 1;
    }
    return 0;
}

/* ---- drawing ---- */

typedef struct Canvas { const M3dCamera *c; const uint32_t *colour; uint32_t mark; uint32_t *px; float *depth; uint8_t *is; int id, w, h; } Canvas;

static int DotOf(const uint8_t *sheet, const Part *p, int x, int y)
{
    x = x < p->x0 ? p->x0 : x > p->x1 ? p->x1 : x, y = y < p->y0 ? p->y0 : y > p->y1 ? p->y1 : y;
    const uint8_t *row = sheet + (y + kMid) * kSide + kMid;
    if (row[x] || p->cut) return row[x];
    for (int far = 1; far <= p->x1 - p->x0; far++) {
        if (x - far >= p->x0 && row[x - far]) return row[x - far];
        if (x + far <= p->x1 && row[x + far]) return row[x + far];
    }
    /* A row without any: the nearest row that has some. */
    for (int far = 1; far <= p->y1 - p->y0; far++) for (int s = -1; s <= 1; s += 2) { const int v = y + s * far; if (v >= p->y0 && v <= p->y1 && row[s * far * kSide + x]) return row[s * far * kSide + x]; }
    return 0;
}

/* A bush or a stone of the room that stands where the ride is: it lies over them, as in the game, and none looks out of its boards. From the dot's depth back to its place (soe_maps3d_light.c, Places). */
static int Under(const Canvas *v, const Form *f, const M3dRide *r, int px, int py, float depth)
{
    enum { kLow = 24, kBrim = 7 };      /* as high as a bush; so far before the edge its foot may be */
    const M3dCamera *c = v->c;
    const float s = depth / (c->scale * c->distance), x = c->x + ((float)px + 0.5f - c->half_w) * s, q = c->z + ((float)py + 0.5f - c->half_h) * s, sum = c->distance - depth + c->z + 2 * c->level;
    return (sum - q) / 2 < r->level + kLow && Inside(f->mass.out, f->mass.corners, x - r->x, (sum + q) / 2 - r->row - r->level, -kBrim);
}

static void Triangle(const Canvas *v, const Form *f, const M3dRide *r, const Part *p, const Point3 *a)
{
    float x[3], y[3], d[3];
    for (int i = 0; i < 3; i++) M3dProject(v->c, r->x + a[i].x, r->level + a[i].y, r->row + r->line + r->level + a[i].z, &x[i], &y[i], &d[i]);
    const float ex1 = x[1] - x[0], ey1 = y[1] - y[0], ex2 = x[2] - x[0], ey2 = y[2] - y[0], area = ex1 * ey2 - ex2 * ey1;
    if (fabsf(area) < 1e-3f || d[0] < 1 || d[1] < 1 || d[2] < 1) return;
    const float inv = 1 / area;
    const int xa = M3dCeil(fmaxf(0, fminf(x[0], fminf(x[1], x[2])) - 0.5f)), xb = M3dFloor(fminf((float)v->w - 1, fmaxf(x[0], fmaxf(x[1], x[2])) - 0.5f));
    const int ya = M3dCeil(fmaxf(0, fminf(y[0], fminf(y[1], y[2])) - 0.5f)), yb = M3dFloor(fminf((float)v->h - 1, fmaxf(y[0], fmaxf(y[1], y[2])) - 0.5f));
    const uint8_t *sheet = f->dot[p->sheet];
    /* How b1, b2 and b0 change along a row: where one of them is below 0 the triangle is not. Most are long splinters, and their boxes nearly empty. */
    const float step[3] = { ey2 * inv, -ey1 * inv, (ey1 - ey2) * inv };
    for (int py = ya; py <= yb; py++) {
      const float gy = (float)py + 0.5f - y[0], at[3] = { -ex2 * gy * inv, ex1 * gy * inv, 1 + (ex2 - ex1) * gy * inv };
      float from = (float)xa, to = (float)xb;
      for (int k = 0; k < 3; k++) {
          if (fabsf(step[k]) < 1e-7f) continue;
          const float zero = -at[k] / step[k] + x[0] - 0.5f;
          if (step[k] > 0) from = fmaxf(from, zero - 1); else to = fminf(to, zero + 1);
      }
      for (int px = M3dCeil(from); px <= M3dFloor(to); px++) {
        const float fx = (float)px + 0.5f - x[0], fy = (float)py + 0.5f - y[0], b1 = (fx * ey2 - ex2 * fy) * inv, b2 = (ex1 * fy - fx * ey1) * inv, b0 = 1 - b1 - b2;
        if (b0 < -1e-4f || b1 < -1e-4f || b2 < -1e-4f) continue;
        const float deep = b0 * d[0] + b1 * d[1] + b2 * d[2];
        const size_t o = (size_t)py * (size_t)v->w + (size_t)px;
        if (deep >= v->depth[o] && !(v->is[o] == kM3dRoom && M3dIsBody(v->px[o]) && Under(v, f, r, px, py, v->depth[o]))) continue;
        const float u = b0 * a[0].x + b1 * a[1].x + b2 * a[2].x, t = b0 * (a[0].z - a[0].y) + b1 * (a[1].z - a[1].y) + b2 * (a[2].z - a[2].y);
        const int dot = DotOf(sheet, p, (int)floorf(u + 1e-3f), (int)floorf(t + 1e-3f));
        if (!dot) continue;
        uint32_t c = v->colour[dot];
        if (v->mark) c = ((c >> 1) & 0x7F7F7F) + ((v->mark >> 1) & 0x7F7F7F);
        v->px[o] = (c & 0xFFFFFF) | (uint32_t)kM3dIsThing << 24, v->depth[o] = deep, v->is[o] = (uint8_t)v->id;
      }
    }
}

void M3dRidesDraw(const M3dCamera *c, const uint32_t colour[2][256], uint32_t mark, uint32_t *px, float *depth, uint8_t *is, int id, int w, int h)
{
    for (int i = 0; i < s_rides; i++) {
        const M3dRide *r = &s_ride[i].of;
        const Form *f = s_ride[i].form;
        if (!r->shown) continue;
        const Canvas v = { c, colour[r->grey], mark, px, depth, is, id, w, h };
        for (int p = 0; p < f->parts; p++) for (int k = 0; k < f->part[p].count; k += 3) Triangle(&v, f, r, &f->part[p], &f->point[f->part[p].first + k]);
    }
}

/* ---- in the way of light ---- */

int M3dRidesAny(void) { return s_shown; }

#define kSoft 0.03f                 /* how blurred an edge is for each pixel of the way */

/* So much of a ray lies in it: from where to where along the way, 0 if it passes by. */
static float Through(const Corner *a, int n, float low, float high, const float p[3], const float d[3], float from, float to)
{
#define CUT(at, by) do { const float at_ = (at), by_ = (by); if (fabsf(by_) < 1e-6f) { if (at_ < 0) return 0; } else if (by_ > 0) from = fmaxf(from, -at_ / by_); else to = fminf(to, -at_ / by_); } while (0)
    CUT(p[1] - low, d[1]);
    CUT(high - p[1], -d[1]);
    for (int i = 0; i < n && to > from; i++) {
        const Corner q = a[i], e = { a[(i + 1) % n].x - q.x, a[(i + 1) % n].z - q.z };
        CUT(-e.z * (p[0] - q.x) + e.x * (p[2] - q.z), -e.z * d[0] + e.x * d[2]);
    }
#undef CUT
    return fmaxf(0, to - from);
}

/* The sun comes from one side everywhere. Along it every part of a ride falls on the plane of its feet as a strip; in a grid laid over that plane each cell knows which parts can reach it, and a place asks
 * only for those of its cell, nearly always none. Bit k: rod k; kHull: what is convex. */
enum { kGrid = 64, kHull = 1 << 30 };
static struct { int kind; float x, z, cell; uint32_t part[kGrid * kGrid]; } s_cast[kMost];
static struct { float x, y, z; } s_aim;

static void Cast(int i)
{
    const Form *f = s_ride[i].form;
    const float lean_x = s_aim.x / s_aim.y, lean_z = s_aim.z / s_aim.y, kDeepest = 70;      /* so far below it a river may lie */
    float x0 = 1e9f, z0 = 1e9f, x1 = -1e9f, z1 = -1e9f, hull[4] = { 1e9f, 1e9f, -1e9f, -1e9f };
    for (int k = 0; k < 2 * f->mass.corners; k++) {
        const Corner *c = &f->mass.out[k / 2];
        const float h = k & 1 ? f->mass.high : f->mass.low, x = c->x - lean_x * h, z = c->z - lean_z * h;
        hull[0] = fminf(hull[0], x), hull[1] = fminf(hull[1], z), hull[2] = fmaxf(hull[2], x), hull[3] = fmaxf(hull[3], z);
    }
    x0 = hull[0], z0 = hull[1], x1 = hull[2], z1 = hull[3];
    struct { float x, z, ex, ez, wide; } strip[kMostRods];
    for (int k = 0; k < f->rods; k++) {
        const Rod *q = &f->rod[k];
        const float ax = q->a.x - lean_x * q->a.y, az = q->a.z - lean_z * q->a.y, bx = q->b.x - lean_x * q->b.y, bz = q->b.z - lean_z * q->b.y;
        const float wide = (q->r + 0.7f + kSoft * (fmaxf(q->a.y, q->b.y) + kDeepest) / s_aim.y) / s_aim.y;      /* as wide as it gets, and slanting */
        strip[k].x = ax, strip[k].z = az, strip[k].ex = bx - ax, strip[k].ez = bz - az, strip[k].wide = wide;
        x0 = fminf(x0, fminf(ax, bx) - wide), x1 = fmaxf(x1, fmaxf(ax, bx) + wide), z0 = fminf(z0, fminf(az, bz) - wide), z1 = fmaxf(z1, fmaxf(az, bz) + wide);
    }
    const float cell = fmaxf(x1 - x0, z1 - z0) / (kGrid - 1), half = cell * 0.71f;
    s_cast[i].kind = f->kind, s_cast[i].x = x0, s_cast[i].z = z0, s_cast[i].cell = cell;
    for (int n = 0; n < kGrid * kGrid; n++) {
        const float x = x0 + ((float)(n % kGrid) + 0.5f) * cell, z = z0 + ((float)(n / kGrid) + 0.5f) * cell;
        uint32_t part = x > hull[0] - cell && x < hull[2] + cell && z > hull[1] - cell && z < hull[3] + cell ? kHull : 0;
        for (int k = 0; k < f->rods; k++) {
            const float dx = x - strip[k].x, dz = z - strip[k].z, ex = strip[k].ex, ez = strip[k].ez, at = M3dClamp((dx * ex + dz * ez) / fmaxf(ex * ex + ez * ez, 1e-3f), 0, 1);
            const float ox = dx - at * ex, oz = dz - at * ez, wide = strip[k].wide + half;
            if (ox * ox + oz * oz < wide * wide) part |= 1u << k;
        }
        s_cast[i].part[n] = part;
    }
}

void M3dRidesAim(float dx, float dy, float dz)
{
    const float kLow = 0.25f;                      /* a sun lower than this throws them too far for a grid */
    const int same = s_aim.x == dx && s_aim.y == dy && s_aim.z == dz;
    s_aim.x = dx, s_aim.y = dy, s_aim.z = dz;
    for (int i = 0; i < kMost; i++) {
        if (i >= s_rides || dy < kLow || !s_ride[i].of.shown) s_cast[i].kind = 0;
        else if (!same || s_cast[i].kind != s_ride[i].form->kind) Cast(i);
    }
}

int M3dRidesShade(float x0, float z0, float x1, float z1)
{
    for (int i = 0; i < s_rides; i++) {
        const M3dRide *r = &s_ride[i].of;
        if (!r->shown) continue;
        if (!s_cast[i].kind) return 1;
        const float x = s_cast[i].x + r->x - s_aim.x / s_aim.y * r->level, z = s_cast[i].z + r->row + r->level - s_aim.z / s_aim.y * r->level, wide = s_cast[i].cell * kGrid;
        if (x1 >= x - 1 && x0 <= x + wide + 1 && z1 >= z - 1 && z0 <= z + wide + 1) return 1;
    }
    return 0;
}

float M3dRidesClear(float px, float py, float pz, float dx, float dy, float dz, float far)
{
    const float kSkin = 2.0f;        /* what the ray starts from is not in its own way */
    const int sun = dx == s_aim.x && dy == s_aim.y && dz == s_aim.z;
    float clear = 1;
    for (int i = 0; i < s_rides; i++) {
        const M3dRide *r = &s_ride[i].of;
        const Form *f = s_ride[i].form;
        if (!r->shown) continue;
        const float p[3] = { px - r->x, py - r->level, pz - r->row - r->level }, d[3] = { dx, dy, dz };
        uint32_t part = ~0u;
        if (sun && s_cast[i].kind) {
            const float way = p[1] / dy, x = (p[0] - way * dx - s_cast[i].x) / s_cast[i].cell, z = (p[2] - way * dz - s_cast[i].z) / s_cast[i].cell;
            if (!(x >= 0 && z >= 0 && x < kGrid && z < kGrid) || !(part = s_cast[i].part[(int)z * kGrid + (int)x])) continue;
        }
        const float mx = p[0], my = p[1] - f->middle_y, mz = p[2] - f->middle_z, near = fmaxf(0, fminf(far, -(mx * dx + my * dy + mz * dz)));
        const float ax = mx + near * dx, ay = my + near * dy, az = mz + near * dz;
        if (ax * ax + ay * ay + az * az > f->reach * f->reach) continue;
        const Mass *m = &f->mass;
        /* From below its rim a ray does not start inside the wood it lies on. */
        float in = !(part & kHull) ? 0 : Through(m->out, m->corners, m->low, m->high, p, d, kSkin, far);
        if (in > 0 && m->hollow) in -= Through(m->in, m->corners, m->floor, m->high + 1, p, d, kSkin, far);
        if (in > 0) clear *= 1 - M3dSmoothstep(in / (1.5f + 2 * kSoft * near));
        for (int k = 0; k < f->rods && clear > 0.01f; k++) {
            if (!(part >> k & 1)) continue;
            const Rod *q = &f->rod[k];
            const float ex = q->b.x - q->a.x, ey = q->b.y - q->a.y, ez = q->b.z - q->a.z, bx = p[0] - q->a.x, by = p[1] - q->a.y, bz = p[2] - q->a.z;
            const float long2 = ex * ex + ey * ey + ez * ez, own = M3dClamp((bx * ex + by * ey + bz * ez) / long2, 0, 1), wx = bx - own * ex, wy = by - own * ey, wz = bz - own * ez;
            if (wx * wx + wy * wy + wz * wz < (q->r + kSkin) * (q->r + kSkin)) continue;
            /* As a rod of the room (soe_maps3d_rod.c, Takes). */
            const float along = dx * ex + dy * ey + dz * ez, at = dx * bx + dy * by + dz * bz, e = ex * bx + ey * by + ez * bz, det = long2 - along * along;
            float s = det > 1e-3f ? M3dClamp((e - along * at) / det, 0, 1) : 0;
            const float t = M3dClamp(s * along - at, 0, far);
            s = M3dClamp((e + t * along) / long2, 0, 1);
            const float x = bx + dx * t - s * ex, y = by + dy * t - s * ey, z = bz + dz * t - s * ez, wide = 0.7f + kSoft * t, reach = q->r + wide, off2 = x * x + y * y + z * z;
            if (t > 0 && off2 < reach * reach) clear *= 1 - M3dSmoothstep((reach - sqrtf(off2)) / (2 * wide)) * M3dLeast(1, q->r / wide);
        }
    }
    return clear;
}

/* ---- in the sand ---- */

/* A boat dragged over sand leaves the furrow of its hull, and where its oars bite, their marks: at each stroke, from where the blades come down to where they are drawn. */
void M3dRidesTrack(const M3dWorld *w)
{
    static struct { uint32_t id; float x, row; int kind; } was[kMost];
    for (int i = 0; i < s_rides; i++) {
        const M3dRide *r = &s_ride[i].of;
        const Form *f = s_ride[i].form;
        const Kind *k = &kKinds[f->kind], *old = &kKinds[was[i].kind];
        const int same = was[i].id == r->id && fabsf(was[i].x - r->x) + fabsf(was[i].row - r->row) < 24;
        if (same && f->keel > 0 && r->shown) {
            const float dx = r->x - was[i].x, dy = r->row - was[i].row;
            if (fabsf(dx) + fabsf(dy) > 0.1f) M3dSandFurrow(w, was[i].x + k->dx, was[i].row + f->back, r->x + k->dx, r->row + f->back, f->keel);
            if (old->tip_high <= 1 && k->tip_high <= 1 && old->tip_row != k->tip_row && k->shape == old->shape)
                for (int s = -1; s <= 1; s += 2) {
                    const float ax = was[i].x + (float)old->dx + (float)(s * (old->tip_x - 2)), ay = was[i].row + old->tip_row, bx = r->x + (float)k->dx + (float)(s * (k->tip_x - 2)), by = r->row + k->tip_row;
                    M3dSandFurrow(w, ax, ay, ax + (bx - ax) * 0.45f, ay + (by - ay) * 0.45f, 2.2f);
                }
        }
        was[i].id = r->id, was[i].x = r->x, was[i].row = r->row, was[i].kind = f->kind;
    }
}
