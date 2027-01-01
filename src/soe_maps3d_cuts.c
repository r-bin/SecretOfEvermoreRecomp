/*
 * 3D maps, the flights: which piece of which room (soe_maps3d_cuts.h). Places are dots of the room's picture. A tree is cut out by its ink: the layer
 * and the palette it is drawn with, which the ground around it never shares.
 */
#include "soe_maps3d_cuts.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "soe_maps3d_model.h"
#include "soe_maps3d_rooms.h"

/* Inks: a bit per palette, those of the second layer first. */
#define kBoth(p) (0x0101 << (p))
#define kFirst(p) (0x0100 << (p))
enum { kPattern = 1, kLeavesOnly = 2 /* and of the ink only what is green */, kPicture = 4 /* all of it; where the ink is, a tree stands before it: there it shows what its other half does */,
    kBlossom = 8 /* only what is red, yellow or white */, kNoSwamp = 16 /* not the swamp's water */, kVivid = 32 /* only the greens of water plants */, kPads = 64 /* nothing blue */ };
enum { kGreys = 4, kBrowns, kGreens, kBlues, kPurples, kFlames, kReds, kSands };        /* rows of CGRAM */

typedef struct Piece { uint8_t room; int16_t x, y, w, h; uint16_t ink; uint8_t how, row, light; } Piece;       /* light: 100 as drawn */
static const Piece kPiece[kCuts] = {
    [kCutMud] = { 0x67, 448, 1050, 64, 64, 0, kPattern, kBrowns, 190 }, [kCutMoss] = { 0x25, 368, 656, 64, 64, 0, kPattern, kBrowns, 165 }, [kCutThicket] = { 0x38, 1008, 1392, 64, 64, 0, kPattern, kGreens, 200 },
    [kCutFerns] = { 0x41, 672, 288, 64, 64, 0, kPattern, kGreens, 100 }, [kCutStrata] = { 0x59, 122, 208, 64, 32, 0, kPattern, kPurples, 135 }, [kCutStrataTop] = { 0x59, 0, 0, 64, 64, 0, kPattern, kPurples, 130 },
    [kCutPan] = { 0x59, 112, 288, 64, 64, 0, kPattern, kSands, 115 }, [kCutCrag] = { 0x52, 64, 140, 64, 32, 0, kPattern, kPurples, 78 },
    [kCutGrass] = { 0x19, 320, 112, 64, 64, 0, kPattern, kGreens, 112 }, [kCutCobble] = { 0x6C, 128, 192, 64, 64, 0, kPattern, kBrowns, 105 }, [kCutBrownRock] = { 0x19, 288, 992, 64, 64, 0, kPattern, kBrowns, 125 },
    [kCutSand] = { 0x05, 288, 288, 64, 64, 0, kPattern, kSands, 118 }, [kCutGreyRock] = { 0x05, 576, 112, 64, 64, 0, kPattern, kGreys, 122 }, [kCutGravel] = { 0x05, 336, 0, 64, 64, 0, kPattern, kSands, 118 },
    [kCutHedgerow] = { 0x05, 0, 608, 32, 64, 0, kPattern, kGreens, 105 }, [kCutPaving] = { 0x0A, 128, 144, 64, 64, 0, kPattern, kGreys, 118 }, [kCutPink] = { 0x08, 288, 416, 128, 128, 0, kPattern, kGreys, 105 },
    [kCutMagenta] = { 0x76, 0, 1008, 64, 64, 0, kPattern, kGreens, 90 }, [kCutWell] = { 0x6C, 96, 480, 64, 32, 0, kPattern, kGreens, 110 }, [kCutMarsh] = { 0x40, 320, 0, 32, 32, 0, kPattern, kGreens, 160 },
    [kCutMarshRock] = { 0x40, 48, 608, 64, 64, 0, kPattern, kBrowns, 110 }, [kCutWaves] = { 0x2F, 624, 432, 64, 64, 0, kPattern, kBlues, 100 }, [kCutLeafFall] = { 0x2F, 976, 464, 64, 64, 0, kPattern, kBrowns, 85 },

    [kCutWallGreen] = { 0x7B, 240, 372, 64, 32, 0, kPattern, kGreys, 175 }, [kCutWallTown] = { 0x7B, 1488, 688, 64, 32, 0, kPattern, kGreys, 120 }, [kCutWallIvor] = { 0x70, 32, 16, 64, 64, 0, kPattern, kGreys, 130 },
    [kCutWallEbon] = { 0x39, 544, 528, 32, 32, 0, kPattern, kBlues, 175 }, [kCutWallNobilia] = { 0x1B, 512, 272, 64, 64, 0, kPattern, kGreys, 165 }, [kCutPlaster] = { 0x0A, 692, 448, 16, 32, 0, kPattern, kGreys, 120 }, [kCutWallPalace] = { 0x0B, 100, 548, 64, 64, 0, kPattern, kGreys, 165 },
    [kCutRoofOrange] = { 0x70, 160, 96, 32, 32, 0, kPattern, kBrowns, 120 }, [kCutRoofBrown] = { 0x7B, 1020, 430, 32, 32, 0, kPattern, kBrowns, 175 }, [kCutRoofGold] = { 0x0A, 692, 352, 32, 64, 0, kPattern, kBrowns, 120 }, [kCutBrickPyramid] = { 0x06, 672, 736, 64, 64, 0, kPattern, kBrowns, 120 },
    [kCutTopPyramid] = { 0x06, 384, 288, 64, 64, 0, kPattern, kSands, 110 }, [kCutHedge] = { 0x19, 330, 176, 64, 16, 0, kPattern, kGreens, 105 }, [kCutPlanks] = { 0x37, 350, 200, 64, 32, 0, kPattern, kPurples, 130 }, [kCutShip] = { 0x68, 292, 296, 32, 32, 0, kPattern, kBrowns, 160 }, [kCutStraw] = { 0x25, 82, 130, 64, 32, 0, kPattern, kBrowns, 100 },
    [kCutThatchRim] = { 0x25, 92, 166, 64, 16, 0, kPattern, kBrowns, 120 }, [kCutHutWall] = { 0x25, 74, 188, 32, 32, 0, kPattern, kBrowns, 130 }, [kCutKerb] = { 0x0B, 64, 176, 64, 16, 0, kPattern, kGreys, 150 },
    [kCutIvory] = { 0x19, 488, 442, 64, 32, 0, kPattern, kSands, 100 }, [kCutEbony] = { 0x19, 568, 442, 64, 32, 0, kPattern, kGreys, 130 },
    [kCutAwningPlum] = { 0x0A, 150, 38, 64, 32, 0, kPattern, kPurples, 145 }, [kCutAwningWhite] = { 0x0A, 256, 44, 64, 32, 0, kPattern, kBlues, 120 }, [kCutAwningLeaf] = { 0x0A, 438, 36, 64, 32, 0, kPattern, kGreens, 140 }, [kCutBoards] = { 0x2F, 560, 132, 64, 28, 0, kPicture, kBrowns, 130 },
    [kCutCrowd] = { 0x1D, 160, 392, 64, 64, 0, kPattern, kBlues, 130 }, [kCutArena] = { 0x1D, 224, 640, 64, 64, 0, kPattern, kFlames, 190 }, [kCutArenaWall] = { 0x1D, 128, 488, 64, 16, 0, kPattern, kFlames, 90 }, [kCutTimber] = { 0x7B, 1040, 544, 32, 32, 0, kPattern, kBrowns, 165 },
    [kCutCrate] = { 0x68, 400, 576, 32, 32, 0, kPicture, kBrowns, 120 }, [kCutScales] = { 0x67, 944, 224, 128, 64, 0, kPattern, kGreys, 130 },
   
    [kCutLog] = { 0x68, 112, 64, 16, 64, 0, kPattern, kBrowns, 135 }, [kCutPillars] = { 0x39, 496, 256, 16, 64, 0, kPattern, kBlues, 165 }, [kCutBridge] = { 0x39, 384, 432, 64, 32, 0, kPattern, kBrowns, 160 },

    [kCutPyramid] = { 0x06, 288, 240, 736, 624, kBoth(7), kPicture, kBrowns, 122 }, [kCutPalace] = { 0x0B, 384, 30, 608, 282, 0, kPicture, kGreys, 150 }, [kCutHalls] = { 0x2B, 80, 0, 896, 336, 0, kPicture, kGreys, 130 },
    [kCutHouse] = { 0x7B, 1024, 416, 352, 188, 0, kPicture, kBrowns, 175 }, [kCutLaunch] = { 0x39, 440, 40, 152, 460, 0, kPicture, kBlues, 165 }, [kCutGate] = { 0x0B, 608, 560, 160, 112, 0, kPicture, kGreys, 150 }, [kCutGateEbon] = { 0x5D, 0, 0, 320, 304, 0, kPicture, kGreys, 165 }, [kCutIvorFront] = { 0x6E, 94, 8, 100, 158, 0, kPicture, kGreys, 120 },
    [kCutShipAll] = { 0x68, 120, 0, 528, 600, 0, kPicture, kBrowns, 135 }, [kCutStoneDog] = { 0x08, 304, 240, 96, 144, 0, kPicture, kGreys, 130 }, [kCutBug] = { 0x67, 624, 80, 740, 900, 0, kPicture, kGreys, 130 }, [kCutGomi] = { 0x37, 440, 540, 96, 1280, 0, kPicture, kGreys, 130 }, [kCutDoorway] = { 0x68, 132, 74, 40, 32, 0, kPicture, kBrowns, 135 }, [kCutPane] = { 0x68, 52, 80, 24, 32, 0, kPicture, kBrowns, 140 }, [kCutWindow] = { 0x70, 64, 126, 32, 32, 0, kPicture, kGreys, 130 }, [kCutHutDoor] = { 0x25, 100, 182, 36, 50, 0, kPicture, kBrowns, 120 },

    [kCutPalm] = { 0x25, 222, 508, 64, 88, kFirst(6), 0, kGreens, 135 }, [kCutPalm2] = { 0x25, 880, 376, 62, 100, kFirst(6), 0, kGreens, 135 }, [kCutFernBush] = { 0x38, 320, 686, 78, 104, kBoth(1) | kBoth(3), kLeavesOnly, kGreens, 105 },
    [kCutFernTree] = { 0x25, 96, 266, 112, 128, kBoth(2) | kBoth(4) | kBoth(3), kLeavesOnly, kGreens, 110 }, [kCutFernFlower] = { 0x69, 272, 106, 80, 70, 0, kLeavesOnly, kGreens, 105 }, [kCutRound] = { 0x08, 590, 496, 100, 112, kBoth(4), 0, kGreens, 125 },
    [kCutPlum] = { 0x19, 176, 140, 96, 112, kBoth(3), 0, kGreens, 110 }, [kCutPlum2] = { 0x19, 786, 128, 96, 108, kBoth(3), 0, kGreens, 110 }, [kCutPlum4] = { 0x76, 478, 632, 146, 132, kBoth(4), 0, kGreens, 110 },
    [kCutOlive] = { 0x4F, 158, 288, 100, 80, kFirst(3), 0, kGreens, 125 }, [kCutOlive2] = { 0x06, 528, 892, 110, 102, kBoth(7), 0, kGreens, 125 },
    [kCutShrub] = { 0x05, 320, 494, 116, 96, kBoth(1), kLeavesOnly, kGreens, 105 }, [kCutShrub2] = { 0x05, 498, 502, 62, 44, kBoth(1), kLeavesOnly, kGreens, 105 }, [kCutAutumn] = { 0x2F, 770, 590, 176, 112, kBoth(3), 0, kBrowns, 95 }, [kCutAutumn2] = { 0x2F, 258, 578, 112, 108, kBoth(3), 0, kBrowns, 95 },
    [kCutStump] = { 0x1B, 90, 176, 50, 50, kFirst(6), 0, kGreys, 115 }, [kCutStump2] = { 0x1B, 80, 80, 66, 48, kFirst(6), 0, kGreys, 115 }, [kCutCone] = { 0x59, 222, 622, 54, 82, kBoth(2), 0, kPurples, 125 },
    [kCutTuft] = { 0x06, 1025, 720, 46, 48, kFirst(5), 0, kGreens, 110 }, [kCutTuftJ] = { 0x38, 236, 220, 40, 40, kBoth(1), kLeavesOnly, kGreens, 150 },
    [kCutThroneLight] = { 0x19, 396, 392, 88, 140, kFirst(4), 0, kSands, 110 }, [kCutThroneDark] = { 0x19, 712, 490, 92, 140, kFirst(5), 0, kGreys, 130 }, [kCutColumn] = { 0x2B, 12, 154, 40, 124, kFirst(4), 0, kGreys, 120 },
    [kCutColumnGrey] = { 0x0B, 60, 0, 40, 108, kFirst(1), 0, kGreys, 130 }, [kCutCarrier] = { 0x2B, 380, 92, 42, 90, kFirst(4), 0, kGreys, 125 },

    [kCutFernLeaf] = { 0x69, 316, 984, 60, 40, 0, kPicture, kGreens, 130 }, [kCutFlower] = { 0x25, 112, 288, 16, 16, 0, kBlossom, kFlames, 115 }, [kCutFlowerWhite] = { 0x25, 176, 336, 16, 16, 0, kBlossom, kFlames, 115 },
    [kCutWeed] = { 0x65, 768, 704, 32, 32, 0, kPattern, kGreens, 125 }, [kCutIsle] = { 0x65, 104, 416, 64, 32, 0, kPattern, kGreens, 130 }, [kCutThorn] = { 0x65, 192, 240, 32, 32, 0, kPattern, kPurples, 150 },
    [kCutLotus] = { 0x65, 63, 255, 33, 31, 0, kNoSwamp, kPurples, 125 }, [kCutPad] = { 0x65, 128, 180, 18, 20, 0, kVivid, kGreens, 150 }, [kCutReed] = { 0x65, 50, 176, 32, 46, 0, kNoSwamp, kPurples, 170 },
    [kCutDeadTree] = { 0x65, 720, 592, 32, 84, 0, kPicture, kGreys, 190 }, [kCutNest] = { 0x65, 688, 640, 96, 64, 0, kNoSwamp, kGreys, 150 }, [kCutRungs] = { 0x65, 720, 704, 32, 64, 0, kPattern, kGreys, 150 },
    [kCutFall] = { 0x6B, 640, 48, 64, 64, 0, kPattern, kBlues, 100 }, [kCutFallRock] = { 0x6B, 416, 300, 64, 64, 0, kPattern, kGreys, 190 }, [kCutDeep] = { 0x6B, 366, 60, 64, 64, 0, kPattern, kBlues, 100 },
    [kCutPeak] = { 0x52, 37, 66, 32, 32, 0, kPattern, kPurples, 100 }, [kCutCrust] = { 0x52, 96, 105, 32, 16, 0, kPattern, kFlames, 130 },
    [kCutPool] = { 0x0B, 192, 448, 64, 32, 0, kPattern, kGreys, 130 }, [kCutPoolPad] = { 0x0B, 190, 398, 34, 18, 0, kPads, kGreens, 135 }, [kCutSpring] = { 0x0B, 152, 294, 32, 16, 0, kPattern, kGreys, 125 }, [kCutCage] = { 0x0A, 624, 905, 32, 32, 0, kPattern, kBrowns, 140 }, [kCutShore] = { 0x68, 292, 592, 64, 64, 0, kPattern, kSands, 142 }, [kCutShoreRock] = { 0x68, 484, 380, 64, 64, 0, kPattern, kGreys, 150 }, [kCutDryBush] = { 0x68, 270, 655, 18, 18, kFirst(5), 0, kSands, 150 }, [kCutHouseDoor] = { 0x0A, 705, 928, 31, 46, 0, kPicture, kReds, 130 },
};

