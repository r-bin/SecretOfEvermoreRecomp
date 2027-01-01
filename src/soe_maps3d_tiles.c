/*
 * 3D maps: what somebody said about single tiles (docs/3d/tiles.md) and about the space of whole rooms
 * (docs/3d/shape-language.md). Someone looked at them; the general rule only guesses.
 */
#include "soe_maps3d_faces.h"

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const M3dTile kTiles[] = {
#include "soe_maps3d_tiles.inc"
};

const M3dTile *M3dTileOf(uint32_t graphic)
{
    size_t low = 0, high = sizeof kTiles / sizeof *kTiles;
    while (low < high) {
        const size_t mid = (low + high) / 2;
        if (kTiles[mid].graphic == graphic) return &kTiles[mid];
        if (kTiles[mid].graphic < graphic) low = mid + 1; else high = mid;
    }
    return NULL;
}

/* Graphics that hang over our heads (docs/3d/tiles/), sorted; the last one keeps an empty list a list. */
static const uint32_t kCanopy[] = {
#include "soe_maps3d_canopy.inc"
    0xFFFFFFFF
};

int M3dHangs(uint32_t graphic)
{
    size_t low = 0, high = sizeof kCanopy / sizeof *kCanopy;
    while (low < high) { const size_t mid = (low + high) / 2; if (kCanopy[mid] < graphic) low = mid + 1; else high = mid; }
    return low < sizeof kCanopy / sizeof *kCanopy && kCanopy[low] == graphic && graphic != 0xFFFFFFFF;
}

/* What every other graphic is, for naming the parts of a room, sorted. */
enum { kSpans = 128 };
static const struct { uint32_t graphic; uint8_t says; } kSays[] = {
#include "soe_maps3d_says.inc"
    { 0xFFFFFFFF, kSaysNothing }
};

static int Says(uint32_t graphic)
{
    size_t low = 0, high = sizeof kSays / sizeof *kSays;
    while (low < high) { const size_t mid = (low + high) / 2; if (kSays[mid].graphic < graphic) low = mid + 1; else high = mid; }
    return low < sizeof kSays / sizeof *kSays && kSays[low].graphic == graphic ? kSays[low].says : kSaysNothing;
}

int M3dSays(uint32_t graphic) { const int says = Says(graphic) & ~kSpans; return says == kSaysCrown ? kSaysNothing : says; }
int M3dSpans(uint32_t graphic) { return !!(Says(graphic) & kSpans); }
int M3dHangsOn(uint32_t graphic) { return Says(graphic) == kSaysCrown; }

static const M3dRough kRough[] = {
#include "soe_maps3d_rough.inc"
};

/* The lines of a room are asked for again and again, some for every node of it: so each knows the next one, and nobody walks through the other
 * thousands. That walk was a third of what measuring a room took, in some two thirds. */
enum { kLines = sizeof kRough / sizeof *kRough, kTried = 1024 /* more of them, while one tries */ };
static const M3dRough *s_rough = kRough;
static uint16_t s_line[256], s_after[kLines + kTried];      /* a room's first line, and the next of the same room after each: + 1, 0 for none */
_Static_assert(kLines + kTried < 65535, "a line's number has 16 bits");

/* ---- lines to try ---- */

/* `1 << 2 | 1 << 3`, `16`, `-8`. */
static int Number(const char **at)
{
    int all = 0;
    for (;;) {
        char *end;
        long v = strtol(*at, &end, 0);
        if (end == *at) break;
        *at = end + strspn(end, " ");
        if (!strncmp(*at, "<<", 2)) v <<= strtol(*at + 2, &end, 0), *at = end + strspn(end, " ");
        all |= (int)v;
        if (**at != '|') break;
        ++*at;
    }
    return all;
}

/* SOE_MAPS3D_ROUGH=<file>: the lines of a copy of soe_maps3d_rough.inc instead of the built in ones, so that one can try a line without building. */
static int ReadLines(const char *file)
{
    static const char *const kName[] = {
    "Tall", "Drop", "Low", "Face", "Picture", "Sky", "Sparks", "Flat", "Cliff", "Level", "Ramp", "RampEast", "RampWest", "Grass", "Rock", "Thing",
    "RampNorthWest", "RampNorthEast", "Pipe", "Foot", "Tar", "Post", "Plane", "Shade", "Pit", "Hall", "Side", "Cut", "Edge", "Gap", "Window",
    "Block", "Card", "Grate", "Well", "Tube", "Giant", "Shell", "Leg", "Limb", "Shine", "Beam", "Acid", "Tree", "Heaven", "Lit", "Slit", "Ball", "Rod", "Slab", "Blaze", "Endless", "Screen", "Mirror"
    };
    _Static_assert(sizeof kName / sizeof *kName == kRoughMirror + 1, "kName has the kinds of the enum, in its order");
    static M3dRough tried[kLines + kTried];
    char text[512];
    int n = 0;
    FILE *f = fopen(file, "r");
    if (!f) { fprintf(stderr, "[maps3d] cannot read %s\n", file); return kLines; }
    while (n < kLines + kTried && fgets(text, sizeof text, f)) {
        const char *at = text + strspn(text, " ");
        /* Some rows of the file hold two or three lines. */
        for (; *at == '{' && n < kLines + kTried; at += strspn(at, "}, ")) {
            char name[32];
            int v[8] = { 0 }, count = 1, kind = -1;
            at++, v[0] = Number(&at);
            if (sscanf(at, ", kRough%31[A-Za-z]", name) != 1) break;
            for (int k = 0; k < (int)(sizeof kName / sizeof *kName); k++) if (!strcmp(kName[k], name)) kind = k;
            at = strstr(at, name) + strlen(name);
            while (count < 8 && *(at += strspn(at, " ")) == ',') at++, v[count++] = Number(&at);
            if (kind < 0) { fprintf(stderr, "[maps3d] no such line: kRough%s\n", name); continue; }
            tried[n++] = (M3dRough){ (uint8_t)v[0], (uint8_t)kind, (int16_t)v[1], (int16_t)v[2], (int16_t)v[3], (int16_t)v[4], (int16_t)v[5], (uint8_t)v[6] };
        }
    }
    fclose(f);
    s_rough = tried;
    return n;
}

