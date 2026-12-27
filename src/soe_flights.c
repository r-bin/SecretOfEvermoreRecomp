/*
 * Flights (docs/mods/flights.md). This CHANGES the game: an ordinary plugin, active only while the launcher's "Flights"
 * feature is on, and the game is untouched until the first press.
 *
 * M starts the next of the game's eleven flights over the world map, Shift+M the one before; the launcher's checkboxes
 * say which. During a flight M ends it and goes straight on.
 *
 * A flight is one script instruction, 0x99, that runs the Mode 7 engine at $80:BC00 until it is over. The mod runs it
 * from a script of its own in a script slot: fade out, the machine, the instruction with the ROM's own operands. The
 * free flights then land as the game does it, at the fire pit below ($92:DB75); the others come back to the room and the
 * place they were started from.
 *
 * No field tick runs during a flight, so the keys are read once a host frame too. The way out of a running flight is
 * the engine's own: the end of a scripted flight's list in the view behind the wings, the end of a scripted fall in the
 * view from above. The script goes on where $82-$84 point, the interpreter's program counter, which lies still
 * meanwhile: pointed at the slot's start, behind the fade, it finds the next flight there.
 *
 * SOE_FLIGHTS=0 switches it off, =1 on without the launcher. SOE_FLIGHTS_KEYS=<first>-<last>:<n|p>,... holds a key in a
 * run without a keyboard: n next, p previous, in host frames since the start. SOE_FLIGHTS_FIRST=<n> begins with the n-th
 * of the ticked flights.
 */
#include "soe_flights.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common_rtl.h"
#include "desktop/sdl_compat.h"
#include "mod_runtime.h"
#include "snes/ppu.h"
#include "snes_osd.h"
#include "soe_start_script.h"

enum { kGlider, kShip };                                    /* $246B, the machine */
enum { kHere, kWhereItLands };                              /* where the party is afterwards */

typedef struct {
    const char *id, *name;                                  /* the manifest's option flight_<id> */
    uint8_t scene, machine, up, from, lands;                /* up: $22EF bit 0, on to Omnitopia. from: $237D, 0xFF as it is */
    uint8_t route[5];                                       /* departure x, y, arrival x, y, heading */
    uint32_t after;                                         /* the ROM's own script behind its instruction */
} Flight;

/* tests/flights.test.mts holds the manifest's checkboxes and this list together. */
static const Flight kFlights[] = {
    { "glider", "Glider, free flight", 1, kGlider, 0, 0xFF, kWhereItLands, { 0, 0, 0, 0, 0xC0 }, 0x92DC12 },
    { "ship", "Red ship, free flight", 1, kShip, 0, 0xFF, kWhereItLands, { 0, 0, 0, 0, 0xC0 }, 0x92DC2B },
    { "up", "Red ship up to Omnitopia", 1, kShip, 1, 4, kHere, { 0, 0, 0, 0, 0xC0 }, 0x92DC65 },
    { "down", "Red ship down from Omnitopia, then free flight", 5, kShip, 0, 4, kWhereItLands, { 0, 0, 0, 0, 0xC0 }, 0x92DC48 },
    { "opening", "Opening: the fall into Evermore", 4, kShip, 0, 0xFF, kHere, { 0, 0, 0x34, 0x1C, 0x40 }, 0x9BC750 },
    { "volcano", "Out of the volcano to Antiqua", 2, kGlider, 0, 0xFF, kHere, { 0x36, 0x0D, 0x43, 0x18, 0x80 }, 0x94B7BD },
    { "home_1", "Ending: to Prehistoria", 0x14, kShip, 0, 0xFF, kHere, { 0 }, 0x9BB70B },
    { "home_2", "Ending: to Nobilia", 0x15, kShip, 0, 0xFF, kHere, { 0 }, 0x97CD5B },
    { "home_3", "Ending: to Ebon Keep", 0x16, kShip, 0, 0xFF, kHere, { 0 }, 0x97C6EE },
    { "home_4", "Ending: back up to Omnitopia", 0x17, kShip, 0, 0xFF, kHere, { 0 }, 0x9ACDDA },
    { "credits", "Credits", 0x0B, kShip, 0, 0xFF, kHere, { 0, 0, 0x34, 0x1C, 0x40 }, 0x92D168 },
};

