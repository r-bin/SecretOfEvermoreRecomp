/*
 * Widescreen margin characters (option Characters = colour or grey): draw in the margins the entities the game does
 * not put into OAM.
 *
 * The game never places a sprite at X >= 256 and lets far entities sleep, so in the margins the
 * vanilla picture has map but no characters. This draws them from WRAM, the way everscript-vscode's
 * emulator overlay does (src/games/evermore/emulator/webview/overlays/05-idle-sprites.js), as PPU
 * extra objects: composed like OBJ with a priority (canopy in front or behind), live CGRAM colours
 * (fades, brightness), and below every native OAM entry. Only margin pixels are drawn; the 4:3
 * centre is what the game drew. Presentation only: reads WRAM, the ROM and CGRAM, writes nothing.
 *
 * Facts (everscript-vscode docs/entities/, knowledge entries; how a sprite is made of them: src/soe_memory_sprites.c):
 *   entity lists  $3DDF awake, $3DE1 asleep, linked through +$5E; slots $3DE5..$4FE4 (stride $8E);
 *                 Boy $4E89 and Dog $4F37 are always drawn
 *   entity        +$06/+$08 current sprite (24-bit), +$09/+$0B secondary (the shadow), +$0C palette
 *                 slot, +$12 bit 15/14 hide main/secondary, +$1A/+$1C/+$1E x/y/z
 *   projectiles   $6387, 8 slots of 44 bytes: +$06/+$08 sprite, +$0C palette slot, +$10 active,
 *                 +$14/+$16/+$18 x/y/z in 1/16 pixels
 *   ghosts        when asked for (it only reads WRAM): a spawn record (60 at $5DC3, 16 bytes) with a count left (+$0C) is drawn at
 *                 its point (+$02/+$04) as a dark silhouette of the largest frame seen on a live entity of its
 *                 character (record +$00; its standing frame until one is seen),
 *                 thinned by an ordered dither whose density follows the screen distance from the 4:3 edge (half
 *                 from 32 px out, none at the edge): it fades out as it comes into the 4:3 view and back in as it
 *                 leaves; when it spawns, the enemy takes its place. A placed enemy E6 holds on the room's load
 *                 (SoeAliveHeld) is drawn the same way where it stands, without its shadow
 *
 * Timing: the field drawn at begin_sim_frame shows the OAM built a frame earlier, while WRAM already
 * holds the next positions. So each frame draws the snapshot taken at the previous call, against
 * the camera the PPU draws with.
 */
#include "soe_ws_sprites.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common_rtl.h"
#include "soe_memory_sprites.h"
#include "soe_ws_alive.h"
#include "snes/ppu.h"

enum {
    kAwakeHead = 0x3DDF, kAsleepHead = 0x3DE1,
    kSlotFirst = 0x3DE5, kSlotEnd = 0x4FE5,
    kBoy = 0x4E89, kDog = 0x4F37,
    kProjectiles = 0x6387, kProjectileCount = 8, kProjectileStride = 44,
    kSpawnFirst = 0x5DC3, kSpawnEnd = 0x6183, kSpawnStride = 0x10,
    kGhostColour = 0x1084,   /* BGR555 dark grey of a ghost's pixels */
    kGhostFade = 32,         /* px outside the 4:3 view over which a ghost fades in */
    kMaxItems = 96,          /* sprites (main, shadow, projectile, ghost) per frame */
};

typedef struct Item {
    uint32_t sprite;         /* 24-bit ROM address of the sprite record */
    int16_t x, y;            /* origin on screen (room position - camera) before the sprite's offsets */
    uint8_t palette_slot;    /* entity +$0C */
    uint8_t priority;        /* OBJ priority: 3 over the canopy, 2 under it */
    int16_t sort;            /* room y: lower is further back */
    uint8_t ghost;           /* a spawn record not spawned yet: a stippled silhouette */
    uint16_t who;            /* the entity or the projectile it belongs to */
} Item;

typedef struct Snapshot {
    int count;
    int16_t room;
    Item item[kMaxItems];
} Snapshot;

