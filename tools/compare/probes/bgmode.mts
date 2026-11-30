// Which NMIs of a replay show a Mode 7 field, on MesenCE: the PPU's BG mode at each EndFrame (the field the picture
// region reads for the next NMI's key) and the room ($7E0ADB), printed as ranges of equal mode.
//
//   node tools/compare/probes/bgmode.mts <rom> <replay.mmo> [K: run to this NMI, default the movie's length]
import { resolve } from 'node:path';
import { runMesen } from '../mesen.mts';
import { readReplay } from '../replay.mts';

const [romArg, replay, ks] = process.argv.slice(2);
if (!replay) { console.error('usage: bgmode.mts <rom> <replay.mmo> [K]'); process.exit(2); }
const K = ks ? +ks : readReplay(replay).count;
// The picture at key k is the field that ended before NMI k: its mode is the one read at that EndFrame.
const lua = `
local m7_mode = -1
emu.addEventCallback(function() m7_mode = emu.getState()["ppu.bgMode"] end, emu.eventType.endFrame)
emu.addEventCallback(function()
  local room = emu.read(0x0ADB, emu.memType.snesWorkRam, false) | (emu.read(0x0ADC, emu.memType.snesWorkRam, false) << 8)
  print(string.format("M %d %d %d", nmi_taken, m7_mode, room))
end, emu.eventType.nmi)`;
const rows = new Map<number, [number, number]>();
await runMesen({ rom: resolve(romArg), align: 'nmi', regions: ['wram'], replay, to: K, stride: 1_000_000, atNmi: true, lua,
    onLine: l => { if (l.startsWith('M ')) { const p = l.split(' ').map(Number); rows.set(p[1], [p[2], p[3]]); } } }, () => {}).done;
let start = 1, cur = rows.get(1);
const out: string[] = [];
const flush = (end: number) => { if (cur) out.push(`${start}-${end} mode ${cur[0]} room $${cur[1].toString(16).toUpperCase()}`); };
for (let k = 2; k <= K; k++) {
    const r = rows.get(k);
    if (!r || !cur || r[0] !== cur[0] || r[1] !== cur[1]) { flush(k - 1); start = k; cur = r; }
}
flush(K);
const m7 = out.filter(l => / mode 7 /.test(l));
console.log(`${rows.size} NMIs; Mode 7 ranges (${m7.length}):`);
for (const l of m7) console.log('  ' + l);
if (process.env.BGMODE_ALL) for (const l of out) console.log(l);
