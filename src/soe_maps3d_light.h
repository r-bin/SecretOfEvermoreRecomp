/*
 * 3D maps, light (docs/renderer/light.md): which lights a frame has, where they go, and the rays from every dot of the
 * finished 3D picture to them. Works on any geometry: the picture's depth says where a dot lies.
 */
#ifndef SOE_MAPS3D_LIGHT_H
#define SOE_MAPS3D_LIGHT_H

#include "soe_maps3d_world.h"

enum { kM3dMaxLights = 40, kM3dMaxCasters = 48 };

/* What a window lets through (soe_maps3d_light.c, Look): its panes, bars and colours dot by dot. x, y: its upper left corner from the light, in pixels;
 * `look` changes with what is drawn there. `down`, `in`: which way its beam goes, a unit vector: so much lower, and so far into the room. `own`: how bright its panes
 * themselves are. Of a slit (soe_maps3d_slit.c) also how deep it lies in the wall, half the width of its niche there and how high its sill's edge is, from the light; else `deep` is 0. */
typedef struct M3dGlass { const struct M3dPanes *panes; unsigned look; float x, y, w, h, down, in, own, deep, half, sill; } M3dGlass;

typedef enum { kLightFlame, kLightLiquid, kLightShot, kLightSpell, kLightEffect, kLightAura, kLightWindow, kLightWell, kLightGlow, kLightSpark } M3dLightKind;     /* spark: a painted mark that shines, and burns nothing */

/* One light, in world pixels; velocity in pixels a frame. The same light keeps its id for as long as it burns. */
typedef struct M3dLight {
    int id, seen, age;
    M3dLightKind kind;
    float x, y, z, vx, vy, vz;
    float r, g, b;               /* its strength per colour, eased */
    float to_r, to_g, to_b;      /* what this frame's picture says */
    float radius;
    int carrier;                 /* the caster that carries it and throws no shadow in it; 0: nobody */
    float near;                  /* what stands closer than this is the fire's own bowl or ring and does not shade it */
    float wide, tall;            /* a window: half its size. Its light is a beam into the room, not a ball. A well: `wide` is the radius of its mouth */
    float floor;                 /* what is no higher than the floor it burns over does not stop it: it shines down over an edge */
    M3dGlass glass;              /* only of a window */
    float roof;                  /* how high the rock over it is, where someone carries it through a tunnel; 0: none */
} M3dLight;

/* A character: a card that turns to face each light, with the silhouette of its sprites. */
typedef struct M3dCaster { float x, y, z; int id, x0, y0, x1, y1; float lift; } M3dCaster;   /* feet, or the place on the ground below; the screen box of its dots; so high above that place they are */

/* What a dot of the picture belongs to. */
enum { kM3dRoom = 0, kM3dRide = 253, kM3dGlowing = 254, kM3dUnlit = 255 };      /* 1..252: caster id; ride: a body that carries people (soe_maps3d_rides.c), lit as the room is, but it moves; glowing: shines itself, with a halo */

/* The round halo of what is brighter than anything else in the room (a burst, a living spark): where in the room, how far in its pixels, the colour added in its middle, 0 to 255. */
enum { kM3dMaxAuras = 8 };
typedef struct M3dAura { float x, y, z, reach, rgb[3]; } M3dAura;
typedef struct M3dLighting {
    float ambient;               /* without any light */
    float sun;                   /* added where the sun reaches; 0: none */
    float sun_x, sun_y, sun_z;   /* the way to it, a unit vector */
    float clouds, wind_x, wind_z;   /* what part of the sun a cloud takes; how far they drifted */
    float sun_rgb[3], sky_rgb[3];   /* the colours of the sun and of the light from everywhere (soe_maps3d_weather.c) */
    float flash, flash_x;        /* lightning, and from which side */
    float wet, snow;             /* the ground is wet; snow lies on it */
    float relief;                /* how much form the drawing gives to what is flat, 0: none */
    int air;                     /* fog and the like are to be laid over it (soe_maps3d_air.c) */
    float people;                /* so much light people have two thirds of where the torch of a dark cave reaches, and less toward its end; 0: none */
    float power;                 /* of every light */
    float sheen;                 /* what even a black surface gives back; less in a fade */
    float white;                 /* how far a flash has turned all colours to white: what shines by its bright dots alone shines no more */
    const M3dWorld *world;
    const M3dCamera *camera;
    int scroll_x, scroll_y;
    M3dCaster caster[kM3dMaxCasters];
    int casters;
    const uint8_t *owner;        /* caster id of the sprite dot at a screen dot, 0 none; within every caster's box */
    int pitch;                   /* from one row of them to the next */
    M3dAura aura[kM3dMaxAuras];
    int auras;
} M3dLighting;

/* The lamp that stands for a dark cave's hole in the darkness: one by hand throws no mirror image on the water right below it. */
enum { kCaveLamp = 0x71000 };
/* The frame's lights: begin, name each one seen, end (eases them in and out, and drops the dark ones). */
void M3dLightsBegin(int room);
void M3dLightSeen(int id, M3dLightKind kind, float x, float y, float z, float r, float g, float b, float radius);
/* Right after it was seen: the floor it burns over and who carries it. */
void M3dLightOver(int id, float floor, int carrier);
void M3dLightSize(int id, float near, float wide, float tall);      /* wide: how far a torch in the dark shows the ground */
void M3dLightsEnd(void);
int M3dLights(const M3dLight **out);
/* The flames and liquids of the room on and near the screen. */
void M3dLightsOfRoom(const M3dWorld *w, const uint16_t *vram, uint32_t tiles1, uint32_t tiles2, const uint16_t *cgram,
                     int scroll_x, int scroll_y, int extra, int added);   /* added: colour math adds BG1 to BG2 now */
/* What comes through windows now, against the game's own light: r, g, b. For the lights of the next frames. */
void M3dLightsDay(const float day[3]);
/* How much a colour shines: 0 for all that is neither fire nor magic. */
float M3dShine(uint16_t colour, int warm_only);

/* soe_maps3d_relief.c: the form the drawing shows. Reads the unlit picture; then per game pixel how it slopes, 0 where nothing is known. */
int M3dReliefRead(const uint32_t *px, const float *depth, int w, int gw, int gh, int scale);
int M3dReliefAt(int x, int y, float *across, float *down);
float M3dReliefBright(int x, int y);      /* how much lighter the drawing is there than around it */

/* Lights the picture: `scale` dots per game pixel, w x h dots; depth and id per dot. */
void M3dTrace(const M3dLighting *l, uint32_t *px, const float *depth, const uint8_t *id, int w, int h, int scale);

/* soe_maps3d_slit.c */
void M3dSlitShape(const M3dEmitter *e, float row, M3dGlass *g);
float M3dSlitSky(const M3dLight *a, float x, float y, float z, float nx, float ny, float nz);

#endif
