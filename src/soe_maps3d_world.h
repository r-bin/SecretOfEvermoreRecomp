/*
 * 3D maps, any room (docs/renderer/world.md): a shape for rooms nobody made a profile for, and what in them shines.
 *
 * The ground (BG2) and what covers it (BG1) are two sheets of the picture, lifted by a height per 4x4 pixels. A lifted
 * pixel moves along the line of sight, so the game's own projection still gives the game's picture back.
 */
#ifndef SOE_MAPS3D_WORLD_H
#define SOE_MAPS3D_WORLD_H

#include <math.h>
#include "soe_maps3d_model.h"

enum { kM3dPipeRound = 8 };      /* so far below the middle of a pipe one walks on, which the feet stand on, lies the groove beside it: half as deep as it is wide */
enum { kM3dNode = 4, kM3dMaxEmitters = 512, kM3dMaxBands = 6 };

/* How much of a cell's graphic changes. A flame draws itself anew (33 dots of 256 and more in every room of the game), a
 * guard shifts his weight (4). */
enum { kM3dStill, kM3dStirs, kM3dBurns };

/* `hangs`, per node: BG1 hangs here; or it is a thing that stands free on the floor, and one too small for a shadow of its own. */
enum { kM3dHangs = 1, kM3dFree, kM3dSmall };
enum { kM3dRimOne = 1, kM3dRimSeen = 2 };

/* What a surface is. */
enum { kM3dNothing, kM3dFloor, kM3dStairs, kM3dLiquid, kM3dFoliage, kM3dWall, kM3dThing, kM3dVoid, kM3dDecor, kM3dCanopy, kM3dCreature,
       kM3dGlow, kM3dFixture, kM3dSurfaces };

/* How a tile of a described thing stands: it is ground; upright on its foot; flat on the ground; above our heads; a water's surface;
 * a drawing of one colour that is water beside water and says nothing elsewhere (never in tile1 and tile2). */
enum { kStays, kStands, kLies, kHangs, kWater, kWaterBeside };

/* What somebody said a 16x16 graphic is (soe_maps3d_tiles.c, docs/3d/tiles.md). */
typedef struct M3dTile {
    uint32_t graphic;            /* M3dGraphicHash */
    uint8_t is, stands;          /* kM3dFloor ...; kStays ... */
    uint8_t foot, height;        /* rows from the tile's top to the thing's foot; how high the whole thing is */
    uint8_t shines;
} M3dTile;
extern const M3dTile kM3dShoreTile;      /* water and shore in one tile, found and not described */
extern const M3dTile kM3dTarTile;        /* the same for tar: a liquid only where it has the tar's colour */
const M3dTile *M3dTileOf(uint32_t graphic);   /* NULL: nobody did */
/* What docs/3d/tiles/ says a graphic is: level floor, an upright wall, else a piece of the room; what adorns it; what stands in it; a painted shadow. Nothing: canopy, or nobody said. */
enum { kSaysNothing, kSaysFloor, kSaysWall, kSaysRoom, kSaysLeaves /* of a thicket */, kSaysRoots /* the bank at its foot */, kSaysAdorns, kSaysStands, kSaysShade, kSaysCrown };
int M3dSays(uint32_t graphic);
int M3dSpans(uint32_t graphic);                  /* planks one walks on, of a bridge, a platform or a ladder: water may lie below them */
int M3dHangsOn(uint32_t graphic);                /* it hangs, and is one with what stands below it: a palm's leaves on their trunk */
int M3dHangs(uint32_t graphic);                /* one walks beneath it and is hidden: leaves, a crown, an awning */

struct M3dWorld;
/* The space somebody described for this room (docs/3d/shape-language.md): per node the height of BG2 and of BG1, NAN where nobody
 * said; and the level of the floors one stands on. 0: the room is not described. */
int M3dShapeRoom(struct M3dWorld *w, int room);
int M3dShapeNow(const struct M3dWorld *w, const uint8_t when[2]);      /* described for one state of an object: it is in it now. when: the object + 1, the state; 0: always */
uint32_t M3dShapeAsks(int room, const uint8_t *shown);      /* the states of the objects this room's descriptions ask for, as one number; 0: they ask for none */
int M3dShapePartly(int room);
int M3dShapeKnown(int room);                       /* somebody described the room, or a part of it */
void M3dShapePart(struct M3dWorld *w);             /* a room of the general rules with some described rock in it: that rock, once they are through */
/* A wall that is the front of a block (a podium, a house): its ends, the picture row and the height of its foot, how high and how
 * deep it is, how high at the back, and whether its top is unpainted. The next one after *next (start at 0), or 0. */
