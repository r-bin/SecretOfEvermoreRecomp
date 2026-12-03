// The SPC700's writes to audio RAM from NMI K to NMI K + n, MesenCE (Lua write callback) against the recomp
// (SNESRECOMP_ARAM_LOG, a diagnostic build of snesrecomp's apu.c): the S-DSP step each write meets, MesenCE minus recomp,
// counted by the recomp's opcode and access cycle, and the first writes that differ. A write that meets a different
// S-DSP step can change what the S-DSP decodes (BRR) or reads back (echo) without any $F3 access differing
// (docs/imperfections/dsp-endx-read.md).
//
//   node tools/compare/probes/aram-steps.mts <rom> <replay> <K> [n=1] [lo=0000] [hi=FFFF]
import { resolve } from 'node:path';
import { runMesen } from '../mesen.mts';
import { runRecomp, defaultExe } from '../recomp.mts';

const [romArg, replay, ks, nArg = '1', loArg = '0000', hiArg = 'FFFF'] = process.argv.slice(2);
if (!ks) { console.error('usage: aram-steps.mts <rom> <replay> <K> [n] [lo] [hi]'); process.exit(2); }
const rom = resolve(romArg), K = +ks, n = +nArg, lo = parseInt(loArg, 16), hi = parseInt(hiArg, 16), exe = defaultExe();
const base = { rom, align: 'nmi' as const, regions: ['wram' as const], replay, to: K + n + 1, stride: 1_000_000, atNmi: true };
const lua = `
local ref = nil
emu.addEventCallback(function()
  if nmi_taken == ${K} and not ref then
    ref = emu.addMemoryCallback(function(a, v)
      local st = emu.getState()
      if nmi_taken < ${K + n} then print(string.format("AW %04X %02X %d %d", a, v, st["spc.cycle"], st["spc.dsp.step"])) end
    end, emu.callbackType.write, ${lo}, ${hi}, emu.cpuType.spc, emu.memType.spcMemory)
  end
end, emu.eventType.nmi)
`;
type W = { adr: number; val: number; cycle: number; step: number; where: string };
const M: W[] = [], R: W[] = [];
await runMesen({ ...base, lua, onNmi: () => {}, onLine: l => {
    if (!l.startsWith('AW ')) return;
    const p = l.split(' ');
    M.push({ adr: parseInt(p[1], 16), val: parseInt(p[2], 16), cycle: Math.floor(+p[3] / 2), step: +p[4], where: '' });
} }, () => {}).done;
if (!M.length) { console.error('no writes from MesenCE'); process.exit(1); }
process.env.SNESRECOMP_ARAM_LOG = '1';
let rest = '';
const to = M[M.length - 1].cycle + 64;
await runRecomp({ ...base, exe, onNmi: () => {}, onStderr: chunk => {
    const lines = (rest + chunk.toString()).split('\n');
    rest = lines.pop()!;
    for (const l of lines) {
        const m = /^\[pl\] AW ([0-9A-F]{4}) ([0-9A-F]{2}) (\d+) (\d+) ([0-9A-F]{2}) (\d+) ([0-9A-F]{4})/.exec(l);
        if (!m) continue;
        const adr = parseInt(m[1], 16), cycle = +m[3];
        if (adr < lo || adr > hi || cycle < M[0].cycle - 64 || cycle > to) continue;
        R.push({ adr, val: parseInt(m[2], 16), cycle, step: +m[4], where: `${m[7]} op ${m[5]} c${m[6]}` });
    }
} }, () => {}).done;
const hx = (v: number, w = 2) => v.toString(16).toUpperCase().padStart(w, '0');
const show = (w?: W) => w ? `${w.cycle} $${hx(w.adr, 4)}=${hx(w.val)} s${w.step} ${w.where}` : '-';
console.log(`MesenCE ${M.length} writes from cycle ${M[0].cycle}, recomp ${R.length} from ${R[0]?.cycle}`);
// MesenCE's callback also sees the S-DSP's own echo writes (2 bytes at each of the steps it reports as 30 and 31);
// the recomp logs the SPC700's only. Drop MesenCE's writes there that the recomp does not have.
const r0 = R.findIndex(r => r.adr === M[0].adr && r.val === M[0].val && r.cycle >= M[0].cycle - 4);
const hist = new Map<string, number>();
const pairs: [W, W][] = [];
let first = -1;
for (let i = 0, j = r0; i < M.length && j < R.length; i++) {
    const m = M[i], r = R[j];
    if (m.adr !== r.adr || m.val !== r.val) {
        if (m.step === 30 || m.step === 31) continue;
        if (first < 0) first = pairs.length;
        pairs.push([m, r]);
        break;
    }
    j++;
    pairs.push([m, r]);
    const d = (m.step - r.step + 32) % 32;
    const k = `d${d} ${r.where.replace(/^[0-9A-F]{4} /, '')}`;
    hist.set(k, (hist.get(k) ?? 0) + 1);
    if (d && first < 0) first = pairs.length - 1;
}
console.log(`${pairs.length} writes paired`);
for (const [k, v] of [...hist].sort()) console.log(`${k}: ${v}`);
if (first >= 0) {
    console.log(`first write that differs, #${first}:`);
    for (let j = Math.max(0, first - 6); j <= Math.min(pairs.length - 1, first + 3); j++)
        console.log(`${j === first ? '>' : ' '} ${show(pairs[j][0]).padEnd(28)} ${show(pairs[j][1])}`);
} else console.log('every paired write meets the same S-DSP step');
