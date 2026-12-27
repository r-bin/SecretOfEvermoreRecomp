/*
 * 3D maps, the flights: bodies (docs/renderer/flight.md, *Bodies*). Whatever grows or stands on the land has one, stands the way it was set and stays so,
 * whoever flies round it. A body is measured in widths of the thing, is painted with a piece of a room's picture and comes in two finenesses; far away a small
 * picture of itself, made here from the side and from above, takes its place, dot by dot, so that nobody sees it happen.
 *
 *   soe_maps3d_bodies.c    the shapes bodies are made of, and their small pictures
 *   soe_maps3d_flora.c     what grows
 *   soe_maps3d_figures.c   stones, columns, statues, and what the swamp has
 *   soe_maps3d_stand.c     where they are seen, and the colour of every dot of them
 */
#ifndef SOE_MAPS3D_BODIES_H
#define SOE_MAPS3D_BODIES_H

#include "soe_maps3d_flight.h"

typedef struct M3dBodyDot { float x, up, z, u, v, light; } M3dBodyDot;         /* u, v: dots of its picture; light: 1 as drawn */
enum { kBothSides = 1, kWithHoles = 2, kBuilt = 4 /* takes the light like a wall, not like leaves */, kOfCrown = 8 /* on the far side of a crown nobody sees it */ };
typedef struct M3dBodySide { uint16_t dot[3]; uint8_t cut, how; float n[3], dense; } M3dBodySide;      /* dense: dots of its picture to one width */
typedef struct M3dBodyLevel { int first, sides, dots, count; } M3dBodyLevel;
enum { kFine, kCoarse, kFineness };
enum { kFromBeside, kFromAbove, kFarViews };
#define kM3dFarWide 64.0f               /* dots of a small picture to one width */
typedef struct M3dBody {
    M3dBodyLevel level[kFineness];
    M3dSheet far[kFarViews];
    float sole[kFarViews];              /* dots of that picture below its foot */
    float low, tall, reach;             /* where its crown begins and ends, and how far it goes from the middle */
    uint8_t stays;                      /* a figure: never a picture */
} M3dBody;
extern M3dBody kM3dBody[kCuts];         /* named by the picture it is made after; tall 0: it has none */
extern const M3dBodyDot *kM3dBodyDot;
extern const M3dBodySide *kM3dBodySide;

int M3dBodiesMake(const uint8_t *rom);  /* once for a ROM, after M3dCutsMake; 0 without memory */

/* ---- soe_maps3d_stand.c, once a picture and in this order ---- */

void M3dStandsFind(M3dShot *s);
void M3dStandsLook(const M3dShot *s, int band, int bands);
int M3dStandsRoom(void);                /* 0 without memory */
void M3dStandsPlace(const M3dShot *s, int band, int bands);
void M3dStandsDraw(const M3dShot *s, int y0, int y1);

/* ---- making one: everything is added to the fineness begun last ---- */

/* A piece of a picture, in dots of its room; empty: all of it. */
typedef struct M3dRect { float x0, y0, x1, y1; } M3dRect;

M3dRect M3dPieceOf(M3dCut cut, float x0, float y0, float x1, float y1);            /* the same, counted from the corner of the picture */
void M3dBodyBegin(M3dCut name, int fineness);
int M3dBodyDotAt(float x, float up, float z, float u, float v, float light);
void M3dBodySideOf(int a, int b, int c, M3dCut cut, int how);                  /* clockwise as one looks at it */
float M3dDie(int salt);                                                         /* 0..1, always the same */

/* A tuft of leaves: a round piece of a picture, bulging away from the crown, its upper edge up. facing: where it looks. */
void M3dTuft(M3dCut cut, M3dRect r, const float at[3], const float facing[3], float size, float bulge, float light, int corners);
/* A crown of them around (0, up, 0), and something dark within so that nobody looks through. lowest: how far down they go, -1 the very bottom. */
typedef struct M3dCrown { M3dCut cut; M3dRect r; float x, up, z, wide, tall, size, lowest; int many, corners; } M3dCrown;
void M3dCrownOf(const M3dCrown *c);
/* A frond: its rib rises at the angle `rise` and bends to `fall` at the tip; the leaflets hang down on both sides. The picture has the rib along its upper edge. */
void M3dFrond(M3dCut cut, const float at[3], float turn, float length, float rise, float fall, float wide, int parts, float light);
/* Something round, from rib to rib. The picture's front goes half way round it and back again on the other side. */
typedef struct M3dHoop { float x, up, z, wide, deep, y, left, right, light; } M3dHoop;       /* y: the row of the picture; left, right: the columns there */
void M3dHoops(M3dCut cut, const M3dHoop *h, int hoops, int corners, int how);
/* The lid of the last hoop, painted with this part of the picture. */
void M3dHoopLid(M3dCut cut, const M3dHoop *h, int corners, M3dRect r, float light, int how);
/* A block: its four sides show `side`, its top `top`. */
void M3dSlab(M3dCut cut, float x0, float z0, float x1, float z1, float low, float high, M3dRect side, M3dRect top, float light);
/* A figure of which there is only a picture: it swells with the distance from its outline, before and behind. */
void M3dSwollen(M3dCut cut, M3dRect r, float x, float low, float z, float per, float thick, int cell);

/* ---- the recipes ---- */

void M3dFloraShape(int fineness);
void M3dFigureShape(int fineness);
int M3dFloraLeaves(void);               /* fronds, laid out flat; before the shapes */

#endif
