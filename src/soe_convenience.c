/*
 * Convenience (docs/mods/convenience.md), three features of soe.enhancement.convenience, each off by default:
 *
 *  - Instant loads (presentation only): while the picture is black (forced blank or brightness 0) or the sound driver
 *    receives a soundbank ($0E4C, the high byte of RESIDENT_SOUNDBANK_ID, holds the package id from $8C:8266 to
 *    $8C:828B in load_song_soundbank) the fields run on within one host frame until the picture shows again; fades
 *    around it run 4 fields per shown frame (option "fades": normal, fast, skip). Every field is the one the game would
 *    run anyway: the guest cannot tell, only fewer of its fields are shown. Audio queued meanwhile is dropped at the
 *    end (RtlAudioSetFastForward), so music playing through a load jumps ahead by the load's length.
 *  - Run without mashing (changes the game): with the Jaguar Ring ($2262 bit 1, the run step's own gate at
 *    $90:82AB) the run button ($0B23, from the control setup) reads held in $0104 every field-loop tick unless the
 *    player holds it or charges an attack (the actor's +$12 bit $0800 with the attack button $0B25 held), and the run
 *    step $90:82A8 skips its stamina part: the ROM halves the gauge on the first frame (LSR, DEC) and takes 4 a frame
 *    after, then at below 0 releases the run button (TRB $0104), which is why vanilla running needs mashing. The gauge
 *    recharges while running as while walking (SoeRunRecharge).
 *  - Hold to talk (changes the game): the dialogue's four button waits ($8C:A22C timed, $8C:A25D and $8C:A2C2 the
 *    arrow, $8C:A38B the full box) wait for a new press in $0104 (buttons $D0C0); a button held through a wait stays
 *    cleared there (NMI at $80:847A: $0104 = held & ~(old held ^ $0104)). Here a held talk button ($0B25) counts as a
 *    press in each wait after "hold_frames" ticks, so holding it reads on through the text.
 *
 * Settings: the features "loads", "run", "text". SOE_CONVENIENCE=0 switches all three off (the replay tests, which
 * read the launcher's shared selection); SOE_CONVENIENCE=1 switches all on with the options' defaults.
 */
#include "soe_convenience.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "common_rtl.h"
#include "mod_runtime.h"
#include "snes/snes.h"
#include "snes/ppu.h"

extern Snes *g_snes;

enum {
    kBoy = 0x4E89, kDog = 0x4F37,         /* entity records */
    kFlags1 = 0x10, kFlags2 = 0x12,
    kHalted = 0x21,                       /* +$10: $01 down, $20 disabled (cutscene, text box) */
    kCharging = 0x0800,                   /* +$12: attack started; held at 100 % it charges ($8F:CD91) */
    kJoypad = 0x0104,                     /* JOYPAD1_HELD: held, a button acknowledged stays clear until released */
    kHeld = 0x0EC6,                       /* INPUT_P1_HELD_BUTTONS, $4218 */
    kRunButton = 0x0B23, kTalkButton = 0x0B25,   /* the control setup's run and attack/talk buttons */
    kActor = 0x0F42,                      /* CAMERA_TARGET_ACTOR_PTR: the character the player moves */
    kCharms = 0x2262, kJaguarRing = 0x02,
    kFullStamina = 0x0400, kChargeFlash = 0x0B47,   /* 100 %; WEAPON_CHARGE_PERCENTAGE, $0F when it gets full */
    kSoundbankStreaming = 0x0E4C,         /* RESIDENT_SOUNDBANK_ID + 1 */
    kLoadCapMs = 250,                     /* one host frame at most: a long black screen still answers 4 times a second */
    kLoadMaxFields = 3000,
    kFadeFields = 4, kFadeHold = 16,      /* a fast fade shows every 4th field */
};

enum { kFadesNormal, kFadesFast, kFadesSkip };

/* The JSL's last byte, as per_frame_field_tick finds it on the stack. */
static const uint32_t kFieldLoop = 0x8EE546;                                    /* enter_room's loop, $8E:E543 */
static const uint32_t kDialogueWaits[] = { 0x8CA233, 0x8CA27D, 0x8CA2E2, 0x8CA392 };

