/*
 * 3D maps: where the camera of a frame stands (docs/renderer/camera.md), and the track that writes down what it and everybody in the picture did.
 */
#ifndef SOE_MAPS3D_CAMERA_H
#define SOE_MAPS3D_CAMERA_H

#include "soe_maps3d_world.h"

/* What the camera knows of a frame. `world`: NULL in a hand-made room. `boy`: there is somebody the game's camera follows, the Boy if nobody else; `seen`: the game shows a dot of him;
 * `scroll_x`, `scroll_y`: the game's camera without the shaking of a quake (`shake_x`, `shake_y`); `frames`: how many went by since the last;
 * `bright`: 0 to 1, how far the picture has faded in. */
typedef struct M3dFilm {
    int room, scroll_x, scroll_y, shake_x, shake_y, wide, scale, frames;
    float distance;
    const M3dWorld *world;
    int boy, seen;
    float x, y, floor, bright;
    int to_x, to_y;      /* where a script sends the game's camera, -1: it follows somebody */
    int way_x, way_y;    /* how far the game's camera still has to go: 0 when it is where it wants to be */
    unsigned who;        /* who will stand in the middle of the picture there, 0 nobody; `him`: it is the one the game's camera follows; the floor under them */
    int him;
    float who_floor;
} M3dFilm;
M3dCamera M3dCameraOf(const M3dFilm *f);
/* Why it stands as high as it does: what the last frame wanted, by which rule, and the place in the room that asked for it. */
typedef struct M3dCameraWhy { float want; const char *rule; int x, y; float h; } M3dCameraWhy;
const M3dCameraWhy *M3dCameraWhyOf(void);

/* ---- the track: SOE_MAPS3D_TRACK=<file>, one line of JSON a frame, read by tools/renderer/scenes.mts ---- */

int M3dTracking(void);
/* A frame the game's own picture stayed in; `why` as a word. */
void M3dTrackFlat(unsigned number, int room, const char *why);
/* A frame nobody asked to draw (SOE_MAPS3D_FRAMES): only what the game's camera does. A scene's length is measured with these alone. */
void M3dTrackLeft(unsigned number, const M3dFilm *f);
/* Somebody in the picture: who (the address of the entity), feet and height in the room, the collision plane, the floor he stands on here, his foot in the game's picture and in ours,
 * how large he is drawn, how many of his dots each picture shows. */
typedef struct M3dActor { unsigned id; int x, y, z, plane; float floor, row, sx, sy, size; int game, here; } M3dActor;
void M3dTrackFrame(unsigned number, const M3dFilm *f, const M3dCamera *c, const float *depth, int w, int h, float bright, const M3dActor *a, int actors);

#endif
