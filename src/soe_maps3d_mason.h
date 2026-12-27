/*
 * 3D maps, the flights: building with a few shapes (docs/renderer/flight.md, *Landmarks*). What stands on the land is put together from them in
 * soe_maps3d_marks.c and soe_maps3d_town.c. Each piece has a place of its own, may be turned, and measures up from its ground.
 */
#ifndef SOE_MAPS3D_MASON_H
#define SOE_MAPS3D_MASON_H

#include "soe_maps3d_flight.h"

/* Rows of CGRAM, light to dark; the last three are the yellows of a fire. */
enum { kGreys = 32, kBrowns = 40, kGreens = 48, kBlues = 56, kPurples = 64, kFlames = 72, kReds = 80, kSands = 88, kBlacks = 96, kYellow = 101 };

/* What a face is made of: see M3dFace. */
typedef struct M3dStuff { uint8_t look, cut, colour, other, shade; uint16_t hang; float dense; } M3dStuff;
#define kMadeOf(piece, light, dots) { .look = kFaceCut, .cut = (piece), .shade = (light), .dense = (dots) }        /* so many of its dots to one of the world */
#define kFlowing(piece, light, dots, tenths) { .look = kFaceFlow, .cut = (piece), .shade = (light), .dense = (dots), .other = (tenths) }        /* so many tenths of the world's dots a second */
#define kPainted(c, light) { .look = kFacePaint, .colour = (c), .shade = (light) }
#define kGlowing(c) { .look = kFaceGlow, .colour = (c), .shade = 128 }
#define kOpening { .look = kFacePane, .colour = kBlacks + 1, .other = kYellow, .shade = 128 }                      /* dark by day */
typedef struct M3dWay { float x, z; } M3dWay;
typedef struct M3dStep { float wide, up; const M3dStuff *of; } M3dStep;       /* one storey of something turned or stepped: how wide it is there, how high, and what leads up to it */

/* A round body, from one rib to the next: what limbs, necks and horns are. */
typedef struct M3dRib { float at[3], wide, tall; } M3dRib;
/* Its paint: where it looks up or south the room's own picture, seen as in the room (dot x, y of it lies at the thing's middle, per of them to one of the world);
 * elsewhere, where no room shows it, a stuff. dark: as dark as this the picture shows what lies round the thing. */
typedef struct M3dHide { M3dCut cut; float x, y, per; int light; M3dStuff other; float dark; } M3dHide;

typedef struct M3dMason { M3dLand *l; M3dMark *mark; float x, z, c, s, up; int first; } M3dMason;

#define kAlways 1e9f
#define kNearOnly 190.0f                /* battlements and the like */

int M3dMasonBegin(M3dMason *m, M3dLand *l, float x, float z, float turn, float until);     /* 0: no room. Its ground is the land's there */
void M3dMasonEnd(M3dMason *m);                                                              /* for shadows and for the camera */
void M3dFourSided(M3dMason *m, const float a[3], const float b[3], const float c[3], const float d[3], const M3dStuff *of);   /* clockwise as one looks at it */
void M3dRing(M3dMason *m, const M3dWay *low, float low_up, const M3dWay *high, float high_up, int n, const M3dStuff *of);
void M3dLid(M3dMason *m, const M3dWay *w, float up, int n, const M3dStuff *of);
void M3dBox(M3dMason *m, float x0, float z0, float x1, float z1, float low, float top, const M3dStuff *side, const M3dStuff *roof);
/* From outside at the bottom over the top to the inside: rings of n corners round (x, z). The last lid only if it is wanted. */
void M3dTurned(M3dMason *m, float x, float z, float deep, int sides, const M3dStep *step, int steps, const M3dStuff *lid);     /* deep: how much deeper than wide */
void M3dStepped(M3dMason *m, float x0, float z0, float x1, float z1, const M3dStep *step, int steps, const M3dStuff *lid);     /* the same over a rectangle; wide: how far inside it */
void M3dGable(M3dMason *m, float x0, float z0, float x1, float z1, float low, float eaves, float ridge, float over, const M3dStuff *wall, const M3dStuff *roof);
void M3dBeam(M3dMason *m, const float from[3], const float to[3], float thick, float thin, const M3dStuff *of);
void M3dPost(M3dMason *m, float x, float z, float low, float top, float thick, const M3dStuff *of);
void M3dLamp(M3dMason *m, float x, float up, float z, float size, M3dFireKind kind);         /* a flame, or water that leaps */
void M3dTorch(M3dMason *m, float x, float up, float z, float out_x, float out_z);             /* on a wall: an iron arm that way, a basket, a flame */
void M3dTeeth(M3dMason *m, float x0, float z0, float x1, float z1, float up, int four, const M3dStuff *of);     /* battlements, along two edges or all four */
void M3dGroundUnder(const M3dLand *l, float x0, float z0, float x1, float z1, float *low, float *high);

