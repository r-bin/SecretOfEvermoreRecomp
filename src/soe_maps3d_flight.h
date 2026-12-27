/*
 * 3D maps, the flights (docs/renderer/flight.md): the Mode 7 world as a landscape one flies over.
 *
 *   land    soe_maps3d_land.c    the game's map of 128x128 tiles becomes heights, kinds of ground and light, once a flight
 *   marks   soe_maps3d_marks.c   what stands on it: walls, towers, temples, the arena, the great bug, fire pits
 *   sky     soe_maps3d_sky.c     the game's sky and its haze, smooth, at any width
 *   fire    soe_maps3d_fire.c    flames and smoke: the crater, and the pits that say where one can land
 *   ground  soe_maps3d_ground.c  the colour of every dot: the map in today's palette, lit; water
 *   craft   soe_maps3d_craft.c   the flying machines: their drawing on a body, with a shadow
 *   flight  soe_maps3d_flight.c  the camera (measured from the game's own registers and tables) and the mesh
 *
 * World units are dots of the map: x east, z south, both going round at 1024, and up. The game's camera flies 30 to 48 of them
 * high, so nothing on the ground is taller than that.
 */
#ifndef SOE_MAPS3D_FLIGHT_H
#define SOE_MAPS3D_FLIGHT_H

#include <stddef.h>
#include <stdint.h>

enum { kLandSize = 1024, kLandMask = kLandSize - 1, kLandDots = kLandSize * kLandSize, kLandTiles = 128 };

typedef enum { kLandGround, kLandWood, kLandSea, kLandLake, kLandCliff, kLandRock, kLandStone, kLandTar, kLandLava, kLandKinds } M3dLandKind;

/* One flat face of something that stands on the land. */
typedef enum { kFacePaint /* one colour */, kFaceTop /* what the map shows from above */, kFaceBrick, kFaceGlow } M3dFaceLook;
typedef struct M3dFace { float n[3]; uint8_t colour, look, shade; } M3dFace;       /* colour: CGRAM; shade: 128 is the colour itself */
typedef struct M3dMarkDot { float x, up, z; } M3dMarkDot;
typedef struct M3dMarkTriangle { uint16_t dot[3], face; } M3dMarkTriangle;
/* A thing with a box round it, so that far and hidden ones cost nothing. */
typedef struct M3dMark { float x, z, reach, top, until; int first, count, dots, dot_count; } M3dMark;     /* until: not drawn from further away */

typedef struct M3dFire { float x, up, z, size; int lava; } M3dFire;

enum { kMaxMarks = 640, kMaxFires = 24 };

typedef struct M3dLand {
    uint32_t built;                 /* which map it is made of; 0: none yet */
    uint8_t tile[kLandTiles * kLandTiles];
    uint8_t *dot;                   /* CGRAM index */
    uint8_t *kind;
    float *up;                      /* the ground's height */
    float *solid;                   /* with everything that stands on it: for shadows */
    uint8_t *sun, *open;            /* how much of the sun, and of the sky, gets there */
    uint8_t *shore;                 /* on water: how far the land is, in quarter dots */
    float *corner[4];               /* `up` between the dots, the mean of 1, 2, 4 and 8 of them each way: the mesh's corners */
    uint8_t rises[(kLandSize / 32) * (kLandSize / 32)];     /* per 32x32 dots: there is land */
    float top;                      /* the highest ground */
    M3dMark mark[kMaxMarks];
    int marks;
    M3dMarkDot *mark_dot; int mark_dots, mark_dot_room;
    M3dMarkTriangle *mark_triangle; int mark_triangles, mark_triangle_room;
    M3dFace *face; int faces, face_room;
    M3dFire fire[kMaxFires]; int fires;
} M3dLand;

/* Builds it anew when the map in VRAM is another one. 0 without memory. */
int M3dLandOf(M3dLand *l, const uint16_t *vram);
float M3dLandUp(const float *field, float x, float z);      /* between dots; the world goes round */
static inline int M3dLandAt(int x, int z) { return (z & kLandMask) * kLandSize + (x & kLandMask); }
void M3dLandMarks(M3dLand *l);                              /* soe_maps3d_marks.c: adds what stands there; before the light */

/* Towards the sun: north-west and well up, as the map is painted. */
extern const float kM3dLandSun[3];

/* ---- the picture ---- */

enum { kFlightLines = 224, kFlightWide = 256, kSkyWide = 512, kSkyLines = 256, kHaze = 32, kMists = 256 };

/* What the engine steers by. While it turns or climbs the picture on screen is one field behind these values: those of the last field are
 * given too, and the matrix the PPU was left with says which it was. */
typedef struct M3dDials { int heading, step, line, roll, sky; } M3dDials;
M3dDials M3dReadDials(const uint8_t *wram);