static void ReadSpace(const char *file);
static void LinkLines(void)
{
    static int done;
    if (done) return;
    const char *file = getenv("SOE_MAPS3D_ROUGH");
    for (int k = (file && *file ? ReadLines(file) : kLines) - 1; k >= 0; k--) s_after[k] = s_line[s_rough[k].room], s_line[s_rough[k].room] = (uint16_t)(k + 1);
    const char *space = getenv("SOE_MAPS3D_SHAPES");
    if (space && *space) ReadSpace(space);
    done = 1;
}

const M3dRough *M3dRoughOf(int room, int *next)
{
    LinkLines();
    if (room < 0 || room > 255) return NULL;
    int k = *next ? s_after[*next - 1] : s_line[room];
    while (k && M3dBareLine(&s_rough[k - 1])) k = s_after[k - 1];
    if (!k) return NULL;
    *next = k;
    return &s_rough[k - 1];
}

/* ---- the space of a room ---------------------------------------------------------------------- */

enum { kFloorAt, kPoolAt, kWallOn, kRampAlong, kBankUp, kDomeOver, kConeOver, kEmpty, kThingOn, kPanelOn, kPlaneOn, kBackOn, kSideOn };

/* One entry of a shape.json. `v`: floor, pool: height; wall: base, height; ramp: x, y, height of both ends; bank: height;
 * dome and cone: x and y of the peak, base, top; an upright thing: base, the row of its foot, how high it is; a panel: as a ramp, and in `feet` how far it bows; a plane: the same, for
 * the room's own walls and rims; a back: two columns, a row, the height there and that at its foot; a side: a column, two
 * rows with their heights, how far it reaches down.
 * `layers`: 1 BG1, 2 BG2, 4 a tree's crown, 8 painted on BG2 but no ground, 16 an animal or a person, 32 a roof someone stands on. A wall's further numbers: how deep the block behind it
 * is, how high at its back, 1 for a top nobody painted. */
typedef struct Described { uint8_t room, kind, layers; uint32_t area; uint16_t areas; uint32_t foot; uint16_t feet; float v[6]; uint8_t when[2]; } Described;      /* when: M3dShapeNow */
typedef struct Clean { uint8_t room; uint16_t cell, clean; } Clean;
#include "soe_maps3d_shapes.inc"

#define MANY(a) (sizeof (a) / sizeof *(a))
/* The tables in use: the built in ones, or those of a file. */
static struct { const int16_t *point; const Described *said; const Clean *clean; const uint8_t *sunny, *partly; const M3dFaceSaid *face; size_t saids, cleans, sunnies, partlies, faces; }
    s_space = { kPoints, kDescribed, kClean, kSunny, kPartly, kFaces, MANY(kDescribed), MANY(kClean), MANY(kSunny), MANY(kPartly), MANY(kFaces) };

/* The next numbers of a row, whatever brackets and commas lie between them; how many there were before the row ended. */
static int Values(const char **at, float *v, int most)
{
    int n = 0;
    while (n < most) {
        char *end;
        *at += strspn(*at, "{}, ");
        const double value = **at == '0' && (*at)[1] == 'x' ? (double)strtol(*at, &end, 16) : strtod(*at, &end);
        if (end == *at) break;
        v[n++] = (float)value, *at = end;
    }
    return n;
}

