# 3D maps: full 127-room walkthrough review & fix audit (2026-12-28)

Baseline at HEAD `07c7369` (123 active 3D rooms, 4 flat rooms `0x50` `0x53` `0x61` `0x6A`):
- **Net (`survey.mts`):** 0 tears, 241,258 jumps, 14,228 tall cells (>= 24 px)
- **Boxes (`boxes.mts`):** 67 indoor rooms, 54 with low southern side
- **Passages (`passages.mts`):** 123 rooms, 43 with jumps (552 under something, 711 steps)

Every room is walked by `map-3d-reviewer` (skeleton first, `survey --walk --step 128`, `boxes`, `passages`, 12-place `tour.mts` in 3D/bones/2D/nolamp, targeted close-ups), then handed to `map-3d-fixer` to fix, verify, and commit wave by wave.

## Progress

| Metric | Count |
|---|---:|
| Checked / Total | 127 / 127 |
| Fixed & verified | 16 |
| Clean (no actionable A/B/C) | 11 |
| Flat OK | 4 |

## All 127 Rooms (prioritized worst -> best)

| # | Room | Status | Net (b->a) | Look (b->a) | Base (box/pass/j/tall/w) | Errors | Fixed | Commit | Summary |
|---:|---|---|---|---|---|---:|---:|---|---|
| 1 | `0x4B` | fixed+verified | 3->4 | 2->3 | 2132/0/12/12/48 | 8 | 2 | 1175e42 | Track A: wider cave lamp + `LIGHT=off` veil fixed (0 holes/tears/jumps/pass); 20 `-9` spots & south kerbs remain |
| 2 | `0x22` | fixed+verified | 2->2 | 2->3 | 0/0/8032/187/110 | 6 | 3 | dda0365 | `rough.inc`: `kRoughTall 32`, 6 divider `kRoughFlat`s, 2 3D signposts (`flat 0.00%`); trunk jumps need `shape.json` |
| 3 | `0x2F` | fixed+verified | 3->3 | 3->4 | 0/0/1108/25/46 | 6 | 4 | dda0365 | `rough.inc` + Track A: worst jump `42->28 px`, tall `6->4`, canopy seam smoothed, Dog/awning blowout gone (`flat 0.03%`) |
| 4 | `0x48` | fixed+verified | 2->4 | 2->3 | 2900/148/0/0/0 | 8 | 3 | dda0365 | Track A + `rough.inc`: interior diagonal holes `765->0`, 2 outer footplate blocks added (`flat 0.89%`); glass rails/148 pass remain |
| 5 | `0x2D` | reviewed | 2->2 | 3->2 | 1508/43/989/140/190 | 9 | 0 | - | Full walk logged (`room-2d.md`, `flat 0.00%`): 26 interior holes, 63 px dividing wall jumps, south kerbs, drop shafts, torch niche/pillar cards |
| 6 | `0x67` | fixed+verified | 3->2 | 3->3 | 0/152/11735/785/72 | 7 | 1 | 1175e42 | Track A cured `67-E1` cliff-to-tar lamp leak (`flat 0.00%`); bug-leg sawteeth, cliff wedges & `702,702` SW leg occlusion logged |
| 7 | `0x3C` | fixed+verified | 3->3 | 4->3 | 2520/0/16000/749/72 | 6 | 1 | 1175e42 | Track A cured `3c-4` cyan Dog clash (`flat 0.03%`); scene-locked NW state; south kerbs, wall ladders & flush lava pit logged |
| 8 | `0x16` | fixed+verified | 2->3 | 3->3 | 0/108/2271/270/90 | 11 | 5 | cccc440 | `gen.mts`+`16-words.mts`+Track A: jumps `832->0`, tall `104->0`, holes `6993->2845`, off-ground `5->1`, doorway Dog restored (`flat 2.57%`) |
| 9 | `0x70` | fixed+verified | 2->2 | 3->3 | 0/5/7975/752/240 | 8 | 2 | 1175e42 | Track A cured `70-2` Bug 132 bridge lamp leaks & `70-7` white blowout (`flat 0.00%`); palace cuboid, posts & `y<0` holes logged |
| 10 | `0x24` | reviewed | 2->2 | 3->2 | 1220/16/727/72/216 | 7 | 0 | - | Audited (`room-24.md`): 2 interior dots (`420,624`), hidden chasm shaft `818,606..774`, Dog sliver `736,544`, no Boy lamp |
| 11 | `0x59` | reviewed | 4->2 | 3->2 | 0/312/12363/842/96 | 6 | 0 | - | Audited (`room-59.md`): arch mouth `700,250` tear (70 px), 6601 cliff jumps, 312 pass flags (`354,1006,1` Dog buried) |
| 12 | `0x55` | reviewed | 4->3 | 4->3 | 2908/10/3230/650/36 | 5 | 0 | - | Audited (`room-55.md`): 0 holes/tears; Bug 123 spiked gallery rim, 36 px inner walls, south kerbs, Bug 29 canal light cut |
| 13 | `0x19` | reviewed | 2->3 | 3->3 | 0/0/5930/410/158 | 4 | 1 | 1175e42 | Audited (`room-19.md`): Track A cured bridge lamp leak; border magenta voids & outer cliff jumps (158 px) remain |
| 14 | `0x75` | reviewed | 2->2 | 3->3 | 496/0/3728/259/128 | 4 | 0 | - | Audited (`room-75.md`): 57-dot hole (`190,430`), 128 px boiler/stair jumps, 496 px low south walls, `190,430` off ground |
| 15 | `0x56` | reviewed | 3->3 | 4->4 | 1400/5/2279/539/36 | 3 | 0 | - | Audited (`room-56.md`): 0 holes/tears/off-ground; 1400 px south kerbs, 36 px gallery wall, 5 arch pass flags |
| 16 | `0x7B` | fixed+verified | 3->3 | 3->3 | 0/0/7530/418/135 | 9 | 2 | 8ee1b4b | `rough.inc`: straight north market wall `272..560,416..480` & solid crate `48..80,320..352` (`flat 1.09%`, pre-existing); roofs/gargoyles remain |
| 17 | `0x71` | fixed+verified | 3->3 | 3->3 | 872/14/590/86/112 | 9 | 2 | 8ee1b4b | `rough.inc`: east chamber doorway rims `16/14->26/24` — passages **`14->0`**, `0` jumps at doors (`flat 0.41%`); south kerbs/foyer pillar remain |
| 18 | `0x11` | reviewed | 3->2 | 3->2 | 600/0/3481/155/143 | 6 | 0 | - | Audited (`room-11.md`, scene-locked, `flat 0.00%`); `kRoughHall` reverted (blocked hearth fire); 3 red fans & sheared lintel remain |
| 19 | `0x3E` | fixed+verified | 3->3 | 3->3 | 400/7/5817/256/47 | 6 | 1 | 55dfcbf | `gutter.c:753` `Strip()` `z=y` closed all 3 `y=192` pipe T-junction tears (**`3->0`**, `flat 0.02%`); `kRoughHall 72` rejected (buried pipes/lizard) |
| 20 | `0x6F` | reviewed | 3->3 | 3->3 | 772/3/392/56/160 | 6 | 0 | - | Audited (`room-6f.md`, `--wait 60`): 0 holes/tears; 152 jumps (`496..608`, worst 160 px east stair), 30 off-ground, 3 passages, 772 px low south |
| 21 | `0x3B` | reviewed | 4->4 | 3->4 | 1432/82/634/28/80 | 5 | 0 | - | Audited (`room-3b.md`): 0 holes/tears, 0 tall cells (worst 16 px); 82 lava-rim passages, 14 off-ground, 1432 px low south; strong lava paint |
| 22 | `0x0D` | reviewed | 2->3 | 3->4 | 288/0/348/44/128 | 6 | 0 | - | Audited (`room-0d.md`): 0 tears; 3-dot hole `491,360`, 14 jumps (worst 128 px), 1 hidden, 288 px low south; strong hall paint |
| 23 | `0x5B` | reviewed | 2->3 | 3->4 | 0/10/3055/137/72 | 5 | 0 | - | Audited (`room-5b.md`): 0 tears; 29-dot border hole `5,408`, 2334 north cliff jumps (worst 72 px), 10 passages, 1 hidden |
| 24 | `0x0C` | fixed+verified | 3->4 | 3->4 | 620/0/1207/128/44 | 5 | 2 | b11ba54 | `rough.inc`: `kRoughHall 64` — jumps **`1166->5`**, tall **`128->1`**, boxes **`620->136 px`**, off-ground **`2->0`** (`flat 0.47%`) |
| 25 | `0x1A` | reviewed | 2->2 | 3->3 | 0/0/171/28/222 | 5 | 0 | - | Audited (`room-1a.md`): 0 tears; 1401-dot hole from `854,702` (`1a@309,528` clean in `look`), 2 `y=-96` border spikes (194/222 px), 1 off-ground |
| 26 | `0x7C` | reviewed | 3->3 | 3->4 | 0/0/14169/567/119 | 5 | 0 | - | Audited (`room-7c.md`): 0 holes/tears/passages; 8833 town rampart/roof jumps (410 tall, worst 119 px), 1 hidden, 9 off-ground |
| 27 | `0x00` | reviewed | 2->3 | 3->4 | 0/0/443/65/96 | 4 | 0 | - | Audited (`room-00.md`): 0 holes/tears/passages/off-ground; 15 localized jumps (worst 96 px), 2 hidden, north border strip |
| 28 | `0x1D` | reviewed | 3->3 | 3->3 | 0/4/2837/171/149 | 5 | 0 | - | Audited (`room-1d.md`): 0 holes/tears; 2303 stand-wall jumps (worst 116 px), 4 Bug 161 trench/gate passages, 6 void off-ground |
| 29 | `0x12` | reviewed | 2->2 | 3->4 | 160/0/100/16/48 | 5 | 0 | - | Audited (`room-12.md`): **0 jumps/tall**, 32/7756 box; **555 tears** = Bug 163 (`Read1()` south window), 2-dot hole, 18 pipe `-12` |
| 30 | `0x30` | reviewed | 3->3 | 3->4 | 460/0/343/49/96 | 4 | 0 | - | Audited (`room-30.md`): 0 tears/passages/off-ground; 1693 north border holes (`437,26`), 4 jumps (96 px), 460/1776 low south |
| 31 | `0x0A` | reviewed | 3->3 | 3->4 | 0/0/4135/216/75 | 4 | 0 | - | Audited (`room-0a.md`): 0 holes/tears/passages; 2373 jumps (1465 west wall, worst 48 px), 2 hidden, 5 off-ground; strong market paint |
| 32 | `0x29` | reviewed | 3->4 | 3->4 | 240/0/1155/99/104 | 3 | 0 | - | Audited (`room-29.md`): **0 holes/tears/jumps/tall/passages/hidden/off-ground**; 240/512 low south balcony rim |
| 33 | `0x0B` | reviewed | 3->3 | 3->4 | 0/5/5153/156/100 | 5 | 0 | - | Audited (`room-0b.md`): 0 holes/tears; 1182 colonnade jumps (worst 56 px, Bug 162), 5 pool-step passages, 4 pool off-ground |
| 34 | `0x1C` | reviewed | 3->3 | 3->4 | 0/0/1645/156/121 | 4 | 0 | - | Audited (`room-1c.md`): 0 holes/tears/passages; 264 jumps (worst 48 px), 4 pillar hidden, 3 off-ground; crisp plaza |
| 35 | `0x46` | reviewed | 3->4 | 3->4 | 48/1/834/105/162 | 2 | 0 | - | Audited (`room-46.md`, scene-locked): **0 holes/tears/jumps/tall/hidden**; 48/880 low south, 1 podium passage, 1 off-ground |
| 36 | `0x18` | reviewed | 3->3 | 3->4 | 52/0/1052/122/134 | 3 | 0 | - | Audited (`room-18.md`): 0 holes/tears/passages/hidden/off-ground; 858 ribcage wall jumps (worst 134 px; `y=16` worsened to 890) |
| 37 | `0x02` | reviewed | 3->3 | 3->4 | 0/48/2535/165/255 | 5 | 0 | - | Audited (`room-02.md`): 0 holes/tears; 1517 jumps (792 west side, worst 138 px), 48 dome/gate passages, 5 hidden, 7 off-ground |
| 38 | `0x68` | reviewed | 3->3 | 3->4 | 0/1/1201/61/235 | 4 | 0 | - | Audited (`room-68.md`): 0 holes/tears/hidden; 1051 cliff jumps (worst 235 px), 1 passage, 6 surf `-9`; crisp village/waves |
| 39 | `0x54` | reviewed | 3->4 | 3->4 | 32/0/1082/140/98 | 3 | 0 | - | Audited (`room-54.md`): **0 holes/tears/passages/hidden/off-ground**, 32/2080 box, 11 `y=0` jumps (98 px) — near-5/5 hall |
| 40 | `0x1B` | reviewed | 3->3 | 3->4 | 0/13/1933/113/81 | 4 | 0 | - | Audited (`room-1b.md`): 0 tears/hidden/off-ground; 1881 north border holes, 129 jumps (worst 34 px), 13 dune-ridge steps |
| 41 | `0x38` | reviewed | 2->4 | 3->4 | 0/0/2317/19/34 | 2 | 0 | - | Audited (`room-38.md`): **0 holes/tears/passages/hidden/off-ground**; 1819 foliage jumps (10 tall, worst 34 px) |
| 42 | `0x5C` | reviewed | 2->4 | 3->4 | 0/0/130/19/34 | 2 | 0 | - | Audited (`room-5c.md`): **0 holes/tears/passages/hidden/off-ground**; 16 jumps (1 tall, worst 28 px) — very clean |
| 43 | `0x5A` | reviewed | 3->3 | 3->4 | 0/8/1546/104/104 | 4 | 0 | - | Audited (`room-5a.md`): 0 holes/tears/hidden; 876 cliff jumps (worst 104 px), 8 passages, 4 river `-9`; crisp reflections |
| 44 | `0x03` | reviewed | 3->3 | 3->4 | 0/40/2624/161/255 | 4 | 0 | - | Audited (`room-03.md`): 0 holes/tears; 596 jumps (worst 87 px), 40 dome/gate passages, 2 hidden, 12 off-ground; great orrery |
| 45 | `0x0E` | reviewed | 3->4 | 3->4 | 108/0/294/42/160 | 4 | 0 | - | Audited (`room-0e.md`): 0 tears/passages/hidden/off-ground; 6-dot hole `37,304`, 4 `y=0` jumps (48 px), 108/116 low south |
| 46 | `0x41` | reviewed | 2->4 | 3->4 | 0/0/523/2/24 | 2 | 0 | - | Audited (`room-41.md`): 0 tears/passages/hidden/off-ground; 22-dot west hole, 2 tall cells (24 px) |
| 47 | `0x2C` | fixed+verified | 3->4 | 3->4 | 216/0/1001/73/50 | 3 | 2 | 001fab6 | `rough.inc`: `kRoughHall 168` — boxes **`216->0 px`**, jumps **`321->7`**, tall **`17->2`**, 0 holes/tears (`flat 0.56%`) |
| 48 | `0x47` | reviewed | 3->4 | 3->4 | 528/0/0/0/0 | 2 | 0 | - | Audited (`room-47.md`): **0 holes/tears/jumps/tall/passages/hidden/off-ground**; 528/1344 low south, dark boss face in north alcove |
| 49 | `0x1F` | reviewed | 3->4 | 3->4 | 0/2/4260/119/65 | 2 | 0 | - | Audited (`room-1f.md`, scene-locked): **0 holes/tears/jumps/tall/hidden**; 2 16-px steps, 4 water `-9` |
| 50 | `0x35` | reviewed | 4->3 | 3->4 | 336/0/3245/190/46 | 2 | 0 | - | Audited (`room-35.md`): 0 holes/tears/passages/hidden/off-ground; 1691 cave-rim jumps (46 px), 336/520 open cave south |
| 51 | `0x60` | reviewed | 3->4 | 3->4 | 72/0/245/28/164 | 1 | 0 | - | Audited (`room-60.md`): **0 holes/tears/jumps/tall/passages/hidden/off-ground**; 72/128 low south note only |
| 52 | `0x28` | reviewed | 3->4 | 3->4 | 128/0/294/42/112 | 1 | 0 | - | Audited (`room-28.md`): **0 holes/tears/passages/hidden/off-ground**, 1 edge jump (112 px), 128/2356 box — near-5/5 |
| 53 | `0x76` | reviewed | 3->3 | 3->4 | 0/0/1071/110/65 | 2 | 0 | - | Audited (`room-76.md`): 0 holes/tears/passages; 136 jumps (8 tall, 35 px), 10 canopy hidden, 3 off-ground |
| 54 | `0x32` | reviewed | 3->3 | 3->4 | 0/0/1004/88/81 | 2 | 0 | - | Audited (`room-32.md`): 0 holes/tears/passages; 736 facade jumps (77 px), 4 hidden, 5 off-ground; crisp Podunk street |
| 55 | `0x1E` | reviewed | 3->4 | 3->4 | 60/0/574/42/112 | 2 | 0 | - | Audited (`room-1e.md`, scene-locked): 0 tears/passages/hidden/off-ground; 13-dot hole `165,16`, 6 edge jumps, 60/424 box |
| 56 | `0x77` | reviewed | 3->4 | 3->4 | 100/0/343/28/112 | 2 | 0 | - | Audited (`room-77.md`): 0 tears/passages; 8-dot hole `195,16`, 3 edge jumps, 1 hidden, 1 off-ground, 100/540 box |
| 57 | `0x2E` | clean | 3->5 | 3->5 | 0/0/392/49/128 | 0 | 0 | - | Audited (`room-2e.md`): **0 holes/tears/jumps/tall/passages/hidden/off-ground** — spotless Fire Eyes hut |
| 58 | `0x72` | reviewed | 3->4 | 3->4 | 232/0/394/29/38 | 2 | 0 | - | Audited (`room-72.md`): 0 tears/passages/hidden/off-ground; 12-dot hole `37,824`, 7 pillar jumps (53 px), 232/1200 box |
| 59 | `0x79` | reviewed | 3->2 | 3->4 | 200/0/197/29/48 | 3 | 0 | - | Audited (`room-79.md`): **477 tears** = Bug 163 (`Read1()`), 1-dot hole, 1 jump (48 px), 13 pipe `-9`, 176/7924 box |
| 60 | `0x49` | reviewed | 3->4 | 3->4 | 0/1/322/46/112 | 2 | 0 | - | Audited (`room-49.md`): **0 holes/tears/hidden/off-ground**; 10 edge jumps (112 px), 1 passage (`498,174`) |
| 61 | `0x44` | reviewed | 3->4 | 3->4 | 128/0/98/14/96 | 1 | 0 | - | Audited (`room-44.md`): **0 holes/tears/jumps/tall/passages/off-ground**; 7 hidden in wall corridors, 128/604 box |
| 62 | `0x69` | reviewed | 3->3 | 4->4 | 0/3/7937/371/108 | 2 | 0 | - | Audited (`room-69.md`): 0 holes/tears/hidden; 2387 cliff jumps (79 tall, 72 px), 3 passages, 1 off-ground |
| 63 | `0x40` | reviewed | 3->3 | 3->4 | 0/0/653/44/105 | 2 | 0 | - | Audited (`room-40.md`): 0 holes/tears/passages; 475 cliff jumps (53 px), 1 hidden, 4 swamp `-9` |
| 64 | `0x6E` | reviewed | 4->3 | 4->4 | 772/3/5302/245/149 | 3 | 0 | - | Audited (`room-6e.md`): 4205 north holes, 3922 jumps (149 px), 772/1004 box; `kRoughHall 144` rejected (holes `4205->5428`) |
| 65 | `0x57` | reviewed | 4->3 | 4->4 | 456/0/2127/435/36 | 2 | 0 | - | Audited (`room-57.md`): 0 holes/tears/passages; 1063 jumps (36 px), 456/4496 box; `kRoughHall 48` rejected (`flat 24.66%`) |
| 66 | `0x63` | reviewed | 3->4 | 3->4 | 32/4/245/35/64 | 2 | 0 | - | Audited (`room-63.md`): **0 holes/tears/jumps/tall/off-ground**; 4 steps `0<->64`, 1 hidden, 32/96 box |
| 67 | `0x52` | clean | 3->5 | 3->5 | 0/0/614/52/56 | 0 | 0 | - | Audited (`room-52.md`, scene-locked): **0 holes/tears/jumps/tall/passages/hidden/off-ground** — spotless volcano peak |
| 68 | `0x51` | reviewed | 3->4 | 3->4 | 28/0/392/28/76 | 1 | 0 | - | Audited (`room-51.md`): **0 tears/jumps/tall/passages/hidden/off-ground**; 2-dot hole `549,178`, 28/1552 box |
| 69 | `0x6B` | reviewed | 3->3 | 3->3 | 0/0/1218/47/51 | 2 | 0 | - | Audited (`room-6b.md`): 0 holes/tears/passages; 903 jumps (51 px); east bank has pre-existing 2D tile corruption in state |
| 70 | `0x01` | reviewed | 3->4 | 3->4 | 0/0/990/41/38 | 1 | 0 | - | Audited (`room-01.md`): 0 holes/tears/passages/hidden; 15 tall cells (34 px), 5 swamp/hut off-ground |
| 71 | `0x13` | reviewed | 3->4 | 3->4 | 0/0/139/24/48 | 0 | 0 | - | Audited (`room-13.md`): **0 holes/tears/tall/passages/hidden/off-ground**; 37 tiny jumps (16 px max) |
| 72 | `0x6C` | reviewed | 3->4 | 3->4 | 0/3/74/12/44 | 2 | 0 | - | Audited (`room-6c.md`): **0 holes/tears/tall** (15 px max); 3 tiny under-hedge spots, 3 hidden, 5 off-ground |
| 73 | `0x21` | reviewed | 3->4 | 3->4 | 0/0/390/23/41 | 1 | 0 | - | Audited (`room-21.md`): **0 holes/tears/jumps/tall/passages**; 2 hidden, 3 off-ground; crisp waterfall |
| 74 | `0x73` | reviewed | 4->4 | 3->4 | 64/0/1176/168/40 | 1 | 0 | - | Audited (`room-73.md`, `--wait 300`): **0 tears/jumps/tall/passages/hidden/off-ground**; 20-dot hole, 64/1260 box |
| 75 | `0x36` | reviewed | 3->4 | 3->4 | 76/0/157/2/29 | 1 | 0 | - | Audited (`room-36.md`): **0 holes/tears/passages/hidden/off-ground**; 2 tall cells (29 px), open clearing |
| 76 | `0x65` | reviewed | 4->4 | 3->4 | 0/64/0/0/0 | 1 | 0 | - | Audited (`room-65.md`): **0 holes/tears/jumps/tall/hidden**; 67 swamp bank/bridge passages, 50 water `-9` |
| 77 | `0x27` | reviewed | 3->4 | 3->4 | 0/0/396/9/34 | 1 | 0 | - | Audited (`room-27.md`): **0 holes/tears/passages/hidden/off-ground**; 3 tall cells (29 px); great mammoth skull |
| 78 | `0x45` | reviewed | 2->4 | 4->4 | 160/0/539/77/96 | 1 | 0 | - | Audited (`room-45.md`): **0 holes/tears/passages/hidden/off-ground**; 13 edge jumps (96 px), 160/832 box |
| 79 | `0x37` | reviewed | 3->4 | 3->4 | 0/0/131/6/31 | 0 | 0 | - | Audited (`room-37.md`, `--wait 300`): **0 holes/tears/tall/passages/hidden/off-ground**; 12 tiny jumps (18 px) |
| 80 | `0x26` | clean | 3->5 | 3->5 | 0/0/1514/5/32 | 0 | 0 | - | Audited (`room-26.md`): **0 holes/tears/jumps/tall/passages/hidden/off-ground** — spotless clearing |
| 81 | `0x09` | clean | 3->5 | 3->5 | 0/0/264/4/33 | 0 | 0 | - | Audited (`room-09.md`, scene-locked): **0 holes/tears/jumps/tall/passages/hidden/off-ground** — spotless plaza |
| 82 | `0x33` | clean | 3->5 | 3->5 | 0/0/943/4/32 | 0 | 0 | - | Audited (`room-33.md`): **0 holes/tears/jumps/tall/passages/hidden/off-ground** — spotless Prehistoria hut |
| 83 | `0x7A` | reviewed | 3->3 | 3->3 | 0/0/50/7/26 | 2 | 0 | - | Audited (`room-7a.md`): 600-dot hole (`181,16`), **4 tears** (`160,288-176,320` = Bug 163), 16 jumps (14 px max) |
| 84 | `0x10` | clean | 4->5 | 3->5 | 32/0/392/42/176 | 0 | 0 | - | Audited (`room-10.md`, scene-locked): **0 holes/tears/jumps/tall/passages/hidden/off-ground** — spotless windows |
| 85 | `0x3D` | reviewed | 4->4 | 3->4 | 0/34/5415/14/48 | 2 | 0 | - | Audited (`room-3d.md`): 0 holes/tears; 284 jumps (73 tall, 48 px) on curved pipes, 14 pipe `-48` & 8 steps (`12.7 ms`) |
| 86 | `0x5E` | reviewed | 3->4 | 3->4 | 300/1/395/56/96 | 3 | 0 | - | Audited (`room-5e.md`): 0 holes/tears; 35 jumps (31 tall, 51 px), 3 hidden, 1 passage, 300/356 box |
| 87 | `0x31` | reviewed | 2->3 | 4->4 | 0/13/356/28/72 | 3 | 0 | - | Audited (`room-31.md`): 5063 north canopy holes (`75,16`), 222 jumps (67 px), 13 steps, 7 off-ground (`14.3 ms`) |
| 88 | `0x7D` | reviewed | 3->4 | 4->4 | 548/0/443/65/56 | 2 | 0 | - | Audited (`room-7d.md`): 0 holes/tears/passages; 6 jumps (56 px), 1 hidden, 548/2200 box (`16.2 ms`) |
| 89 | `0x2A` | reviewed | 4->3 | 4->4 | 804/2/3527/362/112 | 3 | 0 | - | Audited (`room-2a.md`): 2247 jumps (108 px), 804/836 box; `kRoughHall` 110/168 rejected (`flat 18.74%`, buried railings) |
| 90 | `0x66` | reviewed | 4->4 | 3->4 | 0/0/1019/72/44 | 1 | 0 | - | Audited (`room-66.md`): 0 holes/tears/passages/hidden/off-ground; 24 tall cliff/bank cells (38 px) |
| 91 | `0x20` | reviewed | 4->4 | 3->4 | 0/0/2063/35/48 | 1 | 0 | - | Audited (`room-20.md`): 0 holes/tears/passages/hidden/off-ground; 10 tall NW rock cells (33 px) |
| 92 | `0x6D` | reviewed | 4->4 | 3->4 | 36/4/40/1/56 | 2 | 0 | - | Audited (`room-6d.md`): 0 holes/tears/hidden/off-ground; 1 jump (56 px), 4 grate steps (`0<->12`), 36/92 box |
| 93 | `0x07` | reviewed | 4->4 | 3->4 | 0/3/1015/19/36 | 2 | 0 | - | Audited (`room-07.md`): 0 holes/tears/hidden; 13 tall cells (36 px), 3 water `-9`, 3 arch/gondola passages |
| 94 | `0x06` | reviewed | 4->4 | 3->4 | 0/23/2158/132/123 | 3 | 0 | - | Audited (`room-06.md`): 0 holes/tears; panel 5 dark seam strip by pyramid stair, 7 tall cells (28 px), 18 pass & 18 off-ground |
| 95 | `0x17` | reviewed | 2->3 | 4->4 | 64/0/0/0/0 | 1 | 0 | - | Audited (`room-17.md`): **0 jumps/tears/passages/hidden/off-ground**; 1541-dot hole (`35,216` north bone border), 64/64 box |
| 96 | `0x04` | reviewed | 4->4 | 3->4 | 0/0/142/0/23 | 1 | 0 | - | Audited (`room-04.md`): **0 holes/tears/tall/passages** (23 px max); 1 hidden (20%), 2 surf `-9` |
| 97 | `0x7E` | reviewed | 3->4 | 3->4 | 0/0/442/56/80 | 1 | 0 | - | Audited (`room-7e.md`): **0 holes/tears/passages/off-ground**; 2 edge jumps (80 px), 2 hidden |
| 98 | `0x0F` | reviewed | 4->3 | 4->4 | 992/0/3406/221/78 | 2 | 0 | - | Audited (`room-0f.md`): 3307 jumps (78 px), 992/1460 box; `kRoughHall` 64-96 cut jumps->46 but `flat 3.10%` (`y=0..23`) |
| 99 | `0x4A` | clean | 4->5 | 3->5 | 0/0/0/0/0 | 0 | 0 | - | Audited (`room-4a.md`): **0 holes/tears/jumps/tall/passages/hidden/off-ground** — spotless Omnitopia corridor |
| 100 | `0x5F` | clean | 4->5 | 3->5 | 0/0/0/0/0 | 0 | 0 | - | Audited (`room-5f.md`): **0 holes/tears/jumps/tall/passages/hidden/off-ground** — clean dark chasm (void edge in p5) |
| 101 | `0x08` | reviewed | 3->4 | 4->4 | 0/4/4072/58/79 | 2 | 0 | - | Audited (`room-08.md`): 0 holes/tears; 8 tall border cells (79 px), 4 canal steps, 3 `-16` off-ground, 272/636 box |
| 102 | `0x43` | reviewed | 3->4 | 4->4 | 0/0/294/28/96 | 1 | 0 | - | Audited (`room-43.md`): **0 tears/tall/passages/off-ground** (16 px max); 10-dot hole (`603,127`), 1 hidden (6%) |
| 103 | `0x4D` | reviewed | 4->3 | 4->4 | 0/19/2850/95/60 | 3 | 0 | - | Audited (`room-4d.md`): 4404 north arch jumps (192 px), 5-dot hole, 7 off-ground, 61 passage flags; strong sunlight paint |
| 104 | `0x3F` | reviewed | 4->4 | 3->4 | 0/0/245/7/184 | 1 | 0 | - | Audited (`room-3f.md`): **0 holes/tears/passages/hidden/off-ground**; 1 tall cell (184 px Magmar stack); great lava |
| 105 | `0x74` | reviewed | 4->4 | 3->4 | 136/0/49/7/96 | 2 | 0 | - | Audited (`room-74.md`): **0 tears/tall/passages/off-ground** (20 px max); 21-dot hole, 1 hidden, 136/592 box |
| 106 | `0x2B` | reviewed | 4->4 | 3->4 | 0/11/871/29/62 | 2 | 0 | - | Audited (`room-2b.md`): 0 holes/tears/off-ground; 11 tall cells (41 px), 1 hidden, 11 stair/pillar passages |
| 107 | `0x78` | fixed+verified | 4->4 | 4->4 | 772/0/1241/97/97 | 3 | 2 | 48c52d6 | `rough.inc`: `kRoughHall 160` — boxes **`772->316/800`**, jumps **`1243->17`**, tall `97->15`, 0 holes/tears (`flat 0.31%`) |
| 108 | `0x4F` | reviewed | 4->4 | 3->4 | 0/0/880/31/80 | 1 | 0 | - | Audited (`room-4f.md`): **0 holes/tears/hidden/passages**; 25 tall cliff cells (80 px), 6 surf `-9` |
| 109 | `0x62` | reviewed | 4->4 | 4->4 | 0/0/5815/87/46 | 2 | 0 | - | Audited (`room-62.md`): 0 holes/tears/passages; 27 tall roofline cells (46 px), 5 hidden, 1 off-ground |
| 110 | `0x4C` | reviewed | 4->4 | 4->4 | 0/6/650/21/96 | 2 | 0 | - | Audited (`room-4c.md`): 0 holes/tears; 1 tall cell (63 px), 1 hidden, 4 off-ground, 6 water steps |
| 111 | `0x4E` | reviewed | 4->4 | 4->4 | 0/0/9756/7/94 | 1 | 0 | - | Audited (`room-4e.md`): **0 holes/tears/passages/off-ground**; 1 tall cell (94 px), 4 border hidden |
| 112 | `0x34` | clean | 4->5 | 4->5 | 140/0/0/0/0 | 0 | 0 | - | Audited (`room-34.md`, prototype hut): **0 holes/tears/jumps/tall/passages/hidden/off-ground** — spotless hut interior |
| 113 | `0x58` | fixed+verified | 4->4 | 4->4 | 228/0/1440/171/72 | 3 | 2 | 48c52d6 | `rough.inc`: `kRoughHall 96` — boxes **`228->0`**, jumps **`810->3`**, tall `100->3`, 0 tears/hidden (`flat 0.80%`; void holes +117) |
| 114 | `0x39` | reviewed | 4->3 | 4->4 | 320/6/1240/122/56 | 3 | 0 | - | Audited (`room-39.md`): 508-dot hole (`427,304`), 108 tall tower cells (56 px), 3 off-ground, 6 passages |
| 115 | `0x3A` | reviewed | 4->4 | 4->4 | 0/0/1091/0/18 | 1 | 0 | - | Audited (`room-3a.md`): **0 holes/tears/tall/passages** (18 px max); 3 border hidden, 1 border off-ground |
| 116 | `0x14` | reviewed | 4->4 | 4->4 | 160/0/557/42/178 | 1 | 0 | - | Audited (`room-14.md`): **0 holes/tears/passages/hidden/off-ground**; 4 tall edge cells (178 px), 160/400 box |
| 117 | `0x25` | reviewed | 4->4 | 4->4 | 0/20/2834/86/53 | 2 | 0 | - | Audited (`room-25.md`): 0 holes/tears; 80 tall cliff/hut cells (53 px), 20 ramp steps, 2 off-ground, 1 hidden |
| 118 | `0x42` | reviewed | 4->4 | 4->4 | 16/0/686/84/64 | 1 | 0 | - | Audited (`room-42.md`): **0 holes/tears/passages/hidden/off-ground**; 8 edge jumps (64 px), 16/1988 box |
| 119 | `0x23` | fixed+verified | 4->5 | 4->5 | 288/0/62/0/13 | 1 | 1 | 0d06b06 | `rough.inc`: `kRoughHall 94` — boxes **`288->96/472`**, jumps **`64->2`**, 0 tall, hidden `35->21%` (`flat 0.16%`) |
| 120 | `0x05` | reviewed | 4->4 | 4->4 | 0/2/1319/51/38 | 2 | 0 | - | Audited (`room-05.md`): 0 holes/tears; 40 tall cliff cells (38 px), 2 steps, 5 surf `-9`, 3 hidden |
| 121 | `0x64` | reviewed | 4->4 | 4->4 | 0/0/147/0/22 | 1 | 0 | - | Audited (`room-64.md`): **0 tears/jumps/tall/passages/hidden/off-ground**; 9-dot hole (`91,129`) |
| 122 | `0x5D` | clean | 5->5 | 4->5 | 0/0/0/0/0 | 0 | 0 | - | Audited (`room-5d.md`): **0 holes/tears/jumps/tall/passages/off-ground**; 3 tree/wall hidden — spotless courtyard |
| 123 | `0x15` | clean | 5->5 | 5->5 | 0/0/0/0/0 | 0 | 0 | - | Audited (`room-15.md`, test map): **0 tears/jumps/tall/passages/hidden/off-ground** (margin holes only) |
| 124 | `0x50` | flat-ok | 5->5 | 5->5 | 0/0/0/0/0 | 0 | 0 | - | Verified (`room-50.md`): `kRoughPicture`, `draws nothing`, `flat 0.00%` |
| 125 | `0x53` | flat-ok | 5->5 | 5->5 | 0/0/0/0/0 | 0 | 0 | - | Verified (`room-53.md`): `kRoughPicture`, `draws nothing`, `flat 0.00%` |
| 126 | `0x61` | flat-ok | 5->5 | 5->5 | 0/0/0/0/0 | 0 | 0 | - | Verified (`room-61.md`): `kRoughPicture`, `draws nothing`, `flat 0.00%` |
| 127 | `0x6A` | flat-ok | 5->5 | 5->5 | 0/0/0/0/0 | 0 | 0 | - | Verified (`room-6a.md`): `kRoughPicture`, `draws nothing`, `flat 0.00%` |

