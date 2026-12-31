/*
 * 3D maps, props (docs/renderer/props.md): drawings that are taken out of the room's two sheets and stand on their own. A gourd is one
 * round body, a flower an upright cutout; the ground goes on below them.
 */
#ifndef SOE_MAPS3D_PROPS_H
#define SOE_MAPS3D_PROPS_H

#include "soe_maps3d_world.h"

/* Which props the room has, and where a fire smokes. After the room's tiles are read. */
/* Loose stones and dunes (soe_maps3d_stones.c). M3dStony: 0, or which of its drawings this is; so M3dDuneTile. The props' own steps call the rest. */
int M3dStony(uint32_t graphic);
int M3dDuneTile(uint32_t graphic);
void M3dStonesBegin(const M3dWorld *w);
void M3dStonesAt(int cell, int part);
void M3dDunesAt(int cell, int part);
void M3dStonesFind(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1);
int M3dStonesHave(int cell);
void M3dStonesStand(M3dWorld *w);
int M3dStonesNode(const M3dWorld *w, int node);
void M3dStonesModel(const M3dWorld *w, M3dModel *m);

/* Iron spikes on a wall, a rod from each to the next (soe_maps3d_spikes.c). Stand: once everything's heights are known, faces too. Take: the stone, or nothing, instead of their
 * iron, on both layers. Dot: the iron one sees there, 0 none. Clear: how much of a ray passes them, 1 all. */
void M3dSpikesFind(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2);
int M3dSpikesAny(void);
int M3dSpikesFoot(int cell);      /* the stone below one of them */
int M3dSpikesHere(int cell);      /* ... or one of them, in the layer in front */
void M3dSpikesStand(const M3dWorld *w);
void M3dSpikesTake(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, int x, int y, int *one, int *two);
int M3dSpikesDot(int x, int y, int one, int two);
int M3dSpikesRow(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, int x0, int y0, int x1, int y1);      /* what BG1 draws there is mostly their iron */
void M3dSpikesModel(const M3dWorld *w, M3dModel *m, int texture);
float M3dSpikesClear(float px, float py, float pz, float dx, float dy, float dz, float far);

/* Leaves that stand out of what they are painted into (soe_maps3d_plants.c): ferns, fans, weeds. M3dPlantDot: 0, or the layer the dot is taken from, 2 the ground's; M3dPlantBelow and
 * M3dLeavesNear: the word that goes on below them, and one near this cell with nothing but leaves on it; -1: none. */
void M3dPlantsFind(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint8_t *taken /* per cell: something else stands there */);
int M3dPlantAt(int cell);
int M3dPlantShades(int cell);     /* it is wide enough to keep the light from what lies below it */
int M3dPlantDot(int cell, int x, int y);
int M3dPlantBelow(int cell);
int M3dWeedAt(int cell);                      /* a weed on earth, whichever layer has the two */
int M3dLeavesNear(const M3dWorld *w, const uint16_t *vram, uint32_t tiles2, int cell);
void M3dPlantsStand(M3dWorld *w);
void M3dPlantsModel(const M3dWorld *w, M3dModel *m);

/* Tiny flowers in the grass (soe_maps3d_petals.c). M3dPetalDot: 0, or the layer the dot is taken from, 2 the ground's; fill: the dot of the same tile that goes on below it, -1 none.
 * Each frame: Touch for every person whose feet are on the ground, then Move. */
void M3dPetalsFind(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2);
int M3dPetalDot(int cell, int x, int y, int *fill);
int M3dPetalAt(int cell, int x, int y);
void M3dPetalsStand(const M3dWorld *w);
void M3dPetalsModel(const M3dWorld *w, M3dModel *m);
void M3dPetalsTouch(int who, float x, float row, int here);
void M3dPetalsMove(const M3dWorld *w, M3dModel *m);

/* What a body of its own over this piece of the picture is to whoever judges the room (soe_maps3d_parts.c): kM3dWidget where the game's collision is in the way, else kM3dAdorns. */
int M3dLoose(const M3dWorld *w, int x0, int y0, int x1, int y1);