typedef struct M3dBlock { int x0, x1, foot; float base, height, deep, ridge; int lid; } M3dBlock;
void M3dShapeStands(struct M3dWorld *w, int room);        /* the roofs a scene puts someone on, where nobody can walk */
int M3dShapeSunny(int room);                       /* said to have a sun, however dark its drawing is */
int M3dShapeAlive(int room, float x, float y);      /* an animal or a person is painted at this map pixel */
int M3dShapeBlock(int room, int *next, M3dBlock *b);
/* A piece of the drawing on a plane of its own: its outline (x, y), a place (x, y, height), what the height gains per pixel, how far it bows. */
typedef struct M3dPanel { int layers, points; const int16_t *point; float at[3], up[2]; int bow, alive, plane; } M3dPanel;
int M3dHalls(struct M3dWorld *w, int room, uint8_t *hangs, const uint16_t *vram, uint32_t tiles2);      /* once the heights are found: rooms stamped into stone. 0: this is none */
void M3dHallBehind(struct M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2);      /* what a free pillar hides is floor (w->beside) */
void M3dHallGaps(const struct M3dWorld *w, M3dModel *m, int texture);      /* texture: the ground's */
/* The sides nobody painted, in the paint of a front of the same material (soe_maps3d_side.c): its texture, painted; then, per model, taken off the sheet one by one. */
int M3dSideTexture(M3dModel *m);
void M3dSidePaint(const struct M3dWorld *w, M3dModel *m, int texture, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const M3dColours *c);
void M3dSideBegin(void);
int M3dSide(const struct M3dWorld *w, int gx, int gy, const M3dVertex v[4]);
void M3dSideJoins(const struct M3dWorld *w);      /* in a hall: closes the net wherever two neighbours do not meet */
void M3dSideEnd(M3dModel *m, int texture);
int M3dHallFloor(const struct M3dWorld *w, int own, int first);      /* where the floor ends that goes on under the block south of it; -1: no floor */
float M3dHallTop(const struct M3dWorld *w, int i);      /* the height of what one sees of a hall's block; else of the ground */
float M3dHallCorner(const struct M3dWorld *w, const float *height, const uint8_t *only, int i, int cx, int cy);      /* a height at a corner of node i; NULL: the same */
float M3dCornerOf(const struct M3dWorld *w, const float *height, const uint8_t *only, int gx, int gy, float mine, int edges);      /* soe_maps3d_world.c */
int M3dShapePanel(int room, int *next, M3dPanel *p);
/* One flat piece of what a room's shapes say, for who sets it up elsewhere (soe_maps3d_borrow.c): its corners as x, row of the ground, height. A wall gives a
 * piece for every stretch of its foot, a peak one for every side. */
enum { kM3dSolidCorners = 32 };
typedef struct M3dSolid { int corners; float at[kM3dSolidCorners][3]; } M3dSolid;
int M3dShapeSolid(int room, int next[2], M3dSolid *p);
/* What nobody painted. 1: a raised floor's side to the north: two columns, a row, the height, the foot's height. 2: a sloping plank's side: a column,
 * a row, the height, another row, the height, how far it reaches down. 0: no more. */
int M3dShapeBack(int room, int *next, float v[6]);

