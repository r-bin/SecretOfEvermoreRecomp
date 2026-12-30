// Over and under: does the drawn body carry whoever walks on top of a tunnel, and leave room for whoever walks in it? Where such places are, the game's own levels say (planes.mts); what is
// drawn there is measured in the body, dot by dot along a plumb line. The rules in words: docs/3d/tunnels.md.
import { NODE, type Body } from './body.mts';
import { asDrawn, type Finding, type Rect } from './checks.mts';
import { crossings, everywhere, flood, passes, planeOf, type Crossing } from './planes.mts';
import { places } from '../passages.mts';
import { gotTo, gridOf } from './reach.mts';

/** Somebody is about this tall in the picture; a surface this near his floor is his floor. */
export const HEAD = 24, SOLE = 7;
const CELL = 16;

/** Where the room paints something over people: the cells whose layer has priority and has dots there. */
export function frontOf(b: Body): Uint8Array {
    const { w, h, cover } = b.map, cw = w / 4;
    return Uint8Array.from({ length: w * h }, (_, i) => { const c = (Math.floor(i / w) >> 2) * cw + (i % w >> 2); return (b.cells.word[0][c] & 0x2000 && cover[i]) || (b.cells.word[1][c] & 0x2000 && b.map.high[i] - b.map.level[i] > HEAD) ? 1 : 0; });
}

/** Every painted surface over and under a place of the ground, lowest first. The back slope of a rock counts as nothing: no camera of the game sees it, and who is in there is hidden. */
export function plumb(b: Body): (x: number, z: number) => number[] {
    const v = b.at, w = Math.ceil(b.w / CELL) + 8, at = new Map<number, number[]>(), key = (x: number, z: number): number => (Math.floor(z / CELL) + 32) * w + Math.floor(x / CELL) + 4;
    for (let i = 0; i < b.triangles; i++) {
        const c = i * 18, x0 = Math.min(v[c], v[c + 6], v[c + 12]), x1 = Math.max(v[c], v[c + 6], v[c + 12]), z0 = Math.min(v[c + 2], v[c + 8], v[c + 14]), z1 = Math.max(v[c + 2], v[c + 8], v[c + 14]);
        if (x1 - x0 < 0.01 || z1 - z0 < 0.01 || x1 < 0 || x0 > b.w) continue;       // upright: a plumb line runs along it
        const ax = v[c + 6] - v[c], ay = v[c + 7] - v[c + 1], az = v[c + 8] - v[c + 2], bx = v[c + 12] - v[c], by = v[c + 13] - v[c + 1], bz = v[c + 14] - v[c + 2], nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
        if (ny * (ny + nz) < 0.1 * Math.abs(ny) * Math.hypot(nx, ny, nz)) continue;
        for (let z = Math.floor(z0 / CELL); z <= Math.floor(z1 / CELL); z++) for (let x = Math.floor(Math.max(0, x0) / CELL); x <= Math.floor(Math.min(b.w, x1) / CELL); x++) { const k = key(x * CELL, z * CELL), l = at.get(k); if (l) l.push(i); else at.set(k, [i]); }
    }
    return (x, z) => {
        const out: number[] = [];
        for (const i of at.get(key(x, z)) ?? []) {
            const c = i * 18, ax = v[c + 6] - v[c], az = v[c + 8] - v[c + 2], bx = v[c + 12] - v[c], bz = v[c + 14] - v[c + 2], det = ax * bz - az * bx;
            if (Math.abs(det) < 1e-6) continue;
            const px = x - v[c], pz = z - v[c + 2], s = (px * bz - pz * bx) / det, t = (ax * pz - az * px) / det;
            if (s < -1e-4 || t < -1e-4 || s + t > 1.0001) continue;
            const tex = b.textures[b.meshOf[i]], u = Math.floor(v[c + 3] + s * (v[c + 9] - v[c + 3]) + t * (v[c + 15] - v[c + 3]) - tex.x), r = Math.floor(v[c + 4] + s * (v[c + 10] - v[c + 4]) + t * (v[c + 16] - v[c + 4]) - tex.y);
            if (u >= 0 && r >= 0 && u < tex.w && r < tex.h && tex.dots[r * tex.w + u] >>> 24) out.push(v[c + 1] + s * (v[c + 7] - v[c + 1]) + t * (v[c + 13] - v[c + 1]));
        }
        return out.sort((p, q) => p - q);
    };
}

/** Does the picture show something far over a floor at one node of it? Then nobody sees whether there is one. */
export function covered(b: Body): (node: number, floor: number) => boolean {
    const { low } = asDrawn(b), { w } = b.map;
    return (i, floor) => { const x = i % w * NODE + 2, y = Math.floor(i / w) * NODE + 2; return x < b.w && y < b.h && low[y * b.w + x] > floor + HEAD / 2; };
}

/** What is there at one place. `up`, `low`: how high whoever is on top and whoever is beneath stands (the middle one of all nodes). `beside`: how far their two floors lie apart where they are
 *  not at one place yet. `deck`, `floor`, `head`: on which part of it the one on top has something under his feet, the one beneath too, and no roof in his face. `off`: how far the nearest thing
 *  is from the feet of the one on top. `falls`: where the floor ends at once under one of them. */
export type Measured = Crossing & { up: number; low: number; beside: number; deck: number; off: number; floor: number; head: number; falls: { x: number; y: number; plane: number; from: number; to: number }[] };
const middle = (l: number[]): number => l.length ? [...l].sort((a, b) => a - b)[l.length >> 1] : NaN;

