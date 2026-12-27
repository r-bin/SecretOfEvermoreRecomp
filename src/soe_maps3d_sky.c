/*
 * 3D maps, the flights: the sky (docs/renderer/flight.md, *The sky*). It is the game's own picture of clouds, 512 dots wide and
 * going round, with the band of haze its sprites lay over the horizon. The game shears both by columns to lean into a curve; here
 * the same picture leans as one, and what was strewn with dots for want of colours becomes the shade they meant.
 */
#include "soe_maps3d_flight.h"

#include <math.h>
#include <string.h>

#include "soe_maps3d_read.h"

enum { kSkyMap = 0x6000, kSkyTiles = 0x4000, kSkyFrom = -112 /* the first line read; the horizon is at 128 to 138 */, kHazeSlot = 56, kAcross = 16 };

static struct {
    uint32_t made;
    uint32_t dot[kSkyLines * kSkyWide];
    M3dColour line[kSkyLines];           /* the mean of each */
    M3dColour haze[kHaze], glow[kHaze];
    uint16_t cgram[32];                 /* the haze's two palettes, as last read */
    float tint[3], grey;
    int top;                            /* the first line with sky in it: above it the picture is empty */
    int plain, hour;
    int level_read;                     /* read while flying level: its sprites are then level too */
} s_sky;

static uint32_t Hash(uint32_t h, const uint16_t *p, int n) { for (int i = 0; i < n; i++) h = (h ^ p[i]) * 0x01000193u; return h; }

static int TileDot(const uint16_t *vram, uint32_t at, int x, int y)
{
    const uint16_t lo = vram[(at + (uint32_t)y) & 0x7FFF], hi = vram[(at + (uint32_t)y + 8) & 0x7FFF];
    const int bit = 7 - x;
    return (lo >> bit & 1) | (lo >> (bit + 8) & 1) << 1 | (hi >> bit & 1) << 2 | (hi >> (bit + 8) & 1) << 3;
}

static void ReadPicture(const uint16_t *vram, const uint16_t *cgram)
{
    static M3dColour raw[kSkyLines][kSkyWide], soft[kSkyLines][kSkyWide];
    static const float kWeight[5] = { 1 / 16.0f, 4 / 16.0f, 6 / 16.0f, 4 / 16.0f, 1 / 16.0f };
    for (int y = 0; y < kSkyLines; y++) for (int x = 0; x < kSkyWide; x++) {
        const int line = (kSkyFrom + y) & 511;
        const uint16_t word = vram[kSkyMap + (line >> 4) * 32 + (x >> 4)];           /* tiles of 16x16 */
        const int tx = word & 0x4000 ? 15 - (x & 15) : x & 15, ty = word & 0x8000 ? 15 - (line & 15) : line & 15;
        const int dot = TileDot(vram, kSkyTiles + (uint32_t)((word + (tx >> 3) + (ty >> 3) * 16) & 0x3FF) * 16, tx & 7, ty & 7);
        raw[y][x] = M3dCgram(cgram[dot ? (word >> 10 & 7) * 16 + dot : 0]);
    }
    for (int pass = 0; pass < 2; pass++) {
        for (int y = 0; y < kSkyLines; y++) for (int x = 0; x < kSkyWide; x++) {
            M3dColour c = { 0, 0, 0 };
            for (int k = -2; k <= 2; k++) {
                const int at = y + k < 0 ? 0 : y + k >= kSkyLines ? kSkyLines - 1 : y + k;
                const M3dColour *p = pass ? &soft[at][x] : &raw[y][(x + k) & (kSkyWide - 1)];
                c.b += p->b * kWeight[k + 2], c.g += p->g * kWeight[k + 2], c.r += p->r * kWeight[k + 2];
            }
            if (pass) s_sky.dot[y * kSkyWide + x] = M3dPack(c, 1); else soft[y][x] = c;
            if (pass) s_sky.line[y].b += (c.b - (x ? s_sky.line[y].b : 0)) / (float)(x + 1), s_sky.line[y].g += (c.g - (x ? s_sky.line[y].g : 0)) / (float)(x + 1), s_sky.line[y].r += (c.r - (x ? s_sky.line[y].r : 0)) / (float)(x + 1);
        }
    }
}

