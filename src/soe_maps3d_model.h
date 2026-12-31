/*
 * 3D maps, inside (docs/renderer/README.md): the room taken apart (soe_maps3d_scene.c), its shape
 * (soe_maps3d_interior.c, soe_maps3d_outdoor.c) and the drawing (soe_maps3d_raster.c).
 *
 * World units are map pixels: x east, y up, z south. The game draws a point (x, y, z) at map pixel (x, z - y), and that is
 * also every surface's texture coordinate: a shape needs no texture map of its own, and drawn through the game's own
 * projection it gives the game's picture back.
 */
#ifndef SOE_MAPS3D_MODEL_H
#define SOE_MAPS3D_MODEL_H

#include <stddef.h>
#include <stdint.h>

enum { kM3dMaxCells = 32, kM3dMaxParts = 48, kM3dMaxMeshes = kM3dMaxParts + 4 };

/* mask: the surround (indoors) or the leaves on top (outdoors); light: BG1 that BG2 covers and colour math adds (a
 * window's glow); flat: lies on walkable floor; standing: blocks the way. */
typedef enum { kPartMask, kPartLight, kPartFlat, kPartStanding } M3dPartKind;

typedef struct M3dPart {
    M3dPartKind kind;
    uint32_t graphic;            /* hash of its first cell's tile graphic: the same in every room */
    int x0, y0, x1, y1;          /* drawn pixels, inclusive */
} M3dPart;

/* What a shape is built from. Colours appear only as CGRAM indexes, so a fade cannot change a shape. */
typedef struct M3dScene {
    int cells_w, cells_h, w, h;
    uint16_t bg1[kM3dMaxCells * kM3dMaxCells], bg2[kM3dMaxCells * kM3dMaxCells], collision[kM3dMaxCells * kM3dMaxCells];
    uint8_t part_of[kM3dMaxCells * kM3dMaxCells];   /* part + 1, or 0 */
    M3dPart part[kM3dMaxParts];
    int parts;
    uint8_t *dots1, *dots2;      /* CGRAM index per pixel, 0 where nothing is drawn */
} M3dScene;

/* Where a texture's pixel comes from: a pixel of one of the three live pictures of the room, or nothing. */
enum { kM3dBg1, kM3dBg2, kM3dClean, kM3dPictures };

typedef struct M3dTexture {
    int x, y, w, h;              /* the piece of the room it covers */
    int32_t *source;             /* picture * room size + pixel, or -1 */
    uint32_t *argb;
} M3dTexture;

/* What a dot of a texture, and of the finished picture, does to someone behind it: its alpha. Ground: the
 * game never draws it over anybody, and its height is a guess; only what is far nearer hides. Thing: a body whose shape is known; what is nearer
 * hides. Front: a body painted with what the game draws over everybody, so nobody is ever shown before it whom its shape hides. Roof: the game draws it over everybody. Day: a thing out of doors, seen from a hall, which no lamp there lights.
 * Small: a thing of a few dots, a blossom: it has no flanks to speak of and takes the light as the ground does. Crown and leaf: canopy, as a body and as a roof; it is so tall that it slides over whoever
 * stands beside it, so it hides nobody the game shows. Magic: it shines by itself, no light falls on it, and it has a halo. */
enum { kM3dIsGround = 0xFF, kM3dIsThing = 0xFE, kM3dIsFront = 0xFD, kM3dIsRoof = 0xFC, kM3dIsDay = 0xFB, kM3dIsSmall = 0xFA, kM3dIsCrown = 0xF9, kM3dIsLeaf = 0xF8, kM3dIsMagic = 0xF7 };
static inline uint32_t M3dAs(uint32_t argb, int is) { return argb ? (argb & 0xFFFFFFu) | (uint32_t)is << 24 : 0; }

/* Not of the room's sheets: what the map says of the place where it is painted (water, sand, nothing at all) is not true of it. */
static inline int M3dIsBody(uint32_t dot) { return dot >> 24 == kM3dIsThing || dot >> 24 == kM3dIsFront || dot >> 24 == kM3dIsDay || dot >> 24 == kM3dIsSmall || dot >> 24 == kM3dIsCrown || dot >> 24 == kM3dIsMagic; }

typedef struct M3dVertex { float x, y, z, u, v, light; } M3dVertex;
typedef struct M3dMesh { int texture, first, count, one_sided, lit; } M3dMesh;      /* lit: its corners' light counts in every room, not only where the whole model's does */
enum { kM3dFills = 2 };         /* for one_sided: seen from both sides, but only where nothing else was drawn; such a mesh comes last */