/* SOE_MAPS3D_SHAPES=<file>: what `tools/renderer/rooms/shapes.mts --out <file>` wrote, instead of the built in soe_maps3d_shapes.inc: one tries a shape.json without building, and several people try theirs at once. */
static void ReadSpace(const char *file)
{
    static const char *const kName[] = { "FloorAt", "PoolAt", "WallOn", "RampAlong", "BankUp", "DomeOver", "ConeOver", "Empty", "ThingOn", "PanelOn", "PlaneOn", "BackOn", "SideOn" };
    static const char *const kTable[] = { "kPoints[", "kDescribed[", "kClean[", "kSunny[", "kPartly[", "kFaces[" };
    _Static_assert(MANY(kName) == kSideOn + 1, "kName has the kinds of the enum, in its order");
    FILE *f = fopen(file, "rb");
    long size = 0;
    if (!f || fseek(f, 0, SEEK_END) || (size = ftell(f)) <= 0 || fseek(f, 0, SEEK_SET)) { fprintf(stderr, "[maps3d] cannot read %s\n", file); if (f) fclose(f); return; }
    char *text = malloc((size_t)size + 1);
    size_t rows = 1, points = 0;
    if (!text || fread(text, 1, (size_t)size, f) != (size_t)size) { fprintf(stderr, "[maps3d] cannot read %s\n", file); fclose(f), free(text); return; }
    fclose(f), text[size] = 0;
    for (long i = 0; i < size; i++) rows += text[i] == '\n';
    /* Kept until the program ends, like the tables they stand for. */
    int16_t *point = malloc((size_t)size * sizeof *point);
    Described *said = calloc(rows, sizeof *said);
    Clean *clean = calloc(rows, sizeof *clean);
    M3dFaceSaid *face = calloc(rows, sizeof *face);
    uint8_t *flags = calloc(2, 256);
    if (!point || !said || !clean || !face || !flags) { free(text), free(point), free(said), free(clean), free(face), free(flags); return; }
    size_t saids = 0, cleans = 0, faces = 0, flag[2] = { 0 };
    int table = -1;
    for (char *line = text, *next; line && *line; line = next) {
        float v[20 + 2 * kM3dFaceAir];
        next = strchr(line, '\n');
        if (next) *next++ = 0;
        const char *at = line;
        if (!strncmp(line, "static const", 12)) {
            for (int k = 0; k < (int)MANY(kTable); k++) if (strstr(line, kTable[k])) table = k;
            if (table != 3 && table != 4) continue;
            at = strchr(line, '{');
            for (int n = 0; at && n < 256 && Values(&at, v, 1); n++) flags[(table - 3) * 256 + n] = (uint8_t)v[0], flag[table - 3]++;
        } else if (table == 0) {
            for (int n; (n = Values(&at, v, 24)) > 0;) for (int k = 0; k < n; k++) point[points++] = (int16_t)v[k];
        } else if (*line != '{') continue;
        else if (table == 1 && Values(&at, v, 1) == 1) {
            char name[24];
            int kind = -1;
            if (sscanf(at, ", k%23[A-Za-z]", name) != 1) continue;
            for (int k = 0; k < (int)MANY(kName); k++) if (!strcmp(kName[k], name)) kind = k;
            at = strchr(at, 'k') + 1 + strlen(name);
            Described d = { .room = (uint8_t)v[0], .kind = (uint8_t)kind };
            if (kind < 0 || Values(&at, v, 5) != 5) { fprintf(stderr, "[maps3d] %s: a row nobody understands: %s\n", file, line); continue; }
            d.layers = (uint8_t)v[0], d.area = (uint32_t)v[1], d.areas = (uint16_t)v[2], d.foot = (uint32_t)v[3], d.feet = (uint16_t)v[4];
            /* A row that says when it holds has all six of its numbers before that. */
            const int n = Values(&at, v, 8);
            for (int k = 0; k < n; k++) if (k < 6) d.v[k] = v[k]; else d.when[k - 6] = (uint8_t)v[k];
            said[saids++] = d;
        } else if (table == 2 && Values(&at, v, 3) == 3) clean[cleans++] = (Clean){ (uint8_t)v[0], (uint16_t)v[1], (uint16_t)v[2] };
        else if (table == 5) {
            const int n = Values(&at, v, 20 + 2 * kM3dFaceAir);
            if (n < 18) continue;
            M3dFaceSaid *q = &face[faces++];
            q->room = (uint8_t)v[0], q->how = (uint32_t)v[1];
            for (int k = 0; k < 12; k++) q->at[k / 3][k % 3] = (int16_t)v[2 + k];
            for (int k = 0; k < 4; k++) q->paint[k] = (int16_t)v[14 + k];
            for (int k = 0; k < 2 * kM3dFaceAir; k++) q->air[k] = q->how & kFaceOutline ? (int16_t)v[18 + k] : 0;
            for (int k = 0; k < 2; k++) q->when[k] = n == 20 + 2 * kM3dFaceAir ? (uint8_t)v[18 + 2 * kM3dFaceAir + k] : 0;
        }
    }
    free(text);
    s_space.point = point, s_space.said = said, s_space.saids = saids, s_space.clean = clean, s_space.cleans = cleans, s_space.face = face, s_space.faces = faces;
    s_space.sunny = flags, s_space.sunnies = flag[0], s_space.partly = flags + 256, s_space.partlies = flag[1];
    fprintf(stderr, "[maps3d] %s: %zu shapes, %zu points, %zu faces, %zu clean cells\n", file, saids, points / 2, faces, cleans);
}

