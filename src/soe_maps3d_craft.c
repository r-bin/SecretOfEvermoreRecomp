/*
 * 3D maps, the flights: the game's sprites (docs/renderer/flight.md, *The machines*). They are the only picture there is of the two flying machines and of whoever
 * else is in the air: nothing is modelled or drawn anew. A machine's sprites lie on a body that bulges with the distance from its outline, which turns, leans and
 * takes the world's light; others stay flat. Outlines are refined from the drawing's own dots, in its own colours. Also the shadow of all of it, and the little
 * map, which stays as it is.
 */
#include "soe_maps3d_flight.h"

#include <math.h>
#include <string.h>

#include "soe_maps3d_model.h"

enum { kMapSlot = 45, kHazeSlot = 56, kHazeSlots = 64, kSlots = 128, kCorners = kFlightWide + 1, kReach = 14,
    kFire = 128 + 25,                   /* the first colour of the jets and of the embers */
    kGlass = 192 };                     /* colour math leaves sprites of the first four palettes alone */

/* CGRAM index per dot of the game's screen, 0 for none. */
typedef uint8_t Layer[kFlightLines][kFlightWide];
static Layer s_craft, s_map;

static struct {
    int x0, y0, x1, y1;                 /* the box of the machine; x1 < x0: none */
    float cx, cy;
    int solid;                          /* it is one of the machines, 1 the ship, 2 the glider: it has a body */
    float yaw[2], roll[2], pitch[2];    /* sine and cosine */
    uint8_t in[kFlightLines][kFlightWide];      /* distance from the outline, in quarter dots */
    float bulge[kFlightLines + 1][kCorners], light[kFlightLines + 1][kCorners];         /* at the corners between the dots */
} s_body;

/* The drawing with four times as many dots each way. */
enum { kFine = 4 };
static struct { Layer of; uint8_t half[kFlightLines * 2][kFlightWide * 2], dot[kFlightLines * kFine][kFlightWide * kFine]; int made; } s_fine;

static void Stamp(const M3dFlightView *v, int slot, Layer layer)
{
    static const uint8_t kSizes[8][2] = { { 8, 16 }, { 8, 32 }, { 8, 64 }, { 16, 32 }, { 16, 64 }, { 32, 64 }, { 16, 32 }, { 16, 32 } };
    const uint16_t pos = v->oam[2 * slot], attr = v->oam[2 * slot + 1];
    const int hi = v->high[slot >> 2] >> ((slot & 3) * 2), size = kSizes[v->obsel >> 5][hi >> 1 & 1], x0 = (pos & 255) - (hi & 1 ? 256 : 0), y0 = pos >> 8, tile = attr & 0xFF;
    const uint32_t base = ((uint32_t)(v->obsel & 7) << 13) + (attr & 0x100 ? (uint32_t)((v->obsel >> 3 & 3) + 1) << 12 : 0);
    for (int y = 0; y < size; y++) for (int x = 0; x < size; x++) {
        const int sx = x0 + x, sy = (y0 + y) & 255, tx = attr & 0x4000 ? size - 1 - x : x, ty = attr & 0x8000 ? size - 1 - y : y;
        if (sx < 0 || sx >= kFlightWide || sy >= kFlightLines) continue;
        const uint32_t at = base + (uint32_t)(((tile + (ty >> 3) * 16) & 0xF0) + ((tile + (tx >> 3)) & 15)) * 16 + (uint32_t)(ty & 7);
        const uint16_t lo = v->vram[at & 0x7FFF], up = v->vram[(at + 8) & 0x7FFF];
        const int bit = 7 - (tx & 7), dot = (lo >> bit & 1) | (lo >> (bit + 8) & 1) << 1 | (up >> bit & 1) << 2 | (up >> (bit + 8) & 1) << 3;
        if (dot) layer[sy][sx] = (uint8_t)(128 + (attr >> 9 & 7) * 16 + dot);
    }
}

/* ---- the body ---- */