void M3dPropsFind(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2);
/* Once per frame, before painting: what the game redrew of the live ones, a mushroom that grows, a face in a hole. */
void M3dPropsLook(const uint16_t *vram, uint32_t tiles2);
int M3dFlower(int any, float *x, float *row, float *ground);      /* one of them, for insects: its blossom on the map; 0: there are none */
int M3dPropsFlowers(void);       /* how many flowers: where they grow there are beds of leaves, even under a roof of trees */
/* A gourd's nodes: 0 none; 1 the wall may be behind it; 2 its foot, where the floor goes on. */
int M3dVesselNode(const M3dWorld *w, int node);
int M3dGourdBelow(const M3dWorld *w, int node);      /* a gourd of the lower sheet, below leaves that hang */
int M3dPropsNode(const M3dWorld *w, int node);
/* A ring of stones is round and low, and the soil painted around it is ground. Before the light's heights are taken. */
void M3dPropsRings(M3dWorld *w);
/* Once the ground is measured: they stand on it, and stop light. */
void M3dPropsStand(M3dWorld *w);
/* What a dot of a cell is: 0 no prop's; else the layer it is taken from, and in *fill the dot of the same cell to show there instead (-1: what
 * lies under it); *word: whose dot, -1 the cell's own. A gourd's painted shadow stays on the ground: kM3dPropShadow. */
enum { kM3dPropShadow = 4 };
int M3dPropsDot(int cell, int x, int y, int *fill, int *word);
/* Is this dot of the room one of a great round column of the halls? *under: the dot of the ground behind it. */
int M3dPropsColumn(const M3dWorld *w, const uint16_t *vram, uint32_t tiles2, int x, int y, int over, int *under);
/* A flame drawn there that hangs on such a column: how high. */
int M3dPropsFlame(float x, float row, float *h);
/* What stands in this cell is painted on BG2 too: the ground of the cell to its right goes on below it. */
int M3dPropsBare(int cell);
/* Their bodies; `texture` holds the dots taken out, at their place in the room. */
void M3dPropsModel(const M3dWorld *w, M3dModel *m, int texture);
/* The gourd's round front, for any picture of one: a drawing 32 dots wide and high whose upper left corner is (x, y). */
void M3dGourd(M3dModel *m, float x, float y, float ground);
int M3dIsGourd(uint32_t graphic);

/* Clipped hedges are blocks (soe_maps3d_hedge.c): which cells, 0 for none; whether the dot shown is theirs, and the lawn below; their heights; their bodies. */
void M3dHedgesFind(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2);
int M3dHedgeAt(int cell);
int M3dHedgeBelow(int cell);
int M3dHedgeDot(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, int cell, int x, int y, int over, int *under);
void M3dHedgesStand(M3dWorld *w);
void M3dHedgesModel(const M3dWorld *w, M3dModel *m);

/* Blocks and cutouts (soe_maps3d_block.c): a table, a slab, chairs, signs. */
void M3dBlocksFind(const M3dWorld *w, int room, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2);
void M3dBlockShade(M3dWorld *w, int x0, int x1, float z0, float z1, float top);
void M3dTreesFind(const M3dWorld *w, int room, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint16_t *cgram);      /* soe_maps3d_tree.c */
/* Once more what ground goes on behind them, when the faces have taken theirs. */
void M3dTreesGround(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint16_t *cgram);
int M3dTreeAt(int cell);      /* 0: none; else which one */
float M3dTreeGloom(const M3dWorld *w, int x, int y);      /* 1: none; less: so much light is left on the ground below a wood. Only where M3dTreeAt says one */
int M3dHedgeLeaves(const uint16_t *vram, uint32_t tiles, uint16_t word);     /* what a hedge is drawn with, wherever it is */
int M3dTreeDot(const M3dWorld *w, const uint16_t *vram, uint32_t tiles2, int x, int y, int one, int two, int *under);
/* Half pipes (soe_maps3d_gutter.c), wherever one is drawn: found and taken out of the sheets once the heights are known; what stops light; their paint, after the sheets'; their bodies. */
void M3dGutters(M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2);
void M3dGuttersStand(M3dWorld *w);
void M3dGuttersPaint(const M3dWorld *w, M3dModel *m, int texture, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const M3dColours *c, const uint8_t *need, const uint8_t *seen);
void M3dGuttersModel(const M3dWorld *w, M3dModel *m, int texture);
void M3dGuttersAim(M3dModel *m, const M3dCamera *c);      /* once per frame, before the model is looked at: where one goes through another its end follows the eye */
int M3dGuttersAny(void);
/* It lies in the floor, and the sheets have a hole there; only the ground's has one, for BG1 paints what is over it; the ground goes on below it. */
enum { kM3dPipe = 1, kM3dPipeUnder, kM3dPipeOver, kM3dBasin /* like Over: a basin they run into */ };
int M3dGutterNode(int node);
int M3dGutterIn(int node);        /* it lies there, though something else may be painted over it */
int M3dGutterHides(int cell);     /* a whole pipe is painted there: whoever is in it or behind it is hidden by it here too */
/* Whoever stands there is inside a whole pipe: 1, with water in it 2. Not who goes along the half pipe on top of it. */
int M3dGutterInside(const M3dWorld *w, float x, float row);
float M3dGutterMouth(float x, float row, int east);      /* pixels to the nearest end of a whole pipe that this place lies in line with; 0: inside one; many: none; east: only of those that run east */
int M3dGutterEast(const M3dWorld *w, float x, float row);      /* he is in the water of one that runs east, half or whole */
/* Where a whole pipe that runs east ends beside somebody: whoever slides in or out is cut by that ring, in the picture, and not where the flat picture cuts him, for the near half of the pipe is nearer than he is. way:
 * the pipe lies east of it, 1, or west, -1; 0: none is near. */