#define kModPackage "soe.enhancement.convenience"

static struct {
    int loads, fades;
    int run;
    int text, hold_frames;
} s_mod;
static struct { uint32_t caller; int held_ticks; } s_tick;

static uint16_t W(uint32_t a) { return (uint16_t)(g_ram[a] | g_ram[a + 1] << 8); }
static void SetW(uint32_t a, uint16_t v) { g_ram[a] = (uint8_t)v; g_ram[a + 1] = (uint8_t)(v >> 8); }

static void ModActivateAll(void);
static int Forced(void)
{
    static int forced = -1;   /* SOE_CONVENIENCE=1: on with the options' defaults, without the launcher */
    if (forced < 0) {
        const char *e = getenv("SOE_CONVENIENCE");
        forced = e && !strcmp(e, "1");
        if (forced) ModActivateAll();
    }
    return forced;
}

/* ---- Instant loads ---------------------------------------------------------------------------------------- */

enum Picture { kShown, kFading, kBlack };

/* Fields since the brightness last changed, and its value then: a fade is a brightness below 15 that moved within
 * kFadeHold fields (SoE steps it once a field; a slow cutscene fade more rarely). A dim scene that stays dim is shown. */
static struct { int brightness, still; bool fast; } s_pic = { 15, 1000, false };

static enum Picture Picture(void)
{
    const Ppu *ppu = g_snes->ppu;
    const int b = PPU_forcedBlank(ppu) ? 0 : PPU_brightness(ppu);
    s_pic.still = b == s_pic.brightness ? s_pic.still + 1 : 0;
    s_pic.brightness = b;
    if (g_ram[kSoundbankStreaming] || b == 0) return kBlack;
    return b < 15 && s_pic.still < kFadeHold ? kFading : kShown;
}

static double NowMs(void)
{
    struct timespec t;
    timespec_get(&t, TIME_UTC);
    return (double)t.tv_sec * 1000.0 + (double)t.tv_nsec / 1e6;
}

/* After the host frame's field: a black picture or a music upload runs on in this host frame until something shows
 * (bounded by kLoadCapMs); a fade shows every kFadeFields-th field ("fades" = fast), runs through like the black
 * ("skip") or at the game's pace ("normal"). The fade's steps stay even, so it looks like a quick fade, not a jump. */
void SoeLoadsRunFrame(void (*run_field)(void))
{
    run_field();
    Forced();
    if (!s_mod.loads) return;
    const double start = NowMs();
    int fields = 0, fade_fields = 0;
    for (;;) {
        const enum Picture p = Picture();
        bool more = p == kBlack || (p == kFading && s_mod.fades == kFadesSkip);
        if (!more && p == kFading && s_mod.fades == kFadesFast) more = ++fade_fields < kFadeFields;
        if (!more || fields >= kLoadMaxFields || NowMs() - start >= kLoadCapMs) break;
        if (!s_pic.fast) { RtlAudioSetFastForward(true); s_pic.fast = true; }
        run_field();
        fields++;
    }
    if (s_pic.fast && !fields) { RtlAudioSetFastForward(false); s_pic.fast = false; }
}

/* ---- Hold to talk ----------------------------------------------------------------------------------------- */

static bool DialogueWait(uint32_t caller)
{
    for (size_t i = 0; i < sizeof kDialogueWaits / sizeof *kDialogueWaits; i++)
        if (caller == kDialogueWaits[i]) return true;
    return false;
}

void SoeTextFieldTick(uint32_t caller)
{
    s_tick.caller = caller;
    Forced();
    if (!s_mod.text || !DialogueWait(caller)) { s_tick.held_ticks = 0; return; }
    const uint16_t talk = W(kTalkButton);
    if (!(W(kHeld) & talk)) { s_tick.held_ticks = 0; return; }
    if (s_tick.held_ticks++ < s_mod.hold_frames) return;
    s_tick.held_ticks = 0;
    SetW(kJoypad, (uint16_t)(W(kJoypad) | talk));   /* the wait reads it after this tick, as a new press */
}