enum {
    kFlightCount = sizeof kFlights / sizeof *kFlights,
    kPassRunning = 0x1436,                                  /* a script pass is open: a text box waits inside it */
    kScriptAt = 0x82,                                       /* the interpreter's program counter, 24 bits */
    kWings = 0x72, kWingsOn = 0xC0,                         /* HDMA channels of the view behind the wings; 0 from above */
    kScene = 0x0E70, kSceneClock = 0x0E72, kListAt = 0x0E75,
    kSceneFall = 2, kFallOver = 0x200,                      /* $80:C507 */
    kSceneList = 10,                                        /* $80:CBE1: from here on a scene is a list of buttons */
    kLists = 0xCAAD,                                        /* $80:CAAD, a pointer to each list; a zero word ends it */
    kLanding = 0x237D, kPlaces = 5,                         /* the fire pit below, 0-4; a free flight begins above it */
    kGliderAt = 0x2379, kShipAt = 0x237B,                   /* the fire pits the machines stand at */
    kNoMachine = 0x14,                                      /* scenes 10 to 19 show none and do not set its sprites up */
    kSprites = 0x681D, kSpriteSize = 16, kShipSprites = 0x45436,    /* two records, their animations at $C4:5436 and 8 on */
    kBoyX = 0x4EA3, kBoyY = 0x4EA5, kRoom = 0x0ADB,
    kFadeOut = 0x27, kSleep = 0xA7, kSetWord = 0x18, kSetFlag = 0x0C, kMode7 = 0x99, kUnfreezeParty = 0xC1, kLoadMap = 0x22,
    kCall = 0x29, kFadeTicks = 16, kFadeBytes = 3,
    kByte = 0x82, kSmall = 0xB0,                            /* an operand: a byte to come, or 0-15 */
};

static const char kModPackage[] = "soe.practice.flights", kModFeature[] = "flights";

static int s_on;
static struct {
    uint8_t list[kFlightCount];         /* the ticked flights */
    int count, position;                /* position: the one that flies or flew last, -1 before the first */
    int wanted;                         /* +1 next, -1 previous */
    int key;
    uint32_t frames;
    uint32_t slot, after;               /* the mod's script, and where its counter stands while its flight runs */
    uint32_t leaving;                   /* where the counter stands until the flight asked to end is over; 0 none */
} s_flights;

static uint16_t W(uint32_t a) { return (uint16_t)(g_ram[a] | g_ram[a + 1] << 8); }
static void SetW(uint32_t a, uint16_t v) { g_ram[a] = (uint8_t)v; g_ram[a + 1] = (uint8_t)(v >> 8); }
static uint32_t Counter(void) { return W(kScriptAt) | (uint32_t)g_ram[kScriptAt + 2] << 16; }

/* Is a flight on, the mod's or the game's own? */
static int Flying(void)
{
    if ((g_ppu->bgmode & 7) != 7) return 0;
    const uint32_t at = Counter();
    if (s_flights.slot && at == s_flights.after) return 1;
    for (int i = 0; i < kFlightCount; i++) if ((at & 0xBFFFFF) == (kFlights[i].after & 0xBFFFFF)) return 1;
    return 0;
}

static uint8_t *Value(uint8_t *p, int v)
{
    if (v < 16) { *p++ = (uint8_t)(kSmall + v); return p; }
    *p++ = kByte; *p++ = (uint8_t)v;
    return p;
}

