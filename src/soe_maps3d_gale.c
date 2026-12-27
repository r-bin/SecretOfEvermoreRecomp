/*
 * 3D maps, the flights: what flies past (docs/renderer/flight.md, *Weather and speed*). Rain, snow, blown sand and the motes of plain air are the same
 * thing: points in the world that move, or stand still while we do not. Each is drawn as the way it went, seen from us, since the picture before; so
 * speed shows by itself. Dust, mist and clouds are soft balls (soe_maps3d_fire.c). The weather is the rooms' own (soe_maps3d_weather.c).
 */
#include "soe_maps3d_flight.h"

#include <math.h>

#include "soe_maps3d_read.h"

enum { kBox = 64 /* dots a side: 1024 is a multiple */, kDrops = 1500, kBalls = 150 };

typedef struct Streak { float x0, y0, x1, y1, near, wide, part; uint32_t colour; } Streak;
static struct {
    Streak streak[kDrops]; int streaks;
    M3dCloud ball[kBalls]; int balls;
} s_gale;

static uint32_t Mixed(int a, int b) { uint32_t h = (uint32_t)a * 0x8DA6B343u ^ (uint32_t)b * 0xD8163841u; h = (h ^ h >> 13) * 0x5BD1E995u; return h ^ h >> 15; }
static float Dice(int a, int b) { return (float)(Mixed(a, b) & 0xFFFF) / 65535.0f; }

/* What the country below is, for the weather it has (soe_maps3d_weather.c). */
static M3dPlace PlaceBelow(const M3dShot *s)
{
    const M3dLand *l = s->land;
    const float x = s->eye.x + s->eye.ahead[0] * 45, z = s->eye.z + s->eye.ahead[2] * 45;
    int sand = 0, tar = 0, all = 0;
    for (int j = -3; j <= 3; j++) for (int i = -3; i <= 3; i++) { const int at = M3dLandAt(M3dFloor(x) + i * 14, M3dFloor(z) + j * 14); sand += l->soft[kSoftSand][at] > 128, tar += l->soft[kSoftTar][at] > 128, all++; }
    const float wx = x - kLandSize * floorf(x / kLandSize), wz = z - kLandSize * floorf(z / kLandSize);
    if (sand * 6 > all) return kPlaceDesert;
    if (tar * 8 > all) return kPlaceBog;
    if (wx < 470 && wz < 500) return kPlaceCastle;
    return wz < 480 && wx < 720 ? kPlaceJungle : wx > 740 && wz < 330 ? kPlaceCity : kPlaceCoast;
}

/* One point of the air: at p now; v: its own way a second. */
static void Drop(const M3dShot *s, const float *p, const float *v, float shutter, float wide, float part, uint32_t colour)
{
    const M3dEye *e = &s->eye;
    float x0, y0, x1, y1;
    const float near = M3dSeenAt(e, p[0], p[1] / M3dMost(e->relief, 0.1f), p[2], &x0, &y0);
    if (near <= 0 || near > 1.0f / 4.5f || s_gale.streaks == kDrops) return;
    /* Where it was, seen from where we were. */
    const float q[3] = { p[0] - (v[0] - s->pace[0]) * shutter, p[1] - v[1] * shutter, p[2] - (v[2] - s->pace[1]) * shutter }, before = M3dSeenAt(e, q[0], q[1] / M3dMost(e->relief, 0.1f), q[2], &x1, &y1);
    if (before <= 0) return;
    if (M3dMost(x0, x1) < 0 || M3dLeast(x0, x1) > (float)e->w || M3dMost(y0, y1) < 0 || M3dLeast(y0, y1) > (float)e->h) return;
    const float size = M3dMost(wide * e->f * near, 0.7f), thin = M3dLeast(1, wide * e->f * near / 0.7f + 0.25f), rim = M3dClamp((40 - 1 / near) / 10, 0, 1);
    s_gale.streak[s_gale.streaks++] = (Streak){ x0, y0, x1, y1, near, size, part * thin * rim, colour };
}

