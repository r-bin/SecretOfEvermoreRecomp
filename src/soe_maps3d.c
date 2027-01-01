/*
 * 3D maps: the mod itself (docs/mods/maps3d.md): when it draws, what it reads, and how the picture is put together.
 *
 *   room       a room with a profile (soe_maps3d_profiles.c) becomes a model, built again whenever a cell of its grid
 *              changes (an opened gourd). Its textures are painted every frame from VRAM and CGRAM: animation and fades
 *              follow by themselves. Every other room gets a shape by a general rule (soe_maps3d_world.c).
 *   camera     the game's scroll, never turned; it only gets depth (option Depth)
 *   characters stay the game's flat sprites. Which of their dots show is the PPU's rule (OAM order, priorities), so
 *              whatever hid a character in the game still hides them; each dot stands above its owner's feet.
 *   light      flames, lava, shots and spells are found and followed here, the rays are in soe_maps3d_light.c
 *   windows    BG3 (HUD, dialogue) and sprites without an owner stay where the game put them
 *
 * The field gets the picture at the game's resolution (dumps, screenshots, the other mods draw on it); the window gets it
 * sharper, through the host's present_frame, with whatever the other mods drew since on top.
 *
 *   flights    the Mode 7 world becomes a landscape of its own (soe_maps3d_flight.c); only its registers are read here
 *
 * Anything else (menus with other modes, a room being loaded, a room that does not look as its profile says) is left
 * as the game draws it. Test overrides: SOE_MAPS3D=0|1, SOE_MAPS3D_DEPTH=2d|subtle|normal|strong (2d, or flat: the game's own
 * projection: with SOE_MAPS3D_LIGHT=off it must equal the vanilla picture), SOE_MAPS3D_LIGHT=off|soft|dramatic,
 * SOE_MAPS3D_DEBUG=1 (the keys), SOE_MAPS3D_VIEW=game|grid|shape|bones, SOE_MAPS3D_COLLISION=on, SOE_MAPS3D_DECORATION, _WIDGETS and _CANOPY=normal|marked|hidden,
 * SOE_MAPS3D_LAMPS=on, SOE_MAPS3D_KEYS=<frame>:<key>,... (0 is the tenth, 11 the one right of it),
 * SOE_MAPS3D_WEATHER, _SUN, _THUNDER and so on: one for each option of the weather and the air (Wish), SOE_MAPS3D_SEED=<n> the same weather each time,
 * SOE_MAPS3D_ROOMS=every|handmade, SOE_MAPS3D_FLIGHTS=3d|plane|off (plane: the game's bare ground through our camera), SOE_MAPS3D_SCALE=1..4 (dots per game pixel), SOE_MAPS3D_LOG=1|2,
 * SOE_MAPS3D_SHOT=<dir> with SOE_MAPS3D_SHOT_FRAMES=<n,n,...>: <n>-{game,field,window,present}-<width>.bgrx; SOE_MAPS3D_SHOT_KINDS=game,window only these,
 * SOE_MAPS3D_TRACK=<file>: what the camera and everybody did, a line a frame (soe_maps3d_camera.h), SOE_MAPS3D_FRAMES=<from>-<to>,... only these frames, SOE_MAPS3D_BARE=<n> without light and every n-th drawn.
 */
#include "soe_maps3d.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common_rtl.h"
#include "desktop/sdl_compat.h"
#include "mod_runtime.h"
#include "snes/ppu.h"
#include "snes_osd.h"
#include "soe_debug_overlay.h"
#include "soe_hud.h"
#include "soe_maps3d_lava.h"
#include "soe_maps3d_faces.h"
#include "soe_maps3d_light.h"
#include "soe_maps3d_beam.h"
#include "soe_maps3d_mirror.h"
#include "soe_combat_rng.h"
#include "soe_maps3d_bones.h"
#include "soe_maps3d_parts.h"
#include "soe_maps3d_camera.h"
#include "soe_maps3d_flight.h"
#include "soe_maps3d_smoke.h"
#include "soe_maps3d_model.h"
#include "soe_maps3d_props.h"
#include "soe_maps3d_rides.h"
#include "soe_maps3d_water.h"
#include "soe_maps3d_weather.h"
#include "soe_maps3d_world.h"
#include "soe_memory_sprites.h"
#include "soe_room_tour.h"
#include "soe_whole_sprites.h"
#include "soe_ws_alive.h"

#define kModPackage "soe.enhancement.maps3d"
#define kModFeature "maps3d"

enum {
    kLines = 224, kMaxScale = 4, kSharpScale = 3,
    kRoomId = 0x0ADB, kCellsW = 0x08EE, kScrollBg1H = 0x010E, kScrollBg1V = 0x0110, kScrollBg2H = 0x0112, kScrollBg2V = 0x0114,
    kScriptedCamera = 0x242B, kFollowed = 0x0F42, kCameraX = 0x00BF, kCameraY = 0x00C1, kQuake = 0x00C5, kCameraBox = 0x23E9, kDeadZone = 0x240F, kLastScroll = 0x08F6,
    kRestedFlash = 0x0B4D, kWeapon = 0x235F,
    kIrqHook = 0x012B, kBandIrq = 0x9C3B, kBands = 0x1518, kBandScrolls = 0x0C,
    kAwakeHead = 0x3DDF, kAsleepHead = 0x3DE1, kSlotFirst = 0x3DE5, kSlotEnd = 0x4FE5, kBoy = 0x4E89, kDog = 0x4F37,
    kProjectiles = 0x6387, kProjectileCount = 8, kProjectileStride = 44,
    kShotSpells = 0x3564, kShotSpellStride = 0x76, kPlaySpells = 0x3364, kPlaySpellStride = 0x40, kSpellSlots = 8, kOpenRing = 0x95,
    kBoyPortrait = 0x080, kDogPortrait = 0x082,
    kMaxOwners = 48, kRetryFrames = 30,
};

/* ---- options ---------------------------------------------------------------------------------- */

static struct { int on, debug; } s_mod;
/* What the keys of the debugging feature chose; -1: nothing yet, the options hold. */
static struct { int view, collision, adorns, widgets, canopy, lamps, light, flat, weather, sun, before; unsigned keys; } s_debug = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0, 0 };

static void ModActivate(void) { s_mod.on = 1; }
static void DebugActivate(void) { s_mod.debug = 1; }
static void ModReset(void)
{
    s_mod.on = s_mod.debug = 0;
    s_debug.view = s_debug.collision = s_debug.adorns = s_debug.widgets = s_debug.canopy = s_debug.lamps = s_debug.light = s_debug.flat = s_debug.weather = s_debug.sun = -1;
}

SNES_MOD_CONSTRUCTOR(soe_register_maps3d_plugin)
{
    (void)snes_mod_register_reset_callback(ModReset);
    (void)snes_mod_register_presentation_plugin("soe.maps3d", ModActivate);
    (void)snes_mod_register_presentation_plugin("soe.maps3d.debug", DebugActivate);
}

static int Enabled(void)
{
    const char *v = getenv("SOE_MAPS3D");
    if (v && *v) return atoi(v) != 0;
    return s_mod.on || snes_mod_runtime_feature_enabled_c(kModPackage, kModFeature);
}

static const char *Option(const char *id, const char *env, char *buffer, size_t size)
{
    const char *v = env ? getenv(env) : NULL;
    if (v && *v) return v;
    return snes_mod_runtime_feature_option_value_c(kModPackage, kModFeature, id, buffer, size) ? buffer : "";
}

/* Map pixels from the camera to the middle of the screen: nearer means more depth. 0 is the game's projection. */
static float Distance(void)
{
    char b[16];
    if (s_debug.flat == 1) return 0;
    const char *v = Option("depth", "SOE_MAPS3D_DEPTH", b, sizeof b);
    return !strcmp(v, "flat") || !strcmp(v, "2d") ? 0 : !strcmp(v, "subtle") ? 1000 : !strcmp(v, "strong") ? 400 : 600;
}

typedef enum { kLightOff, kLightSoft, kLightDramatic } LightStyle;

static LightStyle Light(void)
{
    char b[16];
    if (s_debug.light >= 0) return (LightStyle)s_debug.light;
    const char *v = Option("light", "SOE_MAPS3D_LIGHT", b, sizeof b);
    return !strcmp(v, "off") || !strcmp(v, "0") ? kLightOff : !strcmp(v, "dramatic") ? kLightDramatic : kLightSoft;
}

/* Rooms nobody made a profile for, by the general rule (soe_maps3d_world.c). */
static int EveryRoom(void)
{
    char b[16];
    return strcmp(Option("rooms", "SOE_MAPS3D_ROOMS", b, sizeof b), "handmade") != 0;
}

/* The Mode 7 flights (soe_maps3d_flight.c): 0 as the game draws them, 1 its bare plane, to check the camera with, 2 a landscape. */
static int Flights(void)
{
    char b[16];
    const char *v = Option("flights", "SOE_MAPS3D_FLIGHTS", b, sizeof b);
    return !strcmp(v, "off") || !strcmp(v, "false") ? 0 : !strcmp(v, "plane") || s_debug.flat == 1 ? 1 : 2;
}

int SoeMaps3dFlies(void) { return Enabled() && Flights() == 2; }

/* Known water gets waves (soe_maps3d_water.c); off keeps the game's still tiles. */
static int Water(void)
{
    char b[16];
    const char *v = Option("water", "SOE_MAPS3D_WATER", b, sizeof b);
    return strcmp(v, "false") != 0 && strcmp(v, "0") != 0;
}

/* Fires smoke (soe_maps3d_smoke.c). */
static int Smoke(void)
{
    char b[16];
    const char *v = Option("smoke", "SOE_MAPS3D_SMOKE", b, sizeof b);
    return strcmp(v, "false") != 0 && strcmp(v, "0") != 0;
}

/* The drawing's own form for the light (soe_maps3d_relief.c). */
static int Relief(void)
{
    char b[16];
    const char *v = Option("relief", "SOE_MAPS3D_RELIEF", b, sizeof b);
    return strcmp(v, "false") != 0 && strcmp(v, "0") != 0;
}

/* Which of the words an option has; the first one where it has none of them. */
static int Choice(const char *id, const char *env, const char *const *word, int words, int otherwise)
{
    char b[16];
    const char *v = Option(id, env, b, sizeof b);
    for (int i = 0; i < words; i++) if (word[i] && !strcmp(v, word[i])) return i;
    return otherwise;
}

static int Yes(const char *id, const char *env)
{
    char b[16];
    const char *v = Option(id, env, b, sizeof b);
    return strcmp(v, "false") != 0 && strcmp(v, "0") != 0 && strcmp(v, "off") != 0;
}

/* The weather and the air the player wants (soe_maps3d_weather.c). Asked for twice a second: it is a long list. */
static const M3dWish *Wish(void)
{
    static const char *const kWeather[kWeathers] = { "off", "changing", "clear", "cloudy", "rain", "storm", "snow" }, *const kSun[kSuns] = { "drawn", "day", "morning", "noon", "evening", "night" },
                      *const kThunder[] = { "off", "gentle", "full" }, *const kSand[] = { "off", "sometimes", "always" };
    static M3dWish wish;
    static int wait;
    if (--wait <= 0) {
        wait = 30;
        wish = (M3dWish){
            .weather = (M3dWeatherKind)Choice("weather", "SOE_MAPS3D_WEATHER", kWeather, kWeathers, kWeatherChanging), .sun = (M3dSunKind)Choice("sun", "SOE_MAPS3D_SUN", kSun, kSuns, kSunDrawn),
            .thunder = Choice("thunder", "SOE_MAPS3D_THUNDER", kThunder, 3, kThunderGentle), .sandstorm = Choice("sandstorm", "SOE_MAPS3D_SANDSTORM", kSand, 3, kSandAtTimes),
            .clouds = Yes("clouds", "SOE_MAPS3D_CLOUDS"), .rain = Yes("rain", "SOE_MAPS3D_RAIN"), .snow = Yes("snow", "SOE_MAPS3D_SNOW"),
            .fog = Yes("fog", "SOE_MAPS3D_FOG"), .swamp = Yes("swamp", "SOE_MAPS3D_SWAMP"), .bog = Yes("bog", "SOE_MAPS3D_BOG"), .beams = Yes("godrays", "SOE_MAPS3D_GODRAYS"),
            .fireflies = Yes("fireflies", "SOE_MAPS3D_FIREFLIES"), .ants = Yes("ants", "SOE_MAPS3D_ANTS"), .insects = Yes("insects", "SOE_MAPS3D_INSECTS"),
            .machines = Yes("machines", "SOE_MAPS3D_MACHINES"), .sand = Yes("sand", "SOE_MAPS3D_SAND"),
        };
    }
    if (s_debug.weather >= 0) wish.weather = (M3dWeatherKind)s_debug.weather;
    if (s_debug.sun >= 0) wish.sun = (M3dSunKind)s_debug.sun;
    return &wish;
}

/* ---- debugging: keys while playing ------------------------------------------------------------ */

static int Debugging(void)
{
    const char *v = getenv("SOE_MAPS3D_DEBUG");
    if (v && *v) return atoi(v) != 0;
    return s_mod.debug || snes_mod_runtime_feature_enabled_c(kModPackage, "debug");
}

static const char *DebugOption(const char *id, const char *env, char *buffer, size_t size)
{
    const char *v = getenv(env);
    if (v && *v) return v;
    return Debugging() && snes_mod_runtime_feature_option_value_c(kModPackage, "debug", id, buffer, size) ? buffer : "";
}

/* The room by what each surface is taken for: kM3dArt, lines over the art, filled, or its bones alone. Shows where the general rule is wrong. */
static int View(void)
{
    char b[16];
    if (s_debug.view >= 0) return s_debug.view;
    const char *v = DebugOption("view", "SOE_MAPS3D_VIEW", b, sizeof b);
    return !strcmp(v, "bones") ? kM3dBones : !strcmp(v, "shape") ? kM3dShape : !strcmp(v, "grid") ? kM3dGrid : kM3dArt;
}

/* The game's collision on the floors (soe_maps3d_collision.c). */
static int Collision(void)
{
    char b[16];
    if (s_debug.collision >= 0) return s_debug.collision;
    const char *v = DebugOption("collision", "SOE_MAPS3D_COLLISION", b, sizeof b);
    return !strcmp(v, "on") || !strcmp(v, "1");
}

/* What only adorns the room, what stands in it, what hangs over our heads (soe_maps3d_parts.c). Unless somebody wants it otherwise the skeleton marks all of them, and the
 * canopy, which one looks through then, is marked as soon as collision is shown: it is the ground beneath one wants to see. */
static M3dPartShow PartShow(int key, const char *id, const char *env, int marked)
{
    char b[16];
    if (key >= 0) return (M3dPartShow)key;
    const char *v = DebugOption(id, env, b, sizeof b);
    return !strcmp(v, "marked") ? kM3dPartMarked : !strcmp(v, "hidden") ? kM3dPartHidden : !strcmp(v, "normal") ? kM3dPartNormal : marked ? kM3dPartMarked : kM3dPartNormal;
}
static M3dPartShow Adorns(void) { return PartShow(s_debug.adorns, "decoration", "SOE_MAPS3D_DECORATION", View() == kM3dBones); }
static M3dPartShow Widgets(void) { return PartShow(s_debug.widgets, "widgets", "SOE_MAPS3D_WIDGETS", View() == kM3dBones); }
static M3dPartShow Canopy(void) { return PartShow(s_debug.canopy, "canopy", "SOE_MAPS3D_CANOPY", View() == kM3dBones || Collision()); }

/* The Boy and the Dog carry lamps. */
static int Lamps(void)
{
    char b[16];
    if (s_debug.lamps >= 0) return s_debug.lamps;
    const char *v = DebugOption("lamps", "SOE_MAPS3D_LAMPS", b, sizeof b);
    return !strcmp(v, "on") || !strcmp(v, "1");
}

/* The keys 1 to 9 and 0, in this order: what shows the room's shape first, what only changes its light last. Right of them, where nobody has to learn the ten anew: the canopy. */
enum { kKeySkeleton, kKeyCollision, kKeyDecoration, kKeyWidgets, kKeyGrid, kKeyFlat, kKeyLamps, kKeyLight, kKeyWeather, kKeySun, kKeyCanopy, kDebugKeys };

/* Which are down. SOE_MAPS3D_KEYS=<frame>:<key>,... presses them in a run without a keyboard. */
static unsigned KeysDown(unsigned number)
{
    static const int kKeys[kDebugKeys] = { SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3, SDL_SCANCODE_4, SDL_SCANCODE_5, SDL_SCANCODE_6, SDL_SCANCODE_7, SDL_SCANCODE_8, SDL_SCANCODE_9, SDL_SCANCODE_0, SDL_SCANCODE_MINUS };
    const uint8_t *keyboard = snesrecomp_sdl_get_keyboard_state();
    unsigned keys = 0;
    /* While another debugging mod has the number keys, or 9, ours need Shift. */
    const int shift = keyboard && (keyboard[SDL_SCANCODE_LSHIFT] || keyboard[SDL_SCANCODE_RSHIFT]);
    for (int i = 0; keyboard && i < kDebugKeys && !SoeRoomTourTyping(); i++)
        if (keyboard[kKeys[i]] && (shift || !(i == kKeyWeather ? SoeCombatRngOn() : SoeDebugOn()))) keys |= 1u << i;
    for (const char *p = getenv("SOE_MAPS3D_KEYS"); p && *p; p = strchr(p, ',') ? strchr(p, ',') + 1 : NULL) {
        unsigned frame, key;
        if (sscanf(p, "%u:%u", &frame, &key) == 2 && frame == number && key <= kDebugKeys) keys |= 1u << (key ? key - 1 : kKeySun);
    }
    return keys;
}

static void DebugKeys(unsigned number)
{
    if (!Enabled() || !Debugging()) return;
    const unsigned keys = KeysDown(number), pressed = keys & ~s_debug.keys;
    s_debug.keys = keys;
#define PRESSED(key) (pressed >> (key) & 1)
    if (PRESSED(kKeySkeleton)) {
        const int was = View();
        if (was != kM3dBones) s_debug.before = was;
        s_debug.view = was == kM3dBones ? s_debug.before : kM3dBones;
        snes_osd_push(was == kM3dBones ? "Skeleton: off" : "Skeleton: on", 0);
    }
    if (PRESSED(kKeyCollision)) {
        s_debug.collision = !Collision();
        snes_osd_push(s_debug.collision ? "Collision: on" : "Collision: off", 0);
    }
    if (PRESSED(kKeyDecoration)) {
        static const char *const kSay[kM3dPartShows] = { "Decoration: normal", "Decoration: marked", "Decoration: hidden" };
        s_debug.adorns = ((int)Adorns() + 1) % kM3dPartShows;
        snes_osd_push(kSay[s_debug.adorns], 0);
    }
    if (PRESSED(kKeyWidgets)) {
        static const char *const kSay[kM3dPartShows] = { "Widgets: normal", "Widgets: marked", "Widgets: hidden" };
        s_debug.widgets = ((int)Widgets() + 1) % kM3dPartShows;
        snes_osd_push(kSay[s_debug.widgets], 0);
    }
    if (PRESSED(kKeyCanopy)) {
        static const char *const kSay[kM3dPartShows] = { "Canopy: normal", "Canopy: see-through", "Canopy: hidden" };
        s_debug.canopy = ((int)Canopy() + 1) % kM3dPartShows;
        snes_osd_push(kSay[s_debug.canopy], 0);
    }
    if (PRESSED(kKeyGrid)) {
        static const char *const kSay[kM3dBones] = { "Grid: off", "Grid: lines", "Grid: surfaces" };
        s_debug.view = View() == kM3dBones ? kM3dGrid : (View() + 1) % kM3dBones;
        snes_osd_push(kSay[s_debug.view], 0);
    }
    if (PRESSED(kKeyLamps)) {
        s_debug.lamps = !Lamps();
        snes_osd_push(s_debug.lamps ? "Boy and Dog glow: on" : "Boy and Dog glow: off", 0);
    }
    if (PRESSED(kKeyLight)) {
        static const char *const kSay[3] = { "Light: off", "Light: soft", "Light: dramatic" };
        s_debug.light = (Light() + 1) % 3;
        snes_osd_push(kSay[s_debug.light], 0);
    }
    if (PRESSED(kKeyFlat)) {
        s_debug.flat = s_debug.flat != 1;
        snes_osd_push(s_debug.flat ? "Rooms: flat" : "Rooms: 3D", 0);
    }
    if (PRESSED(kKeyWeather)) {
        static const char *const kSay[kWeathers] = { "Weather: off", "Weather: changing", "Weather: clear", "Weather: cloudy", "Weather: rain", "Weather: storm", "Weather: snow" };
        s_debug.weather = ((int)Wish()->weather + 1) % kWeathers;
        snes_osd_push(kSay[s_debug.weather], 0);
    }
    if (PRESSED(kKeySun)) {
        static const char *const kSay[kSuns] = { "Sun: as drawn", "Sun: a day passes", "Sun: morning", "Sun: noon", "Sun: evening", "Sun: night" };
        s_debug.sun = ((int)Wish()->sun + 1) % kSuns;
        snes_osd_push(kSay[s_debug.sun], 0);
    }
#undef PRESSED
}

/* ---- what this frame is drawn with ------------------------------------------------------------ */

/* Someone who has sprites: feet and height in room pixels, the sprite records of the body and the shadow. */
typedef struct Owner { int16_t x, y, z; uint32_t body, shadow; int shot, plane, stand_in; uint32_t id; uint8_t palette, priority, hides, asleep, burns, parts, blaze; SoeSpritePart part[kSoeSpriteParts]; } Owner;
/* shot: projectile slot + 1; plane: the collision plane it is on, -1 none; stand_in: nobody, a script plays an effect on it. What whole sprites
 * need (soe_whole_sprites.h): the palette slot, the OBJ priority (0: the game does not draw it there), hides: 1 the body, 2 the shadow; asleep: 1 too far away for the game to move it, 2 held back until
 * the 4:3 view has room for it (soe_ws_alive.h) */
typedef struct Owners { int count; Owner o[kMaxOwners]; } Owners;

static struct {
    int ready, room, scroll_x, scroll_y;
    int loop_x;                       /* an endless ground: the world lies this far beside the game's map (soe_maps3d_endless.c) */
    int veil, veil_x, veil_y;    /* BG1 is darkness over the picture, scrolled by this much */
    int shift_x, shift_y;             /* BG1's scroll less BG2's */
    int panorama, far_x, far_y;       /* the room is BG1's, before a painted view: BG2's scroll less the room's */
    int bands;                        /* where the room changes both down the screen: from which line of the field on, how far ahead */
    struct { int line, shift[2]; } band[kM3dMaxBands];
    uint8_t obsel, main;
    uint16_t bg3_map, bg3_tiles, bg3_h, bg3_v;
    uint32_t tiles1, tiles2;
    uint16_t vram[0x8000], cgram[0x100], oam[0x100];
    uint8_t high[0x20], brightness[32];
    M3dColours colours;
    Owners owners;
} s_now;