static Snapshot s_prev, s_next;
static int s_center = -1, s_debug, s_shift;
static PpuExtraObject s_objects[kMaxItems];
static uint16_t s_pixels[kMaxItems][kSoeSpriteSide * kSoeSpriteSide];

static uint16_t W(uint32_t a) { return (uint16_t)(g_ram[a] | g_ram[a + 1] << 8); }

static void Add(Snapshot *s, uint32_t sprite, int x, int y, uint8_t slot, uint8_t priority, int sort, uint8_t ghost, uint32_t who)
{
    if (s->count >= kMaxItems || (sprite >> 16) < 0xC0 || (sprite & 0xffff) < 3) return;
    s->item[s->count].sprite = sprite;
    s->item[s->count].x = (int16_t)x;
    s->item[s->count].y = (int16_t)y;
    s->item[s->count].palette_slot = slot;
    s->item[s->count].priority = priority;
    s->item[s->count].sort = (int16_t)sort;
    s->item[s->count].ghost = ghost;
    s->item[s->count].who = (uint16_t)who;
    s->count++;
}

static int SpriteArea(uint32_t sprite)
{
    int x0, y0, x1, y1;
    return SoeSpriteBox(sprite, &x0, &y0, &x1, &y1) ? (x1 - x0) * (y1 - y0) : 0;
}

/* The largest frame seen on a live entity of each character record: a ghost's silhouette. The standing frame alone
 * can be a poor one (a Wimpy Flower's is its burrowed patch on the ground). */
static struct { uint16_t record; uint32_t sprite; int area; } s_seen[64];

static void SeeSprite(uint16_t record, uint32_t sprite)
{
    int i = 0;
    while (i < 64 && s_seen[i].record && s_seen[i].record != record) i++;
    if (i == 64) return;
    if (s_seen[i].record && s_seen[i].sprite == sprite) return;
    const int area = SpriteArea(sprite);
    if (!s_seen[i].record || area > s_seen[i].area) s_seen[i].record = record, s_seen[i].sprite = sprite, s_seen[i].area = area;
}

static uint32_t GhostSprite(uint16_t record, int facing)
{
    for (int i = 0; i < 64 && s_seen[i].record; i++)
        if (s_seen[i].record == record) return s_seen[i].sprite;
    return SoeSpriteStanding(record, facing);
}

static void SnapshotEntity(Snapshot *s, uint32_t e)
{
    uint16_t hide = W(e + 0x12);
    uint32_t main = SoeSpriteOf(e);
    uint32_t shadow = (uint32_t)g_ram[e + 0x0B] << 16 | W(e + 0x09);
    uint8_t priority;
    if (!SoeSpriteDepth(e, &priority)) return;
    int x = (int16_t)W(e + 0x1A), y = (int16_t)W(e + 0x1C), z = (int16_t)W(e + 0x1E);
    uint8_t slot = g_ram[e + 0x0C];
    const uint16_t record = W(e + 0x60);
    if (SoeAliveHeld((uint16_t)e)) {
        Add(s, GhostSprite(record, g_ram[e + 0x22]), x, y - (z >> 4), slot, priority, y, 1, e);
        return;
    }
    if (record >= 0x8000 && W(e + 0x2A) && (W(e + 0x10) & 0x0100) && !(hide & 0x8000) && W(e + 0x06))
        SeeSprite(record, main);
    if (!(hide & 0x4000)) Add(s, shadow, x, y, slot, priority, y - 1, 0, e);
    if (!(hide & 0x8000)) Add(s, main, x, y - (z >> 4), slot, priority, y, 0, e);
}

/* Spawn records with a count left, as ghosts at their points. */
static void SnapshotGhosts(Snapshot *s)
{
    for (uint32_t r = kSpawnFirst; r < kSpawnEnd; r += kSpawnStride) {
        if (!W(r + 0x0C) || W(r) < 0x8000) continue;
        const int y = (int16_t)W(r + 0x04);
        Add(s, GhostSprite(W(r), 4), (int16_t)W(r + 0x02), y, 0, 2, y, 1, r);   /* facing down */
    }
}

