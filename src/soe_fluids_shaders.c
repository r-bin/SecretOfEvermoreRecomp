/*
 * Pure C11 procedural fluid shaders for the Fluids mod (docs/fluids/README.md, docs/mods/fluids.md).
 * Anchored to Secret of Evermore's measured US ROM sub-palettes (lava #C16929, water fam 31, waterfall fam 316,
 * swamp fam 10/216, quicksand fam 277, sewer sludge fam 359).
 */
#include "soe_fluids_shaders.h"

#include <math.h>

typedef struct Rgb { uint8_t r, g, b; } Rgb;
typedef struct RampStop { float at; Rgb c; } RampStop;

static float Clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static float Clamp01(float v) { return Clamp(v, 0.0f, 1.0f); }
static float Lerp(float a, float b, float t) { return a + (b - a) * t; }

static float Smoothstep(float e0, float e1, float x)
{
    const float d = e1 - e0;
    const float t = Clamp01((x - e0) / (fabsf(d) > 1e-6f ? d : 1e-6f));
    return t * t * (3.0f - 2.0f * t);
}

static float ModPos(float x, float m)
{
    const float r = fmodf(x, m);
    return r < 0.0f ? r + m : r;
}

static float SnapCoord(float v, int grid)
{
    if (grid == 1) return floorf(v);
    if (grid == 2) return floorf(v * 2.0f) * 0.5f;
    return v;
}

static uint32_t PackScaled(float r, float g, float b, float bright)
{
    const float k = Clamp01(bright);
    const uint32_t ri = (uint32_t)Clamp(r * k + 0.5f, 0.0f, 255.0f);
    const uint32_t gi = (uint32_t)Clamp(g * k + 0.5f, 0.0f, 255.0f);
    const uint32_t bi = (uint32_t)Clamp(b * k + 0.5f, 0.0f, 255.0f);
    return 0xFF000000u | ri << 16 | gi << 8 | bi;
}

static uint32_t PackBlend(Rgb shade, uint32_t living_rgb, float living_weight, float bright)
{
    if (!living_rgb || living_weight <= 0.0f) return PackScaled(shade.r, shade.g, shade.b, bright);
    const float lr = (float)(living_rgb >> 16 & 255), lg = (float)(living_rgb >> 8 & 255), lb = (float)(living_rgb & 255);
    const float k = Clamp01(bright);
    /* `living_rgb` already includes screen brightness from M3dWaterPaint. */
    const float sr = (float)shade.r * k, sg = (float)shade.g * k, sb = (float)shade.b * k;
    const float w = Clamp01(living_weight);
    const uint32_t ri = (uint32_t)Clamp(Lerp(sr, lr, w) + 0.5f, 0.0f, 255.0f);
    const uint32_t gi = (uint32_t)Clamp(Lerp(sg, lg, w) + 0.5f, 0.0f, 255.0f);
    const uint32_t bi = (uint32_t)Clamp(Lerp(sb, lb, w) + 0.5f, 0.0f, 255.0f);
    return 0xFF000000u | ri << 16 | gi << 8 | bi;
}

/* ---- Noise & dithering ---------------------------------------------------------------------- */

static float Hash2(int ix, int iy, int seed)
{
    uint32_t h = (uint32_t)ix * 374761393u + (uint32_t)iy * 668265263u + (uint32_t)seed * 1442695041u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)(h ^ (h >> 16)) * (1.0f / 4294967296.0f);
}

static const float kGradX[12] = { 1, -1, 0, 0, 0.7071f, -0.7071f, 0.7071f, -0.7071f, 0.9239f, -0.9239f, 0.3827f, -0.3827f };
static const float kGradY[12] = { 0, 0, 1, -1, 0.7071f, 0.7071f, -0.7071f, -0.7071f, 0.3827f, 0.3827f, 0.9239f, -0.9239f };

static float GNoise(float x, float y, int seed)
{
    const float fix = floorf(x), fiy = floorf(y);
    const int ix = (int)fix, iy = (int)fiy;
    const float fx = x - fix, fy = y - fiy;
    const float ux = fx * fx * (3.0f - 2.0f * fx), uy = fy * fy * (3.0f - 2.0f * fy);
    const int g00 = (int)(Hash2(ix, iy, seed) * 12.0f) % 12;
    const int g10 = (int)(Hash2(ix + 1, iy, seed) * 12.0f) % 12;
    const int g01 = (int)(Hash2(ix, iy + 1, seed) * 12.0f) % 12;
    const int g11 = (int)(Hash2(ix + 1, iy + 1, seed) * 12.0f) % 12;
    const float n00 = kGradX[g00] * fx + kGradY[g00] * fy;
    const float n10 = kGradX[g10] * (fx - 1.0f) + kGradY[g10] * fy;
    const float n01 = kGradX[g01] * fx + kGradY[g01] * (fy - 1.0f);
    const float n11 = kGradX[g11] * (fx - 1.0f) + kGradY[g11] * (fy - 1.0f);
    return 0.5f + 0.65f * Lerp(Lerp(n00, n10, ux), Lerp(n01, n11, ux), uy);
}

static float Fbm(float x, float y, int octaves, int seed)
{
    float sum = 0.0f, amp = 0.5f, freq = 1.0f, norm = 0.0f;
    for (int i = 0; i < octaves; i++) {
        sum += amp * GNoise(x * freq, y * freq, seed + i * 97);
        norm += amp;
        const float nx = x * 0.8f - y * 0.6f, ny = x * 0.6f + y * 0.8f;
        x = nx, y = ny;
        freq *= 2.04f, amp *= 0.5f;
    }
    return Clamp01(sum / norm);
}

static float RidgedFbm(float x, float y, int octaves, int seed)
{
    float sum = 0.0f, amp = 0.5f, freq = 1.0f, norm = 0.0f, weight = 1.0f;
    for (int i = 0; i < octaves; i++) {
        const float n = GNoise(x * freq, y * freq, seed + i * 131);
        float r = 1.0f - fabsf(n * 2.0f - 1.0f);
        r = r * r * weight;
        weight = Clamp01(r * 1.65f);
        sum += r * amp;
        norm += amp;
        const float nx = x * 0.8f - y * 0.6f, ny = x * 0.6f + y * 0.8f;
        x = nx, y = ny;
        freq *= 2.06f, amp *= 0.5f;
    }
    return Clamp01(sum / norm);
}

typedef struct WorleyOut { float f1, edge, cell_id, dx, dy; } WorleyOut;