static struct { int room, scroll_x, scroll_y; Owners owners; } s_was;      /* the frame before: when the game misses one its sprites stay where they were, and only the places move on */
static Owners s_next_owners;      /* read now, in the picture one frame later (soe_ws_sprites.c, Timing) */
static int s_on = -1;             /* the room on screen since the last dark moment */
static int s_lightable;           /* the heights that stop rays are this room's */
static int s_scale = 1, s_frame_w = 256, s_frame_ok;

static M3dScene s_scene;
static M3dModel s_model;
static M3dWorld s_world = { .room = -1 };
static M3dModel s_world_model;
static const M3dModel *s_shown;   /* the model this frame draws */
static uint32_t s_back;           /* what surrounds it */
static uint8_t *s_id;             /* per dot what it belongs to (soe_maps3d_light.h) */
static struct { int room, built, wait; uint32_t hash; } s_built = { -1, 0, 0, 0 };
static uint32_t *s_pictures;      /* BG1, BG2, the room without furniture */
static size_t s_picture_size;
static uint32_t *s_window, *s_present;   /* the picture at the window's resolution; with the other mods' drawing */
static float *s_depth;
static size_t s_window_size;
static int s_drawn, s_drawn_w, s_drawn_scale;
static unsigned s_drawn_number;
static uint32_t s_after[kPpuMaxFrameWidth * kLines];      /* the field as this mod left it */

static uint16_t W(uint32_t a) { return (uint16_t)(g_ram[a] | g_ram[a + 1] << 8); }

/* The register is 10 bits; the shadow supplies the rest (soe_widescreen.c DrawnScroll). */
static int DrawnScroll(uint16_t reg, uint16_t shadow)
{
    return (int16_t)shadow + (int)((reg - shadow + 512) & 1023) - 512;
}

static uint32_t Long(uint32_t a) { return W(a) | (uint32_t)g_ram[a + 2] << 16; }

/* Is everybody drawn whole? With depth always: more of the room is seen than the game's screen holds, above all in the north, and there a boat ended in a straight line. */
static int Completes(void) { return SoeWholeSprites() || Distance() > 0; }

/* An entity: +$06 body, +$09 shadow (24-bit), +$18 its collision plane (bits 4 and 5), +$1A/+$1C x, y, +$1E height in 1/16 pixels,
 * +$60 its character record in bank $8E. */
enum { kRecords = 0xB678, kRecordSize = 74, kStandInRecord = kRecords + 25 * kRecordSize };   /* the character without a body: teleporters, sparks */
/* A flame that is somebody: the two will-o'-the-wisps. The swamp's boss spits them, too. */
static int Burns(uint32_t e) { return W(e + 0x60) == kRecords + 0x35 * kRecordSize || W(e + 0x60) == kRecords + 0x56 * kRecordSize; }
/* Who is the light there is. What a stand-in plays, by the animation script it is in (+$00 the place, +$02 the bank): the bursts (ids $02 $04 $06, green $104 $106 $108; their scripts lie side by
 * side), and the energy core while it opens and while it is open ($BE $C0; closed, $BC, it is none). And the living sparks of the sewers. */
enum { kNoBlaze, kBurst, kCore, kSpark };
static int BlazeOf(uint32_t e)
{
    enum { kBank = 0xC9, kBursts = 0x58B0, kBurstsEnd = 0x5A9E, kCoreOpens = 0x17AF, kCoreEnd = 0x17FF, kSparkRecord = kRecords + 0x4B * kRecordSize };
    const int at = W(e);
    if (W(e + 0x60) == kSparkRecord) return kSpark;
    if (g_ram[e + 2] != kBank || W(e + 0x60) != kStandInRecord) return kNoBlaze;
    return at >= kBursts && at < kBurstsEnd ? kBurst : at >= kCoreOpens && at < kCoreEnd ? kCore : kNoBlaze;
}
static void AddEntity(Owners *o, uint32_t e, int asleep)
{
    uint8_t priority = 0;
    if (o->count >= kMaxOwners) return;
    if (Completes() && !SoeSpriteDepth(e, &priority)) priority = 0;
    if (Completes() && SoeAliveHeld((uint16_t)e)) asleep = 2;
    o->o[o->count++] = (Owner){ (int16_t)W(e + 0x1A), (int16_t)W(e + 0x1C), (int16_t)((int16_t)W(e + 0x1E) >> 4), asleep ? SoeSpriteOf(e) : Long(e + 0x06), Long(e + 0x09), 0, W(e + 0x18) >> 4 & 3,
                                W(e + 0x60) == kStandInRecord, e, g_ram[e + 0x0C], priority, (uint8_t)(g_ram[e + 0x13] >> 7 | (g_ram[e + 0x13] >> 5 & 2)), (uint8_t)asleep, (uint8_t)Burns(e) };
    o->o[o->count - 1].blaze = (uint8_t)BlazeOf(e);
    o->o[o->count - 1].parts = (uint8_t)SoeSpritePartsOf(e, o->o[o->count - 1].part);
}

static void ReadOwners(Owners *o)
{
    o->count = 0;
    AddEntity(o, kBoy, 0);
    AddEntity(o, kDog, 0);
    uint16_t e = W(kAwakeHead);
    for (int guard = 0; guard < 40 && e >= kSlotFirst && e < kSlotEnd; guard++, e = W(e + 0x5Eu))
        if (e != kBoy && e != kDog) AddEntity(o, e, 0);
    int shot = 1;
    for (uint32_t p = kProjectiles; p < kProjectiles + kProjectileCount * kProjectileStride; p += kProjectileStride, shot++)
        if (W(p + 0x10) && o->count < kMaxOwners)
            o->o[o->count++] = (Owner){ (int16_t)((int16_t)W(p + 0x14) >> 4), (int16_t)((int16_t)W(p + 0x16) >> 4),
                                        (int16_t)((int16_t)W(p + 0x18) >> 4), Long(p + 0x06), 0, shot, -1, 0, p, g_ram[p + 0x0C], 3, 2, 0 };
    if (SoeWholeSpritesInactive() == kSoeWsNone) return;
    e = W(kAsleepHead);
    for (int guard = 0; guard < 40 && e >= kSlotFirst && e < kSlotEnd; guard++, e = W(e + 0x5Eu))
        if (e != kBoy && e != kDog && !SoeSpriteOver(e)) AddEntity(o, e, 1);
}

void SoeMaps3dPrepareFrame(int drawable_h, int frame_w, int frame_h)
{
    char b[16];
    const char *env = getenv("SOE_MAPS3D_SCALE");
    s_frame_ok = frame_h == kLines && frame_w >= 256 && frame_w <= kPpuMaxFrameWidth;
    s_frame_w = frame_w;
    if (env && *env) s_scale = atoi(env);
    else if (!strcmp(Option("sharpness", NULL, b, sizeof b), "game")) s_scale = 1;
    else s_scale = (drawable_h + kLines - 1) / kLines < kSharpScale ? (drawable_h + kLines - 1) / kLines : kSharpScale;
    if (s_scale < 1) s_scale = 1;
    if (s_scale > kMaxScale) s_scale = kMaxScale;
}

/* On a ground without an end the picture and everybody in it move to where the world has room on both sides, and a step over a border takes along what lies there. */
static void GoRound(void)
{
    static int room = -1, was_x, was_y;
    const M3dRough *l = M3dEndlessOf(s_now.room);
    if (!l) { room = -1; return; }
    const int wide = l->x1 - l->x0, high = l->y1 - l->y0, x = s_now.scroll_x + 128, y = s_now.scroll_y + kLines / 2;
    s_now.loop_x = M3dEndlessShift(l, g_ram, x, y), s_now.scroll_x += s_now.loop_x;
    for (int k = 0; k < s_now.owners.count; k++) {
        Owner *o = &s_now.owners.o[k];
        o->x = (int16_t)M3dEndlessNear(o->x, x + s_now.loop_x, wide);
        if (abs(o->y - y) > high * 3 / 4) o->y = (int16_t)M3dEndlessNear(o->y, y, high);
    }
    const int dx = M3dEndlessNear(was_x, s_now.scroll_x, wide) - was_x, dy = M3dEndlessNear(was_y, s_now.scroll_y, high) - was_y;
    if (room == s_now.room && (dx || dy)) M3dSandMoved(was_x - 128, was_y - 64, 512, kLines + 128, dx, dy);
    room = s_now.room, was_x = s_now.scroll_x, was_y = s_now.scroll_y;
}

/* A room may change its scroll at fixed lines, by an interrupt ($90:9C3B): the volcano's peaks stand still while the clouds
 * above and the mist below them drift. The registers then hold the last band's value until the first interrupt, so they say nothing
 * here: the list for the coming frame does (lines, then BG1's scroll for each, then BG2's; the first
 * line only starts it, with the camera's scroll). */
static void ReadBands(void)
{
    s_now.bands = 0;
    if (W(kIrqHook) != kBandIrq || g_ram[kIrqHook + 2] != 0x90) return;
    const uint32_t list = W(kBands);
    s_now.scroll_x = (int16_t)W(kScrollBg2H), s_now.scroll_y = (int16_t)W(kScrollBg2V) + 1;
    s_now.shift_x = (int16_t)W(kScrollBg1H) - s_now.scroll_x, s_now.shift_y = (int16_t)W(kScrollBg1V) + 1 - s_now.scroll_y;
    for (uint32_t i = 0; i < kM3dMaxBands && !(W(list + 2 * i) & 0x8000); i++) {
        s_now.band[i].line = W(list + 2 * i) & 0xFF;
        for (uint32_t k = 0; k < 2; k++) s_now.band[i].shift[k] = !i ? 0 : ((W(list + kBandScrolls * (k + 1) + 2 * i) - s_now.scroll_x + 512) & 1023) - 512;
        s_now.bands++;
    }
}

/* The game's camera has a mode in which BG2 goes at half BG1's speed: the arena from afar, before a painted town. The camera, and with it the room, is BG1's there. Until 2026-12-31 this
 * was left to the flat picture, and in the middle of the pan the room leapt into depth (the owner). */
static void Panorama(void)
{
    enum { kCameraMode = 0x241F, kFarView = 3 };
    s_now.panorama = W(kCameraMode) == kFarView, s_now.far_x = s_now.far_y = 0;
    if (!s_now.panorama) return;
    s_now.far_x = -s_now.shift_x, s_now.far_y = -s_now.shift_y;
    s_now.scroll_x += s_now.shift_x, s_now.scroll_y += s_now.shift_y, s_now.shift_x = s_now.shift_y = 0;
}

/* The dark cave 0x4B: BG1 is no part of the room but darkness with a hole round the Boy. Only the sub screen shows it, to be taken
 * away from the ground. */
static int IsVeil(void)
{
    return (g_ppu->screenEnabled[0] & 3) == 2 && (g_ppu->screenEnabled[1] & 1) && (g_ppu->cgadsub & 0x82) == 0x82;
}

/* A flight: the PPU is in Mode 7 from the last field's horizon to this one's first lines, and all the time where the world is seen from above.
 * Above, the matrix is one for the whole field and lies in the registers now; below a horizon it is another one every line, and
 * the scroll is set there too: what is left at the end of the field is the last line's. */
static struct { int ready; M3dFlightView view; } s_flight;

static void ReadMatrix(void) { for (int i = 0; i < 8; i++) s_flight.view.matrix[i] = g_ppu->m7matrix[i]; }

static int BeginFlight(void)
{
    enum { kHdma = 0x72, kGroundHdma = 0xC0 };
    s_flight.ready = 0;
    if ((g_ppu->bgmode & 7) != 7 || !Flights()) return 0;
    if (!s_frame_ok || (g_ppu->inidisp & 0x80)) return 1;
    memcpy(s_now.vram, PpuRenderVram(g_ppu), sizeof s_now.vram);
    memcpy(s_now.cgram, g_ppu->cgram, sizeof s_now.cgram);
    memcpy(s_now.oam, g_ppu->oam, sizeof s_now.oam);
    memcpy(s_now.high, g_ppu->highOam, sizeof s_now.high);
    M3dFlightView *v = &s_flight.view;
    const int split = g_ram[kHdma] == kGroundHdma, before = v->split && split;
    v->vram = s_now.vram, v->cgram = s_now.cgram, v->oam = s_now.oam, v->high = s_now.high;
    v->obsel = g_ppu->obsel, v->level = g_ppu->inidisp & 15, v->depth = Flights() == 2;
    v->rom = g_rom, v->rom_size = 0x300000;
    v->dials[0] = before ? v->dials[1] : M3dReadDials(g_ram), v->dials[1] = M3dReadDials(g_ram), v->split = split;
    ReadMatrix();
    s_flight.ready = 1;
    return 1;
}

void SoeMaps3dBeginFrame(void)
{
    s_now.ready = 0;
    s_drawn = 0;
    if (!g_ppu || !Enabled()) return;
    if (g_ppu->inidisp & 0x80 || !(g_ppu->inidisp & 15)) s_on = -1;
    if (BeginFlight()) return;
    s_was.room = s_now.room, s_was.scroll_x = s_now.scroll_x, s_was.scroll_y = s_now.scroll_y, s_was.owners = s_now.owners;
    s_now.owners = s_next_owners;
    ReadOwners(&s_next_owners);
    /* The field's own mode: BG1 and BG2 with 16x16 tiles, BG3 on top, the maps where the engine keeps them. */
    if (!s_frame_ok || (g_ppu->inidisp & 0x80) || g_ppu->bgmode != 0x39 || g_ppu->bgXsc[0] != 0x00 || g_ppu->bgXsc[1] != 0x04 ||
        ((g_ppu->screenEnabled[0] & 3) != 3 && !IsVeil()) || (!M3dProfileOf(W(kRoomId)) && !EveryRoom())) return;
    s_now.room = W(kRoomId);
    s_now.veil = IsVeil(), s_now.veil_x = g_ppu->hScroll[0], s_now.veil_y = g_ppu->vScroll[0] + 1;
    s_now.scroll_x = DrawnScroll(g_ppu->hScroll[1], W(kScrollBg2H));
    s_now.scroll_y = DrawnScroll(g_ppu->vScroll[1], W(kScrollBg2V)) + 1;      /* line 0 of the field is scanline 1 */
    s_now.shift_x = DrawnScroll(g_ppu->hScroll[0], W(kScrollBg1H)) - s_now.scroll_x, s_now.loop_x = 0;
    s_now.shift_y = DrawnScroll(g_ppu->vScroll[0], W(kScrollBg1V)) + 1 - s_now.scroll_y;
    ReadBands();
    Panorama();
    GoRound();
    s_now.main = g_ppu->screenEnabled[0];
    s_now.obsel = g_ppu->obsel;
    s_now.bg3_map = PPU_bgTilemapAdr(g_ppu, 2);
    s_now.bg3_tiles = (uint16_t)PPU_bgTileAdr(g_ppu, 2);
    s_now.bg3_h = g_ppu->hScroll[2];
    s_now.bg3_v = g_ppu->vScroll[2];
    s_now.tiles1 = PPU_bgTileAdr(g_ppu, 0);
    s_now.tiles2 = PPU_bgTileAdr(g_ppu, 1);
    memcpy(s_now.vram, PpuRenderVram(g_ppu), sizeof s_now.vram);
    memcpy(s_now.cgram, g_ppu->cgram, sizeof s_now.cgram);
    memcpy(s_now.oam, g_ppu->oam, sizeof s_now.oam);
    memcpy(s_now.high, g_ppu->highOam, sizeof s_now.high);
    const int level = g_ppu->inidisp & 15;
    for (int i = 0; i < 32; i++) s_now.brightness[i] = (uint8_t)((i << 3 | i >> 2) * level / 15);
    memcpy(s_now.colours.cgram, s_now.cgram, sizeof s_now.colours.cgram);
    s_now.colours.brightness = s_now.brightness;
    s_now.colours.cgadsub = g_ppu->cgadsub;
    s_now.colours.sub = g_ppu->screenEnabled[1];
    s_now.ready = 1;
}

/* ---- the room --------------------------------------------------------------------------------- */

static uint32_t GridHash(void)
{
    const size_t n = (size_t)(s_scene.cells_w * s_scene.cells_h) * 2;
    const uint8_t *all[3] = { (const uint8_t *)s_scene.bg1, (const uint8_t *)s_scene.bg2, (const uint8_t *)s_scene.collision };
    uint32_t h = 0x811C9DC5u;
    for (int k = 0; k < 3; k++) for (size_t i = 0; i < n; i++) h = (h ^ all[k][i]) * 0x01000193u;
    return h;
}

/* A cell of a layer without a single dot. */
static int IsEmpty(uint16_t word, uint32_t tiles)
{
    for (int i = 0; i < 256; i++) if (M3dWorldDot(s_now.vram, tiles, word, i & 15, i >> 4)) return 0;
    return 1;
}

/* WRAM's grid is on screen: during a load it already holds the next room, or VRAM not yet. A room that was on screen a moment ago still is, for a load blanks the picture:
 * where a script changes cells the game does not draw again (the desert's borders), WRAM is right and the picture is late.
 * Two empty cells are the same whatever else their words say: two rows of them above the arena kept its opening flat for ten seconds. */
static int GridIsShown(int cells_w, int cells_h, int before)
{
    int cells = 0, same = 0;
    for (int y = 0; y < kLines; y += 16)
        for (int x = 0; x < 256; x += 16) {
            const int cx = (s_now.scroll_x + s_now.far_x - s_now.loop_x + x) >> 4, cy = (s_now.scroll_y + s_now.far_y + y) >> 4;
            if (cx < 0 || cy < 0 || cx >= cells_w || cy >= cells_h) continue;
            const uint32_t two = 0x10000u + W(0x10000u + 2u * (uint32_t)(cy * cells_w + cx)) + 2u;
            const int ax = (s_now.scroll_x - s_now.loop_x + s_now.shift_x + x) >> 4, ay = (s_now.scroll_y + s_now.shift_y + y) >> 4;
            const int one = s_now.veil || ax < 0 || ay < 0 || ax >= cells_w || ay >= cells_h || s_now.vram[(ay & 31) * 32 + (ax & 31)] == W(0x10000u + W(0x10000u + 2u * (uint32_t)(ay * cells_w + ax)));
            cells++;
            const uint16_t shown = s_now.vram[0x400 + (cy & 31) * 32 + (cx & 31)], meant = W(two);
            same += one && (shown == meant || (IsEmpty(shown, s_now.tiles2) && IsEmpty(meant, s_now.tiles2)));
        }
    return cells >= 64 && same * 10 >= cells * (before ? 4 : 9);
}

static int Log(void) { const char *v = getenv("SOE_MAPS3D_LOG"); return v && atoi(v); }

/* Measuring needs one picture in ten, not all: SOE_MAPS3D_EVERY=10 leaves the frames between to the game. What eases goes as far as it would have. */
static int Every(void) { const char *v = getenv("SOE_MAPS3D_EVERY"); return v && atoi(v) > 1 ? atoi(v) : 1; }
/* SOE_MAPS3D_WHOLE=1 builds the whole room at once, far too much to play with: one picture says how the net is all over it. */
static int Whole(void) { const char *v = getenv("SOE_MAPS3D_WHOLE"); return v && atoi(v); }
/* SOE_MAPS3D_MODEL=<file>: the body of the room and, in <file>.world, its map, once, at frame SOE_MAPS3D_MODEL_FRAME: for tools/renderer/review.mts, together with WHOLE. */
static const char *Tells(unsigned number)
{
    static int told;
    const char *file = getenv("SOE_MAPS3D_MODEL"), *frame = getenv("SOE_MAPS3D_MODEL_FRAME");
    return told || !file || number < (unsigned)(frame ? atoi(frame) : 0) ? NULL : (told = 1, file);
}
/* SOE_MAPS3D_FRAMES=<from>-<to>,... draws only these, in rising order: a long recording is looked at in places. In the others the camera moves on, but the picture stays the game's. */
static int s_no_more;        /* nothing is asked for from here on: not even the camera has to move */
static int Left(unsigned number)
{
    static const char *at;
    static unsigned from, to;
    static int asked;
    if (!asked) asked = 1, at = getenv("SOE_MAPS3D_FRAMES"), from = 1, to = 0;
    if (!at) return 0;
    while (*at && number > to) {
        if (sscanf(at, "%u-%u", &from, &to) != 2) { at = ""; break; }
        at = strchr(at, ',') ? strchr(at, ',') + 1 : "";
    }
    s_no_more = !*at && number > to;
    return number < from || number > to;
}

/* SOE_MAPS3D_BARE=<n>, for the track: no light and nothing to look at, and only every n-th frame is drawn at all; between them camera and heights are written down. 0: not asked for. */
static unsigned Bare(void)
{
    static int every = -1;
    if (every < 0) every = getenv("SOE_MAPS3D_BARE") ? atoi(getenv("SOE_MAPS3D_BARE")) : 0;
    return every > 0 ? (unsigned)every : 0;
}

/* The hand-made model of the room as it is now; 0: there is none, or the room does not look as its profile says. */
static int UpdateHandmade(void)
{
    if (!M3dProfileOf(s_now.room)) return 0;
    if (!M3dReadRoom(&s_scene, g_ram) || !GridIsShown(s_scene.cells_w, s_scene.cells_h, 0)) return 0;
    M3dReadDots(&s_scene, s_now.vram, s_now.tiles1, s_now.tiles2);
    const uint32_t hash = GridHash();
    const int same = s_built.room == s_now.room && s_built.hash == hash;
    if (same && !s_built.built && --s_built.wait > 0) return 0;
    if (!same || !s_built.built) {
        M3dFreeModel(&s_model);
        M3dFindParts(&s_scene, s_now.vram, s_now.tiles1);
        const int ok = M3dBuild(&s_model, &s_scene, M3dProfileOf(s_now.room));
        s_built.room = s_now.room, s_built.hash = hash, s_built.built = ok, s_built.wait = kRetryFrames;
        if (Log())
            fprintf(stderr, "[maps3d] room $%02X: %s, %d parts, %d triangles\n", s_now.room, ok ? "built" : "left flat",
                    s_scene.parts, s_model.vertices / 3);
        if (!ok) return 0;
    }
    const size_t need = M3dPixels(&s_scene) * kM3dPictures;
    if (need > s_picture_size) {
        free(s_pictures);
        s_pictures = malloc(need * sizeof *s_pictures);
        s_picture_size = s_pictures ? need : 0;
        if (!s_pictures) return 0;
    }
    M3dPaint(&s_scene, &s_now.colours, s_pictures);
    M3dRefreshTextures(&s_model, s_pictures);
    s_shown = &s_model;
    s_back = 0xFF000000u | s_pictures[0];
    return 1;
}

static void ReadSprites(int hud_line);

