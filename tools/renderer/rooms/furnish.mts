// The furniture of a room, found by its tiles and built out of tools/renderer/models/furniture.mts. Any room may ask for it: one built from a plan (castle.mts) as well as one the general rules keep.
//   const made = furnish(decoder, planOf(decoder, 0x60)); add its faces, gone and clean to the room's shape.json, and take the cards (kRoughCard, kRoughBlock) of the same things out of soe_maps3d_rough.inc: `made.at`.
// The same drawing is the same body everywhere, so a thing is known by the names of its tiles (docs/3d/tiles/, here their first four digits).
import type { Decoder } from '../decoder.mts';
import { entries } from '../tiles/book.mts';
import { namer } from '../tiles/facts.mts';
import { BARREL, CRATE, SHELF, TABLE, barrel, bookcase, chair, crate, fold, heap, lying, popUp, shaft, table, type Sits } from '../models/furniture.mts';
import type { Plan } from './castle.mts';
import type { Corner, Face, Gone, Point, Rect, Shape, ShapeFile, When } from './shape.mts';

const S = 16;
const CHAIRS: [string, string, Sits][] = [['0f62', '8174', 'south'], ['df0e', 'd233', 'south'], ['40d7', '26f2', 'north']];
const THING = /^(common\/(barrel|lying-barrel|crate)|keep\/(bookcase|padded-chair|plain-chair|stone-chair|plank-table|laid-table))$/;
/** What may lie on a table. */
const SMALL = /food|flask|bowl|book|map|stones|pot|boulder|rubble|gourd/;

/** Things drawn cut off at a southern wall, and the graphics that are their foot. */
const WHOLE: [string, RegExp, string[]][] = [['candlestick', /^keep\/candlestick$/, ['7d79']], ['armour', /^keep\/suit-of-armour$/, ['6a27', 'e9b0']]];

export interface Furnished {
    faces: Face[]; gone: Gone[]; shapes: Shape[]; clean: NonNullable<ShapeFile['clean']>;
    cells: Set<number>;                     /** cells of the front layer that are built here */
    flat: { what: string; at: Rect }[];     /** with `lay`: where the room needs a line kRoughFlat, or the general rules take what nobody names for wall */
    at: { what: string; at: Rect }[];       /** each thing's place in the drawing, for what else described it */
}
export interface Wish {
    /** How high the floor lies that is drawn at this dot. */
    level?: (x: number, row: number) => number;
    /** The nearest whole tile of the same floor, for what the back layer hides under a thing. */
    from?: (cx: number, cy: number) => Point | undefined;
    /** How high the walls stand: banners are hung only where it is said. */
    high?: number;
    /** Things whose lower part a southern wall hides are built too: only where that wall has its black lid (castle.mts). */
    cut?: boolean;
    /** Things in this part of the room are there only in this state of an object. */
    when?: { at: Rect; is: When }[];
    /** The room keeps its general rules: they raised the ground where a thing is drawn, so it is laid level again, and the back layer gets floor where it only had the thing or black. Things on boards of a wall stay as they
     *  are (these rules put the walls elsewhere). Says whether the floor is level at a dot. */
    lay?: (x: number, row: number) => boolean;
    /** Rubble and stones are built too. */
    rubble?: boolean;
    /** How high the walls' black top lies: the marks of side doors are laid on it. */
    top?: number;
    /** A place of the drawing that is black. */
    dark?: Rect;
    /** Things that keep what they have. */
    not?: RegExp;
    /** Parts of the room that keep what they have. */
    leave?: Rect[];
}

