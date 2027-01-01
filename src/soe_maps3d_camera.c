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
static const float kHall = 16;      /* above the floors of a hall: its walls stand on them, and their upper ends would leave the picture */

/* A way under way (Glide): the height it is at, its slope in heights per pixel, the room's height where it began, its whole length, the height it began at, what the room between the ends adds. */
typedef struct M3dGlide { float level, slope, first, whole, from, over, rate; } M3dGlide;

static M3dCameraWhy s_why;
const M3dCameraWhy *M3dCameraWhyOf(void) { return &s_why; }

/* Where models stand, the painted sheet below them lies out of sight, far down (`void` in a shape.json): no place of the room. */
static int Sunk(const M3dWorld *w, float height) { return w->faced && height < -200; }

/* How high the room is where the picture looks: the mean of what is painted there, most of all in the middle, over more than a picture's height. So it changes evenly while the
 * picture climbs a house, and no ledge, awning or door in the middle moves it. Black counts as nothing. In a hall only the floors count: its walls go round the rooms and not up
 * to anything, and the picture would sway whenever it passes one. */
static float Climb(const M3dWorld *w, float x, float y)
{
    enum { kWide = 144, kHigh = 120, kStep = 2 * kM3dNode };
    const float turn = 3.14159265f;
    float sum = 0, all = 0, seen = 0, much_seen = 0;
    for (int py = ((int)y - kHigh) / kStep * kStep; py <= (int)y + kHigh; py += kStep) {
        const float v = ((float)py - y) / kHigh;
        if (py < 0 || py >= w->h || fabsf(v) >= 1) continue;
        const float much = 1 + cosf(turn * v);
        for (int px = ((int)x - kWide) / kStep * kStep; px <= (int)x + kWide; px += kStep) {
            const float u = ((float)px - x) / kWide;
            if (px < 0 || px >= w->w || fabsf(u) >= 1) continue;
            const int i = py / kM3dNode * w->nodes_w + px / kM3dNode;
            const float h = w->halls ? w->level[i] : w->low[i], weight = much * (1 + cosf(turn * u));
            if (!isfinite(h) || (w->plain[i] & kM3dBlackNode) || Sunk(w, h)) continue;
            if (w->halls && isfinite(w->low[i])) seen += weight * w->low[i], much_seen += weight;
            if (w->halls && !w->walk[i]) continue;
            sum += weight * h, all += weight;
        }
    }
    /* A hall seen from its seats, nobody walks there: what is painted counts, less what a hall is raised by. */
    return all > 0 ? sum / all : much_seen > 0 ? seen / much_seen - kHall : NAN;
}

/* Is the picture about him? The game's camera follows him, or a script turned it to where he stands; and the game shows him, or it did a moment ago (`gone` frames): he is behind an
 * arch or in a doorway. When it goes on without him, or the scene leaves him in the house and climbs the roof, it is not. x, y: the middle of the picture, now or where it is going. */
enum { kGone = 12, kLate = 8, kSideOf = 48, kRowOf = 72 };      /* frames in which the picture moves and he does not; the game often puts him into a new room a few of them late; pixels from the middle: as far as the game lets him go before its camera comes along */
static int About(const M3dFilm *f, int gone, float x, float y)
{
    const float side = fabsf(f->x - x), row = fabsf(f->y - y);
    if (!f->boy || (f->to_x >= 0 && !f->way_x && !f->way_y && (side >= kSideOf || row >= kRowOf))) return 0;      /* on the way there it still comes from him */
    return f->seen || (gone >= kGone ? gone < kGone + kLate && side < 128 && row < kLines / 2 : side < kSideOf && row < kRowOf);
}

/* The height at which somebody, or the place, is seen at its own size. */
static float FitsHim(const M3dWorld *w, float floor, float climb)
{
    const float kShare = 0.5f, kMost = 48;      /* a wall he stands before: half its height, or he would shrink; and no more than this */
    return floor + (w->halls ? kHall : isfinite(climb) ? M3dClamp((climb - floor) * kShare, 0, kMost) : 0);
}

