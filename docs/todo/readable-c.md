# Todo: Readable C as the Recomp's Base

**Goal (owner, 2026-12-05):** human-readable C is the base of the recomp. Every routine of the game runs as reconstructed
C that a person can read, change and mod, and it stays byte-exact: identical to MesenCE at every NMI, every byte.
Generated C and the interpreter remain only as fallback and oracle.

The plan, its reasons and the open questions: [../c-port.md](../c-port.md). This file is the work list. Tick a box in the
commit that does it, with the evidence (replay, key, count) in the line or in
[../progress-internal.md](../progress-internal.md).

State on 2026-12-05: 19 routines bound and proven plus 34 leaf bindings with brief proof (replay 01 in sync, C path ran;
mutation control pending; progress-internal.md), 519 reconstructed C files in everscript-vscode (132 still `soe_regs`),
1,448 routines recorded running ([../c-port.md](../c-port.md) §2.1).

Legend: `[ ]` open, `[~]` started, `[x]` done.

---

## Rules that hold for every task

- Byte-exact at L1 and L2: replay 01 identical to MesenCE at every NMI; nothing masked (AGENTS.md rules 4, 5).
- Each binding: C path ran (`SOE_HLE_STATS=1`), mutation caught (`SOE_HLE_MUTATE=<name>`), row in progress-internal.md.
- The C is written and G1-proven in everscript-vscode (`reconstructed-c/`, skill `c-style`), never edited here.
- The documented C preserves the game; fixes and enhancements are mods.
- No framework edits by hand; needs go upstream as PRs ([../pr/README.md](../pr/README.md)).

---

## P0: Inventory and measurement

- [ ] **Build report:** every build writes, per routine (`program_manifest.json` node) and replay: C / compiled /
  interpreted, calls, admission rate. Done when progress-internal.md cites it.
- [ ] **Reference-only build:** compile all of the imported `reconstructed-c/` without binding it; list files that fail G0.
- [ ] **Reconcile the counts** with everscript-vscode's `docs/disassembly/PROGRESS.md` (it claims 315 bound under G1;
  here 19). Fix the dashboard there from the build report.
- [ ] **NMI/IRQ landing census** on replays 01, 02, 04, 05, 06: interrupted PC and routine per interrupt. Written down as a
  research note.
- [ ] **Call graph and frontier:** per routine its callees and whether they are C; the "ready" list (all callees C).
- [ ] **Subsystem table:** fill the "unverified" banks of [../c-port.md](../c-port.md) §5 P3 from the report.

## P1: Make a binding cheap

- [~] **Generated adapters:** leaf routines done 2026-12-05 (`SOE_LEAVES` + `hle_leaf`, 34 bound, game-rtl §4b); routines
  that push, call or need a `first` instruction still hand-written. Goal: a binding table (or the `hle` line) names the C function and its signature; a tool writes
  the helper (admission, marshalling, stats, mutation hook, fallback at `body`). Done when a new binding needs no hand
  code in `src/soe_bindings.c`.
- [ ] **C calls ROM code:** `soe_call_rtl` / `soe_call_rts` with the return frame the `JSL`/`JSR` pushes. Check first
  whether snesrecomp's entry points suffice; else a PR.
- [ ] **Bus interface for C:** `soe_io_read8` / `soe_io_write8` at the current clock through snesrecomp's bus;
  `soe_multiply` moves onto it. Lifts the WRAM-only rule (skill `c-bindings` §2.4).
- [ ] **First instruction at a deadline** runs compiled or as C, not interpreted ([../roadmap.md](../roadmap.md) §6).
- [ ] **Cost table at load:** cost per mark pair computed once from the user's ROM instead of walking per call.
- [ ] **Batch proof tooling:** bind N, run replay 01 once, bisect on a desync (`tools/bisect.js`); mutation controls one
  per routine, `--jobs 4` under `npm run govern`.
- [ ] **Proof of P1:** `entity_sleep_wake` (needs C → ROM) and `map_tile_collision_probe` (needs the bus) bound and proven.
- [ ] **Measure the first 20 bindings made with generated glue** and plan the rest from that time.

## P2: The hot set

- [ ] Bind bottom-up the routines that hold 90 % of replay 01's instructions (76 on the old 01, roadmap §7).
- [ ] The LZ decompressors.
- [ ] The room tilemap loader and the collision unpacker.
- [ ] `anim_start_record`: find why it falls back to compiled bytes on 01 and 02.
- [ ] **Exit:** at least 90 % of replay 01's instructions as C with the two NMI waits excluded (metric M2).

## P3: Subsystems (beside P2)

Exit per subsystem: every routine the report gives it is bound, every replay reaching it in sync, every mutation caught,
admission rates recorded, a subsystem doc in everscript-vscode links its C.

- [ ] Boot, hardware helpers, RNG, DMA queues (`$80`; 5 bound)
- [ ] Entities: pool, planes, depth, sleep/wake, companion (`$8F`; 7 bound)
- [ ] Collision, elevation, raycast (`$8F`, `$90`; 5 bound)
- [ ] Sprites and OAM (`$80`, `$8F`; 3 bound)
- [ ] Map loading, decompressors, animated tiles (`$80`, `$8C`, `$90`; 1 bound)
- [ ] Animation VM (`$90`; dispatcher as `switch` from the ROM's table at runtime)
- [ ] Event script VM (opcode handlers first, then the dispatcher)
- [ ] Enemy AI and spawner (move the widescreen hook points from `hle` lines to C hooks)
- [ ] Combat and alchemy
- [ ] Menus, ring menu, HUD
- [ ] Sound driver interface, CPU side (the SPC700 program stays emulated)
- [ ] **Cold routines:** a headless script or replay for each routine no committed replay reaches
  ([../headless-exploration.md](../headless-exploration.md)); until then "bound, unproven", not counted.

## P4: Engine core

- [ ] NMI / vblank handler
- [ ] Main loop and field tick
- [ ] Script thread scheduler: a `switch` on the resume PC the game keeps in WRAM; proven against the ROM scheduler with
  C task bodies first (MMX's lesson, [../research/lessons-from-mmx-and-lufia2.md](../research/lessons-from-mmx-and-lufia2.md) §2.9)
- [ ] Boot path
- [ ] **Exit:** every replay in sync; save state at launch and mid-game and soft reset still work.

## P5: C only (L2)

- [ ] Wait loops (`wait_for_nmi`, `field_spare_time_loop`) at instruction granularity, so an NMI can land on any of
  their instructions with the right PC on the stack.
- [ ] Interrupt points at marks in the routines the census names; design the framework side with upstream first.
- [ ] `SOE_C_ONLY` build option: bound entries' generated bodies left out; the interpreter counted and logged.
- [ ] **Exit:** replays 01, 02, 04, 05, 06 in sync with `SOE_C_ONLY`, interpreter count zero; a long playthrough logs
  every interpreter entry.

## P6: Semantic C (optional, after the owner answers c-port.md Q1)

- [ ] Convert the 132 `soe_regs` files and other instruction-shaped C to native signatures, caller and callee together.
- [ ] Mods on C hook points instead of `hle` points.

## Owner decisions (from [../c-port.md](../c-port.md) §10)

- [ ] Q1: may L3 drop state nobody reads, or byte-exact forever?
- [ ] Q2: L1 enough, or L2 (no generated C in the release) wanted?
- [ ] Q3: may the port propose new snesrecomp PRs?
- [ ] Q4: `reconstructed-c/` stays in everscript-vscode, or a library repository of its own?
- [ ] Q5: does a binding proven only on 02/04/05/06 count as proven?