static float s_level;            /* the floor the camera of the frame before stood on */

static int Measured(const uint8_t *ram)
{
    return M3dWorldUpdate(&s_world, s_now.room, ram, s_now.vram, s_now.tiles1, s_now.tiles2, s_now.cgram, s_now.shift_x, s_now.shift_y);
}

/* The room's shape; with decoration or widgets hidden, that of the room without them (soe_maps3d_bare.c). */
static int UpdateWorld(int every)
{
    static unsigned was;
    const unsigned off = !every ? 0 : (Adorns() == kM3dPartHidden ? 1u << kM3dAdorns : 0) | (Widgets() == kM3dPartHidden ? 1u << kM3dWidget : 0);
    if (off != was) M3dBareForget(), s_world.room = -1, was = off;
    if (!off) return Measured(g_ram);
    const uint8_t *bare = M3dBareKnows(s_now.room, off) ? M3dBareRam(&s_world, g_ram) : NULL;
    if (!bare) {      /* measured once with all that is in it, to see what is part of what */
        M3dBareForget(), s_world.room = -1, s_world.nodes = 1, s_world.flat = 0, s_world.view = kM3dArt;
        if (!Measured(g_ram) || !M3dWorldModel(&s_world, &s_world_model, s_now.vram, s_now.tiles1, s_now.tiles2, &s_now.colours, 0, 0, s_world.w, s_world.h)) return 0;
        M3dPartsFind(&s_world, &s_world_model, (M3dShow){ kM3dPartNormal, kM3dPartNormal, kM3dPartNormal });
        M3dBareFind(&s_world, &s_world_model, off, g_ram, s_now.vram, s_now.tiles1, s_now.tiles2, s_now.cgram);
        s_world.room = -1, bare = M3dBareRam(&s_world, g_ram);
    }
    const int known = Measured(bare ? bare : g_ram);
    if (known && bare) M3dBareWays(&s_world);
    return known;
}

/* The model this frame shows; 0 leaves the frame to the game. */
static int UpdateModel(void)
{
    enum { kSoon = 48 };     /* pixels: this far beyond what is drawn a change of the map is taken over */
    const int every = EveryRoom(), light = Light() != kLightOff || Lamps();
    s_world.water = every && Water();
    s_world.smoke = every && Smoke();
    s_world.veil = s_now.veil, s_world.far_x = s_now.far_x, s_world.far_y = s_now.far_y;
    s_world.bands = s_now.bands;
    for (int i = 0; i < s_now.bands; i++) s_world.band[i].y = s_now.band[i].line + s_now.scroll_y, memcpy(s_world.band[i].shift, s_now.band[i].shift, sizeof s_world.band[i].shift);
    for (int i = 0; s_world.water && i < s_now.owners.count && i < kM3dMaxWaders; i++)
        if (!s_now.owners.o[i].z) M3dWaterTouch(&s_world, i, s_now.owners.o[i].x, s_now.owners.o[i].y, s_now.owners.o[i].plane);
    for (int i = 0; i < kM3dMaxWaders; i++) M3dPetalsTouch(i, i < s_now.owners.count ? s_now.owners.o[i].x : 0, i < s_now.owners.count ? s_now.owners.o[i].y : 0, i < s_now.owners.count && !s_now.owners.o[i].z);
    /* The light needs the heights of a hand-made room too: they are what stops its rays. */
    /* Without depth the picture's own sheets are exact and a body is not. */
    const int level = Distance() <= 0 && M3dProfileOf(s_now.room);
    const unsigned before = s_world.measured;
    const uint64_t start = SDL_GetPerformanceCounter();
    /* The camera sees further than the game's screen where the ground tilts away, and the more the higher it stands over it (on a pyramid). */
    enum { kStep = 32 };
    const int extra = (s_frame_w - 256) / 2, all = Whole();
    const float dist = Distance();
    const int high = s_level > kStep ? ((int)ceilf(s_level) + kStep - 1) / kStep * kStep : 0;
    const float far_scale = dist > 160 ? fminf(2.6f, (dist + 2.0f * (float)high) / (dist - 112.0f)) : 1.0f;
    const int side = dist > 0 ? (int)fmaxf(80.0f, ceilf((float)(128 + extra) * (far_scale - 1.0f)) + 48.0f) : 80;
    const int north = dist > 0 ? (int)fmaxf(112.0f, ceilf(112.0f * far_scale) + 32.0f) : 112;
    const int part[4] = { all ? 0 : s_now.scroll_x - extra - side, all ? 0 : s_now.scroll_y - north, all ? 0x7FFF : s_now.scroll_x + 256 + extra + side, all ? 0x7FFF : s_now.scroll_y + kLines + 72 };
    for (int k = 0; k < 4; k++) s_world.soon[k] = part[k] + (k < 2 ? -kSoon : kSoon);
    const int world = (every || light || level || View() != kM3dArt || Collision()) && UpdateWorld(every) &&
                      GridIsShown(g_ram[kCellsW], W(kCellsW + 2), s_on == s_now.room);
    s_on = world ? s_now.room : -1;
    if (Log() && s_world.measured != before)
        fprintf(stderr, "[maps3d] room $%02X: measured in %.1f ms, %d cells painted, %d opened, the last at %d,%d\n", s_now.room, 1000.0 * (double)(SDL_GetPerformanceCounter() - start) / (double)SDL_GetPerformanceFrequency(),
                s_world.why.painted, s_world.why.opened, s_world.why.at % s_world.cells_w * 16, s_world.why.at / s_world.cells_w * 16);
    s_lightable = world && light;
    s_world.nodes = View() == kM3dBones || Adorns() || Widgets() || Canopy();      /* a part ends where its nodes do, not where a long strip of level ground happens to end */
    s_world.view = View() == kM3dBones ? kM3dArt : View();      /* the bones are found in what is shown otherwise */
    if (s_world.view == kM3dArt && !((level || (every && M3dProfileOf(s_now.room) && M3dProfileOf(s_now.room)->outdoor)) && world) && UpdateHandmade()) return 1;
    if (!world || (!every && !level && s_world.view == kM3dArt)) {
        static int told = -1;
        if (Log() && told != s_now.room)
            fprintf(stderr, "[maps3d] room $%02X left flat: layers apart by %d,%d, %d x %d cells\n", told = s_now.room, s_now.shift_x, s_now.shift_y, g_ram[kCellsW], W(kCellsW + 2));
        return 0;
    }
    s_world.flat = Distance() <= 0, s_world.shadows = light && Light() != kLightOff;
    if (!M3dWorldModel(&s_world, &s_world_model, s_now.vram, s_now.tiles1, s_now.tiles2, &s_now.colours,
                       part[0], part[1], all ? s_world.w : part[2], all ? s_world.h : part[3])) return 0;
    M3dPetalsMove(&s_world, &s_world_model);
    s_shown = &s_world_model;
    s_back = 0xFF000000u;
    return 1;
}

static int Buffers(int w, int h)
{
    const size_t n = (size_t)w * (size_t)h;
    if (n <= s_window_size) return 1;
    free(s_window); free(s_present); free(s_depth); free(s_id);
    s_window = malloc(n * 4);
    s_present = malloc(n * 4);
    s_depth = malloc(n * sizeof *s_depth);
    s_id = malloc(n);
    s_window_size = s_window && s_present && s_depth && s_id ? n : 0;
    return s_window_size != 0;
}

/* ---- sprites and windows ---------------------------------------------------------------------- */

static uint32_t Colour(uint16_t v)
{
    return 0xFF000000u | (uint32_t)s_now.brightness[v & 31] << 16 | (uint32_t)s_now.brightness[v >> 5 & 31] << 8 | s_now.brightness[v >> 10 & 31];
}

static int Round(float v) { return (int)floorf(v + 0.5f); }

static void Fill(int x0, int y0, int x1, int y1, uint32_t c, float depth, int id, int w, int h)
{
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    for (int y = y0; y < y1 && y < h; y++) for (int x = x0; x < x1 && x < w; x++) {
        const size_t o = (size_t)y * (size_t)w + (size_t)x;
        s_window[o] = c, s_depth[o] = depth, s_id[o] = (uint8_t)id;
    }
}

/* Does this sprite record ($80:9033: count, offset of the first chunk; chunks of 5 bytes: flags with bit 0 = 16x16,
 * x:s8, y:s8, block) put a sprite of this size here, drawn at (ox, oy)? */
static int RecordHas(uint32_t record, int ox, int oy, int x, int y, int size)
{
    if ((record >> 16) < 0xC0) return 0;
    const uint32_t at = record & 0x3FFFFF;
    if (at + 1 >= 0x300000) return 0;
    const int count = g_rom[at];
    for (uint32_t c = at + g_rom[at + 1], i = 0; count <= 64 && (int)i < count && c + 3 < 0x300000; i++, c += 5)
        if (ox + (int8_t)g_rom[c + 1] == x && oy + (int8_t)g_rom[c + 2] == y && (g_rom[c] & 1 ? 16 : 8) == size) return 1;
    return 0;
}

/* The body, or one of the parts it is made of. */
static int BodyHas(const Owner *o, int ox, int oy, int x, int y, int size)
{
    for (int i = 0; i < o->parts; i++) if (RecordHas(o->part[i].sprite, ox + o->part[i].x, oy + o->part[i].y, x, y, size)) return 1;
    return RecordHas(o->body, ox, oy, x, y, size);
}

static int IsPortrait(int tile, int size) { return size == 16 && (tile == kBoyPortrait || tile == kDogPortrait); }

static int s_late[kMaxOwners];      /* 1 + which of s_was he is, when the picture still has him as he was a frame ago */
static int s_slack[kMaxOwners], s_chunks[kMaxOwners], s_strange[kMaxOwners];     /* lines the drawn camera is off each one's; how many of his chunks the game has drawn, and others that are only near him */
/* Whose sprite this is: by the sprite records the game drew it from, the previous slot's owner first (an entity's sprites
 * lie side by side in OAM); else the one whose feet are nearest below its middle. -1: the HUD's, a menu's. */
static int OwnerOf(int tile, int x, int y, int size, int before, int *sure, int *near)
{
    *sure = 1, *near = 0;
    for (int k = before >= 0 ? -1 : 0; k < s_now.owners.count; k++) {
        const int i = k < 0 ? before : k;
        const Owner *o = &s_now.owners.o[i];
        if (o->asleep) continue;
        const int ox = o->x - s_now.scroll_x, oy = o->y - s_now.scroll_y;
        for (int slack = 0; slack <= 1; slack++)      /* the drawn camera may be a line off the entity's */
            if (BodyHas(o, ox, oy - o->z + slack, x, y, size) || RecordHas(o->shadow, ox, oy + slack, x, y, size)) { s_slack[i] = slack, s_chunks[i]++; return i; }
    }
    /* The game has missed a frame. Else every other frame of a spell the sprites of whoever moves were nobody's: they shone as an effect does, and those far from any feet lay flat on the screen. */
    for (int k = 0; k < s_was.owners.count && s_was.room == s_now.room; k++) {
        const Owner *o = &s_was.owners.o[k];
        const int ox = o->x - s_was.scroll_x, oy = o->y - s_was.scroll_y;
        if (o->asleep || !(BodyHas(o, ox, oy - o->z, x, y, size) || RecordHas(o->shadow, ox, oy, x, y, size))) continue;
        for (int i = 0; i < s_now.owners.count; i++) if (s_now.owners.o[i].id == o->id && !s_now.owners.o[i].asleep) { s_late[i] = 1 + k, s_chunks[i]++; return i; }
    }
    /* The HUD's faces, and only now: the wolf's back has the same two tiles, and taken for faces it stood beside his legs. */
    if (IsPortrait(tile, size)) return -1;
    *sure = 0;
    int best = -1, best_d = 48;
    for (int i = 0; i < s_now.owners.count; i++) {
        if (s_now.owners.o[i].asleep) continue;
        const int dx = abs(x + size / 2 - (s_now.owners.o[i].x - s_now.scroll_x));
        const int dy = s_now.owners.o[i].y - s_now.scroll_y - (y + size / 2);      /* above the feet */
        if (dx > 32 || dy < -16 || dy > 64) continue;
        const int d = dx + (dy < 0 ? -2 * dy : dy / 4);
        if (d < best_d) best = i, best_d = d;
    }
    if (best >= 0) s_strange[best]++;
    *near = best_d;
    return best;
}

/* Who carries people and gets a body for it, the rope lift and the ferry (soe_maps3d_rides.c): none of their sprites are drawn then. Only with depth, and where the room has its shape. */
static uint8_t s_rides[kMaxOwners];
static void FindRides(void)
{
    for (int i = 0; i < kMaxOwners; i++) {
        const Owner *o = &s_now.owners.o[i];
        s_rides[i] = i >= 2 && i < s_now.owners.count && !o->shot && !o->parts && Distance() > 0 && s_shown == &s_world_model && !s_world.flat && M3dRideOf(o->body, o->shadow);
    }
}

static int Aboard(const Owner *o) { float level, boards; return M3dRideCarries(o->x, o->y, &level, &boards); }

/* The grid of the room on screen, whichever model draws it. */
static struct { const uint16_t *bg1, *bg2; int cells_w, w, h; } s_room;

static void NameRoom(void)
{
    if (s_shown == &s_model) s_room.bg1 = s_scene.bg1, s_room.bg2 = s_scene.bg2, s_room.cells_w = s_scene.cells_w, s_room.w = s_scene.w, s_room.h = s_scene.h;
    else s_room.bg1 = s_world.bg1, s_room.bg2 = s_world.bg2, s_room.cells_w = s_world.cells_w, s_room.w = s_world.w, s_room.h = s_world.h;
}

/* The PPU's sprite picture: per screen dot the CGRAM index, the priority and the owner + 1 of the first sprite there. Round the game's screen lies as much
 * more of it as any picture shows; there is something only with whole sprites (ReadBeyond). */
enum { kBeside = 384, kAbove = 96, kBelow = 64, kPitch = 256 + 2 * kBeside, kRows = kAbove + kLines + kBelow };
static struct {
    uint8_t dot[kRows * kPitch], priority[kRows * kPitch], owner[kRows * kPitch];
    uint8_t loose[kRows * kPitch];  /* no character's: an effect, a number. 1 + how many of its rows lie below its owner's feet and stand upright all the same (JoinLoose) */
    uint8_t shines[kRows * kPitch]; /* an effect's or a projectile's bright dot: a light, not lit */
    struct { int from, to; } row[kRows];                      /* the dots in use, `to` not one of them */
    struct { int x0, y0, x1, y1; } box[kMaxOwners + 1];
    uint8_t grey[kMaxOwners + 1];   /* drawn in grey: the game has put them to sleep */
} s_sprites;
static int Dot(int sx, int sy) { return (sy + kAbove) * kPitch + sx + kBeside; }
static int Holds(int sx, int sy) { return sx >= -kBeside && sx < 256 + kBeside && sy >= -kAbove && sy < kLines + kBelow; }

static int Has(int owner) { return s_sprites.box[owner].x1 >= s_sprites.box[owner].x0; }     /* any dot at all */

static void NoSprites(void)
{
    uint8_t *const all[5] = { s_sprites.dot, s_sprites.priority, s_sprites.owner, s_sprites.loose, s_sprites.shines };
    for (int y = 0; y < kRows; y++) {
        const int from = s_sprites.row[y].from, wide = s_sprites.row[y].to - from;
        for (int k = 0; wide > 0 && k < 5; k++) memset(all[k] + Dot(from, y - kAbove), 0, (size_t)wide);
        s_sprites.row[y].from = 256, s_sprites.row[y].to = 0;
    }
    for (int i = 0; i <= kMaxOwners; i++) s_sprites.box[i].x0 = s_sprites.box[i].y0 = 9999, s_sprites.box[i].x1 = s_sprites.box[i].y1 = -9999, s_sprites.grey[i] = 0;
}

static void PutDot(int sx, int sy, int dot, int priority, int owner, int loose)
{
    const int at = Dot(sx, sy);
    if (!Holds(sx, sy) || s_sprites.dot[at]) return;
    s_sprites.dot[at] = (uint8_t)dot, s_sprites.priority[at] = (uint8_t)priority, s_sprites.owner[at] = (uint8_t)(owner + 1), s_sprites.loose[at] = (uint8_t)loose;
    if (sx < s_sprites.row[sy + kAbove].from) s_sprites.row[sy + kAbove].from = sx;
    if (sx >= s_sprites.row[sy + kAbove].to) s_sprites.row[sy + kAbove].to = sx + 1;
    if (sx < s_sprites.box[owner + 1].x0) s_sprites.box[owner + 1].x0 = sx;
    if (sx > s_sprites.box[owner + 1].x1) s_sprites.box[owner + 1].x1 = sx;
    if (sy < s_sprites.box[owner + 1].y0) s_sprites.box[owner + 1].y0 = sy;
    if (sy > s_sprites.box[owner + 1].y1) s_sprites.box[owner + 1].y1 = sy;
}

/* A dot of somebody that somebody else's sprite covers in the game, who stands further south. With depth the two stand apart in the picture, and one sees past the nearer one: under the beam of the lift
 * of 0x07 the Boy had no hair, for the beam hangs higher here than in the flat picture (DrawCovered). */
static struct Covered { int16_t sx, sy; uint8_t dot, priority, owner; } s_covered[1 << 14];
static int s_covereds;
static void Cover(int sx, int sy, int dot, int priority, int owner)
{
    enum { kApart = 4 };                    /* rows between the feet of both: less, and they stand side by side */
    const int front = s_sprites.owner[Dot(sx, sy)] - 1;
    if (owner < 0 || front < 0 || front == owner || s_sprites.loose[Dot(sx, sy)] || s_covereds >= (int)(sizeof s_covered / sizeof *s_covered)) return;
    if (s_now.owners.o[owner].y + kApart > s_now.owners.o[front].y) return;
    s_covered[s_covereds++] = (struct Covered){ (int16_t)sx, (int16_t)sy, (uint8_t)dot, (uint8_t)priority, (uint8_t)owner };
}

/* Is there no room at someone's feet, only black? Scenes keep people there until their turn: the ferryman of the desert stands behind the town's wall. Others wait in the map's first
 * corner, and the end of the first scene looks at the mansion's glass roof there: the Dog stood in it (0x03). */
static int Nowhere(const Owner *o)
{
    enum { kCorner = 16 };
    if (o->x < kCorner && o->y < kCorner) return 1;
    for (int dy = -8; dy <= 0; dy += 4) for (int dx = -8; dx <= 8; dx += 4) {
        const int x = o->x + dx, y = o->y + dy, ox = x + s_now.shift_x, oy = y + s_now.shift_y;
        if (x < 0 || y < 0 || x >= s_room.w || y >= s_room.h) continue;
        const int one = ox >= 0 && oy >= 0 && ox < s_room.w && oy < s_room.h ? M3dWorldDot(s_now.vram, s_now.tiles1, s_room.bg1[(oy >> 4) * s_room.cells_w + (ox >> 4)], ox, oy) : 0;
        const int two = M3dWorldDot(s_now.vram, s_now.tiles2, s_room.bg2[(y >> 4) * s_room.cells_w + (x >> 4)], x, y);
        if ((one && s_now.cgram[one] & 0x7FFF) || (two && s_now.cgram[two] & 0x7FFF)) return 0;
    }
    return 1;
}

/* Whole sprites (soe_whole_sprites.h): what the game has not drawn, because it lies outside its screen or because its sprites had run out, from what it holds in memory. The nearer ones first, as in OAM. */
static void ReadBeyond(void)
{
    static uint8_t dot[kSoeSpriteMost * kSoeSpriteMost];
    int order[kMaxOwners];
    if (!Completes()) return;
    for (int i = 0; i < s_now.owners.count; i++) {
        int k = i;
        for (; k > 0 && s_now.owners.o[order[k - 1]].y < s_now.owners.o[i].y; k--) order[k] = order[k - 1];
        order[k] = i;
    }
    for (int k = 0; k < s_now.owners.count; k++) {
        const int i = order[k];
        const Owner *o = s_late[i] ? &s_was.owners.o[s_late[i] - 1] : &s_now.owners.o[i];
        const int ox = o->x - (s_late[i] ? s_was.scroll_x : s_now.scroll_x), oy = o->y - (s_late[i] ? s_was.scroll_y : s_now.scroll_y) + s_slack[i];
        struct { uint32_t sprite; int x, y; } part[kSoeSpriteParts + 2];
        int parts = 0, in = 0;
        if (!(o->hides & 1) && !o->parts) part[0].sprite = o->body, part[0].x = ox, part[parts++].y = oy - o->z;
        for (int p = 0; p < o->parts && !(o->hides & 1); p++) part[parts].sprite = o->part[p].sprite, part[parts].x = ox + o->part[p].x, part[parts++].y = oy - o->z + o->part[p].y;
        if (!(o->hides & 2)) part[parts].sprite = o->shadow, part[parts].x = ox, part[parts++].y = oy;
        for (int p = 0; p < parts; p++) in += SoeSpriteChunks(part[p].sprite, part[p].x, part[p].y);
        /* Too many at once: the game's room for sprites, or for new tiles, was full, and he has only some of his chunks. With others near him he may just be a frame further than the picture. */
        const int lacks = s_chunks[i] && s_chunks[i] < in && !s_strange[i];
        if (lacks && Log()) fprintf(stderr, "[maps3d] owner %d at %d,%d: the game has drawn %d of %d chunks\n", i + 1, o->x, o->y, s_chunks[i], in);
        const SoeWsLook look = o->asleep ? SoeWholeSpritesInactive() : kSoeWsColour;
        if (s_rides[i]) continue;
        if (!o->priority || !look || (!in && Nowhere(o))) continue;
        s_sprites.grey[i + 1] = look == kSoeWsGrey;
        for (int p = 0; p < parts; p++) {
            int x, y, w, h;
            if (!SoeSpriteDotsIn(part[p].sprite, o->palette, dot, kSoeSpriteMost, &x, &y, &w, &h)) continue;
            for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) {
                const int sx = part[p].x + x + c, sy = part[p].y + y + r;
                if (!dot[r * w + c] || !(o->asleep || lacks || sx < 0 || sx >= 256 || sy < 0 || sy >= kLines) || !Holds(sx, sy)) continue;
                if (s_sprites.dot[Dot(sx, sy)]) Cover(sx, sy, dot[r * w + c], o->priority, i);
                else PutDot(sx, sy, dot[r * w + c], o->priority, i, 0);
            }
        }
    }
}

/* A sprite of the picture, and whose it is. */
typedef struct Piece { int x, y, size, attr, owner, sure, near, thing, below; } Piece;

/* What belongs to nobody and touches is one thing, with one owner: a cloud of a spell is six sprites, and each looked for the nearest feet by itself, so one half hung on the screen and the
 * other lay on the ground beside the Dog. And when a good part of it lies below those feet (a third) it is no shadow: all of it stands upright, on its lowest row. */
