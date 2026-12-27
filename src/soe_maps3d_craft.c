/*
 * 3D maps, the flights: the flying machines and the little map (docs/renderer/flight.md, *The machines*).
 *
 * A machine is the game's own sprites, with everything they do: flapping wings, exhaust, today's palette. Their picture is laid on a
 * body that bulges with the distance from its outline; the body turns with the steering, is lit by the world's sun and throws a shadow.
 * The little map stays flat, at the edge of the picture, and see-through.
 */
#include "soe_maps3d_flight.h"

#include <math.h>
#include <string.h>

#include "soe_maps3d_model.h"

enum { kMapSlot = 45, kHazeSlot = 56, kHazeSlots = 64, kSlots = 128, kCorners = kFlightWide + 1, kReach = 14,
    kGlass = 192 };                     /* colour math leaves sprites of the first four palettes alone */

/* CGRAM index per dot of the game's screen, 0 for none. */
typedef uint8_t Layer[kFlightLines][kFlightWide];
static Layer s_craft, s_map;

typedef struct Corner { float x, y, deep; } Corner;
static struct {
    int x0, y0, x1, y1;                 /* the box of the machine; x1 < x0: none */
    float cx, cy;
    uint8_t in[kFlightLines][kFlightWide];      /* distance from the outline, in quarter dots */
    Corner corner[kFlightLines + 1][kCorners];
    float light[kFlightLines][kFlightWide];
} s_body;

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
    return 13 * sqrtf(1 - (1 - in) * (1 - in)) + (c.b + c.g + c.r) * (1.1f / 765);
}

static void Turn(const M3dShot *s, float yaw, float roll, float pitch)
{
    const M3dEye *e = &s->eye;
    static float bulge[kFlightLines + 1][kCorners];
    for (int y = s_body.y0; y <= s_body.y1 + 1; y++) for (int x = s_body.x0; x <= s_body.x1 + 1; x++)
        bulge[y][x] = (Bulge(x, y, s->view->cgram) + Bulge(x - 1, y, s->view->cgram) + Bulge(x, y - 1, s->view->cgram) + Bulge(x - 1, y - 1, s->view->cgram)) * 0.25f;
    const float cy = cosf(yaw), sy = sinf(yaw), cr = cosf(roll), sr = sinf(roll), cp = cosf(pitch), sp = sinf(pitch);
    s_body.cx = (float)(s_body.x0 + s_body.x1 + 1) * 0.5f, s_body.cy = (float)(s_body.y0 + s_body.y1 + 1) * 0.5f;
    for (int y = s_body.y0; y <= s_body.y1 + 1; y++) for (int x = s_body.x0; x <= s_body.x1 + 1; x++) {
        const float px = (float)x - s_body.cx, py = (float)y - s_body.cy, pz = bulge[y][x] - 5;       /* towards us */
        const float ax = px * cy + pz * sy, az = -px * sy + pz * cy, by = py * cp - az * sp, bz = py * sp + az * cp, near = 1 + bz * 0.0016f;
        s_body.corner[y][x] = (Corner){ ((ax * cr - by * sr) * near + s_body.cx + (float)e->side) * (float)e->scale, ((ax * sr + by * cr) * near + s_body.cy) * (float)e->scale, bz };
    }
    /* The world's sun, as the picture sees it. From behind it only takes the light away by half: the drawing has its own. */
    const float sun[3] = { M3dDot3(kM3dLandSun, e->right), M3dDot3(kM3dLandSun, e->down), -M3dDot3(kM3dLandSun, e->ahead) };
    for (int y = s_body.y0; y <= s_body.y1; y++) for (int x = s_body.x0; x <= s_body.x1; x++) {
        if (!s_craft[y][x]) continue;
        const float dx = (bulge[y][x + 1] + bulge[y + 1][x + 1] - bulge[y][x] - bulge[y + 1][x]) * 0.5f, dy = (bulge[y + 1][x] + bulge[y + 1][x + 1] - bulge[y][x] - bulge[y][x + 1]) * 0.5f;
        const float n = 1 / sqrtf(dx * dx + dy * dy + 1), nx = (-dx * cy + sy) * n, ny = -dy * n, nz = (cy + dx * sy) * n;
        s_body.light[y][x] = 0.91f + 0.3f * M3dClamp(nx * sun[0] + ny * sun[1] + nz * sun[2], -0.6f, 1) - 0.1f * ny;
    }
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
    s->cast.dark = 0;
    if (!HasDots(s_craft)) { s_body.x1 = -1, s_body.x0 = 0; return; }
    Inside();
    const float turn = s->view->depth ? e->tilt / 0.12f : 0, t = s->time;          /* -1..1: how hard it steers */
    if (e->split) Turn(s, turn * 0.3f + 0.02f * sinf(t * 0.9f), -turn * 0.1f + 0.012f * sinf(t * 1.3f), 0.03f * sinf(t * 0.7f));
    else Turn(s, 0.05f * sinf(t * 0.8f), 0, 0.03f * sinf(t * 1.1f));
    if (!s->view->depth) return;
    /* The shadow lies where the sun throws it: from above beside the machine, else often out of the picture. */
    const float flat = sqrtf(kM3dLandSun[0] * kM3dLandSun[0] + kM3dLandSun[2] * kM3dLandSun[2]) / kM3dLandSun[1];
    const float high = e->split ? e->up - 9 : M3dMost(e->up * 0.075f - 2, 0.5f), dx = -kM3dLandSun[0] / 0.766f, dz = -kM3dLandSun[2] / 0.766f;
    s->cast.above = !e->split, s->cast.wide = s_body.x1 - s_body.x0 > 140;
    s->cast.dark = 0.8f;
    if (e->split) s->cast.x = e->x + e->ahead[0] * 16 + dx * high * flat, s->cast.z = e->z + e->ahead[2] * 16 + dz * high * flat, s->cast.along[0] = e->ahead[0], s->cast.along[1] = e->ahead[2], s->cast.size = 1, s->cast.reach = 12;
    else {
        const float dot = e->up / (e->f / (float)e->scale), sx = s_body.cx + (float)e->side - (e->cx / (float)e->scale - 0.5f), sy = s_body.cy - (e->cy / (float)e->scale - 0.5f);
        s->cast.x = e->x + (sx * e->right[0] + sy * e->down[0]) * dot + dx * high * flat, s->cast.z = e->z + (sx * e->right[2] + sy * e->down[2]) * dot + dz * high * flat;
        s->cast.along[0] = -e->down[0], s->cast.along[1] = -e->down[2], s->cast.size = 1 / dot, s->cast.reach = 110 * dot;
    }
}