/* What a room nobody described is like, by rectangles (soe_maps3d_rough.inc): walls this high; what one cannot walk on lies this far
 * below the floor it touches, or level and only so much lower; a front that stands upright on y1; the game's flat picture;
 * sky or depth between platforms, a smooth sheet that hangs this far below them, and they all lie level;
 * all level, and what is bright in it gives light; both layers level, this high. Terraces (soe_maps3d_terrace.c): the room has them, and cliffs this tall; the floor at the point
 * (x0, y0) lies this high; a painted ramp that climbs this much to the north, the east or the west,
 * or (NorthWest) from corner to corner; the room's first so many kinds of cells are
 * grass that can be cut; what has these colours is the top of a rock, as high as the cliffs; what has these
 * colours stands upright by itself, all of it with its foot in this row; pipes one walks on, round, their middle this high over the ground;
 * the part of such a thing in this rectangle has its foot in this row, and what lies between two such parts bends from one to the other.
 * the flat colour of this palette (v) on BG2 is tar; what BG1 draws here stands upright on this row (Post).
 * A giant (soe_maps3d_body.c) painted with palette x0, among rocks painted with the palettes y0 (as bits) whose plateau lies this high; a part of its body,
 * domed so high; a hollow leg, its floor this high; a slanting limb that climbs so high from its western end to its eastern one.
 * What BG1 paints in the colour v is a shadow on the ground.
 * Who is on the collision plane `colours` walks this high here, whatever rock lies over them; on a ramp only where one passes beneath it.
 * A pit so deep, of these colours: its northern wall is painted, the others stand upright too.
 * A hole dug so deep, its edges turned by 45 degrees: its northern and its southern corner. A piece of the rim of a ravine, from west to east.
 * A piece of a chasm between two floors: from its upper edge the wall falls, by so much at most; 0: it goes on level, a ledge down there.
 * A window or an opening with daylight behind it: its panes. v: how far its light reaches, 0 as usual.
 * A cuboid: the drawing of its top and, below that, its front, v rows high; below 0: people walk on it; `colours` rows from its foot: a doorway. A cutout that stands upright, its foot v above the ground.
 * A grating (soe_maps3d_boss.c) so high over the
 * water that is painted with `colours`; a round opening in the ceiling with daylight over it: the place on the floor right below.
 * A pipe on BG1 in the colours of `colours`, straight or bent: round, cut out along its outline, its lowest row v above the ground.
 * Rooms stamped into a block of stone, so deep (soe_maps3d_hall.c); where such a block shows best what its sides are made of (soe_maps3d_side.c).
 * A lamp, a display, a heater, a laser gate, while its dots are bright: its light reaches v pixels, 0 as usual; below 0: it shines upwards from the floor.
 * A lifting beam (soe_maps3d_beam.c): what is painted, down to its foot. A lake that glows as lava does (soe_maps3d_lava.c), but green.
 * A tree in the colours of `colours` (soe_maps3d_tree.c), crown and trunk, upright on y1; with v a wood, its rows so high.
 * A shine whose `colours` are not 0 is none: bubbles or white bone that the rules take for a lamp.
 * Painted sky or a painted far country: it stays as bright as it is, no lamp lights it and no shadow falls on it (its shape other lines say).
 * A window lets in a beam that goes v hundredths of a pixel into the room on each pixel down, 0 as usual; 1000 more: nothing but clear air is in it.
 * A floor that is painted lit below a window: x0 is that BG2 word (graphic and palette), y0 the same floor without the light, between the rows x1 and y1.
 * A slit in a thick wall (soe_maps3d_slit.c): the box of its niche, from the upper end of the opening down to the front edge of the sill; the opening, four
 * dots wide, is in its middle and ends above the sill, which is `colours` rows high. v: as a window's.
 * In a hall a floor that floats, a plate that stairs lead up to: nothing holds it up, and from its southern edge the floor below goes on under it, in its shadow.
 * Ground on which a fire burns all along: a wide soft warmth lies round it, v hundredths strong, 0 as 1 (soe_maps3d_lava.c).
 * One turn of a ground that repeats (soe_maps3d_endless.c): from the v-th turn to the north on the map's own north lies behind it; `colours`: how many cells wide the world is made.
 * A picture that faces the camera, not a room one walks in: all sprites lie on it as one sheet, a dot of row r so high: v - r / 2 (DrawSprites). For the whole room.
 * A level floor that mirrors, v hundredths strong (soe_maps3d_mirror.c); 0: a carpet on it, which does not. `colours` 1: BG1 has a mirror image
 * painted there: it goes, and the shade that lies on the rest of the floor lies there too.
 * A point of the way of a lift that goes up a cliff (soe_maps3d_rides.c), between the columns x0 and x1: its boards hang v high while the game has it in row y0; evenly from one point to the next.
 * `colours`: the line speaks only of cells painted with these palettes, bit 0 the first; 0: of all. */
enum { kRoughTall, kRoughDrop, kRoughLow, kRoughFace, kRoughPicture, kRoughSky, kRoughSparks, kRoughFlat,
       kRoughCliff, kRoughLevel, kRoughRamp, kRoughRampEast, kRoughRampWest, kRoughGrass, kRoughRock, kRoughThing, kRoughRampNorthWest, kRoughRampNorthEast,
       kRoughPipe, kRoughFoot, kRoughTar, kRoughPost, kRoughPlane, kRoughShade, kRoughPit, kRoughHall, kRoughSide, kRoughCut, kRoughEdge, kRoughGap, kRoughWindow, kRoughBlock, kRoughCard, kRoughGrate, kRoughWell, kRoughTube,
       kRoughGiant, kRoughShell, kRoughLeg, kRoughLimb,
       kRoughShine, kRoughBeam, kRoughAcid, kRoughTree, kRoughHeaven, kRoughLit, kRoughSlit, kRoughBall, kRoughRod, kRoughSlab, kRoughBlaze, kRoughEndless, kRoughScreen, kRoughMirror, kRoughRide };      /* soe_maps3d_body.c */
typedef struct M3dRough { uint8_t room, kind; int16_t x0, y0, x1, y1, v; uint8_t colours; } M3dRough;
const M3dRough *M3dRoughOf(int room, int *next);      /* the next line of this room after *next (start at 0), or NULL */
enum { kM3dMostObjects = 80 };       /* a room's map objects */

enum { kM3dArt, kM3dGrid, kM3dShape, kM3dBones, kM3dViews };      /* bones: the lines of the shape alone (soe_maps3d_bones.c); the room itself is painted as art */

#define kM3dCeiling 1000.0f          /* w->top of a wall inside: no light gets over it */