/* A place: what the wide picture holds, but what is in the middle of it is never far off its own size (a landing over an abyss). */
static float FitsPlace(const M3dWorld *w, float x, float y, float *middle)
{
    enum { kWide = 48, kHigh = 40, kStep = 2 * kM3dNode };
    const float kOff = 32, up = w->halls ? kHall : 0, wide = Climb(w, x, y) + up;
    float sum = 0, top = 0;
    int all = 0, over = 0;
    for (int py = ((int)y - kHigh) / kStep * kStep; py <= (int)y + kHigh; py += kStep) for (int px = ((int)x - kWide) / kStep * kStep; px <= (int)x + kWide; px += kStep) {
        if (px < 0 || py < 0 || px >= w->w || py >= w->h) continue;
        const int i = py / kM3dNode * w->nodes_w + px / kM3dNode;
        const float h = w->halls ? w->level[i] : w->low[i];
        if (isfinite(h) && !(w->plain[i] & kM3dBlackNode) && !Sunk(w, h) && (!w->halls || w->walk[i])) sum += h, all++;
        if (!w->halls && w->cover[i]) top += w->high[i], over++;
    }
    /* Nearly all of it is a deck or a roof over something: that is what one sees. */
    if (over >= 12 && over * 3 >= all * 2) sum = top, all = over;
    const float near = all < 12 ? NAN : sum / (float)all + up;
    if (middle) *middle = near;
    return !isfinite(near) || !isfinite(wide) ? (isfinite(wide) ? wide : near) : near + M3dClamp(wide - near, -kOff, kOff);
}

/* Whom a picture with this middle is about. Somebody else counts where he stands on what one sees there: a tower may hide him in its foot, and the picture is about the tower. */
typedef enum M3dWhom { kPlace, kSomebody, kHim } M3dWhom;
static M3dWhom Whom(const M3dFilm *f, const M3dWorld *w, float x, float y)
{
    const float kOn = 64;
    float middle = NAN;
    if (f->him || !f->who) return f->him ? kHim : kPlace;
    FitsPlace(w, x, y, &middle);
    return isfinite(middle) && fabsf(middle - f->who_floor) > kOn ? kPlace : kSomebody;
}

/* A way the game's camera has before it: a script sent it somewhere, or it goes back to him. Both ends are known, so the height goes from the one to the other in step with the picture,
 * softly at each end, and arrives with it. `left` and `went`: pixels still to go and gone since the last frame, along the longer side: the game moves both at one speed.
 * It climbs no further than it has to: nobody sees that a thing is drawn a twelfth too large or small, but everybody sees a zoom.
 * What lies between hardly moves it, for a flight over a roof or a pit is no zoom; but over a mountain it climbs, and along a street it waits for the tower at its end. */