static void JoinLoose(Piece *p, int n, int hud_line)
{
    enum { kApart = 8 };        /* slots: the pieces of one thing lie side by side in OAM */
    for (int i = 0; i < n; i++) p[i].thing = i;
    for (int i = 0; i < n; i++) for (int k = i + 1; k < n && k <= i + kApart; k++) {
        const Piece *a = &p[i], *b = &p[k];
        if (a->sure || b->sure || a->y >= hud_line || b->y >= hud_line || ((a->attr ^ b->attr) & 0x0E00) || a->x > b->x + b->size || b->x > a->x + a->size || a->y > b->y + b->size || b->y > a->y + a->size) continue;
        const int from = p[k].thing, to = p[i].thing;
        for (int j = 0; j < n; j++) if (p[j].thing == from) p[j].thing = to;
    }
    for (int i = 0; i < n; i++) {
        if (p[i].thing != i || p[i].sure) continue;
        int best = -1, top = 999, end = -999;
        for (int j = 0; j < n; j++) if (p[j].thing == i) {
            top = p[j].y < top ? p[j].y : top, end = p[j].y + p[j].size > end ? p[j].y + p[j].size : end;
            if (p[j].owner >= 0 && (best < 0 || p[j].near < p[best].near)) best = j;
        }
        if (best < 0) continue;
        const int owner = p[best].owner, below = end - (s_now.owners.o[owner].y - s_now.scroll_y), stands = top < hud_line && below * 3 >= end - top && below < 255;
        for (int j = 0; j < n; j++) if (p[j].thing == i) p[j].owner = owner, p[j].below = stands ? below : 0;
    }
}

static void ReadSprites(int hud_line)
{
    static const uint8_t kSizes[8][2] = { { 8, 16 }, { 8, 32 }, { 8, 64 }, { 16, 32 }, { 16, 64 }, { 32, 64 }, { 16, 32 }, { 16, 32 } };
    const uint32_t first = (uint32_t)(s_now.obsel & 7) << 13, second = first + ((uint32_t)((s_now.obsel & 0x18) + 8) << 9);
    const int beside = Completes() ? kBeside : 0;      /* a sprite over the border has its other dots too */
    NoSprites();
    s_covereds = 0;
    memset(s_slack, 0, sizeof s_slack), memset(s_chunks, 0, sizeof s_chunks), memset(s_strange, 0, sizeof s_strange), memset(s_late, 0, sizeof s_late);
    if (!(s_now.main & 0x10)) return;
    Piece piece[128];
    int owner = -1, n = 0;
    for (int i = 0; i < 128; i++) {
        const uint16_t pos = s_now.oam[2 * i], attr = s_now.oam[2 * i + 1];
        const int hi = s_now.high[i >> 2] >> ((i & 3) * 2), size = kSizes[s_now.obsel >> 5][hi >> 1 & 1], tile = attr & 0x1FF;
        const int x = (pos & 255) - (hi & 1 ? 256 : 0), y = pos >> 8 >= 240 ? (pos >> 8) - 256 : pos >> 8;
        if (y >= kLines) continue;
        Piece *p = &piece[n];
        *p = (Piece){ .x = x, .y = y, .size = size, .attr = attr };
        p->owner = owner = OwnerOf(tile, x, y, size, owner, &p->sure, &p->near);
        if (owner >= 0 && p->sure && s_rides[owner]) continue;      /* it gets a body (DrawRides) */
        /* The HUD mod took the portraits: it draws them itself. */
        if (owner < 0 && y >= hud_line && IsPortrait(tile, size)) continue;
        n++;
    }
    JoinLoose(piece, n, hud_line);
    for (int i = 0; i < n; i++) {
        const Piece *p = &piece[i];
        const int x = p->x, y = p->y, size = p->size, attr = p->attr, tile = attr & 0x1FF;
        for (int row = 0; row < size; row++) {
            const int sy = (y + row) & 255, r = attr & 0x8000 ? size - 1 - row : row;
            if (sy >= kLines) continue;
            for (int col = 0; col < size; col++) {
                const int sx = x + col, c = attr & 0x4000 ? size - 1 - col : col, bit = 7 - (c & 7);
                if (sx < -beside || sx >= 256 + beside || (s_sprites.dot[Dot(sx, sy)] && !p->sure)) continue;
                const uint32_t t = (uint32_t)(((tile >> 4) + (r >> 3)) & 15) << 4 | (uint32_t)((tile + (c >> 3)) & 15);
                const uint32_t a = (attr & 0x100 ? second : first) + t * 16 + (uint32_t)(r & 7);
                const int lo = s_now.vram[a & 0x7FFF], up = s_now.vram[(a + 8) & 0x7FFF];
                const int dot = (lo >> bit & 1) | (lo >> (bit + 8) & 1) << 1 | (up >> bit & 1) << 2 | (up >> (bit + 8) & 1) << 3;
                if (!dot) continue;
                if (s_sprites.dot[Dot(sx, sy)]) Cover(sx, sy, 0x80 + 16 * (attr >> 9 & 7) + dot, attr >> 12 & 3, p->owner);
                else PutDot(sx, sy, 0x80 + 16 * (attr >> 9 & 7) + dot, attr >> 12 & 3, p->owner, p->sure ? 0 : 1 + p->below);
            }
        }
    }
}

/* A colour as the grey of the same brightness (Rec. 601 weights). */
static uint32_t Greyed(uint32_t c) { return 0xFF000000u | (((c >> 16 & 255) * 77 + (c >> 8 & 255) * 150 + (c & 255) * 29 + 128) >> 8) * 0x010101u; }

/* What the darkness on BG1 leaves of a colour at a dot of the screen. */
static uint32_t Veiled(int sx, int sy, uint32_t c)
{
    const int x = sx + s_now.veil_x, y = sy + s_now.veil_y;
    const uint32_t v = Colour(s_now.cgram[M3dWorldDot(s_now.vram, s_now.tiles1, s_now.vram[(y >> 4 & 31) * 32 + (x >> 4 & 31)], x, y)]);
    uint32_t out = 0xFF000000u;
    for (int k = 0; k < 24; k += 8) { const int left = (int)(c >> k & 255) - (int)(v >> k & 255); if (left > 0) out |= (uint32_t)left << k; }
    return out;
}

/* The darkness of a cave with a hole round the Boy: where rays are traced he carries a real lamp instead. The layer is dark but for
 * the hole; mist and tints are not, they stay. Once seen it holds for the room: the layer repeats every 512 pixels, so what it shows
 * further off is no measure. How wide the hole is. */
static struct { int on, room; float wide; } s_hole = { .room = -1 };
static void FindHole(void)
{
    enum { kStep = 4, kNear = 72 };
    const Owner *o = s_now.owners.count ? &s_now.owners.o[0] : NULL;
    if (s_hole.room != s_now.room) s_hole.room = s_now.room, s_hole.wide = 0;
    s_hole.on = 0;
    if (!s_now.veil || !s_lightable || !o) return;
    s_hole.on = s_hole.wide > 0;
    if (s_hole.on) return;
    const float full = 3.0f * (float)s_now.brightness[31], bx = (float)(o->x - s_now.scroll_x), by = (float)(o->y - s_now.scroll_y - 16);
    if (full < 3 * 128) return;                                  /* the picture still fades in */
    int all = 0, black = 0, lit = 0;
    for (int sy = 0; sy < kLines; sy += kStep)
        for (int sx = 0; sx < 256; sx += kStep, all++) {
            const uint32_t left = Veiled(sx, sy, Colour(0x7FFF));
            const float bright = (float)((left >> 16 & 255) + (left >> 8 & 255) + (left & 255));
            const float dx = (float)sx - bx, dy = (float)sy - by;
            black += bright < 0.3f * full, lit += bright > 0.4f * full && dx * dx + dy * dy < kNear * kNear;
        }
    if (4 * black < all) return;
    s_hole.wide = M3dClamp(sqrtf((float)(lit * kStep * kStep) / 3.1416f), 46, 56);
    s_hole.on = 1;
}

/* How deep everyone stands in water: they go in and come out step by step. As a rule they go down where the picture has them, a little to the back of it. In a pipe that runs east that
 * is the wall of it, so there they sink straight down into its water: s_sinks.
 * What bursts has no feet: its place is its middle, a third of it or more is drawn below that row, and it throws no shadow (the stings of 0x6D). It stands upright in one piece, on its lowest
 * row (s_floats: so many rows lie below its place), else its lower half lay on the ground as a shadow does. Nothing large: the body of a great beast may lie. */
static float s_wades[kMaxOwners], s_sinks[kMaxOwners], s_floats[kMaxOwners];
static float s_hangs[kMaxOwners];       /* the plane somebody hangs in, 0: he stands (Hang) */
static int s_over[kMaxOwners];          /* he hangs over the whole room (HangOver) */
static float Floats(int owner)
{
    enum { kSmall = 48 };
    const Owner *o = &s_now.owners.o[owner];
    const int high = s_sprites.box[owner + 1].y1 - s_sprites.box[owner + 1].y0 + 1, below = s_sprites.box[owner + 1].y1 + 1 + s_now.scroll_y - o->y;
    return owner >= 2 && !o->shot && !o->z && !o->shadow && Has(owner + 1) && high <= kSmall && below * 3 >= high ? (float)below : 0;
}
static void Wade(void)
{
    static int room = -1;
    for (int i = 0; i < kMaxOwners; i++) {
        const Owner *o = &s_now.owners.o[i];
        const int here = i < s_now.owners.count && !o->shot && !o->z && !s_rides[i] && !Aboard(o) && Water() && s_shown == &s_world_model && Distance() > 0;
        s_floats[i] = i < s_now.owners.count && s_shown == &s_world_model && Distance() > 0 ? Floats(i) : 0;
        const float to = here && !s_floats[i] ? M3dWaterWade(&s_world, o->x, o->y, o->plane, i < 2) : 0;
        const float sinks = here && M3dGutterEast(&s_world, o->x, o->y) ? to : 0;
        s_wades[i] = room != s_now.room || !here ? to : s_wades[i] + M3dClamp(to - s_wades[i], -1.5f * (float)Every(), 1.5f * (float)Every());
        s_sinks[i] = room != s_now.room || !here ? sinks : s_sinks[i] + M3dClamp(sinks - s_sinks[i], -1.5f * (float)Every(), 1.5f * (float)Every());
    }
    room = s_now.room;
}

/* Whom the water mirrors: everyone with sprites but shots. */
static float LevelOf(const Owner *o);
static void FindFigures(void)
{
    static M3dFigures f;
    f.count = 0, f.scroll_x = s_now.scroll_x, f.scroll_y = s_now.scroll_y;
    f.owner = s_sprites.owner + Dot(0, 0), f.dot = s_sprites.dot + Dot(0, 0), f.pitch = kPitch;
    for (int i = 0x80; i < 0x100; i++) f.colour[0][i] = Colour(s_now.cgram[i]), f.colour[1][i] = Greyed(f.colour[0][i]);
    for (int i = 0; i < s_now.owners.count && f.count < kM3dMaxWaders; i++)
        if (!s_now.owners.o[i].shot && Has(i + 1) && !M3dWaterOver(&s_world, s_now.owners.o[i].x, s_now.owners.o[i].y, s_now.owners.o[i].plane))
            f.figure[f.count++] = (M3dFigure){ i + 1, s_sprites.box[i + 1].x0, s_sprites.box[i + 1].y0, s_sprites.box[i + 1].x1, s_sprites.box[i + 1].y1, s_now.owners.o[i].y + (int)s_floats[i], s_wades[i], s_sprites.grey[i + 1], LevelOf(&s_now.owners.o[i]) };
    M3dWaterFigures(&f);
}

/* ---- light ------------------------------------------------------------------------------------- */

/* The height of the floor below someone. The hand-made rooms have one floor. */
static float FloorBelow(const Owner *o) { return s_shown == &s_world_model ? M3dWorldLevelOn(&s_world, o->x, o->y, o->plane) : 0; }

/* The height people are drawn at. Where the floor below them ends at once (a leap onto a rock, a sill the shape has and the picture has not) they come up or down in a few
 * frames, not in one. Whoever is somewhere else altogether was put there. */
static float FloorOf(const Owner *o)
{
    float level, boards;
    return !s_rides[o - s_now.owners.o] && !o->shot && M3dRideCarries(o->x, o->y, &level, &boards) ? level + boards : FloorBelow(o);
}
/* What the camera takes for his floor: whoever rides up a cliff goes as high as his lift, not as high as the rock painted behind it. */
static float CarriedOn(const Owner *o)
{
    float level, boards;
    return M3dRideCarries(o->x, o->y, &level, &boards) ? level : FloorBelow(o);
}
typedef struct Stands { uint32_t id; int x, y, room, met; float level; } Stands;      /* met: the game has shown some of him since he came here */
static Stands s_stands[kMaxOwners];
static void Stand(unsigned number)
{
    enum { kPut = 24, kLate = 4 };      /* pixels; frames */
    const float kGlide = 5;             /* pixels a frame, more than any stairs */
    static unsigned last;
    static int stood;
    Stands was[kMaxOwners];
    memcpy(was, s_stands, sizeof was);
    const int before = number - last <= kLate ? stood : 0;
    for (int i = 0; i < s_now.owners.count; i++) {
        const Owner *o = &s_now.owners.o[i];
        float level = FloorOf(o);
        int met = i < 2 || !o->id;
        for (int k = 0; k < before; k++)
            if (was[k].id == o->id && was[k].room == s_now.room && abs(was[k].x - o->x) + abs(was[k].y - o->y) < kPut) level = was[k].level + M3dClamp(level - was[k].level, -kGlide, kGlide), met |= was[k].met;
        s_stands[i] = (Stands){ o->id, o->x, o->y, s_now.room, met, level };
    }
    stood = s_now.owners.count, last = number;
}

/* The frame's rides, before anyone is stood on one. */
static void NameRides(void)
{
    M3dRidesBegin();
    for (int i = 0; i < s_now.owners.count; i++) {
        const Owner *o = &s_now.owners.o[i];
        if (!s_rides[i]) continue;
        const SoeWsLook look = o->asleep ? SoeWholeSpritesInactive() : kSoeWsColour;
        M3dRideSeen(&(M3dRide){ .id = o->id, .body = o->body, .shadow = o->shadow, .palette = o->palette, .grey = look == kSoeWsGrey, .shown = o->priority && look && !(o->hides & 1) && Widgets() != kM3dPartHidden,
                                .x = o->x, .row = (float)(o->y - o->z), .level = M3dRideLevel(&s_world, o->x, o->y - o->z, FloorBelow(o)), .line = (float)s_slack[i] });
    }
}
static void DrawRides(const M3dCamera *camera, int w, int h)
{
    static uint32_t colour[2][256];
    if (!M3dRidesAny()) return;
    for (int i = 0x80; i < 0x100; i++) colour[0][i] = Colour(s_now.cgram[i]), colour[1][i] = Greyed(colour[0][i]);
    M3dRidesDraw(camera, colour, Widgets() == kM3dPartMarked ? kM3dWidgetColour : 0, s_window, s_depth, s_id, kM3dRide, w, h);
}

static float LevelOf(const Owner *o) { return s_stands[o - s_now.owners.o].level; }

/* The lights of the frame as crosses in their colours, for the shape view. */
static void MarkLights(const M3dCamera *camera, int w, int h)
{
    const M3dLight *l;
    for (int i = 0, n = M3dLights(&l); i < n; i++) {
        const float most = fmaxf(l[i].r, fmaxf(l[i].g, fmaxf(l[i].b, 0.01f)));
        const uint32_t c = 0xFF000000u | (uint32_t)(255 * l[i].r / most) << 16 | (uint32_t)(255 * l[i].g / most) << 8 | (uint32_t)(255 * l[i].b / most);
        float x, y, d;
        M3dProject(camera, l[i].x, l[i].y, l[i].z, &x, &y, &d);
        const int cx = Round(x), cy = Round(y), a = 5 * s_drawn_scale, b = s_drawn_scale;
        Fill(cx - a - b, cy - 2 * b, cx + a + b, cy + 2 * b, 0xFF000000u, 1, kM3dUnlit, w, h);
        Fill(cx - 2 * b, cy - a - b, cx + 2 * b, cy + a + b, 0xFF000000u, 1, kM3dUnlit, w, h);
        Fill(cx - a, cy - b, cx + a, cy + b, c, 1, kM3dUnlit, w, h);
        Fill(cx - b, cy - a, cx + b, cy + a, c, 1, kM3dUnlit, w, h);
    }
}

/* The highest thing near a ground point, before it too: a light in a doorway would light nothing but the doorway. */
static float TopAround(float x, float z)
{
    float top = 0;
    for (int i = -2; i <= 2; i++) for (int j = 0; j <= 2; j++) top = fmaxf(top, M3dWorldTop(&s_world, x + (float)(i * 10), z + (float)(j * 6)));
    return top;
}

/* The light of the bright dots `mine` names in a screen box (of one owner: his own), at world height y over ground z (ground < 0: where the dots are). */
static void LightOfDots(int id, M3dLightKind kind, int x0, int y0, int x1, int y1, int owner, float ground, float radius)
{
    float n = 0, sx = 0, sy = 0, r = 0, g = 0, b = 0;
    if (owner) x0 = s_sprites.box[owner].x0, y0 = s_sprites.box[owner].y0, x1 = s_sprites.box[owner].x1, y1 = s_sprites.box[owner].y1;
    else x0 = x0 < 0 ? 0 : x0, y0 = y0 < 0 ? 0 : y0, x1 = x1 > 255 ? 255 : x1, y1 = y1 >= kLines ? kLines - 1 : y1;
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            if (!s_sprites.dot[Dot(x, y)] || (owner ? s_sprites.owner[Dot(x, y)] != owner : !s_sprites.loose[Dot(x, y)])) continue;
            const uint16_t c = s_now.cgram[s_sprites.dot[Dot(x, y)]];
            const float s = M3dShine(c, 0);
            if (s <= 0) continue;
            s_sprites.shines[Dot(x, y)] = 1;
            n += s, sx += s * (float)x, sy += s * (float)y;
            r += s * (float)(c & 31), g += s * (float)(c >> 5 & 31), b += s * (float)(c >> 10 & 31);
        }
    if (n < 8) return;
    const float k = fminf(2.4f, 1.8f * sqrtf(n / 60)) / n / 31, x = sx / n + (float)s_now.scroll_x, row = sy / n + (float)s_now.scroll_y;
    float z = ground >= 0 ? ground : row + 12;
    /* Drawn over a wall means in front of it: nearer along the line of sight until it is out of what stands there. */
    if (ground < 0) while (z - row < 72 && TopAround(x, z) + 4 > z - row) z += 4;
    M3dLightSeen(id, kind, x, fmaxf(4, z - row), z + 4, k * r, k * g, k * b, radius);
}

enum { kBlockDots = 16, kBlocksW = 256 / kBlockDots, kBlocksH = kLines / kBlockDots, kMaxLoose = 8, kSameLight = 40 };

static int IsElectric(uint16_t colour)
{
    const int r = colour & 31, b = colour >> 10 & 31;
    return b >= 24 && b - r >= 8;
}

/* Effects without a slot that says where they are (a burst over its target, drops of rain, electric arcs): touching blocks of bright dots
 * are one light, and it is the light that was nearest a frame ago, so it keeps its name while it travels. */
static void LooseLights(int electric_only, int hud_line)
{
    static int names;
    uint8_t bright[kBlocksH][kBlocksW] = { { 0 } };
    int taken[kMaxLoose], n = 0;
    const int limit = hud_line < kLines ? hud_line : kLines;
    for (int y = 0; y < limit; y += 2)
        for (int x = 0; x < 256; x += 2) {
            if (!s_sprites.loose[Dot(x, y)] || s_sprites.shines[Dot(x, y)]) continue;
            const uint16_t c = s_now.cgram[s_sprites.dot[Dot(x, y)]];
            if (electric_only ? IsElectric(c) : M3dShine(c, 0) > 0) bright[y / kBlockDots][x / kBlockDots] = 1;
        }
    for (int start = 0; start < kBlocksH * kBlocksW && n < kMaxLoose; start++) {
        int todo[kBlocksH * kBlocksW], open = 0, x0 = kBlocksW, y0 = kBlocksH, x1 = -1, y1 = -1;
        if (!bright[start / kBlocksW][start % kBlocksW]) continue;
        bright[start / kBlocksW][start % kBlocksW] = 0;
        todo[open++] = start;
        while (open) {
            const int at = todo[--open], x = at % kBlocksW, y = at / kBlocksW;
            if (x < x0) x0 = x;
            if (x > x1) x1 = x;
            if (y < y0) y0 = y;
            if (y > y1) y1 = y;
            for (int j = y - 1; j <= y + 1; j++) for (int i = x - 1; i <= x + 1; i++)
                if (i >= 0 && j >= 0 && i < kBlocksW && j < kBlocksH && bright[j][i]) bright[j][i] = 0, todo[open++] = j * kBlocksW + i;
        }
        const int bx0 = x0 * kBlockDots, by0 = y0 * kBlockDots, bx1 = (x1 + 1) * kBlockDots - 1, by1 = (y1 + 1) * kBlockDots - 1;
        if (electric_only) {
            int dots = 0;
            for (int y = by0; y <= by1 && y < limit && dots < 6; y++)
                for (int x = bx0; x <= bx1 && x < 256 && dots < 6; x++)
                    if (s_sprites.loose[Dot(x, y)] && s_sprites.dot[Dot(x, y)] && IsElectric(s_now.cgram[s_sprites.dot[Dot(x, y)]])) dots++;
            if (dots < 6) continue;
        }
        /* Its middle, to find last frame's light there. */
        const float mx = (float)((x0 + x1 + 1) * kBlockDots / 2 + s_now.scroll_x), my = (float)((y0 + y1 + 1) * kBlockDots / 2 + s_now.scroll_y);
        const M3dLight *l;
        float best = kSameLight * kSameLight;
        int id = 0;
        for (int i = 0, all = M3dLights(&l); i < all; i++) {
            const float dx = l[i].x - mx, dy = l[i].z - l[i].y - my, d = dx * dx + dy * dy;
            int free_name = l[i].kind == kLightEffect && d < best;
            for (int k = 0; k < n; k++) free_name &= taken[k] != l[i].id;
            if (free_name) best = d, id = l[i].id;
        }
        if (!id) id = 0x50000 + (names++ & 0xFFFF);
        taken[n++] = id;
        LightOfDots(id, kLightEffect, bx0, by0, bx1, by1 < limit ? by1 : limit - 1, 0, -1, 112);
    }
}

/* The Boy and the Dog glow when something works on them: the game pulses their palette. What is brighter than the palette they
 * had while nothing happened is the glow, and a little of it falls on what is near. */
static uint8_t s_glows[256];      /* CGRAM entries that shine now: the glow itself, mostly an outline */