enum { kM3dRingPoints = 7 };
typedef struct M3dPipeRing { int way; float x[kM3dRingPoints], y[kM3dRingPoints]; } M3dPipeRing;
void M3dGutterRing(const M3dCamera *c, float x, float row, M3dPipeRing *ring);
int M3dRingHides(const M3dPipeRing *ring, float x, float y);
/* How far below its flange a pipe ends there that has air below it, at a dot of the picture; -1: no such pipe. */
float M3dGutterBelow(const M3dWorld *w, float x, float row);
/* The open ends of them, one after the other: *at is 0 first, and 0 after the last. The middle of its bed there, the way it goes, how high its flange is and how far below its water. */
typedef struct M3dPipeEnd { float x, row, h, water; int dx, dz, wet; } M3dPipeEnd;
int M3dGutterEnd(const M3dWorld *w, int at, M3dPipeEnd *e);
enum { kM3dPipeDark = 16 };      /* below the pipes' own sheet a square of black, for the far end of what one sees inside of one */
void M3dPipeFall(M3dModel *m, const M3dPipeEnd *e, float ground);      /* the water that falls from it, down to there */
/* The basins they run into (soe_maps3d_basin.c); called by the half pipes alone. */
int M3dBasinsFind(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1);
int M3dBasinAt(float x, float row);      /* a dot of the picture lies within one's rim: which, from 1 */
int M3dBasinNode(int within, float x, float row, float *h, float *ground);      /* or in its square, with the wall and its shade painted below it unless `within` */
void M3dBasinsStand(M3dWorld *w);
void M3dBasinsModel(const M3dWorld *w, M3dModel *m);
void M3dHiddenFind(M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint16_t *cgram);
void M3dHiddenFloor(const M3dWorld *w, M3dModel *m, int texture);
int M3dHiddenDot(const M3dWorld *w, const uint16_t *vram, uint32_t tiles2, int x, int y);
int M3dHiddenFree(const M3dWorld *w, int cell, int x);
void M3dTreesFoot(M3dWorld *w);       /* before anything asks how high the room is: below a tree lies the ground of its foot */
void M3dTreesStand(M3dWorld *w);
void M3dTreesModel(const M3dWorld *w, M3dModel *m);
int M3dBlockNode(const M3dWorld *w, int node);      /* 0: none; 2: floor below it; 3: it hangs, and what is behind it goes on */
int M3dBlockBrass(const M3dEmitter *e);      /* no light: a globe that gleams */
int M3dBlockFace(int x, int y);      /* a wall that a line names (Face): it keeps its foot and goes on behind what stands before it */
int M3dBlockCard(int x, int y);      /* a free cutout stands here */
int M3dBlockDot(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, int x, int y, int one, int two, int *under);
void M3dBlocksStand(M3dWorld *w);
void M3dBlockFront(float x, float y, float *h);
int M3dBlockBehindLight(float x, float row, float y);
void M3dBlocksModel(const M3dWorld *w, M3dModel *m);

/* A fire that smokes: the middle of its embers. */
typedef struct M3dHearth { int id; float x, row, ground, wide, strength; int burns; } M3dHearth;
int M3dHearths(const M3dHearth **out);
/* The cold fire pit has its smoke painted on: the darker dot of the same palette to show there instead, or the dot itself. */
int M3dPitDot(const M3dWorld *w, int cell, int x, int y, int dot);

#endif