static int Inside(const Described *d, float x, float y)
{
    const int16_t *p = s_space.point + d->area * 2;
    int in = 0;
    for (int i = 0, j = d->areas - 1; i < d->areas; j = i++) {
        const float xi = p[i * 2], yi = p[i * 2 + 1], xj = p[j * 2], yj = p[j * 2 + 1];
        if ((yi > y) != (yj > y) && x < (xj - xi) * (y - yi) / (yj - yi) + xi) in = !in;
    }
    return in;
}

/* 0 at the peak, 1 at the outline, along the line from the peak through the place. */
static float Share(const Described *d, float x, float y)
{
    const int16_t *p = s_space.point + d->area * 2;
    const float dx = x - d->v[0], dy = y - d->v[1];
    float best = INFINITY;
    for (int i = 0, j = d->areas - 1; i < d->areas; j = i++) {
        const float ex = (float)(p[j * 2] - p[i * 2]), ey = (float)(p[j * 2 + 1] - p[i * 2 + 1]), det = ex * dy - ey * dx;
        if (fabsf(det) < 1e-6f) continue;
        const float wx = (float)p[i * 2] - d->v[0], wy = (float)p[i * 2 + 1] - d->v[1], t = (ex * wy - ey * wx) / det, u = (dx * wy - dy * wx) / det;
        if (t > 0 && u >= 0 && u <= 1 && t < best) best = t;
    }
    return best == INFINITY ? 0 : fminf(1, 1 / best);
}

/* The height an entry gives a place, NAN if it says nothing about it. */
static float HeightAt(const Described *d, float x, float y)
{
    if (d->areas && !Inside(d, x, y)) return NAN;
    const float *v = d->v;
    if (d->kind == kFloorAt || d->kind == kPoolAt || d->kind == kEmpty) return v[0];
    if (d->kind == kThingOn) return v[0] + M3dClamp(v[1] - y, 0, v[2]);
    if (d->kind == kRampAlong) {
        const float dx = v[3] - v[0], dy = v[4] - v[1], t = ((x - v[0]) * dx + (y - v[1]) * dy) / (dx * dx + dy * dy);
        return v[2] + (v[5] - v[2]) * M3dClamp(t, 0, 1);
    }
    if (d->kind == kDomeOver || d->kind == kConeOver) {
        const float t = Share(d, x, y);
        return v[2] + (v[3] - v[2]) * (d->kind == kConeOver ? 1 - t : sqrtf(1 - t * t));
    }
    for (int i = 0; d->kind == kWallOn && i + 1 < d->feet; i++) {
        const int16_t *p = s_space.point + (d->foot + i) * 2;
        if (x < p[0] || x >= p[2]) continue;
        const float up = (float)p[1] + (float)(p[3] - p[1]) * (x - (float)p[0]) / (float)(p[2] - p[0]) - y;
        if (up > 0 && up <= v[1]) return v[0] + up;
    }
    return NAN;
}

/* The box of an entry's outline, x0 y0 x1 y1 in pixels; the whole world where it has none. */
static void Outline(const M3dWorld *w, const Described *d, float box[4])
{
    const int points = d->areas ? d->areas : d->kind == kWallOn ? d->feet : 0;
    const int16_t *p = s_space.point + (d->areas ? d->area : d->foot) * 2;
    box[0] = box[1] = 0, box[2] = (float)w->w, box[3] = (float)w->h;
    for (int i = 0; i < points; i++) {
        const float x = p[i * 2], y = p[i * 2 + 1], up = d->areas ? 0 : d->v[1];
        box[0] = i ? fminf(box[0], x) : x, box[2] = i ? fmaxf(box[2], x) : x, box[1] = i ? fminf(box[1], y - up) : y - up, box[3] = i ? fmaxf(box[3], y) : y;
    }
}

/* The nodes an entry can say something about, moved by `by` pixels, with the ends left out. */
static void Reach(const M3dWorld *w, const Described *d, const int by[2], int box[4])
{
    float at[4];
    Outline(w, d, at);
    for (int k = 0; k < 4; k++) box[k] = (int)M3dClamp(floorf((at[k] + (float)by[k & 1]) / kM3dNode) + (k < 2 ? -1 : 2), 0, (float)(k & 1 ? w->nodes_h : w->nodes_w));
}

/* Everywhere this entry is in the world now: once, but for a ground that repeats (M3dEndlessPlaces), and nowhere while the object it speaks of is in another state. */
static int Places(const M3dRough *endless, const M3dWorld *w, const Described *d, int at[kM3dMostPlaces][2])
{
    float box[4];
    if (!M3dShapeNow(w, d->when)) return 0;
    Outline(w, d, box);
    return M3dEndlessPlaces(endless, w, (int)box[0], (int)box[1], (int)box[2], (int)box[3], at);
}

/* The table of clean cells counts in the map's own; which cell of the world that is, and -1 beyond it. */
static int CellAt(const M3dWorld *w, int cell, const int by[2])
{
    const int x = cell % w->map_w + by[0] / 16, y = cell / w->map_w + by[1] / 16;
    return x >= 0 && y >= 0 && x < w->cells_w && y < w->cells_h ? y * w->cells_w + x : -1;
}

