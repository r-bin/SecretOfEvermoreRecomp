/*
 * The sprites the game would draw for what it holds in WRAM (src/soe_memory_sprites.h), made the way everscript-vscode's emulator
 * overlay makes them (src/games/evermore/emulator/webview/overlays/05-idle-sprites.js).
 *
 * Facts (everscript-vscode docs/entities/, knowledge entries):
 *   entity        +$06/+$08 current sprite (24-bit), +$0C palette slot, +$18 plane, +$22 facing, +$60 its record in bank $8E,
 *                 +$3C collision word under the feet (depth, port of $8F:C773)
 *   sprite        $80:9033: count, offset of the first chunk; chunks of 5 bytes (flags, x:s8, y:s8,
 *                 block:u16); flags bit 0 16x16, 1-3 palette, 4-5 priority, 6/7 flip
 *   blocks        $EC:0000 + 3*id (16x16, bank $D9 + hi&$7F) / $D8:0000 + 3*id (8x8, bank $D1 + ..);
 *                 hi bit 7 = groups of 16 bytes behind a mask byte whose bits mark zero words
 *   attribute     $80:9433: (chunk flags & $CC) + the character's word, so the OAM palette is
 *                 ((flags & $0C) + (slot & $0E)) >> 1
 *   never animated an entity spawned but not yet reached by the camera waits in the asleep list
 *                 with sprite pointer 0 (not hidden: +$12 is clear). It would stand in its standing frame:
 *                 record $8E:(+$60), +$32 = stand id, animation record $C4:id (+3 flags: bit 7
 *                 eight facings at 2*facing, bit 6 four at $90:815B[facing]; $90:8124), facing +$22;
 *                 its script's first set-sprite command (0x22..0x2B: bank = cmd + $A8) is the frame
 *                 (everscript-vscode maps/character-animation.ts, resolveCharacterSprite)
 *   a body of parts  its record's +$07 bit 0 (two characters: records 105, 106); entity +$86 is one of ten lists of $82 bytes at $58AF: +2 how many,
 *                 from +4 on 14 bytes each: sprite (24-bit), depth, two countdowns, x and y as 8.8 (the high bytes are what is drawn). $8F:C86C draws them,
 *                 each into its own place by depth, at the body's x and y less its height (everscript-vscode docs/entities/animation_script.md, Segmented bodies)
 */
#include "soe_memory_sprites.h"

#include <string.h>

#include "common_rtl.h"

static uint16_t W(uint32_t a) { return (uint16_t)(g_ram[a] | g_ram[a + 1] << 8); }

/* ROM by bus address; $80-$BF:8000-FFFF mirror $C0-$FF (HiROM). */
static const uint8_t *Rom(uint32_t bus)
{
    uint32_t bank = bus >> 16;
    if (bank >= 0x80 && bank < 0xC0 && (bus & 0x8000)) bus += 0x400000;
    return (bus >> 16) >= 0xC0 && (bus >> 16) <= 0xFF ? RomPtr(bus) : NULL;
}
static int RomU8(uint32_t bus) { const uint8_t *p = Rom(bus); return p ? *p : -1; }
static int RomU16(uint32_t bus)
{
    const uint8_t *p = Rom(bus), *q = Rom(bus + 1);
    return p && q ? *p | *q << 8 : -1;
}

/* $8F:C773 ported (everscript-vscode src/games/evermore/maps/collision.ts spriteDepth). */
int SoeSpriteDepth(uint32_t e, uint8_t *priority)
{
    uint16_t cw = W(e + 0x3C);
    if (((cw ^ 0x0800) & 0x0F00) == 0) return 0;   /* gate nibble 8: not drawn */
    int tile_plane = cw & 0x30, own_plane = g_ram[e + 0x18] & 0x30;
    int front = own_plane != tile_plane ? own_plane < tile_plane : (cw & 0x1000) != 0;
    *priority = front ? 3 : 2;
    return 1;
}