M3dSheet kM3dSheet[kCuts];

static uint32_t Packed(const float *c) { uint32_t v = 0; for (int i = 0; i < 4; i++) v |= (uint32_t)M3dClamp(c[i] + 0.5f, 0, 255) << 8 * i; return v; }

/* One of the four dots of a cell of the next size: outside the edge the last one goes on. */
static uint32_t At(const uint32_t *d, int w, int h, int x, int y) { return d[(size_t)(y < h ? y : h - 1) * (size_t)w + (size_t)(x < w ? x : w - 1)]; }

int M3dSheetHalves(M3dSheet *s)
{
    size_t all = 0;
    s->sizes = 0;
    for (int w = s->w, h = s->h; s->sizes < kSheetSizes; w = (w + 1) >> 1, h = (h + 1) >> 1) { all += (size_t)w * (size_t)h, s->sizes++; if (w == 1 && h == 1) break; }
    uint32_t *d = realloc(s->dot[0], all * sizeof *d);
    if (!d) return 0;
    s->dot[0] = d;
    int w = s->w, h = s->h;
    for (int k = 1; k < s->sizes; k++) {
        const uint32_t *from = s->dot[k - 1];
        uint32_t *to = s->dot[k] = s->dot[k - 1] + (size_t)w * (size_t)h;
        const int nw = (w + 1) >> 1, nh = (h + 1) >> 1;
        for (int y = 0; y < nh; y++) for (int x = 0; x < nw; x++) {
            float c[4] = { 0, 0, 0, 0 };
            for (int i = 0; i < 4; i++) { const uint32_t v = At(from, w, h, x * 2 + (i & 1), y * 2 + (i >> 1)); for (int b = 0; b < 4; b++) c[b] += (float)(v >> 8 * b & 255) * 0.25f; }
            /* Thin things would fade away with the distance: a little more is there than the mean says. */
            const float more = c[3] > 0 && c[3] < 255 ? M3dLeast(c[3] * 1.12f, 255) / c[3] : 1;
            for (int b = 0; b < 4; b++) c[b] *= more;
            to[y * nw + x] = Packed(c);
        }
        w = nw, h = nh;
    }
    return 1;
}

