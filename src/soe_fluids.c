/*
 * Fluids (docs/mods/fluids.md, docs/fluids/README.md): trusted presentation plugin `soe.fluids`
 * for package `soe.enhancement.fluids`.
 *
 * Presentation only: reads WRAM and PPU registers, writes nothing to guest memory.
 * Environment overrides win over the launcher (tests and headless runs):
 *   SOE_FLUIDS=0|1
 *   SOE_FLUIDS_LAVA=v20|vanilla|classic_glow|v11..v19|v01|v03|v05|v08|v09
 *   SOE_FLUIDS_WATER=hd2d_lake|living|vanilla|vanilla_grain|ripples|shore_shadows|caustics|deep_cobalt|real_shallows
 *   SOE_FLUIDS_WATERFALL=hd2d_mist|vanilla|streaks|foam_cascade|real_rapids
 *   SOE_FLUIDS_SWAMP=hd2d_ooze|vanilla|mire|bubbling_bog|quicksand|toxic_sludge
 *   SOE_FLUIDS_SHORELINE=0|1
 *   SOE_FLUIDS_ANIMATE=0|1
 */
#include "soe_fluids.h"

#include <stdlib.h>
#include <string.h>

#include "common_rtl.h"
#include "mod_runtime.h"
#include "snes/ppu.h"
#include "soe_hud.h"
#include "soe_maps3d.h"

static const char kModPackage[] = "soe.enhancement.fluids";
static const char kModFeature[] = "fluids";

enum {
    kLines = 224,
    kRoomId = 0x0ADB,
    kRoomCellsW = 0x08EE,
    kScrollBg2H = 0x0112,
    kScrollBg2V = 0x0114,
    kLimitLeft = 0x23E9,
    kLimitRight = 0x23ED,
    kCameraMode = 0x241F,
    kBitWater = 1,
    kBitLava = 2,
    kBitWaterfall = 4,
    kBitSwamp = 8,
    kCatNone = 0,
    kCatWater = 1,
    kCatLava = 2,
    kCatWaterfall = 3,
    kCatSwamp = 4,
};

static struct {
    int on, asked, shoreline, animate, frame_w;
    SoeFluidLava lava;
    SoeFluidWater water;
    SoeFluidWaterfall waterfall;
    SoeFluidSwamp swamp;
} s = { .shoreline = 1, .animate = 1, .frame_w = 256 };

static int ParseBool(const char *v, int fallback)
{
    if (!v || !*v) return fallback;
    if (!strcmp(v, "0") || !strcmp(v, "false") || !strcmp(v, "off")) return 0;
    if (!strcmp(v, "1") || !strcmp(v, "true") || !strcmp(v, "on")) return 1;
    return fallback;
}

static SoeFluidLava ParseLava(const char *v)
{
    if (!v || !*v) return kFluidLavaV20;
    if (!strcmp(v, "vanilla")) return kFluidLavaVanilla;
    if (!strcmp(v, "classic_glow")) return kFluidLavaClassicGlow;
    if (!strcmp(v, "v11")) return kFluidLavaV11;
    if (!strcmp(v, "v12")) return kFluidLavaV12;
    if (!strcmp(v, "v13")) return kFluidLavaV13;
    if (!strcmp(v, "v14")) return kFluidLavaV14;
    if (!strcmp(v, "v15")) return kFluidLavaV15;
    if (!strcmp(v, "v16")) return kFluidLavaV16;
    if (!strcmp(v, "v17")) return kFluidLavaV17;
    if (!strcmp(v, "v18")) return kFluidLavaV18;
    if (!strcmp(v, "v19")) return kFluidLavaV19;
    if (!strcmp(v, "v01")) return kFluidLavaV01;
    if (!strcmp(v, "v03")) return kFluidLavaV03;
    if (!strcmp(v, "v05")) return kFluidLavaV05;
    if (!strcmp(v, "v08")) return kFluidLavaV08;
    if (!strcmp(v, "v09")) return kFluidLavaV09;
    return kFluidLavaV20;
}

