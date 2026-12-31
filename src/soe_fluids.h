/*
 * Fluids (docs/mods/fluids.md, docs/fluids/README.md): selectable looks for lava (default V20), water,
 * waterfalls & rapids, and swamp / quicksand / sludge.
 *
 * Presentation only: reads WRAM and PPU registers read-only, writes no guest state.
 * Works natively inside 3D maps (preserving reflections, wader ripples, ambient lava heat lighting)
 * and standalone in 2D / Widescreen mode via SoeFluidsEndFrame.
 */
#ifndef SOE_FLUIDS_H
#define SOE_FLUIDS_H

#include <stdint.h>

#include "soe_fluids_shaders.h"

int SoeFluidsOn(void);
SoeFluidLava SoeFluidsLava(void);
SoeFluidWater SoeFluidsWater(void);
SoeFluidWaterfall SoeFluidsWaterfall(void);
SoeFluidSwamp SoeFluidsSwamp(void);
int SoeFluidsShoreline(void);
int SoeFluidsAnimate(void);
/* Nonzero when Fluids owns lava/acid surface painting (not classic_glow). */
int SoeFluidsLavaPaints(void);

/* From prepare_frame: records current frame width for standalone 2D post-processing. */
void SoeFluidsPrepareFrame(int frame_w);
/* From end_sim_frame, after SoeMaps3dEndFrame: shades fluids in 2D/Widescreen when 3D maps did not draw. */
void SoeFluidsEndFrame(uint8_t *field, unsigned number);

#endif