static float Glide(M3dGlide *g, float to, float here, float there, float left, float went)
{
    const float kNear = 24;
    to = M3dClamp(g->from, to - kNear, to + kNear);
    const float all = left + went, t = all > 0 ? went / all : 1, kFree = 24, kFlat = 16;      /* a room this much off the curve between the ends does not move it; and this much more moves it by half of that */
    const float kSteep = 2;      /* when the end moved at the last moment it does not leap after it: what is left comes on the next way */
    /* A cubic from here to there, planned anew in each frame: the same curve as long as nothing changes, and a bend without a corner when the end moves. */
    float slope = g->slope * all;
    const float gap = to - g->level;
    if (slope * gap <= 0) slope = 0;
    else if (fabsf(slope) > 3 * fabsf(gap)) slope = 3 * gap;
    g->slope = all > went ? ((6 * t - 6 * t * t) * gap + (1 - 4 * t + 3 * t * t) * slope) / all : 0;
    const float step = (3 * t * t - 2 * t * t * t) * gap + (t - 2 * t * t + t * t * t) * slope;
    g->level += M3dClamp(step, -kSteep * went, kSteep * went);
    g->whole = fmaxf(g->whole, left);
    const float along = g->whole > 0 ? 1 - left / g->whole : 1, off = isfinite(here) && isfinite(there) && isfinite(g->first) ? here + (g->from - g->first) * (1 - along) + (to - there) * along - g->level : 0, over = fmaxf(fabsf(off) - kFree, 0);
    /* A cliff in the middle of the way: up along it as fast as the picture moves, and softly into it and out of it. */
    const float kLag = 16, kSoften = 20, rate = M3dClamp((copysignf(over * over / (over + kFlat), off) - g->over) / kLag, -kSteep / 2, kSteep / 2);
    g->rate += (rate - g->rate) * (1 - expf(-went / kSoften));
    g->over += g->rate * went;
    return g->level + g->over;
}

/* The height that is seen at the picture's own size. Two things may change it, nothing else (docs/renderer/camera.md):
 *   the game's camera moves: on a way of its own (a pan) it glides to what fits where that ends, and at his heels it climbs or sinks with the room, as far as the room does (Climb),
 *   in step with the picture and never by the clock;
 *   the one the scene is about climbs: then it goes along, softly.
 * When the scene turns to somebody else, or to nobody, it does not jump there: what is missing is made up on the way, while the game's camera moves. Where that cuts, this cuts too,
 * and while the picture after a cut is still too dark to see it. */
