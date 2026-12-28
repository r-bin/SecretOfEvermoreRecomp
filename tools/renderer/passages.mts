// Doors, arches, crossings, secret passages: where the game lets somebody walk, and the 3D maps mod lifts or drops them on the way. Whoever goes through a door
// keeps the floor he came on; what is painted over him is over him. Where his floor jumps between two spots one walks between, he stands on top of the arch for a
// moment, or inside the wall. The ways are the game's own (its collision, plane by plane), the floors what the mod works out. No picture is needed. Needs `lab.mts build`.
//
//   node tools/renderer/passages.mts [room ...]        # all rooms with a state, half a minute; a line a place, the worst room first
//        [--out file.json]: keep them                  [--against file.json]: only what came and what went since
//   room@x,y,plane is the place, as `lab.mts look` takes it: the skeleton there shows what he walks through.
import { existsSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { STATES, each, run } from './lab.mts';

const NODE = 4;      // room pixels
export type Ways = { w: number; h: number; low: Float32Array; high: Float32Array; level: Float32Array; walk: Uint8Array; cover: Uint8Array; floor: Float32Array[]; words: Uint16Array };
export type Place = { x: number; y: number; plane: number; from: number; to: number; long: number; kind: 'over' | 'step'; down?: boolean };

/** The end of what M3dWorldDump writes: the four floors and the collision words. */
export function parseWays(file: Buffer): Ways {
    const w = file.readInt32LE(0), h = file.readInt32LE(4), n = w * h, floats = (at: number): Float32Array => new Float32Array(file.buffer.slice(file.byteOffset + at, file.byteOffset + at + 4 * n)), planes = 8 + 20 * n, words = planes + 16 * n;
    return { w, h, low: floats(8), high: floats(8 + 4 * n), level: floats(8 + 8 * n), walk: file.subarray(8 + 16 * n, 8 + 17 * n), cover: file.subarray(8 + 17 * n, 8 + 18 * n), floor: [0, 1, 2, 3].map(p => floats(planes + 4 * n * p)), words: new Uint16Array(file.buffer.slice(file.byteOffset + words, file.byteOffset + words + n / 8)) };
}

/** Is this pixel of a cell with this collision word closed to somebody on a plane? (docs/renderer/terraces.md; the game's own routine at $90:9DE8) */
export function closed(word: number, plane: number, x: number, y: number): boolean {
    const same = (word >> 4 & 3) === plane, other = (word >> 4 & 3) ^ plane;
    if ((word & 0x100) && (word >> 8 & 15) === 7) return true;
    if (!same && !(word & 0x40) && ((other & 2) || !(word & 0x2000))) return true;
    if ((word & 0x40) ? !same : word & 0x2000) return false;
    switch (word & 15) {
        case 15: return true;
        case 2: case 6: return y >= x;
        case 1: case 5: return x + y >= 15;
        case 10: case 14: return x + y <= 15;
        case 9: case 13: return y <= x;
        case 3: case 4: return y >= 8;
        case 11: case 12: return y < 8;
        case 8: return x >= 8;
        case 7: return x < 8;
        default: return false;
    }
}

const MOST = 9, LEAST = 2;      // a stair of four pixels a node and its rounding are none; nodes beside each other, or nobody fits through
/**
 * Where two spots beside each other that one can walk between lie at different heights. over: one of them has something painted over it, he is behind it in the game: he stands on top of it here.
 * step: a floor that ends at once.
 */
export function places(m: Ways): Place[] {
    const { w, h } = m, cw = w / 4, out: Place[] = [], planes = new Set([...m.words].map(v => v >> 4 & 3));
    for (const plane of planes) {
        const open = new Uint8Array(w * h), floor = m.floor[plane];
        for (let i = 0; i < w * h; i++) { const x = i % w, y = (i - x) / w; open[i] = +!closed(m.words[(y >> 2) * cw + (x >> 2)], plane, (x & 3) * NODE + 2, (y & 3) * NODE + 2); }
        // Only where one gets to: a patch of its own among the rocks is no way.
        const patch = new Int32Array(w * h).fill(-1), size: number[] = [];
        for (let s = 0; s < w * h; s++) {
            if (!open[s] || patch[s] >= 0) continue;
            const todo = [s], id = size.length;
            patch[s] = id;
            for (let k = 0; k < todo.length; k++) {
                const i = todo[k], x = i % w;
                for (const n of [x ? i - 1 : -1, x + 1 < w ? i + 1 : -1, i - w, i + w]) if (n >= 0 && n < w * h && open[n] && patch[n] < 0) patch[n] = id, todo.push(n);
            }
            size.push(todo.length);
        }
        const behind = (i: number): boolean => m.cover[i] > 0 && !(m.words[(Math.floor(i / w) >> 2) * cw + (i % w >> 2)] & 0x1000);
        for (const down of [true, false]) {
            const by = down ? w : 1, along = down ? 1 : w;
            for (let line = 0; line < (down ? h - 1 : w - 1); line++) {
                let run: number[] = [];
                const end = (): void => {
                    if (run.length >= LEAST) {
                        const i = run[run.length >> 1], x = i % w, y = (i - x) / w;
                        out.push({ x: x * NODE + 2, y: y * NODE + 2, plane, from: Math.round(floor[i + by]), to: Math.round(floor[i]), long: run.length * NODE, down, kind: run.some(k => behind(k) || behind(k + by)) ? 'over' : 'step' });
                    }
                    run = [];
                };
                for (let k = 0; k < (down ? w : h); k++) {
                    const i = line * by + k * along;
                    if (open[i] && open[i + by] && size[patch[i]] >= 48 && Math.abs(floor[i] - floor[i + by]) > MOST && (!run.length || Math.abs(floor[i] - floor[run[0]]) < MOST)) run.push(i); else end();
                }
                end();
            }
        }
    }
    return out.sort((a, b) => a.y - b.y || a.x - b.x);
}

/** What the mod works out for a room; null when it draws nothing there by that frame. */
export async function measure(room: string, frame: number): Promise<Ways | null> {
    const start = (): Promise<string> => run({ name: `passages-${room}`, state: join(STATES, `${room}.sav`), frame, timeout: 8000, script: `loadstate 0\nturbo on\nwait ${frame + 4}\nquit\n`,
        env: { SOE_MAPS3D_SCALE: '1', SOE_MAPS3D_WATER: '0', SOE_MAPS3D_SMOKE: '0', SOE_MAPS3D_EVERY: '10' } });
    const dir = await start().catch(() => start()), file = join(dir, 'shot', `${frame}-heights.bin`), m = existsSync(file) ? parseWays(readFileSync(file)) : null;
    rmSync(dir, { recursive: true, force: true });
    return m;
}

const say = (room: string, p: Place): string => `${room}@${p.x},${p.y},${p.plane}  ${p.kind === 'over' ? 'under something' : 'a step'}: ${p.from} to ${p.to}, ${p.long} wide`;

async function main(argv: string[]): Promise<void> {
    const opt: Record<string, string> = {}, named: string[] = [];
    for (let i = 0; i < argv.length; i++) if (argv[i].startsWith('--')) opt[argv[i].slice(2)] = argv[++i]; else named.push(argv[i].toLowerCase().replace(/^0x/, ''));
    const rooms = named.length ? named : readdirSync(STATES).filter(f => /^[0-9a-f]{2}\.sav$/.test(f)).map(f => f.slice(0, 2)).sort(), found: Record<string, Place[]> = {}, none: string[] = [];
    await each(rooms, async room => { const m = await measure(room, 40) ?? await measure(room, 120); if (m) found[room] = places(m); else none.push(room); });
    if (opt.out) writeFileSync(opt.out, JSON.stringify(found));
    const old: Record<string, Place[]> | null = opt.against ? JSON.parse(readFileSync(opt.against, 'utf8')) : null, key = (p: Place): string => `${p.x},${p.y},${p.plane}`;
    const list = Object.entries(found).sort((a, b) => b[1].length - a[1].length || (a[0] < b[0] ? -1 : 1));
    for (const [room, all] of list) {
        if (!old) { for (const p of all) console.log(say(room, p)); continue; }
        const was = new Set((old[room] ?? []).map(key)), is = new Set(all.map(key));
        for (const p of all) if (!was.has(key(p))) console.log(`new   ${say(room, p)}`);
        for (const p of old[room] ?? []) if (!is.has(key(p))) console.log(`gone  ${say(room, p)}`);
    }
    const all = list.flatMap(([, l]) => l);
    console.log(`${list.length} rooms, ${list.filter(([, l]) => l.length).length} with such places: ${all.filter(p => p.kind === 'over').length} under something, ${all.filter(p => p.kind === 'step').length} steps${none.length ? `; nothing drawn in ${none.sort().join(' ')}` : ''}`);
}

if (process.argv[1] && resolve(process.argv[1]) === import.meta.filename) await main(process.argv.slice(2)).catch(e => { console.error((e as Error).message); process.exitCode = 1; });