export function furnish(d: Decoder, plan: Plan, { level = () => 0, from, high, cut = false, when = [], lay, not, rubble = false, top, dark = [0, 0, 8, 8], leave = [] }: Wish = {}): Furnished {
    const { room, floor } = plan, { w, h, cw, ch } = room, name = namer(d), book = entries(), done = new Set<number>();
    const out: Furnished = { faces: [], gone: [], shapes: [], clean: [], cells: new Set(), flat: [], at: [] };
    const key = (layer: 1 | 2, cx: number, cy: number): number => cx < 0 || cy < 0 || cx >= cw || cy >= ch ? -1 : (layer === 1 ? room.key1 : room.key2)[cy * cw + cx];
    const tile = (layer: 1 | 2, cx: number, cy: number): string => { const k = key(layer, cx, cy); return k < 0 ? '' : name(k >> 2).slice(0, 4); };
    const thing = (layer: 1 | 2, cx: number, cy: number): string => { const k = key(layer, cx, cy); return k < 0 ? '' : book.get(name(k >> 2))?.thing ?? ''; };
    /** The layer that draws this tile at a cell, the front one first; 0: none. */
    const on = (t: string, cx: number, cy: number): 0 | 1 | 2 => tile(1, cx, cy) === t ? 1 : tile(2, cx, cy) === t ? 2 : 0;
    const either = (is: RegExp, cx: number, cy: number): boolean => is.test(thing(1, cx, cy)) || is.test(thing(2, cx, cy));
    const each = (f: (cx: number, cy: number) => void): void => { for (let cy = 0; cy < ch; cy++) for (let cx = 0; cx < cw; cx++) f(cx, cy); };
    const within = (x: number, y: number, rs: Rect[]): boolean => rs.some(([a, b, rw, rh]) => x >= a && y >= b && x < a + rw && y < b + rh);
    const skip = (cx: number, cy: number): boolean => within(cx * S + 8, cy * S + 8, leave);
    /** The foot of the wall a dot is drawn on. */
    const foot = (x: number, y: number): number => { let q = y; while (q < h && !floor[q * w + x]) q++; return q; };

    /** Is there floor under a thing? The back layer may have anything there, old columns too, as nobody sees it: what the row has beside the thing says it. */
    const open = (cx: number, cy: number): boolean => {
        const at = (x: number): boolean => x >= 0 && x < cw && !!floor[(cy * S + 8) * w + x * S + 8]; if (at(cx)) return true;
        const held = (x: number): boolean => THING.test(thing(1, x, cy)) || THING.test(thing(2, x, cy)) || SMALL.test(thing(1, x, cy));
        let a = cx, b = cx; while (a > 0 && held(a)) a--; while (b < cw - 1 && held(b)) b++; return held(cx) && (at(a) || at(b));
    };
    /** Puts a thing down: its faces, and its dots leave the sheets. */
    const add = (what: string, at: Rect, faces: Face[]): void => {
        if (not?.test(what)) return;
        const [x, y, aw, ah] = at, state = when.find(q => within(x + 1, y + 1, [q.at]))?.is, held = state ? { when: state } : {};
        out.faces.push(...faces.map(f => ({ ...f, ...held }))), out.at.push({ what, at });
        if (lay) { const c0 = x >> 4, c1 = Math.ceil((x + aw) / S), r1 = Math.ceil((y + ah) / S); let r0 = r1; while (r0 > y >> 4 && Array.from({ length: c1 - c0 }, (_, k) => open(c0 + k, r0 - 1)).every(Boolean)) r0--; if (r0 < r1) out.flat.push({ what, at: [x, r0 * S, aw, (r1 - r0) * S] }); }
        for (let cy = y >> 4; cy < Math.ceil((y + ah) / S); cy++) for (let cx = x >> 4; cx < Math.ceil((x + aw) / S); cx++) for (const layer of [1, 2] as const) {
            const k = (cy * cw + cx) * 4 + layer; if (done.has(k)) continue;
            /* Ground under it: every cell that is floor in the plan. */
            if (layer === 2 && lay && open(cx, cy)) {
                done.add(k); const X = cx * S, Y = cy * S, flat = lay(X + 8, Y + 8), h0 = level(X + 8, Y + 8), bed = /floor|carpet|chequered/.test(thing(2, cx, cy)) ? undefined : from?.(cx, cy);
                for (const l of ['1', '2'] as const) out.shapes.push({ id: `under-${cx}-${cy}-${l}`, at: [X, Y, S, S], ...flat ? { kind: 'floor', h: h0 } : { kind: 'ramp', a: [X + 8, Y + S, h0 - 4], b: [X + 8, Y, h0 + 4] }, layers: l, ...state ? { when: state } : {} });
                /* Whatever else the back layer has there is left out with its ground, and a piece of the floor beside it is laid. */
                if (bed) out.gone.push({ layers: '12', hole: true, at: [X, Y, S, S], ...held }), out.faces.push({ id: `bed-${cx}-${cy}`, corners: ([[X, Y], [X + S, Y], [X + S, Y + S], [X, Y + S]] as Point[]).map(([u, v]): Corner => { const z = flat ? h0 : v > Y ? h0 - 4 : h0 + 4; return [u, v + z, z]; }) as Face['corners'], paint: [...bed, S, S], fit: 'stretch', layers: '2', part: 'bone', ...held });
                continue;
            }
            if (!THING.test(thing(layer, cx, cy))) continue;
            done.add(k), out.gone.push({ layers: `${layer}`, at: [cx * S, cy * S, S, S], ...held });
            if (layer === 1) {
                out.cells.add(cy * cw + cx);
                /* The back layer has nothing at all under it: floor is laid there, or a black strip shows behind a table (0x0F). */
                if (!lay && key(2, cx, cy) < 0 && open(cx, cy)) { const bed = from?.(cx, cy), X = cx * S, Y = cy * S, z = level(X + 8, Y + 8); if (bed && level(X + 8, Y + 1) === z) out.gone.push({ layers: '12', hole: true, at: [X, Y, S, S], ...held }), out.faces.push({ id: `bed-${cx}-${cy}`, corners: [[X, Y + z, z], [X + S, Y + z, z], [X + S, Y + S + z, z], [X, Y + S + z, z]], paint: [...bed, S, S], fit: 'stretch', layers: '2', part: 'bone', ...held }); }
                continue;
            }
            const clean = from?.(cx, cy); if (clean) out.clean.push({ to: [cx * S, cy * S, S, S], from: clean, under: true });
        }
    };

    /* Tables: all cells of one, whichever layer draws them; the front row under the top is legs or the cloth's fall. */
    const TABLES = /-table$/, tops: { at: Rect; up: number }[] = [], been = new Set<number>();
    each((cx, cy) => {
        if (been.has(cy * cw + cx) || !either(TABLES, cx, cy)) return;
        const all: Point[] = [[cx, cy]]; been.add(cy * cw + cx);
        for (const [a, b] of all) for (const [u, v] of [[a + 1, b], [a - 1, b], [a, b + 1], [a, b - 1]] as Point[]) if (either(TABLES, u, v) && !been.has(v * cw + u)) been.add(v * cw + u), all.push([u, v]);
        const xs = all.map(p => p[0]), ys = all.map(p => p[1]), x0 = Math.min(...xs), x1 = Math.max(...xs) + 1, y0 = Math.min(...ys), y1 = Math.max(...ys) + 1, x = x0 * S, y = y0 * S;
        if (all.length < 4 || skip(x0, y0)) return;
        let low = 0; for (let u = x0; u < x1; u++) low += +[1, 2].some(l => /6824|5f38|4e90/.test(tile(l as 1 | 2, u, y1 - 1)));
        const cloth = all.some(([u, v]) => /laid/.test(thing(1, u, v))), legs = low * 2 >= x1 - x0, deep = y1 - y0 - +legs;
        if (!legs && !cut) return;
        const up = level(x + 8, y1 * S - 1);
        add('table', [x, y, (x1 - x0) * S, (y1 - y0) * S], table({ id: `table-${x}-${y}`, at: [x, y], up, layers: '12' }, x1 - x0, deep, cloth, (i, j) => TABLES.test(thing(1, x0 + i, y0 + j)) || !TABLES.test(thing(2, x0 + i, y0 + j)) ? '1' : '2', legs));
        tops.push({ at: [x, y, (x1 - x0) * S, deep * S], up: up + TABLE });
    });
    /** How high a thing stands whose lowest dot is drawn there: on a table, on the floor, or on a board of the wall, from which it reaches `deep` out. */
    const shelved = (x: number, row: number): boolean => { const q = Math.min(h - 1, row); return !!lay && !floor[q * w + x] && !floor[Math.min(h - 1, q + 3) * w + x] && !tops.some(({ at: [a, b, tw, th] }) => x >= a && x < a + tw && row > b && row <= b + th + 1); };
    const ground = (x: number, row: number, deep: number): number => {
        const t = tops.find(({ at: [a, b, tw, th] }) => x >= a && x < a + tw && row > b && row <= b + th + 1); if (t) return t.up;
        const q = Math.min(h - 1, row); return floor[q * w + x] || floor[Math.min(h - 1, q + 3) * w + x] ? level(x, q) : Math.max(0, foot(x, q) + deep + 1 - row);
    };

    /* Crates: one begins where its left corner is drawn. In a pile each stands on the two below it, half a crate further back. */
    const CRATES = /\/crate$/, crates: { x: number; y: number; up: number }[] = [];
    const wholeAt = (x: number, y: number): boolean => { const cx = x >> 4, cy = y >> 4; return !(y & 15) && on('2a21', cx, cy) === 1 && on('5a44', cx + 1, cy) === 1 && on('c3a8', cx, cy + 1) === 1 && on('bb5a', cx + 1, cy + 1) === 1; };
    each((cx, cy) => {
        const off = on('2a21', cx, cy) || on('419a', cx, cy) ? 0 : on('8dce', cx, cy) ? 8 : -1;
        if (off >= 0 && !skip(cx, cy) && (either(CRATES, cx + 1, cy) || either(CRATES, cx, cy + 1)) && (cut || either(CRATES, cx, cy + 1) || either(CRATES, cx + 1, cy + 1))) crates.push({ x: cx * S, y: cy * S - off, up: 0 });
    });
    const wholeCrate = crates.find(c => wholeAt(c.x, c.y));
    for (const c of crates.sort((a, b) => b.y - a.y)) {
        const below = crates.find(o => o.y - c.y === CRATE.high + CRATE.deep / 2 && Math.abs(o.x - c.x) === S); c.up = below ? below.up + CRATE.high : ground(c.x + 16, c.y + 31, 8);
        if (!below && shelved(c.x + 16, c.y + 31)) continue;
        /* A cell its foot only reaches into shows the crate before it. */
        add('crate', [c.x, c.y, 32, cut ? 32 : 24], crate({ id: `crate-${c.x}-${c.y}`, at: [c.x, c.y], up: c.up, ...wholeCrate && !wholeAt(c.x, c.y) ? { from: [wholeCrate.x, wholeCrate.y] as Point } : {} }));
    }

    /* Barrels that stand: the one before it may hide a barrel's lower half. */
    const barrels: Point[] = [], clear = ([x, y]: Point): boolean => tile(1, x >> 4, y >> 4) === '2546' && tile(1, x >> 4, (y >> 4) + 1) === '4507';
    each((cx, cy) => { if (on('2546', cx, cy) && !skip(cx, cy) && (cut || on('4507', cx, cy + 1) || on('2546', cx, cy + 1))) barrels.push([cx * S, cy * S]); });
    const whole = barrels.find(clear);
    for (const [x, y] of barrels) if (!shelved(x + 8, y + BARREL.rows)) add('barrel', [x, y, BARREL.wide, 32], barrel({ id: `barrel-${x}-${y}`, at: [x, y], up: ground(x + 8, y + BARREL.rows, 5), ...whole && !clear([x, y]) ? { from: whole } : {} }, !whole && tile(2, x >> 4, (y >> 4) + 1) === '4507' ? '2' : undefined));

    /* Barrels that lie: piles of four, three, two and one, and single ones on a board. */
    each((cx, cy) => {
        const x = cx * S, y = cy * S; if (skip(cx, cy)) return;
        if (on('395c', cx, cy) && on('7cfc', cx + 1, cy) && on('2974', cx, cy + 1)) {
            const F = y + 32, up = level(x + 32, F - 1), long = Math.max(5, Math.min(12, F - foot(x + 32, y) - 1)), top = on('7ad3', cx + 1, cy - 2) > 0, faces: Face[] = [];
            for (const [n, row] of [[4, 25], [3, 14], [2, 2], ...top ? [[1, -10]] : []]) for (let k = 0; k < n; k++) faces.push(...lying({ id: `cask-${x}-${y}-${n}-${k}`, at: [x + 40 - n * 8 + k * S, y + row], up }, F, long, [x + 4, y + 17, 8, 3] /* only there nothing lies before it */));
            add('pile of barrels', [x, y - (top ? 32 : 0), 64, top ? 64 : 32], faces);
        }
        if (on('ec09', cx, cy) && on('40d6', cx, cy + 1) && !shelved(x + 8, y + 31)) { const F = y + 31; add('lying barrel', [x, y, S, 32], lying({ id: `cask-${x}-${y}`, at: [x + 8, y + 24], up: ground(x + 8, F, 1) }, F, 8)); }
    });

    /* Bookcases: column by column a board and the rows of books under it; two equal neighbours are one. A case behind another ends where that one's board begins. */
    const runs: { cx: number; cy: number; n: number; layer: 1 | 2; wide: number }[] = [];
    each((cx, cy) => {
        const layer = on('cd59', cx, cy); if (!layer || skip(cx, cy)) return;
        let n = 0; while (on('3ec4', cx, cy + n + 1)) n++;
        if (!n && !cut) return;
        const last = runs.find(r => r.cx + r.wide === cx && r.cy === cy && r.n === n && r.layer === layer && r.wide < 2); if (last) last.wide++; else runs.push({ cx, cy, n, layer, wide: 1 });
    });
    for (const r of runs) {
        const x = r.cx * S, y = r.cy * S, end = r.cy + r.n + 1, F = end * S; let low = end; while (on('cd59', r.cx, low) || on('3ec4', r.cx, low)) low++;
        if (lay && !floor[Math.min(h - 1, low * S + 2) * w + x + 8]) continue;
        /* On the floor, behind a lower one, or on a board of the wall. */
        const up = low > end ? level(x + 8, low * S - 1) + (low - end - 1) * S : !r.n ? level(x + 8, low * S - 1) : floor[Math.min(h - 1, F + 2) * w + x + 8] ? level(x + 8, F + 1) : Math.max(0, foot(x + 8, F - 1) + 4 - F);
        add('bookcase', [x, y, r.wide * S, S + r.n * S], bookcase({ id: `books-${x}-${y}`, at: [x, y], up, layers: `${r.layer}` }, r.wide, r.n, r.n > 0));
    }

    /* Chairs. Where a table or a wall hides the legs, another one of the room lends them. */
    for (const [top, legs, sits] of CHAIRS) {
        const all: Point[] = []; each((cx, cy) => { if (on(top, cx, cy) && !skip(cx, cy)) all.push([cx, cy]); });
        const model = all.find(([cx, cy]) => tile(1, cx, cy) === top && tile(1, cx, cy + 1) === legs);
        for (const [cx, cy] of all) {
            const own = on(legs, cx, cy + 1) === 1, x = cx * S, y = cy * S; if (!own && (!model || !cut && !either(TABLES, cx, cy + 1))) continue;
            add('chair', [x, y, S, own ? 32 : S], chair({ id: `chair-${x}-${y}`, at: [x, y], up: own ? ground(x + 8, y + 30, 1) : level(x + 8, y + 8), ...own ? {} : { from: [model![0] * S, model![1] * S] as Point } }, sits));
        }
    }
    const STONE = /stone-chair/;
    each((cx, cy) => {
        const x = cx * S, y = cy * S; if (skip(cx, cy)) return;
        if (tile(1, cx, cy) === '1236' && tile(1, cx, cy + 1) === '4217') add('chair', [x, y, S, 32], chair({ id: `chair-${x}-${y}`, at: [x, y], up: level(x + 8, y + 30) }, key(1, cx, cy) & 1 ? 'east' : 'west'));
        if (STONE.test(thing(1, cx, cy)) && !STONE.test(thing(1, cx - 1, cy)) && !STONE.test(thing(1, cx, cy - 1)) && STONE.test(thing(1, cx + 1, cy)) && STONE.test(thing(1, cx, cy + 1))) {
            const own = STONE.test(thing(1, cx, cy + 2)); add('stone chair', [x, y, 32, own ? 48 : 32], chair({ id: `throne-${x}-${y}`, at: [x, y], up: level(x + 16, y + 30) }, 'throne', own));
        }
    });

    /* What lies on a table stands up from it, a little picture of itself. */
    for (const { at: [x, y, tw, th], up } of tops) for (let cy = y / S; cy < (y + th) / S; cy++) for (let cx = x / S; cx < (x + tw) / S; cx++) {
        if (!SMALL.test(thing(1, cx, cy)) || !TABLES.test(thing(2, cx, cy))) continue;
        let row = S; while (row > 0 && !Array.from({ length: S }, (_, u) => room.bg1.data[((cy * S + row - 1) * w + cx * S + u) * 4 + 3]).some(Boolean)) row--;
        if (!row) continue;
        out.faces.push(popUp(`small-${cx * S}-${cy * S}`, [cx * S, cy * S, S, row], cy * S + row, up)), out.gone.push({ layers: '1', at: [cx * S, cy * S, S, S] }), out.cells.add(cy * cw + cx), out.at.push({ what: 'on a table', at: [cx * S, cy * S, S, S] });
    }

    /* The way down into the cellars: a shaft with a rim, known by the gap one walks in at. */
    each((cx, cy) => {
        if (!on('9ee0', cx, cy) || skip(cx, cy) || not?.test('shaft')) return;
        const east = !(key(on('9ee0', cx, cy) as 1 | 2, cx, cy) & 1), c0 = east ? cx - 2 : cx, r0 = cy - 1, x = c0 * S, y = r0 * S, open = !on('fe66', c0 + 1, cy + 1), paving = from?.(east ? c0 + 3 : c0 - 1, cy); if (!paving) return;
        out.faces.push(...shaft({ id: `shaft-${x}-${y}`, at: [x, y], up: level(x + 24, y + 50), layers: '12' }, east ? 'east' : 'west', paving, dark));
        /* Where a wall hides its southern rim, the third row is that wall's black top: it stays in front. */
        const deep = open ? 2 : 3; out.gone.push({ layers: '12', hole: true, at: [x, y, 48, deep * S] }); if (open) out.gone.push({ layers: '2', hole: true, at: [x, y + 2 * S, 48, S] }); for (let v = r0; v < r0 + deep; v++) for (let u = c0; u < c0 + 3; u++) done.add((v * cw + u) * 4 + 1), done.add((v * cw + u) * 4 + 2);
        if (lay) out.flat.push({ what: 'shaft', at: [x, y, 48, deep * S] }); out.at.push({ what: 'shaft', at: [x, y, 48, deep * S] });
    });

    /* A heap of rubble is a mound, a single stone a little picture that stands. */
    const HEAPS = /^keep\/rubble$/, STONES = /^common\/fallen-stones$/, heaped = new Set<number>();
    if (rubble) each((cx, cy) => {
        if (heaped.has(cy * cw + cx) || skip(cx, cy) || !either(HEAPS, cx, cy)) return;
        const all: Point[] = [[cx, cy]], is = (u: number, v: number): boolean => either(HEAPS, u, v) || STONES.test(thing(1, u, v)) && tile(1, u, v) === '17e0'; heaped.add(cy * cw + cx);
        for (const [a, b] of all) for (const [u, v] of [[a + 1, b], [a - 1, b], [a, b + 1], [a, b - 1]] as Point[]) if (is(u, v) && !heaped.has(v * cw + u)) heaped.add(v * cw + u), all.push([u, v]);
        const mine = new Set(all.map(([u, v]) => v * cw + u)), xs = all.map(p => p[0] * S), ys = all.map(p => p[1] * S), x = Math.min(...xs), y = Math.min(...ys), at: Rect = [x, y, Math.max(...xs) + S - x, Math.max(...ys) + S - y];
        const dot = (u: number, v: number): boolean => { if (u < 0 || v < 0 || u >= w || v >= h) return false; const c = (v >> 4) * cw + (u >> 4); return mine.has(c) && (room.bg1.data[(v * w + u) * 4 + 3] > 0 && /rubble|fallen/.test(thing(1, u >> 4, v >> 4)) || HEAPS.test(thing(2, u >> 4, v >> 4))); };
        if (all.length < 3) return;
        out.faces.push(...heap(`heap-${x}-${y}`, at, dot, (u, v) => level(u, Math.min(h - 1, v)))), out.at.push({ what: 'rubble', at });
        for (const [u, v] of all) { out.gone.push({ layers: '1', at: [u * S, v * S, S, S] }); done.add((v * cw + u) * 4 + 1); if (lay) out.flat.push({ what: 'rubble', at: [u * S, v * S, S, S] }); }
    });
    if (rubble) each((cx, cy) => {
        if (tile(1, cx, cy) !== '17e0' && tile(1, cx, cy) !== '5c73' || heaped.has(cy * cw + cx) && !out.at.every(a => a.what !== 'rubble' || !within(cx * S, cy * S, [a.at])) || skip(cx, cy) || TABLES.test(thing(2, cx, cy)) || done.has((cy * cw + cx) * 4 + 1)) return;
        let row = S; while (row > 0 && !Array.from({ length: S }, (_, u) => room.bg1.data[((cy * S + row - 1) * w + cx * S + u) * 4 + 3]).some(Boolean)) row--;
        const X = cx * S, Y = cy * S; out.faces.push(popUp(`stone-${X}-${Y}`, [X, Y, S, row], Y + row, level(X + 8, Y + 8))), out.gone.push({ layers: '1', at: [X, Y, S, S] }), out.at.push({ what: 'stone', at: [X, Y, S, S] }); if (lay) out.flat.push({ what: 'stone', at: [X, Y, S, S] });
    });

    /* A thing that stands before the southern edge of a chamber is drawn without its foot, for the wall hides it. In 3D one looks over that wall: it is the same thing, so what is missing comes from a whole one in the room.
     * Read upwards: which graphic is the foot, and what stands on what. */
    if (cut) for (const [what, is, feet] of WHOLE) {
        const mine = (cx: number, cy: number): boolean => is.test(thing(1, cx, cy)), next = new Map<number, [number, number, number]>();
        const bare = (k: number): number => k >> 2 << 2;     // without the mirror bits
        each((cx, cy) => { if (mine(cx, cy) && mine(cx, cy + 1)) for (const k of [key(1, cx, cy), bare(key(1, cx, cy))]) if (!next.has(k)) next.set(k, [key(1, cx, cy + 1), cx, cy + 1]); });
        each((cx, cy) => {
            if (!mine(cx, cy) || mine(cx, cy - 1) && !feet.includes(tile(1, cx, cy - 1)) || skip(cx, cy) || not?.test(what)) return;
            let end = cy; while (mine(cx, end + 1) && !feet.includes(tile(1, cx, end))) end++;
            if (feet.includes(tile(1, cx, end))) return;
            const rows: Point[] = Array.from({ length: end - cy + 1 }, (_, n) => [cx, cy + n]); let k = key(1, cx, end);
            for (let n = 0; n < 4; n++) { const more = next.get(k) ?? next.get(bare(k)); if (!more) break; rows.push([more[1], more[2]]); k = more[0]; if (feet.includes(name(k >> 2).slice(0, 4))) break; }
            if (!feet.includes(name(k >> 2).slice(0, 4))) { out.at.push({ what: `${what} without a foot: no whole one in the room`, at: [cx * S, cy * S, S, (end - cy + 1) * S] }); return; }
            const x = cx * S, y = cy * S, tall = rows.length * S, up = level(x + 8, (end + 1) * S - 1), F = y + tall + up;
            rows.forEach(([u, v], n) => { const z = up + tall - n * S; out.faces.push({ id: `whole-${what}-${x}-${y}-${n}`, corners: [[x, F, z], [x + S, F, z], [x + S, F, z - S], [x, F, z - S]], paint: [u * S, v * S, S, S], fit: 'stretch', layers: '1', casts: 'bars', part: 'widget' }); });
            for (let v = cy; v <= end; v++) out.gone.push({ layers: '1', at: [x, v * S, S, S] }), out.cells.add(v * cw + cx), done.add((v * cw + cx) * 4 + 1);
            out.at.push({ what: `${what}, its foot hidden`, at: [x, y, S, (end - cy + 1) * S] });
        });
    }

    /* The mark of a side door is the ledge of its frame seen from above: it lies on the wall's top, over the middle of its door. */
    const MARK = /^keep\/side-door$/;
    if (top) each((cx, cy) => {
        if (!MARK.test(thing(1, cx, cy)) || MARK.test(thing(1, cx, cy - 1)) || skip(cx, cy)) return;
        let n = 1; while (MARK.test(thing(1, cx, cy + n))) n++;
        const x = cx * S, y = cy * S, mid = y + n * S / 2, way: number[] = [], west = [1, 2, 3].filter(k => floor[Math.min(h - 1, mid + 24) * w + Math.min(w - 1, x + 8 + k * S)]).length >= [1, 2, 3].filter(k => floor[Math.min(h - 1, mid + 24) * w + Math.max(0, x + 8 - k * S)]).length;
        /* Its door: the carpet that runs to it, or else the floor about two tiles south of the mark, as far as all marked doors lie from theirs. */
        for (let k = 1; k <= 3 && !way.length; k++) for (let v = cy; v < cy + n + 4; v++) if (either(/red-carpet/, cx + (west ? k : -k), v)) way.push(v * S + 8);
        const at = way.length ? (way[0] + way.at(-1)!) / 2 : mid + 32, H = top + 2, v0 = Math.round(at - n * S / 2);
        /* Where it was drawn the top is as black as everywhere. */
        out.faces.push({ id: `mark-bare-${x}-${y}`, corners: [[x, y + top + 1, top + 1], [x + S, y + top + 1, top + 1], [x + S, y + n * S + top + 1, top + 1], [x, y + n * S + top + 1, top + 1]], paint: dark, fit: 'stretch', layers: '1', part: 'decoration' });
        out.faces.push({ id: `mark-${x}-${y}`, corners: [[x, v0, H], [x + S, v0, H], [x + S, v0 + n * S, H], [x, v0 + n * S, H]], paint: [x, y, S, n * S], fit: 'stretch', layers: '1', part: 'decoration' });
        for (let v = cy; v < cy + n; v++) out.gone.push({ layers: '1', at: [x, v * S, S, S] }); out.at.push({ what: 'door mark', at: [x, y, S, n * S] });
    });

    /* Banners: strips of four dots, a little further from the wall the deeper the fold, each dot where it is drawn. */
    const BANNER = /^keep\/banner$/;
    if (high) for (const layer of [1, 2] as const) each((cx, cy) => {
        if (!BANNER.test(thing(layer, cx, cy)) || skip(cx, cy)) return;
        const x = cx * S, y = cy * S, F = foot(x + 8, y + 8), L = level(x + 8, F + 1); if (F - y > high + 24 || F - y < 20) return;
        const x0 = (key(layer, cx, cy) & 1) && BANNER.test(thing(layer, cx - 1, cy)) ? x - S : x; let y0 = cy; while (BANNER.test(thing(layer, cx, y0 - 1))) y0--;
        const at = (u: number, q: number): Corner => { const Y = F + L + fold(u - x0, q - y0 * S); return [u, Y, Y - q]; };
        for (let u = x; u < x + S; u += 4) for (let q = y; q < y + S; q += 8) out.faces.push({ id: `banner-${u}-${q}`, corners: [at(u, q), at(u + 4, q), at(u + 4, q + 8), at(u, q + 8)], layers: `${layer}`, takes: true, part: 'decoration' });
        out.at.push({ what: 'banner', at: [x, y, S, S] });
    });
    return out;
}