/* A box of air goes along with us: whoever leaves it on one side comes back on the other. */
static void Air(const M3dShot *s, int from, int count, const float *way, float sway, float shutter, float wide, float part, M3dColour c)
{
    const M3dEye *e = &s->eye;
    const uint32_t colour = M3dPack(c, 1);
    const float cx = e->x + e->ahead[0] * 22, cz = e->z + e->ahead[2] * 22, cu = e->up - 4;
    for (int i = from; i < from + count; i++) {
        const float own = 0.8f + 0.4f * Dice(i, 4), t = s->time * own, a = t * 1.7f + (float)i;
        const float bx = Dice(i, 1) * kBox + way[0] * t + sway * sinf(a), by = Dice(i, 2) * kBox + way[1] * t, bz = Dice(i, 3) * kBox + way[2] * t + sway * cosf(a * 0.8f);
#define Wrapped(b, mid) ((mid) + ((b) - (mid)) - kBox * floorf(((b) - (mid)) / kBox + 0.5f))
        const float p[3] = { Wrapped(bx, cx), Wrapped(by, cu), Wrapped(bz, cz) }, v[3] = { way[0] * own + sway * 1.7f * cosf(a), way[1] * own, way[2] * own - sway * 1.36f * sinf(a * 0.8f) };
#undef Wrapped
        Drop(s, p, v, shutter, wide, part, colour);
    }
}

static void Ball(M3dCloud c) { if (s_gale.balls < kBalls && c.thick > 0.01f) s_gale.ball[s_gale.balls++] = c; }

/* A place for something short-lived near us: one in each cell of a grid over the world, the same as long as it lives. */
static void PlaceOf(const M3dShot *s, int slot, float lasts, float reach, float *x, float *z, float *age, int *life)
{
    const int cells = M3dFloor(kLandSize / reach), cx = M3dFloor((s->eye.x + s->eye.ahead[0] * reach * 0.4f) / reach) + slot % 3 - 1, cz = M3dFloor((s->eye.z + s->eye.ahead[2] * reach * 0.4f) / reach) + slot / 3 - 1;
    const int own = ((cz % cells + cells) % cells) * cells + (cx % cells + cells) % cells;
    const float turn = s->time / lasts + Dice(own, 31);
    *life = (int)floorf(turn) * cells * cells + own, *age = turn - floorf(turn);
    *x = ((float)cx + Dice(*life, 32)) * reach, *z = ((float)cz + Dice(*life, 33)) * reach;
}

/* The desert: now and then a whirl of dust, or a cloud of sand that rolls along the ground. */
static void Desert(const M3dShot *s)
{
    const M3dLand *l = s->land;
    const M3dColour sand = M3dCgram(s->view->cgram[88]), dust = { sand.b * 1.12f, sand.g * 1.14f, sand.r * 1.16f };
    const M3dSky *k = s->sky_now;
    const int always = k && k->wish.sandstorm == kSandAlways, never = k && k->wish.sandstorm == kSandNever;
    if (never || (k && (k->rain > 0.1f || k->snow > 0.1f))) return;
    for (int slot = 0; slot < 9; slot++) {
        float x, z, age;
        int life;
        PlaceOf(s, slot, 17, 128, &x, &z, &age, &life);
        const float kind = Dice(life, 34);
        if (kind > (always ? 1.0f : 0.55f)) continue;
        x += age * 26 * (0.6f + kind), z += age * 9;
        const int at = M3dLandAt(M3dFloor(x), M3dFloor(z));
        if (l->soft[kSoftSand][at] < 128) continue;
        const float up = M3dLandUp(l->up, x, z), much = M3dSmoothstep(age * 5) * M3dSmoothstep((1 - age) * 4);
        if (kind < 0.28f) {
            /* A whirl: a rope of dust that turns and bends. */
            for (int i = 0; i < 9; i++) {
                const float h = (float)i / 8, a = s->time * 5.5f - (float)i * 1.1f, r = 0.4f + h * h * 2.6f, bend = 1.8f * sinf(s->time * 0.9f + h * 3);
                Ball((M3dCloud){ .x = x + cosf(a) * r * 0.5f + bend * h, .up = up + 0.4f + h * 12, .z = z + sinf(a) * r * 0.5f, .size = 0.9f + h * 2.4f, .thick = much * (0.62f - 0.34f * h), .age = s->time * 0.6f, .light = 0.25f, .shape = i + life, .colour = dust });
            }
            for (int i = 0; i < 4; i++) { const float a = s->time * 3 + (float)i * 1.57f; Ball((M3dCloud){ .x = x + cosf(a) * 2.4f, .up = up + 0.5f, .z = z + sinf(a) * 2.4f, .size = 2.0f, .thick = much * 0.34f, .age = s->time * 0.4f, .light = 0.2f, .shape = 40 + i + life, .colour = dust }); }
        } else {
            for (int i = 0; i < 8; i++) {
                const float along = ((float)i - 3.5f) * 4.4f, back = 3 * sinf((float)i * 2.1f), px = x - 0.33f * along - back, pz = z + 0.94f * along;
                Ball((M3dCloud){ .x = px, .up = M3dLandUp(l->up, px, pz) + 1.6f + 0.6f * sinf(s->time * 1.3f + (float)i), .z = pz, .size = 4.2f + 1.4f * Dice(i, life), .thick = much * 0.42f, .age = s->time * 0.35f, .light = 0.22f, .shape = i + life, .colour = dust });
            }
        }
    }
}