static SoeFluidWater ParseWater(const char *v)
{
    if (!v || !*v) return kFluidWaterHd2dLake;
    if (!strcmp(v, "living")) return kFluidWaterLiving;
    if (!strcmp(v, "vanilla")) return kFluidWaterVanilla;
    if (!strcmp(v, "vanilla_grain")) return kFluidWaterVanillaGrain;
    if (!strcmp(v, "ripples")) return kFluidWaterRipples;
    if (!strcmp(v, "shore_shadows")) return kFluidWaterShoreShadows;
    if (!strcmp(v, "caustics")) return kFluidWaterCaustics;
    if (!strcmp(v, "deep_cobalt")) return kFluidWaterDeepCobalt;
    if (!strcmp(v, "real_shallows")) return kFluidWaterRealShallows;
    return kFluidWaterHd2dLake;
}

static SoeFluidWaterfall ParseWaterfall(const char *v)
{
    if (!v || !*v) return kFluidWaterfallHd2dMist;
    if (!strcmp(v, "vanilla")) return kFluidWaterfallVanilla;
    if (!strcmp(v, "streaks")) return kFluidWaterfallStreaks;
    if (!strcmp(v, "foam_cascade")) return kFluidWaterfallFoamCascade;
    if (!strcmp(v, "real_rapids")) return kFluidWaterfallRealRapids;
    return kFluidWaterfallHd2dMist;
}

static SoeFluidSwamp ParseSwamp(const char *v)
{
    if (!v || !*v) return kFluidSwampHd2dOoze;
    if (!strcmp(v, "vanilla")) return kFluidSwampVanilla;
    if (!strcmp(v, "mire")) return kFluidSwampMire;
    if (!strcmp(v, "bubbling_bog")) return kFluidSwampBubblingBog;
    if (!strcmp(v, "quicksand")) return kFluidSwampQuicksand;
    if (!strcmp(v, "toxic_sludge")) return kFluidSwampToxicSludge;
    return kFluidSwampHd2dOoze;
}

static const char *Opt(int on, const char *id, const char *env, char *buf, size_t size)
{
    const char *e = getenv(env);
    if (e && *e) return e;
    if (on && snes_mod_runtime_feature_option_value_c(kModPackage, kModFeature, id, buf, size)) return buf;
    return "";
}

static void Read(int on)
{
    const char *env = getenv("SOE_FLUIDS");
    char b[32];
    s.on = env && *env ? strcmp(env, "0") != 0 : on;
    s.lava = ParseLava(Opt(on, "lava", "SOE_FLUIDS_LAVA", b, sizeof b));
    s.water = ParseWater(Opt(on, "water", "SOE_FLUIDS_WATER", b, sizeof b));
    s.waterfall = ParseWaterfall(Opt(on, "waterfall", "SOE_FLUIDS_WATERFALL", b, sizeof b));
    s.swamp = ParseSwamp(Opt(on, "swamp", "SOE_FLUIDS_SWAMP", b, sizeof b));
    s.shoreline = ParseBool(Opt(on, "shoreline", "SOE_FLUIDS_SHORELINE", b, sizeof b), 1);
    s.animate = ParseBool(Opt(on, "animate", "SOE_FLUIDS_ANIMATE", b, sizeof b), 1);
}

static void Known(void)
{
    if (!s.asked++ && !s.on) Read(0);
}

int SoeFluidsOn(void) { Known(); return s.on; }
SoeFluidLava SoeFluidsLava(void) { Known(); return s.lava; }
SoeFluidWater SoeFluidsWater(void) { Known(); return s.water; }
SoeFluidWaterfall SoeFluidsWaterfall(void) { Known(); return s.waterfall; }
SoeFluidSwamp SoeFluidsSwamp(void) { Known(); return s.swamp; }
int SoeFluidsShoreline(void) { Known(); return s.shoreline; }
int SoeFluidsAnimate(void) { Known(); return s.animate; }
int SoeFluidsLavaPaints(void) { Known(); return s.on && s.lava != kFluidLavaClassicGlow; }

static void ModReset(void)
{
    const int fw = s.frame_w;
    memset(&s, 0, sizeof s);
    s.shoreline = 1, s.animate = 1, s.frame_w = fw > 0 ? fw : 256;
}

static void ModActivate(void) { Read(1); }

SNES_MOD_CONSTRUCTOR(soe_register_fluids_plugin)
{
    (void)snes_mod_register_reset_callback(ModReset);
    (void)snes_mod_register_presentation_plugin("soe.fluids", ModActivate);
}

/* ---- Standalone 2D / Widescreen frame pass -------------------------------------------------- */

static uint16_t W(uint32_t a) { return (uint16_t)(g_ram[a] | g_ram[a + 1] << 8); }

