/*
 * Unit tests for the pure C11 fluid shaders (src/soe_fluids_shaders.c). No ROM, no framework.
 */
#include "soe_fluids_shaders.h"

#include <assert.h>
#include <stdio.h>

static int Luma(uint32_t c)
{
    const int r = (int)(c >> 16 & 255), g = (int)(c >> 8 & 255), b = (int)(c & 255);
    return (r * 30 + g * 59 + b * 11) / 100;
}

int main(void)
{
    const uint32_t kLavaBase = 0xFFC16929u;
    const uint32_t kWaterBase = 0xFF295AA5u;
    const uint32_t kFallBase = 0xFF4A98C8u;
    const uint32_t kSwampBase = 0xFF1D582Cu;

    /* Vanilla pass-through preserves exact base pixel. */
    assert(SoeFluidShadeLava(kFluidLavaVanilla, 12.0f, 34.0f, 8.0f, 8.0f, 1.0f, 1, kLavaBase, 1.0f) == kLavaBase);
    assert(SoeFluidShadeLava(kFluidLavaClassicGlow, 12.0f, 34.0f, 8.0f, 8.0f, 1.0f, 1, kLavaBase, 1.0f) == kLavaBase);
    assert(SoeFluidShadeWater(kFluidWaterVanilla, 12.0f, 34.0f, 8.0f, 8.0f, 1.0f, 1, kWaterBase, 0, 1.0f) == kWaterBase);
    assert(SoeFluidShadeWaterfall(kFluidWaterfallVanilla, 12.0f, 34.0f, 8.0f, 0.0f, 1.0f, 1.0f, 1, kFallBase, 0, 1.0f) == kFallBase);
    assert(SoeFluidShadeSwamp(kFluidSwampVanilla, 12.0f, 34.0f, 8.0f, 8.0f, 1.0f, 1, 0, 0, kSwampBase, 0, 1.0f) == kSwampBase);

    /* Every preset outputs opaque pixels and honors bright = 0. */
    for (int s = 0; s < kFluidLavaCount; s++) {
        const uint32_t c = SoeFluidShadeLava((SoeFluidLava)s, 100.5f, 80.5f, 10.0f, 12.0f, 2.5f, 1, kLavaBase, 1.0f);
        assert((c & 0xFF000000u) == 0xFF000000u);
        if (s != kFluidLavaVanilla && s != kFluidLavaClassicGlow) {
            const uint32_t dark = SoeFluidShadeLava((SoeFluidLava)s, 100.5f, 80.5f, 10.0f, 12.0f, 2.5f, 1, kLavaBase, 0.0f);
            assert(dark == 0xFF000000u);
        }
    }
    for (int s = 0; s < kFluidWaterCount; s++) {
        const uint32_t c = SoeFluidShadeWater((SoeFluidWater)s, 64.0f, 48.0f, 10.0f, 12.0f, 1.5f, 1, kWaterBase, 0, 1.0f);
        assert((c & 0xFF000000u) == 0xFF000000u);
        const uint32_t live = SoeFluidShadeWater((SoeFluidWater)s, 64.0f, 48.0f, 10.0f, 12.0f, 1.5f, 1, kWaterBase, 0xFF336699u, 1.0f);
        assert((live & 0xFF000000u) == 0xFF000000u);
        if (s == kFluidWaterLiving) assert(live == 0xFF336699u);
    }
    for (int s = 0; s < kFluidWaterfallCount; s++) {
        const uint32_t c = SoeFluidShadeWaterfall((SoeFluidWaterfall)s, 32.0f, 96.0f, 6.0f, 0.0f, 1.0f, 1.0f, 1, kFallBase, 0, 1.0f);
        assert((c & 0xFF000000u) == 0xFF000000u);
    }
    for (int s = 0; s < kFluidSwampCount; s++) {
        const uint32_t c = SoeFluidShadeSwamp((SoeFluidSwamp)s, 48.0f, 48.0f, 8.0f, 8.0f, 1.0f, 1, 0, 0, kSwampBase, 0, 1.0f);
        assert((c & 0xFF000000u) == 0xFF000000u);
    }

    /* V20 stays anchored in calm terracotta (never blown-out bright yellow), and NW overhangs darken it. */
    long sum_r = 0, sum_g = 0, sum_b = 0, count = 0;
    long edge_luma = 0, open_luma = 0;
    for (int y = 0; y < 64; y++) {
        for (int x = 0; x < 64; x++) {
            const uint32_t c = SoeFluidShadeLava(kFluidLavaV20, (float)(x * 3), (float)(y * 3), 12.0f, 16.0f, 0.5f, 1, kLavaBase, 1.0f);
            sum_r += (int)(c >> 16 & 255);
            sum_g += (int)(c >> 8 & 255);
            sum_b += (int)(c & 255);
            open_luma += Luma(c);
            edge_luma += Luma(SoeFluidShadeLava(kFluidLavaV20, (float)(x * 3), (float)(y * 3), 2.0f, 1.5f, 0.5f, 1, kLavaBase, 1.0f));
            count++;
        }
    }
    const long mr = sum_r / count, mg = sum_g / count, mb = sum_b / count;
    assert(mr >= 150 && mr <= 225);
    assert(mg >= 75 && mg <= 155);
    assert(mb >= 20 && mb <= 85);
    assert(mr > mg && mg > mb);
    assert(edge_luma < open_luma);

    /* Distinct styles produce distinct output. */
    assert(SoeFluidShadeLava(kFluidLavaV20, 80.0f, 80.0f, 12.0f, 12.0f, 0.0f, 1, kLavaBase, 1.0f)
        != SoeFluidShadeLava(kFluidLavaV08, 80.0f, 80.0f, 12.0f, 12.0f, 0.0f, 1, kLavaBase, 1.0f));

    printf("ok   fluids shaders: %d lava, %d water, %d waterfall, %d swamp (v20 mean RGB %ld,%ld,%ld)\n",
           kFluidLavaCount, kFluidWaterCount, kFluidWaterfallCount, kFluidSwampCount, mr, mg, mb);
    return 0;
}
