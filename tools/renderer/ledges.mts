// Does he stop at the rock he sees? Where the way ends at something higher in the south, the game draws its rim right behind him. In space the rim stands high: near the lower edge of the picture one
// looks down steeper than the 45 degrees it was drawn for, and between him and the rim lies ground nobody can reach. This counts such rows, for every place where the way ends so, with him at the lower
// edge of the picture, the farthest the game's camera leaves him; and north of him where the wall begins further off than he stops. Needs `lab.mts build` and states. docs/renderer/terraces.md, "Behind a rim".
//
//   node tools/renderer/ledges.mts [room ...]        # a second a room: how many pixels of such borders show ground too much, how many rows, where; and the same for walls in the north
//        [--out file.json]: keep the numbers        [--against file.json]: what they were
import { readFileSync, readdirSync, writeFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { STATES, each } from './lab.mts';
import { NODE, bodyOf, type Body } from './review/body.mts';
import { gapsOf } from './review/border.mts';
import { gotTo } from './review/reach.mts';

/** `south`: pixels of borders with something higher behind them; `wrong` of them show more than MOST rows of ground too much; `rows`: how many that are at the median; `north`, `far`: walls in the north, and those that begin too late. */
export type Ledges = { south: number; wrong: number; rows: number; worst: { x: number; y: number; wide: number; rows: number }[]; north: number; far: number };
const DISTANCE = 600, LOW = 100, RISES = 12, REACH = 24, MOST = 4, LATE = 16;
/** How far south a line of sight moves while it climbs by one, `off` rows below the middle of the picture: soe_maps3d_camera.c looks from 45 degrees, DISTANCE off. */
export const slant = (off: number): number => (DISTANCE - off) / (DISTANCE + off);

/** Rows of level ground one sees from where the way ends to the first thing that hides it. `up(k)`: how high it is k rows further south than the end of the way, -Infinity: nothing there. */
export function strip(up: (k: number) => number, rate: number): number {
    let seen = 0;
    for (let d = 1; d <= REACH * NODE; d++) {
        if (up(d) > 3) return seen;
        let hidden = false;
        for (let t = d + 1; t <= d + 128 && !hidden; t++) hidden = up(t) >= (t - d) / rate;
        if (hidden) return seen;
        seen = d;
    }
    return seen;
}

export function ledgesOf(b: Body): Ledges {
    const reached = gotTo(b), { p, gap } = gapsOf(b, reached), { w, h } = p, wrong = new Map<number, number>(), all: number[] = [];
    let south = 0;
    for (let i = 0; i < p.walk.length; i++) {
        const x = i % w, z = Math.floor(i / w), level = p.level[i], row = z * NODE - level;
        if (!p.walk[i] || i + w >= p.walk.length || p.walk[i + w] || row < 8 || row >= b.h - 24) continue;
        const up = (k: number): number => { const o = i + Math.ceil(k / NODE) * w; return o < p.top.length ? p.top[o] - level : -1e9; };
        const drawn = strip(up, 1);
        // Something higher must hide it, and soon: no way out, no edge one falls from.
        let high = 0; for (let t = drawn + 1; t <= drawn + 128 && high < RISES; t++) if (up(t) >= t - drawn - 1) high = up(t);
        if (high < RISES || drawn > 32) continue;
        south += NODE;
        const more = strip(up, slant(LOW)) - drawn;
        if (more > MOST) wrong.set(i, more), all.push(more);
    }
    const seen = new Set<number>(), worst: Ledges['worst'] = [];
    for (const i of wrong.keys()) {
        if (seen.has(i)) continue;
        const line = [i]; seen.add(i);
        for (let k = 0; k < line.length; k++) for (let dz = -2; dz <= 2; dz++) for (let dx = -2; dx <= 2; dx++) { const o = line[k] + dz * w + dx; if (wrong.has(o) && !seen.has(o)) seen.add(o), line.push(o); }
        const m = line[line.length >> 1]; worst.push({ x: m % w * NODE, y: Math.floor(m / w) * NODE - Math.round(p.level[m]), wide: line.length * NODE, rows: Math.max(...line.map(o => wrong.get(o)!)) });
    }
    let north = 0, far = 0; for (const g of gap[0]) if (g >= 0) north += NODE, far += g >= LATE ? NODE : 0;
    return { south, wrong: wrong.size * NODE, rows: all.sort((a, c) => a - c)[all.length >> 1] ?? 0, worst: worst.sort((a, c) => c.wide * c.rows - a.wide * a.rows), north, far };
}

async function main(argv: string[]): Promise<void> {
    const opt: Record<string, string> = {}, named: string[] = [];
    for (let i = 0; i < argv.length; i++) if (argv[i].startsWith('--')) opt[argv[i].slice(2)] = argv[++i]; else named.push(argv[i].toLowerCase().replace(/^0x/, ''));
    const rooms = named.length ? named : readdirSync(STATES).filter(f => /^[0-9a-f]{2}\.sav$/.test(f)).map(f => f.slice(0, 2)).sort(), found: Record<string, Ledges> = {}, old = opt.against ? JSON.parse(readFileSync(opt.against, 'utf8')) as Record<string, Ledges> : {};
    await each(rooms, async room => { const b = await bodyOf(room); if (b) found[room] = ledgesOf(b); });
    if (opt.out) writeFileSync(opt.out, JSON.stringify(found));
    const sum = (f: (l: Ledges) => number, of = found): number => Object.keys(found).reduce((n, r) => n + (of[r] ? f(of[r]) : 0), 0);
    for (const [room, l] of Object.entries(found).sort((a, b) => b[1].wrong - a[1].wrong)) console.log(`${room}  south ${String(l.wrong).padStart(5)} of ${String(l.south).padStart(5)} pixels, ${String(l.rows).padStart(2)} rows${old[room] ? ` (was ${old[room].wrong}, ${old[room].rows})` : ''}   north ${String(l.far).padStart(4)} of ${String(l.north).padStart(5)} late   ${l.worst.slice(0, 3).map(s => `@${s.x},${s.y} ${s.wide} wide: ${s.rows}`).join('   ')}`);
    console.log(`${Object.keys(found).length} rooms: in the south ${sum(l => l.wrong)} of ${sum(l => l.south)} pixels show ground nobody reaches${opt.against ? ` (was ${sum(l => l.wrong, old)})` : ''}; in the north ${sum(l => l.far)} of ${sum(l => l.north)} walls begin late${opt.against ? ` (was ${sum(l => l.far, old)})` : ''}`);
}

if (process.argv[1] && resolve(process.argv[1]) === import.meta.filename) await main(process.argv.slice(2)).catch(e => { console.error((e as Error).message); process.exitCode = 1; });