/* A place in the room whose graphic keeps changing and has the colours of fire or magic. */
enum { kM3dStone = 1, kM3dShining = 2, kM3dBeam = 4, kM3dHeaven = 8, kM3dMaybeHeaven = 16, kM3dHeavenOver = 32 /* BG1's dots there too */, kM3dNowhere = 64 /* the black outside a hall */, kM3dWay = 128 /* a way through a hall's wall, below its upper part */ };      /* stone of a hall's block (M3dHalls); a lamp or a display; the painted beam that is left out; painted sky, which no lamp lights and no shadow falls on; the same, but only its light blue and white dots */
enum { kM3dRaysOver = 1, kM3dRaysUnder = 2, kM3dRaysEither = 3 };
enum { kEmitFlame, kEmitLiquid, kEmitStill, kEmitWindow, kEmitSpark, kEmitPane, kEmitWell, kEmitShine, kEmitBeam };   /* still: a fire that is painted once and never moves; pane, well: a window and an opening in the ceiling a room line names */
typedef struct M3dEmitter { int id, x0, y0, x1, y1, kind, v, sill, half; } M3dEmitter;   /* room pixels, exclusive; v: of a shine or a window, its line's; sill, half: of a slit, the rows of its sill and half the width of its niche */

enum { kM3dPlainColour = 1, kM3dPlainBlack = 2, kM3dPlain = 3, kM3dBlackNode = 4, kM3dOutsideNode = 8 };      /* the whole cell is one colour, or black; the node itself is black; it has the colour of what lies outside (rooms of painted cliffs) */
typedef struct M3dWorld {
    int room, cells_w, cells_h, w, h, nodes_w, nodes_h;
    uint32_t hash;
    struct { int painted, opened, at; } why;      /* cells with another picture, and that let somebody through since the last frame; the last of them */
    uint16_t *bg1, *bg2, *collision;      /* collision: what the shape goes by. A way a script has shut in an unchanged picture is still open in it */
    uint16_t *ways;              /* per cell: what one may do there now */
    uint16_t *first;             /* and what one might in the first state of every object: the floors' heights go by it */
    uint8_t *walk;               /* per node: one can stand here, or it is a liquid */
    uint8_t *cover;              /* per node: BG1 draws here */
    float *level;                /* per node: height of the floor here, or of the floor nearest to it */
    uint8_t *ground, *over;      /* per node: what BG2 and BG1 are here (kM3dFloor ...) */
    float tallest;               /* the highest top */
    float *low, *high;           /* per node: height of BG2 and of BG1 */
    float *own[4];               /* per node: the floor of whoever is on that plane, where it is not `level` (soe_maps3d_tunnel.c); NULL: nowhere */
    float *unheld;               /* per node: the floor below a top a scene puts someone on (M3dShapeStands), for whoever is beneath it; NAN: there is none. NULL: nowhere in the room */
    float *said[2];              /* per node: what somebody said these are; NAN: nobody did */
    uint8_t *meant;              /* per node, 1 for BG1 and 2 for BG2: that entry knows better than the tile; 4: BG2 is drawn with BG1;
                                  * 8: only for that is there a cover here; 16: a shadow is painted here; 32: black lies below; 128: 16 in a room described in part */
    int *beside;                 /* per node with 4 or 16: how many nodes away the same ground lies bare */
    int halls;                   /* rooms stamped into one block of stone (soe_maps3d_hall.c) */
    float outside;               /* so high lies the black outside them (kM3dNowhere) */
    int terraces;                /* its floors lie on different heights, with cliffs between them (soe_maps3d_terrace.c) */
    int described;               /* somebody did in this room */
    int heaven;                  /* a sky is painted all over the room (kRoughHeaven): faces out of doors are that sky, as bright as they are drawn */
    int partly;                  /* no, but some of its rock */
    int faced;                   /* parts of it are 3D models (soe_maps3d_faces.c) */
    int huts;                    /* round huts, all of one drawing (docs/renderer/huts.md): */
    struct { int x, y; float ground; } hut[kM3dMaxHuts];
    uint16_t hut_word[kM3dHutCells * kM3dHutCells];     /* the drawing's cells as this room has them, */
    uint8_t hut_layer[kM3dHutCells * kM3dHutCells];     /* on which layer; 0: nowhere */
    uint8_t *pit;                /* per node: a pit with upright edges, so many pixels deep; not part of `low` */
    uint16_t *solid;             /* per node: which of its 16 dots are painted on the layer one sees there, row by row: a rock's edge has holes */
    uint8_t *pit_over;           /* per node: what BG1 paints here lies in the pit too, it is no rim */
    int pits;                    /* there are any; 2: with a painted wall in the north (kRoughPit) */
    int thick;                   /* what is raised is only so thick, and the ground goes on below it; 0: it is massive */
    int beneath;                 /* one can walk under what is raised (a line says on which plane): a lamp there shines on */
    int shade;                   /* BG1's dots of this colour are a painted shadow; 0: none */
    uint8_t *edged;              /* per node of a room whose colours say its heights: 1 a wall, 2 what stands by itself, 3 a rock's top, 4 a pipe, 6 the empty corner beside its bend, 8 a giant's hide */
    float *relief;               /* per node's upper left corner: how far a pipe or a thing is rounded there */
    uint8_t *marks;              /* per node, kM3dStone and so on, as bits */
    float *gloom;                /* per node's upper left corner, only where `wood`: how much light reaches it, 0 .. 1 */
    int wood;                    /* this room is the dark wood (M3dWood) */
    int edges;                   /* it is one */
    struct { int x, n, tall; int16_t foot[64]; } face;       /* in such a room: the columns of nodes where the largest wall shows its front, and the
                                  * row of its foot in each: what the sides nobody painted look like */
    uint8_t *tinted;             /* per node of a described room: a coloured detail, not a wall's plain stone */
    int pipes;                   /* one walks on pipes there, over what BG2 paints below them */
    uint8_t *grass;              /* per cell: grass that can be cut, and is not */
    uint8_t *changed;            /* per cell: an object of the room has other tiles here than when it was made (soe_maps3d_objects.c) */
    int slits;                   /* windows in niches of their own depth (soe_maps3d_slit.c) */
    uint8_t *rays;               /* per cell: one layer is only the light of a window there, kM3dRaysOver BG2 and kM3dRaysUnder BG1 (soe_maps3d_rays.c); kM3dRaysEither: the window itself tells which */
    uint16_t *unlit;             /* per cell: the word of BG2 without the light that is painted into it; 0: none is */
    uint8_t *roofed;             /* per cell: a cloth or a thatch hangs there, no leaves: the ground below it is worth showing */
    uint8_t *plain;              /* per node, kM3dPlain...: what its cell is, and it */
    uint8_t *backing;            /* per cell: the dot of BG1 that is only the water's colour behind a lily; 0: none. There one sees the water itself */
    uint8_t *hutted;             /* per cell, 1 BG1 and 2 BG2: that is paint of a hut, no ground */
    int *hut_bare;               /* per cell: the cell whose ground is shown there instead */
    float *top;                  /* per 4x4 of the ground (x, z): how high something stands there; what stops a ray */
    float *crown;                /* tops with air below them (a tree's crown beside its trunk): they keep the sun off, a lamp shines through beneath */
    float *top_down;             /* the same without the ledges: what stops light that falls southward from a higher place */
    float *near_top;             /* per cell: the highest top within 16 pixels of anywhere in it */
    int news, waited;            /* a graphic was seen to move since the last measuring; frames since then */
    uint8_t *moving;             /* per cell: kM3dStirs or more when its graphic changed since the room was entered */
    int shift_x, shift_y;        /* BG1 scrolls ahead of BG2 by this much now: a canopy nearer than the ground */
    int far_x, far_y;            /* BG2 is a painted view far behind the room, and scrolls by itself: this much ahead of it */
    int soon[4];                 /* what may come into the picture soon, x0 y0 x1 y1: what a script changes beyond it waits */
    int bands;                   /* the room changes its scroll down the screen (drifting clouds, fixed peaks, drifting mist): */
    struct { int y, shift[2]; } band[kM3dMaxBands];   /* from this row of the room on, BG1 and BG2 are this far ahead */
    uint8_t wet[128];            /* the colours of this room's water: what tells it from the shore in one tile (M3dWet) */
    const M3dTile **tile1, **tile2;   /* per cell: what is known of BG1's and BG2's graphic, or NULL */
    uint8_t *says[2];            /* per cell: what BG2's and BG1's graphic is (M3dSays), for naming parts too */
    uint8_t *hung;               /* per cell: 1, BG1's graphic is canopy; 2, BG2's (M3dHangs). For naming parts; the shape goes by tile1 and tile2 */
    int again;                   /* measured before in this visit */
    int storeys;                 /* lines say how high its storeys lie: its gaps are the shafts between them (M3dLevels) */
    int turned;                  /* an endless ground whose north is its south again: what is described there is not there (M3dEndlessTurned) */
    int map_w;                   /* the map's own width in cells: an endless ground is wider (cells_w), and whoever counts in the map's cells means this one */
    uint8_t shown[kM3dMostObjects];      /* the state each object of the room was shown in when the cells above were read (soe_maps3d_objects.c) */
    int apart;                   /* BG1 has a scroll of its own in this room: its cells do not lie over BG2's */
    int veil;                    /* BG1 is darkness over the picture, nothing of it is in the room */
    int outdoors, sunny;         /* no ceiling over it; and the picture is not one of the night */
    M3dEmitter emitter[kM3dMaxEmitters];
    int emitters;
    float drawn;                 /* how bright the room is drawn, 0 to 1, without the black round it */
    int black;                   /* the dot most of the black round the room is painted with */
    float south;                 /* 0 to 1: how much stands at the room's southern border, 0 where it is black */
    int west, east, north;       /* the nodes between which the map is painted: some leave a column or a row empty at their edge */
    int view;                    /* kM3dArt, or what each surface is taken for: as lines over the art, or filled */
    int flat;                    /* seen from straight above, as the game draws it: nothing unpainted may show */
    int shadows;                 /* the light throws its own: painted ones are left out */
    int smoke;                   /* fires smoke by themselves (soe_maps3d_smoke.c): the smoke painted on a cold one goes */
    int tar;                     /* the dot that is tar in this room: black, thick and still; 0: none */
    int water, had_water;        /* known water moves and mirrors (soe_maps3d_water.c); as it was when measured */
    int x, y, view_w, view_h;    /* the piece of the room the model covers now */
    unsigned measured, built;    /* counts the measurings; the one the model was built from, and for which place */
    int built_x, built_y, built_flat, built_nodes;
    int nodes;                   /* every node of the ground has an edge of its own, for the bones; else level ground is in long pieces */
} M3dWorld;

