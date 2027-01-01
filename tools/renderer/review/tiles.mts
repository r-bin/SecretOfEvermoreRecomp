// A room against what docs/3d/tiles/ says of its graphics: does a wall stand, does a floor lie, is a half pipe round, and does what hangs over our heads leave room for a head? The words are
// somebody's judgement of a drawing, the numbers are of this body: where they disagree, one of the two is wrong.
import type { Body } from './body.mts';
import { NODE, PART } from './body.mts';
import { asDrawn, patches, type Finding, type Leaves, type Rect } from './checks.mts';
import { EMPTY, kinds, word, type Cell } from './forms.mts';
import { HEAD, plumb } from './tunnels.mts';
import { FORMS, formsIn, saysOf, type Entry } from '../tiles/book.mts';

const CELL = 16;
export type Book = Map<string, Entry>;

/** What a graphic has to look like, as forms.mts measures it; null: nothing one can measure (stairs, leaves, a door, a shadow). A tile of top and face counts as a box. */
export function asked(form: string): (keyof typeof kinds) | null {
    const list = formsIn(form).map(f => FORMS[f as keyof typeof FORMS]?.as ?? null);
    if (list.includes(null)) return null;
    if (list.length === 1) return list[0];
    return list.every(k => k === 'level' || k === 'upright') ? list.every(k => k === list[0]) ? list[0] : 'box' : null;
}

/** Of these nobody asks for more than they are worth: a fern and a bank of leaves are drawn in many ways. */
const LOOSE = new Set(['card', 'bank', 'level', 'top']);
/** Does a cell pass for that? A statue and a trunk may be flat pieces that stand; what lies is none. A face that looks east or west never gets higher from row to row, only from dot to dot:
 *  it stands where it climbs sideways, from the floor to the wall's ridge. */
const passes = (want: keyof typeof kinds, f: Cell['form'], looks?: string): boolean => kinds[want](f) || (want === 'round' && (kinds.upright(f) || kinds.box(f))) || (want === 'upright' && (looks === 'w' || looks === 'e') && f[3] >= 0.5);

/** Things that do not have the form their graphics are described with, one finding each, at its largest place. `known`: graphics another check answers for already (forms.json). */
export function otherwise(b: { cells: { w: number; h: number } }, cells: Cell[], book: Book, known = new Set<string>()): Finding[] {
    const w = b.cells.w, at = new Map<number, { e: Entry; c: Cell; want: string }>(), all = new Map<string, number>(), told = new Map<string, number[][]>();
    for (const c of cells) {
        const e = book.get(c.tile), want = e && !known.has(c.tile) ? asked(e.form) : null;
        if (!e || !want) continue;
        all.set(`${e.thing} ${want}`, (all.get(`${e.thing} ${want}`) ?? 0) + 1);
        if (!passes(want, c.form, e.looks)) at.set(c.y / CELL * w + c.x / CELL, { e, c, want });
    }
    const alike = (a: number, o: number): boolean => at.get(a)!.e.thing === at.get(o)!.e.thing && at.get(a)!.want === at.get(o)!.want;
    for (const patch of patches(w, b.cells.h, i => at.has(i), alike)) { const { e, want } = at.get(patch[0])!, key = `${e.thing} ${want}`; told.set(key, [...told.get(key) ?? [], patch]); }
    return [...told].map(([key, list]) => {
        list.sort((a, c) => c.length - a.length);
        const n = list.reduce((sum, p) => sum + p.length, 0), r = around(list[0], w), { e, c, want } = at.get(list[0][0])!, first = formsIn(e.form)[0] as keyof typeof FORMS, lies = kinds.level(c.form), strict = !LOOSE.has(first) && (lies || want === 'trough' || want === 'level') || (first === 'level' && kinds.upright(c.form));
        return { rule: 'tile', at: r, ground: r, size: n * CELL * CELL, from: 0, to: 0, severity: strict && n >= 6 && n * 4 >= all.get(key)! ? 'B' : 'C',
            says: `${n} of ${all.get(key)} cells of ${e.thing} (${formsIn(e.form).join(' over ')}: ${FORMS[first].says}): here it ${word(c.form)}${list.length > 1 ? `; in ${list.length - 1} more places: ${list.slice(1, 6).map(p => around(p, w).slice(0, 2).join(',')).join(' ')}` : ''}` } as Finding;
    });
}