/* The fire pit flight f begins above: its own, the last one, or where its machine stands. */
static int From(const Flight *f)
{
    if (f->from != 0xFF) return f->from;
    if (W(kLanding) < kPlaces) return W(kLanding);
    const uint16_t stands = W(f->machine == kShip ? kShipAt : kGliderAt);
    return stands < kPlaces ? stands : 0;
}

/* The credits' flight runs on with the sprites of the flight before ($80:C76F skips their set-up): the ROM never flies it
 * first. With none there its animation would begin at address 0. */
static void Sprites(void)
{
    for (int i = 0; i < 2; i++) {
        uint8_t *sprite = &g_ram[kSprites + i * kSpriteSize];
        const uint8_t *animation = &g_rom[kShipSprites + i * 8];
        if (sprite[2]) continue;
        memcpy(sprite, animation, 3); memcpy(sprite + 3, animation, 2);
        sprite[5] = 1;
    }
}

/* The script of flight f in the slot's own words. The free flights end like the ROM's at $92:DC12 and $92:DC2B. */
static void Write(const Flight *f)
{
    uint8_t *const start = &g_ram[s_flights.slot + kScriptLocals], *p = start;
    const uint8_t vars[] = { kFadeOut, kSleep, kFadeTicks, kSetWord, 0x13, 0x02, (uint8_t)(kSmall + f->machine),
                             kSetFlag, 0xB8, 0x04, (uint8_t)(kSmall + f->up) };
    memcpy(p, vars, sizeof vars); p += sizeof vars;
    if (f->scene == 1 || f->from != 0xFF) { *p++ = kSetWord; *p++ = 0x25; *p++ = 0x01; *p++ = (uint8_t)(kSmall + From(f)); }
    if (f->scene >= kSceneList && f->scene < kNoMachine) Sprites();
    *p++ = kMode7;
    p = Value(p, f->scene);
    for (int i = 0; i < 5; i++) p = Value(p, f->route[i]);
    s_flights.after = 0x7E0000 | (uint32_t)(p - g_ram);
    if (f->lands == kWhereItLands) {                        /* where the machine stands = where it came down, and the way out of it */
        const uint8_t land[] = { kSetWord, f->machine == kShip ? 0x23 : 0x21, 0x01, 0x88, 0x25, 0x01, kCall, 0x75, 0x5B, 0x00, 0 };
        memcpy(p, land, sizeof land); p += sizeof land;
    } else {                                                /* $238F 0: through no door, so nobody walks in from a side */
        const uint8_t back[] = { kSetWord, 0x37, 0x01, kSmall, kUnfreezeParty, kLoadMap, (uint8_t)(W(kBoyX) >> 3), (uint8_t)(W(kBoyY) >> 3), g_ram[kRoom], 0, 0 };
        memcpy(p, back, sizeof back); p += sizeof back;
    }
    if (p - start > kScriptLocalBytes) abort();
}

/* The next or previous flight into the slot, and its name on the screen. */
static void Choose(void)
{
    const int n = s_flights.count;
    s_flights.position = s_flights.position < 0 ? (s_flights.wanted > 0 ? 0 : n - 1) : (s_flights.position + s_flights.wanted + n) % n;
    s_flights.wanted = 0;
    const Flight *f = &kFlights[s_flights.list[s_flights.position]];
    Write(f);
    char say[96];
    snprintf(say, sizeof say, "Flight %d of %d: %s", s_flights.position + 1, n, f->name);
    snes_osd_push(say, 0);
}

/* Ends the flight that runs, by the engine's own way out. Asked again every frame until it is over, for the view may be
 * changing just now. */
static void Leave(void)
{
    if (Counter() != s_flights.leaving) { s_flights.leaving = 0; return; }
    if (g_ram[kWings] != kWingsOn) { SetW(kScene, kSceneFall); SetW(kSceneClock, kFallOver); return; }
    const uint8_t *bank = &g_rom[0], *lists = &bank[kLists];
    const uint32_t list = (uint32_t)(lists[0] | lists[1] << 8);
    uint16_t end = 0;
    while (bank[list + end] | bank[list + end + 1]) end += 2;
    SetW(kScene, kSceneList); SetW(kSceneClock, 1); SetW(kListAt, (uint16_t)(end - 2));
}

