/*
 * Widescreen margin characters: entities drawn in the margins from WRAM (src/soe_ws_sprites.c).
 * Presentation only.
 */
#ifndef SOE_WS_SPRITES_H
#define SOE_WS_SPRITES_H

typedef enum SoeWsLook { kSoeWsNone, kSoeWsColour, kSoeWsGrey } SoeWsLook;      /* the colours follow CGRAM, so fades apply in grey too */
typedef struct SoeWsLooks {
    SoeWsLook partly;        /* whom the 4:3 view shows a part of: the rest of them */
    SoeWsLook outside;       /* who is wholly outside of it */
    int ghosts;              /* spawn records still to spawn, as dark silhouettes */
} SoeWsLooks;

/* Called once per frame from the widescreen begin_sim_frame on field frames. With nothing to draw it still
 * takes the snapshot (so switching on mid-room has last frame's state). Camera and margins are those of the field being drawn. */
void SoeWsSpritesFrame(const SoeWsLooks *looks, int cam_x, int cam_y, int left, int right);
/* Drops the snapshot and the PPU's extra objects (room change, non-field frames). */
void SoeWsSpritesReset(void);

#endif
