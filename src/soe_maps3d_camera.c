/*
 * 3D maps: the camera (docs/renderer/camera.md). It is the game's own: the same place, the same framing, never turned. Depth asks for one thing more, the height
 * of what is seen at the picture's own size. That is all this file decides, and it writes down what came of it (the track).
 */
#include "soe_maps3d_camera.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { kLines = 224 };

static M3dCameraWhy s_why;
const M3dCameraWhy *M3dCameraWhyOf(void) { return &s_why; }

/* How high the room is where the picture looks: the mean of what is painted there, most of all in the middle, over more than a picture's height. So it changes evenly while the
 * picture climbs a house, and no ledge, awning or door in the middle moves it. Black counts as nothing. In a hall only the floors count: its walls go round the rooms and not up
 * to anything, and the picture would sway whenever it passes one. */
static float Climb(const M3dWorld *w, float x, float y)
{
    enum { kWide = 144, kHigh = 120, kStep = 2 * kM3dNode };
    const float turn = 3.14159265f;
    float sum = 0, all = 0;
    for (int py = ((int)y - kHigh) / kStep * kStep; py <= (int)y + kHigh; py += kStep) {
        const float v = ((float)py - y) / kHigh;
        if (py < 0 || py >= w->h || fabsf(v) >= 1) continue;
        const float much = 1 + cosf(turn * v);
        for (int px = ((int)x - kWide) / kStep * kStep; px <= (int)x + kWide; px += kStep) {
            const float u = ((float)px - x) / kWide;
            if (px < 0 || px >= w->w || fabsf(u) >= 1) continue;
            const int i = py / kM3dNode * w->nodes_w + px / kM3dNode;
            const float h = w->halls ? w->level[i] : w->low[i];
            if (!isfinite(h) || (w->plain[i] & kM3dBlackNode) || (w->halls && !w->walk[i])) continue;
            const float weight = much * (1 + cosf(turn * u));
            sum += weight * h, all += weight;
        }
    }
    return all > 0 ? sum / all : NAN;
}

/* Is the picture about him? The game shows him; or it did a moment ago (`gone` frames) and is still turned to him: he is behind an arch or in a doorway. When it goes on without
 * him, or the scene leaves him in the house and climbs the roof, it is not. */
enum { kGone = 12, kLate = 8 };      /* frames in which the picture moves and he does not; the game often puts him into a new room a few of them late */
static int About(const M3dFilm *f, int gone)
{
    enum { kWide = 48, kHigh = 72 };      /* pixels from the picture's middle: as far as the game lets him go before its camera comes along */
    const float x = fabsf(f->x - (float)(f->scroll_x + 128)), y = fabsf(f->y - (float)(f->scroll_y + kLines / 2));
    return f->boy && (f->seen || (gone >= kGone ? gone < kGone + kLate && x < 128 && y < kLines / 2 : x < kWide && y < kHigh));
}

/* The height that is seen at the picture's own size. Two things may change it, nothing else (docs/renderer/camera.md):
 *   the game's camera moves up or down: then it climbs or sinks with the room, as far as the room does (Climb), in step with the picture and never by the clock;
 *   the one the scene is about climbs: then it goes along, softly.
 * When the scene turns to somebody else, or to nobody, it does not jump there: what is missing is made up on the way, while the game's camera moves. Where that cuts, this cuts too,
 * and while the picture after a cut is still too dark to see it. */
