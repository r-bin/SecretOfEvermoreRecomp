/*
 * 3D maps: a ground without an end (docs/renderer/world.md, *Endless ground*). The Desert of Doom repeats: at each of its borders the script puts everybody
 * 1024 pixels back (`teleport_screen`), and the picture that is on the screen stays, for the next cells come from the same places of VRAM. Two things give
 * that away once one sees further than the game's own screen: the map ends behind the border, and what lies there is not quite what lay here (north and
 * south the copy is a row off). So this room is read as if one turn of it went on in all directions, and a step over a border changes nothing.
 */
#include "soe_maps3d_world.h"

static uint16_t W(const uint8_t *ram, uint32_t a) { return (uint16_t)(ram[a] | ram[a + 1] << 8); }

enum { kTurns = 0x22FC, kBoyRow = 0x4EA5, kCell = 16, kMore = 7 * kCell };       /* how often one went round to the north, as the desert's script counts it; what the map holds beyond a turn */

const M3dRough *M3dEndlessOf(int room)
{
    int next = 0;
    for (const M3dRough *l; (l = M3dRoughOf(room, &next));) if (l->kind == kRoughEndless) return l;
    return NULL;
}

/* The last turn to the north does not go round any more: there the map's own country begins. */
static int NorthIsReal(const M3dRough *l, const uint8_t *ram) { return ram[kTurns] >= l->v || W(ram, kBoyRow) < l->y0; }

/* North of the turns there is desert again and not what the map holds there: the temples' faces stood in the sand unseen and threw their shadows on it. */
int M3dEndlessTurned(const M3dRough *l, const uint8_t *ram) { return l && !NorthIsReal(l, ram); }

/* Whose cell of the map this one is, and -1 where there is none. `cw`, `ch`: the map; `x` may lie beyond it. */
int M3dEndlessCell(const M3dRough *l, const uint8_t *ram, int cw, int ch, int x, int y)
{
    const int x0 = l->x0 / kCell, y0 = l->y0 / kCell, wide = (l->x1 - l->x0) / kCell, high = (l->y1 - l->y0) / kCell;
    if (y >= y0 || !NorthIsReal(l, ram)) x = x0 + ((x - x0) % wide + wide) % wide, y = y0 + ((y - y0) % high + high) % high;
    else if (x * kCell >= l->x1 + kMore) x -= wide;
    return x >= 0 && y >= 0 && x < cw && y < ch ? y * cw + x : -1;
}

/* How far the picture is moved for the world to have room on both sides of it. North of the turns the map lies where it is. */
int M3dEndlessShift(const M3dRough *l, const uint8_t *ram, int middle_x, int middle_y)
{
    const int wide = l->x1 - l->x0, room = (l->colours * kCell - wide) / 2;
    return middle_x < room && (!NorthIsReal(l, ram) || middle_y > l->y0 + 5 * kCell) ? wide : 0;
}

/* The same place, as near to `middle` as it gets: in the frame of the step over a border somebody is there already and the picture is not, or the other way round. */
int M3dEndlessNear(int at, int middle, int turn)
{
    const int d = at - middle + turn / 2;
    return at - (d >= 0 ? d / turn : -((turn - 1 - d) / turn)) * turn;
}
