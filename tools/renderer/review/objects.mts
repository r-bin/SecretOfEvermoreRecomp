// What a script or a hand can change in a room: its map objects. A gourd that opens, a door, a bridge that comes down, a wall that breaks: each puts other tiles into the room's grid, and the
// room's body is made of tiles, so each can break it. Which there are, and what each of their states changes, the ROM says; the running game is then brought into every state, and its body is
// held against the one from before. In words: docs/3d/objects.md. The first half is pure sums; the second runs the game.
import { rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { bodyOf, type Body } from './body.mts';
import { toggle } from './toggle.mts';
import { NODE, shut } from './planes.mts';
import { asDrawn, fresh as newIn, patches, type Finding, type Rect } from './checks.mts';
import { gotTo, gridOf } from './reach.mts';
import { drawn, paint } from './see.mts';
import { HEAD, SOLE, covered, plumb } from './tunnels.mts';

/** What the decoder says of a room: words by row and column, and what each object can become. */
export type Decoded = { layer1VramWords: number[][]; layer2VramWords: number[][]; collisionWords: number[][]; objects: { states: unknown[] }[] };
/** One state of one object. `cells`: where it differs from the first one, by number (row * wide + column). `picture`, `ways`: in how many of them the tiles do, and what one may do there.
 *  `at`: their box in the room's picture. */
export type Change = { object: number; state: number; cells: number[]; picture: number; ways: number; at: Rect };
/** Tiles in front of people, planes, forms and passing: what the picture and the ways depend on. The two upper bits only call scripts. */
const WAY = 0x3FFF, CELL = 16;

/** `shown`: the states the objects are in already; without a word an object is in its first, 0. Every other state of each object, once: some only blink. */
export function changesOf(as: (states: Record<number, number>) => Decoded, shown: Record<number, number> = {}): Change[] {
    const out: Change[] = [], room = as(shown), wide = room.collisionWords[0]?.length ?? 0;
    room.objects.forEach((o, object) => {
        const seen = new Set<string>(['']);
        for (let state = 0; state <= o.states.length; state++) {
            if (state === (shown[object] ?? 0)) continue;
            const g = as({ ...shown, [object]: state }), cells: number[] = [], key: string[] = [];
            let picture = 0, ways = 0;
            for (let y = 0; y < room.collisionWords.length; y++) for (let x = 0; x < wide; x++) {
                const p = g.layer1VramWords[y][x] !== room.layer1VramWords[y][x] || g.layer2VramWords[y][x] !== room.layer2VramWords[y][x], w = ((g.collisionWords[y][x] ^ room.collisionWords[y][x]) & WAY) !== 0;
                if (p || w) cells.push(y * wide + x), picture += +p, ways += +w, key.push(`${y * wide + x}:${g.layer1VramWords[y][x]}:${g.layer2VramWords[y][x]}:${g.collisionWords[y][x] & WAY}`);
            }
            if (seen.has(key.join())) continue;
            seen.add(key.join()), out.push({ object, state, cells, picture, ways, at: boxOf(cells, wide) });
        }
    });
    return out;
}
export function boxOf(cells: number[], wide: number): Rect {
    const xs = cells.map(c => c % wide), ys = cells.map(c => Math.floor(c / wide)), x = Math.min(...xs), y = Math.min(...ys);
    return [x * CELL, y * CELL, (Math.max(...xs) + 1 - x) * CELL, (Math.max(...ys) + 1 - y) * CELL];
}
const touch = (a: Rect, b: Rect, by: number): boolean => a[0] - by < b[0] + b[2] && b[0] - by < a[0] + a[2] && a[1] - by < b[1] + b[3] && b[1] - by < a[1] + a[3];

/** Changes that can be looked at in one run: none is near another, and together they leave the room what it is (the mod takes a room with an eighth of its cells changed for another one). */
export function batches(changes: Change[], cells: number, apart = 48): Change[][] {
    const out: Change[][] = [];
    for (const c of changes) {
        const fits = out.find(l => l.reduce((n, o) => n + o.cells.length, c.cells.length) < cells / 10 && l.every(o => o.object !== c.object && !touch(o.at, c.at, apart)));
        if (fits) fits.push(c); else out.push([c]);
    }
    return out;
}

export { statesOf, toggle } from './toggle.mts';

/* ---- the running game ---- */

/** In which state each object of a body is: the one whose tiles are there. Only those that are not in their first. */
export function shownIn(b: Body, as: (states: Record<number, number>) => Decoded): Record<number, number> {
    const out: Record<number, number> = {}, first = as({}), wide = b.cells.w, like = (g: Decoded, cells: number[]): number => cells.filter(c => g.layer1VramWords[Math.floor(c / wide)][c % wide] === b.cells.word[0][c] && g.layer2VramWords[Math.floor(c / wide)][c % wide] === b.cells.word[1][c]).length;
    if (first.collisionWords[0]?.length !== wide) return out;       // an endless room is drawn wider than its map
    const by = new Map<number, Change[]>();
    for (const c of changesOf(as)) by.set(c.object, [...by.get(c.object) ?? [], c]);
    for (const [object, list] of by) {
        const cells = [...new Set(list.flatMap(c => c.cells))];
        let best = like(first, cells);
        for (const c of list) { const n = like(as({ [object]: c.state }), cells); if (n > best) best = n, out[object] = c.state; }
    }
    return out;
}
const FAR = 48, MOVED = 6, SPOT = 12;       // dots beyond a change that belong to it; how much a height may differ; and in how many squares of 4 dots before anybody says so
/** Is anything drawn round a dot of the picture? Beside a chamber lies one plain colour, and nobody sees how high that is. */
const PLAIN = 3, ROUND = 6, pictures = new WeakMap<Body, Uint32Array>();
function drawnAt(b: Body, x: number, y: number): boolean {
    let out = pictures.get(b);
    if (!out) pictures.set(b, out = paint(b, drawn, asDrawn(b).s));
    const seen = new Set<number>();
    for (let j = Math.max(0, y - ROUND); j <= Math.min(b.h - 1, y + ROUND); j += 2) for (let i = Math.max(0, x - ROUND); i <= Math.min(b.w - 1, x + ROUND); i += 2) { seen.add(out[j * b.w + i] & 0xFFFFFF); if (seen.size > PLAIN) return true; }
    return false;
}
/** How much higher all of the second body lies: a room's lowest floor is its zero, and which one that is depends on what one can walk to. Nobody sees that. */
export function lift(a: Body, b: Body): number {
    const by = new Map<number, number>();
    let all = 0;
    for (let i = 0; i < a.map.walk.length; i++) if (a.map.walk[i] && b.map.walk[i]) { const d = Math.round(b.map.level[i] - a.map.level[i]); by.set(d, (by.get(d) ?? 0) + 1), all++; }
    const [most, n] = [...by].reduce((m, d) => d[1] > m[1] ? d : m, [0, 0]);
    return n * 2 > all ? most : 0;
}
/** Where two bodies of one room have another height, in the picture. `near`: only there; `not`: anywhere else. */
export function moved(a: Body, b: Body, near: Rect[], not = false): { at: Rect; from: number; to: number; n: number }[] {
    const p = asDrawn(a).low, q = asDrawn(b).low, W = Math.floor(a.w / NODE), H = Math.floor(a.h / NODE), up = lift(a, b), at = (i: number): number => (Math.floor(i / W) * NODE + 2) * a.w + i % W * NODE + 2, off = (i: number): number => Math.abs(p[at(i)] + up - q[at(i)]);
    const inside = new Uint8Array(W * H);
    for (const [x, y, w, h] of near) for (let j = Math.max(0, Math.floor((y - FAR) / NODE)); j < Math.min(H, (y + h + FAR) / NODE); j++) for (let i = Math.max(0, Math.floor((x - FAR) / NODE)); i < Math.min(W, (x + w + FAR) / NODE); i++) inside[j * W + i] = 1;
    return patches(W, H, i => inside[i] === (not ? 0 : 1) && off(i) > MOVED && (drawnAt(a, at(i) % a.w, Math.floor(at(i) / a.w)) || drawnAt(b, at(i) % a.w, Math.floor(at(i) / a.w)))).filter(l => l.length >= SPOT).map(l => {
        const xs = l.map(i => i % W), ys = l.map(i => Math.floor(i / W)), x = Math.min(...xs), y = Math.min(...ys), most = l.reduce((m, i) => off(i) > off(m) ? i : m, l[0]);
        return { at: [x * NODE, y * NODE, (Math.max(...xs) + 1 - x) * NODE, (Math.max(...ys) + 1 - y) * NODE] as Rect, from: Math.round(p[at(most)] + up), to: Math.round(q[at(most)]), n: l.length };
    });
}

/** Where a change lets somebody walk who could not before: does the ground carry him there, and is the way free? */
export function opened(was: Body, now: Body, c: Change): { at: Rect; stand: [number, number]; low: number; high: number; floor: number; head: number; hidden: number; n: number } | null {
    const { w, floor } = now.map, before = gotTo(was), got = gotTo(now), wide = w / 4, nodes: [number, number][] = [];
    for (const cell of c.cells) for (let k = 0; k < 16; k++) { const i = (Math.floor(cell / wide) * 4 + (k >> 2)) * w + cell % wide * 4 + (k & 3), more = got[i] & ~before[i], plane = 31 - Math.clz32(more);
        // Where a bridge is gone nobody gets anywhere, and every floor counts (gotTo): what opens has to open by its own word.
        if (more && shut(gridOf(was.map), i, plane) && !shut(gridOf(now.map), i, plane)) nodes.push([i, plane]);
    }
    if (nodes.length < 4) return null;
    const down = plumb(now);
    let ground = 0, head = 0, high = 0, hidden = 0;
    const cover = covered(now);
    for (const [i, plane] of nodes) {
        hidden += +cover(i, floor[plane][i]);
        const low = floor[plane][i], there = down(i % w * NODE + 2, Math.floor(i / w) * NODE + 2 + low), over = there.find(y => y > low + SOLE);
        ground += +there.some(y => Math.abs(y - low) <= SOLE), head += +(over === undefined || over >= low + HEAD);
        if (over !== undefined && over < low + HEAD) high = Math.max(high, over - low);
    }
    const mid = nodes[nodes.length >> 1][0], xs = nodes.map(([i]) => i % w), ys = nodes.map(([i]) => Math.floor(i / w)), x = Math.min(...xs), y = Math.min(...ys);
    return { at: [x * NODE, y * NODE, (Math.max(...xs) + 1 - x) * NODE, (Math.max(...ys) + 1 - y) * NODE], stand: [mid % w * NODE + 2, Math.floor(mid / w) * NODE + 2], low: Math.round(floor[nodes[0][1]][mid]), high: Math.round(high), floor: ground / nodes.length, head: head / nodes.length, hidden: hidden / nodes.length, n: nodes.length };
}

const FORM = new Set<Finding['rule']>(['crooked', 'lean', 'middle', 'flat', 'card', 'floor', 'float', 'shadow', 'unlit', 'south']);
/** What is wrong with the changes of one run. `was`: the body from before; `live`: right after it, as somebody in the room sees it; `back`: of the same state for somebody who comes in then. */
export function broken(run: Change[], was: Body, live: Body, back: Body, before: Finding[], after: Finding[]): Finding[] {
    const out: Finding[] = [], boxes = run.map(c => c.at), off = (r: Rect, c: Change): number => Math.max(0, c.at[0] - r[0] - r[2], r[0] - c.at[0] - c.at[2]) + Math.max(0, c.at[1] - r[1] - r[3], r[1] - c.at[1] - c.at[3]);
    const nearest = (r: Rect): Change => run.reduce((a, c) => off(r, c) < off(r, a) ? c : a), name = (c: Change): string => `object ${c.object} in state ${c.state}`;
    const say = (c: Change, at: Rect, severity: Finding['severity'], size: number, from: number, to: number, says: string, stand?: [number, number]): void => { out.push({ rule: 'object', at, ground: [at[0], at[1] + from, at[2], at[3]], ...stand ? { stand } : {}, size, from, to, severity, says: `${name(c)}: ${says}` }); };
    // What is said of a form is news only where the form is new: a rock beside a new floor is judged by another floor, a platform without its bridge is the same platform.
    const p = asDrawn(was).low, q = asDrawn(back).low, up = lift(was, back), NEW = 0.15, isNew = ([x, y, w, h]: Rect): boolean => {
        let n = 0, all = 0;
        for (let j = Math.max(0, Math.floor(y)); j < Math.min(was.h, y + h); j += 2) for (let i = Math.max(0, Math.floor(x)); i < Math.min(was.w, x + w); i += 2) { const o = j * was.w + i; all++; if (Math.abs(p[o] + up - q[o]) > MOVED || Number.isNaN(p[o]) !== Number.isNaN(q[o])) n++; }
        return n >= all * NEW;
    };
    for (const f of newIn(after, before)) { const c = nearest(f.at); if (off(f.at, c) <= FAR && (!FORM.has(f.rule) || isNew(f.at))) say(c, f.at, f.severity, f.size, f.from, f.to, `new with it, ${f.rule}: ${f.says}`, f.stand); }
    for (const c of run) {
        const o = opened(was, back, c);
        if (o && o.floor < 0.5) say(c, o.at, o.hidden > 0.5 || o.n < SPOT ? 'C' : 'B', o.n * 16, o.low, o.low, `it opens a way, and no floor is drawn there, ${o.low} high, on ${Math.round((1 - o.floor) * 100)} % of it${o.hidden > 0.5 ? '; something before it hides the place' : ''}`, o.stand);
        if (o && o.head < 0.7) say(c, o.at, o.n < SPOT ? 'C' : o.head < 0.4 ? 'A' : 'B', o.n * 16, o.low, o.low + o.high, `it opens a way, and a body up to ${o.high} high still stands on ${Math.round((1 - o.head) * 100)} % of it`, o.stand);
    }
    for (const m of moved(live, back, boxes)) { const c = nearest(m.at); say(c, m.at, m.n >= 64 ? 'B' : 'C', m.n * 16, Math.min(m.from, m.to), Math.max(m.from, m.to), `${m.from} high for whoever sees it change, ${m.to} for whoever comes in later`); }
    for (const m of moved(was, live, boxes, true)) { const c = nearest(m.at); say(c, m.at, m.n >= 64 ? 'B' : 'C', m.n * 16, Math.min(m.from, m.to), Math.max(m.from, m.to), `the room changes its shape ${Math.round(off(m.at, c))} away from it, from ${m.from} to ${m.to} high`); }
    return out;
}

/** `missed`: the game took them back, or never went there. `left`: no run was spent on them. */
export type Looked = { changes: Change[]; shown: Record<number, number>; findings: Finding[]; missed: Change[]; left: Change[] };
/** All of it for one room. `measure`: the reviewer's own list for a body near some places (review.mts). `runs`: at most so many; those that open a way go first, and the last states. */
export async function objectsOf(room: string, as: (states: Record<number, number>) => Decoded, was: { body: Body; findings: Finding[] }, measure: (b: Body, flat: Body | null, near: Rect[]) => Finding[], runs = 6, together = 1): Promise<Looked> {
    const shown = shownIn(was.body, as), changes = was.body.cells.w === as({}).collisionWords[0]?.length ? changesOf(as, shown) : [], last = new Map(changes.map(c => [c.object, c.state]));
    const all = batches([...changes].sort((a, b) => +(b.state === last.get(b.object)) - +(a.state === last.get(a.object)) || +(b.ways > 0) - +(a.ways > 0)), was.body.cells.w * was.body.cells.h), out: Looked = { changes, shown, findings: [], missed: [], left: all.slice(runs).flat() };
    const todo = [...all.slice(0, runs).entries()], found: Finding[][] = todo.map(() => []);
    const next = async (): Promise<void> => {
        for (let job; (job = todo.shift());) {
            const [n, run] = job, keep = join(tmpdir(), `objects-${room}-${process.pid}-${n}.sav`), want = Object.fromEntries(run.map(c => [c.object, c.state])), steps = run.reduce((sum, c) => sum + Math.abs(c.state - (shown[c.object] ?? 0)), 0);
            try {
                const live = await bodyOf(room, 60 + steps, {}, { first: toggle(want), keep });
                const [back, flat] = live ? await Promise.all([bodyOf(room, 60, {}, { state: keep }), bodyOf(room, 60, { SOE_MAPS3D_DEPTH: '2d' }, { state: keep })]) : [null, null];
                if (!live || !back) { out.missed.push(...run); continue; }
                const there = (b: Body, c: Change): boolean => { const g = as({ ...shown, [c.object]: c.state }), w = b.cells.w; return c.cells.every(i => g.layer1VramWords[Math.floor(i / w)][i % w] === b.cells.word[0][i] && g.layer2VramWords[Math.floor(i / w)][i % w] === b.cells.word[1][i]); };
                const done = run.filter(c => there(live, c) && there(back, c));
                out.missed.push(...run.filter(c => !done.includes(c)));
                if (done.length) found[n] = broken(done, was.body, live, back, was.findings, measure(back, flat, done.map(c => c.at)));
            } finally { rmSync(keep, { force: true }); }
        }
    };
    await Promise.all(Array.from({ length: together }, next));       // the game runs while the sums of another run are done
    out.findings = found.flat();
    return out;
}