/* How deep in the picture each dot lies: the distance from the nearest dot outside, up to kReach. */
static void Inside(void)
{
    static int far[kFlightLines + 2][kFlightWide + 2];
    memset(far, 0, sizeof far);
    s_body.x0 = kFlightWide, s_body.y0 = kFlightLines, s_body.x1 = s_body.y1 = -1;
    for (int y = 0; y < kFlightLines; y++) for (int x = 0; x < kFlightWide; x++) {
        if (!s_craft[y][x]) continue;
        if (x < s_body.x0) s_body.x0 = x;
        if (x > s_body.x1) s_body.x1 = x;
        if (y < s_body.y0) s_body.y0 = y;
        if (y > s_body.y1) s_body.y1 = y;
        far[y + 1][x + 1] = 4 * kReach;
    }
    for (int pass = 0; pass < 2; pass++) for (int j = 0; j < kFlightLines; j++) for (int i = 0; i < kFlightWide; i++) {
        const int d = pass ? 1 : -1, y = pass ? kFlightLines - j : j + 1, x = pass ? kFlightWide - i : i + 1;
        int *f = &far[y][x];
        const int near[4] = { far[y][x + d] + 4, far[y + d][x] + 4, far[y + d][x + d] + 6, far[y + d][x - d] + 6 };
        for (int k = 0; k < 4; k++) if (near[k] < *f) *f = near[k];
    }
    for (int y = 0; y < kFlightLines; y++) for (int x = 0; x < kFlightWide; x++) s_body.in[y][x] = (uint8_t)far[y + 1][x + 1];
}

/* Round like a boat, not like a cushion: steep at the outline, flat within. Drawn dots stand out a little by their brightness, so struts and
 * engines are not swallowed. */
static float Bulge(int x, int y, const uint16_t *cgram)
{
    if (x < 0 || y < 0 || x >= kFlightWide || y >= kFlightLines || !s_craft[y][x]) return 0;
    const float in = (float)s_body.in[y][x] / 4 / kReach;
    const M3dColour c = M3dCgram(cgram[s_craft[y][x]]);
    return 13 * sqrtf(1 - (1 - in) * (1 - in)) + (c.b + c.g + c.r) * (0.5f / 765);
}

/* How the body lies, and what light each corner of it gets. */
static void Turn(const M3dShot *s, float yaw, float roll, float pitch)
{
    const M3dEye *e = &s->eye;
    s_body.yaw[0] = sinf(yaw), s_body.yaw[1] = cosf(yaw), s_body.roll[0] = sinf(roll), s_body.roll[1] = cosf(roll), s_body.pitch[0] = sinf(pitch), s_body.pitch[1] = cosf(pitch);
    memset(s_body.bulge, 0, sizeof s_body.bulge);
    for (int y = s_body.y0; y <= s_body.y1 + 1; y++) for (int x = s_body.x0; x <= s_body.x1 + 1; x++)
        s_body.bulge[y][x] = (Bulge(x, y, s->view->cgram) + Bulge(x - 1, y, s->view->cgram) + Bulge(x, y - 1, s->view->cgram) + Bulge(x - 1, y - 1, s->view->cgram)) * 0.25f;
    /* The world's sun, as the picture sees it. From behind it only takes the light away by half: the drawing has its own. */
    const float sun[3] = { M3dDot3(s->sun, e->right), M3dDot3(s->sun, e->down), -M3dDot3(s->sun, e->ahead) };
    for (int y = s_body.y0; y <= s_body.y1 + 1; y++) for (int x = s_body.x0; x <= s_body.x1 + 1; x++) {
        const float *b = &s_body.bulge[y][x], left = x > 0 ? b[-1] : 0, right = x < kFlightWide ? b[1] : 0, up = y > 0 ? b[-kCorners] : 0, down = y < kFlightLines ? b[kCorners] : 0, dx = (right - left) * 0.5f, dy = (down - up) * 0.5f;
        const float n = 1 / sqrtf(dx * dx + dy * dy + 1), nx = (-dx * s_body.yaw[1] + s_body.yaw[0]) * n, ny = -dy * n, nz = (s_body.yaw[1] + dx * s_body.yaw[0]) * n;
        s_body.light[y][x] = 0.91f + 0.3f * M3dClamp(nx * sun[0] + ny * sun[1] + nz * sun[2], -0.6f, 1) - 0.1f * ny;
    }
}

