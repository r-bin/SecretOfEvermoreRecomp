/*
 * 3D maps, the flights: a room's picture, straight from the player's own ROM (docs/renderer/flight.md, *From the rooms*). The map a flight goes over
 * is a sketch; what a wood, a wall or a statue looks like the game shows in its rooms. They are unpacked while the flight begins, and nothing of
 * them is kept here but where to look.
 */
#ifndef SOE_MAPS3D_ROOMS_H
#define SOE_MAPS3D_ROOMS_H

#include <stddef.h>
#include <stdint.h>

/* As the game draws it, both layers and their colour math, with every object as the room is entered for the first time. */
typedef struct M3dPage {
    int w, h;
    uint8_t (*dot)[4];              /* b g r and which ink it is: bit 7 the first layer (else the second), bits 4..6 its palette, bits 0..3 the colour; 0: nothing there */
} M3dPage;

/* 0: no such room, no memory, or another game's ROM. Free it with M3dPageFree. */
int M3dPageOf(M3dPage *p, const uint8_t *rom, size_t size, int room);
void M3dPageFree(M3dPage *p);
/* The game's own packing (4 KB window): how many bytes came out, `room` at most. */
size_t M3dUnpack(const uint8_t *rom, size_t size, size_t at, uint8_t *out, size_t room);

#endif