/* Four rows of sixteen sprites follow the horizon; one column of them says what colour each line is. */
static void ReadHaze(const M3dFlightView *v)
{
    M3dColour line[4 * kAcross];
    memset(line, 0, sizeof line);
    for (int row = 0; row < 4; row++) for (int y = 0; y < kAcross; y++) {
        const uint16_t attr = v->oam[2 * (kHazeSlot + row * kAcross + 7) + 1];
        const uint32_t base = ((uint32_t)(v->obsel & 7) << 13) + (attr & 0x100 ? (uint32_t)((v->obsel >> 3 & 3) + 1) << 12 : 0);
        M3dColour *c = &line[row * kAcross + y];
        for (int x = 0; x < kAcross; x++) {
            const int tx = attr & 0x4000 ? 15 - x : x, ty = attr & 0x8000 ? 15 - y : y, tile = attr & 0xFF;
            const int dot = TileDot(v->vram, base + (uint32_t)(((tile + (ty >> 3) * 16) & 0xF0) + ((tile + (tx >> 3)) & 15)) * 16, tx & 7, ty & 7);
            if (!dot) continue;
            const M3dColour p = M3dCgram(v->cgram[128 + (attr >> 9 & 7) * 16 + dot]);
            c->b += p.b / kAcross, c->g += p.g / kAcross, c->r += p.r / kAcross;
        }
    }
    for (int i = 0; i < kHaze; i++) {
        s_sky.haze[i] = line[kHaze - 1 - i];
        const M3dColour a = line[kHaze + i], b = line[i + 1 < kHaze ? kHaze + i + 1 : kHaze + i];      /* its lines are strewn with dots by turns */
        s_sky.glow[i] = (M3dColour){ (a.b + b.b) * 0.5f, (a.g + b.g) * 0.5f, (a.r + b.r) * 0.5f };
    }
}

static M3dColour Tinted(M3dColour c)
{
    if (s_sky.plain) return c;
    const float g = (c.b * 0.2f + c.g * 0.5f + c.r * 0.3f), k = s_sky.grey;
    return (M3dColour){ (c.b + (g * 1.02f - c.b) * k) * s_sky.tint[0], (c.g + (g - c.g) * k) * s_sky.tint[1], (c.r + (g * 0.98f - c.r) * k) * s_sky.tint[2] };
}

void M3dSkyRead(M3dShot *s)
{
    const M3dFlightView *v = s->view;
    s->sky = NULL;
    s->fade = (float)v->level / 15;
    if (!v->split) return;
    const uint32_t name = Hash(Hash(Hash(0x811C9DC5u, v->vram + kSkyMap, 0x400), v->cgram, 128), v->vram + kSkyTiles, 0x1000) | 1;
    if (name != s_sky.made) {
        ReadPicture(v->vram, v->cgram), s_sky.made = name;
        for (s_sky.top = kSkyLines - 60; s_sky.top > 0; s_sky.top--) { const M3dColour *a = &s_sky.line[s_sky.top - 1], *b = &s_sky.line[s_sky.top + 20]; if (a->b + a->g + a->r < 0.6f * (b->b + b->g + b->r)) break; }
        s_sky.top += 4;
    }
    const int level = s->eye.tilt == 0, other = memcmp(s_sky.cgram, v->cgram + 128 + 3 * 16, sizeof s_sky.cgram) != 0;
    if (level || other || !s_sky.level_read) {
        ReadHaze(v);
        s_sky.level_read = level;
        memcpy(s_sky.cgram, v->cgram + 128 + 3 * 16, sizeof s_sky.cgram);
    }
    s->sky = s_sky.dot;
    /* The hour and the weather over all of it: 1, 1, 1 and no grey as the game has it. */
    for (int c = 0; c < 3; c++) s_sky.tint[c] = s->sky_rgb[c] + s->sun_rgb[c];
    s_sky.grey = s->cover * 0.8f;
    s_sky.plain = s_sky.grey <= 0 && fabsf(s_sky.tint[0] - 1) + fabsf(s_sky.tint[1] - 1) + fabsf(s_sky.tint[2] - 1) < 0.01f;
    s_sky.hour = v->wish && v->wish->sun != kSunDrawn;
    for (int i = 0; i < kHaze; i++) s->haze[i] = Tinted(s_sky.haze[i]), s->glow[i] = Tinted(s_sky.glow[i]);
}