/* What the game has for one field. Everything is read, nothing kept. */
typedef struct M3dFlightView {
    M3dDials dials[2];
    int split;                      /* sky above, ground below; else the world straight from above */
    const uint16_t *vram, *cgram, *oam;
    const uint8_t *high;            /* the high table of OAM */
    int obsel, level;               /* brightness 0..15 */
    int matrix[8];                  /* the Mode 7 registers: A B C D, centre x y, scroll h v */
    unsigned number;                /* of the field: for what moves by itself */
    int depth;                      /* 0: the bare plane of the game, to check the camera with */
} M3dFlightView;

/* Draws wide*scale x 224*scale dots, wide >= 256 dots of the game. 0: no memory. */
int M3dFlightDraw(const M3dFlightView *v, uint32_t *out, int wide, int scale);

/* ---- between its files ---- */

/* Where the picture is seen from, in dots of the picture (w x h). A point p is seen at c + f * (q.right, q.down) / q.ahead, q = p - eye. */
typedef struct M3dEye {
    float x, up, z, right[3], down[3], ahead[3];
    float cx, cy, f;
    float relief;                   /* what heights are multiplied by */
    float bend, brim;               /* the ground sinks by bend * distance^4 and ends at brim: the game's horizon is near */
    float dip, tilt;                /* how far below the level the horizon is seen (tangent), and its slope across the picture */
    int sky_line;                   /* which line of the picture of clouds the horizon hides first */
    int split, w, h, scale, side;   /* side: how many of the game's dots are added left and right */
} M3dEye;
typedef struct M3dColour { float b, g, r; } M3dColour;

typedef struct M3dShot {
    const M3dFlightView *view;
    M3dEye eye;
    const M3dLand *land;
    uint32_t *out;
    float *near;                    /* per dot 1 / distance along `ahead`; 0: nothing but sea or sky */
    uint16_t *face;                 /* per dot 0: land, else a face of the marks + 1 */
    float time, fade;               /* seconds; the game's brightness, 0..1 */
    M3dColour mist[kMists + 1];     /* what the air adds, over 1 / distance: [kMists] is right here, [0] the horizon */
    float mist_from;                /* 1 / distance of [0] */
    M3dColour haze[kHaze], glow[kHaze];     /* the game's lines above and below the horizon */
    struct { float x, z, along[2], size, reach, dark; int above, wide; } cast;     /* the machine's shadow on the ground */
    const uint32_t *sky;            /* kSkyWide x kSkyLines; NULL from above */
} M3dShot;

void M3dGroundLight(const M3dShot *s);          /* soe_maps3d_ground.c: once a picture, on all threads: the map in today's colours */
void M3dGroundBand(const M3dShot *s, int y0, int y1);       /* colours of land, water and marks; the sky where there is none */
M3dColour M3dMisty(const M3dShot *s, M3dColour c, float far, float rise);   /* a colour through the air to `far` map dots; rise: how high above the level it is seen (tangent) */
void M3dFires(const M3dShot *s, int y0, int y1);            /* soe_maps3d_fire.c: flames and smoke over the finished ground */
float M3dSeenAt(const M3dEye *e, float x, float up, float z, float *sx, float *sy);     /* the nearest image of a place: where it is seen, and 1 / distance; 0 behind */
void M3dSkyRead(M3dShot *s);                    /* soe_maps3d_sky.c */
void M3dSkyRow(const M3dShot *s, int y, int x0, int x1);
M3dColour M3dSkyTowards(const M3dShot *s, float rise);      /* roughly, for what mirrors it: rise 0 the horizon, 1 overhead */
void M3dCraft(const M3dShot *s, int y0, int y1);            /* soe_maps3d_craft.c */
void M3dCraftRead(M3dShot *s);
float M3dCraftShade(const M3dShot *s, float x, float z);    /* 0..1: how much of the sun it takes there */

/* Four bytes in one word, each mixed by k 0..256. */
static inline uint32_t M3dMix4(uint32_t a, uint32_t b, uint32_t k)
{
    const uint32_t lo = ((a & 0xFF00FF) * (256 - k) + (b & 0xFF00FF) * k) >> 8 & 0xFF00FF, hi = (a >> 8 & 0xFF00FF) * (256 - k) + (b >> 8 & 0xFF00FF) * k;
    return lo | (hi & 0xFF00FF00);
}
static inline uint32_t M3dPack(M3dColour c, float fade)
{
    const float b = c.b * fade, g = c.g * fade, r = c.r * fade;
    return 0xFF000000u | (uint32_t)(r < 0 ? 0 : r > 255 ? 255 : r) << 16 | (uint32_t)(g < 0 ? 0 : g > 255 ? 255 : g) << 8 | (uint32_t)(b < 0 ? 0 : b > 255 ? 255 : b);
}
static inline M3dColour M3dCgram(uint16_t v)        /* at full brightness */
{
    const int r = v & 31, g = v >> 5 & 31, b = v >> 10 & 31;
    return (M3dColour){ (float)(b << 3 | b >> 2), (float)(g << 3 | g >> 2), (float)(r << 3 | r >> 2) };
}
static inline float M3dDot3(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

#endif
