/*
 * Whole sprites (docs/mods/whole-sprites.md): the switch. The game puts no part of a sprite into OAM that lies past the right border of
 * its 4:3 picture, and nobody who lies outside it altogether; where the picture goes on, in widescreen and in the 3D maps, people and things
 * ended there. While this is on, the missing part is made from what the game holds in memory (src/soe_memory_sprites.c), in the
 * margins of the flat picture by src/soe_ws_sprites.c and in the 3D maps by src/soe_maps3d.c.
 *
 * Presentation only: reads WRAM and the ROM, writes nothing. SOE_WHOLE_SPRITES=0|1 and SOE_WHOLE_SPRITES_INACTIVE=none|grey|colour win over
 * the launcher (tests).
 */
#include "soe_whole_sprites.h"

#include <stdlib.h>
#include <string.h>

#include "mod_runtime.h"

static const char kModPackage[] = "soe.enhancement.whole_sprites", kModFeature[] = "whole_sprites";

static int s_on;
static SoeWsLook s_inactive;

static SoeWsLook Look(const char *v) { return !strcmp(v, "none") ? kSoeWsNone : !strcmp(v, "colour") ? kSoeWsColour : kSoeWsGrey; }

static void Read(int on)
{
    const char *env = getenv("SOE_WHOLE_SPRITES"), *inactive = getenv("SOE_WHOLE_SPRITES_INACTIVE");
    char v[16] = "";
    s_on = env && *env ? strcmp(env, "0") != 0 : on;
    if (on && !snes_mod_runtime_feature_option_value_c(kModPackage, kModFeature, "inactive", v, sizeof v)) v[0] = 0;
    s_inactive = Look(inactive && *inactive ? inactive : v);
}

/* Without the launcher the environment alone may switch it on. */
static int s_asked;
static void Known(void) { if (!s_asked++ && !s_on) Read(0); }

int SoeWholeSprites(void) { Known(); return s_on; }
SoeWsLook SoeWholeSpritesInactive(void) { Known(); return s_on ? s_inactive : kSoeWsNone; }

static void ModReset(void) { s_on = s_asked = 0; }
static void ModActivate(void) { Read(1); }

SNES_MOD_CONSTRUCTOR(soe_register_whole_sprites_plugin)
{
    (void)snes_mod_register_reset_callback(ModReset);
    (void)snes_mod_register_presentation_plugin("soe.whole_sprites", ModActivate);
}