float M3dCraftShade(const M3dShot *s, float x, float z)
{
    if (s->cast.dark <= 0) return 0;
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

/* One dot of the drawing, whatever shape the turned body gives it. */
static void Dot4(const M3dShot *s, int x, int y, int y0, int y1)
{
    const M3dEye *e = &s->eye;
    const Corner *c[4] = { &s_body.corner[y][x], &s_body.corner[y][x + 1], &s_body.corner[y + 1][x + 1], &s_body.corner[y + 1][x] };
    float left = c[0]->x, right = left, top = c[0]->y, bottom = top;
    for (int i = 1; i < 4; i++) left = M3dLeast(left, c[i]->x), right = M3dMost(right, c[i]->x), top = M3dLeast(top, c[i]->y), bottom = M3dMost(bottom, c[i]->y);
    int r0 = M3dCeil(top - 0.5f), r1 = M3dCeil(bottom - 0.5f), c0 = M3dCeil(left - 0.5f), c1 = M3dCeil(right - 0.5f);
    if (r0 < y0) r0 = y0;
    if (r1 > y1) r1 = y1;
    if (r0 >= r1) return;
    const float k = s->view->depth ? s_body.light[y][x] : 1;
    M3dColour colour = M3dCgram(s->view->cgram[s_craft[y][x]]);
    colour = (M3dColour){ colour.b * k, colour.g * k, colour.r * k };
    const uint32_t dot = M3dPack(colour, s->fade);
    for (int py = r0; py < r1; py++) for (int px = c0 < 0 ? 0 : c0; px < c1 && px < e->w; px++) {
        const float fx = (float)px + 0.5f, fy = (float)py + 0.5f;
        int in = 1;
        for (int i = 0; i < 4 && in; i++) {
            const Corner *a = c[i], *b = c[(i + 1) & 3];
            in = (b->x - a->x) * (fy - a->y) - (b->y - a->y) * (fx - a->x) >= 0;
        }
        if (in) s->out[(size_t)py * (size_t)e->w + (size_t)px] = dot;
    }
}

void M3dCraft(const M3dShot *s, int y0, int y1)
{
    const M3dEye *e = &s->eye;
    if (s_body.x1 >= s_body.x0) {
        /* The nearer the middle, the nearer to us: from the outline inwards, the last one wins. */
        const int reach = 12, r0 = y0 / e->scale - reach < s_body.y0 ? s_body.y0 : y0 / e->scale - reach, r1 = y1 / e->scale + reach > s_body.y1 ? s_body.y1 : y1 / e->scale + reach;
        for (int ring = 0; ring < 4; ring++) for (int y = r0; y <= r1; y++) for (int x = s_body.x0; x <= s_body.x1; x++) {
            const int in = s_body.in[y][x];
            if (s_craft[y][x] && (ring == 3 ? in >= 24 : in >= ring * 8 && in < ring * 8 + 8)) Dot4(s, x, y, y0, y1);
        }
    }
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