static float ViewLevel(const M3dFilm *f)
{
    enum { kCut = 24, kWay = 56, kTurn = 20 };          /* pixels in a frame: no movement but a cut; pixels of the picture's way in which most of what is missing is made up, in which the scene turns to another */
    const float kShare = 0.5f, kMost = 48;      /* a wall he stands before: half its height, or he would shrink; and no more than this */
    const float kHall = 16;                     /* above the floors of a hall: its walls stand on them, and their upper ends would leave the picture */
    const float kMakeUp = 0.4f;                 /* and never faster than this part of the picture's way, or it would be seen as a zoom */
    const float kFar = 40, kSoft = 0.03f, kFast = 2;      /* missing height one can live with; the share of the rest made up in a frame, and the most */
    static struct { int room, x, y, about, open, gone; float level, climb, floor, speed, his_x, his_y, his_floor, his; } was = { .room = -1 };      /* gone: frames since the game showed him */
    const M3dWorld *w = f->world;
    const float x = (float)(f->scroll_x + 128), y = (float)(f->scroll_y + kLines / 2);
    s_why = (M3dCameraWhy){ 0, "none", (int)x, (int)y, 0 };
    if (!w || f->distance <= 0) { was.room = -1; return w && f->boy ? f->floor : 0; }
    const int cut = was.room != f->room || abs(f->scroll_x - was.x) > kCut * f->frames || abs(f->scroll_y - was.y) > kCut * f->frames;
    const int still = f->scroll_x == was.x && f->scroll_y == was.y, waits = f->x == was.his_x && f->y == was.his_y;
    was.gone = f->boy && f->seen ? 0 : cut ? kGone : was.gone + (still || !waits ? 0 : f->frames);
    const int about = About(f, was.gone);
    was.open = cut || (was.open && f->bright < 0.4f);
    const int fresh = cut || (was.open && about != was.about);
    const float up = w->halls ? kHall : 0, here = Climb(w, x, y) + up, before = fresh ? here : Climb(w, x, (float)(was.y + kLines / 2)) + up, way = fresh ? 0 : (float)abs(f->scroll_y - was.y);
    /* What the room climbed since the last frame, straight up or down: a move sideways past houses is none. */
    const float rise = isfinite(here) && isfinite(before) ? here - before : 0;
    if (fresh) was.climb = isfinite(here) ? here : f->floor;
    else if (isfinite(here)) was.climb += rise + (here - was.climb - rise) * (1 - expf(-way / kWay));
    /* His floor, without the corners of the net he walks over: a weight on a spring, at rest again after half a second. Nobody sees him climb behind a door: what the floor does
     * there counts only when the game's camera goes along. */
    float went = 0;
    if (fresh || f->seen || !still) was.his_floor = f->floor;
    if (about && (fresh || !was.about)) was.floor = was.his_floor, was.speed = 0;
    else if (about) for (int k = 0; k < f->frames; k++) {
        const float kSpring = 0.13f;
        was.speed += kSpring * kSpring * (was.his_floor - was.floor) - 2 * kSpring * was.speed;
        was.floor += was.speed, went += was.speed;
    }
    /* How much it is about him: from him to the roof, or back, it turns on the way too. */
    was.his = fresh ? (float)about : was.his + ((float)about - was.his) * (1 - expf(-way / kTurn));
    const float over = was.climb - was.floor, share = w->halls || over <= 0 || over * kShare >= kMost ? 0 : kShare;
    const float him = was.floor + (w->halls ? kHall : M3dClamp(over * kShare, 0, kMost)), to = was.climb + (him - was.climb) * was.his;
    was.level = fresh ? to : was.level + (went * (over > 0 && share > 0 ? 1 - kShare : 1) + rise * share) * was.his + rise * (1 - was.his);
    if (!fresh) was.level += M3dClamp((to - was.level) * (1 - expf(-way / kWay)), -kMakeUp * way, kMakeUp * way);
    /* So much is missing that the room is out of shape (a long way over an abyss that ended at him): the rest comes even when nothing moves, softly. */
    const float missing = him - was.level, much = fabsf(missing) - kFar;
    if (!fresh && about && much > 0) was.level += copysignf(fminf(kSoft * much, kFast) * (float)f->frames, missing), was.his += (1 - was.his) * fminf(1, kSoft * (float)f->frames);
    s_why = (M3dCameraWhy){ to, fresh ? "cut" : about ? "boy" : "scene", (int)x, (int)y, here };
    was.room = f->room, was.x = f->scroll_x, was.y = f->scroll_y, was.about = about, was.his_x = f->x, was.his_y = f->y;
    return was.level;
}

