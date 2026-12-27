// Rooms are boxes: the wall in the south of a room is as high as the one in the north, only the game's artists drew it as a narrow rim, since they looked over it. This finds
// the indoor rooms the 3D maps mod builds with a lower one, or with none. Needs `lab.mts build` and states. What to do about one: docs/renderer/halls.md.
//
//   node tools/renderer/boxes.mts [room ...]        # all indoor rooms, half a minute: how much of each floor's southern side is lower than its northern wall
//        [--out file.json]: keep the numbers        [--all]: also those that are right
//   A way out, a balcony, a pit or a counter in the south is no fault: look at the place (`lab.mts look <room@x,y> --view bones`).
import { readFileSync, readdirSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { REPO } from '../compare/paths.mts';
import { STATES, each } from './lab.mts';
import { measure, type Ways } from './passages.mts';

const NODE = 4;      // room pixels
export type Side = { x: number; y: number; wide: number; north: number; south: number };

const WALL = 40, ALIKE = 0.7, DEEP = 6, NEAR = 6;      // pixels a wall has at least; so much of the northern one the southern one has at least; nodes a floor goes on for; nodes beyond its edge that are looked at

/** Where a floor with a wall in the north ends in the south at something lower. The columns beside each other are one place. */
export function lowSides(m: Ways): { sides: Side[]; columns: number } {
    const { w, h } = m, top = (i: number): number => Math.max(m.low[i], m.cover[i] ? m.high[i] : -1e9), sides: Side[] = [];
    let columns = 0;
    const open = new Map<string, Side & { last: number }>();
    for (let x = 0; x < w; x++) for (let y = 0; y < h; y++) {
        if (!m.walk[y * w + x]) continue;
        const from = y, floor = m.level[y * w + x];
        while (y + 1 < h && m.walk[(y + 1) * w + x]) y++;
        if (y - from + 1 < DEEP || y + 1 >= h) continue;
        const end = m.level[y * w + x];
        // The northern wall climbs from its foot, a row a row; the southern one is there at once, its rim is all that is painted.
        let north = 0, south = 0;
        for (let k = from - 1; k >= 0 && !m.walk[k * w + x] && top(k * w + x) - floor >= north - 8; k--) north = Math.max(north, top(k * w + x) - floor);
        for (let k = y + 1; k < h && k <= y + NEAR && !m.walk[k * w + x]; k++) south = Math.max(south, top(k * w + x) - end);
        if (north < WALL) continue;
        columns++;
        if (south >= ALIKE * north) continue;
        const near = [...open.values()].find(s => s.last >= x - 2 && Math.abs(s.y - (y + 1) * NODE) <= 16);
        if (near) near.last = x, near.wide += NODE, near.north = Math.max(near.north, Math.round(north)), near.south = Math.min(near.south, Math.round(south));
        else { const s = { x: x * NODE, y: (y + 1) * NODE, wide: NODE, north: Math.round(north), south: Math.round(south), last: x }; open.set(`${x},${y}`, s), sides.push(s); }
    }
    return { sides: sides.map(({ x, y, wide, north, south }) => ({ x, y, wide, north, south })).filter(s => s.wide >= 16).sort((a, b) => b.wide - a.wide), columns };
}

/** The rooms that are not under the open sky, as soe_maps3d_world.c has them (kOpenSky). */
export function indoors(source: string): (room: number) => boolean {
    const bits = [...source.match(/kOpenSky\[[^\]]*\]\s*=\s*\{([^}]*)\}/)![1].matchAll(/0x([0-9A-Fa-f]+)/g)].map(m => parseInt(m[1], 16));
    return room => !(bits[room >> 5 & 3] >>> (room & 31) & 1);
}

async function main(argv: string[]): Promise<void> {
    const opt: Record<string, string> = {}, named: string[] = [];
    for (let i = 0; i < argv.length; i++) if (argv[i] === '--all') opt.all = '1'; else if (argv[i].startsWith('--')) opt[argv[i].slice(2)] = argv[++i]; else named.push(argv[i].toLowerCase().replace(/^0x/, ''));
    const inside = indoors(readFileSync(join(REPO, 'src/soe_maps3d_world.c'), 'utf8')), rough = readFileSync(join(REPO, 'src/soe_maps3d_rough.inc'), 'utf8');
    const rooms = named.length ? named : readdirSync(STATES).filter(f => /^[0-9a-f]{2}\.sav$/.test(f)).map(f => f.slice(0, 2)).filter(r => inside(parseInt(r, 16))).sort(), found: Record<string, { sides: Side[]; columns: number; hall: boolean }> = {};
    await each(rooms, async room => { const m = await measure(room, 40) ?? await measure(room, 120); if (m) found[room] = { ...lowSides(m), hall: new RegExp(`\\{ 0x${room}, kRoughHall`, 'i').test(rough) }; });
    if (opt.out) writeFileSync(opt.out, JSON.stringify(found));
    const wide = (s: Side[]): number => s.reduce((a, q) => a + q.wide, 0), list = Object.entries(found).sort((a, b) => wide(b[1].sides) - wide(a[1].sides));
    for (const [room, { sides, columns, hall }] of list) {
        if (!sides.length && !opt.all) continue;
        console.log(`${room}  ${hall ? 'hall' : '    '}  ${String(wide(sides)).padStart(5)} of ${columns * NODE} pixels too low   ${sides.slice(0, named.length ? 40 : 4).map(s => `@${s.x},${s.y} ${s.wide} wide: ${s.south} for ${s.north}`).join('   ')}`);
    }
    console.log(`${list.length} indoor rooms, ${list.filter(([, v]) => !v.sides.length).length} without a low southern side`);
}

if (process.argv[1] && resolve(process.argv[1]) === import.meta.filename) await main(process.argv.slice(2)).catch(e => { console.error((e as Error).message); process.exitCode = 1; });