static uint32_t Mixed(int x, int y) { uint32_t h = (uint32_t)x * 0x8DA6B343u ^ (uint32_t)y * 0xD8163841u; h = (h ^ h >> 13) * 0x5BD1E995u; return h ^ h >> 15; }

/* All that hangs together with `from`, renamed; how many dots. */
static int Fill(int *of, int w, int h, int from, int name, int *queue)
{
    const int own = of[from];
    int n = 1;
    queue[0] = from, of[from] = name;
    for (int at = 0; at < n; at++) {
        const int x = queue[at] % w, y = queue[at] / w;
        for (int k = 0; k < 4; k++) {
            const int u = x + (k == 0) - (k == 1), v = y + (k == 2) - (k == 3), j = v * w + u;
            if (u >= 0 && v >= 0 && u < w && v < h && of[j] == own) of[j] = name, queue[n++] = j;
        }
    }
    return n;
}

/* What the ink left: holes in it are part of it, and crumbs beside it are not. The mask has a border of nothing. */
static int Clean(uint8_t *is, int w, int h)
{
    const size_t all = (size_t)(w * h);
    int *of = malloc(all * 2 * sizeof *of), *queue = of + all, most = 0, name = 2;
    if (!of) return 0;
    for (size_t i = 0; i < all; i++) of[i] = is[i];
    Fill(of, w, h, 0, -1, queue);
    for (size_t i = 0; i < all; i++) of[i] = of[i] >= 0;                /* 0 is outside, 1 everything else */
    for (int i = 0; i < w * h; i++) if (of[i] == 1) { const int n = Fill(of, w, h, i, name++, queue); if (n > most) most = n; }
    for (int i = 0; i < w * h; i++) {
        if (of[i] < 2) continue;
        const int keep = Fill(of, w, h, i, -2, queue) * 6 >= most;
        if (keep) for (int j = 0; j < w * h; j++) if (of[j] == -2) of[j] = -3;
        if (!keep) for (int j = 0; j < w * h; j++) if (of[j] == -2) of[j] = 0;
    }
    for (size_t i = 0; i < all; i++) is[i] = of[i] == -3;
    free(of);
    return most > 0;
}