/* Every live entity, both lists, then the Boy and the Dog, then the projectiles (and the ghosts). */
static void TakeSnapshot(Snapshot *s)
{
    uint8_t seen[(kSlotEnd - kSlotFirst) / 8 + 1];
    memset(seen, 0, sizeof seen);
    s->count = 0;
    s->room = (int16_t)W(0x0ADB);
    for (int list = 0; list < 2; list++) {
        uint16_t cur = W(list ? kAsleepHead : kAwakeHead);
        for (int guard = 0; guard < 40 && cur >= kSlotFirst && cur < kSlotEnd; guard++) {
            int bit = cur - kSlotFirst;
            if (seen[bit >> 3] & (1 << (bit & 7))) break;
            seen[bit >> 3] |= (uint8_t)(1 << (bit & 7));
            SnapshotEntity(s, cur);
            cur = W(cur + 0x5E);
        }
    }
    for (int k = 0; k < 2; k++) {
        uint16_t e = k ? kDog : kBoy;
        int bit = e - kSlotFirst;
        if (!(seen[bit >> 3] & (1 << (bit & 7)))) SnapshotEntity(s, e);
    }
    for (int p = 0; p < kProjectileCount; p++) {
        uint32_t e = kProjectiles + (uint32_t)p * kProjectileStride;
        if (!W(e + 0x10)) continue;
        int x = (int16_t)W(e + 0x14) >> 4, y = (int16_t)W(e + 0x16) >> 4, z = (int16_t)W(e + 0x18) >> 4;
        Add(s, (uint32_t)g_ram[e + 0x08] << 16 | W(e + 0x06), x, y - z, g_ram[e + 0x0C], 3, y, 0, e);
    }
    SnapshotGhosts(s);
}

/* BGR555 to the grey of the same brightness (Rec. 601 weights). */
static uint16_t Grey(uint16_t bgr)
{
    int r = bgr & 31, g = bgr >> 5 & 31, b = bgr >> 10 & 31;
    int y = (r * 77 + g * 150 + b * 29 + 128) >> 8;
    return (uint16_t)(y | y << 5 | y << 10);
}

/* Compose one sprite into `px` (BGR555 | $8000, 0 = transparent); returns 0 when nothing to draw. */
static int Compose(const Item *it, int grey, uint16_t *px, int *ox, int *oy, int *w, int *h, int *math)
{
    static uint8_t dot[kSoeSpriteSide * kSoeSpriteSide];
    if (!SoeSpriteDots(it->sprite, it->palette_slot, dot, ox, oy, w, h)) return 0;
    *math = 0;
    for (int i = 0; i < *w * *h; i++) {
        uint16_t bgr = it->ghost ? kGhostColour : g_ppu->cgram[dot[i]] & 0x7FFF;
        if (grey && !it->ghost) bgr = Grey(bgr);
        if (dot[i] >= 192 && !it->ghost) *math = 1;
        px[i] = dot[i] ? (uint16_t)(0x8000 | bgr) : 0;
    }
    return 1;
}

/* A ghost's opacity as a 4x4 ordered dither in screen space, so the pattern stays put while it moves: a pixel stays
 * where the Bayer threshold is below its density, half at kGhostFade px or more outside the 4:3 view, none inside. */
