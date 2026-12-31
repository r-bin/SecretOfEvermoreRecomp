/*
 * Pure C11 procedural fluid shaders for the Fluids mod (docs/fluids/README.md, docs/mods/fluids.md).
 * Zero framework, WRAM, or platform dependencies so unit tests link and exercise every preset directly.
 */
#ifndef SOE_FLUIDS_SHADERS_H
#define SOE_FLUIDS_SHADERS_H

#include <stdint.h>

typedef enum SoeFluidLava {
    kFluidLavaV20 = 0,
    kFluidLavaVanilla,
    kFluidLavaClassicGlow,
    kFluidLavaV11,
    kFluidLavaV12,
    kFluidLavaV13,
    kFluidLavaV14,
    kFluidLavaV15,
    kFluidLavaV16,
    kFluidLavaV17,
    kFluidLavaV18,
    kFluidLavaV19,
    kFluidLavaV01,
    kFluidLavaV03,
    kFluidLavaV05,
    kFluidLavaV08,
    kFluidLavaV09,
    kFluidLavaCount
} SoeFluidLava;

typedef enum SoeFluidWater {
    kFluidWaterHd2dLake = 0,
    kFluidWaterLiving,
    kFluidWaterVanilla,
    kFluidWaterVanillaGrain,
    kFluidWaterRipples,
    kFluidWaterShoreShadows,
    kFluidWaterCaustics,
    kFluidWaterDeepCobalt,
    kFluidWaterRealShallows,
    kFluidWaterCount
} SoeFluidWater;

typedef enum SoeFluidWaterfall {
    kFluidWaterfallHd2dMist = 0,
    kFluidWaterfallVanilla,
    kFluidWaterfallStreaks,
    kFluidWaterfallFoamCascade,
    kFluidWaterfallRealRapids,
    kFluidWaterfallCount
} SoeFluidWaterfall;

typedef enum SoeFluidSwamp {
    kFluidSwampHd2dOoze = 0,
    kFluidSwampVanilla,
    kFluidSwampMire,
    kFluidSwampBubblingBog,
    kFluidSwampQuicksand,
    kFluidSwampToxicSludge,
    kFluidSwampCount
} SoeFluidSwamp;

/* Target world-space pixel snapping: 0 = native, 1 = SNES 1x, 2 = half-SNES 2x. */
int SoeFluidLavaGrid(SoeFluidLava style);
int SoeFluidWaterGrid(SoeFluidWater style);
int SoeFluidWaterfallGrid(SoeFluidWaterfall style);
int SoeFluidSwampGrid(SoeFluidSwamp style);

/* Returns opaque 0xFFRRGGBB. `base_rgb` is the game's original pixel; `living_rgb` is 3D maps' height-field dot (0 in standalone 2D mode). */
uint32_t SoeFluidShadeLava(SoeFluidLava style, float wx, float wy, float dist, float nw_dist,
                           float time_sec, int shoreline, uint32_t base_rgb, float bright);

uint32_t SoeFluidShadeWater(SoeFluidWater style, float wx, float wy, float dist, float nw_dist,
                            float time_sec, int shoreline, uint32_t base_rgb, uint32_t living_rgb, float bright);

uint32_t SoeFluidShadeWaterfall(SoeFluidWaterfall style, float wx, float wy, float dist, float vx, float vy,
                                float time_sec, int shoreline, uint32_t base_rgb, uint32_t living_rgb, float bright);

uint32_t SoeFluidShadeSwamp(SoeFluidSwamp style, float wx, float wy, float dist, float nw_dist,
                            float time_sec, int shoreline, int is_acid, int is_tar,
                            uint32_t base_rgb, uint32_t living_rgb, float bright);

#endif