static void Auras(void)
{
    memset(s_glows, 0, sizeof s_glows);
    static struct { uint16_t rest[16], last[16]; int row, still, flash; } s_skin[2];
    static int room = -1;
    if (room != s_now.room) memset(s_skin, 0, sizeof s_skin), room = s_now.room;
    for (int i = 0; i < 2 && i < s_now.owners.count; i++) {
        int count[16] = { 0 }, row = 0;
        if (!Has(i + 1)) continue;
        for (int y = s_sprites.box[i + 1].y0; y <= s_sprites.box[i + 1].y1; y++)
            for (int x = s_sprites.box[i + 1].x0; x <= s_sprites.box[i + 1].x1; x++) count[s_sprites.owner[Dot(x, y)] == i + 1 ? s_sprites.dot[Dot(x, y)] >> 4 : 0]++;
        for (int k = 9; k < 16; k++) if (count[k] > count[row ? row : 8]) row = k;
        if (!row && !(row = count[8] ? 8 : 0)) continue;
        const uint16_t *now = s_now.cgram + row * 16;
        /* The flash that says "rested" is a sign to the player and no light. */
        s_skin[i].flash = W(kRestedFlash + 2u * (uint32_t)i) ? 12 : s_skin[i].flash ? s_skin[i].flash - 1 : 0;
        if (s_skin[i].flash && s_skin[i].row == row) continue;
        s_skin[i].still = s_skin[i].row == row && !memcmp(s_skin[i].last, now, sizeof s_skin[i].last) ? s_skin[i].still + 1 : 0;
        memcpy(s_skin[i].last, now, sizeof s_skin[i].last);
        const int first = s_skin[i].row != row;
        s_skin[i].row = row;
        if (first || s_skin[i].still >= 90) memcpy(s_skin[i].rest, now, sizeof s_skin[i].rest);
        float more[3] = { 0 };
        for (int c = 1; c < 16; c++) {
            int far = 0;
            for (int k = 0; k < 3; k++) {
                const int d = (now[c] >> 5 * k & 31) - (s_skin[i].rest[c] >> 5 * k & 31);
                if (d > 0) more[k] += 4.5f * (float)d / 15 / 31, far += d;
            }
            s_glows[row * 16 + c] = far >= 8;
        }
        if (more[0] + more[1] + more[2] < 0.04f) continue;
        const Owner *o = &s_now.owners.o[i];
        const float level = LevelOf(o);
        M3dLightSeen(0x60000 + i, kLightAura, o->x, (float)o->z + level + 18, (float)o->y + level + 6, fminf(1, more[0]), fminf(1, more[1]), fminf(1, more[2]), 88);
        M3dLightOver(0x60000 + i, level, i + 1);
    }
}

/* The strongest weapon of each kind is made of light: its green dots shine and light what is near. */
static void WeaponLight(void)
{
    const int weapon = g_ram[kWeapon];
    if ((weapon != 0x08 && weapon != 0x10 && weapon != 0x18) || !s_now.owners.count || !Has(1)) return;
    int n = 0, sx = 0, sy = 0;
    for (int y = s_sprites.box[1].y0; y <= s_sprites.box[1].y1; y++)
        for (int x = s_sprites.box[1].x0; x <= s_sprites.box[1].x1; x++) {
            const uint16_t c = s_now.cgram[s_sprites.dot[Dot(x, y)]];
            const int r = c & 31, g = c >> 5 & 31, b = c >> 10 & 31;
            if (s_sprites.owner[Dot(x, y)] != 1 || !s_sprites.dot[Dot(x, y)] || g < 14 || g < r + 5 || g < b + 5) continue;
            s_sprites.shines[Dot(x, y)] = 1;
            n++, sx += x, sy += y;
        }
    if (n < 4) return;
    const Owner *o = &s_now.owners.o[0];
    const float level = LevelOf(o), k = M3dClamp(sqrtf((float)n / 40), 0.5f, 1), feet = (float)o->y + level;
    M3dLightSeen(0x68000, kLightAura, (float)(sx / n + s_now.scroll_x), fmaxf(level + 6, feet - (float)(sy / n + s_now.scroll_y)), feet + 5, 0.30f * k, 0.85f * k, 0.22f * k, 84);
    M3dLightOver(0x68000, level, 1);
}

/* Somebody who is a flame shines with all that is bright of him, however pale, and lights what is near. */
static void FlameLight(int i)
{
    enum { kBright = 14 };
    const Owner *o = &s_now.owners.o[i];
    float n = 0, sx = 0, sy = 0, c[3] = { 0, 0, 0 };
    for (int y = s_sprites.box[i + 1].y0; y <= s_sprites.box[i + 1].y1; y++)
        for (int x = s_sprites.box[i + 1].x0; x <= s_sprites.box[i + 1].x1; x++) {
            const uint16_t v = s_now.cgram[s_sprites.dot[Dot(x, y)]];
            if (s_sprites.owner[Dot(x, y)] != i + 1 || !s_sprites.dot[Dot(x, y)] || ((v & 31) < kBright && (v >> 5 & 31) < kBright && (v >> 10 & 31) < kBright)) continue;
            s_sprites.shines[Dot(x, y)] = 1;
            n++, sx += (float)x, sy += (float)y;
            for (int k = 0; k < 3; k++) c[k] += (float)(v >> 5 * k & 31) / 31;
        }
    if (n < 8) return;
    const float k = fminf(1.5f, 1.5f * sqrtf(n / 160)) / n, feet = (float)o->y + LevelOf(o);
    M3dLightSeen(0x38000 + (int)(o->id & 0x7FFF), kLightEffect, sx / n + (float)s_now.scroll_x, fmaxf(LevelOf(o) + 4, feet - sy / n - (float)s_now.scroll_y), feet + 6, k * c[0], k * c[1], k * c[2], 112);
}

/* A burst, a living spark, and the ball and the sparks in the open energy core: they are the light there is. All that is bright of the first two shines, of the core only what lies in its middle, not the
 * golden shell. They throw more light than an effect does, and further, outdoors as well, and have a wide round halo of their own (M3dAura). */
static M3dAura s_aura[kM3dMaxAuras];
static int s_auras;
static void BlazeLight(int i)
{
    static const struct { int red, green, blue, wide; float light, dots, radius, halo, reach; } kinds[] = {
        [kBurst] = { 14, 14, 32, 999, 3.6f, 500, 208, 100, 60 }, [kCore] = { 32, 19, 32, 11, 1.9f, 80, 136, 150, 34 }, [kSpark] = { 32, 32, 12, 999, 2.2f, 90, 144, 150, 34 } }, *k;
    const Owner *o = &s_now.owners.o[i];
    k = &kinds[o->blaze];
    float n = 0, sx = 0, sy = 0, c[3] = { 0, 0, 0 };
    for (int y = s_sprites.box[i + 1].y0; y <= s_sprites.box[i + 1].y1; y++)
        for (int x = s_sprites.box[i + 1].x0; x <= s_sprites.box[i + 1].x1; x++) {
            const uint16_t dot = s_now.cgram[s_sprites.dot[Dot(x, y)]];
            const int r = dot & 31, g = dot >> 5 & 31, b = dot >> 10 & 31;
            if (s_sprites.owner[Dot(x, y)] != i + 1 || !s_sprites.dot[Dot(x, y)] || abs(x + s_now.scroll_x - o->x) > k->wide || (r < k->red && g < k->green && b < k->blue)) continue;
            s_sprites.shines[Dot(x, y)] = 1;
            n++, sx += (float)x, sy += (float)y, c[0] += (float)r, c[1] += (float)g, c[2] += (float)b;
        }
    if (n < 8) return;
    const float most = fmaxf(c[0], fmaxf(c[1], c[2])), much = fminf(1, sqrtf(n / k->dots)), light = k->light * much / most, feet = (float)o->y + LevelOf(o);
    const float x = sx / n + (float)s_now.scroll_x, high = feet - sy / n - (float)s_now.scroll_y;
    M3dLightSeen(0x48000 + (int)(o->id & 0x7FFF), kLightEffect, x, fmaxf(LevelOf(o) + 6, high), feet + 8, light * c[0], light * c[1], light * c[2], k->radius);
    if (s_auras < kM3dMaxAuras) s_aura[s_auras++] = (M3dAura){ x, high, feet, k->reach * (0.4f + 0.6f * much), { k->halo * powf(c[0] / most, 1.5f), k->halo * powf(c[1] / most, 1.5f), k->halo * powf(c[2] / most, 1.5f) } };
}

/* Projectiles and spells: the game's own slots say which light is which from frame to frame, the picture how bright. */
static void MovingLights(int hud_line)
{
    static const float kLamp[2][3] = { { 0.92f, 0.68f, 0.38f }, { 0.50f, 0.58f, 0.72f } };
    for (int i = 0; Lamps() && i < 2 && i < s_now.owners.count; i++) {
        const Owner *o = &s_now.owners.o[i];
        const float level = LevelOf(o);
        if (Has(i + 1))
        {
            M3dLightSeen(0x70000 + i, kLightAura, o->x, (float)o->z + level + 20, (float)o->y + level + 8, kLamp[i][0], kLamp[i][1], kLamp[i][2], 128);
            M3dLightOver(0x70000 + i, level, i + 1);
        }
    }
    if (s_hole.on) {
        /* The Boy carries a torch. It shows as much of the ground as the hole did, and its flame is never still. */
        static float t;
        const Owner *o = &s_now.owners.o[0];
        const float level = LevelOf(o), k = 1 + 0.10f * sinf(t * 0.13f) + 0.08f * sinf(t * 0.31f + 2) + 0.05f * sinf(t * 0.73f + 1);
        t = fmodf(t + 1, 100 * 6.2831853f / 0.01f);
        M3dLightSeen(kCaveLamp, kLightAura, o->x, (float)o->z + level + 26, (float)o->y + level + 8, 1.45f * k, 1.06f * k, 0.60f * k, 3.6f * s_hole.wide);
        M3dLightOver(kCaveLamp, level, 1);
        M3dLightSize(kCaveLamp, 0, s_hole.wide * (1 + 0.25f * (k - 1)), 0);
    }
    Auras();
    WeaponLight();
    if (W(kOpenRing)) return;                 /* the ring's icons are no lights */
    for (int i = 0; i < s_now.owners.count; i++) {
        const Owner *o = &s_now.owners.o[i];
        if (o->shot) LightOfDots(0x30000 + o->shot, kLightShot, 0, 0, 0, 0, i + 1, (float)o->y + LevelOf(o), 112);
        if (o->burns && !o->asleep && Has(i + 1)) FlameLight(i);
        if (o->blaze && Has(i + 1)) BlazeLight(i);
        else if (o->stand_in && !s_world.outdoors && !o->shadow && Has(i + 1)) LightOfDots(0x48000 + i, kLightEffect, 0, 0, 0, 0, i + 1, (float)o->y + LevelOf(o) + 6, 128);
    }
    int playing = 0;
    for (int i = 0; i < kSpellSlots; i++) {
        const uint32_t shot = kShotSpells + (uint32_t)(i * kShotSpellStride);
        playing |= W(kPlaySpells + (uint32_t)(i * kPlaySpellStride) + 0x14);
        if (!W(shot + 0x14)) continue;
        playing = 1;
        const int x = (int16_t)W(shot + 0x48) - s_now.scroll_x, y = (int16_t)W(shot + 0x4A) - s_now.scroll_y;
        LightOfDots(0x40000 + i, kLightSpell, x - 20, y - 28, x + 20, y + 20, 0, -1, 128);
    }
    LooseLights(!playing, hud_line);
}

static void LogLights(unsigned number)
{
    const M3dLight *l;
    if (!Log() || number % (atoi(getenv("SOE_MAPS3D_LOG")) > 1 ? 1 : 30)) return;
    for (int i = 0, n = M3dLights(&l); i < n; i++)
        fprintf(stderr, "[maps3d] %u light %x kind %d at %.0f,%.0f,%.0f moves %.1f,%.1f,%.1f rgb %.2f,%.2f,%.2f\n", number, (unsigned)l[i].id,
                l[i].kind, l[i].x, l[i].y, l[i].z, l[i].vx, l[i].vy, l[i].vz, l[i].r, l[i].g, l[i].b);
}

/* ---- weather and air ---------------------------------------------------------------------------- */

/* Anything of it at all: it needs the light, and the heights of this room. The grid's lines lie over the picture, so it belongs under them too. */
static int Airy(void) { return s_lightable && Light() != kLightOff && s_world.room == s_now.room && View() != kM3dShape && View() != kM3dBones; }

/* The sky a frame further, and what falls, flies and crawls under it; between the lights' begin and end, for some of it shines. */
static void StepAir(const M3dCamera *camera)
{
    const M3dSky *sky = M3dSkyNow();
    static struct { float x, y; } was[kMaxOwners];
    M3dWalker walker[kMaxOwners];
    int n = 0;
    if (!Airy()) return;
    M3dSandStep(sky, &s_world, camera, s_now.vram, s_now.tiles1, s_now.tiles2, s_now.cgram);
    M3dSnowStep(sky, &s_world);
    for (int i = 0; i < s_now.owners.count; i++) {
        const Owner *o = &s_now.owners.o[i];
        const float x = o->x, y = o->y, vx = x - was[i].x, vy = y - was[i].y;
        was[i].x = x, was[i].y = y;
        if (o->shot || o->stand_in || !o->body) continue;
        if (s_rides[i] || Aboard(o)) continue;      /* the ground feels the ride, not who stands on it */
        walker[n++] = (M3dWalker){ x, y, fabsf(vx) < 8 ? vx : 0, fabsf(vy) < 8 ? vy : 0 };
        if (!o->z) M3dSandTread(&s_world, i, x, y, i == 1), M3dSnowTread(&s_world, i, x, y, i == 1);
    }
    M3dRidesTrack(&s_world);
    M3dMotesStep(sky, &s_world, camera);
    M3dFaunaStep(sky, &s_world, camera, walker, n);
}

static void DrawAir(const M3dCamera *camera, int w, int h)
{
    const M3dCanvas canvas = { s_window, s_depth, w, h, s_drawn_scale, camera, M3dSkyNow() };
    M3dFaunaDraw(&canvas);
    M3dMotesDraw(&canvas);
}

/* The lights as this frame's sprites and tiles show them. Before the sprites are drawn: it says which of them shine. */
static int s_magic;              /* faces that shine by themselves are in the room */
/* Their dots of the finished picture are lights, not lit: rows of it, side by side. */
static void MagicShines(int band, int bands, void *data)
{
    const int *size = data;
    for (size_t i = (size_t)size[1] * (size_t)band / (size_t)bands * (size_t)size[0]; i < (size_t)size[1] * (size_t)(band + 1) / (size_t)bands * (size_t)size[0]; i++)
        if (s_id[i] == kM3dRoom && s_window[i] >> 24 == kM3dIsMagic) s_id[i] = kM3dGlowing;
}

static void FindLights(const M3dCamera *camera, int hud_line)
{
    static const float kDay[3] = { 1, 1, 1 };
    const M3dSky *sky = M3dWeatherStep(Wish(), Airy() ? s_now.room : -1, s_now.veil, (float)s_now.brightness[31] / 255);
    M3dLightsDay(sky->busy ? sky->day : kDay);
    M3dLightsBegin(s_now.room);
    s_auras = 0;
    M3dLightsOfRoom(&s_world, s_now.vram, s_now.tiles1, s_now.tiles2, s_now.cgram, s_now.scroll_x, s_now.scroll_y, (s_drawn_w - 256) / 2, M3dGlows(&s_now.colours, 1));
    M3dBeamsFind(&s_world, s_now.vram, s_now.tiles2, s_now.cgram);
    s_magic = M3dFacesMagic(&s_world, s_now.scroll_x, s_now.scroll_y, s_now.cgram);
    M3dLavaLamps(s_now.scroll_x, s_now.scroll_y, (s_drawn_w - 256) / 2);
    MovingLights(hud_line);
    StepAir(camera);
    M3dLightsEnd();
}

/* Palettes on their way to white (lightning, a charm, the battle of 0x20): no colour is dark any more. 0 to 1. The first palette is the HUD's and stays. */
static float Whitened(void)
{
    int darkest = 31;
    for (int palette = 1; palette < 8; palette++) {
        int least = 31, any = 0;
        for (int i = palette * 16 + 1; i < palette * 16 + 16; i++) {
            const uint16_t c = s_now.cgram[i];
            const int r = c & 31, g = c >> 5 & 31, b = c >> 10 & 31, most = r > g ? (r > b ? r : b) : g > b ? g : b;
            any |= most;
            if (most < least) least = most;
        }
        if (any && least < darkest) darkest = least;
    }
    return M3dSmoothstep((float)(darkest - 3) / 12);
}

/* A flash that burns every colour of the room away: the game's picture is one white sheet, and behind it the game swaps the room (the laboratory of 1995 for that of the
 * flashback). Shading would show the room as a chalk model, and the swap with it. */
static float s_burnt;
static void BurnOut(int w, int h)
{
    enum { kFrom = 20, kAll = 29 };
    int least = 31;
    for (int i = 16; i < 128; i++) {
        const uint16_t c = s_now.cgram[i];
        if (!(i & 15)) continue;
        for (int k = 0; k < 15; k += 5) if ((c >> k & 31) < least) least = c >> k & 31;
    }
    s_burnt = M3dSmoothstep((float)(least - kFrom) / (kAll - kFrom));
    const uint32_t much = (uint32_t)(256 * s_burnt), white = (uint32_t)s_now.brightness[31];
    if (!much) return;
    for (size_t k = 0; k < (size_t)w * (size_t)h; k++) {
        uint32_t c = s_window[k], out = c & 0xFF000000u;
        for (int b = 0; b < 24; b += 8) { const uint32_t v = c >> b & 255; out |= (v * (256 - much) + white * much) >> 8 << b; }
        s_window[k] = out;
    }
}

/* How bright grey smoke is: as the room, darker where fires are its only light. */
static float s_grey = 0.6f;

/* The depth the light goes by. Where the picture is the game's own (w->flat) the faces are not in it, and here they are: for the room's own dots, whoever stands there keeps his.
 * One measure for each dot of the game, taken anew only when the camera has moved or the room has changed. */
static const float *LightDepth(const M3dCamera *camera, int w, int h)
{
    static float *deep, *faces;
    static uint32_t *px;
    static size_t size;
    static struct { M3dCamera c; int w, h, made; } was;
    const int n = s_drawn_scale, small_w = w / n, small_h = h / n;
    int made = 0;
    const M3dModel *m = s_shown == &s_world_model && s_world.flat && s_world.room == s_now.room ? M3dFacesFlat(&s_world, &s_world_model.texture[7], &made) : NULL;
    const size_t dots = (size_t)w * (size_t)h;
    if (!m || small_w * n != w || small_h * n != h) return s_depth;
    if (dots > size) free(deep), free(faces), free(px), deep = malloc(dots * sizeof *deep), faces = malloc(dots * sizeof *faces), px = malloc(dots * sizeof *px), size = deep && faces && px ? dots : 0, was.made = 0;
    if (size < dots) return s_depth;
    M3dCamera c = *camera;
    c.scale /= (float)n, c.half_w /= (float)n, c.half_h /= (float)n;
    if (was.made != made || was.w != small_w || was.h != small_h || memcmp(&was.c, &c, sizeof c)) {
        if (!M3dLookAt(m, &c, small_w, small_h)) return s_depth;
        M3dDraw(0, 0, px, faces);
        was.c = c, was.w = small_w, was.h = small_h, was.made = made;
    }
    for (int y = 0; y < h; y++) {
        const float *own = s_depth + (size_t)y * (size_t)w, *face = faces + (size_t)(y / n) * (size_t)small_w;
        const uint8_t *who = s_id + (size_t)y * (size_t)w;
        float *to = deep + (size_t)y * (size_t)w;
        for (int x = 0; x < small_w; x++, own += n, who += n, to += n) for (int k = 0; k < n; k++) to[k] = who[k] || own[k] < face[x] ? own[k] : face[x];
    }
    return deep;
}

static void LightUp(const M3dCamera *camera, int w, int h)
{
    static M3dLighting l;
    const int dramatic = Light() == kLightDramatic, sun = s_world.sunny;
    /* A room is darkened once a light of its own was seen in it, and slowly. */
    static struct { int room, lit; float dark, lone; } mood = { .room = -1 };
    const M3dLight *light;
    int near = 0, sunlit = 0;
    if (mood.room != s_now.room) mood.room = s_now.room, mood.lit = 0, mood.dark = 0, mood.lone = -1;
    for (int i = 0, n = M3dLights(&light); i < n; i++) {
        /* A torch far outside the picture lights nothing in it. */
        const float far = light[i].radius + 40;
        if (fabsf(light[i].x - (float)(s_now.scroll_x + 128)) > (float)(s_drawn_w / 2) + far || fabsf(light[i].z - light[i].y - (float)(s_now.scroll_y + kLines / 2)) > (float)(kLines / 2) + far) continue;
        near++;
        sunlit |= light[i].kind == kLightWindow || light[i].kind == kLightWell;
        mood.lit |= light[i].kind == kLightFlame || light[i].kind == kLightSpark || light[i].kind == kLightLiquid || (light[i].kind == kLightGlow && light[i].radius >= 140);
    }
    const float lone = !Has(1) && !Has(2) && near <= 2;
    mood.lone = mood.lone < 0 ? lone : mood.lone + (lone - mood.lone) * 0.1f;
    mood.lit |= M3dLavaAny();
    M3dLavaStep();
    mood.dark += ((float)(mood.lit && !sunlit ? 1 : mood.lit ? 0.35f : 0) - mood.dark) * 0.1f;
    l = (M3dLighting){ .world = &s_world, .camera = camera, .scroll_x = s_now.scroll_x, .scroll_y = s_now.scroll_y, .owner = s_sprites.owner + Dot(0, 0), .pitch = kPitch };
    /* Flat ground in the sun keeps the picture's own brightness; a room without a flame is not made dark for nothing. */
    l.sun = sun ? (dramatic ? 0.62f : 0.45f) : 0;
    /* Where the pictures are drawn as lit from: over the left shoulder. */
    l.sun_x = -0.45f, l.sun_y = 0.78f, l.sun_z = 0.435f;
    /* Clouds: the sun's light only, so what lies in their shadow keeps the light of the sky. */
    static float wind;
    wind = fmodf(wind + 0.14f, 2048 * 5);
    l.clouds = Wish()->clouds && Wish()->weather != kWeatherClear && !M3dCloudless(s_now.room) ? 0.55f : 0, l.wind_x = wind, l.wind_z = wind * 0.4f;
    /* What the artist drew dark is dark enough: a cellar, a cave. Half of it was too little to read. */
    const float drawn = M3dSmoothstep((s_world.drawn - 0.12f) / 0.13f), dark = mood.dark * drawn;
    l.ambient = sun ? 1.02f - l.sun : dramatic ? 0.98f - 0.10f * drawn - 0.38f * dark : 0.96f - 0.18f * dark;
    l.power = dramatic ? 1.25f : 0.8f;
    l.relief = Relief() ? 1 : 0;
    if (s_hole.on) l.sun = 0, l.ambient = 0.02f, l.people = 0.9f, l.power = 1.25f;
    M3dSkyLight(&l);
    /* Evening and clouds count on the lamps the Boy, the Dog and the room have. A scene without the two (the mansion's front before the story begins, where
     * one small lamp burns on the roof) was drawn dark enough, and hardly anything was left of it. */
    if (!s_hole.on) l.ambient = fmaxf(l.ambient, (mood.lone * 0.95f - 0.5f * l.sun) / fmaxf(l.sky_rgb[0], fmaxf(l.sky_rgb[1], l.sky_rgb[2])));
    l.air = !s_world.flat && M3dAirFind(M3dSkyNow(), &s_world, camera, &l);
    /* What is white already gets no lamp on top: the flash burned everything round the Boy away. */
    const float white = l.white = Whitened();
    memcpy(l.aura, s_aura, sizeof l.aura), l.auras = s_auras;
    if (white > 0) l.power *= 1 - 0.9f * white, l.sun *= 1 - white, l.ambient += (1 - l.ambient) * white;
    s_grey = 0.62f * (l.ambient + 0.5f * l.sun);
    l.sheen = 18.0f * (float)s_now.brightness[31] / 255;
    for (int i = 0; i < s_now.owners.count && l.casters < kM3dMaxCasters; i++) {
        const Owner *o = &s_now.owners.o[i];
        if (o->shot || !Has(i + 1)) continue;
        /* Whoever flies or leaps has a shadow of the game's on the ground below him. A second one, as far away as he is high, was one too many: his starts where that one lies. */
        const float level = LevelOf(o), high = s_over[i] ? s_hangs[i] - level - (float)(s_sprites.box[i + 1].y1 + 1 + s_now.scroll_y) : (float)o->z, lift = o->shadow && !(o->hides & 2) ? high : 0;
        l.caster[l.casters++] = (M3dCaster){ o->x, high - lift + level, s_over[i] ? s_hangs[i] : (float)o->y + level, i + 1, s_sprites.box[i + 1].x0, s_sprites.box[i + 1].y0,
                                             s_sprites.box[i + 1].x1, s_sprites.box[i + 1].y1, lift };
    }
    if (s_magic) M3dParallel(MagicShines, (int[2]){ w, h });
    M3dTrace(&l, s_window, LightDepth(camera, w, h), s_id, w, h, s_drawn_scale);
}