/* Is this dot of the page part of the piece? */
static int Is(const Piece *p, const uint8_t *d)
{
    if (!d[3] || (p->ink && !(p->ink >> (d[3] >> 4) & 1))) return 0;
    if (p->how & kBlossom) return d[2] * 10 > d[1] * 11 || d[2] > 200;
    if (p->how & kNoSwamp) return !(d[2] >= 20 && d[2] <= 40 && abs(d[2] - d[0]) < 4 && d[1] * 2 > d[2] * 3 && d[1] < 64);
    if (p->how & kPads) return d[1] > d[2] + 3 && d[1] + 3 > d[0];
    if (p->how & kVivid) return d[1] > 48 && d[1] > d[2] * 2;
    return !(p->how & kLeavesOnly) || d[1] * 20 >= d[2] * 21 || d[2] + d[1] + d[0] > 330;
}

static uint32_t Painted(const Piece *p, const uint8_t *d, double *sum)
{
    float c[4] = { 0, 0, 0, 255 };
    for (int i = 0; i < 3; i++) c[i] = M3dLeast((float)d[i] * (float)p->light * 0.01f, 255), sum[i] += (double)c[i];
    sum[3]++;
    return Packed(c);
}

/* How much two rows or columns of a piece differ. */
static int Apart(const Piece *p, const M3dPage *page, int across, int a, int b)
{
    int sum = 0;
    for (int i = 0; i < (across ? p->h : p->w); i++) for (int c = 0; c < 3; c++) sum += abs(page->dot[(p->y + (across ? i : a)) * page->w + p->x + (across ? a : i)][c] - page->dot[(p->y + (across ? i : b)) * page->w + p->x + (across ? b : i)][c]);
    return sum;
}