int SoeSpritePartsOf(uint32_t e, SoeSpritePart *part)
{
    enum { kLists = 0x58AF, kListSize = 0x82, kListsEnd = kLists + 10 * kListSize, kFirst = 4, kStride = 14 };
    const uint16_t record = W(e + 0x60);
    const uint32_t list = W(e + 0x86);
    if (record < 0x8000 || !(RomU8(0x8E0000u + record + 7) & 1) || list < kLists || list >= kListsEnd || (list - kLists) % kListSize) return 0;
    int n = 0;
    const int count = W(list + 2);
    for (int i = 0; i < count && i < kSoeSpriteParts; i++) {
        const uint32_t at = list + kFirst + kStride * (uint32_t)i;
        const SoeSpritePart one = { W(at) | (uint32_t)g_ram[at + 2] << 16, (int8_t)g_ram[at + 7], (int8_t)g_ram[at + 9], (int8_t)g_ram[at + 3] };
        if ((one.sprite >> 16) < 0xC0) continue;
        int k = n++;
        for (; k > 0 && part[k - 1].depth < one.depth; k--) part[k] = part[k - 1];
        part[k] = one;
    }
    return n;
}

/* +$10: $0200 asleep, $0008 he stays so ($8F:C3A9 skips him; docs/widescreen/enemies.md). A script holds on to raptors like that to count the dead. */
int SoeSpriteOver(uint32_t e) { return (W(e + 0x10) & 0x0208) == 0x0208; }

/* Animation script command widths ($90:8000 handlers; everscript-vscode maps/animation-opcodes.ts),
 * 0 = unknown or a jump: the walk stops there rather than guess. Holds 0x01..0x1E and the
 * set-sprite family 0x22..0x2B are handled before the table. */
static int CommandLength(int c)
{
    static const uint8_t kLen[0x5D] = {
        [0x00] = 1, [0x1f] = 3, [0x20] = 2, [0x21] = 1, [0x2c] = 4, [0x2e] = 2, [0x2f] = 2, [0x30] = 1,
        [0x31] = 3, [0x32] = 4, [0x33] = 5, [0x34] = 6, [0x35] = 3, [0x36] = 4, [0x37] = 2, [0x38] = 2,
        [0x39] = 4, [0x3a] = 4, [0x3c] = 9, [0x3d] = 5, [0x3e] = 9, [0x3f] = 3, [0x40] = 3, [0x41] = 1,
        [0x42] = 2, [0x43] = 1, [0x44] = 1, [0x45] = 3, [0x46] = 3, [0x47] = 5, [0x48] = 1, [0x49] = 3,
        [0x4a] = 3, [0x4b] = 3, [0x4c] = 6, [0x4d] = 3, [0x4e] = 1, [0x4f] = 1, [0x50] = 5, [0x51] = 1,
        [0x52] = 1, [0x53] = 1, [0x54] = 3, [0x55] = 1, [0x56] = 3, [0x58] = 1, [0x59] = 7, [0x5a] = 2,
        [0x5b] = 1, [0x5c] = 1,
    };
    if (c >= 0x01 && c <= 0x1e) return 1;
    return c < (int)sizeof kLen ? kLen[c] : 0;
}