/* ---- Run without mashing ---------------------------------------------------------------------------------- */

static bool RunAllowed(void) { return s_mod.run && (g_ram[kCharms] & kJaguarRing); }

void SoeRunFieldFrame(void)
{
    Forced();
    if (!RunAllowed() || s_tick.caller != kFieldLoop) return;
    const uint16_t actor = W(kActor);
    if ((actor != kBoy && actor != kDog) || (g_ram[actor + kFlags1] & kHalted)) return;
    const uint16_t run = W(kRunButton), held = W(kHeld);
    const bool charging = (W(actor + kFlags2) & kCharging) && (held & W(kTalkButton));
    const bool walk = (held & run) || charging;
    SetW(kJoypad, walk ? (uint16_t)(W(kJoypad) & ~run) : (uint16_t)(W(kJoypad) | run));
}

bool SoeRunWithoutStamina(void) { Forced(); return RunAllowed(); }

/* The tick's recharge ($8F:CC50..$8F:CC74), which skips an entity whose mode +$16 has bit $08 (set by the run
 * animation) or $10: while the mod runs, the run step does it, so the gauge fills as it does while walking. Rate: the
 * character record's +$2E (Boy $0A54, Dog $0A9E); up to 100 %, and the full-gauge flash for the controlled one. */
void SoeRunRecharge(uint16_t entity)
{
    if (!W(entity + 0x2A) || (W(entity + 0x16) & 0x10)) return;   /* no HP; the other state the tick skips */
    const int16_t stamina = (int16_t)W(entity + 0x2E);
    const uint32_t rate = (uint32_t)W(entity + 0x60) + 0x2E;      /* $8E:xxxx below $2000 is WRAM */
    if (stamina >= kFullStamina || rate >= 0x2000) return;
    int sum = stamina + (int16_t)W(rate);
    if (sum >= kFullStamina) {
        if (entity == W(kActor)) g_ram[kChargeFlash] = 0x0F;
        sum = kFullStamina;
    }
    SetW(entity + 0x2E, (uint16_t)sum);
}

/* ---- Settings --------------------------------------------------------------------------------------------- */

static int Off(void) { const char *e = getenv("SOE_CONVENIENCE"); return e && !strcmp(e, "0"); }

static int OptionInt(const char *feature, const char *id, int dflt, int lo, int hi)
{
    char v[32];
    if (!snes_mod_runtime_feature_option_value_c(kModPackage, feature, id, v, sizeof v)) return dflt;
    const int n = atoi(v);
    return n < lo ? lo : n > hi ? hi : n;
}

static void ModReset(void) { memset(&s_mod, 0, sizeof s_mod); memset(&s_tick, 0, sizeof s_tick); }

static void ActivateLoads(void)
{
    if (Off()) return;
    char v[32];
    s_mod.loads = 1;
    s_mod.fades = kFadesFast;
    if (snes_mod_runtime_feature_option_value_c(kModPackage, "loads", "fades", v, sizeof v))
        s_mod.fades = !strcmp(v, "normal") ? kFadesNormal : !strcmp(v, "skip") ? kFadesSkip : kFadesFast;
}
static void ActivateRun(void) { if (Off()) return; s_mod.run = 1; }
static void ActivateText(void) { if (Off()) return; s_mod.text = 1; s_mod.hold_frames = OptionInt("text", "hold_frames", 0, 0, 60); }
static void ModActivateAll(void) { ActivateLoads(); ActivateRun(); ActivateText(); }

/* Instant loads leave guest memory alone: a presentation plugin. The other two change the game. */
SNES_MOD_CONSTRUCTOR(soe_register_convenience_plugins)
{
    (void)snes_mod_register_reset_callback(ModReset);
    (void)snes_mod_register_presentation_plugin("soe.convenience.loads", ActivateLoads);
    (void)snes_mod_register_activation_plugin("soe.convenience.run", ActivateRun);
    (void)snes_mod_register_activation_plugin("soe.convenience.text", ActivateText);
}