static float ViewLevel(const M3dFilm *f)
{
    enum { kCut = 16, kWay = 56, kTurn = 20, kPan = 24, kSettles = 8 };          /* pixels in a frame: no movement but a cut; pixels of the picture's way in which most of what is missing is made up, in which the scene turns to another; still to go: a way of its own; frames until everybody is there after a cut */
    const float kMakeUp = 0.4f;                 /* and never faster than this part of the picture's way, or it would be seen as a zoom */
    const float kFar = 40, kSoft = 0.03f, kFast = 2;      /* missing height one can live with; the share of the rest made up in a frame, and the most */
    static struct { int room, x, y, about, open, since, gone, pans; float level, climb, floor, speed, his_x, his_y, his_floor, his, creep, left; M3dGlide glide; } was = { .room = -1 };      /* gone: frames since the game showed him */
    const M3dWorld *w = f->world;
    const float x = (float)(f->scroll_x + 128), y = (float)(f->scroll_y + kLines / 2);
    s_why = (M3dCameraWhy){ 0, "none", (int)x, (int)y, 0 };
    if (!w || f->distance <= 0) { was.room = -1; return w && f->boy ? f->floor : 0; }
    const int cut = was.room != f->room || abs(f->scroll_x - was.x) > kCut * f->frames || abs(f->scroll_y - was.y) > kCut * f->frames;
    const int still = f->scroll_x == was.x && f->scroll_y == was.y, waits = f->x == was.his_x && f->y == was.his_y;
    was.gone = f->boy && f->seen ? 0 : cut ? kGone : was.gone + (was.gone < kGone && (still || !waits) && !was.open ? 0 : f->frames);      /* a new picture still fades in and he is not there: it is not about him. Once gone he is so until he is seen: he may ride in a ship */
    const int about = About(f, was.gone, x, y);
    was.since = cut ? 0 : was.since + f->frames;
    was.open = cut || (was.open && (f->bright < 0.4f || was.since < kSettles));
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
    const int his = about || (was.pans && f->him);
    if (his && (fresh || !was.about)) was.floor = was.his_floor, was.speed = 0;
    else if (his) for (int k = 0; k < f->frames; k++) {
        const float kSpring = 0.13f;
        was.speed += kSpring * kSpring * (was.his_floor - was.floor) - 2 * kSpring * was.speed;
        was.floor += was.speed, went += was.speed;
    }
    /* How much it is about him: from him to the roof, or back, it turns on the way too. */
    was.his = fresh ? (float)about : was.his + ((float)about - was.his) * (1 - expf(-way / kTurn));
    const float over = was.climb - was.floor, share = w->halls || over <= 0 || over >= 96 ? 0 : 0.5f;
    const float him = FitsHim(w, was.floor, was.climb), to = was.climb + (him - was.climb) * was.his, old = was.level;
    const float left = (float)(abs(f->way_x) > abs(f->way_y) ? abs(f->way_x) : abs(f->way_y)), moved = fresh ? 0 : fmaxf((float)abs(f->scroll_x - was.x), (float)abs(f->scroll_y - was.y));
    if (!fresh && !was.pans && left + moved > kPan) was.pans = 1, was.glide = (M3dGlide){ was.level, moved > 0 ? was.glide.slope : 0, before, left + moved, was.level, 0, 0 };
    /* It is there, or it was called off. */
    if (was.pans && (fresh || left + moved == 0 || (left == 0 && was.left > moved + 8))) was.pans = 0;
    was.left = left;
    const char *rule = fresh ? "cut" : about ? "boy" : "scene";
    float want = to;
    if (was.pans) {
        const float end_x = x + (float)f->way_x, end_y = y + (float)f->way_y, climb = Climb(w, end_x, end_y) + up;
        const M3dWhom whom = Whom(f, w, end_x, end_y);
        const float place = whom == kPlace ? FitsPlace(w, end_x, end_y, NULL) : FitsHim(w, whom == kHim ? was.floor : f->who_floor, climb);
        want = isfinite(place) ? place : was.level, rule = whom == kHim ? "to him" : whom == kSomebody ? "to somebody" : "to a place";
        was.level = Glide(&was.glide, want, here, climb, left, moved);
        if (left <= 0) was.pans = 0, was.his = (float)f->him, was.climb = !f->him ? was.level : isfinite(here) ? here : was.climb;
    } else if (fresh && !about) {
        const float place = left <= 0 && Whom(f, w, x, y) == kSomebody ? FitsHim(w, f->who_floor, here) : FitsPlace(w, x, y, NULL);
        if (isfinite(place)) was.climb = place;
        want = was.level = was.climb, was.creep = was.glide.slope = 0;
    } else {
        was.level = fresh ? to : was.level + (went * (over > 0 && share > 0 ? 1 - share : 1) + rise * share) * was.his + rise * (1 - was.his);
        if (!fresh) was.level += M3dClamp((to - was.level) * (1 - expf(-way / kWay)), -kMakeUp * way, kMakeUp * way);
        /* So much is missing that the room is out of shape (a long way over an abyss that ended at him): the rest comes even when nothing moves, softly, if one sees him. */
        const float missing = him - was.level, much = fabsf(missing) - kFar, creep = !fresh && about && f->seen && much > 0 ? copysignf(fminf(kSoft * much, kFast), missing) : 0;
        was.creep = fresh ? 0 : was.creep + (creep - was.creep) * (1 - powf(0.92f, (float)f->frames));
        if (fabsf(was.creep) > 0.01f) was.level += was.creep * (float)f->frames, was.his += (1 - was.his) * fminf(1, kSoft * (float)f->frames);
        was.glide.slope = moved > 0 ? (was.level - old) / moved : 0;
    }
    s_why = (M3dCameraWhy){ want, rule, (int)x, (int)y, isfinite(here) ? here : 0 };
    was.room = f->room, was.x = f->scroll_x, was.y = f->scroll_y, was.about = his, was.his_x = f->x, was.his_y = f->y;
    return was.level;
}