/* The sprites of the two machines: they always lie so from their first one. */
typedef struct Known { int slot, dx, dy; } Known;
static int Slot(const M3dFlightView *v, int slot, int *x, int *y) { const int hi = v->high[slot >> 2] >> ((slot & 3) * 2); *x = (v->oam[2 * slot] & 255) - (hi & 1 ? 256 : 0), *y = v->oam[2 * slot] >> 8; return *y < kFlightLines; }
static int Lies(const M3dFlightView *v, int slot, const Known *k, int n)
{
    int x, y;
    if (!Slot(v, slot, &x, &y)) return 0;
    for (int i = 0; i < n; i++) { int ax, ay; if (!Slot(v, k[i].slot, &ax, &ay) || ax - x != k[i].dx || ay - y != k[i].dy) return 0; }
    return 1;
}
static int MachineOf(const M3dFlightView *v)
{
    static const Known kShip[] = { { 1, 8, 0 }, { 2, -72, 0 }, { 4, -32, 0 }, { 8, -16, 16 }, { 9, -64, 16 }, { 10, -40, -24 }, { 24, -32, -16 }, { 29, -96, 0 } }, kGlider[] = { { 23, -16, 0 }, { 24, 0, -16 }, { 25, -16, -16 }, { 26, -8, -48 }, { 27, -8, -64 }, { 28, 0, -32 }, { 29, -16, -32 } };
    return Lies(v, 0, kShip, 8) ? 1 : Lies(v, 22, kGlider, 7) ? 2 : 0;
}

/* ---- finer dots ---- */

/* Twice as many dots each way: where two neighbours of a dot are the same and the other two are not, its corner between them is theirs. */
static void Double(const uint8_t *from, uint8_t *to, int wide, int x0, int y0, int x1, int y1)
{
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
        const uint8_t *p = from + y * wide + x, own = *p, up = p[-wide], down = p[wide], left = p[-1], right = p[1];
        uint8_t *q = to + y * 2 * wide * 2 + x * 2;
        const int turns = up != down && left != right;
        q[0] = turns && left == up ? up : own, q[1] = turns && up == right ? up : own;
        q[wide * 2] = turns && left == down ? down : own, q[wide * 2 + 1] = turns && down == right ? down : own;
    }
}

static void Refine(void)
{
    if (s_fine.made && !memcmp(s_fine.of, s_craft, sizeof s_craft)) return;
    memset(s_fine.half, 0, sizeof s_fine.half), memset(s_fine.dot, 0, sizeof s_fine.dot);
    const int x0 = s_body.x0 < 1 ? 1 : s_body.x0, y0 = s_body.y0 < 1 ? 1 : s_body.y0, x1 = s_body.x1 + 1 > kFlightWide - 1 ? kFlightWide - 1 : s_body.x1 + 1, y1 = s_body.y1 + 1 > kFlightLines - 1 ? kFlightLines - 1 : s_body.y1 + 1;
    Double(s_craft[0], s_fine.half[0], kFlightWide, x0, y0, x1, y1);
    Double(s_fine.half[0], s_fine.dot[0], kFlightWide * 2, x0 * 2, y0 * 2, x1 * 2, y1 * 2);
    memcpy(s_fine.of, s_craft, sizeof s_craft), s_fine.made = 1;
}

/* ---- once a picture ---- */

static int HasDots(const Layer l) { for (int y = 0; y < kFlightLines; y++) for (int x = 0; x < kFlightWide; x++) if (l[y][x]) return 1; return 0; }