static WorleyOut Worley(float x, float y, int seed, float jitter)
{
    const float fix = floorf(x), fiy = floorf(y);
    const int ix = (int)fix, iy = (int)fiy;
    float f1 = 999.0f, f2 = 999.0f, cell_id = 0.0f;
    float cx1 = 0.0f, cy1 = 0.0f, cx2 = 0.0f, cy2 = 0.0f, dx1 = 0.0f, dy1 = 0.0f;
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            const int gx = ix + dx, gy = iy + dy;
            const float px = (float)gx + 0.5f + (Hash2(gx, gy, seed) - 0.5f) * jitter;
            const float py = (float)gy + 0.5f + (Hash2(gx + 101, gy - 53, seed + 7919) - 0.5f) * jitter;
            const float ddx = x - px, ddy = y - py;
            const float d = sqrtf(ddx * ddx + ddy * ddy);
            if (d < f1) {
                f2 = f1, cx2 = cx1, cy2 = cy1;
                f1 = d, cx1 = px, cy1 = py, dx1 = ddx, dy1 = ddy;
                cell_id = Hash2(gx, gy, seed + 555);
            } else if (d < f2) {
                f2 = d, cx2 = px, cy2 = py;
            }
        }
    }
    const float mx = 0.5f * (cx1 + cx2), my = 0.5f * (cy1 + cy2);
    const float nx = cx2 - cx1, ny = cy2 - cy1;
    const float nl = sqrtf(nx * nx + ny * ny);
    const float inv = nl > 1e-5f ? 1.0f / nl : 1e5f;
    return (WorleyOut){ f1, fabsf((mx - x) * (nx * inv) + (my - y) * (ny * inv)), cell_id, dx1, dy1 };
}