static void DrawSmoke(const M3dCamera *camera, int w, int h)
{
    static float was[8];
    M3dStir stir[8];
    int n = 0;
    for (int i = 0; i < s_now.owners.count && i < 8; i++) {
        const Owner *o = &s_now.owners.o[i];
        const float x = (float)o->x, vx = x - was[i];
        was[i] = x;
        if (!o->shot && fabsf(vx) < 8) stir[n++] = (M3dStir){ x, (float)o->y + LevelOf(o), vx };
    }
    const float fade = (float)s_now.brightness[31] / 255;
    M3dSmokeStep(s_now.room, camera, stir, n);
    M3dSmokeDraw(s_window, s_depth, w, h, s_drawn_scale, camera, (s_lightable ? s_grey : 0.6f) * fade, Light() == kLightDramatic ? fade : 0.7f * fade);
}

static void DrawVeil(int w)
{
    const int n = s_drawn_scale, extra = (s_drawn_w - 256) / 2;
    for (int y = 0; y < kLines * n; y++)
        for (int x = 0; x < w; x++) {
            const size_t o = (size_t)y * (size_t)w + (size_t)x;
            if (s_id[o] == kM3dRoom) s_window[o] = Veiled(x / n - extra, y / n, s_window[o]);
        }
}

/* A sprite dot's colour, 0 where the room covers it. Mode 1: OBJ3, BG1 high, BG2 high, OBJ2, BG1 low, BG2 low, OBJ1,
 * OBJ0. In a window's glow BG2 covers a character and colour math adds them back onto it: they stand in the light. */
static uint32_t ColourOver(int sx, int sy, int dot, int priority)
{
    const uint16_t own = s_now.cgram[dot];
    const int x = sx + s_now.scroll_x, y = sy + s_now.scroll_y;
    if (priority == 3 || x < 0 || y < 0 || x >= s_room.w || y >= s_room.h) return Colour(own);
    if (!s_world.flat && s_world.room == s_now.room && M3dWorldMark(&s_world, (float)x, (float)y, kM3dBeam)) return Colour(own);      /* the beam is not painted here */
    const int cell = (y >> 4) * s_room.cells_w + (x >> 4);
    const int ox = x + s_now.shift_x, oy = y + s_now.shift_y, in = ox >= 0 && oy >= 0 && ox < s_room.w && oy < s_room.h;
    const uint16_t word1 = in ? s_room.bg1[(oy >> 4) * s_room.cells_w + (ox >> 4)] : 0, word2 = s_room.bg2[cell];
    const int ray = s_lightable && !s_world.flat && s_shown == &s_world_model && s_world.shadows && M3dGlows(&s_now.colours, 1) && M3dRayAt(&s_world, x, y) == kM3dRaysOver;     /* the painted light of a window, left out */
    const int one = in && !s_now.veil ? M3dWorldDot(s_now.vram, s_now.tiles1, word1, ox, oy) : 0, two = ray ? 0 : M3dWorldDot(s_now.vram, s_now.tiles2, word2, x, y);
    if (one && (word1 & 0x2000))      /* a polished floor over them: their reflection */
        return (s_now.colours.cgadsub & 1) && (s_now.colours.sub & 0x10) && !(two && (word2 & 0x2000))
            ? Colour(M3dThrough(&s_now.colours, 1, s_now.cgram[one], own, 0x10)) : 0;
    const int over_bg1 = priority == 2 || !one;
    if (two && (word2 & 0x2000))
        return over_bg1 && M3dGlows(&s_now.colours, 0x10)
            ? Colour(M3dAdd(s_now.cgram[two], own, s_now.colours.cgadsub & 0x40)) : 0;
    return priority == 2 || (!one && !two) ? Colour(own) : 0;
}
static uint32_t SpriteColour(int sx, int sy) { return ColourOver(sx, sy, s_sprites.dot[Dot(sx, sy)], s_sprites.priority[Dot(sx, sy)]); }

/* The game's layers hide this dot of a character. Has every drawing that does so become faces? Then what stands there says whether he is hidden (FillBehind), not a drawing that lies nowhere any more. */
static int FacesHide(int sx, int sy)
{
    const int priority = s_sprites.priority[Dot(sx, sy)], x = sx + s_now.scroll_x, y = sy + s_now.scroll_y, ox = x + s_now.shift_x, oy = y + s_now.shift_y;
    if (!s_world.faced || s_shown != &s_world_model || s_world.room != s_now.room || x < 0 || y < 0 || x >= s_room.w || y >= s_room.h) return 0;
    const uint16_t word1 = ox >= 0 && oy >= 0 && ox < s_room.w && oy < s_room.h ? s_room.bg1[(oy >> 4) * s_room.cells_w + (ox >> 4)] : 0, word2 = s_room.bg2[(y >> 4) * s_room.cells_w + (x >> 4)];
    const int one = (priority < 2 || word1 & 0x2000) && M3dWorldDot(s_now.vram, s_now.tiles1, word1, ox, oy), two = (priority < 2 || word2 & 0x2000) && M3dWorldDot(s_now.vram, s_now.tiles2, word2, x, y);
    return (one || two) && (!one || M3dFaceHas(&s_world, ox, oy, 0)) && (!two || M3dFaceHas(&s_world, x, y, 1));
}

/* The same with the room's depth: what is seen at each dot of the finished picture says whether it hides one at this depth (M3dAs). Not
 * the game's layers: they say it for the flat picture, where things are elsewhere. But where the game shows a dot (`shown`) and what covers it here is the very piece of
 * the picture the game painted it over, the shape has that piece too near: the mouth of a cave, a hole in a wall, a doorway, a step. He stands before it. In the middle of the
 * window that is always so, the camera looks there along the game's own lines; toward the edges things really stand before one another, and there whom one plays (`mine`)
 * shimmers through, while most of them is hidden (s_lost). A face painted with what the game draws over people (kM3dIsFront) is no such piece: it hides with its own edge. `rise`: so much higher the slope they stand on is in this column. */
static struct Lost { int seen, hidden, covered, inside; float veil; } s_lost[2];         /* the Boy and the Dog: dots of the last picture one sees, those only the game shows, those the game hides too; pictures since he was inside a wall, counted down; how far they shimmer, 0 to 1 */
/* Whoever's dot this is stands with nothing before him: no wall, no thing within a wall's height to the south in his own column. What covers him in the picture all the same is tall, stands beside him and
 * leans outwards as everything tall does; the game never draws that over anybody (the front of the palace over its steps, 0x0B). A dot at his edge asks a little nearer to his middle: he goes
 * right up to that wall, and what begins where he ends is beside him, not before him. */
static float s_middle;                  /* of whom is being drawn, in the room */
static int NothingBefore(const M3dCamera *c, float x, float y, float depth)
{
    enum { kTall = 112, kStep = 4, kIn = 6, kLow = 12 };
    const float s = depth / (c->scale * c->distance), wx = c->x + (x + 0.5f - c->half_w) * s, q = c->z + (y + 0.5f - c->half_h) * s, sum = c->distance - depth + c->z + 2 * c->level;
    const float up = (sum - q) / 2, south = (sum + q) / 2, floor = fminf(up, fmaxf(M3dWorldAt(&s_world, s_world.top, wx, south), 0));
    for (int far = 2 * kStep; far <= kTall; far += kStep)
        for (int in = kIn; in <= 2 * kIn; in += kIn) {
            const float px = wx + fmaxf(-(float)in, fminf(s_middle - wx, (float)in)), pz = south + (float)far;
            if (fmaxf(M3dWorldAt(&s_world, s_world.top, px, pz), M3dWorldAt(&s_world, s_world.crown, px, pz)) > floor + kLow) return 0;
        }
    return 1;
}

/* Who hangs over the whole room (Hang) is hidden by nothing of it, as in the game, and among the others he has his place in the row, not the one he is drawn at: the Boy stands before the idol that comes
 * down over him. They are drawn after everybody else. */
static struct { int owner; float depth; } s_row;       /* who is being drawn, 1 + owner, 0: nobody of them; how deep his own row lies */
static int HidesHanging(size_t o)
{
    const int who = s_id[o] - 1;
    if (who == s_row.owner - 1 || who < 0) return 0;
    return who < s_now.owners.count && s_over[who] ? s_now.owners.o[who].y > s_now.owners.o[s_row.owner - 1].y : s_depth[o] < s_row.depth;
}

static void FillBehind(const M3dCamera *camera, int x0, int y0, int x1, int y1, uint32_t c, float depth, float rise, int above, int shown, int id, int mine, int w, int h)
{
    const float kBoards = 1.5f;         /* feet and a shadow lie on the boards that carry them */
    const float kSamePiece = 8;         /* room pixels between what the game painted there and what is seen here */
    /* Where nobody described the ground its height is a guess, and the game never draws it over anybody. */
    const int indoor_model = s_shown == &s_model && M3dProfileOf(s_now.room) && !M3dProfileOf(s_now.room)->outdoor;
    const float kRoofReach = 12, kThingSlack = 6, kFrontSlack = 2, kGroundSlack = indoor_model ? 2.0f : s_world.described && s_shown == &s_world_model ? 56 : 1e6f;
    int alone = -1;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    for (int y = y0; y < y1 && y < h; y++) for (int x = x0; x < x1 && x < w; x++) {
        const size_t o = (size_t)y * (size_t)w + (size_t)x;
        const uint32_t is = s_window[o] >> 24;
        const int front = is == kM3dIsFront && !above;      /* `above`: the game draws nothing over him */
        const int leaves = is == kM3dIsCrown || is == kM3dIsLeaf;
        /* Nothing was built here: the game's picture decides. In a hand-made hut the black round the floor is no mask: nobody hides in it. */
        if (s_depth[o] >= 1e8f && !shown && s_shown != &s_model) continue;
        float slack = s_id[o] == kM3dRide ? kBoards : s_id[o] ? 0 : front ? kFrontSlack : M3dIsBody(s_window[o]) ? kThingSlack : is == kM3dIsGround || above ? kGroundSlack : -kRoofReach;
        if (rise > 0 && !s_id[o]) slack = fmaxf(slack, 2 * rise + 4);
        const float beside = fmaxf(fabsf((float)x - camera->half_w), fabsf((float)y - camera->half_h)) * (depth - s_depth[o]) / (camera->scale * camera->distance);
        int hides = s_depth[o] < depth - slack && (s_id[o] || !shown || front || (beside > kSamePiece && !leaves) || indoor_model);
        if (hides && shown && !s_id[o] && s_shown == &s_world_model && camera->distance > 0) {
            if (alone < 0) alone = NothingBefore(camera, (float)x, (float)y, depth);
            hides = !alone;
        }
        if (s_row.owner) hides = HidesHanging(o);
        if (hides) {
            if (mine && !shown) s_lost[mine - 1].covered++;
            if (mine && (shown || front) && !s_id[o]) {      /* whole, not cut where the drawing that hides him in the game ends */
                const uint32_t part = (uint32_t)(6 * s_lost[mine - 1].veil + 0.5f), was = s_window[o];      /* sixteenths */
                s_window[o] = is << 24 | (((was & 0xFF00FF) * (16 - part) + (c & 0xFF00FF) * part) >> 4 & 0xFF00FF) | (((was & 0xFF00) * (16 - part) + (c & 0xFF00) * part) >> 4 & 0xFF00);
                s_lost[mine - 1].hidden += shown;
            }
            continue;
        }
        if (mine) s_lost[mine - 1].seen++;
        s_window[o] = c, s_depth[o] = depth, s_id[o] = (uint8_t)id;
    }
}

/* Does the game show him? Two dozen dots of a hundred are nobody: a foot beside the wall he is behind. */
static int GameShows(int owner, int enough)
{
    int dots = 0;
    for (int sy = s_sprites.box[owner].y0; sy <= s_sprites.box[owner].y1; sy++) for (int sx = s_sprites.box[owner].x0; sx <= s_sprites.box[owner].x1; sx++)
        if (sx >= 0 && sx < 256 && sy >= 0 && sy < kLines && s_sprites.owner[Dot(sx, sy)] == owner && s_sprites.dot[Dot(sx, sy)] && SpriteColour(sx, sy) && ++dots >= enough) return 1;
    return 0;
}

/* What hangs on a wall (the winged idol of 0x58) has its place on top of it, where nobody walks, and its picture below that row (or its bulk below it,
 * with chains above): laid on the ground it would vanish behind the wall. It hangs upright, just before the foremost thing it is drawn over.
 * So does whom a scene puts into the middle of a wall while the game shows him whole: thrown out of a flash of light before a house front.
 *
 * Who floats: the game draws him over the whole room, without a shadow, at no height. One of them whose picture reaches far below his place, large, hangs over the room wherever he is
 * and also while he moves (`s_over`): Rimsala's idol comes down before the wall, and it was behind it, lay on the floor, or hung, from one frame to the next.
 * Not what a script plays on a stand-in: the faces of 0x09 lie on the statue's body, not before the foremost of it. */
static int Floating(int i) { const Owner *o = &s_now.owners.o[i]; return i >= 2 && !o->shot && !o->z && !o->shadow && !o->asleep && o->priority == 3; }

/* The box of his sprite in the room, all of it, also what lies outside the game's screen. */
static int WholeBox(int i, int box[4])
{
    const Owner *o = &s_now.owners.o[i];
    if (!SoeSpriteBox(o->body, &box[0], &box[1], &box[2], &box[3])) return 0;
    box[0] += o->x, box[2] += o->x, box[1] += o->y, box[3] += o->y;
    return 1;
}

static int HangsOver(int i)
{
    enum { kLarge = 48 };                   /* what is smaller stands on its lowest row (Floats) */
    int box[4];
    return Floating(i) && !s_now.owners.o[i].stand_in && !s_now.owners.o[i].parts && WholeBox(i, box) && box[3] - box[1] > kLarge && (box[3] - s_now.owners.o[i].y) * 3 >= box[3] - box[1];
}

/* The plane he hangs in: his lowest row, or just before the foremost thing he is drawn over. */
static float HangingPlane(int i)
{
    enum { kStep = 8 };
    int box[4];
    if (!WholeBox(i, box)) return 0;
    const float level = LevelOf(&s_now.owners.o[i]);
    float plane = fmaxf((float)box[3], (float)s_now.owners.o[i].y) + level;
    for (int y = box[1] < 0 ? 0 : box[1] / kM3dNode; y <= (box[3] - 1) / kM3dNode && y < s_world.nodes_h; y++)
        for (int x = box[0] < 0 ? 0 : box[0] / kM3dNode; x <= (box[2] - 1) / kM3dNode && x < s_world.nodes_w; x++) {
            const int n = y * s_world.nodes_w + x;
            const float top = s_world.cover[n] ? fmaxf(s_world.high[n], s_world.low[n]) : s_world.low[n];
            if (top > level + kStep) plane = fmaxf(plane, (float)((y + 1) * kM3dNode) + top);
        }
    return plane;
}

/* What hangs over the room, and what it carries: a floating one that touches it and keeps its distance to it (the jewel in the idol's claws). They share the foremost of their planes, or they would
 * come apart in a picture with depth. Nobody jumps from plane to plane: he glides. */
static void HangOver(int deep)
{
    enum { kGlide = 2 };                    /* pixels a frame */
    static struct Hung { uint32_t id; int x, y; float ahead; } was[kMaxOwners];
    static int count, room;
    struct Hung now[kMaxOwners];
    float plane[kMaxOwners];
    const int on = deep && s_shown == &s_world_model && !s_world.flat;
    int before[kMaxOwners], hangs[kMaxOwners];
    for (int i = 0; i < s_now.owners.count; i++) {
        s_over[i] = hangs[i] = on && HangsOver(i), plane[i] = s_over[i] ? HangingPlane(i) : 0, before[i] = -1;
        for (int k = 0; k < count && room == s_now.room; k++) if (was[k].id == s_now.owners.o[i].id) before[i] = k;
    }
    for (int i = 0; i < s_now.owners.count; i++) for (int k = 0; hangs[i] && k < s_now.owners.count; k++) {
        const Owner *a = &s_now.owners.o[i], *b = &s_now.owners.o[k];
        int one[4], two[4];
        if (k == i || !Floating(k) || before[i] < 0 || before[k] < 0 || b->x - a->x != was[before[k]].x - was[before[i]].x || b->y - a->y != was[before[k]].y - was[before[i]].y) continue;
        if (!WholeBox(i, one) || !WholeBox(k, two) || one[0] > two[2] || two[0] > one[2] || one[1] > two[3] || two[1] > one[3]) continue;
        plane[i] = plane[k] = fmaxf(plane[i], fmaxf(plane[k], HangingPlane(k))), s_over[k] = 1;
    }
    for (int i = 0; i < s_now.owners.count; i++) {
        const Owner *o = &s_now.owners.o[i];
        const float row = (float)o->y + LevelOf(o), to = s_over[i] ? plane[i] - row : s_hangs[i] > 0 ? s_hangs[i] - row : 0, from = before[i] < 0 ? to : was[before[i]].ahead;
        const float ahead = !on || !Floating(i) ? 0 : from + M3dClamp(to - from, -kGlide * (float)Every(), kGlide * (float)Every());
        now[i] = (struct Hung){ o->id, o->x, o->y, ahead };
        if (ahead) s_over[i] = 1;
        if (s_over[i]) s_hangs[i] = row + ahead;
    }
    memcpy(was, now, sizeof was), count = s_now.owners.count, room = s_now.room;
}
/* The ropes a ride hangs on are somebody of their own in the game, and go where it goes: they hang in its plane, or they would lie on whatever rock is painted behind them. */
static void HangRopes(void)
{
    for (int i = 2; i < s_now.owners.count && M3dRidesAny(); i++) {
        int box[4];
        float plane;
        const Owner *o = &s_now.owners.o[i];
        if (s_rides[i] || o->shot || o->z || o->shadow || !WholeBox(i, box)) continue;
        if (M3dRideHangsOn(o->x, box[1], box[3], &plane)) s_hangs[i] = plane, s_over[i] = 1;
    }
}
static int ShownWhole(int owner)
{
    int all = 0, shown = 0;
    for (int sy = s_sprites.box[owner].y0; sy <= s_sprites.box[owner].y1; sy++) for (int sx = s_sprites.box[owner].x0; sx <= s_sprites.box[owner].x1; sx++)
        if (s_sprites.owner[Dot(sx, sy)] == owner && s_sprites.dot[Dot(sx, sy)]) all++, shown += SpriteColour(sx, sy) != 0;
    return shown >= 32 && shown * 10 >= all * 9;
}
static void Hang(int deep)
{
    enum { kRests = 8, kWall = 48 };        /* pixels above the floor: less is a step; less and the wall is only just before him (FillBehind) */
    static struct { int x, y; } was[kMaxOwners];
    for (int i = 0; i < kMaxOwners; i++) {
        const Owner *o = &s_now.owners.o[i];
        s_hangs[i] = 0;
        if (i >= s_now.owners.count) continue;
        const int still = was[i].x == o->x && was[i].y == o->y, gx = o->x / kM3dNode, gy = o->y / kM3dNode, at = gy * s_world.nodes_w + gx;
        was[i].x = o->x, was[i].y = o->y;
        if (o->shot || o->z || s_shown != &s_world_model || s_world.flat || gx < 0 || gy < 0 || gx >= s_world.nodes_w || gy >= s_world.nodes_h) continue;
        const int x0 = s_sprites.box[i + 1].x0 + s_now.scroll_x, x1 = s_sprites.box[i + 1].x1 + s_now.scroll_x, y0 = s_sprites.box[i + 1].y0 + s_now.scroll_y, y1 = s_sprites.box[i + 1].y1 + s_now.scroll_y;
        if (!Has(i + 1) || fmaxf(s_world.low[at], s_world.cover[at] ? s_world.high[at] : 0) < LevelOf(o) + kRests) continue;
        if ((i < 2 || !still || s_world.walk[at] || (y0 < o->y && (y1 <= o->y + kRests || y1 - o->y <= o->y - y0))) && (!deep || s_world.low[at] < LevelOf(o) + kWall || !ShownWhole(i + 1))) continue;
        for (int y = y0 < 0 ? 0 : y0 / kM3dNode; y <= y1 / kM3dNode && y < s_world.nodes_h; y++)
            for (int x = x0 < 0 ? 0 : x0 / kM3dNode; x <= x1 / kM3dNode && x < s_world.nodes_w; x++) {
                const int n = y * s_world.nodes_w + x;
                s_hangs[i] = fmaxf(s_hangs[i], (float)((y + 1) * kM3dNode) + (s_world.cover[n] ? fmaxf(s_world.high[n], s_world.low[n]) : s_world.low[n]));
            }
    }
}