/* At the room's border the game's camera stops, and what is near the picture's edge is drawn larger: the Boy left the picture before he reached the
 * exit. The view goes on with him, just so far that he is no nearer to the edge than the game shows him. Nothing new comes into view: there the
 * 3D picture ends sooner than the game's. Once the game hides him (he went through a door) it stays, and comes back while the game's camera moves. */
static void Follow(const M3dFilm *f, M3dCamera *c)
{
    enum { kFoot = 98, kSide = 24, kPast = 24, kFade = 40 };      /* pixels: his foot below the middle; his body beside the edge; from the picture's edge on he counts less, and no more */
    static float over_x, over_z;
    static int room = -1, was_x, was_y;
    float to_x = 0, to_z = 0;
    if (c->distance > 0 && f->boy && f->seen) {
        const float x = f->x - c->x, v = f->y - c->z, half = c->half_w / c->scale;
        const float out = fmaxf(fmaxf(fabsf(x) - half, fabsf(v) - kLines / 2) - kPast, 0), counts = fmaxf(0, 1 - out / kFade);
        const float seen = v * c->distance / (c->distance - fminf(v, c->distance / 2)), most = fmaxf(kFoot, v);
        if (seen > most) to_z = (v - most * c->distance / (c->distance + most)) * counts;
        const float s = c->distance / (c->distance - fminf(v - to_z, c->distance / 2)), edge = fmaxf(half - kSide, fabsf(x));
        if (fabsf(x) * s > edge) to_x = (x - copysignf(edge / s, x)) * counts;
    }
    const float way = (float)(abs(f->scroll_x - was_x) + abs(f->scroll_y - was_y));
    const float ease = room != f->room ? 1 : f->boy && f->seen ? 1 - powf(0.8f, (float)f->frames) : 1 - expf(-way / 40);
    over_x += (to_x - over_x) * ease, over_z += (to_z - over_z) * ease;
    room = f->room, was_x = f->scroll_x, was_y = f->scroll_y;
    c->x += over_x, c->z += over_z;
}

M3dCamera M3dCameraOf(const M3dFilm *f)
{
    M3dCamera c = { (float)(f->scroll_x + 128), (float)(f->scroll_y + kLines / 2), f->distance, (float)f->scale, (float)(f->wide * f->scale) / 2, (float)(kLines * f->scale) / 2, ViewLevel(f) };
    Follow(f, &c);
    return c;
}

/* ---- the track -------------------------------------------------------------------------------- */

static FILE *Track(void)
{
    static FILE *file;
    static int asked;
    if (!asked) {
        const char *name = getenv("SOE_MAPS3D_TRACK");
        asked = 1;
        file = name && *name ? fopen(name, "w") : NULL;
    }
    return file;
}

int M3dTracking(void) { return Track() != NULL; }

void M3dTrackFlat(unsigned number, int room, const char *why)
{
    if (Track()) fprintf(Track(), "{\"n\":%u,\"room\":%d,\"flat\":\"%s\"}\n", number, room, why);
}

static int Upwards(const void *a, const void *b) { const float d = *(const float *)a - *(const float *)b; return d < 0 ? -1 : d > 0; }