/* How far below its place in the 2D picture the row `y` is seen on a floor at height `h`, in pixels of the map. */
static float Lower(const M3dCamera *c, float x, float y, float h)
{
    float sx, sy, depth;
    M3dProject(c, x, h, y + h, &sx, &sy, &depth);
    if (!(depth > c->distance / 4)) return 0;
    return (sy - c->half_h) / c->scale - M3dLeast(y - c->z, kLines / 2);
}

/* At the room's left and right borders the game's camera stops, and what is near the edge is drawn larger: the view goes on with the Boy horizontally
 * so he stays inside the picture. Up and down it never goes on with him: walking near a south wall would shift the camera's angle. But what is near is larger in the south too, and the last
 * rows of the room, its roofs and whoever leaves there, were below the picture, while in the north one saw more than in 2D. There the picture itself is held higher, as one holds a photograph:
 * at the southern border by so much that the room's last row lies where 2D shows it, from `kNear` pixels before it on gradually. Where only black lies in the south that would cost
 * the north its rows for nothing (`south`). Nothing in the picture changes its place or size. */
static void Follow(const M3dFilm *f, M3dCamera *c)
{
    enum { kSide = 24, kPast = 24, kFade = 40, kFoot = 30, kMost = 56, kNear = 64 };      /* pixels: his body beside the edge; from the picture's edge on he counts less, and no more; the status bar, before which his feet end */
    static float over_x, over_y;
    static int room = -1, was_x, was_y;
    float to_x = 0, to_y = 0;
    if (c->distance > 0 && f->world && !M3dEndlessOf(f->room)) {
        const float left = (float)(f->world->h - f->scroll_y - kLines);
        /* Only near it: a row far in the south lies behind the camera, and has no place in the picture. */
        if (left < kNear) to_y = Lower(c, c->x, (float)f->world->h, c->level) * M3dSmoothstep(1 - left / kNear) * f->world->south;
    }
    if (c->distance > 0 && f->boy && f->seen) {
        const float x = f->x - c->x, v = f->y - c->z, half = c->half_w / c->scale;
        /* A script that holds the camera and leaves him outside the picture wants something else to be seen (the head of the statue in 0x09): a little outside he counts no more. */
        const int held = f->to_x >= 0;
        const float out = fmaxf(fmaxf(fabsf(x) - half, fabsf(v) - kLines / 2) - (held ? 0 : kPast), 0), counts = fmaxf(0, 1 - out / (held ? kPast : kFade));
        const float s = c->distance / (c->distance - fminf(v, c->distance / 2)), edge = fmaxf(half - kSide, fabsf(x));
        if (fabsf(x) * s > edge) to_x = (x - copysignf(edge / s, x)) * counts;
        /* His feet stay above the status bar wherever the picture ends, unless 2D has them behind it, too: then as far as there. */
        if (v > 0) to_y = fmaxf(to_y, (Lower(c, f->x, f->y, f->floor) - fmaxf(kLines / 2 - kFoot - v, 0)) * counts);
    }
    to_y = M3dClamp(to_y, 0, kMost);
    const float way = (float)(abs(f->scroll_x - was_x) + abs(f->scroll_y - was_y));
    const float ease = room != f->room ? 1 : f->boy && f->seen ? 1 - powf(0.8f, (float)f->frames) : 1 - expf(-way / 40);
    over_x += (to_x - over_x) * ease, over_y += (to_y - over_y) * ease;
    room = f->room, was_x = f->scroll_x, was_y = f->scroll_y;
    c->x += over_x, c->half_h -= over_y * c->scale;
}