/* The next clean cell of this room: which cell of the world it is, and how far, in nodes, the one with the same ground lies from it. next: a row of the table, one of its places. */
static const Clean *Cleaned(const M3dWorld *w, const M3dRough *endless, size_t next[2], int *cell, int *far)
{
    for (; next[0] < s_space.cleans; next[0]++, next[1] = 0) {
        const Clean *k = &s_space.clean[next[0]];
        if (k->room != w->room) continue;
        const int c = k->cell & 0x7FFF, x = c % w->map_w * 16, y = c / w->map_w * 16;
        int at[kM3dMostPlaces][2];
        const size_t places = (size_t)M3dEndlessPlaces(endless, w, x, y, x + 16, y + 16, at);
        while (next[1] < places) {
            const int *by = at[next[1]++], from = CellAt(w, c, by), to = CellAt(w, k->clean & 0x7FFF, by);
            if (from < 0 || to < 0) continue;
            *cell = from, *far = (to / w->cells_w - from / w->cells_w) * 4 * w->nodes_w + (to % w->cells_w - from % w->cells_w) * 4;
            return k;
        }
    }
    return NULL;
}

/* The ground under what is painted on BG2 and is none: the nearest floor beside it a whole number of cells away. Between a shore and dry land it is land, unless more sides are wet than dry:
 * below a crown beside a brook a square of water lay in the sand (0x06). */
static void Beneath(M3dWorld *w)
{
    const int gw = w->nodes_w, gh = w->nodes_h;
    static const int kX[4] = { 1, -1, 0, 0 }, kY[4] = { 0, 0, -1, 1 };
    for (int i = 0; i < gw * gh; i++) {
        if (!(w->meant[i] & 4)) continue;
        for (int loose = 0; loose < 2 && !w->beside[i]; loose++) {
            int near[2] = { 48 + 4, 48 + 4 }, to[2] = { 0, 0 }, sides[2] = { 0, 0 };      /* dry, wet */
            for (int k = 0; k < 4; k++)
                for (int d = 4; d <= 48; d += 4) {
                    const int x = i % gw + kX[k] * d, y = i / gw + kY[k] * d, j = y * gw + x;
                    if (x < 0 || y < 0 || x >= gw || y >= gh) break;
                    if (w->meant[j] & 4 || (!loose && (!w->walk[j] || w->cover[j]))) continue;
                    const M3dTile *lies = w->tile2[(y >> 2) * w->cells_w + (x >> 2)];
                    const int wet = lies && lies->stands == kWater;
                    sides[wet]++;
                    if (d < near[wet]) near[wet] = d, to[wet] = j - i;
                    break;
                }
            if (sides[0] || sides[1]) w->beside[i] = to[sides[1] > sides[0] || !sides[0]];
        }
    }
}

int M3dShapePartly(int room)
{
    LinkLines();
    for (size_t i = 0; i < s_space.partlies; i++) if (s_space.partly[i] == room) return 1;
    return 0;
}

int M3dShapeKnown(int room)
{
    LinkLines();
    for (size_t k = 0; k < s_space.saids; k++) if (s_space.said[k].room == room) return 1;
    return 0;
}

/* One flat colour is the shadow of what stands beside it. Where it goes on to the map's edge, or is as large as a cave, it is the nothing round the room, and part of the room. */
static void Nothing(M3dWorld *w)
{
    enum { kLarge = 64 /* cells */ };
    const int cw = w->cells_w, n = cw * w->cells_h;
    int *todo = malloc((size_t)n * sizeof *todo);
    uint8_t *seen = calloc((size_t)n, 1);
#define DARK(C) (w->says[0][C] == kSaysShade || w->says[1][C] == kSaysShade)
    for (int first = 0; todo && seen && first < n; first++) {
        if (seen[first] || !DARK(first)) continue;
        int end = 0, edge = 0;
        todo[end++] = first, seen[first] = 1;
        for (int k = 0; k < end; k++) {
            const int c = todo[k], x = c % cw, beside[4] = { x ? c - 1 : -1, x + 1 < cw ? c + 1 : -1, c - cw, c + cw < n ? c + cw : -1 };
            for (int d = 0; d < 4; d++) if (beside[d] < 0) edge = 1; else if (!seen[beside[d]] && DARK(beside[d])) seen[beside[d]] = 1, todo[end++] = beside[d];
        }
        for (int k = 0; (edge || end > kLarge) && k < end; k++) for (int l = 0; l < 2; l++) if (w->says[l][todo[k]] == kSaysShade) w->says[l][todo[k]] = kSaysRoom;
    }
#undef DARK
    free(todo), free(seen);
}

int M3dShapeNow(const M3dWorld *w, const uint8_t when[2]) { return !when[0] || (when[0] <= kM3dMostObjects && w->shown[when[0] - 1] == when[1]); }

