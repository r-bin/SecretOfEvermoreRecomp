// The pad bytes the game read ($0104-$0105, $0EC6-$0EC7) after every emulated frame, MesenCE against the recomp, with each
// side's frame count and NMI key, from key F to key K: shows in which field each side took a replay's input.
//
//   node tools/compare/probes/pad-peek.mts <rom> <replay> <K> <F> [exe]
import { resolve } from 'node:path';
import { runMesen } from '../mesen.mts';
import { runRecomp, defaultExe } from '../recomp.mts';

const [romArg, replay, ks, fs, exeArg] = process.argv.slice(2);
if (!fs) { console.error('usage: pad-peek.mts <rom> <replay> <K> <F> [exe]'); process.exit(2); }
const rom = resolve(romArg), K = +ks, F = +fs, exe = exeArg ? resolve(exeArg) : defaultExe();
const peek = [0x104, 0x105, 0xEC6, 0xEC7];
const base = { rom, align: 'nmi' as const, regions: ['wram' as const], replay, to: K, stride: 1_000_000, atNmi: true, peek };
const hex = (b: number[]) => b.map(x => x.toString(16).padStart(2, '0')).join(' ');
const out: string[] = [];
const log = (side: string) => (frame: number, key: number, clock: number, bytes: number[]) => {
    if (key >= F) out.push(`${side} key ${key} frame ${frame} clock ${clock % 2 ** 32} pad ${hex(bytes)}`);
};
await Promise.all([runMesen({ ...base, onPeek: log('mesen ') }, () => {}).done, runRecomp({ ...base, exe, onPeek: log('recomp') }, () => {}).done]);
out.sort((a, b) => Number(a.split(' ')[2]) - Number(b.split(' ')[2]) || a.localeCompare(b));
console.log(out.join('\n'));