int M3dMoves(uint32_t tiles, uint16_t word);     /* this graphic was seen to change: 0, kM3dStirs or more */
int M3dSunken(const M3dWorld *w, int cell);      /* BG1 lies under this cell's water */
/* soe_maps3d_rays.c: where the light of a window is painted (after the windows are found); the grid without what is painted lit, each time it was read. */
void M3dRaysFind(M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2);
void M3dRaysOut(M3dWorld *w);
int M3dRayAt(const M3dWorld *w, int x, int y);      /* which layer is only light at this dot, kM3dRaysOver or kM3dRaysUnder; 0: neither, or one sees the glass itself there */
int M3dRayBeside(const M3dWorld *w, const uint16_t *vram, uint32_t tiles2, int x, int y);      /* what BG2 has beside the light there: behind something on BG1 it goes on */
/* soe_maps3d_light.c. Round a window whose light one layer adds to the other: 1 this dot lies on the glass itself, 0 on the wall or the floor, -1 no such window near
 * was looked at yet. `over`: BG2 is the light. The count goes up with every look. */
int M3dGlassAt(const M3dWorld *w, int x, int y, int *over);
/* soe_maps3d_slit.c: how far behind the wall's face a dot of a slit's niche lies, 0 beside it; a piece of wall with niches, `foot` its row on the ground. */
float M3dSlitDepth(const M3dWorld *w, float x, float row);
void M3dSlitFace(const M3dWorld *w, M3dModel *m, int x0, int y0, int x1, int y1, float foot);
unsigned M3dGlassLooks(void);
/* soe_maps3d_rod.c: what hangs or stands free and is round, as light meets it. Rods have round ends; one without a length is a ball. How much of a ray passes them
 * (`of`: only these, NULL: all), and how much of the light from everywhere they keep from a surface that looks towards n. */