M3dCamera M3dCameraOf(const M3dFilm *f)
{
    M3dCamera c = { (float)(f->scroll_x + f->shake_x + 128), (float)(f->scroll_y + f->shake_y + kLines / 2), f->distance, (float)f->scale, (float)(f->wide * f->scale) / 2, (float)(kLines * f->scale) / 2, ViewLevel(f) };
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

void M3dTrackLeft(unsigned number, const M3dFilm *f)
{
    if (Track()) fprintf(Track(), "{\"n\":%u,\"room\":%d,\"flat\":\"left\",\"scroll\":[%d,%d],\"to\":[%d,%d],\"bright\":%.2f}\n", number, f->room, f->scroll_x + f->shake_x, f->scroll_y + f->shake_y, f->to_x, f->to_y, (double)f->bright);
}

static int Upwards(const void *a, const void *b) { const float d = *(const float *)a - *(const float *)b; return d < 0 ? -1 : d > 0; }

#define SEEN(i) (w->cover[i] ? w->high[i] : w->low[i])
/* Has the game painted something new at this place, or below it, whose top is drawn here? */
static int PaintedNear(const M3dWorld *w, const uint16_t *was, int cx, int cy)
{
    enum { kAside = 2, kAbove = 2, kTall = 10 };
    const int cells = w->cells_w * w->cells_h;
    for (int y = cy > kAbove ? cy - kAbove : 0; y <= cy + kTall && y < w->cells_h; y++)
        for (int x = cx > kAside ? cx - kAside : 0; x <= cx + kAside && x < w->cells_w; x++) {
            const int c = y * w->cells_w + x;
            if (w->bg1[c] != was[c] || w->bg2[c] != was[cells + c]) return 1;
        }
    return 0;
}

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
            const int i = gy * w->nodes_w + gx;
            if (gx < 0 || gy < 0 || gx >= w->nodes_w || gy >= w->nodes_h || fabsf(SEEN(i) - was.seen[i]) < kFar || PaintedNear(w, was.words, gx / 4, gy / 4)) continue;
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
    for (int j = 0; depth && j < kGrid; j++) for (int i = 0; i < kGrid; i++) {
        const float d = depth[(size_t)((2 * j + 1) * h / (2 * kGrid)) * (size_t)w + (size_t)((2 * i + 1) * w / (2 * kGrid))];
        if (d >= 1e8f || c->distance <= 0) continue;
        all[n++] = c->distance / d;
        if (i >= kGrid / 3 && i < kGrid - kGrid / 3 && j >= kGrid / 3 && j < kGrid - kGrid / 3) mid[m++] = c->distance / d;
    }
    qsort(all, (size_t)n, sizeof *all, Upwards), qsort(mid, (size_t)m, sizeof *mid, Upwards);
    fprintf(out, "{\"n\":%u,\"room\":%d,\"scroll\":[%d,%d],\"cam\":[%.2f,%.2f],\"level\":%.2f,\"want\":%.2f,\"rule\":\"%s\",\"at\":[%d,%d,%.0f],\"distance\":%.0f,\"size\":[%.3f,%.3f,%.3f,%.3f],\"bright\":%.2f,\"boy\":[%d,%d],\"to\":[%d,%d],\"way\":[%d,%d],\"jump\":[%d,%d,%d],\"who\":[",
            number, f->room, f->scroll_x, f->scroll_y, (double)c->x, (double)c->z, (double)c->level, (double)s_why.want, s_why.rule, s_why.x, s_why.y, (double)s_why.h, (double)c->distance,
            n ? (double)all[n / 20] : 0.0, n ? (double)all[n / 2] : 0.0, n ? (double)all[n - 1 - n / 20] : 0.0, m ? (double)mid[m / 2] : 0.0, (double)bright, f->boy, f->seen, f->to_x, f->to_y, f->way_x, f->way_y, jumped, jx, jy);
    for (int i = 0; i < actors; i++)
        fprintf(out, "%s[%u,%d,%d,%d,%d,%.2f,%.1f,%.2f,%.2f,%.3f,%d,%d]", i ? "," : "", a[i].id, a[i].x, a[i].y, a[i].z, a[i].plane, (double)a[i].floor, (double)a[i].row,
                (double)a[i].sx, (double)a[i].sy, (double)a[i].size, a[i].game, a[i].here);
    fprintf(out, "]}\n");
}