/* The sprite a character stands as at `facing`, or 0. Cached: records and scripts are ROM. */
uint32_t SoeSpriteStanding(uint16_t record, int facing)
{
    static struct { uint16_t record; uint8_t facing; uint32_t sprite; } cache[64];
    static int used;
    facing &= 0x0e;
    for (int i = 0; i < used; i++)
        if (cache[i].record == record && cache[i].facing == facing) return cache[i].sprite;
    uint32_t sprite = 0, secondary = 0;
    int id = RomU16(0x8E0000u | (uint16_t)(record + 0x32));
    if (id > 0) {
        uint32_t anim = 0xC40000u + (uint32_t)id;
        int flags = RomU8(anim + 3);
        if (flags & 0x80) anim += 2u * (uint32_t)facing;
        else if (flags & 0x40) anim += (uint32_t)RomU16(0x90815Bu + (uint32_t)facing);
        int lo = RomU16(anim), bank = RomU8(anim + 2);
        uint32_t p = (uint32_t)bank << 16 | (uint32_t)lo;
        for (int i = 0; i < 64 && lo >= 0 && bank >= 0; i++) {
            int c = RomU8(p) & 0x7f;
            if (c < 0) break;
            if (c >= 0x22 && c <= 0x2b) { sprite = (uint32_t)(c + 0xA8) << 16 | (uint32_t)RomU16(p + 1); break; }
            if (c == 0x57) {   /* segmented: the first group's sprite */
                if (RomU8(p + 1) > 0) sprite = (uint32_t)RomU8(p + 5) << 16 | (uint32_t)RomU16(p + 3);
                break;
            }
            if (c == 0x2c && !secondary) secondary = (uint32_t)RomU8(p + 3) << 16 | (uint32_t)RomU16(p + 1);
            if (c == 0x2d) break;
            int len = CommandLength(c);
            if (!len || c == 0x3b) break;
            p += (uint32_t)len;
        }
    }
    if (!sprite) sprite = secondary;
    if (used < (int)(sizeof cache / sizeof cache[0])) {
        cache[used].record = record, cache[used].facing = (uint8_t)facing, cache[used].sprite = sprite;
        used++;
    }
    return sprite;
}

/* A sprite's bounding box from its chunk table (count, offset, then 5 bytes per chunk: flags, x:s8, y:s8, block): the
 * chunk count, 0 when there is nothing to draw. */
int SoeSpriteBox(uint32_t sprite, int *x0, int *y0, int *x1, int *y1)
{
    int count = RomU8(sprite), first = RomU8(sprite + 1);
    if (!sprite || count <= 0 || first < 0 || count > 64) return 0;
    *x0 = *y0 = 1 << 20, *x1 = *y1 = -(1 << 20);
    for (int i = 0; i < count; i++) {
        uint32_t c = sprite + (uint32_t)first + 5u * (uint32_t)i;
        int flags = RomU8(c), cx = (int8_t)RomU8(c + 1), cy = (int8_t)RomU8(c + 2), n = (flags & 1) ? 16 : 8;
        if (flags < 0) return 0;
        if (cx < *x0) *x0 = cx;
        if (cy < *y0) *y0 = cy;
        if (cx + n > *x1) *x1 = cx + n;
        if (cy + n > *y1) *y1 = cy + n;
    }
    return count;
}

/* One 8x8 or 16x16 block as 4-bit indices (row-major). */
static int DecodeBlock(int id, int large, uint8_t *out)
{
    const uint32_t table = large ? 0xEC0000 : 0xD80000;
    const int base_bank = large ? 0xD9 : 0xD1, bytes = large ? 128 : 32;
    int lo = RomU16(table + 3u * (uint32_t)id), hi = RomU8(table + 3u * (uint32_t)id + 2);
    if (lo < 0 || hi < 0) return 0;
    uint32_t p = (uint32_t)(base_bank + (hi & 0x7F)) << 16 | (uint32_t)lo;
    uint8_t raw[128];
    memset(raw, 0, sizeof raw);
    if (!(hi & 0x80)) {
        for (int i = 0; i < bytes; i++) { int v = RomU8(p + (uint32_t)i); if (v < 0) return 0; raw[i] = (uint8_t)v; }
    } else {
        for (int g = 0; g < bytes; g += 16) {
            int mask = RomU8(p++);
            if (mask < 0) return 0;
            for (int w = 0; w < 8; w++) {
                if (mask & (1 << w)) continue;
                int a = RomU8(p), b = RomU8(p + 1);
                if (a < 0 || b < 0) return 0;
                raw[g + 2 * w] = (uint8_t)a, raw[g + 2 * w + 1] = (uint8_t)b;
                p += 2;
            }
        }
    }
    const int size = large ? 16 : 8;
    for (int t = 0; t < (large ? 4 : 1); t++) {
        const uint8_t *tile = raw + 32 * t;
        int x0 = (t & 1) * 8, y0 = (t >> 1) * 8;
        for (int r = 0; r < 8; r++)
            for (int c = 0; c < 8; c++) {
                int bit = 7 - c;
                int v = (tile[2 * r] >> bit & 1) | (tile[2 * r + 1] >> bit & 1) << 1 |
                        (tile[16 + 2 * r] >> bit & 1) << 2 | (tile[16 + 2 * r + 1] >> bit & 1) << 3;
                out[(y0 + r) * size + x0 + c] = (uint8_t)v;
            }
    }
    return size;
}

