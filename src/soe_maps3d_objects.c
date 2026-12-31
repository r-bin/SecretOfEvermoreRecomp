/*
 * 3D maps, what a script or a hand has changed (docs/3d/objects.md): a gourd that is open, a door, a bridge, a wall that broke. The game calls them map objects. Each has states, and to go
 * from one to the next it puts other tiles into the room's grid. Whoever wrote down what a place of the room is, a line of soe_maps3d_rough.inc or a shape, saw its first state: where an
 * object has taken the wall away since, the line no longer holds. The game knows which: it keeps every object's state in WRAM, and what a state changes lies in the ROM.
 */
#include "soe_maps3d_world.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "common_rtl.h"
#include "soe_debug_overlay.h"

/* WRAM: the room's data in the ROM, how many objects it has and where in that data their list begins; the objects' own data; the state each is shown in. A state's line: how long it is held,
 * x, y, and where its tiles are ($90:A36D, $90:A5D0). */
enum { kRoomData = 0x8B, kObjects = 0x0FAE, kObjectList = 0x0FA2, kObjectData = 0xAA, kShown = 0x10CE, kGrid = 0x10000, kLine = 5, kRomSize = 0x300000 };

static uint32_t Far(const uint8_t *ram, uint32_t at) { return ((uint32_t)ram[at + 2] << 16 | (uint32_t)ram[at + 1] << 8 | ram[at]) & 0x3FFFFF; }
static uint16_t Word(const uint8_t *from, uint32_t at) { return (uint16_t)(from[at] | from[at + 1] << 8); }

/* One step of an object from a state to the next: width, height, then eight tiles to a byte of bits, and a word to turn the tile with for each that is set. 0: that is none. */
static int Step(uint32_t data, uint32_t line, uint16_t *turned, int cw, int ch)
{
    const int x0 = g_rom[line + 1], y0 = g_rom[line + 2];
    uint32_t at = data + Word(g_rom, line + 3);
    if (at + 2 >= kRomSize) return 0;
    const int wide = g_rom[at], high = g_rom[at + 1];
    if (!wide || !high || wide > cw || high > ch) return 0;
    at += 2;
    for (int k = 0, bits = 0; k < wide * high; k++, bits >>= 1) {
        if (at + 3 >= kRomSize) return 0;
        if (!(k & 7)) bits = g_rom[at++];
        if (!(bits & 1)) continue;
        const int x = x0 + k % wide, y = y0 + k / wide;
        if (x < cw && y < ch) turned[y * cw + x] ^= Word(g_rom, at);
        at += 2;
    }
    return 1;
}

/* Marks the cells of the map that are not what they were in the first state of every object: kM3dOther, and kM3dLooks where the picture is another one too. first: what one might do on
 * those then; the others are left alone. */
static void Objects(const uint8_t *wram, int cw, int ch, uint8_t *changed, uint16_t *first)
{
    const int count = Word(wram, kObjects);
    const uint32_t list = Far(wram, kRoomData) + Word(wram, kObjectList), data = Far(wram, kObjectData);
    uint16_t *turned = NULL;
    memset(changed, 0, (size_t)(cw * ch));
    if (!count || count > kM3dMostObjects || list + 2u * (uint32_t)count >= kRomSize) return;
    for (int k = 0; k < count; k++) {
        const uint32_t own = data + Word(g_rom, list + 2u * (uint32_t)k);
        const int shown = wram[kShown + k];
        if (!shown || own + kLine * (uint32_t)shown >= kRomSize || shown > g_rom[own]) continue;
        if (!turned && !(turned = calloc((size_t)(cw * ch), sizeof *turned))) return;
        for (int s = 0; s < shown; s++) if (!Step(data, own + 1 + kLine * (uint32_t)s, turned, cw, ch)) { free(turned); return; }
    }
    for (uint32_t i = 0; turned && i < (uint32_t)(cw * ch); i++) {
        const uint8_t *now = wram + kGrid + Word(wram, kGrid + 2 * i), *then = wram + kGrid + (Word(wram, kGrid + 2 * i) ^ turned[i]);
        if (!turned[i]) continue;
        const int known = then + 6 <= wram + 0x20000 && now + 6 <= wram + 0x20000;
        changed[i] = (uint8_t)(kM3dOther | (known && memcmp(now, then, 4) ? kM3dLooks : 0));
        if (known) first[i] = Word(then, 4);
    }
    free(turned);
}

void M3dChanged(const uint8_t *wram, int cw, int ch, uint8_t *changed, uint16_t *first)
{
    Objects(wram, cw, ch, changed, first);
    M3dBareChanged(wram, cw * ch, changed, first);
}

void M3dShown(const uint8_t *wram, uint8_t shown[kM3dMostObjects]) { memcpy(shown, wram + kShown, kM3dMostObjects); }

/* A script that shuts a way behind somebody and changes no picture changes no shape either (M3dWorldUpdate). A portcullis does both, on cells side by side: held back in some of them, it
 * hung half in its wall. news: 1 where the picture is another one now, 2 where only the way is and waits; those beside a new picture become 1. */
void M3dShutToo(const M3dWorld *w, uint8_t *news)
{
    const int cw = w->cells_w, n = cw * w->cells_h;
    for (int more = 1; more;) {
        more = 0;
        for (int i = 0; i < n; i++) {
            if (news[i] != 2) continue;
            const int near[4] = { i % cw ? i - 1 : i, i % cw + 1 < cw ? i + 1 : i, i >= cw ? i - cw : i, i + cw < n ? i + cw : i };
            for (int k = 0; k < 4 && news[i] == 2; k++) if (news[near[k]] == 1 || w->changed[near[k]] & kM3dLooks) news[i] = 1, more = 1;
        }
    }
}

/* Somebody walks here now, and an object has changed the place: what stood here is gone. A herb that is hidden leaves the path it lay on as high as it was. */
int M3dCleared(const M3dWorld *w, int node) { return w->walk[node] && w->changed[(node / w->nodes_w >> 2) * w->cells_w + (node % w->nodes_w >> 2)] && !M3dBareUp(w, node); }

/* A shape says how high the wall is that stood here. */
void M3dClearShape(M3dWorld *w)
{
    enum { kFloor = 6, kOver = 0x2000 };       /* pixels: a step, a carpet; the bit of a tile that is drawn over people */
    for (int i = 0; i < w->nodes_w * w->nodes_h; i++) {
        if (!M3dCleared(w, i)) continue;
        if (!isnan(w->said[0][i]) && w->said[0][i] > w->level[i] + kFloor) w->said[0][i] = w->level[i];
        if (!isnan(w->said[1][i]) && w->said[1][i] > w->level[i] + kFloor && !(w->bg1[(i / w->nodes_w >> 2) * w->cells_w + (i % w->nodes_w >> 2)] & kOver)) w->said[1][i] = w->level[i];
    }
}

/* What BG1 paints on such a place and not over people is the new ground, not the top of the rock beside it. */
void M3dClearCover(M3dWorld *w, uint8_t *hangs)
{
    enum { kOver = 0x2000 };
    for (int i = 0; i < w->nodes_w * w->nodes_h; i++)
        if (w->cover[i] && M3dCleared(w, i) && !(w->bg1[(i / w->nodes_w >> 2) * w->cells_w + (i % w->nodes_w >> 2)] & kOver)) w->high[i] = w->low[i], hangs[i] = 0;
}
