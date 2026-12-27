/*
 * 3D maps, the flights (docs/renderer/flight.md): the Mode 7 world as a landscape one flies over.
 *
 *   land    soe_maps3d_land.c    the game's map of 128x128 tiles becomes heights, outlines and river courses, once a flight
 *   marks   soe_maps3d_marks.c   what stands on it: walls, castles, towns, the arena, the great bug, fire pits
 *   rooms   soe_maps3d_rooms.c   the picture of any room, out of the player's ROM
 *   cuts    soe_maps3d_cuts.c    which piece of which room every surface and every tree is painted with
 *   grove   soe_maps3d_grove.c   which country lies where, and its trees, bushes and stones, cut out of its rooms
 *   shade   soe_maps3d_shade.c   who sees the sun, for the whole world and any hour
 *   grain   soe_maps3d_grain.c   noise: where grounds fray, dunes, lava, foam
 *   sky     soe_maps3d_sky.c     the game's sky and its haze, smooth, at any width, in any weather
 *   fire    soe_maps3d_fire.c    flames and smoke: the crater, and the pits that say where one can land
 *   ground  soe_maps3d_ground.c  the colour of every dot of land
 *   borrow  soe_maps3d_borrow.c  models of the rooms, set up here smaller
 *   skin    soe_maps3d_skin.c    the colour of every dot of what was built on it
 *   body    soe_maps3d_bodies.c, soe_maps3d_flora.c, soe_maps3d_figures.c, soe_maps3d_stand.c   what grows and stands there as bodies, near and far (soe_maps3d_bodies.h)
 *   sea     soe_maps3d_sea.c     the colour of every dot of water
 *   gale    soe_maps3d_gale.c    what flies past: rain, snow, sand, clouds, the wind of one's own speed
 *   craft   soe_maps3d_craft.c   the game's sprites: who flies, its shadow, the little map
 *   flight  soe_maps3d_flight.c  the camera (measured from the game's own registers and tables) and the mesh
 *
 * World units are dots of the map: x east, z south, both going round at 1024, and up. The game's camera flies 23 to 33 of them
 * high; over higher land it is lifted.
 */
#ifndef SOE_MAPS3D_FLIGHT_H
#define SOE_MAPS3D_FLIGHT_H

#include <stddef.h>
#include <stdint.h>

#include "soe_maps3d_cuts.h"
#include "soe_maps3d_weather.h"

enum { kLandSize = 1024, kLandMask = kLandSize - 1, kLandDots = kLandSize * kLandSize, kLandTiles = 128, kSolidSize = 2 * kLandSize, kSolidDots = kSolidSize * kSolidSize };

typedef enum { kLandGround, kLandWood, kLandSea, kLandLake, kLandCliff, kLandRock, kLandStone, kLandTar, kLandLava, kLandDry, kLandKinds } M3dLandKind;
enum { kSoftWater, kSoftWood, kSoftRock, kSoftSand, kSoftCliff, kSoftPaved, kSoftTar, kSoftDry, kSofts };      /* outlines: 0 outside, 128 on it, 255 inside */

/* ---- soe_maps3d_grain.c: patterns that repeat, for what is finer than the map ---- */

typedef enum { kGrainEarth, kGrainSand, kGrainRock, kGrainThatch, kGrainPlaster, kGrains } M3dGrain;
/* Four bytes with room between them, so that one multiplication weighs all four: byte i lies at bit 16 * i. */
typedef uint64_t M3dFour;
#define kFour 0x00FF00FF00FF00FFull
enum { kGrainSize = 256, kGrainSizes = 8 };
int M3dGrainMake(void);                         /* once; 0 without memory */
extern M3dFour *kM3dGrain[kGrains][kGrainSizes];        /* brightness (128 is none), slope along u, along v (128 is none), height; each half as wide as the one before */

/* ---- what stands on the land ---- */