void M3dCraftRead(M3dShot *s)
{
    const M3dEye *e = &s->eye;
    memset(s_craft, 0, sizeof s_craft);
    memset(s_map, 0, sizeof s_map);
    for (int i = kSlots - 1; i >= 0; i--) {
        if (e->split && i >= kHazeSlot && i < kHazeSlot + kHazeSlots) continue;
        Stamp(s->view, i, i >= kMapSlot && i < kHazeSlot ? s_map : s_craft);
    }
    s->cast.dark = 0, s->machine_sun = 1;
    if (!HasDots(s_craft)) { s_body.x1 = -1, s_body.x0 = 0; return; }
    Inside();
    Refine();
    s_body.solid = s->view->depth ? MachineOf(s->view) : 0;
    s_body.cx = (float)(s_body.x0 + s_body.x1 + 1) * 0.5f, s_body.cy = (float)(s_body.y0 + s_body.y1 + 1) * 0.5f;
    const float turn = s_body.solid ? e->tilt / 0.12f : 0, t = s->time;          /* -1..1: how hard it steers, left is more */
    if (s_body.solid) {
        if (e->split) Turn(s, turn * 0.3f + 0.02f * sinf(t * 0.9f), -turn * 0.16f + 0.012f * sinf(t * 1.3f), 0.03f * sinf(t * 0.7f)), s->machine_sun = 0.35f + 0.65f * M3dGroundSun(s, e->x + e->ahead[0] * 16, e->up - 8, e->z + e->ahead[2] * 16);
        else Turn(s, 0.05f * sinf(t * 0.8f), 0, 0.03f * sinf(t * 1.1f));
    }
    if (!s->view->depth) return;
    /* The shadow lies where the sun throws it: from above beside the machine, else often out of the picture. */
    const float flat = sqrtf(s->sun[0] * s->sun[0] + s->sun[2] * s->sun[2]) / s->sun[1];
    const float high = e->split ? e->up - 9 : M3dMost(e->up * 0.075f - 2, 0.5f), side = 1 / M3dMost(sqrtf(s->sun[0] * s->sun[0] + s->sun[2] * s->sun[2]), 0.01f), dx = -s->sun[0] * side, dz = -s->sun[2] * side;
    s->cast.above = !e->split, s->cast.wide = s_body.x1 - s_body.x0 > 140;
    s->cast.dark = 0.8f;
    if (e->split) s->cast.x = e->x + e->ahead[0] * 16 + dx * high * flat, s->cast.z = e->z + e->ahead[2] * 16 + dz * high * flat, s->cast.along[0] = e->ahead[0], s->cast.along[1] = e->ahead[2], s->cast.size = 1, s->cast.reach = 12;
    else {
        const float dot = e->up / (e->f / (float)e->scale), sx = s_body.cx + (float)e->side - (e->cx / (float)e->scale - 0.5f), sy = s_body.cy - (e->cy / (float)e->scale - 0.5f);
        s->cast.x = e->x + (sx * e->right[0] + sy * e->down[0]) * dot + dx * high * flat, s->cast.z = e->z + (sx * e->right[2] + sy * e->down[2]) * dot + dz * high * flat;
        s->cast.along[0] = -e->down[0], s->cast.along[1] = -e->down[2], s->cast.size = 1 / dot, s->cast.reach = 110 * dot;
    }
}

float M3dCraftShade(const M3dShot *s, float x, float up, float z)
{
    if (s->cast.dark <= 0) return 0;
    /* Higher ground meets the ray earlier. */
    x -= s->sun[0] / s->sun[1] * up * s->eye.relief, z -= s->sun[2] / s->sun[1] * up * s->eye.relief;
    float dx = x - s->cast.x, dz = z - s->cast.z;
    dx -= kLandSize * roundf(dx / kLandSize), dz -= kLandSize * roundf(dz / kLandSize);
    if (fabsf(dx) > s->cast.reach || fabsf(dz) > s->cast.reach) return 0;
    const float along = dx * s->cast.along[0] + dz * s->cast.along[1], across = dz * s->cast.along[0] - dx * s->cast.along[1];
    if (s->cast.above) {            /* its own outline, blurred */
        const int px = M3dFloor(across * s->cast.size + s_body.cx), py = M3dFloor(-along * s->cast.size + s_body.cy);
        int hits = 0;
        for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { const int u = px + i * 2, v = py + j * 2; hits += u >= 0 && v >= 0 && u < kFlightWide && v < kFlightLines && s_craft[v][u]; }
        return s->cast.dark * (float)hits / 9;
    }
    const float a = fabsf(across), wing = M3dLeast(9 - a, 1.7f - fabsf(along - 0.5f)), hull = M3dLeast(1.8f - a, 4 - fabsf(along)), dart = M3dLeast((5 - along) * 0.9f - a, along + 4);
    return s->cast.dark * M3dClamp(s->cast.wide ? M3dMost(wing, hull) : dart * 0.8f, 0, 1);
}