static int DrawnScroll(uint16_t reg, uint16_t shadow)
{
    return (int16_t)shadow + (int)((reg - shadow + 512) & 1023) - 512;
}

static int IsFieldFrame(void)
{
    if (!g_ppu || PPU_forcedBlank(g_ppu) || PPU_brightness(g_ppu) == 0) return 0;
    if (g_ppu->bgmode != 0x39 || g_ppu->bgXsc[0] != 0x00 || g_ppu->bgXsc[1] != 0x04 ||
        g_ppu->bgXsc[2] != 0x08 || (g_ppu->bgTileAdr & 0xFF) != 0x22)
        return 0;
    const int left = (int16_t)W(kLimitLeft), right = (int16_t)W(kLimitRight), mode = W(kCameraMode);
    return (mode == 0 || mode == 2) && right - left >= 256 && g_ram[kRoomCellsW] != 0;
}

static int RoomFluidMask(int room)
{
    switch (room) {
    case 0x3B: case 0x3C: case 0x3D: case 0x3F: case 0x52:
        return kBitLava;
    case 0x0B: case 0x4C: case 0x69: case 0x6B:
        return kBitWater | kBitWaterfall;
    case 0x6A:
        return kBitWaterfall;
    case 0x01: case 0x12: case 0x40: case 0x59: case 0x65: case 0x66: case 0x67: case 0x79:
        return kBitSwamp;
    case 0x5A:
        return kBitWater | kBitSwamp;
    case 0x04: case 0x05: case 0x06: case 0x07: case 0x1F: case 0x21: case 0x2F:
    case 0x4B: case 0x4F: case 0x53: case 0x68: case 0x6D:
        return kBitWater;
    default:
        return 0;
    }
}

static uint8_t ClassifyPixel(int r, int g, int b, int allowed)
{
    if (allowed & kBitLava) {
        const int warm = r >= 156 && g >= 62 && b <= 132 && (r - b) >= 88 && (r - g) >= 14 && (r - g) <= 146 && g >= b + 20;
        const int bubble = r >= 208 && g >= 156 && b >= 68 && b <= 152 && (r - b) >= 72 && g >= b + 40;
        if (warm || bubble) return kCatLava;
    }
    if (allowed & kBitWaterfall) {
        if (b >= 155 && g >= 115 && b >= g && (b - r) >= 24 && r <= 208) return kCatWaterfall;
    }
    if (allowed & kBitWater) {
        if (b >= 92 && b > r + 24 && b >= g + 10 && g >= 40 && r <= 120) return kCatWater;
    }
    if (allowed & kBitSwamp) {
        const int bog = g >= 58 && g <= 165 && b <= 78 && r <= 118 && g > r + 14 && g >= b + 12;
        const int sludge = g >= 104 && r >= 70 && r <= 145 && b <= 96 && g > r + 12 && g > b + 28;
        const int sand = r >= 132 && r <= 220 && g >= 112 && g <= 192 && b >= 76 && b <= 150 && (r - b) >= 34 && (r - g) >= 6 && (r - g) <= 38;
        if (bog || sludge || sand) return kCatSwamp;
    }
    return kCatNone;
}

void SoeFluidsPrepareFrame(int frame_w)
{
    if (frame_w >= 256) s.frame_w = frame_w;
}