static M3dColour ColourOf(uint32_t c) { return (M3dColour){ (float)(c & 255), (float)(c >> 8 & 255), (float)(c >> 16 & 255) }; }

M3dColour M3dSkyTowards(const M3dShot *s, float rise)
{
    const float lines = rise * 110;
    if (!s->sky) return (M3dColour){ 235, 190, 160 };
    if (lines < kHaze - 1) return M3dMixed(s->haze[(int)lines], s->haze[(int)lines + 1], lines - (float)(int)lines);
    return Tinted(s_sky.line[(int)M3dClamp((float)(s->eye.sky_line - 1 - kSkyFrom) - lines, (float)s_sky.top, kSkyLines - 1)]);
}

/* What the hours and the weather add to the game's sky: clouds that close, stars, a moon, the glow of a low sun. up: the tangent over the horizon. */
static M3dColour Above(const M3dShot *s, M3dColour c, const float *ray, float up)
{
    const float one = 1 / sqrtf(M3dDot3(ray, ray)), towards = M3dDot3(ray, s->sun) * one;
    const float bright = (c.b + c.g + c.r) * (1.0f / 765);
    if (s->night > 0.05f) {
        /* A grid of places over the sky, one star in some of them. */
        const float a = atan2f(ray[2], ray[0]) * 46, b = up * 60, fa = floorf(a), fb = floorf(b);
        const uint32_t h = ((uint32_t)(int)fa * 0x8DA6B343u ^ (uint32_t)(int)fb * 0xD8163841u) * 0x5BD1E995u;
        if ((h >> 28) < 5) {
            const float da = a - fa - 0.2f - 0.6f * (float)(h & 255) / 255, db = b - fb - 0.2f - 0.6f * (float)(h >> 8 & 255) / 255, near = 1 - (da * da + db * db) * (60 + (float)(h >> 16 & 127));
            if (near > 0) c = M3dAdded(c, (M3dColour){ 255, 240, 226 }, near * s->night * (0.55f + 0.45f * sinf(s->time * 3 + (float)(h & 63))) * M3dClamp(1.6f - bright * 3.2f, 0, 1) * (1 - s->cover) * M3dClamp(up * 6, 0, 1));
        }
        const float moon = M3dClamp((towards - 0.99930f) * 6000, 0, 1), halo = M3dMost(0, towards - 0.95f) * 20;
        c = M3dAdded(M3dMixed(c, (M3dColour){ 235, 240, 236 }, moon * s->night * (1 - s->cover)), (M3dColour){ 90, 78, 60 }, halo * halo * s->night * (1 - 0.7f * s->cover) * 0.6f);
    } else if (s_sky.hour && towards > 0.4f) {
        const float t = (towards - 0.4f) / 0.6f, t2 = t * t, t4 = t2 * t2, sun = M3dClamp((towards - 0.99950f) * 9000, 0, 1);
        c = M3dAdded(c, (M3dColour){ 120 * s->sun_rgb[0], 190 * s->sun_rgb[1], 255 * s->sun_rgb[2] }, (t4 * 0.35f + t4 * t4 * t4 * t4 * 0.8f) * (1 - s->cover));
        c = M3dMixed(c, (M3dColour){ 215, 245, 255 }, sun * (1 - s->cover));
    }
    if (s->cover > 0.02f && up > 0.01f) {
        /* A ceiling of clouds, seen from below: it drifts, and nearer the horizon it is flatter. */
        const float k = 26 / (up + 0.10f), x = ray[0] * one * k + s->time * 1.4f + s->drift * 0.10f, z = ray[2] * one * k + s->time * 0.5f, wide = k * k * 0.004f;
        const float n = 0.62f * M3dByteAt(M3dGrainAt(kGrainPlaster, x, z, 160, wide), 3) * (1.0f / 255) + 0.38f * M3dByteAt(M3dGrainAt(kGrainPlaster, x + 31, z * 1.3f, 58, wide), 3) * (1.0f / 255);
        const float much = M3dSmoothstep((n - 0.62f + 0.42f * s->cover) * 5) * M3dClamp(up * 7, 0, 1) * M3dMost(0.25f, s->cover), dark = 1 - 0.55f * M3dSmoothstep((n - 0.45f) * 3);
        const float storm = s->sky_now ? 1 - 0.35f * s->sky_now->storm : 1, flash = s->sky_now ? s->sky_now->flash * 90 : 0;
        const float level = (150 * dark + 62) * storm;
        c = M3dMixed(c, (M3dColour){ level * 1.04f * s_sky.tint[0] + flash, level * s_sky.tint[1] + flash, level * 0.97f * s_sky.tint[2] + flash }, much * 0.92f);
    }
    return c;
}