/* ---- drawing ---- */

/* Between the corners, x and y in dots of the drawing. */
static float Between(const float (*of)[kCorners], float x, float y)
{
    x = M3dClamp(x, 0, kFlightWide - 0.001f), y = M3dClamp(y, 0, kFlightLines - 0.001f);
    const int ix = (int)x, iy = (int)y;
    const float tx = x - (float)ix, ty = y - (float)iy, *a = &of[iy][ix], *b = a + kCorners;
    return (a[0] * (1 - tx) + a[1] * tx) * (1 - ty) + (b[0] * (1 - tx) + b[1] * tx) * ty;
}

/* Which place of the drawing is seen at x, y from its middle: the body has it nearer or farther, and that moves it. */
static void Behind(float x, float y, float *u, float *v)
{
    const float *yaw = s_body.yaw, *roll = s_body.roll, *pitch = s_body.pitch;
    float deep = 0, near = 1, px = x, py = y;
    for (int i = 0; i < 4; i++) {
        const float ax = (x * roll[1] + y * roll[0]) / near, by = (y * roll[1] - x * roll[0]) / near;
        px = (ax - deep * yaw[0]) / yaw[1];
        const float az = -px * yaw[0] + deep * yaw[1];
        py = (by + az * pitch[0]) / pitch[1];
        near = 1 + (py * pitch[0] + az * pitch[1]) * 0.0016f;
        deep = deep * 0.4f + 0.6f * (Between(s_body.bulge, px + s_body.cx, py + s_body.cy) - 5);
    }
    *u = px + s_body.cx, *v = py + s_body.cy;
}

