/*
 * 3D maps, the flights: what the world is painted with (docs/renderer/flight.md, *From the rooms*). Every surface and every tree shows a piece of one of
 * the game's own rooms: the wood is the one one walks through, the pyramid's stones are the pyramid's. This file only says which room and which piece
 * of it; the pictures come out of the player's ROM when a flight begins (soe_maps3d_rooms.c).
 */
#ifndef SOE_MAPS3D_CUTS_H
#define SOE_MAPS3D_CUTS_H

#include <stddef.h>
#include <stdint.h>

typedef enum M3dCut {
    kCutNone,
    /* ground, going on for ever */
    kCutMoss, kCutMud, kCutThicket, kCutFerns, kCutStrata, kCutStrataTop, kCutPan, kCutCrag, kCutGrass, kCutCobble, kCutBrownRock, kCutSand, kCutGreyRock, kCutGravel,
    kCutHedgerow, kCutPaving, kCutPink, kCutMagenta, kCutWell, kCutMarsh, kCutMarshRock, kCutWaves, kCutLeafFall,
    /* walls and roofs */
    kCutWallGreen, kCutWallTown, kCutWallIvor, kCutWallEbon, kCutWallNobilia, kCutPlaster, kCutWallPalace, kCutRoofOrange, kCutRoofBrown, kCutRoofGold, kCutBrickPyramid, kCutTopPyramid,
    kCutHedge, kCutPlanks, kCutShip, kCutStraw, kCutThatchRim, kCutHutWall, kCutKerb, kCutIvory, kCutEbony, kCutAwningPlum, kCutAwningWhite, kCutAwningLeaf, kCutBoards, kCutCrowd, kCutArena, kCutArenaWall, kCutTimber, kCutCrate, kCutScales, kCutLog, kCutPillars, kCutBridge,
    /* pictures of whole things, to hang over them */
    kCutPyramid, kCutPalace, kCutHalls, kCutHouse, kCutLaunch, kCutDoorway, kCutPane, kCutGate, kCutGateEbon, kCutIvorFront, kCutShipAll, kCutBug, kCutStoneDog, kCutGomi, kCutWindow, kCutHutDoor,
    /* trees and what else always looks at us */
    kCutPalm, kCutPalm2, kCutFernBush, kCutFernTree, kCutFernFlower, kCutRound, kCutPlum, kCutPlum2, kCutPlum4, kCutOlive, kCutOlive2, kCutShrub, kCutShrub2, kCutAutumn, kCutAutumn2, kCutStump, kCutStump2,
    kCutCone, kCutTuft, kCutTuftJ,
    /* figures and columns, and they too */
    kCutThroneLight, kCutThroneDark, kCutColumn, kCutColumnGrey, kCutCarrier,
    /* what bodies are painted with besides */
    kCutFernLeaf, kCutFlower, kCutFlowerWhite, kCutFrondPalm, kCutFrondFern /* the last two are laid out by soe_maps3d_flora.c */,
    /* the swamp */
    kCutWeed, kCutIsle, kCutThorn, kCutLotus, kCutPad, kCutReed, kCutDeadTree, kCutNest, kCutRungs,
    /* the fall below Prehistoria, and the volcano's top */
    kCutFall, kCutFallRock, kCutDeep, kCutPeak, kCutCrust,
    /* Nobilia's pools and its fountain */
    kCutPool, kCutPoolPad, kCutSpring, kCutHouseDoor, kCutCage,
    /* the shore of Crustacia */
    kCutShore, kCutShoreRock, kCutDryBush,
    kCuts
} M3dCut;

/* Its picture and halves of it. Colours are weighed with how much is there. */
enum { kSheetSizes = 9 };
typedef struct M3dSheet {
    int w, h, sizes, wraps, row;            /* wraps: w and h are powers of two and it goes on at its edges; row: of CGRAM, whose colours of the day it follows */
    uint32_t *dot[kSheetSizes];
    float mean[3], foot;                    /* b g r; where along its lower edge a thing stands */
    int room, x, y;                         /* where it comes from: its left upper dot */
} M3dSheet;
extern M3dSheet kM3dSheet[kCuts];

int M3dSheetHalves(M3dSheet *s);        /* from dot[0], w and h; 0 without memory */
/* Once for a ROM. 0: not this game's, or no memory. */
int M3dCutsMake(const uint8_t *rom, size_t size);

#endif