/* On stairs that run sideways the steps beside someone's feet lie higher: they would cover half of whoever goes up or down there. How much higher the floor is in this column; 0: level,
 * or a wall and no slope. */
static float RiseAt(const Owner *o, int x, float level)
{
    const int far = abs(x - o->x);
    if (s_shown != &s_world_model || s_world.flat || !far || far > 32) return 0;
    const float rise = M3dWorldLevelOn(&s_world, x, o->y, o->plane) - level, near = M3dWorldLevelOn(&s_world, (x + o->x) / 2, o->y, o->plane) - level;
    return rise > 0 && rise <= 1.25f * (float)far + 2 && near > 0 ? rise : 0;
}

/* Is it a statue or a post that hides him: something one sees past, left and right of him, for at least half of his height? He is behind it and nowhere else, and comes out on either side. */
static int SeenPast(const M3dCamera *camera, int owner, int w, int h)
{
    enum { kBeside = 24, kRows = 8 };
    const Owner *o = &s_now.owners.o[owner];
    const float level = LevelOf(o) - s_wades[owner], z = (float)o->y + level, top = (float)(s_sprites.box[owner + 1].y0 + s_now.scroll_y);
    for (int side = 0; side < 2; side++) {
        const float x = (float)((side ? s_sprites.box[owner + 1].x1 + kBeside : s_sprites.box[owner + 1].x0 - kBeside) + s_now.scroll_x);
        int open = 0;
        for (int r = 0; r < kRows; r++) {
            float px, py, d;
            M3dProject(camera, x, z - top - ((float)o->y - top) * ((float)r + 0.5f) / kRows, z, &px, &py, &d);
            const int ix = (int)floorf(px), iy = (int)floorf(py);
            open += ix >= 0 && iy >= 0 && ix < w && iy < h && s_depth[(size_t)iy * (size_t)w + (size_t)ix] > d - kBeside / 2;
        }
        if (open * 2 < kRows) return 0;
    }
    return 1;
}

/* Behind the edge of a wall one sees enough of them, a sixth is enough; a statue covers them altogether, also while nothing of them is left to see. Nor does he shimmer whom the game hides for
 * the most part, and half a second longer: he walks inside a wall, and comes out of it past its edge. It comes and goes within a fifth of a second, and does not flicker at the border. */
static void Shimmer(const M3dCamera *camera, int w, int h)
{
    for (int i = 0; i < 2; i++) {
        struct Lost *l = &s_lost[i];
        const int all = l->seen + l->hidden;
        l->inside = l->covered > all ? 30 : l->inside ? l->inside - 1 : 0;
        const int lost = all && !l->inside && l->hidden * 12 > all * (l->veil > 0 ? 9 : 10) && i < s_now.owners.count && Has(i + 1) && !SeenPast(camera, i, w, h);
        l->veil = M3dClamp(l->veil + (lost ? 1 : -1) / 12.0f, 0, 1), l->seen = l->hidden = l->covered = 0;
    }
}

/* How high the piece lies that the game paints at a map pixel: whom it covers there because he walks behind it, on another plane, it does not cover here. */
static float Raised(int x, int row)
{
    if (x < 0 || row < 0 || x >= s_world.w || row >= s_world.h || !s_world.level) return 0;
    const int i = row / kM3dNode * s_world.nodes_w + x / kM3dNode;
    return s_world.cover[i] ? fmaxf(s_world.low[i], s_world.high[i]) : s_world.low[i];
}

/* The line that says that all sprites of this room lie on one sheet, NULL as everywhere else: there each stands upright on its own feet. One drawing made of many of them, a bolt
 * of lightning from the sky to a roof, would fall apart, for the feet of its pieces lie at different depths, and some belong to nobody and stay where the flat picture has them. */
static const M3dRough *Screen(void)
{
    int next = 0;
    const M3dRough *l = NULL;
    if (s_shown == &s_world_model && !s_world.flat) while ((l = M3dRoughOf(s_now.room, &next)) && l->kind != kRoughScreen) continue;
    return l;
}

/* A dot the game's layers hide, of someone they have shown before: things stand elsewhere in a picture with depth, and what is seen there decides (FillBehind). Not the pipes:
 * who is in one is hidden by it. */
static int Passes(int sx, int sy)
{
    const float x = (float)(sx + s_now.scroll_x), row = (float)(sy + s_now.scroll_y);
    const int cell = x < 0 || row < 0 || x >= s_world.w || row >= s_world.h ? -1 : (int)row / 16 * s_world.cells_w + (int)x / 16;
    return s_shown != &s_world_model || cell < 0 || !M3dGutterHides(cell);
}

/* Does something of the room stand at this dot of someone's that could hide him? */
static int Rises(int owner, int sx, int sy)
{
    const float x = (float)(sx + s_now.scroll_x), row = (float)(sy + s_now.scroll_y), level = LevelOf(&s_now.owners.o[owner]);
    return s_shown != &s_world_model || M3dWorldTop(&s_world, x, row) > level + 6 || Raised((int)x, (int)row) > level + 6;
}

/* Nobody is shown in pieces: of whom the game shows a dot, or whom something hides that stands in the room, all is drawn. Else a dog behind a wall was a neck and a paw: the wall that hid
 * the rest of him in the flat picture stands beside him here. */
static uint8_t s_whole[kMaxOwners];
static void FindWhole(int deep)
{
    memset(s_whole, 0, sizeof s_whole);
    for (int i = 0; deep && i < s_now.owners.count; i++) {
        if (!s_stands[i].met) continue;
        for (int sy = s_sprites.box[i + 1].y0; sy <= s_sprites.box[i + 1].y1 && !s_whole[i]; sy++) for (int sx = s_sprites.box[i + 1].x0; sx <= s_sprites.box[i + 1].x1 && !s_whole[i]; sx++)
            s_whole[i] = s_sprites.dot[Dot(sx, sy)] && s_sprites.owner[Dot(sx, sy)] == i + 1 && (SpriteColour(sx, sy) || (s_sprites.priority[Dot(sx, sy)] >= 2 && Passes(sx, sy) && (Rises(i, sx, sy) || FacesHide(sx, sy))));
    }
}

/* The next dot is of one who hangs over the room, or of nobody of them. */
static void InRow(const M3dCamera *camera, int owner, float x, float row)
{
    float sx, sy;
    s_row.owner = s_over[owner] ? owner + 1 : 0;
    const float feet = (float)s_now.owners.o[owner].y + LevelOf(&s_now.owners.o[owner]);
    if (s_row.owner) M3dProject(camera, x, feet - row, feet, &sx, &sy, &s_row.depth);
}

/* Whoever stands behind somebody else, as far as he is seen past him here (Cover). The nearer one's dots are nearer and stay. */
static void DrawCovered(const M3dCamera *camera, const M3dPipeRing *ring, int over, int w, int h)
{
    for (int k = s_covereds - 1; k >= 0; k--) {        /* his own sprites lie one over the other: the first of them is on top, so it comes last */
        const struct Covered *c = &s_covered[k];
        const int owner = c->owner;
        const float x = (float)(c->sx + s_now.scroll_x), row = (float)(c->sy + s_now.scroll_y), feet = (float)s_now.owners.o[owner].y, wades = s_wades[owner], sinks = s_sinks[owner];
        if (s_over[owner] != over) continue;
        if (!over && (row >= feet - wades || s_floats[owner] > 0)) continue;      /* a shadow, or what is under water */
        uint32_t colour = ColourOver(c->sx, c->sy, c->dot, c->priority);
        const int shown = colour != 0;
        if (!shown && s_whole[owner] && c->priority >= 2 && Passes(c->sx, c->sy)) colour = Colour(s_now.cgram[c->dot]);
        if (!colour) continue;
        if (s_sprites.grey[owner + 1]) colour = Greyed(colour);
        const float level = LevelOf(&s_now.owners.o[owner]) - wades, z = s_hangs[owner] > 0 ? s_hangs[owner] : feet + level;
        float x0, y0, x1, y1, unused, d;
        M3dProject(camera, x, z - row, z + sinks, &x0, &y0, &d);
        M3dProject(camera, x + 1, z - row, z + sinks, &x1, &unused, &d);
        M3dProject(camera, x, z - row - 1, z + sinks, &unused, &y1, &d);
        if (M3dRingHides(&ring[owner], (x0 + x1) / 2, (y0 + y1) / 2)) continue;
        s_middle = s_now.owners.o[owner].x;
        InRow(camera, owner, x, row);
        FillBehind(camera, Round(x0), Round(y0), Round(x1), Round(y1), colour, d, RiseAt(&s_now.owners.o[owner], (int)x, level + wades), c->priority == 3, shown, owner + 1, 0, w, h);
    }
}

static void DrawSprites(const M3dCamera *camera, int w, int h)
{
    Hang(camera->distance > 0);
    HangOver(camera->distance > 0);
    HangRopes();
    Shimmer(camera, w, h);
    /* Who waits behind a curtain is not seen through the slit beside it: somebody new comes into view when the game shows a first dot of him. */
    for (int i = 0; i < s_now.owners.count; i++) if (!s_stands[i].met) s_stands[i].met = GameShows(i + 1, 1);
    const int n = s_drawn_scale, extra = (s_drawn_w - 256) / 2, deep = camera->distance > 0;
    const M3dRough *screen = deep ? Screen() : NULL;
    FindWhole(deep);
    static M3dPipeRing ring[kMaxOwners];
    for (int i = 0; i < s_now.owners.count; i++) if (deep && s_shown == &s_world_model) M3dGutterRing(camera, s_now.owners.o[i].x, s_now.owners.o[i].y, &ring[i]); else ring[i].way = 0;
    int overs = 0;
    for (int i = 0; i < s_now.owners.count; i++) overs |= s_over[i];
    for (int over = 0; over <= overs; over++) {
    if (over && !screen) s_row.owner = 0, DrawCovered(camera, ring, 0, w, h);
    for (int sy = -kAbove; sy < kLines + kBelow; sy++)
        for (int sx = s_sprites.row[sy + kAbove].from; sx < s_sprites.row[sy + kAbove].to; sx++) {
            const int owner = s_sprites.owner[Dot(sx, sy)] - 1;
            if (over != (owner >= 0 && s_over[owner])) continue;
            uint32_t colour = s_sprites.dot[Dot(sx, sy)] ? SpriteColour(sx, sy) : 0;
            /* The game's layers hide someone where the picture is flat. Only what the game puts under both of them altogether stays hidden with depth too, and whom it hides in a pipe. */
            const int shown = colour != 0;
            if (!colour && s_sprites.dot[Dot(sx, sy)] && owner >= 0 && s_whole[owner] && s_sprites.priority[Dot(sx, sy)] >= 2 && Passes(sx, sy)) colour = Colour(s_now.cgram[s_sprites.dot[Dot(sx, sy)]]);
            if (!colour) continue;
            if (s_sprites.grey[owner + 1]) colour = Greyed(colour);
            /* Colour math leaves sprites of the first four palettes alone. */
            if (s_now.veil && !s_hole.on && (!deep || s_lightable) && (s_now.colours.cgadsub & 0x10) && s_sprites.dot[Dot(sx, sy)] >= 192) colour = Veiled(sx, sy, colour);
            if (screen) {
                const float x = (float)(sx + s_now.scroll_x), row = (float)(sy + s_now.scroll_y), up = (float)screen->v - row / 2;
                float x0, y0, x1, y1, d;
                /* A bolt and its sparks shine. The rest is the picture itself, as light as what is painted round it: also an orange letter's foot, which is no flame. */
                M3dProject(camera, x, up, row + up, &x0, &y0, &d);
                M3dProject(camera, x + 1, up - 0.5f, row + up + 0.5f, &x1, &y1, &d);      /* as near as the dot above it: they join */
                s_middle = x;
                FillBehind(camera, Round(x0), Round(y0), Round(x1), Round(y1), colour, d, 0, s_sprites.priority[Dot(sx, sy)] == 3, shown, s_sprites.shines[Dot(sx, sy)] && s_now.cgram[s_sprites.dot[Dot(sx, sy)]] >> 10 >= 16 ? kM3dGlowing : kM3dRoom, 0, w, h);
                continue;
            }
            if (owner < 0) {
                Fill((sx + extra) * n, sy * n, (sx + extra + 1) * n, (sy + 1) * n, colour, 1, kM3dUnlit, w, h);
                continue;
            }
            /* Above the feet the dot stands upright there; below them (a shadow) it lies on the ground. */
            const int apart = s_sprites.loose[Dot(sx, sy)] - 1, below = over ? 0 : s_floats[owner] > 0 ? (int)s_floats[owner] : apart > 0 ? apart : 0;
            const float x = (float)(sx + s_now.scroll_x), row = (float)(sy + s_now.scroll_y), feet = (float)(s_now.owners.o[owner].y + below);
            const float wades = below || over ? 0 : s_wades[owner], level = LevelOf(&s_now.owners.o[owner]) - wades, hangs = s_hangs[owner], z0 = hangs > 0 ? hangs : fmaxf(row, feet) + level, z1 = hangs > 0 ? hangs : fmaxf(row + 1, feet) + level, sinks = s_sinks[owner];
            float x0, y0, x1, y1, unused, d;
            s_middle = s_now.owners.o[owner].x;
            if (wades > 0 && row >= feet) continue;             /* no shadow lies on the water where one breaks it */
            M3dProject(camera, x, z0 - row, z0 + sinks, &x0, &y0, &d);
            /* The right edge at the top edge's depth, so it is the next dot's left edge: else holes, a black grid. */
            M3dProject(camera, x + 1, z0 - row, z0 + sinks, &x1, &unused, &d);
            M3dProject(camera, x, z1 - row - 1, z1 + sinks, &unused, &y1, &d);
            if (M3dRingHides(&ring[owner], (x0 + x1) / 2, (y0 + y1) / 2)) continue;
            /* A number belongs to nobody, and the game draws it over its darkness: no torch is needed to read it. */
            const int over = s_hole.on && s_sprites.loose[Dot(sx, sy)] && s_sprites.dot[Dot(sx, sy)] < 192;
            const int id = s_sprites.shines[Dot(sx, sy)] || (owner < 2 && s_glows[s_sprites.dot[Dot(sx, sy)]]) ? kM3dGlowing : over ? kM3dUnlit : owner + 1;
            if (wades > 0 && row >= feet - wades) {             /* under water: what is left of it, and less further down */
                const int cx = Round((x0 + x1) / 2), cy = Round((y0 + y1) / 2);
                if (cx < 0 || cy < 0 || cx >= w || cy >= h) continue;
                const uint32_t water = s_window[(size_t)cy * (size_t)w + (size_t)cx];
                const float left = 0.42f * (1 - (row - feet + wades) / (wades + 1));
                uint32_t mixed = 0xFF000000u;
                for (int k = 0; k < 24; k += 8) mixed |= (uint32_t)((float)(water >> k & 255) * (1 - left) + (float)(colour >> k & 255) * left) << k;
                colour = mixed;
            }
            if (deep) InRow(camera, owner, x, row), FillBehind(camera, Round(x0), Round(y0), Round(x1), Round(y1), colour, d, RiseAt(&s_now.owners.o[owner], (int)x, level + wades), s_sprites.priority[Dot(sx, sy)] == 3, shown, id, owner < 2 ? owner + 1 : 0, w, h);
            else Fill(Round(x0), Round(y0), Round(x1), Round(y1), colour, d, id, w, h);
        }
    }
    if (deep && !screen) DrawCovered(camera, ring, overs, w, h);
    s_row.owner = 0;
}

/* A floor that mirrors: the room and the people on it once more, upside down under it (soe_maps3d_mirror.c). A dot of somebody has the colour the picture gave it, light and all. */
static void SpritesUnder(const M3dUnder *u, const M3dCamera *camera, int w, int h)
{
    for (int sy = -kAbove; sy < kLines + kBelow; sy++) for (int sx = s_sprites.row[sy + kAbove].from; sx < s_sprites.row[sy + kAbove].to; sx++) {
        const int owner = s_sprites.owner[Dot(sx, sy)] - 1, dot = s_sprites.dot[Dot(sx, sy)];
        if (owner < 0 || !dot || !(s_whole[owner] || SpriteColour(sx, sy))) continue;
        const float x = (float)(sx + s_now.scroll_x), row = (float)(sy + s_now.scroll_y), feet = s_now.owners.o[owner].y;
        if (row >= feet || s_wades[owner] > 0) continue;        /* his shadow is none of him */
        const float z = s_hangs[owner] > 0 ? s_hangs[owner] : feet + LevelOf(&s_now.owners.o[owner]);
        float x0, y0, x1, y1, d, unused;
        M3dProject(camera, x + 0.5f, z - row - 0.5f, z, &x0, &y0, &d);
        const int ix = (int)floorf(x0), iy = (int)floorf(y0);
        const size_t at = ix < 0 || iy < 0 || ix >= w || iy >= h ? 0 : (size_t)iy * (size_t)w + (size_t)ix;
        uint32_t colour = Colour(s_now.cgram[dot]);
        if (s_sprites.grey[owner + 1]) colour = Greyed(colour);
        if (at && s_id[at] && s_depth[at] < d + 1) colour = s_window[at];
        colour = (colour & 0xFFFFFF) | (uint32_t)kM3dMirrorsSomebody << 24;
        M3dProject(&u->camera, x, z - row, z, &x0, &y1, &d);
        M3dProject(&u->camera, x + 1, z - row, z, &x1, &unused, &d);
        M3dProject(&u->camera, x, z - row - 1, z, &unused, &y0, &d);
        for (int y = Round(y0) > u->from ? Round(y0) : u->from; y < Round(y1) && y < u->to; y++) for (int i = Round(x0) > 0 ? Round(x0) : 0; i < Round(x1) && i < w; i++) {
            const size_t o = (size_t)y * (size_t)w + (size_t)i;
            if (d < u->depth[o]) u->px[o] = colour, u->depth[o] = d;
        }
    }
}

static void DrawUnder(const M3dCamera *camera, int lit, int w, int h)
{
    M3dUnder *u = M3dMirrorLook(&s_world, s_shown, camera, w, h);
    if (!u) return;
    M3dWorldPaint(&s_world, &s_world_model, s_now.vram, s_now.tiles1, s_now.tiles2, &s_now.colours);
    M3dDrawRows(lit, 0, u->px, u->depth, u->from, u->to);
    SpritesUnder(u, camera, w, h);
    M3dMirrorLay(&s_world, camera, s_window, s_depth, s_id, w, h, s_drawn_scale);
}

/* How much of the Boy one sees, in dots of the game: what the game shows of him, what is left of him here, and how high he and the ground under
 * him lie. tools/renderer/survey.mts reads it. */
static void LogSeen(unsigned number, int w, int h)
{
    if (!Log() || number % 10 || !s_now.owners.count || s_shown != &s_world_model) return;
    if (atoi(getenv("SOE_MAPS3D_LOG")) > 1) for (int i = 2; i < s_now.owners.count; i++) {
        const Owner *p = &s_now.owners.o[i];
        fprintf(stderr, "[maps3d] %u owner %d at %d,%d height %d plane %d on %.0f, box %d,%d-%d,%d\n", number, i + 1, p->x, p->y, p->z, p->plane, LevelOf(p),
                s_sprites.box[i + 1].x0 + s_now.scroll_x, s_sprites.box[i + 1].y0 + s_now.scroll_y, s_sprites.box[i + 1].x1 + s_now.scroll_x, s_sprites.box[i + 1].y1 + s_now.scroll_y);
    }
    const Owner *o = &s_now.owners.o[0];
    int game = 0, here = 0;
    for (int sy = 0; sy < kLines; sy++) for (int sx = 0; sx < 256; sx++)
        game += s_sprites.owner[Dot(sx, sy)] == 1 && s_sprites.dot[Dot(sx, sy)] && !s_glows[s_sprites.dot[Dot(sx, sy)]] && SpriteColour(sx, sy);
    for (size_t k = 0; k < (size_t)w * (size_t)h; k++) here += s_id[k] == 1;
    const int gx = o->x / kM3dNode, gy = o->y / kM3dNode, in = gx >= 0 && gy >= 0 && gx < s_world.nodes_w && gy < s_world.nodes_h, i = in ? gy * s_world.nodes_w + gx : 0;
    const float level = LevelOf(o) - s_wades[0], ground = s_world.cover[i] && fabsf(s_world.high[i] - level) < fabsf(s_world.low[i] - level) ? s_world.high[i] : s_world.low[i];      /* a bridge, or what goes on below it */
    fprintf(stderr, "[maps3d] %u room $%02X boy at %d,%d on %.0f, ground %.0f: %d dots in the game, %d here\n", number, s_now.room, o->x, o->y, level,
            ground, game, here / (s_drawn_scale * s_drawn_scale));
}

/* BG3's dots, which lie over everything: the finished picture has them already, with whatever the PPU did to them. */
static void KeepWindows(const uint32_t *field, int hud_line, int w, int h)
{
    const int n = s_drawn_scale, extra = (s_drawn_w - 256) / 2;
    if (!(s_now.main & 4)) return;
    for (int sy = 0; sy < kLines && sy < hud_line; sy++) {
        const int y = sy + s_now.bg3_v + 1;
        for (int sx = 0; sx < 256; sx++) {
            const int x = sx + s_now.bg3_h;
            const uint16_t word = s_now.vram[(s_now.bg3_map + (y >> 3 & 31) * 32 + (x >> 3 & 31)) & 0x7FFF];
            if (!(word & 0x2000)) continue;
            const int ty = word & 0x8000 ? 7 - (y & 7) : y & 7, bit = word & 0x4000 ? x & 7 : 7 - (x & 7);
            const uint16_t v = s_now.vram[(s_now.bg3_tiles + (word & 0x3FF) * 8 + ty) & 0x7FFF];
            if (!((v >> bit | v >> (bit + 8)) & 1)) continue;
            Fill((sx + extra) * n, sy * n, (sx + extra + 1) * n, (sy + 1) * n, field[(size_t)sy * (size_t)s_drawn_w + (size_t)(sx + extra)], 1, kM3dUnlit, w, h);
        }
    }
}

/* ---- the picture ------------------------------------------------------------------------------ */