/* Mist that lies in the swamp and over the bog. */
static void Swamp(const M3dShot *s)
{
    const M3dLand *l = s->land;
    const M3dSky *k = s->sky_now;
    if (k && !k->wish.swamp) return;
    for (int i = 0; i < 26; i++) {
        /* Places of its own, eighteen dots apart, that drift a little. */
        const int cx = M3dFloor((s->eye.x + s->eye.ahead[0] * 55) / 22) + i % 5 - 2, cz = M3dFloor((s->eye.z + s->eye.ahead[2] * 55) / 22) + i / 5 - 2, own = (cx & 0xFFF) * 4096 + (cz & 0xFFF);
        const float x = ((float)cx + Dice(own, 41)) * 22 + 3 * sinf(s->time * 0.11f + (float)own), z = ((float)cz + Dice(own, 42)) * 22 + 3 * cosf(s->time * 0.09f + (float)own);
        int wet = 0;
        for (int n = 0; n < 9; n++) { const int at = M3dLandAt(M3dFloor(x) + (n % 3 - 1) * 9, M3dFloor(z) + (n / 3 - 1) * 9); wet += l->soft[kSoftTar][at] > 128 || (l->kind[at] == kLandLake && l->run[at] <= 0); }
        if (wet < 2) continue;
        const float dx = x - s->eye.x, dz = z - s->eye.z, far = sqrtf(dx * dx + dz * dz);
        Ball((M3dCloud){ .x = x, .up = M3dLandUp(l->up, x, z) + 1.6f, .z = z, .size = 9 + 5 * Dice(own, 43), .thick = 0.24f * M3dLeast(1, (float)wet * 0.25f) * M3dClamp((far - 14) / 20, 0, 1), .age = s->time * 0.06f, .light = 0.10f, .shape = own, .colour = { 206, 204, 196 } });
    }
}

/* Small clouds at our own height: they go by, and say how fast we are. */
static void Clouds(const M3dShot *s)
{
    const M3dSky *k = s->sky_now;
    if (k && (!k->wish.clouds || k->rain > 0.5f || k->snow > 0.5f)) return;
    for (int slot = 0; slot < 9; slot++) {
        const int cx = M3dFloor(s->eye.x / 170.6667f) + slot % 3 - 1, cz = M3dFloor(s->eye.z / 170.6667f) + slot / 3 - 1, own = ((cz % 6 + 6) % 6) * 6 + (cx % 6 + 6) % 6;
        if (Dice(own, 51) < 0.34f) continue;
        const float x = ((float)cx + Dice(own, 52)) * 170.6667f + 5 * sinf(s->time * 0.02f), z = ((float)cz + Dice(own, 53)) * 170.6667f, up = 38 + 13 * Dice(own, 54), dx = x - s->eye.x, dz = z - s->eye.z, far = sqrtf(dx * dx + dz * dz);
        const float thick = 0.44f * M3dClamp((far - 20) / 26, 0, 1) * M3dClamp((200 - far) / 60, 0, 1);
        for (int i = 0; i < 7; i++)
            Ball((M3dCloud){ .x = x + ((float)i - 3) * 3.4f, .up = up + 1.6f * sinf((float)i * 1.9f + (float)own), .z = z + 3 * cosf((float)i * 2.3f + (float)own), .size = 5.4f - fabsf((float)i - 3) * 0.95f, .thick = thick, .age = s->time * 0.05f, .light = 0.24f, .shape = own * 8 + i, .colour = { 250, 246, 242 } });
    }
}

void M3dGaleBegin(M3dShot *s)
{
    s_gale.streaks = s_gale.balls = 0;
    s->sky_now = NULL;
    if (!s->view->depth) return;
    if (s->view->wish) s->sky_now = M3dWeatherAbove(s->view->wish, PlaceBelow(s), (float)s->view->level / 15);
}