enum { kM3dMaxRods = 192 };
typedef struct M3dRods { int n; uint8_t rod[kM3dMaxRods]; } M3dRods;
void M3dRodsForget(void);
void M3dRodAdd(float x0, float y0, float z0, float x1, float y1, float z1, float r);
int M3dRodsAny(void);
int M3dRodsTouch(float x, float y, float z);      /* this place is the surface of one */
void M3dRodsBetween(float px, float py, float pz, float qx, float qy, float qz, float wide, M3dRods *out);      /* those less than `wide` off the way from p to q */
float M3dRodsClear(const M3dRods *of, float px, float py, float pz, float dx, float dy, float dz, float far);
float M3dRodsHang(float px, float py, float pz, float nx, float ny, float nz);

/* Reads the room; 0 when WRAM holds none. Shapes are measured again when the grid or the set of moving graphics changed. */
const M3dRough *M3dEndlessOf(int room);      /* the ground without an end in this room, or NULL */
int M3dEndlessTurned(const M3dRough *l, const uint8_t *ram);      /* 1: the shapes the map has north of the turns are not there now */
int M3dEndlessCell(const M3dRough *l, const uint8_t *ram, int cw, int ch, int x, int y);
int M3dEndlessShift(const M3dRough *l, const uint8_t *ram, int middle_x, int middle_y);
int M3dEndlessNear(int at, int middle, int turn);
enum { kM3dMostPlaces = 9 };
int M3dEndlessPlaces(const M3dRough *l, const M3dWorld *w, int x0, int y0, int x1, int y1, int at[kM3dMostPlaces][2]);      /* how many copies of what is described there the world has, and how far each is moved; one, not moved, where the ground ends */

int M3dWorldUpdate(M3dWorld *w, int room, const uint8_t *wram, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2,
                   const uint16_t *cgram, int shift_x, int shift_y);
/* The model of the piece around the screen. */
int M3dWorldModel(M3dWorld *w, M3dModel *m, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const M3dColours *c,
                  int x0, int y0, int x1, int y1);
/* This frame's tiles and colours on it, where the picture shows them (after M3dLookAt). */
void M3dWorldPaint(M3dWorld *w, M3dModel *m, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const M3dColours *c);
void M3dWorldDump(const M3dWorld *w, const char *file);      /* all heights and classes, for tools/renderer */
/* soe_maps3d_class.c: the floors' heights (after walk); what BG2 is; what BG1 is (after the heights); a class's colour. */
int M3dFlightRail(struct M3dWorld *w, int node);
void M3dLevels(M3dWorld *w, int room);
/* soe_maps3d_terrace.c: how tall this room's cliffs are, 0: it has no terraces; its kinds of grass; the floors' heights instead of M3dLevels;
 * the walls between them; the grass on them. */