typedef struct Row { float v, f, cosine, sine, turn; } Row;

static uint32_t SkyDot(const M3dShot *s, const Row *r, int x)
{
    const M3dEye *e = &s->eye;
    const float u = ((float)x + 0.5f - e->cx) / e->f, below = r->v * r->cosine - u * r->sine, level = u * r->cosine + r->v * r->sine;
    const float at = M3dMost((e->dip * sqrtf(1 + level * level) - below) * r->f - 0.5f, 0);
    M3dColour c;
    if (at < kHaze - 1) c = M3dMixed(s->haze[(int)at], s->haze[(int)at + 1], at - (float)(int)at);
    else {
        const float sx = level * r->f + (float)kFlightWide / 2 - r->turn, sy = M3dClamp((float)(e->sky_line - 1 - kSkyFrom) - at, (float)s_sky.top, kSkyLines - 1);
        const int ix = M3dFloor(sx), iy = (int)sy, below1 = iy + 1 < kSkyLines ? iy + 1 : iy;
        const uint32_t kx = (uint32_t)((sx - (float)ix) * 256), *a = s_sky.dot + iy * kSkyWide, *b = s_sky.dot + below1 * kSkyWide;
        const uint32_t dot = M3dMix4(M3dMix4(a[ix & (kSkyWide - 1)], a[(ix + 1) & (kSkyWide - 1)], kx), M3dMix4(b[ix & (kSkyWide - 1)], b[(ix + 1) & (kSkyWide - 1)], kx), (uint32_t)((sy - (float)iy) * 256));
        if (s_sky.plain) return s->fade >= 1 ? 0xFF000000u | dot : M3dPack(ColourOf(dot), s->fade);
        c = Tinted(ColourOf(dot));
    }
    if (s_sky.plain) return M3dPack(c, s->fade);
    const float ray[3] = { e->ahead[0] + u * e->right[0] + r->v * e->down[0], e->ahead[1] + u * e->right[1] + r->v * e->down[1], e->ahead[2] + u * e->right[2] + r->v * e->down[2] };
    return M3dPack(Above(s, c, ray, at / r->f), s->fade);
}

void M3dSkyRow(const M3dShot *s, int y, int x0, int x1)
{
    const M3dEye *e = &s->eye;
    uint32_t *out = s->out + (size_t)y * (size_t)e->w;
    if (!s->sky) { for (int x = x0; x < x1; x++) out[x] = 0xFF000000u; return; }
    const Row r = { ((float)y + 0.5f - e->cy) / e->f, e->f / (float)e->scale, -e->down[1], e->right[1], atan2f(-e->ahead[2], e->ahead[0]) * (1024 / 6.2831853f) };
    if (s->night > 0.05f || x1 - x0 < 3) { for (int x = x0; x < x1; x++) out[x] = SkyDot(s, &r, x); return; }        /* a star may be one dot */
    /* The picture has a dot of the game's size at most: every second one of ours is the mean of its neighbours. */
    int x = x0;
    for (out[x] = SkyDot(s, &r, x); x + 2 < x1; x += 2) out[x + 2] = SkyDot(s, &r, x + 2), out[x + 1] = M3dMix4(out[x], out[x + 2], 128);
    if (x + 1 < x1) out[x + 1] = SkyDot(s, &r, x + 1);
}