/* A ground that goes on. Where it does not by itself, more and more dots at its beginning are those that would have come after its end. */
static int CutPattern(M3dSheet *s, const Piece *p, const M3dPage *page, double *sum)
{
    enum { kSeam = 16 };
    if (p->x + p->w > page->w || p->y + p->h > page->h || !(s->dot[0] = malloc((size_t)(p->w * p->h) * sizeof **s->dot))) return 0;
    const int right = p->x + p->w + kSeam <= page->w && Apart(p, page, 1, p->w - 1, 0) * 4 > Apart(p, page, 1, p->w - 2, p->w - 1) * 5, down = p->y + p->h + kSeam <= page->h && Apart(p, page, 0, p->h - 1, 0) * 4 > Apart(p, page, 0, p->h - 2, p->h - 1) * 5;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        const int sx = p->x + x + (right && x < kSeam && (int)(Mixed(x, y) & 15) >= x ? p->w : 0), sy = p->y + y + (down && y < kSeam && (int)(Mixed(y + 99, x) & 15) >= y ? p->h : 0);
        s->dot[0][y * p->w + x] = Painted(p, page->dot[sy * page->w + sx], sum);
    }
    s->w = p->w, s->h = p->h, s->wraps = 1;
    return 1;
}

/* A piece as it is, whole. */
static int CutPicture(M3dSheet *s, const Piece *p, const M3dPage *page, double *sum)
{
    if (p->x + p->w > page->w || p->y + p->h > page->h || !(s->dot[0] = malloc((size_t)(p->w * p->h) * sizeof **s->dot))) return 0;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        const uint8_t *own = page->dot[(p->y + y) * page->w + p->x + x], *other = page->dot[(p->y + y) * page->w + p->x + p->w - 1 - x];
        s->dot[0][y * p->w + x] = Painted(p, p->ink >> (own[3] >> 4) & 1 ? other : own, sum);
    }
    s->w = p->w, s->h = p->h, s->foot = (float)p->w * 0.5f;
    return 1;
}