int SoeSpriteChunks(uint32_t sprite, int x, int y)
{
    const int count = RomU8(sprite), first = RomU8(sprite + 1);
    int in = 0;
    if (!sprite || count <= 0 || first < 0 || count > 64) return 0;
    for (int i = 0; i < count; i++) {
        const uint32_t c = sprite + (uint32_t)first + 5u * (uint32_t)i;
        const int side = RomU8(c) & 1 ? 16 : 8, cx = x + (int8_t)RomU8(c + 1), cy = y + (int8_t)RomU8(c + 2);
        in += cx > -side && cx < 256 && cy > -side && cy < 224;
    }
    return in;
}

uint32_t SoeSpriteOf(uint32_t e)
{
    const uint32_t main = (uint32_t)g_ram[e + 0x08] << 16 | W(e + 0x06), shadow = (uint32_t)g_ram[e + 0x0B] << 16 | W(e + 0x09);
    return !main && !shadow && W(e + 0x60) >= 0x8000 ? SoeSpriteStanding(W(e + 0x60), g_ram[e + 0x22]) : main;
}

int SoeSpriteDotsIn(uint32_t sprite, uint8_t palette_slot, uint8_t *dot, int most, int *x, int *y, int *w, int *h)
{
    int x0, y0, x1, y1;
    const int count = SoeSpriteBox(sprite, &x0, &y0, &x1, &y1), first = RomU8(sprite + 1);
    if (!count) return 0;
    *x = x0, *y = y0, *w = x1 - x0, *h = y1 - y0;
    if (*w <= 0 || *h <= 0 || *w > most || *h > most) return 0;
    memset(dot, 0, (size_t)(*w) * (size_t)(*h));
    /* The first chunk ends up in front (lower OAM index): paint the last first. Within one
     * sprite the character's priority applies to every chunk (mask $CC). */
    for (int i = count - 1; i >= 0; i--) {
        uint32_t c = sprite + (uint32_t)first + 5u * (uint32_t)i;
        int flags = RomU8(c), cx = (int8_t)RomU8(c + 1), cy = (int8_t)RomU8(c + 2), block = RomU16(c + 3);
        uint8_t ix[256];
        int size = DecodeBlock(block, flags & 1, ix);
        if (!size) continue;
        int pal = (((flags & 0x0C) + (palette_slot & 0x0E)) >> 1) & 7;
        for (int r = 0; r < size; r++)
            for (int q = 0; q < size; q++) {
                int v = ix[((flags & 0x80) ? size - 1 - r : r) * size + ((flags & 0x40) ? size - 1 - q : q)];
                if (v) dot[(cy - y0 + r) * (*w) + cx - x0 + q] = (uint8_t)(0x80 + pal * 16 + v);
            }
    }
    return 1;
}

int SoeSpriteDots(uint32_t sprite, uint8_t palette_slot, uint8_t *dot, int *x, int *y, int *w, int *h)
{
    return SoeSpriteDotsIn(sprite, palette_slot, dot, kSoeSpriteSide, x, y, w, h);
}