uint32_t M3dShapeAsks(int room, const uint8_t *shown)
{
    static int known = -1;
    static uint8_t asked[kM3dMostObjects];
    uint32_t is = 0;
    if (known != room) {
        LinkLines();
        known = room, memset(asked, 0, sizeof asked);
        for (size_t k = 0; k < s_space.saids; k++) if (s_space.said[k].room == room && s_space.said[k].when[0] && s_space.said[k].when[0] <= kM3dMostObjects) asked[s_space.said[k].when[0] - 1] = 1;
        for (size_t k = 0; k < s_space.faces; k++) if (s_space.face[k].room == room && s_space.face[k].when[0] && s_space.face[k].when[0] <= kM3dMostObjects) asked[s_space.face[k].when[0] - 1] = 1;
    }
    for (int k = 0; k < kM3dMostObjects; k++) if (asked[k]) is = is * 31 + (uint32_t)(shown[k] + 1);
    return is;
}

int M3dShapeRoom(M3dWorld *w, int room)
{
    Nothing(w);
    LinkLines();
    const int n = w->nodes_w * w->nodes_h, part = M3dShapePartly(room);
    const M3dRough *endless = M3dEndlessOf(room);
    int any = 0;
    w->partly = 0;
    memset(w->meant, 0, (size_t)n), memset(w->beside, 0, (size_t)n * sizeof *w->beside);      /* also of a room nobody described: M3dHallBehind adds to them */
    for (size_t k = 0; k < s_space.saids; k++) {
        Described entry = s_space.said[k], *d = &entry;
        if (d->room != room || d->kind == kBankUp || d->kind >= kPanelOn) continue;      /* a bank is what the general rule makes anyway */
        /* A BG1 that scrolls by itself (bushes before a street) lies over other places at every step: only BG2 has a shape. */
        if (w->apart && !((entry.layers &= 0xFE) & 2)) continue;
        if (!any) for (int i = 0; i < n; i++) w->said[0][i] = w->said[1][i] = NAN;
        any = 1;
        int box[4], by[kM3dMostPlaces][2];
        for (int more = Places(endless, w, d, by) - 1; more >= 0; more--)
        for (int at = (Reach(w, d, by[more], box), 0); at < (box[2] - box[0]) * (box[3] - box[1]); at++) {
            const int i = (box[1] + at / (box[2] - box[0])) * w->nodes_w + box[0] + at % (box[2] - box[0]);
            const float h = HeightAt(d, (float)(i % w->nodes_w * kM3dNode + kM3dNode / 2 - by[more][0]), (float)(i / w->nodes_w * kM3dNode + kM3dNode / 2 - by[more][1]));
            if (isnan(h)) continue;
            if (d->kind == kThingOn && d->layers & 16 && !isnan(w->said[1][i])) continue;      /* it sits on what is said already: a roof goes on under a dove */
            if (d->kind == kThingOn) {
                /* Its outline is generous: only what no tile calls ground belongs to it. A crown (4) is one piece, on its
                 * own tree's foot, also where its tiles would hang at the usual height. */
                const int cell = (i / w->nodes_w >> 2) * w->cells_w + (i % w->nodes_w >> 2);
                const M3dTile *one = w->tile1[cell], *two = w->tile2[cell];
                /* A script took it away: other tiles lie here, one walks over them, and nobody calls them a thing. The sand where a rock was can be drawn over people (0x06). */
                if (d->layers & 1 && !(d->layers & 4) && !one && w->walk[i] && w->changed[cell] & kM3dLooks && !M3dBareUp(w, i)) continue;
                if (d->layers & 1 && w->cover[i] && (!one || one->stands == kStands || (d->layers & 4 && one->stands == kHangs))) w->said[1][i] = h, w->meant[i] = part ? w->meant[i] & ~1 : w->meant[i] | (uint8_t)(1 | (d->layers & 4 ? 64 : 0));
                if ((d->layers & 7) == 6) {                 /* leaves on BG2: up to the rest of the crown, open ground below */
                    if (isnan(w->said[0][i])) w->said[0][i] = w->level[i];
                    w->said[1][i] = h, w->meant[i] |= 7 | (w->cover[i] ? 0 : 8), w->cover[i] = 1;
                } else if (d->layers & 2 && !w->cover[i] && two && two->stands == kStands) w->said[0][i] = h, w->meant[i] |= 2;
                continue;
            }
            if (d->layers & 8) {                      /* the ground goes on under it: what it was said to be before */
                if (!w->cover[i]) w->meant[i] |= 8, w->cover[i] = 1;
                if (d->layers & 2) w->meant[i] |= 4;     /* BG2's half too where BG1 has some of it */
                w->said[1][i] = h, w->meant[i] |= 1;
                continue;
            }
            if (d->layers & 2 && w->meant[i] & 8) w->meant[i] &= 2, w->cover[i] = 0;
            /* Who walks behind a thing on BG1 stands on BG2's floor; on a bridge over sunken water, on the bridge. */
            if (d->layers & 2) w->said[0][i] = h, w->meant[i] = (uint8_t)((w->meant[i] & ~2) | ((d->layers & 31) == 2 ? 2 : 0));      /* said for BG2 alone it beats the tile's own entry, as for BG1 */
            if (d->layers & 1) w->said[1][i] = h, w->meant[i] = (uint8_t)((w->meant[i] & 2) | ((d->layers & 31) == 1));
            /* Between terraces the lines say how high each floor lies, and what no description names (moss) rises from there. */
            if (w->walk[i] && !w->terraces && (d->layers & 2 || w->said[0][i] < -1) && (d->kind == kFloorAt || d->kind == kRampAlong)) w->level[i] = h;
        }
    }
    /* Clean cells count in a room without a shape, too: they were left out without a word. */
    for (size_t k = 0; part && !any && k < s_space.cleans; k++) {
        if (s_space.clean[k].room != room) continue;
        for (int i = 0; i < n; i++) w->said[0][i] = w->said[1][i] = NAN;
        any = 1;
    }
    if (any) Beneath(w);
    const Clean *clean;
    size_t next[2] = { 0, 0 };
    for (int cell, far; any && (clean = Cleaned(w, endless, next, &cell, &far)) != NULL;) {
        const int hidden = clean->cell >> 15, under = clean->clean >> 15, x = cell % w->cells_w * 4, y = cell / w->cells_w * 4;
        for (int i = 0; i < 16; i++) {
            const int node = (y + (i >> 2)) * w->nodes_w + x + (i & 3);
            if (under) w->beside[node] = far;      /* only where a face takes a dot away */
            else if (!(w->meant[node] & 4) && !hidden) w->meant[node] |= 16, w->beside[node] = far;
            else if (hidden && w->meant[node] & 4) w->beside[node] = far;      /* behind a wall */
        }
    }
    if (any) M3dBareShape(w);
    if (!any || !part) return any;
    for (int i = 0; i < n; i++) if (!(w->meant[i] & 1)) w->said[1][i] = NAN;       /* above the ground only what a shape says of BG1 alone: a roof keeps its height when the ground below it gets one */
    memset(w->meant, 0, (size_t)n);          /* the general rules ask it, too, and mean their own marks */
    w->partly = 1;
    return 0;
}