/* A thing of its own, as small as it is. */
static int CutOut(M3dSheet *s, const Piece *p, const M3dPage *page, double *sum)
{
    const int w = p->w + 2, h = p->h + 2;
    uint8_t *is = calloc((size_t)(w * h), 1);
    int x0 = w, y0 = h, x1 = 0, y1 = 0;
    if (!is) return 0;
#define Page(x, y) page->dot[(p->y + (y) - 1) * page->w + p->x + (x) - 1]
    for (int y = 1; y < h - 1; y++) for (int x = 1; x < w - 1; x++) if (p->x + x - 1 < page->w && p->y + y - 1 < page->h) is[y * w + x] = (uint8_t)Is(p, Page(x, y));
    const int any = Clean(is, w, h);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (is[y * w + x]) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
    s->w = x1 - x0 + 1, s->h = y1 - y0 + 1;
    if (!any || !(s->dot[0] = calloc((size_t)(s->w * s->h), sizeof **s->dot))) { free(is); s->w = s->h = 0; return 0; }
    float foot = 0, feet = 0;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        if (!is[y * w + x]) continue;
        s->dot[0][(y - y0) * s->w + x - x0] = Painted(p, Page(x, y), sum);
        if (y > y1 - 5) foot += (float)(x - x0) + 0.5f, feet++;
    }
