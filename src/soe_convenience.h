/*
 * Convenience (docs/mods/convenience.md): loads that take no time, running without mashing, dialogue that goes on
 * while the talk button is held. Three features of the package soe.enhancement.convenience, each off by default.
 */
#ifndef SOE_CONVENIENCE_H
#define SOE_CONVENIENCE_H

#include <stdbool.h>
#include <stdint.h>

/* The host frame's fields: run_field once, then, while a load is on screen (black picture, or the sound driver
 * receiving a soundbank) and the time allows, more of them in the same host frame. Only how many fields a host frame
 * holds changes, never what a field does. With "Instant loads" off exactly one call. */
void SoeLoadsRunFrame(void (*run_field)(void));

/* per_frame_field_tick's entry ($8E:E41E), its caller's return address (the JSL's last byte, bank in bits 16-23):
 * from one of the dialogue's button waits, a held talk button counts as a press. */
void SoeTextFieldTick(uint32_t caller);

/* At $8E:E45C (start of the tick's entity part): with the Jaguar Ring, the run button reads held unless the player
 * holds it or charges an attack. Only in the field loop's own tick. */
void SoeRunFieldFrame(void);

/* At the run step $90:82A8: true when the run goes on without costing stamina (the ROM's step halves the gauge, then
 * takes 4 a frame, and below 0 releases the run button). */
bool SoeRunWithoutStamina(void);

/* The same step, for the running entity: the stamina recharge the tick skips while it runs. */
void SoeRunRecharge(uint16_t entity);

#endif