/* A round thing along these ribs, evened out between them, of one stuff. */
void M3dLimb(M3dMason *m, const M3dRib *rib, int ribs, int sides, const M3dStuff *of);
void M3dThreeSided(M3dMason *m, const float a[3], const float b[3], const float c[3], const M3dStuff *of);

/* ---- soe_maps3d_borrow.c: models of the rooms, and their pictures ---- */

/* A room's model set up in the world: its place (x, row of the ground z, height h) comes to lie at the mason's own, `per` of its dots to one of ours.
 * Its paint is the picture `cut` of that room. */
typedef struct M3dLoan { M3dMason *m; M3dStuff of; float x, z, h, per; } M3dLoan;
typedef struct M3dSpan { int x0, z0, x1, z1; } M3dSpan;                /* ground of a room */
M3dLoan M3dBorrow(M3dMason *m, M3dCut cut, float x, float z, float h, float per, int light);
void M3dLoanSided(const M3dLoan *b, const float at[4][3]);             /* one face, corners x, z, h of the room, as M3dFourSided */
void M3dLoanFaces(const M3dLoan *b, M3dSpan in, int both);             /* the pieces of its model in this part of it (docs/renderer/faces.md); both: seen from behind too */
void M3dLoanShapes(const M3dLoan *b, M3dSpan in);                      /* its floors, slopes, walls and peaks (docs/3d/shape-language.md) */
/* A whole picture stretched over a face, or w > 0 a part of it. lamp: its windows are lit at night. */
void M3dPictured(M3dMason *m, M3dCut cut, const float a[3], const float b[3], const float c[3], const float d[3], const float part[4], int light, int lamp);
/* A picture that lies over a thing as one sees it from above: at[0], at[1] its dot at the mason's own place, at[2] dots to one of the world; at[3]: how much of the height goes into it, 1 as in the rooms. */
void M3dHung(M3dMason *m, M3dCut cut, const float *p[4], const float at[4], int light);
/* The same upright: from (x0, z0) to (x1, z1), its front to the right hand of who walks that way. */
void M3dPictureOn(M3dMason *m, M3dCut cut, float x0, float z0, float x1, float z1, float low, float top, int light, int lamp);
void M3dPictureOnPart(M3dMason *m, M3dCut cut, float x0, float z0, float x1, float z1, float low, float top, const float part[4], int light, int lamp);

void M3dTown(M3dLand *l, int tile, int tx, int tz);                /* soe_maps3d_town.c: houses, huts, tents, booths */
void M3dKeep(M3dLand *l, int tx, int tz);
void M3dArena(M3dLand *l, float x, float z);

/* ---- soe_maps3d_nobilia.c ---- */

int M3dInNobilia(float x, float z);
void M3dMarket(M3dLand *l);
void M3dPalace(M3dMason *m, float w, float high);
void M3dColonnade(M3dMason *m, float w, float d, float high);
void M3dPool(M3dLand *l, int tx, int tz);
void M3dSquare(M3dLand *l, float x, float z);                /* where the stone dog sits */

int M3dCutPast(const M3dSheet *s, float x, float y, float dark);        /* water, tar as dark as this, or sky of the room, seen past the outline of the thing, or nothing at all: no part of it */
/* One face of a hide, whichever way round its corners come; out: from the inside to it. */
void M3dHideSided(M3dMason *m, const float a[3], const float b[3], const float c[3], const float d[3], const float out[3], const M3dHide *of);
void M3dSleeve(M3dMason *m, const M3dRib *rib, int ribs, int sides, const M3dHide *of);     /* closed at both ends */

/* ---- soe_maps3d_peaks.c, soe_maps3d_beasts.c, soe_maps3d_homes.c ---- */

void M3dPeak(M3dMason *m, float x, float z, float low, float top, float wide, float lean_x, float lean_z, int salt, const M3dStuff *of);     /* a pointed rock of a few flat faces */
void M3dFall(M3dLand *l);                                   /* the river of the jungle, coming down (soe_maps3d_fall.c) */
void M3dPeaks(M3dLand *l);                                  /* the crown of the volcano */

void M3dBug(M3dLand *l, float x, float z);
void M3dStoneDog(M3dMason *m, float up);                    /* on its throne, looking south */
void M3dShip(M3dLand *l, float x, float z);                 /* and the homes in the cliff on both sides of it */
void M3dLaunchTower(M3dLand *l, float x, float z);          /* x, z: the gate that leads to it */

#endif