void M3dShapePart(M3dWorld *w)
{
    LinkLines();
    for (int i = 0; w->partly && i < w->nodes_w * w->nodes_h; i++) {
        const float low = w->said[0][i], high = w->said[1][i];
        if (!isnan(low)) w->low[i] = low;
        if (!isnan(high) && w->cover[i]) w->high[i] = high;
        if (!isnan(low) && (!w->cover[i] || w->high[i] < low)) w->high[i] = low;
    }
    /* A painted shadow, too: only the marks of the general rules are kept above, and they know of none. */
    const M3dRough *endless = M3dEndlessOf(w->room);
    const Clean *clean;
    size_t next[2] = { 0, 0 };
    for (int cell, far; w->partly && (clean = Cleaned(w, endless, next, &cell, &far)) != NULL;) {
        if (clean->cell >> 15 || clean->clean >> 15) continue;       /* the marked ones: M3dShapeRoom */
        for (int i = 0; i < 16; i++) {
            const int node = (cell / w->cells_w * 4 + (i >> 2)) * w->nodes_w + cell % w->cells_w * 4 + (i & 3);
            if (!(w->meant[node] & 16)) w->meant[node] |= 128, w->beside[node] = far;
        }
    }
}

void M3dShapeStands(M3dWorld *w, int room)
{
    const int nodes = w->nodes_w * w->nodes_h;
    LinkLines();
    for (size_t k = 0; k < s_space.saids; k++) {
        const Described *d = &s_space.said[k];
        int box[4], by[kM3dMostPlaces][2];
        if (d->room != room || !(d->layers & 32)) continue;
        for (int more = Places(M3dEndlessOf(room), w, d, by) - 1; more >= 0; more--) {
        Reach(w, d, by[more], box);
        int in = 0, bare = 0;      /* one that is nearly all hidden is that of the thing, a plateau with something on it goes on */
        for (int turn = 0; turn < 2; turn++)
            for (int y = box[1]; y < box[3]; y++)
                for (int x = box[0]; x < box[2]; x++) {
                    const float h = HeightAt(d, (float)(x * kM3dNode + kM3dNode / 2 - by[more][0]), (float)(y * kM3dNode + kM3dNode / 2 - by[more][1]));
                    if (isnan(h)) continue;
                    const int gone = M3dBareCell(w, (y >> 2) * w->cells_w + (x >> 2));
                    if (!turn) { in++, bare += gone; continue; }
                    if (gone && bare * 4 > in * 3) continue;
                    const int i = y * w->nodes_w + x;
                    if (!w->unheld && (w->unheld = malloc((size_t)nodes * sizeof *w->unheld)) != NULL) for (int k = 0; k < nodes; k++) w->unheld[k] = NAN;
                    if (w->unheld && isnan(w->unheld[i])) w->unheld[i] = w->level[i];
                    w->level[i] = h;
                }
        }
    }
}

