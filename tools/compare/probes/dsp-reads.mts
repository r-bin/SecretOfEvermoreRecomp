// The SPC700's reads and writes of the S-DSP ($F3) from NMI K to NMI K + n, MesenCE (Lua memory callbacks) against
// the recomp (SNESRECOMP_DSP_LOG): prints the first access whose kind, value, register or cycle differs, with the ones
// before it (R = read, W = write). spc-trace.mts compares pc, a and y only, and misses a read the driver moves with
// MOV dp,dp (dsp-endx-read.md); a write one clock apart changes the S-DSP without any read differing.
//
//   node tools/compare/probes/dsp-reads.mts <rom> <replay> <K> [n=1] [context=8]
import { resolve } from 'node:path';
import { runMesen } from '../mesen.mts';
import { runRecomp, defaultExe } from '../recomp.mts';

const [romArg, replay, ks, nArg = '1', ctxArg = '8'] = process.argv.slice(2);
if (!ks) { console.error('usage: dsp-reads.mts <rom> <replay> <K> [n] [context]'); process.exit(2); }
const rom = resolve(romArg), K = +ks, n = +nArg, ctx = +ctxArg, exe = defaultExe();
const base = { rom, align: 'nmi' as const, regions: ['wram' as const], replay, to: K + n + 1, stride: 1_000_000, atNmi: true };
const lua = `
local ref = nil
emu.addEventCallback(function()
  if nmi_taken == ${K} and not ref then
    ref = emu.addMemoryCallback(function(a, v)
      local st = emu.getState()
      if nmi_taken < ${K + n} then print(string.format("F3 R %d %02X %02X %d %04X", st["spc.cycle"], v, st["spc.dspReg"], st["spc.dsp.step"], st["spc.pc"])) end
    end, emu.callbackType.read, 0x00F3, 0x00F3, emu.cpuType.spc, emu.memType.spcMemory)
    emu.addMemoryCallback(function(a, v)
      local st = emu.getState()
      if nmi_taken < ${K + n} then print(string.format("F3 W %d %02X %02X %d %04X", st["spc.cycle"], v, st["spc.dspReg"], st["spc.dsp.step"], st["spc.pc"])) end
    end, emu.callbackType.write, 0x00F3, 0x00F3, emu.cpuType.spc, emu.memType.spcMemory)
  end
end, emu.eventType.nmi)
`;
type Read = [cycle: number, value: number, reg: number, kind: string, step: number, pc: string];
const M: Read[] = [], R: Read[] = [];
await runMesen({ ...base, lua, onNmi: () => {}, onLine: l => {
    if (l.startsWith("F3 ")) { const p = l.split(" "); M.push([Math.floor(+p[2] / 2), parseInt(p[3], 16), parseInt(p[4], 16), p[1], +(p[5] ?? -1), p[6] ?? '']); }
} }, () => {}).done;
if (!M.length) { console.error('no $F3 accesses from MesenCE'); process.exit(1); }
const to = M[M.length - 1][0] + 64;
process.env.SNESRECOMP_DSP_LOG = '1';
let rest = '';
await runRecomp({ ...base, exe, onNmi: () => {}, onStderr: chunk => {
    const lines = (rest + chunk.toString()).split('\n');
    rest = lines.pop()!;
    for (const l of lines) {
        const m = /^\[pl\] S([DE]) ([0-9A-F]{2}) (\d+) ([0-9A-F]{2})(?: (\d+) ([0-9A-F]{2}) (\d+) ([0-9A-F]{4}))?/.exec(l);
        if (m && +m[3] >= M[0][0] - 64 && +m[3] <= to) R.push([+m[3], parseInt(m[2], 16), parseInt(m[4], 16), m[1] === 'D' ? 'R' : 'W', m[5] ? +m[5] : -1, m[5] ? `${m[8]} op ${m[6]} c${m[7]}` : '']);
    }
} }, () => {}).done;
const hx = (v: number) => v.toString(16).toUpperCase().padStart(2, '0');
const rd = (r: Read | undefined) => r ? `${r[3]} ${r[0]} $${hx(r[2])}=${hx(r[1])} s${r[4]} ${r[5]}` : '-';
console.log(`MesenCE ${M.length} $F3 accesses from cycle ${M[0][0]}, recomp ${R.length} from ${R[0]?.[0]}`);
const r0 = R.findIndex(r => r[0] >= M[0][0] - 2 && r[2] === M[0][2] && r[3] === M[0][3]);
const shift = R[r0] ? R[r0][0] - M[0][0] : 0;
// DSP_STEPS=1: the S-DSP step each access sees, MesenCE minus recomp (mod 32), by kind and the recomp's opcode and cycle.
if (process.env.DSP_STEPS) {
    const hist = new Map<string, number>();
    for (let i = 0; i < M.length && r0 + i < R.length; i++) {
        const m = M[i], r = R[r0 + i];
        if (m[4] < 0 || r[4] < 0) continue;
        const k = `${m[3]} d${(m[4] - r[4] + 32) % 32} ${r[5].replace(/^[0-9A-F]{4} /, '')}`;
        hist.set(k, (hist.get(k) ?? 0) + 1);
    }
    for (const [k, v] of [...hist].sort()) console.log(`${k}: ${v}`);
}
for (let i = 0; i < M.length && r0 + i < R.length; i++) {
    const m = M[i], r = R[r0 + i];
    if (m[1] === r[1] && m[2] === r[2] && m[3] === r[3] && m[0] + shift === r[0]) continue;
    console.log(`part at read #${i} (cycle shift ${shift}):`);
    for (let j = Math.max(0, i - ctx); j <= i + 3; j++) console.log(`${j === i ? '>' : ' '} ${rd(M[j]).padEnd(20)} ${rd(R[r0 + j])}`);
    process.exit(0);
}
console.log(`no difference in ${M.length} accesses; recomp - MesenCE = ${shift} cycles`);