/** The crossings of a room somebody gets to. */
export function tunnelsOf(b: Body): Crossing[] {
    const g = gridOf(b.map), got = gotTo(b), on = flood(g, everywhere(g)), roofs = frontOf(b);
    return crossings(g, on, roofs).filter(c => c.nodes.some(i => got[i]));
}
export function measured(b: Body, list = tunnelsOf(b)): Measured[] {
    if (!list.length) return [];
    const { w, h, floor, words } = b.map, down = plumb(b), got = gotTo(b), steps = places(b.map), wordOf = (i: number): number => words[(Math.floor(i / w) >> 2) * (w / 4) + (i % w >> 2)];
    return list.map(c => {
        const { top, under, nodes, at } = c, n = nodes.length;
        let deck = 0, ground = 0, head = 0;
        const off: number[] = [];
        for (const i of nodes) {
            const x = i % w * NODE + 2, row = Math.floor(i / w) * NODE + 2, low = floor[under][i], below = down(x, row + low), over = below.find(y => y > low + SOLE);
            if (below.some(y => Math.abs(y - low) <= SOLE)) ground++;
            if (over === undefined || over >= low + HEAD) head++;
            if (c.kind !== 'over') continue;
            const up = floor[top][i], far = Math.min(99, ...down(x, row + up).map(y => Math.abs(y - up)));
            off.push(far), deck += far <= SOLE ? 1 : 0;
        }
        // Their floors round about, where each has his own: a rope or a ladder leads from one plane to another on one floor, and is no tunnel.
        const own = (plane: number): number => { const l: number[] = [], REACH = 5; for (const i of nodes) for (const o of [i - REACH, i + REACH, i - REACH * w, i + REACH * w]) if (o >= 0 && o < w * h && got[o] >> plane & 1 && !passes(wordOf(o)) && planeOf(wordOf(o)) === plane) l.push(floor[plane][o]); return middle(l); };
        const near = (p: { x: number; y: number; plane: number }): boolean => (p.plane === under || p.plane === top) && !!(got[Math.floor(p.y / NODE) * w + Math.floor(p.x / NODE)] >> p.plane & 1) && p.x >= at[0] - 12 && p.x < at[0] + at[2] + 12 && p.y >= at[1] - 12 && p.y < at[1] + at[3] + 12;
        return { ...c, up: c.kind === 'over' ? middle(nodes.map(i => floor[top][i])) : NaN, low: middle(nodes.map(i => floor[under][i])), beside: c.kind === 'over' ? own(top) - own(under) : NaN,
            deck: deck / n, off: middle(off), floor: ground / n, head: head / n, falls: steps.filter(near).map(({ x, y, plane, from, to }) => ({ x, y, plane, from, to })) };
    });
}

/** What is wrong with them. `dark`: the game paints black at a map pixel; where one walks through painted darkness a missing floor shows nothing. */
export function tunnels(b: Body, dark: (x: number, row: number) => boolean, list = measured(b)): Finding[] {
    const out: Finding[] = [], hidden = covered(b), pc = (v: number): string => `${Math.round(v * 100)} %`;
    for (const m of list) {
        const over = m.kind === 'over', { w } = b.map, mid = m.nodes[m.nodes.length >> 1], low = Math.round(m.low), up = Math.round(m.up);
        const say = (severity: Finding['severity'], from: number, to: number, says: string): void => { out.push({ rule: 'tunnel', at: m.at, ground: [m.at[0], m.at[1] + low, m.at[2], m.at[3]], stand: [mid % w * NODE + 2, Math.floor(mid / w) * NODE + 2], size: m.nodes.length * 16, from, to, severity, says }); };
        const who = over ? `on plane ${m.top} one walks over it, on plane ${m.under} beneath` : `on plane ${m.under} one walks through below`;
        if (over && up - low < HEAD / 2 && Math.abs(m.beside) >= HEAD / 2) { say('A', low, up, `${who}, and both stand on one level (${low}): their floors lie ${Math.round(m.beside)} apart beside it`); continue; }
        if (over && Math.abs(m.beside) < HEAD / 2 && up - low < HEAD / 2) continue;
        for (const f of m.falls.slice(0, 1)) say('B', Math.min(f.from, f.to), Math.max(f.from, f.to), `${who}: whoever is on plane ${f.plane} falls or leaps from ${f.from} to ${f.to} at ${f.x},${f.y}${m.falls.length > 1 ? `, and at ${m.falls.length - 1} more places` : ''}`);
        if (over && m.deck < 0.5) say(m.off > 2 * SOLE ? 'B' : 'C', low, up, `${who}: nothing carries the one on top, ${up} high, on ${pc(1 - m.deck)} of the way; the nearest thing is ${Math.round(m.off)} off`);
        if (m.floor < 0.5) {
            const share = (is: (i: number) => boolean): number => m.nodes.filter(is).length / m.nodes.length, black = share(i => dark(i % w * NODE + 2, Math.floor(i / w) * NODE + 2)) > 0.5, hides = share(i => hidden(i, m.low)) > 0.5;
            say(black || hides ? 'C' : 'B', low, low, `${who}: no floor is drawn beneath, ${low} high, on ${pc(1 - m.floor)} of the way${black ? '; the game paints it black too' : hides ? '; what stands before it hides the place' : ''}`);
        }
        if (m.head < 0.5) say('B', low, low + HEAD, `${who}: less than ${HEAD} pixels of room for a head on ${pc(1 - m.head)} of the way`);
    }
    return out;
}
