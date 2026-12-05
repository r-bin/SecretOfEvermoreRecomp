# Convenience

Three small comforts, each a feature of its own in the package `soe.enhancement.convenience` (group Convenience), all
off by default: **Instant loads** (black screens and music uploads go by at once; presentation only), **Run without
mashing** (with the Jaguar Ring you run by default and running costs no charge; changes the game) and **Hold to talk**
(a held talk button reads on through text boxes; changes the game). Plugins `soe.convenience.loads`,
`soe.convenience.run`, `soe.convenience.text`; code [src/soe_convenience.c](../../src/soe_convenience.c).

## Features and options

| Feature | What the player gets | Option |
|---|---|---|
| Instant loads | The black screen between rooms, the title's black stretches and every soundbank upload to the sound chip take no time | *Fades* (Fast): the fade out and in around a load. Fast: four times as fast, still smooth; Skip: none; Normal: the game's pace |
| Run without mashing | With the Jaguar Ring the Boy and the Dog run whenever they move, running costs no charge and the gauge fills as while walking. Holding the run button walks; charging an attack walks. Without the ring: vanilla | — |
| Hold to talk | A text box goes on while the talk button is held (B in Configuration 1), one box per frame, instead of waiting for a new press each time. Choice boxes still need their own press | *Frames per box* (0-60, default 0): how long each box stays while the button is held |

## How it works

Facts: everscript-vscode `docs/disassembly/engine-core/player-movement.md` §1, the WRAM entries `JOYPAD1_HELD`,
`RUN_BUTTON`, `ACTION_BUTTON`, `CONTROL_CONFIGURATION`, `RESIDENT_SOUNDBANK_ID` and the routine entry
`dialogue_token_bytecode_interpreter`.

- **Instant loads.** `GameRunOneFrame` (src/game_rtl.c) runs a host frame's field through `SoeLoadsRunFrame`: after
  the field, while the picture is black (INIDISP forced blank or brightness 0) or `$0E4C` is nonzero (the high byte of
  RESIDENT_SOUNDBANK_ID, set while `$8C:8236` streams a soundbank), it runs further fields in the same host frame until
  the picture shows (at most 250 ms, so a long black screen still answers). A fade (brightness below 15 that moved
  within 16 fields) shows every 4th field with *Fades* = Fast, runs through like black with Skip, at pace with Normal. Each field is the one the game runs anyway (the glue already enables extended
  frame timing, so the APU follows the master clock across them); the host shows only the last. Audio queued
  meanwhile is trimmed by `RtlAudioSetFastForward` when it ends. No guest memory differs, hence `presentation_only`.
  A host-frame `wait` in a headless script spans more game time while it is on.
- **Run without mashing.** Two hooks. `HleFieldTickFreeBegin` (`$8E:E45C`, before the entity pass) calls
  `SoeRunFieldFrame`: only in the field loop's own tick (per_frame_field_tick called from `$8E:E543`), with the ring
  (`$2262` bit 1), the controlled actor (`$0F42`) free (`+$10 & $21` clear), it sets the run button `$0B23` in `$0104`,
  or clears it when the player holds it or charges (actor `+$12` bit `$0800` with `$0B25` held). The new `hle` at the
  run step `$90:82A8` (`HleRunStep`) then goes on at `$90:8279`, the run animation, past the stamina code; `SoeRunRecharge` then does the tick's stamina recharge (`$8F:CC50`), which the tick skips while the run animation's mode bit is set. With the
  feature off it runs the ROM's first instruction (`LDY $4C`, cost-exact) and the compiled body.
- **Hold to talk.** The new `hle` at per_frame_field_tick's entry `$8E:E41E` (`HleFieldTick`) reads the JSL's return
  address at S+1. From one of the dialogue's four button waits (`$8C:A233`, `$8C:A27D`, `$8C:A2E2`, `$8C:A392`) and with
  the talk button `$0B25` held in `$0EC6`, it sets that button in `$0104` after *Frames per box* ticks, so the wait
  reads a new press when the tick returns. Otherwise it runs the ROM's `PHB` (cost-exact) and the compiled body.
- **Switches:** `SOE_CONVENIENCE=0` keeps all three off (set by `tests/replay_recorded.sh`); `SOE_CONVENIENCE=1` turns
  all three on with the defaults, without the launcher. The settings are plugin state, not saved in a save state.

## MesenCE counterpart

None yet. Instant loads needs none: it changes only how many fields a host frame shows, which MesenCE's own speed
control does. Run and text could be Lua twins (exec callbacks at `$8E:E41E` / `$8E:E45C` writing `$0104`), but the run
step's jump past the stamina code needs the PC moved, which a twin would have to do by putting the stamina back
instead; not written, so no parity check.

## Checks

| Date | What | Result |
|---|---|---|
| 2026-11-12 | Recomp headless, isolated copy of the build with its own `state.toml`, the player's save (hut room `$51`, Jaguar Ring poked into `$2262`): left 20 frames, then left + A (run) 20 | vanilla walks 35 px, then runs 55 px with the stamina 1024 → 475; *Run without mashing* runs 55 px, then walks 35 px with A held, stamina 1024 throughout |
| 2026-11-12 | Same, `+$12` bit `$0800` forced, left + B 27 frames, then left 18 | walks 15-16 px per 9 frames while B is held, runs 24-25 px per 9 frames after: charging walks. The real charge path is not reached in this save (peaceful room, no weapon drawn) |
| 2026-11-12 | Same, the inn keeper (record `$3DE5` pinned): one B press opens "Hello, friend.", then B held 100 frames | vanilla stays on the first box; *Hold to talk* reads on to the "rest for 10 talons?" choice and stops there |
| 2026-11-12 | Same, the title's load of the save, 1826 host frames | *Instant loads*: 2027 NMIs instead of 1655 in the same host frames, same room and position |
| 2026-11-12 | Same, the hut's exit to room `$25` | vanilla shows ~56 host frames of forced blank before the fade-in; *Instant loads* is already fading in at the first 4-frame sample |