/* One flat face, or a piece of a round one. */
typedef enum { kFacePaint /* one colour of the map */, kFaceCut /* a pattern out of a room */, kFaceShow /* a piece of a room's picture, hung over it */, kFaceGlow, kFacePane /* dark by day, lit at night */, kFaceWater, kFaceFlow /* a pattern that runs down it: falling water */ } M3dFaceLook;
typedef struct M3dFace {
    float n[3];
    uint8_t look, cut, colour, other, shade, round, holed;       /* colour, other: CGRAM; shade: 128 is the colour itself; round: twice the radius of what bends round (cx, cz), 0: flat, that is its middle; holed: only where its picture has something */
    uint16_t hang;
    float cx, cz, low, dense;                            /* low: the ground it is measured from; dense: dots of the pattern to one of the world */
} M3dFace;
/* How a picture hangs over a thing: which dot of it is seen at x, up, z from the middle of the thing (and what to add). fold: a piece of the picture from
 * x, y on, w by h dots, comes again and again, 1 every second time mirrored, 2 straight on. per: its dots to one of the world. */
typedef struct M3dHang { float u[4], v[4], x, y, w, h, per; uint8_t cut, fold; } M3dHang;
typedef struct M3dMarkDot { float x, up, z; } M3dMarkDot;
typedef struct M3dMarkTriangle { uint16_t dot[3], face; } M3dMarkTriangle;
/* A thing with a box round it, so that far and hidden ones cost nothing. */
typedef struct M3dMark { float x, z, reach, top, until; int first, count, dots, dot_count; } M3dMark;     /* until: not drawn from further away */

typedef enum { kFireWood, kFireLava, kFireTorch, kFireSpring /* no fire: water that leaps */, kFireMist /* and where it falls */ } M3dFireKind;
typedef struct M3dFire { float x, up, z, size; M3dFireKind kind; } M3dFire;

/* A thing that has a body (soe_maps3d_bodies.h), named by the picture it is made after: trees, bushes, stones, columns, statues. */
typedef struct M3dCard { float x, up, z, wide; uint8_t cut, turn, light, wind; } M3dCard;      /* wide: in dots of the world; turn: which way it stands, 256 to a turn; light: 128 is the picture's own; wind: how much it stirs */

enum { kMaxMarks = 1400, kMaxFires = 24, kMaxLamps = 256, kPlots = kLandSize / 16 };

typedef struct M3dLand {
    uint32_t built;                 /* which map it is made of; 0: none yet */
    uint8_t tile[kLandTiles * kLandTiles];
    uint8_t *dot;                   /* CGRAM index */
    uint8_t *kind;
    uint8_t *soft[kSofts];
    float *up;                      /* the ground's height */
    float *run;                     /* on rivers: how far it is to the sea along the water */
    float *solid;                   /* twice as fine, with everything that stands there: for shadows and for the camera */
    float *corner[4];               /* `up` between the dots, the mean of 1, 2, 4 and 8 of them each way: the mesh's corners */
    uint8_t rises[(kLandSize / 32) * (kLandSize / 32)];     /* per 32x32 dots: there is land */
    float top;                      /* the highest there is */
    int crater; float crater_x, crater_z;
    int fall; float fall_x, fall_z;                         /* where the river of the jungle comes down */
    M3dMark mark[kMaxMarks];
    int marks;
    M3dMarkDot *mark_dot; int mark_dots, mark_dot_room;
    M3dMarkTriangle *mark_triangle; int mark_triangles, mark_triangle_room;
    M3dFace *face; int faces, face_room;
    M3dHang *hang; int hangs, hang_room;
    M3dFire fire[kMaxFires]; int fires;
    M3dFire lamp[kMaxLamps]; int lamps;                     /* small ones, and water that leaps: they give no light around them */
    M3dCard *card; int cards, card_room;
    int plot[kPlots * kPlots + 1];                          /* the cards, plot by plot of 16x16 dots: the first of each */
} M3dLand;

/* Builds it anew when the map in VRAM is another one. 0 without memory. */
int M3dLandOf(M3dLand *l, const uint16_t *vram);
float M3dLandUp(const float *field, float x, float z);      /* between the dots of an array of the land */
static inline float M3dNearby(float d) { return d > kLandSize / 2 ? d - kLandSize : d < -kLandSize / 2 ? d + kLandSize : d; }      /* the world goes round */
static inline int M3dLandAt(int x, int z) { return (z & kLandMask) * kLandSize + (x & kLandMask); }
void M3dLandMarks(M3dLand *l);                              /* adds what stands there */
int M3dCardAt(M3dLand *l, M3dCut cut, float x, float up, float z, float wide);         /* 0 without memory */
void M3dGrovePlant(M3dLand *l);                             /* after the marks: adds its own and puts all cards in order */
/* Which of the game's lands a place belongs to: what its rooms look like is what it looks like here. */
typedef enum { kWild, kJungle, kFireland, kPanland, kSwamp, kPlateau, kForest, kWellwood, kMarshes, kKeeps, kAntiqua, kCamp, kCoast, kDesert, kNobilia, kBazaar, kFalls, kCountries } M3dCountry;
M3dCountry M3dCountryAt(float x, float z);