/* What a triangle is part of, for whoever judges a room's shape (docs/renderer/bones.md): nobody said; the room itself, its floors, walls and rock; what only
 * adorns it (a flower, a hide on the floor); what stands in it and is in the way (a gourd, a hut, a table); what hangs over our heads; the floor put in for one
 * that is hidden, a grey plug or, kM3dLaid, plain paint; and, only while it is built, a body whose place on the map decides between the two in the middle (M3dLoose). */
enum { kM3dUnsaid, kM3dBone, kM3dAdorns, kM3dWidget, kM3dRoofs, kM3dPlug, kM3dLaid, kM3dPartKinds };
enum { kM3dPlugColour = 0x4A4F5C };

typedef struct M3dModel {
    M3dVertex *vertex;           /* three per triangle */
    int vertices, capacity, failed;
    uint8_t *part;               /* per triangle: kM3dBone ... */
    uint8_t now;                 /* what the next ones are; a new mesh starts at kM3dUnsaid */
    int plain;                   /* the texture with the floor's paint as it is with nothing on it, + 1; 0: none, a hidden rug leaves a grey plug */
    int named, named_meshes;     /* that many vertices and meshes have a part, the rest is floor put in; 0: the model is new */
    unsigned hidden, glass;      /* kinds that are not drawn, and those one looks through, as bits */
    const uint32_t *tone;        /* per triangle a colour over its paint, how strong in the high byte; NULL: nobody wants one (soe_maps3d_parts.c) */
    M3dMesh mesh[kM3dMaxMeshes];
    M3dTexture texture[kM3dMaxMeshes];
    int meshes, textures;
} M3dModel;

/* Room size in pixels to a pointer index. */
static inline size_t M3dPixels(const M3dScene *s) { return (size_t)s->w * (size_t)s->h; }

/* ---- soe_maps3d_scene.c ---- */

/* The room in WRAM ($7F grid and stamps) and VRAM (tiles). 0 when it is none this can hold. */
int M3dReadRoom(M3dScene *s, const uint8_t *wram);
/* Decodes both layers' tiles: every frame, they animate. */
void M3dReadDots(M3dScene *s, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2);
/* Splits BG1 into parts. After M3dReadDots. */
void M3dFindParts(M3dScene *s, const uint16_t *vram, uint32_t tiles1);
int M3dHasDot(const M3dScene *s, int part, int x, int y);
/* The CGRAM index the room shows at a pixel with its furniture carried out. */
int M3dCleanDot(const M3dScene *s, int x, int y);
int M3dPartGone(const M3dScene *s, int x, int y);   /* the pixel's BG1 belongs to furniture */
int M3dOpen(const M3dScene *s, int x, int y);       /* the Boy can stand here */
/* The colours of a frame: BG1, BG2 and the room without furniture, colour math done. */
typedef struct M3dColours { uint16_t cgram[128]; const uint8_t *brightness; uint8_t cgadsub, sub; } M3dColours;
/* The colour math the rooms use: a layer of the sub screen (bit) is added onto BG2 where BG2 covers it. */
int M3dGlows(const M3dColours *c, int layer);
uint16_t M3dThrough(const M3dColours *c, int layer, uint16_t top, uint16_t under, int bit);
uint16_t M3dAdd(uint16_t a, uint16_t b, int half);
void M3dPaint(const M3dScene *s, const M3dColours *c, uint32_t *pictures);
void M3dFreeScene(M3dScene *s);

/* ---- soe_maps3d_raster.c: a model's memory and the drawing ---- */

void M3dFreeModel(M3dModel *m);
int M3dAddTexture(M3dModel *m, int x, int y, int w, int h);   /* index, every pixel empty; -1 without memory */
int M3dAddPainted(M3dModel *m, int x, int y, int w, int h);   /* the same without `source`: whoever adds it paints it, and M3dRefreshTextures leaves it alone */
void M3dBeginMesh(M3dModel *m, int texture, int one_sided);
void M3dTriangle(M3dModel *m, M3dVertex a, M3dVertex b, M3dVertex c);
void M3dQuad(M3dModel *m, M3dVertex a, M3dVertex b, M3dVertex c, M3dVertex d);
void M3dRefreshTextures(M3dModel *m, const uint32_t *pictures);

/* The game's framing with depth: a fixed 45 degree camera whose picture is stretched so ground and height keep their full
 * size. distance in map pixels; 0 is the game's own projection. level: the floor that is seen at the picture's own size.
 * mirrors: sees what stands on the floor at height `under` upside down, as if it hung below it, and nothing else (soe_maps3d_mirror.c). */