#define SEEN(i) (w->cover[i] ? w->high[i] : w->low[i])
/* How many nodes in the picture stand elsewhere than a frame ago although the game still paints the same there: a wall jumped. x, y: the first of them. */
static int Jumped(const M3dFilm *f, int *x, int *y)
{
    enum { kFar = 10 };
    static struct { int room, nodes; float *seen; uint16_t *words; } was;
    const M3dWorld *w = f->world;
    if (!w || w->room != f->room) { was.nodes = 0; return 0; }
    const int n = w->nodes_w * w->nodes_h, cells = w->cells_w * w->cells_h, same = was.room == f->room && was.nodes == n;
    int jumped = 0;
    if (!same) {
        free(was.seen), free(was.words);
        was.room = f->room, was.nodes = n, was.seen = malloc((size_t)n * sizeof *was.seen), was.words = malloc((size_t)cells * 2 * sizeof *was.words);
    }
    if (!was.seen || !was.words) { was.nodes = 0; return 0; }
    for (int gy = f->scroll_y / kM3dNode; same && gy < (f->scroll_y + kLines) / kM3dNode; gy++)
        for (int gx = f->scroll_x / kM3dNode; gx < (f->scroll_x + 256) / kM3dNode; gx++) {
            const int i = gy * w->nodes_w + gx, c = gy / 4 * w->cells_w + gx / 4;
            if (gx < 0 || gy < 0 || gx >= w->nodes_w || gy >= w->nodes_h || fabsf(SEEN(i) - was.seen[i]) < kFar || w->bg1[c] != was.words[c] || w->bg2[c] != was.words[cells + c]) continue;
            if (!jumped++) *x = gx * kM3dNode, *y = gy * kM3dNode;
        }
    for (int i = 0; i < n; i++) was.seen[i] = SEEN(i);
    memcpy(was.words, w->bg1, (size_t)cells * sizeof *was.words), memcpy(was.words + cells, w->bg2, (size_t)cells * sizeof *was.words);
    return jumped;
}
#undef SEEN

void M3dTrackFrame(unsigned number, const M3dFilm *f, const M3dCamera *c, const float *depth, int w, int h, float bright, const M3dActor *a, int actors)
{
    enum { kGrid = 16 };
    FILE *out = Track();
    if (!out) return;
    /* How large the picture shows what is there: over the whole of it, and in its middle. The game's own is 1 everywhere. */
    static float all[kGrid * kGrid], mid[kGrid * kGrid];
    int n = 0, m = 0, jx = 0, jy = 0;
    const int jumped = Jumped(f, &jx, &jy);
    for (int j = 0; j < kGrid; j++) for (int i = 0; i < kGrid; i++) {
        const float d = depth[(size_t)((2 * j + 1) * h / (2 * kGrid)) * (size_t)w + (size_t)((2 * i + 1) * w / (2 * kGrid))];
        if (d >= 1e8f || c->distance <= 0) continue;
        all[n++] = c->distance / d;
        if (i >= kGrid / 3 && i < kGrid - kGrid / 3 && j >= kGrid / 3 && j < kGrid - kGrid / 3) mid[m++] = c->distance / d;
    }
    qsort(all, (size_t)n, sizeof *all, Upwards), qsort(mid, (size_t)m, sizeof *mid, Upwards);
    fprintf(out, "{\"n\":%u,\"room\":%d,\"scroll\":[%d,%d],\"cam\":[%.2f,%.2f],\"level\":%.2f,\"want\":%.2f,\"rule\":\"%s\",\"at\":[%d,%d,%.0f],\"distance\":%.0f,\"size\":[%.3f,%.3f,%.3f,%.3f],\"bright\":%.2f,\"boy\":[%d,%d],\"jump\":[%d,%d,%d],\"who\":[",
            number, f->room, f->scroll_x, f->scroll_y, (double)c->x, (double)c->z, (double)c->level, (double)s_why.want, s_why.rule, s_why.x, s_why.y, (double)s_why.h, (double)c->distance,
            n ? (double)all[n / 20] : 0.0, n ? (double)all[n / 2] : 0.0, n ? (double)all[n - 1 - n / 20] : 0.0, m ? (double)mid[m / 2] : 0.0, (double)bright, f->boy, f->seen, jumped, jx, jy);
    for (int i = 0; i < actors; i++)
        fprintf(out, "%s[%u,%d,%d,%d,%d,%.2f,%.1f,%.2f,%.2f,%.3f,%d,%d]", i ? "," : "", a[i].id, a[i].x, a[i].y, a[i].z, a[i].plane, (double)a[i].floor, (double)a[i].row,
                (double)a[i].sx, (double)a[i].sy, (double)a[i].size, a[i].game, a[i].here);
    fprintf(out, "]}\n");
}