/* Needs the light of the picture. */
void M3dGaleFill(const M3dShot *s)
{
    const M3dSky *k = s->sky_now;
    if (!s->view->depth || !s->eye.split) return;
    const float wind = k ? k->wind : 0.3f, lit = s->sky_rgb[1] + s->sun_rgb[1];
    if (k && k->rain > 0.02f) {
        const float way[3] = { 5 + 9 * wind, -62, 3 * wind };
        Air(s, 0, (int)(850 * M3dLeast(k->rain, 1)), way, 0, 1.0f / 34, 0.032f, 0.50f, (M3dColour){ 235 * lit, 222 * lit, 208 * lit });
    }
    if (k && k->snow > 0.02f) {
        const float way[3] = { 2 + 5 * wind, -7, 2 * wind };
        Air(s, 1000, (int)(900 * k->snow), way, 0.8f, 1.0f / 90, 0.10f, 0.92f, (M3dColour){ 255 * lit, 250 * lit, 245 * lit });
    }
    if (k && k->sand > 0.02f) {
        const M3dColour c = M3dCgram(s->view->cgram[88]);
        const float way[3] = { 14 + 7 * wind, -1.5f, 6 };
        Air(s, 2000, (int)(700 * k->sand), way, 1.2f, 1.0f / 40, 0.04f, 0.6f, M3dScaled(c, 1.15f * lit));
    }
    /* Plain air has motes in it: not seen while we hover, long thin threads at full speed. */
    const float fast = M3dClamp((s->speed - 14) / 40, 0, 1);
    if (fast > 0) {
        const float still[3] = { wind, 0, 0.3f * wind };
        Air(s, 3000, 130, still, 0, 1.0f / 13, 0.022f, 0.34f * fast, (M3dColour){ 255 * lit, 250 * lit, 245 * lit });
    }
    Desert(s), Swamp(s), Clouds(s);
    /* The far ones first. */
    for (int i = 1; i < s_gale.balls; i++) {
        const M3dCloud c = s_gale.ball[i];
        const float d = M3dNearby(c.x - s->eye.x) * s->eye.ahead[0] + M3dNearby(c.z - s->eye.z) * s->eye.ahead[2];
        int j = i;
        for (; j > 0; j--) { const M3dCloud *b = &s_gale.ball[j - 1]; if (M3dNearby(b->x - s->eye.x) * s->eye.ahead[0] + M3dNearby(b->z - s->eye.z) * s->eye.ahead[2] >= d) break; s_gale.ball[j] = *b; }
        s_gale.ball[j] = c;
    }
}

static void Thread(const M3dShot *s, const Streak *t, int y0, int y1)
{
    const M3dEye *e = &s->eye;
    const float dx = t->x1 - t->x0, dy = t->y1 - t->y0, len = sqrtf(dx * dx + dy * dy), ux = len > 0.01f ? dx / len : 1, uy = len > 0.01f ? dy / len : 0, half = t->wide * 0.5f + 0.5f;
    int r0 = M3dFloor(M3dLeast(t->y0, t->y1) - half), r1 = M3dCeil(M3dMost(t->y0, t->y1) + half);
    if (r0 < y0) r0 = y0;
    if (r1 > y1) r1 = y1;
    for (int y = r0; y < r1; y++) {
        /* The part of the line this row can meet. */
        float lo = M3dLeast(t->x0, t->x1) - half, hi = M3dMost(t->x0, t->x1) + half;
        if (fabsf(uy) > 0.05f) { const float mid = t->x0 + ((float)y + 0.5f - t->y0) * ux / uy, wide = half / fabsf(uy) + 1; lo = M3dMost(lo, mid - wide), hi = M3dLeast(hi, mid + wide); }
        const int c0 = M3dFloor(M3dMost(lo, 0)), c1 = M3dCeil(M3dLeast(hi, (float)e->w));
        for (int x = c0; x < c1; x++) {
            const size_t at = (size_t)y * (size_t)e->w + (size_t)x;
            if (s->near[at] > t->near) continue;
            const float px = (float)x + 0.5f - t->x0, py = (float)y + 0.5f - t->y0, along = M3dClamp(px * ux + py * uy, 0, len), ox = px - along * ux, oy = py - along * uy, d = half - sqrtf(ox * ox + oy * oy);
            if (d <= 0) continue;
            const float part = M3dLeast(d, 1) * t->part * (len > 6 ? 1 - along / len * 0.85f : 1) * s->fade;
            s->out[at] = 0xFF000000u | M3dMix4(s->out[at], t->colour, (uint32_t)(M3dClamp(part, 0, 1) * 256));
        }
    }
}

void M3dGale(const M3dShot *s, int y0, int y1, int before)
{
    const float ours = 1.0f / 17;              /* as far as the machine */
    if (!before) for (int i = 0; i < s_gale.balls; i++) M3dCloudAt(s, &s_gale.ball[i], y0, y1);
    for (int i = 0; i < s_gale.streaks; i++) if ((s_gale.streak[i].near > ours) == before) Thread(s, &s_gale.streak[i], y0, y1);
}