## Final Whole-Game Sign-Off (2026-12-28)

All **127 / 127** rooms checked across Waves 1–12: **16 fixed+verified**, **11 clean**, **4 flat-ok** (`0x50` `0x53` `0x61` `0x6A`), **96 reviewed**.

| Check | Baseline (`07c7369`) | Final (`0d06b06`) |
|---|---|---|
| `survey.mts` jumps / tall (≥ 24 px) | 241,258 / 14,228 | **230,115 / 13,766** (-11,143 / -462) |
| `survey.mts` raw tears (non-walkable) | 0 | 5 (`0x3E`: 1 at `1200,144`; `0x74`: 4 at `96,224`; both `0` under `--walk`, from upstream pipe changes) |
| `boxes.mts` full boxes (no low south) | 13 / 67 | **15 / 67** (added `0x2C`, `0x58`; lowered `0x0C`, `0x78`, `0x23`) |
| `passages.mts` under something / rooms | 552 / 43 | **505 / 42** (-47 / -1) |
| `heights.mts` | baseline | 30 rooms refreshed (`docs/3d/heights/`); 123 active, 95 flagged, 4 flat |
| `scenes.mts record attract newgame` | — | `attract` **6/6 clean**; `newgame` **6/7** (`0x46` 0.83 pre-existing) |
| `lab.mts sync` (`SOE_LAB_JOBS=2`) | — | **4/4 exit 0** |
| `cmake --build -j4` & `ctest` | — | **20/20 (100%) passed** (517.41 s) |
| `rooms-3d`, `ai-context`, `review` tests | — | **all passed** |

**Rejected `kRoughHall` experiments (archived in `out/renderer/archive/2026-12-28-walk-audit/steps/`):** `0x11` (blocked hearth fire), `0x3E` (buried curved pipes/lizard), `0x57` (`flat 24.66%`), `0x6E` (holes `4205→5428`), `0x2A` (`flat 18.74%`/`18.80%`, buried railings/openings), `0x0F` (`flat 3.10%` on `y=0..23`, likely `kRoughHall` + `kRoughSlit` interaction).

**Open systemic follow-ups:** Bug 163 (`Read1()` south-window tears in `0x12`, `0x79`, `0x7A`), Bugs 161 (`0x1D`) and 162 (`0x0B`), Bugs 123/29 (`0x55`/`0x56`), widescreen border magenta strips (`Border()`), and the 5 non-walkable pipe tears (`0x3E`, `0x74`).