/* The drawing, without its squares. */
static void Drawing(const M3dShot *s, int y0, int y1)
{
    const M3dEye *e = &s->eye;
    const float per = 1 / (float)e->scale, lean = s_body.solid ? fabsf(s_body.roll[0]) * (float)(s_body.x1 - s_body.x0) * 0.5f + 6 : 1;
    const int up = M3dCeil(lean), r0 = (s_body.y0 - up) * e->scale < y0 ? y0 : (s_body.y0 - up) * e->scale, r1 = (s_body.y1 + 1 + up) * e->scale > y1 ? y1 : (s_body.y1 + 1 + up) * e->scale, c0 = (s_body.x0 - 6 + e->side) * e->scale, c1 = (s_body.x1 + 7 + e->side) * e->scale;
    const uint8_t last = s_body.solid == 1 ? kFire + 5 : s_body.solid ? kFire + 1 : 0;     /* the jets have six colours, the embers two */
    float sky[3], sun[3];
    for (int c = 0; c < 3; c++) sky[c] = s->view->depth ? s->sky_rgb[c] : 1, sun[c] = s->view->depth ? s->sun_rgb[c] * s->machine_sun : 0;
    /* Where the turned body shows which place: found every eighth dot each way, between these it runs straight. */
    enum { kStep = 8, kKnots = kFlightWide * 4 / kStep + 8 };
    const int from = c0 < 0 ? 0 : c0, until = c1 < e->w ? c1 : e->w;
    float knot[2][kKnots][2];
    int knots = -1;                                                     /* the row of steps in knot */
    for (int y = r0; y < r1; y++) for (int x = from; x < until; x++) {
        float u = ((float)x + 0.5f) * per - (float)e->side, v = ((float)y + 0.5f) * per;
        if (s_body.solid) {
            const int row = (y - r0) / kStep, at = (x - from) / kStep;
            if (row != knots) {
                for (int k = 0; k < 2; k++) for (int i = 0; i < kKnots && from + (i - 1) * kStep <= until; i++)
                    Behind(((float)(from + i * kStep) + 0.5f) * per - (float)e->side - s_body.cx, ((float)(r0 + (row + k) * kStep) + 0.5f) * per - s_body.cy, &knot[k][i][0], &knot[k][i][1]);
                knots = row;
            }
            const float tx = (float)((x - from) % kStep) / kStep, ty = (float)((y - r0) % kStep) / kStep, (*a)[2] = &knot[0][at], (*b)[2] = &knot[1][at];
            u = (a[0][0] * (1 - tx) + a[1][0] * tx) * (1 - ty) + (b[0][0] * (1 - tx) + b[1][0] * tx) * ty, v = (a[0][1] * (1 - tx) + a[1][1] * tx) * (1 - ty) + (b[0][1] * (1 - tx) + b[1][1] * tx) * ty;
        }
        const float fx = u * kFine - 0.5f, fy = v * kFine - 0.5f;
        const int ix = M3dFloor(fx), iy = M3dFloor(fy);
        if (ix < 0 || iy < 0 || ix + 1 >= kFlightWide * kFine || iy + 1 >= kFlightLines * kFine) continue;
        const uint8_t *d = &s_fine.dot[iy][ix], four[4] = { d[0], d[1], d[kFlightWide * kFine], d[kFlightWide * kFine + 1] };
        if (!(four[0] | four[1] | four[2] | four[3])) continue;
        const float tx = fx - (float)ix, ty = fy - (float)iy, light = s_body.solid ? Between(s_body.light, u, v) : 1;
        float all = 0, own = 0;                 /* own: fire, which shines whatever the hour */
        M3dColour c = { 0, 0, 0 };
        for (int k = 0; k < 4; k++) {
            const float w = four[k] ? (k & 1 ? tx : 1 - tx) * (k >> 1 ? ty : 1 - ty) : 0;
            if (w > 0) { const M3dColour o = M3dCgram(s->view->cgram[four[k]]); c.b += o.b * w, c.g += o.g * w, c.r += o.r * w, all += w, own += four[k] >= kFire && four[k] <= last ? w : 0; }
        }
        const float one = 1 / M3dMost(all, 1e-3f), k = own * one;
        c = (M3dColour){ c.b * one * (k + (1 - k) * light * (sky[0] + sun[0])), c.g * one * (k + (1 - k) * light * (sky[1] + sun[1])), c.r * one * (k + (1 - k) * light * (sky[2] + sun[2])) };
        uint32_t *o = &s->out[(size_t)y * (size_t)e->w + (size_t)x];
        *o = M3dMix4(*o, M3dPack(c, s->fade), (uint32_t)(all * 256)) | 0xFF000000u;
    }
}

void M3dCraft(const M3dShot *s, int y0, int y1)
{
    const M3dEye *e = &s->eye;
    if (s_body.x1 >= s_body.x0) Drawing(s, y0, y1);
    for (int y = y0; y < y1; y++) for (int x = 0; x < kFlightWide * e->scale; x++) {
        const uint8_t dot = s_map[y / e->scale][x / e->scale];
        if (!dot) continue;
        /* Like the game: the sheet is glass, its colour added to what is behind; the two marks on it are not. */
        uint32_t *o = &s->out[(size_t)y * (size_t)e->w + (size_t)(x + (x < kFlightWide / 2 * e->scale ? 0 : 2 * e->side * e->scale))];
        M3dColour c = M3dCgram(s->view->cgram[dot]);
        if (dot >= kGlass && s->fade > 0) c.b += (float)(*o & 255) / s->fade, c.g += (float)(*o >> 8 & 255) / s->fade, c.r += (float)(*o >> 16 & 255) / s->fade;
        *o = M3dPack(c, s->fade);
    }
}