static void GhostFade(uint16_t *px, int w, int h, int sx, int sy)
{
    static const uint8_t kBayer[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    for (int r = 0; r < h; r++)
        for (int q = 0; q < w; q++) {
            const int x = sx + q, y = sy + r;
            const int out = x < 0 ? -x : x >= 256 ? x - 255 : 0;
            const int density = (out >= kGhostFade ? kGhostFade : out) * 8 / kGhostFade;   /* of 16 */
            if (kBayer[y & 3][x & 3] >= density) px[r * w + q] = 0;
        }
}

void SoeWsSpritesReset(void)
{
    s_prev.count = s_next.count = 0;
    if (g_ppu) PpuSetExtraObjects(g_ppu, NULL, 0);
}

/* Does the 4:3 view show some of whom the item belongs to? */
static int InView(const Snapshot *s, uint16_t who, int cam_x, int cam_y)
{
    for (int i = 0; i < s->count; i++) {
        const Item *it = &s->item[i];
        int x0, y0, x1, y1;
        if (it->who != who || !SoeSpriteBox(it->sprite, &x0, &y0, &x1, &y1)) continue;
        const int x = it->x - cam_x, y = it->y - cam_y;
        if (x + x1 > 0 && x + x0 < 256 && y + y1 > 0 && y + y0 < 224) return 1;
    }
    return 0;
}

void SoeWsSpritesFrame(const SoeWsLooks *looks, int cam_x, int cam_y, int left, int right)
{
    if (!g_ppu) return;
    if (s_center < 0) {
        const char *c = getenv("SOE_WS_SPRITES_CENTER"), *d = getenv("SOE_WS_DEBUG"), *sh = getenv("SOE_WS_SPRITES_SHIFT");
        s_center = c && *c == '1', s_debug = d && *d == '1', s_shift = sh ? atoi(sh) : 0;
    }
    TakeSnapshot(&s_next);
    PpuSetExtraObjects(g_ppu, NULL, 0);
    if ((looks->partly || looks->outside) && s_prev.room == s_next.room && (left || right)) {
        /* Back to front by room y; a lower order wins, so the front one gets the lowest. */
        int index[kMaxItems], n = s_prev.count;
        for (int i = 0; i < n; i++) index[i] = i;
        for (int i = 1; i < n; i++)
            for (int j = i; j > 0 && s_prev.item[index[j]].sort < s_prev.item[index[j - 1]].sort; j--) {
                int t = index[j]; index[j] = index[j - 1]; index[j - 1] = t;
            }
        int drawn = 0;
        for (int k = 0; k < n; k++) {
            const Item *it = &s_prev.item[index[k]];
            int ox, oy, w, h, math;
            uint16_t *px = s_pixels[drawn];
            const SoeWsLook look = it->ghost ? (looks->ghosts ? kSoeWsColour : kSoeWsNone) : looks->partly == looks->outside || !InView(&s_prev, it->who, cam_x, cam_y) ? looks->outside : looks->partly;
            if (!look || !Compose(it, look == kSoeWsGrey, px, &ox, &oy, &w, &h, &math)) continue;
            int sx = it->x + ox - cam_x + s_shift, sy = it->y + oy - cam_y;
            if (sx + w <= -left || sx >= 256 + right || sy + h <= 0 || sy >= 224) continue;
            /* Margins only: the 4:3 centre is the game's own picture. SOE_WS_SPRITES_CENTER=1 draws
             * the centre too (under native OAM), to check the placement against the game's own;
             * SOE_WS_SPRITES_SHIFT=<px> moves them, the control that such a check can fail. */
            if (!s_center)
                for (int r = 0; r < h; r++)
                    for (int q = 0; q < w; q++)
                        if (sx + q >= 0 && sx + q < 256) px[r * w + q] = 0;
            if (it->ghost) GhostFade(px, w, h, sx, sy);
            PpuExtraObject *o = &s_objects[drawn];
            o->x = sx, o->y = sy;
            o->width = (uint16_t)w, o->height = (uint16_t)h, o->stride = (uint16_t)w;
            o->priority = it->priority;
            o->math = (uint8_t)math;
            o->oamSlot = 127;
            o->order = (uint32_t)(n - k);
            o->pixels = px;
            drawn++;
        }
        PpuSetExtraObjects(g_ppu, s_objects, (size_t)drawn);
        static unsigned s_frames;
        if (s_debug && ++s_frames % 60 == 0)
            fprintf(stderr, "[widescreen] sprites: %d listed, %d drawn\n", n, drawn);
    }
    Snapshot t = s_prev; s_prev = s_next; s_next = t;
}