/* ---- soe_maps3d_shade.c ---- */

/* How high the shadow reaches over every place, for a sun in this direction. Costs a few milliseconds when the sun has moved. */
int M3dShadeMake(const M3dLand *l, const float sun[3]);
float M3dShadeAt(float x, float up, float z, float soft);   /* 0 in the shadow .. 1 in the sun; soft: how high its edge is */
uint8_t *M3dShadeOpen(const M3dLand *l);                    /* per dot: how much of the sky it sees; made with the land */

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
    const uint8_t *rom; size_t rom_size;        /* for the rooms' pictures */
    int depth;                      /* 0: the bare plane of the game, to check the camera with */
    const M3dWish *wish;            /* weather and hour; NULL: as drawn */
    float took;                     /* how long a picture takes of late, in ms: too long, and less of it is worked out dot by dot */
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

/* A card as this picture shows it: its foot at x, y; c, s: which way its small picture lies; per: how many of its widths a dot is. rep, part: soe_maps3d_stand.c. */
typedef struct M3dStand { float x, y, near, per, c, s, sun, turn_c, turn_s, sway; int card, x0, y0, x1, y1, first, corners; uint8_t rep[2], part; } M3dStand;

typedef struct M3dShot {
    const M3dFlightView *view;
    M3dEye eye;
    const M3dLand *land;
    uint32_t *out;
    float *near;                    /* per dot 1 / distance along `ahead`; 0: nothing but sea or sky */
    uint32_t *face;                 /* per dot 0: land, else a face of the marks + 1, or kCardFace, which side of which stand */
    uint32_t *leaf;                 /* there: which dot of its picture, and its light */
    const M3dStand *stand;
    float time, fade;               /* seconds; the game's brightness, 0..1 */
    M3dColour mist[kMists + 1];     /* what the air adds, over 1 / distance: [kMists] is right here, [0] the horizon */
    float mist_from;                /* 1 / distance of [0] */
    float fog[kMists + 1];          /* how much of the view rain, snow or sand takes */
    M3dColour fog_rgb;
    M3dColour haze[kHaze], glow[kHaze];     /* the game's lines above and below the horizon */
    const M3dSky *sky_now;          /* the weather */
    float sun[3], sun_rgb[3], sky_rgb[3];   /* where the light comes from, and what it gives of each colour (b g r): alone and from the sky */
    float tint[16][3];              /* b g r per row of CGRAM: today's colours of the map over those of an ordinary day */
    float night, lamps, clouds, wet, white, cover; /* clouds: how much of the sun they take where they drift by; white: snow on the ground */
    float speed, drift, pace[2];    /* of the machine, map dots a second; how far it flew so far; along x and z */
    int white_all;                  /* snow lies everywhere, not only in the cold north-west */
    struct { float x, z, along[2], size, reach, dark; int above, wide; } cast;     /* the machine's shadow on the ground */
    float machine_sun;              /* how much of the sun the machine gets */
    const uint32_t *sky;            /* kSkyWide x kSkyLines; NULL from above */
} M3dShot;
#define kCardFace 0x80000000u
#define kWhichStand 0x3FFFu             /* the lowest bits of such a face: which stand (soe_maps3d_stand.c) */
#define kOpenSea 0x7FFFFFFFu            /* no face, but what the ground's drawing notes in their place */
#define kPlainSky 0x7FFFFFFEu

