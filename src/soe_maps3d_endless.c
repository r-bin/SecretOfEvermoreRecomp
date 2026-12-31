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
    /* The map's first column is empty in every other row: the game's camera never gets there. Left out of the picture alone, its holes still threw a ladder of shadows on the sand. */
    else if (!x) x = 1;
    return x >= 0 && y >= 0 && x < cw && y < ch ? y * cw + x : -1;
}

/* How far the picture is moved for the world to have room on both sides of it. North of the turns the map lies where it is. */
int M3dEndlessShift(const M3dRough *l, const uint8_t *ram, int middle_x, int middle_y)
{
    const int wide = l->x1 - l->x0, room = (l->colours * kCell - wide) / 2;
    return middle_x < room && (!NorthIsReal(l, ram) || middle_y > l->y0 + 5 * kCell) ? wide : 0;
}

/* Where something described stands in this world: how far each of its copies lies from the place on the map, in pixels. x0, x1: its columns; y0, y1: its rows on the ground. What has its foot
 * in the part that goes round is there as often as its picture; what lies north of it once, and only when the turns are over. `l` is NULL in a room that ends. */
int M3dEndlessPlaces(const M3dRough *l, const M3dWorld *w, int x0, int y0, int x1, int y1, int at[kM3dMostPlaces][2])
{
    int n = 0;
    at[0][0] = at[0][1] = 0;
    if (!l) return 1;
    if (y1 < l->y0) return !w->turned;
    const int wide = l->x1 - l->x0, high = l->y1 - l->y0;
    for (int dy = -high; dy <= high; dy += high)
        for (int dx = -wide; dx <= wide; dx += wide) {
            if (x1 + dx < 0 || x0 + dx >= w->w || y1 + dy < (w->turned ? 0 : l->y0) || y0 + dy >= w->h) continue;
            at[n][0] = dx, at[n][1] = dy, n++;
        }
    return n;
}

/* The same place, as near to `middle` as it gets: in the frame of the step over a border somebody is there already and the picture is not, or the other way round. */
int M3dEndlessNear(int at, int middle, int turn)
{
    const int d = at - middle + turn / 2;
    return at - (d >= 0 ? d / turn : -((turn - 1 - d) / turn)) * turn;
}