int M3dShapeAlive(int room, float x, float y)
{
    LinkLines();
    for (size_t k = 0; k < s_space.saids; k++)
        if (s_space.said[k].room == room && s_space.said[k].kind == kThingOn && s_space.said[k].layers & 16 && Inside(&s_space.said[k], x, y)) return 1;
    return 0;
}

int M3dShapeBlock(int room, int *next, M3dBlock *b)
{
    LinkLines();
    for (size_t k = (size_t)*next; k < s_space.saids; k++) {
        const Described *d = &s_space.said[k];
        if (d->room != room || d->kind != kWallOn || d->v[2] <= 0 || d->feet < 2) continue;
        const int16_t *p = s_space.point + d->foot * 2, *q = p + (d->feet - 1) * 2;
        *b = (M3dBlock){ p[0], q[0], p[1], d->v[0], d->v[1], d->v[2], d->v[3], d->v[4] > 0 };
        *next = (int)k + 1;
        return 1;
    }
    return 0;
}

int M3dShapePanel(int room, int *next, M3dPanel *p)
{
    LinkLines();
    for (size_t k = (size_t)*next; k < s_space.saids; k++) {
        const Described *d = &s_space.said[k];
        const int alive = d->kind == kThingOn && d->layers & 16;
        if (d->room != room || !(alive || d->kind == kPanelOn || d->kind == kPlaneOn)) continue;
        *p = (M3dPanel){ .layers = d->layers & 3, .points = d->areas, .point = s_space.point + d->area * 2, .bow = alive ? 0 : d->feet, .alive = alive, .plane = d->kind == kPlaneOn };
        if (alive) p->at[1] = d->v[1], p->at[2] = d->v[0], p->up[1] = -1;
        else {
            const float dx = d->v[3] - d->v[0], dy = d->v[4] - d->v[1], n = (d->v[5] - d->v[2]) / (dx * dx + dy * dy);
            p->at[0] = d->v[0], p->at[1] = d->v[1], p->at[2] = d->v[2], p->up[0] = dx * n, p->up[1] = dy * n;
        }
        *next = (int)k + 1;
        return 1;
    }
    return 0;
}

int M3dShapeSolid(int room, int next[2], M3dSolid *p)
{
    LinkLines();
    for (size_t k = (size_t)next[0]; k < s_space.saids; k++, next[0]++, next[1] = 0) {
        const Described *d = &s_space.said[k];
        const int16_t *a = s_space.point + d->area * 2, *f = s_space.point + d->foot * 2;
        const float *v = d->v;
        const int i = next[1];
        if (d->room != room) continue;
        if (d->kind == kWallOn && !d->areas && i + 1 < d->feet) {
            for (int c = 0; c < 4; c++) { const int e = (i + (c == 1 || c == 2)) * 2; p->at[c][0] = f[e], p->at[c][1] = (float)f[e + 1] + v[0], p->at[c][2] = v[0] + (c < 2 ? v[1] : 0); }
            p->corners = 4, next[1]++;
            return 1;
        }
        if (d->kind == kConeOver && i < d->areas) {
            for (int c = 0; c < 2; c++) { const int e = (i + c) % d->areas * 2; p->at[c][0] = a[e], p->at[c][1] = (float)a[e + 1] + v[2], p->at[c][2] = v[2]; }
            p->at[2][0] = v[0], p->at[2][1] = v[1] + v[3], p->at[2][2] = v[3], p->corners = 3, next[1]++;
            return 1;
        }
        if ((d->kind == kFloorAt || d->kind == kRampAlong) && d->areas && d->areas <= kM3dSolidCorners && !i) {
            Described whole = *d;
            whole.areas = 0;
            for (int c = 0; c < d->areas; c++) { const float h = HeightAt(&whole, a[c * 2], a[c * 2 + 1]); p->at[c][0] = a[c * 2], p->at[c][1] = (float)a[c * 2 + 1] + h, p->at[c][2] = h; }
            p->corners = d->areas, next[1]++;
            return 1;
        }
    }
    return 0;
}

int M3dShapeSunny(int room)
{
    LinkLines();
    for (size_t i = 0; i < s_space.sunnies; i++) if (s_space.sunny[i] == room) return 1;
    return 0;
}

const M3dFaceSaid *M3dShapeFace(int room, int *next)
{
    LinkLines();
    for (size_t k = (size_t)*next; k < s_space.faces; k++)
        if (s_space.face[k].room == room && s_space.face[k].how) { *next = (int)k + 1; return &s_space.face[k]; }
    return NULL;
}

int M3dShapeBack(int room, int *next, float v[6])
{
    LinkLines();
    for (size_t k = (size_t)*next; k < s_space.saids; k++) {
        if (s_space.said[k].room != room || s_space.said[k].kind < kBackOn) continue;
        for (int i = 0; i < 6; i++) v[i] = s_space.said[k].v[i];
        *next = (int)k + 1;
        return s_space.said[k].kind - kBackOn + 1;
    }
    return 0;
}