void SoeFluidsEndFrame(uint8_t *field, unsigned number)
{
    static uint8_t *s_mask;
    static float *s_shore, *s_shadow;
    static size_t s_cap;

    if (!field || !SoeFluidsOn() || SoeMaps3dDrewFrame() || !IsFieldFrame()) return;
    const int room = g_ram[kRoomId];
    int allowed = RoomFluidMask(room);
    if (!allowed) return;
    if (s.water == kFluidWaterVanilla) allowed &= ~kBitWater;
    if (s.lava == kFluidLavaVanilla || s.lava == kFluidLavaClassicGlow) allowed &= ~kBitLava;
    if (s.waterfall == kFluidWaterfallVanilla) allowed &= ~kBitWaterfall;
    if (s.swamp == kFluidSwampVanilla) allowed &= ~kBitSwamp;
    if (!allowed) return;

    const int w = s.frame_w >= 256 ? s.frame_w : 256, h = kLines;
    const size_t total = (size_t)w * (size_t)h;
    if (total > s_cap) {
        free(s_mask), free(s_shore), free(s_shadow);
        s_mask = malloc(total), s_shore = malloc(total * sizeof *s_shore), s_shadow = malloc(total * sizeof *s_shadow);
        s_cap = s_mask && s_shore && s_shadow ? total : 0;
        if (!s_cap) return;
    }

    uint32_t *px = (uint32_t *)(void *)field;
    const int hud_from = SoeHudCapturedFrom();
    const int protect_hud = hud_from >= kLines;
    const int hud_y = protect_hud ? (int)(h * 0.875f) : h;
    const int hud_left = (int)(w * 0.42f), hud_right = (int)(w * 0.58f);

    int hits = 0;
    for (int y = 0; y < h; y++) {
        const size_t row = (size_t)y * (size_t)w;
        const int in_hud = y >= hud_y;
        for (int x = 0; x < w; x++) {
            if (in_hud && (x < hud_left || x >= hud_right)) { s_mask[row + x] = kCatNone; continue; }
            const uint32_t c = px[row + x];
            const uint8_t cat = ClassifyPixel((int)(c >> 16 & 255), (int)(c >> 8 & 255), (int)(c & 255), allowed);
            s_mask[row + x] = cat;
            if (cat) hits++;
        }
    }
    if (!hits) return;

    if (s.shoreline) {
        const float kMaxD = 14.0f;
        for (int y = 0; y < h; y++) {
            const size_t row = (size_t)y * (size_t)w;
            for (int x = 0; x < w; x++) {
                const size_t i = row + (size_t)x;
                if (!s_mask[i]) { s_shore[i] = 0.0f, s_shadow[i] = 0.0f; continue; }
                float d = kMaxD, sd = kMaxD;
                if (y > 0 && s_shore[i - (size_t)w] + 1.0f < d) d = s_shore[i - (size_t)w] + 1.0f;
                if (x > 0 && s_shore[i - 1] + 1.0f < d) d = s_shore[i - 1] + 1.0f;
                if (y > 0 && s_shadow[i - (size_t)w] + 1.05f < sd) sd = s_shadow[i - (size_t)w] + 1.05f;
                if (x > 0 && s_shadow[i - 1] + 1.65f < sd) sd = s_shadow[i - 1] + 1.65f;
                s_shore[i] = d, s_shadow[i] = sd;
            }
        }
        for (int y = h - 1; y >= 0; y--) {
            const size_t row = (size_t)y * (size_t)w;
            for (int x = w - 1; x >= 0; x--) {
                const size_t i = row + (size_t)x;
                if (!s_mask[i]) continue;
                float d = s_shore[i];
                if (y + 1 < h && s_shore[i + (size_t)w] + 1.0f < d) d = s_shore[i + (size_t)w] + 1.0f;
                if (x + 1 < w && s_shore[i + 1] + 1.0f < d) d = s_shore[i + 1] + 1.0f;
                s_shore[i] = d;
            }
        }
    }

    const int extra = (w - 256) / 2;
    const float cam_x = (float)(DrawnScroll(g_ppu->hScroll[1], W(kScrollBg2H)) - extra);
    const float cam_y = (float)DrawnScroll(g_ppu->vScroll[1], W(kScrollBg2V));
    const float t = s.animate ? (float)(number % 360000u) / 60.0f : 0.0f;
    const float bright = (float)PPU_brightness(g_ppu) / 15.0f;

    for (int y = 0; y < h; y++) {
        const size_t row = (size_t)y * (size_t)w;
        const float wy = cam_y + (float)y;
        for (int x = 0; x < w; x++) {
            const size_t i = row + (size_t)x;
            const uint8_t cat = s_mask[i];
            if (!cat) continue;
            const float wx = cam_x + (float)x;
            const float sh = s.shoreline ? s_shore[i] : 99.0f;
            const float sd = s.shoreline ? s_shadow[i] : 99.0f;
            const uint32_t base = px[i];
            if (cat == kCatLava) px[i] = SoeFluidShadeLava(s.lava, wx, wy, sh, sd, t, s.shoreline, base, bright);
            else if (cat == kCatWater) px[i] = SoeFluidShadeWater(s.water, wx, wy, sh, sd, t, s.shoreline, base, 0, bright);
            else if (cat == kCatWaterfall) px[i] = SoeFluidShadeWaterfall(s.waterfall, wx, wy, sh, 0.0f, 1.0f, t, s.shoreline, base, 0, bright);
            else px[i] = SoeFluidShadeSwamp(s.swamp, wx, wy, sh, sd, t, s.shoreline, 0, room == 0x67, base, 0, bright);
        }
    }
}