typedef struct M3dCamera { float x, z, distance, scale, half_w, half_h, level; int mirrors; float under; } M3dCamera;
void M3dProject(const M3dCamera *c, float x, float y, float z, float *sx, float *sy, float *depth);
/* Runs work(0..bands-1) on this thread and up to seven helpers; back when all are done. */
typedef void M3dBand(int band, int bands, void *data);
enum { kM3dBands = 32 };        /* how many, whatever the machine */
void M3dParallel(M3dBand *work, void *data);
/* A picture of w x h dots in three steps, so that only what one sees has to be painted: where the model's points lie; which 16x16 cells of the room a sheet shows
 * there (set to 1; more than one sees, never less); the drawing, over `back` where the model has nothing. */
int M3dLookAt(const M3dModel *m, const M3dCamera *c, int w, int h);
void M3dSeen(int texture, uint8_t *cell, int cells_w, int cells_h);
void M3dDraw(int lit, uint32_t back, uint32_t *out, float *depth);
void M3dDrawRows(int lit, uint32_t back, uint32_t *out, float *depth, int from, int to);      /* only these rows of it; the others stay as they are */
/* Left and right of the room, `wide` pixels of map, a wide picture goes over into black: upright, where the 2D picture has its black bars. */
void M3dBars(const M3dCamera *c, float wide, uint32_t *px, int w, int h);

/* ---- shapes ---- */

struct M3dProfile;
/* The profile of a room, or NULL. */
const struct M3dProfile *M3dProfileOf(int room);
/* Builds the room's model; 0 when the room does not look as its profile says (then it stays 2D). */
int M3dBuild(M3dModel *m, const M3dScene *s, const struct M3dProfile *p);
int M3dBuildInterior(M3dModel *m, const M3dScene *s, const struct M3dProfile *p);
int M3dBuildOutdoor(M3dModel *m, const M3dScene *s, const struct M3dProfile *p);

/* What a picture cannot say about its own shape, keyed by tile graphic (hash). */
typedef struct M3dShape {
    uint32_t graphic;
    float squash;                /* how flat the artist drew its circles: ellipse height / width */
    int flat_top;                /* a surface you look down on (a table), not a dome that closes (a gourd) */
} M3dShape;
const M3dShape *M3dShapeOf(uint32_t graphic);

typedef struct M3dProfile {
    int room, outdoor;
    uint8_t cells_w, cells_h;
    /* Bits 0..15 of one BG palette, as CGRAM row and colour mask. */
    struct { uint8_t row; uint16_t colours; } ground, wall;   /* outdoors the path; indoors the floor and the wall */
    int door0, door1;            /* indoors: pixel columns of the doorway, open to the front */
    struct { float bank, over, beyond; } rise;                /* outdoors: ground nobody walks on */
    struct { float height, rise; } canopy;
    struct { uint32_t graphic; float x, base, radius, squash; } building;   /* the round hut: where it stands */
} M3dProfile;

static inline float M3dClamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
/* The library's own ask for more (a sign of zero, no number at all) and are a call each on some processors: too much for every dot. */
static inline float M3dLeast(float a, float b) { return a < b ? a : b; }
static inline float M3dMost(float a, float b) { return a > b ? a : b; }
static inline int M3dFloor(float v) { const int i = (int)v; return i - (v < (float)i); }
static inline int M3dCeil(float v) { const int i = (int)v; return i + (v > (float)i); }
static inline float M3dSmoothstep(float t) { t = M3dClamp(t, 0, 1); return t * t * (3 - 2 * t); }

/* Names a 16x16 graphic without its palette, flips or slot (soe_maps3d_scene.c). */
uint32_t M3dGraphicHash(const uint16_t *vram, uint32_t tiles, uint16_t word);
int M3dOpen(const M3dScene *s, int x, int y);

/* ---- the round hut (soe_maps3d_outdoor.c, docs/renderer/huts.md) ---- */

/* One drawing, 9 x 9 cells, stands in several rooms: one body for all of them. */
enum { kM3dHutCells = 9, kM3dHutSize = kM3dHutCells * 16, kM3dHutTexture = kM3dHutSize + 16 /* a dark column beside it */, kM3dMaxHuts = 16 };
/* The cell of the drawing (row * 9 + column) a tile is, or -1; mirrored: also when it is flipped otherwise. */
int M3dHutCell(uint32_t graphic, uint16_t word, int mirrored);
/* Its body. The drawing's upper left corner is (x, y) in the room and (u, v) in the texture; ground: the height it stands on.
 * dark_u: a dark column of the texture, or -1 where the light of the vertices counts. */
void M3dHut(M3dModel *m, int texture, float x, float y, float ground, float u, float v, float dark_u);
/* The hut's top over a point of the ground, 0 beside it. */
float M3dHutTop(float x, float y, float ground, float at_x, float at_z);
int M3dHutNear(float x, float y, float at_x, float at_z);   /* this ground is under its wall or right beside it */

#endif
