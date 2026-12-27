/* Flights (docs/mods/flights.md): a key starts the game's flights over the world map, one after the other. Changes the game. */
#ifndef SOE_FLIGHTS_H
#define SOE_FLIGHTS_H

/* Once per field tick, at $8E:E45C. Nothing while the feature is off. */
void SoeFlightsFieldFrame(void);

#endif