static int TestKey(char key)
{
    for (const char *p = getenv("SOE_FLIGHTS_KEYS"); p && *p; p = strchr(p, ',') ? strchr(p, ',') + 1 : NULL) {
        unsigned first, last;
        char k;
        if (sscanf(p, "%u-%u:%c", &first, &last, &k) == 3 && k == key && s_flights.frames >= first && s_flights.frames <= last) return 1;
    }
    return 0;
}

static void HostFrame(void)
{
    s_flights.frames++;
    const uint8_t *keyboard = snesrecomp_sdl_get_keyboard_state();
    const int shift = keyboard && (keyboard[SDL_SCANCODE_LSHIFT] || keyboard[SDL_SCANCODE_RSHIFT]);
    const int down = keyboard && keyboard[SDL_SCANCODE_M], next = (down && !shift) || TestKey('n'), previous = (down && shift) || TestKey('p');
    if ((next || previous) && !s_flights.key) {
        if (s_flights.count) s_flights.wanted = next ? 1 : -1;
        else snes_osd_push("Flights: none is ticked", 0);
    }
    s_flights.key = next || previous;
    if (s_flights.leaving) Leave();
    if (!s_flights.wanted || s_flights.leaving || !Flying()) return;
    if (s_flights.slot && Counter() == s_flights.after) {   /* ours: the next one follows at once */
        Choose();
        SetW(kScriptAt, (uint16_t)(s_flights.slot + kScriptLocals + kFadeBytes));
    }                                                       /* the game's own: the next field tick starts ours */
    s_flights.leaving = Counter();
    Leave();
}

static void ModActivate(void);

void SoeFlightsFieldFrame(void)
{
    static int forced = -1;
    if (forced < 0) {
        const char *e = getenv("SOE_FLIGHTS");
        forced = e && !strcmp(e, "1");
        if (forced) ModActivate();
    }
    if (!s_on || !s_flights.wanted || g_ram[kPassRunning]) return;
    const uint32_t slot = SoeStartScript(0);
    if (!slot) return;                                      /* still wanted: the next tick tries again */
    s_flights.slot = slot;
    s_flights.leaving = 0;
    SetW(slot, (uint16_t)(slot + kScriptLocals)); g_ram[slot + 2] = 0x7E;
    Choose();
}

static void ModReset(void) { memset(&s_flights, 0, sizeof s_flights); s_on = 0; }

static int Ticked(const char *flight)
{
    char id[32], v[16];
    snprintf(id, sizeof id, "flight_%s", flight);
    return !snes_mod_runtime_feature_option_value_c(kModPackage, kModFeature, id, v, sizeof v) || !strcmp(v, "true");
}

static void ModActivate(void)
{
    const char *off = getenv("SOE_FLIGHTS"), *first = getenv("SOE_FLIGHTS_FIRST");
    if (s_on || (off && !strcmp(off, "0"))) return;
    s_on = 1;
    (void)snes_mod_register_frame_callback(HostFrame);
    s_flights.count = 0;
    for (int i = 0; i < kFlightCount; i++) if (Ticked(kFlights[i].id)) s_flights.list[s_flights.count++] = (uint8_t)i;
    s_flights.position = -1;
    if (first && atoi(first) > 1 && atoi(first) <= s_flights.count) s_flights.position = atoi(first) - 2;
}

/* Changes the game: registered as an ordinary plugin. */
SNES_MOD_CONSTRUCTOR(soe_register_flights_plugin)
{
    (void)snes_mod_register_reset_callback(ModReset);
    (void)snes_mod_register_activation_plugin("soe.flights", ModActivate);
}