static void Shot(const char *name, const uint32_t *px, int w, int h, unsigned number)
{
    const char *dir = getenv("SOE_MAPS3D_SHOT"), *frames = getenv("SOE_MAPS3D_SHOT_FRAMES"), *kinds = getenv("SOE_MAPS3D_SHOT_KINDS");
    if (kinds && *kinds && !strstr(kinds, name)) return;
    for (const char *p = frames; dir && p && *p; p++) {
        if ((p != frames && p[-1] != ',') || strtoul(p, NULL, 10) != number) continue;
        char path[512];
        snprintf(path, sizeof path, "%s/%u-%s-%d.bgrx", dir, number, name, w);
        FILE *f = fopen(path, "wb");
        if (f) { fwrite(px, 4, (size_t)w * (size_t)h, f); fclose(f); }
        if (!strcmp(name, "window") && s_lightable) {
            snprintf(path, sizeof path, "%s/%u-heights.bin", dir, number);
            M3dWorldDump(&s_world, path);
        }
        return;
    }
}

/* SOE_MAPS3D_LOG: what a drawn frame costs, every 100 of them. */
enum { kTimeModel, kTimeDraw, kTimeSprites, kTimeLight, kTimeRest, kTimes };
static uint64_t s_time[kTimes], s_since;
static void Took(int what) { const uint64_t now = SDL_GetPerformanceCounter(); s_time[what] += now - s_since; s_since = now; }

static void LogTime(uint64_t ticks)
{
    static uint64_t sum, worst;
    static int n;
    if (!Log()) return;
    sum += ticks;
    if (ticks > worst) worst = ticks;
    if (++n < 100) return;
    const double ms = 1000.0 / (double)SDL_GetPerformanceFrequency();
    fprintf(stderr, "[maps3d] %.1f ms a frame, worst %.1f, at %d dots per pixel\n", (double)sum * ms / n, (double)worst * ms, s_drawn_scale);
    fprintf(stderr, "[maps3d]   model %.1f, draw %.1f, sprites %.1f, light %.1f, rest %.1f\n", (double)s_time[0] * ms / n, (double)s_time[1] * ms / n,
            (double)s_time[2] * ms / n, (double)s_time[3] * ms / n, (double)s_time[4] * ms / n);
    memset(s_time, 0, sizeof s_time);
    sum = worst = 0;
    n = 0;
}

/* The window's picture at the game's resolution: each dot the mean of its block. */
static uint32_t *s_field;
static void Shrink(int band, int bands, void *unused)
{
    const int n = s_drawn_scale, w = s_drawn_w * n;
    const unsigned part = (65536u + (unsigned)(n * n) - 1) / (unsigned)(n * n);      /* times this and by 65536 is divided by the dots of a block */
    (void)unused;
    for (int y = kLines * band / bands; y < kLines * (band + 1) / bands; y++)
        for (int x = 0; x < s_drawn_w; x++) {
            uint32_t rb = 0, g = 0;
            for (int j = 0; j < n; j++) {
                const uint32_t *c = s_window + (size_t)(y * n + j) * (size_t)w + (size_t)(x * n);
                for (int i = 0; i < n; i++) rb += c[i] & 0xFF00FF, g += c[i] >> 8 & 0xFF;
            }
            s_field[(size_t)y * (size_t)s_drawn_w + (size_t)x] = 0xFF000000u | ((rb >> 16) * part >> 16) << 16 | (g * part >> 16) << 8 | (rb & 0xFFFF) * part >> 16;
        }
}

/* From here on it is a picture: the dots no longer say what they are (M3dAs). The light still has to know. */
static void Opaque(int band, int bands, void *data)
{
    const size_t n = *(const size_t *)data;
    for (size_t i = n * (size_t)band / (size_t)bands; i < n * (size_t)(band + 1) / (size_t)bands; i++) s_window[i] |= 0xFF000000u;
}


static uint32_t s_followed;      /* the one the game's camera follows: the Boy, if nobody else */
/* Where the game's camera is going ($90:9E93): to the place a script names, or just so far that the one it follows is inside its dead zone, within the room's box. */
static void WhereTo(M3dFilm *f)
{
    const int at[2] = { (int16_t)W(kCameraX) + s_now.loop_x, (int16_t)W(kCameraY) }, him[2] = { (int)f->x, (int)f->y }, size[2] = { 256, kLines }, aside[2] = { s_now.loop_x, 0 };
    int to[2] = { f->to_x, f->to_y };
    /* Another camera is at work, or the picture moves at another speed than the camera (the arena from above). A pan makes eight pixels a frame at most. */
    if (abs(f->scroll_x - at[0]) > 8 + abs((int16_t)W(kQuake)) || abs(f->scroll_y - at[1]) > 8 + abs((int16_t)W(kQuake + 2))) return;
    f->shake_x = f->scroll_x - at[0], f->shake_y = f->scroll_y - at[1], f->scroll_x = at[0], f->scroll_y = at[1];      /* what is left is a quake */
    if (f->to_x < 0) for (uint32_t k = 0; k < 2; k++) {
        const int before = (int16_t)W(kDeadZone + 4 * k), behind = (int16_t)W(kDeadZone + 4 * k + 2), low = (int16_t)W(kCameraBox + 2 * k) + aside[k], high = (int16_t)W(kCameraBox + 4 + 2 * k) + aside[k] - size[k];
        to[k] = at[k];
        if (f->boy) { if (him[k] - before < to[k]) to[k] = him[k] - before; else if (him[k] + behind - size[k] > to[k]) to[k] = him[k] + behind - size[k]; }
        to[k] = to[k] < low ? low : to[k] > high ? high : to[k];
    }
    for (uint32_t k = 0; k < 2; k++) { const int last = (int16_t)W(kLastScroll + 2 * k) + aside[k]; to[k] = to[k] > last ? last : to[k] < aside[k] ? aside[k] : to[k]; }
    f->way_x = to[0] - at[0], f->way_y = to[1] - at[1];
    /* Who stands in the middle there: the scene is about them. The one it chose at the start of the way stays; somebody in the picture whom the game does not show is not meant. */
    static uint32_t chosen;
    const Owners *o = &s_now.owners;
    float best = 1;
    int who = -1;
    for (int k = 0; k < o->count; k++) {
        const Owner *p = &o->o[k];
        const int sx = p->x - f->scroll_x, sy = p->y - p->z - f->scroll_y, followed = f->to_x < 0 && p->id == s_followed;
        const float off = fmaxf(fabsf((float)(p->x - to[0] - 128)) / 72, fabsf((float)(p->y - to[1] - kLines / 2)) / 80) * (p->id == s_followed ? 0.6f : 1);
        if (p->shot || off >= 1) continue;
        if (chosen == p->id && (f->way_x || f->way_y)) { who = k; break; }
        if (!followed && sx > 0 && sx < 256 && sy > 0 && sy < kLines && !GameShows(k + 1, 32)) continue;
        if (off < best) best = off, who = k;
    }
    chosen = who < 0 ? 0 : o->o[who].id;
    if (who >= 0) f->who = chosen, f->him = chosen == s_followed, f->who_floor = CarriedOn(&o->o[who]);
}

/* What the camera has to know of this frame (soe_maps3d_camera.c). */
static M3dFilm Film(float distance)
{
    const Owners *o = &s_now.owners;
    M3dFilm f = { .room = s_now.room, .scroll_x = s_now.scroll_x, .scroll_y = s_now.scroll_y, .wide = s_drawn_w, .scale = s_drawn_scale, .frames = Every(), .distance = distance,
                  .world = s_shown == &s_world_model ? &s_world : NULL, .boy = o->count > 0 && !s_now.panorama, .bright = (float)s_now.brightness[31] / 255, .to_x = (int16_t)W(kScriptedCamera) < 0 ? (int16_t)W(kScriptedCamera) : (int16_t)W(kScriptedCamera) + s_now.loop_x, .to_y = (int16_t)W(kScriptedCamera + 2) };
    int k = o->count - 1;
    while (k > 0 && (o->o[k].shot || o->o[k].id != W(kFollowed))) k--;
    s_followed = f.boy ? o->o[k].id : 0;
    if (f.boy) f.x = o->o[k].x, f.y = o->o[k].y, f.floor = CarriedOn(&o->o[k]), f.seen = GameShows(k + 1, 64);
    WhereTo(&f);
    return f;
}

/* Everybody in the picture, for the track: where the game shows them and where we do. */
static void Track(unsigned number, const M3dFilm *film, const M3dCamera *camera, int w, int h)
{
    static int game[kMaxOwners + 1], here[256];
    M3dActor actor[kMaxOwners];
    int n = 0;
    if (!M3dTracking()) return;
    memset(game, 0, sizeof game), memset(here, 0, sizeof here);
    for (int sy = 0; sy < kLines; sy++) for (int sx = 0; sx < 256; sx++)
        if (s_sprites.owner[Dot(sx, sy)] && s_sprites.dot[Dot(sx, sy)] && SpriteColour(sx, sy)) game[s_sprites.owner[Dot(sx, sy)]]++;
    for (size_t k = 0; k < (size_t)w * (size_t)h; k++) here[s_id[k]]++;
    if (!w) for (int i = 0; i <= kMaxOwners; i++) here[i] = -s_drawn_scale * s_drawn_scale;      /* nothing was drawn: -1, nobody knows */
    for (int i = 0; i < s_now.owners.count; i++) {
        const Owner *o = &s_now.owners.o[i];
        const float level = LevelOf(o) - s_wades[i], up = (float)o->z + level, floor = FloorBelow(o) - s_wades[i];
        M3dActor *a = &actor[n++];
        float d;
        *a = (M3dActor){ .id = o->id, .x = o->x, .y = o->y, .z = o->z, .plane = o->plane, .floor = floor, .row = (float)(o->y - o->z - s_now.scroll_y), .game = game[i + 1], .here = here[i + 1] / (s_drawn_scale * s_drawn_scale) };
        M3dProject(camera, o->x, up, (float)o->y + level, &a->sx, &a->sy, &d);
        a->sx = (a->sx - camera->half_w) / camera->scale + 128, a->sy /= camera->scale, a->size = camera->distance > 0 ? camera->distance / d : 1;
    }
    M3dTrackFrame(number, film, camera, w ? s_depth : NULL, w, h, (float)s_now.brightness[31] / 255 * (1 - s_burnt), actor, n);      /* a white sheet shows as little as a black one */
}

/* While measuring: the holes of a picture, those that lie in the room, and where most of them are. */
static void LogHoles(const M3dCamera *camera, int w, int h, int all)
{
    enum { kRim = 8, kPart = 32, kParts = 16 };
    static int part[kParts * kParts];
    const int dot = kPart * s_drawn_scale;
    int inside = 0, best = 0;
    memset(part, 0, sizeof part);
    for (int y = 0; all && y < h; y++)
        for (int x = 0; x < w; x++) {
            if (s_depth[(size_t)y * (size_t)w + (size_t)x] < 1e8f) continue;
            const float rx = ((float)x - camera->half_w) / camera->scale + camera->x, row = ((float)y - camera->half_h) / camera->scale + camera->z;
            if (rx < kRim || row < kRim || rx >= (float)(s_world.w - kRim) || row >= (float)(s_world.h - kRim)) continue;
            const int i = (y / dot < kParts ? y / dot : kParts - 1) * kParts + (x / dot < kParts ? x / dot : kParts - 1);
            inside++;
            if (++part[i] > part[best]) best = i;
        }
    fprintf(stderr, "[maps3d] holes: %d dots inside, %d in all, most near %.0f,%.0f\n", inside / (s_drawn_scale * s_drawn_scale), all,
            (double)((float)(best % kParts * kPart + kPart / 2) - camera->half_w / camera->scale + camera->x), (double)((float)(best / kParts * kPart + kPart / 2) - camera->half_h / camera->scale + camera->z));
}

/* A number that changes with the shape that is shown. */
static uint64_t Stamp(void)
{
    uint64_t stamp = s_shown == &s_model ? s_built.hash : s_world.built;
    const int part[] = { s_now.room, s_shown == &s_model, s_world.built_x, s_world.built_y, s_world.built_flat, s_world.built_nodes };
    for (size_t i = 0; i < sizeof part / sizeof *part; i++) stamp = (stamp ^ (uint64_t)(uint32_t)part[i]) * 0x100000001B3u;
    return stamp;
}

/* Which triangles are a room's own, which adorn it and which stand in it: what is hidden, what is marked. */
static void Parts(int told)
{
    M3dModel *m = s_shown == &s_model ? &s_model : &s_world_model;
    const M3dShow show = { Adorns(), Widgets(), Canopy() };
    const int bones = View() == kM3dBones;
    m->tone = NULL;
    if (!Debugging() && !told && !bones && !show.adorns && !show.widgets && !show.roofs) { m->hidden = m->glass = 0; return; }
    const M3dWorld *w = m == &s_world_model ? &s_world : NULL;
    M3dPartsFind(w, m, show);
    M3dPartsTone(w, m, bones, show, Stamp());
}

/* The lines of the model, over its surfaces and under the characters. */
static void DrawBones(const M3dCamera *camera, int w, int h)
{
    const int known = s_world.room == s_now.room && s_world.measured;
    const uint64_t stamp = Stamp() * 3 + s_shown->hidden + ((uint64_t)s_shown->glass << 32);
    static uint64_t told;
    const uint64_t start = SDL_GetPerformanceCounter();
    const int lines = M3dBonesFind(s_shown, known ? &s_world : NULL, s_shown == &s_model, stamp);
    if (Log() && told != stamp)
        fprintf(stderr, "[maps3d] room $%02X: %d triangles, %d lines of its skeleton in %.1f ms\n", s_now.room, s_shown->vertices / 3, lines,
                1000.0 * (double)(SDL_GetPerformanceCounter() - start) / (double)SDL_GetPerformanceFrequency());
    M3dBonesDraw(s_window, s_depth, w, h, s_drawn_scale, camera, (float)s_now.brightness[31] / 255);
    const M3dFaults *f = M3dBonesFaults();
    if (Log() && told != stamp) {
        const M3dWalls *l = M3dBonesWalls();
        const float climbs = l->area[kM3dUpright] + l->area[kM3dLeans] + l->area[kM3dSlope], all = climbs > 0 ? climbs / 100 : 1;
        fprintf(stderr, "[maps3d] room $%02X faults: %d dots see through, %d tears (first at %d,%d), %d jumps (worst %.0f px at %d,%d), %d edges grown together (first at %d,%d)\n", s_now.room, f->dots,
                f->tears, f->tear_x, f->tear_row, f->jumps, (double)f->worst, f->x, f->row, f->grown, f->grown_x, f->grown_row);
        fprintf(stderr, "[maps3d] room $%02X walls: %.0f square pixels, %.0f %% upright, %.0f %% lean, %.0f %% slope; high", s_now.room, (double)climbs, (double)(l->area[kM3dUpright] / all), (double)(l->area[kM3dLeans] / all),
                (double)(l->area[kM3dSlope] / all));
        for (int i = 0; i < l->heights; i++) fprintf(stderr, " %d:%.0f%%", l->height[i], (double)(l->share[i] * 100));
        fputc('\n', stderr);
    }
    if (Every() > 1 && told != stamp) M3dBonesTell(stderr);
    told = stamp;
    if (Every() > 1) LogHoles(camera, w, h, f->dots);
}

static void EndFlight(uint32_t *px, unsigned number)
{
    M3dFlightView *v = &s_flight.view;
    s_drawn_w = s_frame_w, s_drawn_scale = s_scale;
    const int w = s_drawn_w * s_scale, h = kLines * s_scale;
    const uint64_t start = s_since = SDL_GetPerformanceCounter();
    Shot("game", px, s_drawn_w, kLines, number);
    v->number = number, v->wish = v->depth && Light() != kLightOff ? Wish() : NULL;
    if (v->split) ReadMatrix();
    if (Left(number) || !Buffers(w, h) || !M3dFlightDraw(v, s_window, s_drawn_w, s_scale)) return;
    Took(kTimeDraw);
    s_field = px;
    M3dParallel(Shrink, NULL);
    memcpy(s_after, px, (size_t)s_drawn_w * kLines * 4);
    Took(kTimeRest);
    s_drawn = 1, s_drawn_number = number;
    const uint64_t ticks = SDL_GetPerformanceCounter() - start;
    v->took += ((float)((double)ticks * 1000 / (double)SDL_GetPerformanceFrequency()) - v->took) * 0.05f;
    LogTime(ticks);
    Shot("field", px, s_drawn_w, kLines, number);
    Shot("window", s_window, w, h, number);
}

int SoeMaps3dDrewFrame(void) { return s_drawn; }

void SoeMaps3dEndFrame(uint8_t *field, unsigned number)
{
    s_drawn = 0;
    DebugKeys(number);
    if (field && s_flight.ready && Enabled()) { s_flight.ready = 0; EndFlight((uint32_t *)(void *)field, number); return; }
    if (field && !s_now.ready && Enabled()) M3dTrackFlat(number, W(kRoomId), "mode");
    if (!field || !s_now.ready || number % (unsigned)Every()) return;
    uint32_t *px = (uint32_t *)(void *)field;
    s_drawn_w = s_frame_w;
    s_drawn_scale = s_scale;
    const int w = s_drawn_w * s_scale, h = kLines * s_scale;
    Shot("game", px, s_drawn_w, kLines, number);
    if (s_no_more) { const M3dFilm film = Film(0); M3dTrackLeft(number, &film); return; }
    const uint64_t start = s_since = SDL_GetPerformanceCounter();
    const int hud_line = SoeHudCapturedFrom();
    FindRides();
    ReadSprites(hud_line);
    Wade();
    const char *tells = Tells(number);
    if (tells) s_world.built--;         /* built again, all of it is painted */
    if (!UpdateModel() || !Buffers(w, h)) { M3dTrackFlat(number, s_now.room, "room"); return; }
    Parts(tells != NULL);
    if (tells && s_shown == &s_world_model) {
        char world[512];
        snprintf(world, sizeof world, "%s.world", tells);
        const int32_t him[2] = { s_now.owners.count ? s_now.owners.o[0].x : -1, s_now.owners.count ? s_now.owners.o[0].y : -1 };
        M3dModelTell(&s_world_model, &s_world, s_now.vram, s_now.tiles1, s_now.tiles2, him, tells), M3dWorldDump(&s_world, world);
    }
    NameRides();
    Stand(number);
    NameRoom();                  /* before anyone asks for a sprite's colour: a new room has new arrays, and the old ones are gone */
    ReadBeyond();
    if (Water()) FindFigures();
    Took(kTimeModel);

    const float distance = Distance();
    const M3dFilm film = Film(distance);
    M3dCamera camera = M3dCameraOf(&film);
    s_level = camera.level;
    if (Left(number)) { M3dTrackLeft(number, &film); return; }
    if (s_shown == &s_world_model) M3dGuttersAim(&s_world_model, &camera);
    if (!M3dLookAt(s_shown, &camera, w, h)) return;
    if (Bare() > 1 && number % Bare()) { Track(number, &film, &camera, 0, 0); return; }
    if (s_shown == &s_world_model) {
        M3dWorldPaint(&s_world, &s_world_model, s_now.vram, s_now.tiles1, s_now.tiles2, &s_now.colours);
        Took(kTimeModel);
    }
    M3dDraw(distance > 0 && (s_shown == &s_model || s_world.terraces), s_back, s_window, s_depth);
    if (distance > 0 && s_shown == &s_world_model && !s_world.flat && !M3dEndlessOf(s_world.room)) M3dBars(&camera, (float)s_world.w, s_window, w, h);
    memset(s_id, kM3dRoom, (size_t)w * (size_t)h);
    const int bones = View() == kM3dBones, painted = !bones && s_world.view != kM3dShape;
    if (bones) DrawBones(&camera, w, h);
    DrawRides(&camera, w, h);
    Took(kTimeDraw);
    FindHole();
    if (s_lightable) FindLights(&camera, hud_line);
    DrawSprites(&camera, w, h);
    LogSeen(number, w, h);
    Track(number, &film, &camera, w, h);
    if (Bare()) { if (painted) BurnOut(w, h); return; }
    Took(kTimeSprites);
    if (s_lightable && painted) LightUp(&camera, w, h);
    const int deep = distance > 0 && (s_shown == &s_model || s_world.terraces);
    if (s_shown == &s_world_model && !s_world.flat && painted) DrawUnder(&camera, deep, w, h);
    size_t dots = (size_t)w * (size_t)h;
    M3dParallel(Opaque, &dots);
    if (s_world.smoke && painted && s_world.room == s_now.room) DrawSmoke(&camera, w, h);
    if (s_lightable && !s_world.flat && painted && s_world.room == s_now.room) M3dBeamsDraw(s_window, s_depth, w, h, s_drawn_scale, &camera, (float)s_now.brightness[31] / 255);
    if (Airy()) DrawAir(&camera, w, h);
    if (s_now.veil && !s_hole.on && !bones && (Distance() <= 0 || s_lightable)) DrawVeil(w);
    if (painted) BurnOut(w, h);
    Took(kTimeLight);
    if (Collision() && s_world.room == s_now.room && s_world.measured)
        M3dCollisionDraw(&s_world, &(M3dSlate){ s_window, s_depth, s_id, w, h, s_drawn_scale, &camera }, (float)s_now.brightness[31] / 255);
    if (bones) M3dBonesWords(s_window, s_depth, w, h, s_drawn_scale, &camera, (float)s_now.brightness[31] / 255);
    if (s_lightable && (View() == kM3dGrid || View() == kM3dShape)) MarkLights(&camera, w, h);
    if (s_lightable) LogLights(number);
    KeepWindows(px, hud_line, w, h);
    s_field = px;
    M3dParallel(Shrink, NULL);
    memcpy(s_after, px, (size_t)s_drawn_w * kLines * 4);
    Took(kTimeRest);
    s_drawn = 1;
    s_drawn_number = number;
    LogTime(SDL_GetPerformanceCounter() - start);
    Shot("field", px, s_drawn_w, kLines, number);
    Shot("window", s_window, w, h, number);
}

int SoeMaps3dPresent(const uint8_t *field, int field_width, int field_height, int drawable_width, int drawable_height,
                     SnesDesktopPresentSurface *out)
{
    (void)drawable_width;
    (void)drawable_height;
    if (!s_drawn || s_drawn_scale < 2 || field_width != s_drawn_w || field_height != kLines) return 0;
    const uint32_t *px = (const uint32_t *)(const void *)field;
    const int n = s_drawn_scale, w = s_drawn_w * n;
    memcpy(s_present, s_window, (size_t)w * (size_t)(kLines * n) * 4);
    /* What the overlay, the labels and the HUD mod drew into the field since lies on top. */
    for (int y = 0; y < kLines; y++)
        for (int x = 0; x < s_drawn_w; x++) {
            const uint32_t c = px[(size_t)y * (size_t)s_drawn_w + (size_t)x];
            if (c == s_after[(size_t)y * (size_t)s_drawn_w + (size_t)x]) continue;
            for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) s_present[(size_t)(y * n + j) * (size_t)w + (size_t)(x * n + i)] = c;
        }
    Shot("present", s_present, w, kLines * n, s_drawn_number);
    *out = (SnesDesktopPresentSurface){ s_present, (size_t)w * 4, w, kLines * n };
    return 1;
}