/** Drawings that bound an indoor room at the top (`marks: ceiling`): do they lie up there, flat, on the walls' top? One finding a thing, at its largest place. `floor`, `wall`: the room's, as planOf measures them. */
export function ceilings(b: Body, book: Book, floor: number, wall: number): Finding[] {
    if (b.outdoors || b.drifts || wall < CELL) return [];
    const { low } = asDrawn(b), w = b.cells.w, name = (h: number): string => h.toString(16).padStart(8, '0'), wrong = new Map<number, { thing: string; up: number }>(), all = new Map<string, number>();
    for (let c = 0; c < w * b.cells.h; c++) {
        const front = b.cells.hash[0][c], e = book.get(name(front === EMPTY ? b.cells.hash[1][c] : front)), x0 = c % w * CELL, y0 = Math.floor(c / w) * CELL;
        if (e?.marks !== 'ceiling' || e.file.mesh?.kind === 'slope-wall' /* its own description says how high it is */) continue;
        const up: number[] = [];
        for (let y = y0 + 2; y < y0 + CELL && y < b.h; y += NODE) for (let x = x0 + 2; x < x0 + CELL && x < b.w; x += NODE) if (!Number.isNaN(low[y * b.w + x])) up.push(low[y * b.w + x]);
        if (up.length < 4) continue;
        up.sort((p, q) => p - q), all.set(e.thing, (all.get(e.thing) ?? 0) + 1);
        const middle = up[up.length >> 1];
        if (middle < floor + wall * 0.75) wrong.set(c, { thing: e.thing, up: middle });
    }
    const told = new Map<string, number[][]>();
    for (const p of patches(w, b.cells.h, i => wrong.has(i), (i, k) => wrong.get(i)!.thing === wrong.get(k)!.thing)) { const t = wrong.get(p[0])!.thing; told.set(t, [...told.get(t) ?? [], p]); }
    return [...told].map(([thing, list]) => {
        list.sort((p, q) => q.length - p.length);
        const n = list.reduce((s, p) => s + p.length, 0), r = around(list[0], w), up = list[0].map(i => wrong.get(i)!.up).sort((p, q) => p - q)[list[0].length >> 1];
        return { rule: 'ceiling', at: r, ground: r, size: n * CELL * CELL, from: floor + wall, to: Math.round(up), severity: n >= 4 && n * 4 >= all.get(thing)! ? 'B' : 'C',
            says: `${n} of ${all.get(thing)} cells of ${thing} mark the room's upper bound, ${floor + wall} high, and lie at ${Math.round(up)}${list.length > 1 ? `; in ${list.length - 1} more places: ${list.slice(1, 6).map(p => around(p, w).slice(0, 2).join(',')).join(' ')}` : ''}` } as Finding;
    });
}

/** Where BG2 is leaves of a thicket. */
export function thickets(b: { cells: Body['cells'] }, book: Book): Leaves {
    const { w, h, hash } = b.cells, is = Uint8Array.from(hash[1], n => { const e = book.get(n.toString(16).padStart(8, '0')); return e && saysOf(e) === 'kSaysLeaves' ? 1 : 0; });
    return (x, y) => x >= 0 && y >= 0 && x < w * CELL && y < h * CELL && is[(y >> 4) * w + (x >> 4)] === 1;
}