float M3dCliffs(int room);
int M3dGrassKinds(int room);
int M3dTerraces(M3dWorld *w, int room, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint16_t *cgram, uint8_t *leaves);
int M3dBehindRim(const M3dWorld *w, int node);
void M3dTunnels(M3dWorld *w);

/* soe_maps3d_objects.c: which cells a door, a bridge, a wall that broke have changed since the room's first state; is a node of them open now; and what no longer stands there. */
enum { kM3dOther = 1, kM3dLooks = 2 };
void M3dChanged(const uint8_t *wram, int cells_w, int cells_h, uint8_t *changed, uint16_t *first);
void M3dShown(const uint8_t *wram, uint8_t shown[kM3dMostObjects]);
void M3dShutToo(const M3dWorld *w, uint8_t *news);
int M3dBareCell(const struct M3dWorld *w, int cell);      /* soe_maps3d_bare.c: something is hidden here, and the cell has other tiles for that */
int M3dBareUp(const struct M3dWorld *w, int node);        /* and the ground there is a path or a rock's top lifted off the net */
int M3dBareOff(const struct M3dWorld *w, int part);       /* kM3dWidget or kM3dAdorns: such things are hidden in this room */
int M3dBareFace(const struct M3dWorld *w, float x, float row);      /* a hidden thing's face is seen there */
void M3dBareShut(M3dWorld *w);       /* round what finds the floors' heights: they stay as they are with the thing, and where it stood it is as high as beside it */
void M3dBareOpen(M3dWorld *w);
int M3dBareLine(const M3dRough *line);      /* a room's line that speaks of a hidden thing */
void M3dBareShape(M3dWorld *w);      /* what a shape says of the thing (a porch above the water) gives way to what it says of the ground beside it */
void M3dBareChanged(const uint8_t *wram, int cells, uint8_t *changed, uint16_t *first);      /* soe_maps3d_bare.c: a thing that is hidden counts as such an object */
int M3dCleared(const M3dWorld *w, int node);
void M3dClearShape(M3dWorld *w);
void M3dClearCover(M3dWorld *w, uint8_t *hangs);      /* soe_maps3d_tunnel.c: each plane's own floor where people pass over and under each other; the last thing measured */
int M3dTerraceWalls(M3dWorld *w, float tall, const uint8_t *leaves);
void M3dPosts(M3dWorld *w, int room, uint8_t *hangs);
void M3dTerraceRims(M3dWorld *w, const uint8_t *leaves);
/* What a room's colours say (lines with `colours`): per node what BG2 paints, and in the high half what one sees: one of these. 0: no such lines. */
enum { kPaintWall, kPaintGround, kPaintRock, kPaintThing, kPaintPipe };
int M3dPaints(M3dWorld *w, int room, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint16_t *cgram, uint8_t *paint);
void M3dPaintLevels(M3dWorld *w, int room, uint8_t *paint);      /* the floors' heights, instead of M3dTerraces */
void M3dPaintSheets(M3dWorld *w, int room, const uint8_t *paint, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint16_t *cgram);      /* the heights of both layers, at the end */
/* The dark wood: round trunks, and undergrowth with volume (soe_maps3d_wood.c). */
void M3dWood(M3dWorld *w, const uint16_t *vram, uint32_t tiles2, const uint16_t *cgram);
/* The grating over the water (soe_maps3d_boss.c). */
void M3dBoss(M3dWorld *w, int room, const uint16_t *vram, uint32_t tiles1, uint8_t *hangs);
void M3dGrassBumps(M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint16_t *cgram);
void M3dClassify(M3dWorld *w, const uint8_t *liquid, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint16_t *cgram);
int M3dGiant(M3dWorld *w, int room, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint16_t *cgram, uint8_t *hangs);      /* soe_maps3d_body.c */
float M3dDug(const M3dWorld *w, int gx, int gy, int x, int y);
void M3dGaps(M3dWorld *w, int room, uint8_t *hangs);
void M3dRavine(M3dWorld *w, int room, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, uint8_t *hangs);
void M3dClassifyCover(M3dWorld *w, const uint8_t *hangs);
void M3dRims(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint16_t *cgram, uint8_t *rim);
/* Blocked ground that BG2 paints as floor: something of BG1 stands on it, and no wall. It gets the level of the floor it belongs to. */
void M3dLaid(M3dWorld *w, const uint8_t *rim, uint8_t *laid);
void M3dPieces(M3dWorld *w, uint8_t *hangs, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, int rims);      /* BG1's heights, drawing by drawing; rims: BG1's flat patches and a path's ragged edge lie level */
uint32_t M3dSurfaceColour(int surface);
/* While a room is measured its graphics stand still and are asked for millions of times: then they lie here dot by dot, for both layers. */
typedef struct M3dDots { const uint16_t *vram; uint32_t tiles[2]; uint8_t dot[2][0x400 * 64]; } M3dDots;
extern M3dDots g_m3d_dots;       /* vram NULL: nobody measures */
/* The CGRAM index each layer has at a room pixel. */
static inline int M3dWorldDot(const uint16_t *vram, uint32_t tiles, uint16_t word, int x, int y)
{
    x = word & 0x4000 ? 15 - (x & 15) : x & 15;
    y = word & 0x8000 ? 15 - (y & 15) : y & 15;
    const uint32_t c = (word + (uint32_t)(y >> 3) * 16 + (uint32_t)(x >> 3)) & 0x3FF, a = tiles + c * 16 + (uint32_t)(y & 7);
    if (vram == g_m3d_dots.vram && (tiles == g_m3d_dots.tiles[0] || tiles == g_m3d_dots.tiles[1])) {
        const int is = g_m3d_dots.dot[tiles != g_m3d_dots.tiles[0]][c * 64 + (uint32_t)(y & 7) * 8 + (uint32_t)(x & 7)];
        return is ? (word >> 10 & 7) * 16 + is : 0;
    }
    const uint32_t lo = vram[a & 0x7FFF], hi = vram[(a + 8) & 0x7FFF];
    const int bit = 7 - (x & 7);
    const int dot = (int)((lo >> bit & 1) | (lo >> (bit + 8) & 1) << 1 | (hi >> bit & 1) << 2 | (hi >> (bit + 8) & 1) << 3);
    return dot ? (word >> 10 & 7) * 16 + dot : 0;
}
/* Is this cell of BG1 or BG2 mostly leaves? */
int M3dLeafy(const uint16_t *vram, uint32_t tiles, uint16_t word, const uint16_t *cgram);
/* The floor's height at a map pixel (the row the game says someone stands on). */
static inline float M3dWorldLevel(const M3dWorld *w, int x, int row)
{
    return x < 0 || row < 0 || x >= w->w || row >= w->h || !w->level ? 0 : w->level[(row / kM3dNode) * w->nodes_w + x / kM3dNode];
}
/* The same for a character: the plane it is on says whether it walks over a rock or through the tunnel below. */
float M3dWorldLevelOn(const M3dWorld *w, int x, int row, int plane);
/* The game lets someone stand at a map pixel. */
int M3dWorldStands(const M3dWorld *w, int x, int row);
/* A height per ground point (top or top_down) at (x, z); 0 on open ground and outside the room. */
static inline float M3dWorldAt(const M3dWorld *w, const float *top, float x, float z)
{
    if (x < 0 || z < 0) return 0;
    const int gx = (int)x / kM3dNode, gz = (int)z / kM3dNode;
    return gx < w->nodes_w && gz < w->nodes_h ? top[gz * w->nodes_w + gx] : 0;
}
/* Someone described what is painted at this map pixel as shining by itself. */
static inline int M3dWorldShines(const M3dWorld *w, float x, float row)
{
    if (x < 0 || row < 0 || (int)x >= w->w || (int)row >= w->h) return 0;
    const int c = ((int)row >> 4) * w->cells_w + ((int)x >> 4);
    if (w->tile1[c] && w->tile1[c]->shines) return 1;
    /* Not lava under a pipe. */
    return w->tile2[c] && w->tile2[c]->shines && !(w->edges && w->cover[(int)row / kM3dNode * w->nodes_w + (int)x / kM3dNode]);
}
static inline int M3dWorldMark(const M3dWorld *w, float x, float row, int mark)
{
    int gx = (int)floorf(x / kM3dNode), gy = (int)floorf(row / kM3dNode);
    /* Past the border the room goes on mirrored: what is sky here is sky there. */
    if (mark >= kM3dHeaven) gx = gx < 0 ? -1 - gx : gx >= w->nodes_w ? 2 * w->nodes_w - 1 - gx : gx, gy = gy < 0 ? -1 - gy : gy >= w->nodes_h ? 2 * w->nodes_h - 1 - gy : gy;
    return gx >= 0 && gy >= 0 && gx < w->nodes_w && gy < w->nodes_h && w->marks[gy * w->nodes_w + gx] & mark;
}
/* The black outside a hall, or the outer face of a wall beside it (soe_maps3d_hall.c, Nowhere). */
static inline int M3dWorldOutside(const M3dWorld *w, float x, float z)
{
    return w->halls && (M3dWorldMark(w, x - 1, z - w->outside + 1, kM3dNowhere) || M3dWorldMark(w, x + 1, z - w->outside + 1, kM3dNowhere));
}
/* A dot of the shade the game paints (w->shade); its first and last two rows and columns have the two colours before it. */
static inline int M3dWorldShade(const M3dWorld *w, int dot) { return w->shade && dot <= w->shade && dot >= w->shade - 2; }
static inline float M3dWorldTop(const M3dWorld *w, float x, float z) { return M3dWorldAt(w, w->top, x, z); }

#endif
