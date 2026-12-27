/*
 * 3D maps, the flights: the sky (docs/renderer/flight.md, *The sky*). It is the game's own picture of clouds, 512 dots wide and
 * going round, with the band of haze its sprites lay over the horizon. The game shears both by columns to lean into a curve; here
 * the same picture leans as one, and what was strewn with dots for want of colours becomes the shade they meant.
 */
#include "soe_maps3d_flight.h"

#include <math.h>
#include <string.h>

#include "soe_maps3d_model.h"

enum { kSkyMap = 0x6000, kSkyTiles = 0x4000, kSkyFrom = -112 /* the first line read; the horizon is at 128 to 138 */, kHazeSlot = 56, kAcross = 16 };

static struct {
    uint32_t made;
    uint32_t dot[kSkyLines * kSkyWide];
    M3dColour line[kSkyLines];           /* the mean of each */
    M3dColour haze[kHaze], glow[kHaze];
    uint16_t cgram[32];                 /* the haze's two palettes, as last read */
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

void M3dSkyRead(M3dShot *s)
{
    const M3dFlightView *v = s->view;
    s->sky = NULL;
    s->fade = (float)v->level / 15;
    if (!v->split) return;
    const uint32_t name = Hash(Hash(Hash(0x811C9DC5u, v->vram + kSkyMap, 0x400), v->cgram, 128), v->vram + kSkyTiles, 0x1000) | 1;
    if (name != s_sky.made) ReadPicture(v->vram, v->cgram), s_sky.made = name;
    const int level = s->eye.tilt == 0, other = memcmp(s_sky.cgram, v->cgram + 128 + 3 * 16, sizeof s_sky.cgram) != 0;
    if (level || other || !s_sky.level_read) {
        ReadHaze(v);
        s_sky.level_read = level;
        memcpy(s_sky.cgram, v->cgram + 128 + 3 * 16, sizeof s_sky.cgram);
    }
    memcpy(s->haze, s_sky.haze, sizeof s->haze);
    memcpy(s->glow, s_sky.glow, sizeof s->glow);
    s->sky = s_sky.dot;
}

static M3dColour ColourOf(uint32_t c) { return (M3dColour){ (float)(c & 255), (float)(c >> 8 & 255), (float)(c >> 16 & 255) }; }
static M3dColour Mixed(M3dColour a, M3dColour b, float k) { return (M3dColour){ a.b + (b.b - a.b) * k, a.g + (b.g - a.g) * k, a.r + (b.r - a.r) * k }; }

M3dColour M3dSkyTowards(const M3dShot *s, float rise)
{
    const float lines = rise * 110;
    if (!s->sky) return (M3dColour){ 235, 190, 160 };
    if (lines < kHaze - 1) return Mixed(s->haze[(int)lines], s->haze[(int)lines + 1], lines - (float)(int)lines);
    return s_sky.line[(int)M3dClamp((float)(s->eye.sky_line - 1 - kSkyFrom) - lines, 0, kSkyLines - 1)];
}

void M3dSkyRow(const M3dShot *s, int y, int x0, int x1)
{
    const M3dEye *e = &s->eye;
    uint32_t *out = s->out + (size_t)y * (size_t)e->w;
    if (!s->sky) { for (int x = x0; x < x1; x++) out[x] = 0xFF000000u; return; }
    const float v = ((float)y + 0.5f - e->cy) / e->f, f = e->f / (float)e->scale, cosine = -e->down[1], sine = e->right[1];
    const float turn = atan2f(-e->ahead[2], e->ahead[0]) * (1024 / 6.2831853f);
    for (int x = x0; x < x1; x++) {
        const float u = ((float)x + 0.5f - e->cx) / e->f, below = v * cosine - u * sine, level = u * cosine + v * sine;
        const float lines = (e->dip * sqrtf(1 + level * level) - below) * f;
        if (lines < 0.5f) { out[x] = M3dPack(s->haze[0], s->fade); continue; }
        const float at = lines - 0.5f;
        if (at < kHaze - 1) { const int i = (int)at; out[x] = M3dPack(Mixed(s->haze[i], s->haze[i + 1], at - (float)i), s->fade); continue; }
        const float sx = level * f + (float)kFlightWide / 2 - turn, sy = M3dClamp((float)(e->sky_line - 1 - kSkyFrom) - at, 0, kSkyLines - 1);
        const int ix = M3dFloor(sx), iy = (int)sy, below1 = iy + 1 < kSkyLines ? iy + 1 : iy;
        const uint32_t kx = (uint32_t)((sx - (float)ix) * 256), *a = s_sky.dot + iy * kSkyWide, *b = s_sky.dot + below1 * kSkyWide;
        const uint32_t c = M3dMix4(M3dMix4(a[ix & (kSkyWide - 1)], a[(ix + 1) & (kSkyWide - 1)], kx), M3dMix4(b[ix & (kSkyWide - 1)], b[(ix + 1) & (kSkyWide - 1)], kx), (uint32_t)((sy - (float)iy) * 256));
        out[x] = s->fade >= 1 ? 0xFF000000u | c : M3dPack(ColourOf(c), s->fade);
    }
}