/** Canopy somebody walks beneath: it has to hang, a head's height over him. Lying on the path it is what one steps on, and it hides the ground from everybody who looks for a way. */
export function canopies(b: Body, book: Book, reached: Uint8Array): Finding[] {
    const { low } = asDrawn(b), w = b.cells.w, m = b.map, lies = new Map<number, number>(), under = plumb(b), name = (h: number): string => h.toString(16).padStart(8, '0');
    for (let cy = 0; cy < b.cells.h; cy++) for (let cx = 0; cx < w; cx++) {
        const c = cy * w + cx, layer = (b.drifts ? [1] : [0, 1]).find(l => book.get(name(b.cells.hash[l as 0 | 1][c]))?.is === 'canopy');
        if (layer === undefined) continue;
        let n = 0, flat = 0, air = 0, stood = 0;
        for (let y = cy * CELL + 2; y < cy * CELL + CELL && y < b.h; y += NODE) for (let x = cx * CELL + 2; x < cx * CELL + CELL && x < b.w; x += NODE) {
            const node = Math.floor(y / NODE) * m.w + Math.floor(x / NODE), up = low[y * b.w + x];
            if (Number.isNaN(up) || (!layer && !m.cover[node])) continue;
            const z = y + up, floor = under(x, z).filter(h => h < up - 1).at(-1), below = floor === undefined ? -1 : Math.floor((z - floor) / NODE) * m.w + Math.floor(x / NODE);
            // Whoever is hidden stands on the ground right below it, or it is that ground.
            const stands = below >= 0 && below < reached.length ? below : node;
            if (!reached[stands]) continue;
            // An arch stands in its wall, and right below a piece of it comes the next one.
            const next = y + NODE < b.h ? low[(y + NODE) * b.w + x] : NaN;
            if (up - next > NODE * 0.75) { stood++; continue; }
            n++;
            if (floor === undefined || up - floor < HEAD) flat++, air += floor === undefined ? 0 : up - floor;
        }
        if (n >= 4 && n > stood && flat * 2 > n) lies.set(c, Math.round(air / flat));
    }
    const list = patches(w, b.cells.h, i => lies.has(i)).sort((a, c) => c.length - a.length), n = lies.size;
    if (!n) return [];
    const r = around(list[0], w), air = Math.round([...lies.values()].reduce((s, v) => s + v, 0) / n);
    return [{ rule: 'canopy', at: r, ground: r, size: n * CELL * CELL, from: 0, to: air, severity: n >= 4 ? 'B' : 'C',
        says: `${n} cells of canopy one walks beneath hang ${air} over the ground: ${HEAD} are the least a head needs${list.length > 1 ? `; in ${list.length - 1} more places: ${list.slice(1, 8).map(p => around(p, w).slice(0, 2).join(',')).join(' ')}` : ''}` } as Finding];
}
/** Does the program take for canopy what the folder calls so, all of it and nothing else (the key right of 0 hides and marks it)? Counted on the two sheets; a layer that drifts is canopy as a whole. */
export function marked(b: Body, book: Book): Finding[] {
    if (b.drifts) return [];
    const w = b.cells.w, v = b.at, missed = new Map<number, number>(), wrong = new Map<number, number>(), is = [0, 1].map(l => Uint8Array.from(b.cells.hash[l], h => h === EMPTY ? 2 : +(book.get(h.toString(16).padStart(8, '0'))?.is === 'canopy')));
    let all = 0, no = 0, more = 0;
    for (let t = 0; t < b.triangles; t++) {
        const sheet = b.meshOf[t], c = t * 18;
        if (sheet > 1) continue;
        const x = (v[c] + v[c + 6] + v[c + 12]) / 3, row = (v[c + 2] - v[c + 1] + v[c + 8] - v[c + 7] + v[c + 14] - v[c + 13]) / 3, cell = Math.floor(row / CELL) * w + Math.floor(x / CELL);
        if (x < 0 || row < 0 || x >= b.w || row >= b.h) continue;
        // Mesh 0 is the back layer. What stands on the front one with an empty graphic took its paint from the back.
        const hangs = (sheet && is[0][cell] !== 2 ? is[0] : is[1])[cell] === 1, roof = b.part[t] === PART.roof;
        all += +hangs;
        if (hangs && !roof && b.map.cover[Math.floor(row / NODE) * b.map.w + Math.floor(x / NODE)] === sheet) no++, missed.set(cell, (missed.get(cell) ?? 0) + 1);
        if (roof && !hangs) more++, wrong.set(cell, (wrong.get(cell) ?? 0) + 1);
    }
    return ([[missed, no, 'canopy are not taken for it', 32], [wrong, more, 'something else are taken for canopy', 0.25 * all + 64]] as const).filter(([, n, , most]) => n > most).map(([at, n, says]) => {
        const list = patches(w, b.cells.h, i => at.has(i)).sort((p, q) => q.length - p.length), r = around(list[0], w);
        return { rule: 'canopy', at: r, ground: r, size: at.size * CELL * CELL, from: 0, to: 0, severity: 'B', says: `${n} pieces of ${says}, ${all} are canopy by their drawing: hidden or see-through it shows the wrong thing${list.length > 1 ? `; in ${list.length - 1} more places` : ''}` } as Finding;
    });
}
/** The cells of one flat colour that go on to the map's edge, or are as many as a cave: the nothing round the room, no shadow (src/soe_maps3d_tiles.c, Nothing). */
function nothing(b: Body, says: (layer: number, cell: number) => unknown): Set<number> {
    const w = b.cells.w, dark = (i: number): boolean => says(0, i) === 'kSaysShade' || says(1, i) === 'kSaysShade';
    return new Set(patches(w, b.cells.h, dark).filter(p => p.length > 64 || p.some(i => i < w || i >= w * (b.cells.h - 1) || i % w === 0 || i % w === w - 1)).flat());
}
/** Is each piece tagged as what it is (docs/renderer/bones.md, The parts of a room)? A wall or stairs taken for decoration vanish with it, a gourd taken for the room stays when things are hidden. */
export function mistagged(b: Body, book: Book): Finding[] {
    const w = b.cells.w, v = b.at, name = (h: number): string => h.toString(16).padStart(8, '0'), wrong = new Map<string, Map<number, number>>(), all = new Map<string, number>();
    const said = (layer: number, i: number): ReturnType<typeof saysOf> | undefined => { const e = book.get(name(b.cells.hash[layer][i])); return e && saysOf(e); }, outside = nothing(b, said);
    for (let t = 0; t < b.triangles; t++) {
        const sheet = b.meshOf[t], c = t * 18, part = b.part[t];
        if (![0, 1, 2, 7].includes(sheet) || part < PART.bone || part > PART.widget || (b.drifts && sheet === 1)) continue;
        const x = (v[c] + v[c + 6] + v[c + 12]) / 3, row = (v[c + 2] - v[c + 1] + v[c + 8] - v[c + 7] + v[c + 14] - v[c + 13]) / 3;
        if (x < 0 || row < 0 || x >= b.w || row >= b.h) continue;
        // How much of the picture it covers.
        const px = v[c + 6] - v[c], py = v[c + 8] - v[c + 7] - v[c + 2] + v[c + 1], qx = v[c + 12] - v[c], qy = v[c + 14] - v[c + 13] - v[c + 2] + v[c + 1], size = Math.abs(px * qy - py * qx) / 2;
        const cell = Math.floor(row / CELL) * w + Math.floor(x / CELL), front = b.cells.hash[0][cell], over = sheet === 1 || (sheet > 1 && front !== EMPTY && b.map.cover[Math.floor(row / NODE) * b.map.w + Math.floor(x / NODE)] > 0);
        const e = book.get(name(over && front !== EMPTY ? front : b.cells.hash[1][cell])), says = e && saysOf(e);
        if (!e || !says) continue;
        if (says === 'kSaysShade' && !outside.has(cell)) continue;      // a shadow is part of what throws it
        const thing = says === 'kSaysAdorns' || says === 'kSaysStands', key = `${e.thing}|${thing ? 'a thing' : 'the room'}|${part === PART.bone ? 'the room' : part === PART.widget ? 'a widget' : 'decoration'}`;
        all.set(e.thing, (all.get(e.thing) ?? 0) + size);
        if (thing === (part !== PART.bone)) continue;
        const at = wrong.get(key) ?? new Map<number, number>();
        at.set(cell, (at.get(cell) ?? 0) + size), wrong.set(key, at);
    }
    return [...wrong].flatMap(([key, at]) => {
        const [thing, is, told] = key.split('|'), size = [...at.values()].reduce((n, q) => n + q, 0);
        if (size < CELL * CELL * 2 || size < all.get(thing)! * 0.1) return [];
        const list = patches(w, b.cells.h, i => at.has(i)).sort((p, q) => q.length - p.length), r = around(list[0], w);
        return [{ rule: 'part', at: r, ground: r, size: Math.round(size), from: 0, to: 0, severity: size >= CELL * CELL * 6 ? 'B' : 'C', says: `${thing} is ${is}, and ${Math.round(size * 100 / all.get(thing)!)} % of it is told as ${told}: hidden, the wrong things go or stay${list.length > 1 ? `; in ${list.length - 1} more places: ${list.slice(1, 6).map(p => around(p, w).slice(0, 2).join(',')).join(' ')}` : ''}` } as Finding];
    });
}
const around = (patch: number[], w: number): Rect => {
    const xs = patch.map(i => i % w * CELL), ys = patch.map(i => Math.floor(i / w) * CELL), x = Math.min(...xs), y = Math.min(...ys);
    return [x, y, Math.max(...xs) - x + CELL, Math.max(...ys) - y + CELL];
};