static float Bayer4(int ix, int iy)
{
    static const uint8_t kB[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    return (float)kB[((iy & 3) << 2) | (ix & 3)] * (1.0f / 16.0f);
}

static Rgb PaletteDither(const Rgb *pal, int count, float t, int ix, int iy, float spread)
{
    const float n = (float)(count - 1);
    const int idx = (int)Clamp(floorf(Clamp01(t) * n + (Bayer4(ix, iy) - 0.5f) * spread * n + 0.5f), 0.0f, n);
    return pal[idx];
}

static Rgb SampleRamp(const RampStop *ramp, int count, float t)
{
    const float tc = Clamp01(t);
    for (int i = 0; i < count - 1; i++) {
        if (tc <= ramp[i + 1].at) {
            const float d = ramp[i + 1].at - ramp[i].at;
            const float f = (tc - ramp[i].at) / (d > 1e-6f ? d : 1e-6f);
            return (Rgb){
                (uint8_t)Clamp(Lerp(ramp[i].c.r, ramp[i + 1].c.r, f) + 0.5f, 0.0f, 255.0f),
                (uint8_t)Clamp(Lerp(ramp[i].c.g, ramp[i + 1].c.g, f) + 0.5f, 0.0f, 255.0f),
                (uint8_t)Clamp(Lerp(ramp[i].c.b, ramp[i + 1].c.b, f) + 0.5f, 0.0f, 255.0f),
            };
        }
    }
    return ramp[count - 1].c;
}

/* ---- Palettes & ramps (RGB555-quantised for SNES presets) ----------------------------------- */

static const Rgb kPalV11[6] = { {152,72,24}, {176,88,32}, {192,104,40}, {200,112,48}, {216,136,64}, {232,192,112} };
static const Rgb kPalV12[8] = { {136,64,24}, {160,80,24}, {184,96,40}, {192,104,40}, {208,112,48}, {216,136,64}, {224,168,88}, {232,192,120} };
static const Rgb kPalV13[6] = { {152,72,24}, {176,88,32}, {192,104,40}, {208,120,56}, {224,144,64}, {232,192,112} };
static const Rgb kPalV14[7] = { {96,40,16}, {136,56,24}, {168,80,24}, {192,104,40}, {208,112,48}, {216,136,64}, {232,192,112} };
static const Rgb kPalV15[9] = { {128,56,24}, {152,72,24}, {176,88,24}, {192,104,40}, {208,120,48}, {216,136,56}, {224,168,80}, {232,192,104}, {240,216,136} };
static const Rgb kPalV16[7] = { {72,40,24}, {104,48,24}, {152,72,24}, {192,104,40}, {208,112,48}, {224,136,64}, {232,192,112} };
static const Rgb kPalV01[8] = { {40,8,0}, {80,16,8}, {136,32,8}, {192,64,16}, {224,104,24}, {248,168,40}, {248,216,96}, {248,248,176} };
static const Rgb kPalV03[8] = { {96,16,8}, {144,24,8}, {192,48,8}, {224,80,16}, {240,112,24}, {248,152,32}, {248,208,64}, {248,240,152} };
static const Rgb kPalV05[11] = { {32,24,24}, {48,24,24}, {80,32,24}, {112,32,16}, {160,40,8}, {200,64,8}, {224,96,16}, {248,136,24}, {248,168,48}, {248,216,88}, {248,248,168} };

static const RampStop kRampV17[6] = { {0.00f,{110,48,24}}, {0.20f,{164,77,32}}, {0.50f,{198,108,43}}, {0.78f,{218,133,57}}, {0.94f,{232,167,88}}, {1.00f,{239,208,142}} };
static const RampStop kRampV18[5] = { {0.00f,{108,43,20}}, {0.25f,{164,72,28}}, {0.55f,{196,98,36}}, {0.82f,{216,124,50}}, {1.00f,{228,162,84}} };
static const RampStop kRampV19[6] = { {0.00f,{120,52,22}}, {0.24f,{164,80,30}}, {0.52f,{194,105,41}}, {0.78f,{214,130,54}}, {0.94f,{226,166,86}}, {1.00f,{235,198,128}} };
static const RampStop kRampV20[7] = { {0.00f,{92,40,20}}, {0.18f,{138,62,26}}, {0.42f,{184,92,36}}, {0.58f,{200,110,44}}, {0.80f,{223,144,63}}, {0.95f,{235,192,108}}, {1.00f,{244,223,160}} };
static const RampStop kRampBlackbody[8] = { {0.00f,{13,9,10}}, {0.14f,{36,10,8}}, {0.30f,{98,16,7}}, {0.48f,{182,37,8}}, {0.66f,{234,91,12}}, {0.82f,{255,166,34}}, {0.93f,{255,226,106}}, {1.00f,{255,249,204}} };

static const Rgb kWaterPalSnes[7] = { {24,48,88}, {32,56,104}, {32,72,136}, {40,88,160}, {48,104,184}, {72,136,200}, {128,176,216} };
static const Rgb kWaterPalShore[7] = { {24,48,80}, {32,64,120}, {40,88,160}, {48,112,184}, {72,144,200}, {120,184,224}, {184,216,240} };
static const RampStop kWaterRampHd2d[6] = { {0.00f,{21,40,76}}, {0.22f,{32,62,116}}, {0.48f,{41,90,165}}, {0.72f,{55,121,192}}, {0.88f,{105,168,216}}, {1.00f,{194,223,242}} };
static const RampStop kWaterRampCobalt[5] = { {0.00f,{14,28,58}}, {0.28f,{22,46,94}}, {0.58f,{30,66,134}}, {0.82f,{47,98,173}}, {1.00f,{124,166,216}} };
static const RampStop kWaterRampReal[6] = { {0.00f,{16,38,72}}, {0.26f,{29,68,124}}, {0.52f,{40,100,168}}, {0.76f,{60,146,184}}, {0.92f,{126,194,208}}, {1.00f,{216,239,244}} };

static const Rgb kFallPalSnes[7] = { {32,56,104}, {48,96,144}, {56,136,184}, {80,160,200}, {112,184,224}, {152,208,240}, {200,232,248} };
static const RampStop kFallRampHd2d[6] = { {0.00f,{27,51,92}}, {0.25f,{48,111,160}}, {0.52f,{74,152,200}}, {0.78f,{132,194,230}}, {0.93f,{192,228,250}}, {1.00f,{238,248,255}} };

static const Rgb kSwampPalSnes[6] = { {8,40,16}, {16,56,24}, {24,80,32}, {32,96,40}, {56,128,64}, {96,160,88} };
static const RampStop kSwampRampHd2d[6] = { {0.00f,{12,32,16}}, {0.28f,{20,56,28}}, {0.55f,{29,88,44}}, {0.80f,{52,124,66}}, {0.94f,{100,160,88}}, {1.00f,{154,192,124}} };
static const RampStop kSandRamp[5] = { {0.00f,{74,64,46}}, {0.28f,{110,96,70}}, {0.58f,{146,130,98}}, {0.84f,{184,164,124}}, {1.00f,{220,200,156}} };
static const RampStop kSludgeRamp[6] = { {0.00f,{34,46,20}}, {0.28f,{60,82,32}}, {0.56f,{86,118,48}}, {0.82f,{110,164,66}}, {0.95f,{144,196,80}}, {1.00f,{184,220,120}} };

/* ---- Pixel grid helpers --------------------------------------------------------------------- */

int SoeFluidLavaGrid(SoeFluidLava style)
{
    switch (style) {
    case kFluidLavaV11: case kFluidLavaV12: case kFluidLavaV13: case kFluidLavaV14:
    case kFluidLavaV15: case kFluidLavaV16: case kFluidLavaV01: case kFluidLavaV03:
    case kFluidLavaV05: return 1;
    case kFluidLavaV20: return 2;
    default: return 0;
    }
}

int SoeFluidWaterGrid(SoeFluidWater style)
{
    switch (style) {
    case kFluidWaterVanillaGrain: case kFluidWaterRipples: case kFluidWaterShoreShadows: return 1;
    case kFluidWaterHd2dLake: case kFluidWaterCaustics: case kFluidWaterDeepCobalt: return 2;
    default: return 0;
    }
}

int SoeFluidWaterfallGrid(SoeFluidWaterfall style)
{
    switch (style) {
    case kFluidWaterfallStreaks: case kFluidWaterfallFoamCascade: return 1;
    case kFluidWaterfallHd2dMist: return 2;
    default: return 0;
    }
}

int SoeFluidSwampGrid(SoeFluidSwamp style)
{
    switch (style) {
    case kFluidSwampMire: case kFluidSwampBubblingBog: return 1;
    case kFluidSwampHd2dOoze: case kFluidSwampQuicksand: case kFluidSwampToxicSludge: return 2;
    default: return 0;
    }
}

/* ---- Lava ----------------------------------------------------------------------------------- */

uint32_t SoeFluidShadeLava(SoeFluidLava style, float wx, float wy, float dist, float nw_dist,
                           float time_sec, int shoreline, uint32_t base_rgb, float bright)
{
    if (style == kFluidLavaVanilla || style == kFluidLavaClassicGlow) return base_rgb;
    const int grid = SoeFluidLavaGrid(style);
    wx = SnapCoord(wx, grid), wy = SnapCoord(wy, grid);
    const int ix = (int)floorf(wx), iy = (int)floorf(wy);
    const float t = time_sec;
    const float sh = shoreline ? dist : 99.0f;
    const float sd = shoreline ? nw_dist : 99.0f;
    Rgb out = { 0, 0, 0 };

    switch (style) {
    case kFluidLavaV11: {
        const float mottle = Fbm(wx * 0.055f + t * 0.06f, wy * 0.055f - t * 0.03f, 3, 2101);
        const float fine = Fbm(wx * 0.22f - t * 0.08f, wy * 0.22f + t * 0.04f, 2, 2111);
        float h = 0.44f + (mottle - 0.5f) * 0.24f + (fine - 0.5f) * 0.09f;
        if (sh < 1.2f) h -= 0.26f;
        else if (sh < 2.2f) h -= (1.0f - (sh - 1.2f)) * 0.1f;
        const WorleyOut bub = Worley(wx * 0.068f, wy * 0.068f - t * 0.04f, 2121, 0.88f);
        if (bub.cell_id > 0.78f && sh > 2.2f) {
            if (bub.f1 < 0.09f && bub.dx < 0.03f && bub.dy < 0.03f) { out = kPalV11[5]; break; }
            if (bub.f1 < 0.14f) { out = kPalV11[4]; break; }
            if (bub.f1 < 0.19f && bub.dy > 0.02f) { out = kPalV11[1]; break; }
        }
        out = PaletteDither(kPalV11, 6, h, ix, iy, 0.07f);
        break;
    }
    case kFluidLavaV12: {
        const float wob = floorf(sinf(wy * 0.19f + t * 1.4f) * 1.0f + sinf(wy * 0.08f - t * 0.8f) * 0.8f + 0.5f);
        const float qx = wx + wob;
        const float cur = Fbm(qx * 0.046f + t * 0.08f, wy * 0.038f - t * 0.04f, 3, 2211);
        const float v_band = Clamp01(ModPos(wy, 224.0f) / 224.0f);
        float h = Lerp(0.32f, 0.62f, v_band) + (cur - 0.5f) * 0.28f + sinf(wy * 0.34f + cur * 2.0f + t) * 0.035f;
        const WorleyOut bub = Worley(qx * 0.064f, wy * 0.064f - t * 0.05f, 2231, 0.85f);
        if (bub.cell_id > 0.81f && sh > 2.0f) {
            if (bub.f1 < 0.09f) h = 0.92f;
            else if (bub.f1 < 0.16f) h = 0.66f;
            else if (bub.f1 < 0.21f && bub.dy > 0.0f) h = 0.18f;
        }
        if (sh < 1.3f) h -= 0.18f;
        out = PaletteDither(kPalV12, 8, h, ix, iy, 0.085f);
        break;
    }
    case kFluidLavaV13: {
        const float u = wx * 0.032f + t * 0.04f, v = wy * 0.034f - t * 0.025f;
        const float swell = Fbm(u, v, 3, 2311);
        const float wave = 0.5f + 0.5f * sinf((u * 3.1f + v * 2.0f) + swell * 3.6f);
        float h = 0.28f + swell * 0.34f + wave * 0.18f;
        const WorleyOut bub = Worley(wx * 0.055f, wy * 0.055f - t * 0.03f, 2321, 0.85f);
        if (bub.cell_id > 0.7f && sh > 2.4f && bub.f1 < 0.22f) {
            const float dome_lit = Clamp01(0.5f - (bub.dx + bub.dy) * 2.6f);
            h = Lerp(0.18f, 0.96f, dome_lit);
            if (bub.f1 > 0.17f && bub.dy > 0.03f) h = 0.06f;
        }
        if (sh < 1.1f) h -= 0.22f;
        out = PaletteDither(kPalV13, 6, h, ix, iy, 0.09f);
        break;
    }
    case kFluidLavaV14: {
        const float rip = Fbm(wx * 0.048f + t * 0.05f, wy * 0.065f, 2, 2401);
        float h = 0.56f + (rip - 0.5f) * 0.15f;
        if (shoreline) {
            h += sinf(sh * 2.5f - t * 1.6f - rip * 1.4f) * expf(-sh / 4.2f) * 0.09f;
            if (sd < 4.5f) h -= (1.0f - sd / 4.5f) * 0.34f;
            if (sh < 1.1f) h = fminf(h, 0.14f);
            else if (sh < 2.5f) h -= (1.0f - (sh - 1.1f) / 1.4f) * 0.24f;
        }
        const WorleyOut bub = Worley(wx * 0.065f, wy * 0.065f - t * 0.04f, 2421, 0.86f);
        if (bub.cell_id > 0.82f && bub.f1 < 0.11f && sh > 3.0f) h = (bub.dx + bub.dy < 0.0f) ? 0.94f : 0.72f;
        out = PaletteDither(kPalV14, 7, h, ix, iy, 0.06f);
        break;
    }
    case kFluidLavaV15: {
        const float plume = Fbm(wx * 0.038f + t * 0.05f, wy * 0.038f - t * 0.03f, 3, 2511);
        const float skin = Fbm(wx * 0.075f - t * 0.04f, wy * 0.075f + t * 0.03f, 3, 2521);
        float h = 0.36f + powf(Smoothstep(0.28f, 0.82f, plume), 1.25f) * 0.44f - (skin - 0.5f) * 0.16f;
        const int spark_t = (int)floorf(t * 2.0f);
        if (Hash2(ix, iy, 2531 + spark_t) > 0.996f && plume > 0.52f && sh > 1.8f) { out = kPalV15[8]; break; }
        if (sh < 1.3f) h -= 0.18f;
        out = PaletteDither(kPalV15, 9, h, ix, iy, 0.08f);
        break;
    }
    case kFluidLavaV16: {
        const float flow = Fbm(wx * 0.052f + t * 0.06f, wy * 0.048f, 3, 2611);
        const float grit = Fbm(wx * 0.18f, wy * 0.18f, 2, 2621);
        float h = 0.54f + (flow - 0.5f) * 0.22f + (grit - 0.5f) * 0.08f;
        const float cove = shoreline ? (1.0f - Smoothstep(0.0f, 7.0f, sh)) * 0.12f : 0.0f;
        const float fm = Fbm(wx * 0.095f + t * 0.03f, wy * 0.095f - t * 0.02f, 3, 2631);
        const WorleyOut chip = Worley(wx * 0.12f + t * 0.02f, wy * 0.12f, 2637, 0.9f);
        const int is_chip = chip.cell_id > 0.66f && chip.f1 < 0.24f && fm > 0.34f;
        if (fm + cove > 0.61f || is_chip) h = (fm + cove > 0.68f || (is_chip && chip.f1 < 0.16f)) ? 0.02f : 0.16f;
        if (sh < 0.95f && h > 0.28f) h -= 0.2f;
        out = PaletteDither(kPalV16, 7, h, ix, iy, 0.075f);
        break;
    }
    case kFluidLavaV17: {
        const float ux = wx * 0.018f + t * 0.03f, uy = wy * 0.018f - t * 0.02f;
        const float dx = (Fbm(ux * 1.15f, uy * 1.15f, 2, 2701) - 0.5f) * 1.25f;
        const float dy = (Fbm(ux * 1.15f + 12.1f, uy * 1.15f - 7.3f, 2, 2705) - 0.5f) * 1.25f;
        const float broad = Fbm(ux + dx, uy + dy, 3, 2711);
        const float micro = Fbm(wx * 0.11f, wy * 0.11f, 2, 2721);
        const WorleyOut cells = Worley((ux + dx) * 1.55f, (uy + dy) * 1.55f, 2731, 0.92f);
        const float jag = (Fbm(wx * 0.08f, wy * 0.08f, 2, 2741) - 0.5f) * 0.045f;
        const float te = fmaxf(0.0f, cells.edge + jag);
        const float tm = Smoothstep(0.32f, 0.78f, Fbm(ux * 1.2f, uy * 1.2f, 2, 2751));
        const float thread = (1.0f - Smoothstep(0.0f, 0.05f + tm * 0.035f, te)) * (0.48f + tm * 0.42f);
        float h = 0.44f + (broad - 0.5f) * 0.34f + (micro - 0.5f) * 0.08f + expf(-te * 12.0f) * 0.08f;
        h = Lerp(h, 0.06f + micro * 0.12f, thread);
        if (shoreline) {
            if (sd < 6.0f) h *= Lerp(0.7f, 1.0f, sd / 6.0f);
            h = Lerp(h * 0.78f, h, Smoothstep(0.0f, 2.8f, sh));
        }
        out = SampleRamp(kRampV17, 6, h);
        break;
    }
    case kFluidLavaV18: {
        const float def = shoreline ? expf(-sh / 12.0f) * 0.85f : 0.0f;
        const float u = (wx * 0.84f + wy * 0.54f) * 0.022f + def - t * 0.08f;
        const float v = (-wx * 0.54f + wy * 0.84f) * 0.028f;
        const float lobe = Fbm(u * 1.1f, v * 1.1f, 3, 2811);
        const float fold = 0.5f + 0.5f * sinf(u * 5.2f + sinf(v * 2.8f + lobe * 3.8f) * 1.4f + lobe * 3.2f);
        const float micro = Fbm(wx * 0.14f, wy * 0.14f, 2, 2821);
        float h = 0.28f + fold * 0.44f + (lobe - 0.5f) * 0.22f + (micro - 0.5f) * 0.08f;
        h -= powf(1.0f - fold, 3.8f) * 0.42f;
        if (shoreline) {
            if (sd < 6.0f) h -= (1.0f - sd / 6.0f) * 0.22f;
            h = Lerp(h - 0.14f, h, Smoothstep(0.0f, 3.0f, sh));
        }
        out = SampleRamp(kRampV18, 5, h);
        break;
    }
    case kFluidLavaV19: {
        const float v_depth = Clamp01(ModPos(wy, 224.0f) / 224.0f);
        const float haze = Fbm(wx * 0.026f + t * 0.04f, wy * 0.026f - t * 0.02f, 3, 2911);
        const float grain = Fbm(wx * 0.18f, wy * 0.18f, 2, 2921);
        float h = Lerp(0.4f, 0.58f, v_depth) + (haze - 0.5f) * 0.24f + (grain - 0.5f) * 0.09f;
        const WorleyOut cell = Worley(wx * 0.046f + (haze - 0.5f) * 0.35f, wy * 0.046f - t * 0.03f, 2931, 0.86f);
        if (cell.cell_id > 0.6f && sh > 3.2f) {
            const float r = 0.13f + (cell.cell_id - 0.6f) * 0.14f;
            const float u = cell.f1 / r;
            if (u < 1.0f) {
                const float crown = powf(1.0f - u * u, 0.65f);
                const float lit = Clamp01(0.55f - (cell.dx * 0.45f + cell.dy * 0.5f) / r * 0.5f);
                h = Lerp(h, 0.38f + crown * 0.42f + (lit - 0.5f) * 0.2f, crown * 0.8f);
            } else if (u < 1.65f) {
                h += sinf((u - 1.0f) * 10.5f - t * 2.2f) * expf(-(u - 1.0f) * 3.4f) * 0.11f;
            }
        }
        if (shoreline) {
            if (sd < 6.0f) h -= (1.0f - sd / 6.0f) * 0.22f;
            h = Lerp(h - 0.12f, h, Smoothstep(0.0f, 3.2f, sh));
        }
        out = SampleRamp(kRampV19, 6, h);
        break;
    }
    case kFluidLavaV01: {
        const float dx = (Fbm(wx * 0.055f, wy * 0.055f, 2, 101) - 0.5f) * 1.4f;
        const float dy = (Fbm(wx * 0.055f + 11.2f, wy * 0.055f - 6.7f, 2, 107) - 0.5f) * 1.4f;
        const WorleyOut c = Worley(wx * 0.058f + dx + t * 0.03f, wy * 0.058f + dy, 202, 0.9f);
        const float swirl = Fbm(wx * 0.1f + dx, wy * 0.1f + dy - t * 0.04f, 2, 303);
        float h = 0.14f + 0.68f * powf(Smoothstep(0.05f, 0.42f, c.edge), 0.78f) + (swirl - 0.5f) * 0.32f;
        if (sh < 1.0f) h -= 0.38f;
        else if (sh < 2.2f) h -= (1.0f - (sh - 1.0f) / 1.2f) * 0.24f;
        out = PaletteDither(kPalV01, 8, h, ix, iy, 0.09f);
        break;
    }
    case kFluidLavaV03: {
        const float wob = floorf(sinf(wy * 0.27f + t * 2.6f) * 1.6f + sinf(wy * 0.11f - t * 1.2f) * 1.2f + 0.5f);
        const float qx = wx + wob;
        const float v_grad = Clamp01(ModPos(wy, 224.0f) / 224.0f);
        const float swirl = RidgedFbm(qx * 0.085f, wy * 0.085f - t * 0.08f, 3, 712);
        float h = Lerp(0.18f, 0.72f, v_grad) + (swirl - 0.45f) * 0.48f + sinf(wy * 0.55f + t * 2.2f) * 0.06f;
        const WorleyOut bub = Worley(qx * 0.072f, wy * 0.072f - t * 0.07f, 734, 0.84f);
        if (bub.cell_id > 0.64f) {
            const float br = 0.2f + (bub.cell_id - 0.64f) * 0.26f;
            if (bub.f1 < br && bub.f1 > br - 0.065f) h = fmaxf(h, 0.85f);
            else if (bub.f1 >= br && bub.f1 < br + 0.055f) h = fminf(h, 0.34f);
            else if (bub.f1 < br * 0.42f) h = 0.96f;
        }
        if (sh < 1.1f) h -= 0.28f;
        out = PaletteDither(kPalV03, 8, h, ix, iy, 0.11f);
        break;
    }
    case kFluidLavaV05: {
        const float wn = Fbm(wx * 0.04f, wy * 0.04f, 2, 901) - 0.5f;
        const float u = wx * 0.075f + wy * 0.032f + (shoreline ? expf(-sh / 6.5f) * 2.0f : 0.0f) + wn * 3.0f - t * 0.18f;
        const float v = wy * 0.055f - wx * 0.022f;
        const float lobe = Fbm(u * 0.8f, v * 0.8f, 2, 912);
        const float phase = u * 4.4f + sinf(v * 3.1f + lobe * 4.2f) * 1.4f + lobe * 3.2f;
        const float trough = powf(Clamp01(sinf(phase) * -0.5f + 0.5f), 2.7f);
        const float zone = Smoothstep(0.28f, 0.76f, Fbm(wx * 0.032f, wy * 0.032f, 2, 923));
        float h = trough * (0.5f + 0.54f * zone) + (1.0f - trough) * 0.12f;
        if (sh < 1.1f) h *= 0.72f;
        out = PaletteDither(kPalV05, 11, h, ix, iy, 0.08f);
        break;
    }
    case kFluidLavaV08: {
        const float ux = wx * 0.028f + t * 0.02f, uy = wy * 0.028f;
        const WorleyOut cell = Worley(ux * 1.85f, uy * 1.85f, 1231, 0.92f);
        const float rope = 0.5f + 0.5f * sinf((ux * 4.5f + uy * 2.8f) + Fbm(ux, uy, 2, 1211) * 5.0f);
        const float jag = (Fbm(wx * 0.14f, wy * 0.14f, 2, 1277) - 0.5f) * 0.055f;
        const float crack_mod = Fbm(wx * 0.022f, wy * 0.022f, 2, 1251);
        const float edge_j = fmaxf(0.0f, cell.edge + jag);
        const float heat = powf(1.0f - Smoothstep(0.0f, 0.068f + crack_mod * 0.11f, edge_j), 1.4f) * Lerp(0.58f, 1.0f, Smoothstep(0.0f, 4.5f, sh));
        if (heat > 0.14f) { out = SampleRamp(kRampBlackbody, 8, Clamp01(0.2f + heat * 0.8f)); break; }
        const float sheen = Smoothstep(0.35f, 0.95f, rope) * 26.0f;
        const float bounce = expf(-edge_j * 7.2f) * (0.28f + crack_mod * 0.4f);
        out = (Rgb){
            (uint8_t)Clamp(28.0f + sheen + bounce * 130.0f, 0.0f, 255.0f),
            (uint8_t)Clamp(24.0f + sheen * 0.95f + bounce * 26.0f, 0.0f, 255.0f),
            (uint8_t)Clamp(27.0f + sheen * 1.05f + bounce * 4.0f, 0.0f, 255.0f),
        };
        break;
    }
    case kFluidLavaV09: {
        const float u0 = (wx * 0.82f + wy * 0.57f) * 0.016f - t * 0.18f;
        const float v0 = (-wx * 0.57f + wy * 0.82f) * 0.03f;
        const float streak = RidgedFbm(u0 * 2.0f, v0 * 3.2f, 3, 1311);
        const float raft_f = Fbm(u0 * 1.9f + 3.4f, v0 * 1.4f - 1.7f, 3, 1341) + (shoreline ? (1.0f - Smoothstep(1.2f, 8.0f, sh)) * 0.09f : 0.0f);
        const float is_raft = Smoothstep(0.57f, 0.65f, raft_f);
        const Rgb hot = SampleRamp(kRampBlackbody, 8, Clamp01(0.32f + streak * 0.58f));
        const float rim = 1.0f - Smoothstep(0.56f, 0.72f, raft_f);
        out = (Rgb){
            (uint8_t)Clamp(Lerp(hot.r, 26.0f + rim * 95.0f, is_raft) + 0.5f, 0.0f, 255.0f),
            (uint8_t)Clamp(Lerp(hot.g, 19.0f + rim * 22.0f, is_raft) + 0.5f, 0.0f, 255.0f),
            (uint8_t)Clamp(Lerp(hot.b, 20.0f, is_raft) + 0.5f, 0.0f, 255.0f),
        };
        break;
    }
    case kFluidLavaV20:
    default: {
        const float ux = wx * 0.032f + t * 0.04f, uy = wy * 0.036f - t * 0.025f;
        const float dx = (Fbm(ux * 1.05f, uy * 1.05f, 2, 3001) - 0.5f) * 1.25f;
        const float dy = (Fbm(ux * 1.05f + 14.3f, uy * 1.05f - 8.7f, 2, 3007) - 0.5f) * 1.25f;
        const float swell = Fbm(ux + dx, uy + dy, 3, 3011);
        const float cur = Fbm((ux + dx) * 1.85f + 4.1f, (uy + dy) * 1.2f - 2.3f, 2, 3021);
        const WorleyOut threads = Worley((ux + dx) * 1.65f, (uy + dy) * 1.65f, 3031, 0.9f);
        const float thread = (1.0f - Smoothstep(0.0f, 0.055f, threads.edge)) * Smoothstep(0.38f, 0.78f, cur) * 0.36f;
        const float v_norm = Clamp01(ModPos(wy, 224.0f) / 224.0f);
        float h = Lerp(0.38f, 0.62f, v_norm) + (swell - 0.5f) * 0.30f + (cur - 0.5f) * 0.14f - thread * 0.52f;
        const WorleyOut bub = Worley(wx * 0.064f, wy * 0.064f - t * 0.04f, 3041, 0.86f);
        if (bub.cell_id > 0.76f && sh > 2.2f && bub.f1 < 0.2f) {
            const float lit = Clamp01(0.55f - (bub.dx + bub.dy) * (1.0f / 0.2f) * 0.45f);
            h = Lerp(h, 0.26f + lit * 0.68f, Smoothstep(1.0f, 0.6f, bub.f1 / 0.2f));
        }
        if (shoreline) {
            if (sd < 6.5f) h -= (1.0f - sd / 6.5f) * 0.28f;
            const float men = (sh - 2.4f) / 1.8f;
            h += expf(-men * men) * 0.08f;
            if (sh < 1.1f) h -= (1.0f - sh / 1.1f) * 0.2f;
        }
        const int spark_t = (int)floorf(t * 2.0f);
        if (Hash2((int)floorf(wx * 2.0f), (int)floorf(wy * 2.0f), 3051 + spark_t) > 0.9985f && swell > 0.5f && sh > 1.5f) {
            out = (Rgb){ 246, 224, 152 };
            break;
        }
        out = SampleRamp(kRampV20, 7, h);
        break;
    }
    }
    return PackScaled(out.r, out.g, out.b, bright);
}

/* ---- Water ---------------------------------------------------------------------------------- */

uint32_t SoeFluidShadeWater(SoeFluidWater style, float wx, float wy, float dist, float nw_dist,
                            float time_sec, int shoreline, uint32_t base_rgb, uint32_t living_rgb, float bright)
{
    if (style == kFluidWaterVanilla) return base_rgb;
    if (style == kFluidWaterLiving && living_rgb) return living_rgb;
    const int grid = SoeFluidWaterGrid(style);
    wx = SnapCoord(wx, grid), wy = SnapCoord(wy, grid);
    const int ix = (int)floorf(wx), iy = (int)floorf(wy);
    const float t = time_sec;
    const float sh = shoreline ? dist : 99.0f;
    const float sd = shoreline ? nw_dist : 99.0f;
    Rgb out = { 0, 0, 0 };
    float live_w = 0.0f;

    switch (style) {
    case kFluidWaterVanillaGrain: {
        const float m = Fbm(wx * 0.06f + t * 0.08f, wy * 0.06f, 2, 4101);
        float h = 0.48f + (m - 0.5f) * 0.24f;
        if (sh < 1.2f) h -= 0.2f;
        out = PaletteDither(kWaterPalSnes, 7, h, ix, iy, 0.08f);
        live_w = 0.22f;
        break;
    }
    case kFluidWaterRipples: {
        const float n = Fbm(wx * 0.055f + t * 0.14f, wy * 0.09f, 2, 4201);
        const float band = 0.5f + 0.5f * sinf(wy * 0.55f + n * 4.2f + t * 1.4f);
        float h = 0.34f + band * 0.3f + (n - 0.5f) * 0.18f;
        if (sh < 1.4f && shoreline) h = fmaxf(h, 0.72f);
        if (Hash2(ix, iy, 4211 + (int)floorf(t * 2.0f)) > 0.9965f && band > 0.8f) h = 0.98f;
        out = PaletteDither(kWaterPalSnes, 7, h, ix, iy, 0.09f);
        live_w = 0.28f;
        break;
    }
    case kFluidWaterShoreShadows: {
        const float rip = Fbm(wx * 0.05f + t * 0.1f, wy * 0.065f, 2, 4301);
        float h = 0.42f + (rip - 0.5f) * 0.14f;
        if (shoreline) {
            if (sd < 4.5f) h -= (1.0f - sd / 4.5f) * 0.34f;
            if (sh < 1.2f) h = 0.92f;
            else if (sh < 3.4f) h = fmaxf(h, 0.66f - (sh - 1.2f) * 0.08f);
        }
        out = PaletteDither(kWaterPalShore, 7, h, ix, iy, 0.07f);
        live_w = 0.30f;
        break;
    }
    case kFluidWaterCaustics: {
        const float ux = wx * 0.055f + t * 0.1f, uy = wy * 0.055f + t * 0.04f;
        const WorleyOut c = Worley(ux, uy, 4401, 0.9f);
        const WorleyOut c2 = Worley(ux * 1.2f - t * 0.08f, uy * 1.2f + 5.1f, 4411, 0.9f);
        const float net = powf(1.0f - Smoothstep(0.0f, 0.24f, fminf(c.edge, c2.edge)), 1.7f);
        float h = 0.38f + net * 0.46f;
        if (shoreline) {
            if (sh < 3.5f) h += (1.0f - sh / 3.5f) * 0.18f;
            if (sd < 5.5f) h -= (1.0f - sd / 5.5f) * 0.25f;
        }
        out = SampleRamp(kWaterRampHd2d, 6, h);
        live_w = 0.45f;
        break;
    }
    case kFluidWaterDeepCobalt: {
        const float cur = Fbm(wx * 0.04f + t * 0.12f, wy * 0.055f - t * 0.04f, 3, 4501);
        const float ridge = RidgedFbm(wx * 0.065f + t * 0.08f, wy * 0.08f, 2, 4511);
        float h = 0.34f + cur * 0.34f + ridge * 0.18f;
        if (shoreline) {
            if (sh < 1.3f) h = fmaxf(h, 0.86f);
            if (sd < 6.0f) h -= (1.0f - sd / 6.0f) * 0.26f;
        }
        out = SampleRamp(kWaterRampCobalt, 5, h);
        live_w = 0.38f;
        break;
    }
    case kFluidWaterRealShallows: {
        const float swell = Fbm(wx * 0.045f + t * 0.14f, wy * 0.055f, 3, 4601);
        const float w1 = 0.5f + 0.5f * sinf(wy * 0.48f + wx * 0.12f + swell * 4.2f + t * 1.6f);
        const float w2 = 0.5f + 0.5f * sinf(wy * 0.85f - wx * 0.22f + swell * 3.1f - t * 1.1f);
        float h = 0.28f + swell * 0.22f + w1 * 0.18f + w2 * 0.08f;
        if (shoreline) {
            if (sh < 5.5f) h += (1.0f - sh / 5.5f) * 0.28f;
            if (sh < 1.1f) h = fmaxf(h, 0.94f);
            if (sd < 6.0f) h -= (1.0f - sd / 6.0f) * 0.22f;
        }
        out = SampleRamp(kWaterRampReal, 6, h);
        live_w = 0.50f;
        break;
    }
    case kFluidWaterLiving:
    case kFluidWaterHd2dLake:
    default: {
        const float ux = wx * 0.042f + t * 0.08f, uy = wy * 0.048f - t * 0.02f;
        const float swell = Fbm(ux, uy, 3, 4701);
        const float wx2 = (Fbm(ux * 1.1f + 3.7f, uy * 1.1f - 2.1f, 2, 4705) - 0.5f) * 0.85f;
        const float wy2 = (Fbm(ux * 1.1f - 5.3f, uy * 1.1f + 4.9f, 2, 4709) - 0.5f) * 0.85f;
        const WorleyOut cw = Worley((ux + wx2) * 1.35f, (uy + wy2) * 1.35f + sinf(t * 0.7f) * 0.14f, 4711, 0.9f);
        const float caust = powf(1.0f - Smoothstep(0.0f, 0.22f, cw.edge), 1.45f);
        float h = 0.38f + (swell - 0.5f) * 0.26f + caust * 0.22f;
        if (shoreline) {
            if (sh < 4.5f) h += (1.0f - sh / 4.5f) * 0.16f;
            if (sh < 1.0f) h = Lerp(h, 0.92f, 0.65f);
            if (sd < 6.0f) h -= (1.0f - sd / 6.0f) * 0.28f;
        }
        if (Hash2((int)floorf(wx * 2.0f), (int)floorf(wy * 2.0f), 4721 + (int)floorf(t * 3.0f)) > 0.9985f && caust > 0.5f) {
            out = (Rgb){ 228, 244, 255 };
            live_w = 0.25f;
            break;
        }
        out = SampleRamp(kWaterRampHd2d, 6, h);
        live_w = 0.58f;
        break;
    }
    }
    return PackBlend(out, living_rgb, live_w, bright);
}

/* ---- Waterfalls & rapids -------------------------------------------------------------------- */

uint32_t SoeFluidShadeWaterfall(SoeFluidWaterfall style, float wx, float wy, float dist, float vx, float vy,
                                float time_sec, int shoreline, uint32_t base_rgb, uint32_t living_rgb, float bright)
{
    if (style == kFluidWaterfallVanilla) return base_rgb;
    const int grid = SoeFluidWaterfallGrid(style);
    wx = SnapCoord(wx, grid), wy = SnapCoord(wy, grid);
    const int ix = (int)floorf(wx), iy = (int)floorf(wy);
    const float t = time_sec;
    const float sh = shoreline ? dist : 99.0f;
    const float speed = sqrtf(vx * vx + vy * vy);
    const float flow_coord = speed > 0.05f ? (wx * (vx / speed) + wy * (vy / speed)) : wy;
    const float across_coord = speed > 0.05f ? (-wx * (vy / speed) + wy * (vx / speed)) : wx;
    const float drop = flow_coord * 0.095f - t * 0.95f;
    Rgb out = { 0, 0, 0 };
    float live_w = 0.0f;

    switch (style) {
    case kFluidWaterfallStreaks: {
        const float col = Fbm(across_coord * 0.28f, drop * 0.38f, 2, 5101);
        const float band = 0.5f + 0.5f * sinf(flow_coord * 0.28f - t * 5.0f + col * 3.0f);
        float h = 0.26f + col * 0.52f + band * 0.18f;
        if (sh < 1.2f) h += 0.16f;
        out = PaletteDither(kFallPalSnes, 7, h, ix, iy, 0.08f);
        live_w = 0.25f;
        break;
    }
    case kFluidWaterfallFoamCascade: {
        const float churn = RidgedFbm(across_coord * 0.22f, drop * 0.45f, 3, 5201);
        float h = 0.34f + churn * 0.64f;
        if (sh < 1.8f) h = fmaxf(h, 0.86f);
        out = PaletteDither(kFallPalSnes, 7, h, ix, iy, 0.09f);
        live_w = 0.28f;
        break;
    }
    case kFluidWaterfallRealRapids: {
        const float rib = RidgedFbm(across_coord * 0.19f, drop * 0.55f, 3, 5301);
        const float spray = Fbm(across_coord * 0.36f, drop * 0.9f, 2, 5311);
        float h = 0.2f + rib * 0.58f + (spray - 0.5f) * 0.28f;
        if (sh < 2.2f) h += (1.0f - sh / 2.2f) * 0.22f;
        out = SampleRamp(kFallRampHd2d, 6, h);
        live_w = 0.42f;
        break;
    }
    case kFluidWaterfallHd2dMist:
    default: {
        const float stream = Fbm(across_coord * 0.24f, drop * 0.35f, 3, 5401);
        const float foam = powf(Smoothstep(0.48f, 0.92f, RidgedFbm(across_coord * 0.18f, drop * 0.48f, 2, 5411)), 1.3f);
        float h = 0.3f + stream * 0.36f + foam * 0.36f;
        if (sh < 2.2f) h = fmaxf(h, 0.68f - sh * 0.08f);
        if (Hash2((int)floorf(wx * 2.0f), (int)floorf(wy * 2.0f), 5421 + (int)floorf(t * 4.0f)) > 0.994f && foam > 0.4f) {
            out = (Rgb){ 240, 250, 255 };
            live_w = 0.2f;
            break;
        }
        out = SampleRamp(kFallRampHd2d, 6, h);
        live_w = 0.45f;
        break;
    }
    }
    return PackBlend(out, living_rgb, live_w, bright);
}

/* ---- Swamp, quicksand, tar & sludge --------------------------------------------------------- */

uint32_t SoeFluidShadeSwamp(SoeFluidSwamp style, float wx, float wy, float dist, float nw_dist,
                            float time_sec, int shoreline, int is_acid, int is_tar,
                            uint32_t base_rgb, uint32_t living_rgb, float bright)
{
    if (style == kFluidSwampVanilla) return base_rgb;
    if (is_tar && living_rgb && style != kFluidSwampQuicksand && style != kFluidSwampToxicSludge) return living_rgb;
    const int grid = SoeFluidSwampGrid(style);
    wx = SnapCoord(wx, grid), wy = SnapCoord(wy, grid);
    const int ix = (int)floorf(wx), iy = (int)floorf(wy);
    const float t = time_sec;
    const float sh = shoreline ? dist : 99.0f;
    const float sd = shoreline ? nw_dist : 99.0f;
    Rgb out = { 0, 0, 0 };
    float live_w = 0.0f;

    /* Acid pools in Volcano/sewer rooms default cleanly to sludge veins unless another style is forced. */
    if (is_acid && style == kFluidSwampHd2dOoze) style = kFluidSwampToxicSludge;

    switch (style) {
    case kFluidSwampMire: {
        const float bog = Fbm(wx * 0.06f + t * 0.03f, wy * 0.06f, 2, 6101);
        float h = 0.42f + (bog - 0.5f) * 0.36f;
        if (sh < 1.3f) h -= 0.2f;
        out = PaletteDither(kSwampPalSnes, 6, h, ix, iy, 0.09f);
        live_w = 0.28f;
        break;
    }
    case kFluidSwampBubblingBog: {
        const float bog = Fbm(wx * 0.055f + t * 0.03f, wy * 0.055f, 2, 6201);
        float h = 0.36f + (bog - 0.5f) * 0.28f;
        const WorleyOut b = Worley(wx * 0.075f, wy * 0.075f - t * 0.04f, 6211, 0.86f);
        if (b.cell_id > 0.72f && sh > 1.8f) {
            if (b.f1 < 0.14f) h = 0.94f;
            else if (b.f1 < 0.2f) h = 0.12f;
        }
        out = PaletteDither(kSwampPalSnes, 6, h, ix, iy, 0.08f);
        live_w = 0.26f;
        break;
    }
    case kFluidSwampQuicksand: {
        const float cx = ModPos(wx, 256.0f) - 128.0f, cy = ModPos(wy, 224.0f) - 112.0f;
        const float ang = atan2f(cy, cx) + sqrtf(cx * cx + cy * cy) * 0.045f - t * 0.35f;
        const float swirl = 0.5f + 0.5f * sinf(ang * 3.0f + Fbm(wx * 0.06f, wy * 0.06f, 2, 6301) * 3.2f);
        const float grain = Fbm(wx * 0.22f, wy * 0.22f, 2, 6311);
        float h = 0.36f + swirl * 0.34f + (grain - 0.5f) * 0.18f;
        if (sd < 5.5f) h -= (1.0f - sd / 5.5f) * 0.24f;
        out = SampleRamp(kSandRamp, 5, h);
        live_w = 0.20f;
        break;
    }
    case kFluidSwampToxicSludge: {
        const float ooze = Fbm(wx * 0.055f + t * 0.05f, wy * 0.055f - t * 0.03f, 3, 6401);
        const float vein = 1.0f - Smoothstep(0.0f, 0.24f, Worley(wx * 0.07f + t * 0.04f, wy * 0.07f, 6411, 0.9f).edge);
        float h = 0.34f + ooze * 0.36f + vein * 0.28f;
        if (sd < 5.0f) h -= (1.0f - sd / 5.0f) * 0.22f;
        out = SampleRamp(kSludgeRamp, 6, h);
        live_w = is_acid ? 0.0f : 0.25f;
        break;
    }
    case kFluidSwampHd2dOoze:
    default: {
        const float bog = Fbm(wx * 0.048f + t * 0.03f, wy * 0.048f - t * 0.02f, 3, 6501);
        const float algae = RidgedFbm(wx * 0.075f, wy * 0.075f + t * 0.02f, 2, 6511);
        float h = 0.34f + bog * 0.32f + algae * 0.2f;
        const WorleyOut b = Worley(wx * 0.072f, wy * 0.072f - t * 0.03f, 6521, 0.88f);
        if (b.cell_id > 0.78f && b.f1 < 0.14f && sh > 2.0f) h = 0.88f;
        if (shoreline) {
            if (sd < 5.5f) h -= (1.0f - sd / 5.5f) * 0.26f;
            if (sh < 1.2f) h -= 0.16f;
        }
        out = SampleRamp(kSwampRampHd2d, 6, h);
        live_w = 0.42f;
        break;
    }
    }
    return PackBlend(out, living_rgb, live_w, bright);
}
