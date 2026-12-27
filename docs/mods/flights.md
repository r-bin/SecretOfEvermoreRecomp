# Flights

All eleven flights over the world map, one key press apart: the two machines one steers, and the flights of the story. Package
`soe.practice.flights`, feature *Flights* (group Cheats), off by default. Changes the game from the first press on: an ordinary plugin, `soe.flights`.

**Use a save slot you can spare:** a free flight ends where one lands, whatever the story says.

## Keys

| Key | What it does |
|---|---|
| M | The next flight. The picture says which: *Flight 3 of 11: Red ship up to Omnitopia*. During a flight it ends that one and goes straight on. After the last comes the first |
| Shift + M | The one before |

While a text box waits, the press waits too. In a free flight the pad works as always: up and down are speed, left and right turn, B climbs, A
sinks, L or R changes between the view behind the wings and the one from above, Start switches the little map. **To land:** climb with B until the view from above
comes and is at its highest, fly over a fire, and hold B.

## The flights

A checkbox for each in the launcher (Mods, *Flights*), all ticked at first; the count on the screen is of the ticked ones.

| Flight | What one sees | Afterwards |
|---|---|---|
| Glider, free flight | The Tinker's flapping glider, from the last fire pit | at the fire pit one lands at |
| Red ship, free flight | The professor's ship, the same | the same |
| Red ship up to Omnitopia | It climbs from Ebon Keep by itself | back in the room |
| Red ship down from Omnitopia, then free flight | It drops out of the sky over the open sea west of Gothica, where the game itself puts it; then one steers | at the fire pit one lands at |
| Opening: the fall into Evermore | The ship tumbles down over both castles into the jungle, seen from above | back in the room |
| Out of the volcano to Antiqua | Thrown from the crater into the river, from above | back in the room |
| Ending: to Prehistoria, Ending: to Nobilia, Ending: to Ebon Keep, Ending: back up to Omnitopia | The ship brings everyone home, each flight under its own evening sky | back in the room |
| Credits | The flight behind the last text | back in the room |

*Back in the room* is the room and the place where the first flight was started; its enter script runs as if one came through a door. Some rooms (`0x25`, `0x0A`) place the party themselves: there one
stands at a door afterwards.

## How it works

Code: [src/soe_flights.c](../../src/soe_flights.c). Where the ROM does the same, and what a flight is made of: opcode `0x99` in everscript-vscode's
knowledge files, and its page on the Mode 7 engine.

- **Hook:** `HleFieldTickFreeBegin` (`$8E:E45C`), once per field tick, and the host's frame callback, because no field tick runs during a flight.
- **A flight is one script instruction**, `0x99`: scene, departure, arrival, heading. The mod writes a script into a free script slot's own local words, as the
  room tour does: fade out, the machine (`$246B`), the way (`$22EF` bit 0: up to Omnitopia), the fire pit it begins at (`$237D`), the instruction with the ROM's own operands.
- **Afterwards** a free flight does what the ROM's scripts do at `$92:DC12` and `$92:DC2B`: the machine stands where it came down (`$2379` glider, `$237B` ship), and
  `$92:DB75` loads that fire pit's room. The others load the room they came from, with the side one enters by (`$238F`) at 0, so nobody walks in from a door.
- **M during a flight** uses the engine's own ways out. Behind the wings: scene 10, whose list of buttons stands at its end (`$80:CBFA`). From above: scene 2 with its clock at
  `$0200` (`$80:C507`). Asked every frame until the script goes on, since the view may be changing just then. The interpreter's program counter `$82`-`$84`
  lies still meanwhile; pointed at the start of the slot it finds the next flight there, and no room is loaded in between. A flight the game itself started
  is known by that counter; it ends as the game ends it, and the next one starts from the room that follows.
- **The credits' flight** goes on with the sprites of the flight before; in a game that has not flown yet there are none and the original engine would crash. The mod sets them up then.
- **Checkboxes:** the manifest's options `flight_<id>`, read once when the game starts; `tests/flights.test.mts` holds them and `kFlights` together.
- **Switches:** `SOE_FLIGHTS=0` off, `=1` on without the launcher; `SOE_FLIGHTS_FIRST=<n>` begins with the n-th flight;
  `SOE_FLIGHTS_KEYS=<first>-<last>:<n|p>,...` holds a key in a headless run (n next, p previous, in host frames).

## Checks

| When | What | Result |
|---|---|---|
| 2026-12-27 | All eleven from `0x38` and `0x25`, headless, by key | each starts, plays and ends as the table says |
| 2026-12-27 | Next, previous and quick presses in both views, over the end of the list | goes straight on, no room in between |
| 2026-12-27 | Back in `0x38` `0x59` `0x7B` `0x39` | the same place; `0x25` `0x0A` at a door |
| 2026-12-27 | Landing with B, glider in `0x36`, ship in `0x3A` | the machine stands there (`$2379`, `$237B`) |

## MesenCE counterpart

None yet. It is possible: MesenCE's Lua reads the keyboard and writes WRAM.