#undef Page
    s->foot = foot / feet, s->x = p->x + x0 - 1, s->y = p->y + y0 - 1;
    free(is);
    return 1;
}

static int Cut(M3dSheet *s, const Piece *p, const M3dPage *page)
{
    double sum[4] = { 0, 0, 0, 0 };
    free(s->dot[0]);
    memset(s, 0, sizeof *s);
    s->row = p->row, s->room = p->room, s->x = p->x, s->y = p->y;
    if (!(p->how & kPattern ? CutPattern : p->how & kPicture ? CutPicture : CutOut)(s, p, page, sum)) return 0;
    for (int i = 0; i < 3; i++) s->mean[i] = (float)(sum[i] / sum[3]);
    return M3dSheetHalves(s);
}

typedef struct Making { const uint8_t *rom; size_t size; uint8_t bad[kM3dBands]; } Making;
static void MakeBand(int band, int bands, void *data)
{
    Making *m = data;
    /* Every room once, by whoever has its first piece. */
    for (int first = 1, rooms = 0; first < kCuts; first++) {
        int is = kPiece[first].w > 0;
        for (int i = 1; i < first && is; i++) if (kPiece[i].w && kPiece[i].room == kPiece[first].room) { is = 0; break; }
        if (!is || rooms++ % bands != band) continue;
        M3dPage page;
        if (!M3dPageOf(&page, m->rom, m->size, kPiece[first].room)) { m->bad[band] = 1; continue; }
        for (int i = first; i < kCuts; i++) if (kPiece[i].w && kPiece[i].room == kPiece[first].room && !Cut(&kM3dSheet[i], &kPiece[i], &page)) m->bad[band] = 1;
        M3dPageFree(&page);
    }
}

int M3dCutsMake(const uint8_t *rom, size_t size)
{
    static const uint8_t *made;
    static int good;
    if (made == rom && rom) return good;
    static Making m;
    m = (Making){ .rom = rom, .size = size };
    if (!rom) return 0;
    M3dParallel(MakeBand, &m);
    made = rom, good = 1;
    for (int i = 0; i < kM3dBands; i++) if (m.bad[i]) good = 0;
    return good;
}