void M3dGroundLight(M3dShot *s);                /* soe_maps3d_ground.c: once a picture, on all threads: the map and the rooms in today's colours */
void M3dGroundBand(const M3dShot *s, int y0, int y1);       /* colours of land, water and marks; the sky where there is none */
/* wide: map dots a dot of the picture is across; deep: the same along the view, more the flatter one looks. ax, az: along the view on the ground. */
typedef struct M3dLook { float x, up, z, ray[3], wide, deep, far, ax, az; } M3dLook;
M3dColour M3dSkinDot(const M3dShot *s, const M3dLook *k, const M3dFace *f);        /* soe_maps3d_skin.c: a dot of what was built */
M3dColour M3dStoneLit(const M3dShot *s, const M3dLook *k, M3dColour c, const float n[3]);                    /* a wall of this colour in today's weather and light */
M3dColour M3dStandDot(const M3dShot *s, const M3dLook *k, uint32_t face, uint32_t leaf, float x, float y);    /* soe_maps3d_stand.c: a dot of a card, x and y in the picture */
typedef struct M3dWet { M3dColour bed; float shore, run_x, run_z, run, steep, sun, tar, still, green; } M3dWet;     /* shore: dots from it; run: along a river, 0 still; still: a basin, no swell in it; green: a swamp (soe_maps3d_bog.c) */
/* ---- soe_maps3d_bog.c: the swamp of Bugmuck ---- */
float M3dSwampy(float x, float z);                          /* 0 not at all .. 1 its water */
void M3dSwampWet(const M3dShot *s, const M3dLook *k, float much, float foot, M3dWet *w);
M3dColour M3dSwampOver(const M3dShot *s, const M3dLook *k, M3dColour water, float much, float foot, float shore, float sun);       /* what swims on it */
void M3dSwampStand(M3dLand *l);                             /* and what stands in it */

M3dColour M3dSeaDot(const M3dShot *s, const M3dLook *k, const M3dWet *w);           /* soe_maps3d_sea.c */
void M3dSeaBegin(const M3dShot *s);
float M3dGroundSun(const M3dShot *s, float x, float up, float z);      /* how much of the sun there is at a place in the air */
float M3dGroundLift(const M3dLand *l, float x, float z);    /* how high the camera must be there */
void M3dGaleBegin(M3dShot *s);                  /* soe_maps3d_gale.c: weather and speed of this picture */
void M3dGaleFill(const M3dShot *s);             /* what flies in it: after light, sky and air are known */
void M3dGale(const M3dShot *s, int y0, int y1, int before);     /* before: what passes between us and the machine */
M3dColour M3dMisty(const M3dShot *s, M3dColour c, float far, float rise);   /* a colour through the air to `far` map dots; rise: how high above the level it is seen (tangent) */
void M3dFires(const M3dShot *s, int y0, int y1);            /* soe_maps3d_fire.c: flames and smoke over the finished ground */
/* A ball of smoke, dust, mist or cloud, part of it before what is there. shape: which one of many; light: how much brighter it is on the sun's side. */
typedef struct M3dCloud { float x, up, z, size, thick, age, light; int shape; M3dColour colour; } M3dCloud;
void M3dCloudAt(const M3dShot *s, const M3dCloud *c, int y0, int y1);
float M3dSeenAt(const M3dEye *e, float x, float up, float z, float *sx, float *sy);     /* the nearest image of a place: where it is seen, and 1 / distance; 0 behind */
void M3dSkyRead(M3dShot *s);                    /* soe_maps3d_sky.c */
void M3dSkyRow(const M3dShot *s, int y, int x0, int x1);
M3dColour M3dSkyTowards(const M3dShot *s, float rise);      /* roughly, for what mirrors it: rise 0 the horizon, 1 overhead */
typedef struct M3dSpot { float x, y, near; } M3dSpot;       /* a corner on the picture; near 0: behind it */
M3dSpot M3dSpotOf(const M3dEye *e, float x, float up, float z);
int M3dInSight(const M3dEye *e, float dx, float dz, float up, float reach);        /* a ball that far from the eye along x and z: is any of it in the picture? */
void M3dSide3(const M3dShot *s, const M3dSpot *a, const M3dSpot *b, const M3dSpot *c, uint32_t face, int y0, int y1);        /* clockwise, else it is not drawn */
void M3dCraft(const M3dShot *s, int y0, int y1);            /* soe_maps3d_craft.c */
void M3dCraftRead(M3dShot *s);
float M3dCraftShade(const M3dShot *s, float x, float up, float z);      /* 0..1: how much of the sun it takes there */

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
