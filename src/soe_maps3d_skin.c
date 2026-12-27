/*
 * 3D maps, the flights: what stands on the land looks like (docs/renderer/flight.md, *From the rooms*). Trees and figures are pictures out of the rooms,
 * upright and always facing us, as everything in the rooms does. What was built has its form from soe_maps3d_marks.c and soe_maps3d_town.c, its stones, tiles
 * and boards from the rooms, or a piece of a room's picture hung over all of it. Colours follow the day's CGRAM like the ground's.
 */
#include "soe_maps3d_flight.h"

#include <math.h>

#include "soe_maps3d_read.h"

M3dColour M3dCardDot(const M3dShot *s, const M3dLook *k, const M3dStand *t, float x, float y)
{
    const M3dCard *card = &s->land->card[t->card];
    const M3dSheet *sheet = &kM3dSheet[card->cut];
    const float dx = x - t->x, dy = y - t->y, u = sheet->foot + (dx * t->c + dy * t->s) * (card->flip ? -t->per : t->per), high = (dx * t->s - dy * t->c) * t->per;
    const M3dFour ink = M3dSheetAt(sheet, u, (float)sheet->h - high, t->per);
    const float there = M3dByteAt(ink, 3), up = M3dClamp(high / (float)sheet->h, 0, 1);
    M3dColour c = M3dTinted(M3dScaled(M3dInk(ink), 255 / M3dMost(there, 90) * (float)card->light * (kM3dBright / 128)), s->tint[sheet->row]);
    if (s->wet > 0) c = M3dScaled(c, 1 - 0.30f * s->wet);
    const float white = M3dSnowed(s, k);
    if (white > 0) {
        /* On the leaves that are drawn light, more the higher they are: the drawing stays. A figure of stone has it on its head and shoulders. */
        const float light = M3dLeast((c.b + 2 * c.g + c.r) * (1.0f / 420), 1), lies = M3dClamp((card->wind ? up * 0.8f + light * 1.1f - 0.45f : up * 2.2f + light * 0.7f - 1.75f) * 1.8f, 0, 1) * M3dLeast(white * 1.3f, 1);
        c = M3dMixed(c, (M3dColour){ 130 + 95 * light, 122 + 92 * light, 114 + 92 * light }, lies * 0.85f);
    }
    /* The pictures have light and shade of their own; ours only says how much of it there is. */
    const float sky = 0.80f + 0.22f * up, sun = 0.30f + 0.70f * t->sun;
    return (M3dColour){ c.b * (s->sky_rgb[0] * sky + s->sun_rgb[0] * sun), c.g * (s->sky_rgb[1] * sky + s->sun_rgb[1] * sun), c.r * (s->sky_rgb[2] * sky + s->sun_rgb[2] * sun) };
}

static inline float Folded(float u, float w, int straight)
{
    const float n = floorf(u / w), in = u - n * w;
    return straight || !((int)n & 1) ? in : w - in;
}

/* The dot of the picture that hangs there (soe_maps3d_borrow.c). */
static M3dFour Shown(const M3dHang *h, float dx, float up, float dz, float foot)
{
    float u = dx * h->u[0] + up * h->u[1] + dz * h->u[2] + h->u[3], v = dx * h->v[0] + up * h->v[1] + dz * h->v[2] + h->v[3];
    if (h->fold) u = h->x + Folded(u, h->w, h->fold > 1), v = h->y + Folded(v, h->h, h->fold > 1);
    return M3dSheetAt(&kM3dSheet[h->cut], u, v, foot * h->per);
}

M3dColour M3dSkinDot(const M3dShot *s, const M3dLook *k, const M3dFace *f)
{
    const uint16_t *cg = s->view->cgram;
    const float dx = M3dNearby(k->x - f->cx), dz = M3dNearby(k->z - f->cz), foot = M3dMost(k->wide, 0.004f);
    float n[3] = { f->n[0], f->n[1], f->n[2] }, along, down;
    if (f->look == kFaceWater) {
        const M3dWet w = { .bed = M3dCgram(cg[f->colour]), .shore = 40, .sun = M3dGroundSun(s, k->x, k->up + 0.1f, k->z) };
        return M3dSeaDot(s, k, &w);
    }
    if (f->round) {
        const float flat = sqrtf(M3dMost(dx * dx + dz * dz, 1e-4f)), side = sqrtf(M3dMost(0, 1 - n[1] * n[1])), in = n[0] * dx + n[2] * dz < 0 ? -1.0f : 1.0f;
        n[0] = dx / flat * side * in, n[2] = dz / flat * side * in;
        along = atan2f(dz, dx) * f->round * 0.5f, down = n[1] > 0.3f ? flat * 1.2f - (k->up - f->low) * 0.5f : -(k->up - f->low);
    } else if (fabsf(n[1]) > 0.95f) along = dx, down = dz;
    else {
        const float one = 1 / sqrtf(n[0] * n[0] + n[2] * n[2]);
        along = (dz * n[0] - dx * n[2]) * one, down = n[1] > 0.25f ? (dx * n[0] + dz * n[2]) * one / n[1] : -(k->up - f->low);
    }
    M3dColour c = M3dCgram(cg[f->colour]);
    if (f->look == kFaceGlow) return M3dScaled(c, (1.15f + 0.2f * sinf(s->time * 9 + k->x * 1.3f)) * (0.9f + 0.25f * s->night));
    if (f->look == kFacePane) {
        if (s->night > 0.3f) return M3dScaled(M3dCgram(cg[f->other]), 0.35f + 0.8f * s->night);
        c = M3dScaled(M3dCgram(cg[98]), 1.2f);
    } else if (f->look == kFaceCut) c = M3dPainted(s, (M3dCut)f->cut, along * f->dense, down * f->dense, foot * f->dense);
    else if (f->look == kFaceShow) {
        const M3dHang *h = &s->land->hang[f->hang];
        c = M3dTinted(M3dInk(Shown(h, dx, k->up / M3dMost(s->eye.relief, 0.05f) - f->low, dz, foot)), s->tint[kM3dSheet[h->cut].row]);
        /* A window: somebody has lit a lamp behind it. */
        if (f->other && s->night > 0.3f) return M3dScaled(M3dTinted(c, (float[3]){ 0.7f, 1.6f, 2.6f }), 0.4f + 0.9f * s->night);
    }
    const float stands = M3dLandUp(s->land->up, k->x + n[0] * 0.8f, k->z + n[2] * 0.8f) * s->eye.relief, high = k->up - stands;
    const float open = (0.62f + 0.38f * M3dClamp(high / 4, 0, 1)) * (f->n[1] < -0.1f ? 0.5f : 1);
    const float sun = f->n[1] < -0.3f ? 0 : M3dGroundSun(s, k->x + n[0] * 0.55f, (k->up + 0.25f) / M3dMost(s->eye.relief, 0.05f), k->z + n[2] * 0.55f);
    c = M3dScaled(M3dWeathered(s, k, c, f->n[1], 0.5f), (float)f->shade * (1.0f / 128));
    /* Walls in the rooms are as light as the ground before them: the sun makes less of a difference than it would. */
    const float soft = 0.34f * (1 - fabsf(n[1]));
    return M3dLit(s, c, n, open + soft, sun);
}
