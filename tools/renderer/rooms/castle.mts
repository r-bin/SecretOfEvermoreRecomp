// The rooms of the two castles, one drawing and one way to build. They are made of the same graphics (docs/3d/tiles/keep/), the grey castle's and the bright one's alike, and most of them come in pairs: a room here is
// its twin there, mirrored or not (`twin` in docs/3d/rooms/<room>/room.json). So both are built here, and a repair in one is a repair in the other.
//
//   floor    what the book calls floor, carpet or stairs, without the masonry the front layer draws over it. Its outline on the ground is where the walls stand: walls.mts
//   walls    upright, one height, black from their upper edge outwards
//   pillars  masonry with floor all round: no wall, a body of its own on its own foot
//   doors    an arch in a front: the wall goes on over it, the paving goes in below it, between two upright sides
//   hung     lamps, banners, shields, curtains: a dot before their wall, in their place in the drawing. Armour stands on its own foot
import type { Decoder } from '../decoder.mts';
import { entries, type Entry } from '../tiles/book.mts';
import { namer } from '../tiles/facts.mts';
import type { Corner, Face, Gone, Point, Rect, Shape, ShapeFile } from './shape.mts';
import { loadRoom, type Room } from './room.mts';
import { furnish } from './furnish.mts';
import { blocks, caps, joined, sills, southEnd } from './blocks.mts';
import { follows, walls, type Paint, type Said } from './walls.mts';

const S = 16;
/** Everything the castles build with is in this palette, every floor in the other one. */
export const MASONRY = 7, GROUND = 6;
/** What of the front layer is no masonry though it has its palette: it lies or stands on the floor. */
const LOOSE = /light-beam|rubble|stones|broken-floor|stairs$/;
/** What hangs on a wall: behind it the wall goes on, whatever its palette. */
/** What stands on the floor with its head before a wall. */
const STANDS = /^(common\/(barrel|lying-barrel|chest|crate)|keep\/(bookcase|padded-chair|plain-chair|stone-chair))$/;
const HUNG = /wall-lamp|banner|wall-shield|curtain|wall-clock/;

export interface Pillar { at: Rect /* its dots in the drawing */; foot: number; head: number /* rows of black above the shaft: as deep as it is */ }
export interface Door { x0: number; x1: number; foot: number; top: number /* the row where the opening begins */ }
export interface Plan { room: Room; floor: Uint8Array; pillars: Pillar[]; doors: Door[]; hung: { at: Rect; layer: 1 | 2 }[] /* a flame is on the back layer, and yet drawn over the front one's stones */; armour: Rect[]; stands: { at: Rect; foot: number }[]; torches: Point[]; boxes: Rect[] /* of each floor that hangs together */; flights: Rect[] /* stairs that climb to the north */; rails: Rect[] /* the stone railings beside them */; cell: (layer: 1 | 2, cx: number, cy: number) => string }

/** Reads the floor and the free pillars off the drawing. */
export function planOf(d: Decoder, id: number): Plan {
    const room = loadRoom(d, id), { w, h, cw } = room, book = entries(), name = namer(d), floor = new Uint8Array(w * h);
    const thing = (key: number): Entry | undefined => key < 0 ? undefined : book.get(name(key >> 2));
    const stone = (e: Entry | undefined, key: number): boolean => key < 0 || !!e && !LOOSE.test(e.thing) && (HUNG.test(e.thing) || e.thing.startsWith('common/plain') || e.use === 'wall' || e.use === 'wall top' || e.use === 'support' || e.use === 'void' || e.use === 'window' || e.use === 'door' && !/plank/.test(e.thing) || /columns|rim|arch/.test(e.thing));
    const cell = (layer: 1 | 2, cx: number, cy: number): string => cx < 0 || cy < 0 || cx >= cw || cy >= room.ch ? '' : thing((layer === 1 ? room.key1 : room.key2)[cy * cw + cx])?.thing ?? '';
    const one = Array.from(room.key1, k => k >= 0 && !HUNG.test(thing(k)?.thing ?? '') && stone(thing(k), k)), /* A lamp in profile: its flame on the back layer with the bracket on the front one right below it. Both hang over the paving beside a side wall. */
        profile = (cx: number, cy: number): boolean => /wall-lamp/.test(cell(2, cx, cy)) && /wall-lamp/.test(cell(1, cx, cy + 1)), /* Light falls on a wall where the front layer has no paving. */
        two = Array.from(room.key2, (k, c) => stone(thing(k), k) && !profile(c % cw, c / cw | 0) || /light-beam/.test(thing(k)?.thing ?? '') && (one[c] || room.key1[c] < 0));
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { const i = y * w + x, c = (y >> 4) * cw + (x >> 4); floor[i] = one[c] && room.bg1.data[i * 4 + 3] || two[c] ? 0 : 1; }
    /* Masonry with floor all round. */
    const pillars: Pillar[] = [], seen = new Uint8Array(w * h);
    for (let s = 0; s < w * h; s++) if (!floor[s] && !seen[s]) {
        const all = [s]; seen[s] = 1; let edge = false, x0 = w, x1 = 0, y0 = h, y1 = 0;
        for (let k = 0; k < all.length; k++) { const x = all[k] % w, y = all[k] / w | 0; x0 = Math.min(x0, x), x1 = Math.max(x1, x + 1), y0 = Math.min(y0, y), y1 = Math.max(y1, y + 1); edge ||= !x || !y || x === w - 1 || y === h - 1;
            for (const j of [x ? all[k] - 1 : -1, x < w - 1 ? all[k] + 1 : -1, y ? all[k] - w : -1, y < h - 1 ? all[k] + w : -1]) if (j >= 0 && !floor[j] && !seen[j]) seen[j] = 1, all.push(j); }
        if (edge || x1 - x0 > 112 || y1 - y0 > 220) continue;
        for (const i of all) floor[i] = 1;
        if (!all.some(i => /columns/.test(thing(room.key1[(Math.floor(i / w) >> 4) * cw + (i % w >> 4)])?.thing ?? ''))) continue;      // the dark below a table
        const dark = (y: number): boolean => { let n = 0, m = 0; for (const i of all) if ((i / w | 0) === y) { m++; n += +(room.picture.data[i * 4] + room.picture.data[i * 4 + 1] + room.picture.data[i * 4 + 2] < 150); } return n > m * 0.9; };
        let head = 0; while (head < y1 - y0 && dark(y0 + head)) head++;
        pillars.push({ at: [x0, y0, x1 - x0, y1 - y0], foot: y1, head });
    }
    /* A lamp in profile hangs over the floor before a side wall: below its cell the back layer is paving, and it leans from the wall beside it. That floor stays floor. */
    /* Doors: the two halves of an arch; the opening below them reaches down to the foot of the wall beside it. */
    const doors: Door[] = [];
    for (let cy = 0; cy < room.ch; cy++) for (let cx = 1; cx < cw - 1; cx++) if (/door-arch/.test(cell(1, cx, cy)) && !/door-arch/.test(cell(1, cx - 1, cy))) {
        let n = 1; while (/door-arch/.test(cell(1, cx + n, cy))) n++;
        if (n !== 4 || /door-arch/.test(cell(1, cx + 1, cy - 1))) continue;
        const x0 = (cx + 1) * S, x1 = x0 + 32, mid = x0 + 16; let y = cy * S; while (y < h && !floor[y * w + mid]) y++;
        let foot = y; const side = (x: number, q: number): boolean => !floor[q * w + x]; while (foot < h - 1 && (side(x0 - 6, foot) || side(x1 + 6, foot))) foot++;
        /* A closed door is part of the wall. */
        if (/plank-door/.test(cell(1, cx + 1, (foot >> 4) - 2)) || /plank-door/.test(cell(2, cx + 1, (foot >> 4) - 2))) { for (let q = y; q < foot; q++) floor.fill(0, q * w + x0, q * w + x1); continue; }
        if (foot - y < 24) continue;
        doors.push({ x0, x1, foot, top: y }); for (let q = y; q < foot; q++) floor.fill(0, q * w + x0 - 2, q * w + x1 + 2);
    }
    /** Cells of one kind that touch. */
    const groups = (is: RegExp, layer: 1 | 2): Rect[] => { const been = new Set<number>(), out: Rect[] = []; for (let c = 0; c < cw * room.ch; c++) if (!been.has(c) && is.test(cell(layer, c % cw, c / cw | 0))) { const all = [c]; been.add(c); let [a, b, e, f] = [cw, room.ch, 0, 0];
        for (let k = 0; k < all.length; k++) { const x = all[k] % cw, y = all[k] / cw | 0; a = Math.min(a, x), b = Math.min(b, y), e = Math.max(e, x + 1), f = Math.max(f, y + 1); for (const [u, v] of [[x - 1, y], [x + 1, y], [x, y - 1], [x, y + 1]]) if (is.test(cell(layer, u, v)) && !been.has(v * cw + u)) been.add(v * cw + u), all.push(v * cw + u); }
        out.push([a * S, b * S, (e - a) * S, (f - b) * S]); } return out; };
    const boxes: Rect[] = [], been = new Uint8Array(w * h);
    for (let i = 0; i < w * h; i += 3) if (floor[i] && !been[i]) { const all = [i]; been[i] = 1; let [a, b, e, f] = [w, h, 0, 0];
        for (let k = 0; k < all.length; k++) { const x = all[k] % w, y = all[k] / w | 0; a = Math.min(a, x), b = Math.min(b, y), e = Math.max(e, x + 1), f = Math.max(f, y + 1); for (const j of [x ? all[k] - 1 : -1, x < w - 1 ? all[k] + 1 : -1, y ? all[k] - w : -1, y < h - 1 ? all[k] + w : -1]) if (j >= 0 && floor[j] && !been[j]) been[j] = 1, all.push(j); }
        /* An ornament on a wall that no palette tells from paving. */
        if (all.length < 1000) { for (const j of all) floor[j] = 0; continue; }
        if (all.length > 400) boxes.push([a, b, e - a, f - b]); }
    /* A beam of light or a chest over the steps does not part them: the box round all that hang together, or lie two cells apart in one row. */
    const flights: Rect[] = [], stepped = new Set<number>(), step = (x: number, y: number): boolean => x >= 0 && y >= 0 && x < cw && y < room.ch && (room.stairs[y * cw + x] === 3 || /stone-stairs/.test(cell(2, x, y)) && floor[(y * S + 8) * w + x * S + 8] === 1 && !room.stairs[y * cw + x]);
    for (let c = 0; c < cw * room.ch; c++) if (step(c % cw, c / cw | 0) && !stepped.has(c)) { const all = [c]; stepped.add(c); let [a, t, e, f] = [cw, room.ch, 0, 0];
        for (let k = 0; k < all.length; k++) { const x = all[k] % cw, y = all[k] / cw | 0; a = Math.min(a, x), t = Math.min(t, y), e = Math.max(e, x + 1), f = Math.max(f, y + 1); for (const [u, v] of [[x - 1, y], [x + 1, y], [x - 2, y], [x + 2, y], [x - 3, y], [x + 3, y], [x, y - 1], [x, y + 1]]) if (step(u, v) && !stepped.has(v * cw + u)) stepped.add(v * cw + u), all.push(v * cw + u); }
        flights.push([a * S, t * S, (e - a) * S, (f - t) * S]); }
    /* The stone railing of a flight stands on its steps: no wall, or the stairs had a southern one in the middle of the hall. */
    const rails: Rect[] = [];
    for (const f of flights) for (const side of [-1, 1]) {
        const cx = (side < 0 ? f[0] - S : f[0] + f[2]) / S, rail = (y: number): boolean => /railing/.test(cell(1, cx, y) + cell(2, cx, y));
        let t = f[1] / S, e = (f[1] + f[3]) / S; if (!rail(t) && rail(t - 1)) t--; while (t < e && !rail(t)) t++; if (t === e) continue; const rail1 = /railing/.test(cell(1, cx, t));
        while (t > 0 && rail(t - 1)) t--; e = t; while (e < room.ch && rail(e)) e++;
        if (!rail(e) && /columns/.test(cell(rail1 ? 1 : 2, cx, e)) && floor[((e + 1) * S + 8) * w + cx * S + 8]) e++;      // the foot of its last post
        rails.push([cx * S, t * S, S, (e - t) * S]);
        for (let q = Math.min(t * S, f[1]); q < e * S; q++) floor.fill(1, q * w + cx * S, q * w + cx * S + S);
    }
    /* Cell column by cell column, each on its own lowest dot, and only what reaches over the floor's edge: the rest stands by the general rules. */
    const stands: Plan['stands'] = [];
    for (let cx = 0; cx < cw; cx++) for (let cy = 0; cy < room.ch; cy++) if (STANDS.test(cell(1, cx, cy))) {
        let e = cy; while (STANDS.test(cell(1, cx, e + 1))) e++;
        const open = (q: number): boolean => { let n = 0; for (let k = 0; k < 256; k++) n += floor[(q * S + (k >> 4)) * w + cx * S + (k & 15)]; return n > 128; };
        let foot = (e + 1) * S; while (foot > cy * S && !Array.from({ length: S }, (_, k) => room.bg1.data[((foot - 1) * w + cx * S + k) * 4 + 3]).some(Boolean)) foot--;
        /* Its upper edge may be a graphic the book has under another thing: as long as it is the front layer's own and no wall. */
        let up = cy; while (up > 0 && room.key1[(up - 1) * cw + cx] >= 0 && !one[(up - 1) * cw + cx] && !HUNG.test(cell(1, cx, up - 1)) && !LOOSE.test(cell(1, cx, up - 1))) up--;
        if (!open(cy) && open(e)) stands.push({ at: [cx * S, up * S, S, foot - up * S], foot });
        cy = e;
    }
    const torches: Point[] = []; for (let cy = 0; cy < room.ch; cy++) for (let cx = 0; cx < cw; cx++) if (profile(cx, cy)) torches.push([cx * S, cy * S]);
    return { room, floor, pillars, torches, stands, boxes, flights, rails, doors, hung: [...groups(HUNG, 1).map(at => ({ at, layer: 1 as const })), ...groups(/wall-lamp/, 2).map(at => ({ at, layer: 2 as const }))], armour: groups(/suit-of-armour/, 1).flatMap(([x, y, gw, gh]): Rect[] => gw === 64 ? [[x, y, 32, gh], [x + 32, y, 32, gh]] : [[x, y, gw, gh]]), cell };
}

export interface Castle { room: string; high: number; paint: Paint; black: Rect; more?: Partial<Said>; also?: Partial<ShapeFile> /* what only this room has: ground to repaint */; middle?: number /* the picture's middle, in rows from his feet, where the southern rim is made for: -24 is the mean. Nearer to 8 for a high wall with the way out below it: whoever came from there stood on the black (0x0E) */; open?: Rect[]; shut?: Rect[] /* with `boxes`: floor the drawing hides (the ground below stairs to the side), and rock that is none (a door of planks) */; boxes?: true /* walls, lids and hidden floor from blocks.mts: for a room whose floors are rectangles on the back layer */; leave?: Rect[] /* chambers this cannot build yet (low walls round a podium): they keep what they had */ }

export function castle(d: Decoder, { room: text, high, paint, black, more = {}, also = {}, leave = [], middle, boxes, open: bare = [], shut = [] }: Castle): ShapeFile {
    const id = parseInt(text, 16), plan = planOf(d, id), { room } = plan, { w, h } = room;
    for (const [list, v] of [[bare, 1], [shut, 0]] as const) for (const [x, y, rw, rh] of list) for (let q = y; q < y + rh; q++) plan.floor.fill(v, q * w + x, q * w + x + rw);
    /* A shaft beside a wall stands on the floor and not in the wall. */
    if (boxes) for (let cy = 0; cy < room.ch; cy++) for (let cx = 0; cx < room.cw; cx++) if (/landing-rim/.test(plan.cell(2, cx, cy)) && bare.some(([x, y, rw, rh]) => cx * S >= x && cx * S < x + rw && cy * S >= y && cy * S < y + rh)) for (let q = 0; q < S; q++) plan.floor.fill(1, (cy * S + q) * w + cx * S, (cy * S + q) * w + cx * S + S);
    const lids = boxes ? caps(plan) : [];
    /* Stairs to the north climb half a dot a row, as everywhere; what lies above them, a landing or the rubble that fell on it, is as high as their head. */
    const wide = ([x, y, fw, fh]: Rect): Rect => { const mine = plan.rails.filter(q => (q[0] + S === x || q[0] === x + fw) && q[1] < y + fh && q[1] + q[3] > y), a = Math.min(x, ...mine.map(q => q[0])); return [a, y, Math.max(x + fw, ...mine.map(q => q[0] + S)) - a, fh]; };
    const climbs = plan.flights.map(wide).map(at => { const [x, y, fw, fh] = at; let top = y; while (top > 0 && [2, fw / 2, fw - 3].some(u => plan.floor[(top - 1) * w + x + u])) top--; return { at, top, up: fh / 2, a: 0 }; });
    /* A landing is wider than its stairs: the floor beside their head hangs together with it and ends in a front as high as they are. */
    interface Wing { x0: number; x1: number; top: number; foot: number; z: number }
    const wings = boxes ? climbs.flatMap(({ at: [x, y, fw], up, a: z0 }): Wing[] => ([[x - 1, -1], [x + fw, 1]] as const).flatMap(([u0, step]): Wing[] => {
        for (const r of [y - 20, y - 10]) { let u = u0; while (u >= 0 && u < w && plan.floor[r * w + u]) u += step; const wide = Math.abs(u - u0); if (wide < 6) continue;
            const x0 = step < 0 ? u + 1 : u0, x1 = step < 0 ? u0 + 1 : u; let top = r; while (top > 0 && plan.floor[(top - 1) * w + (x0 + x1 >> 1)]) top--; if (climbs.some(({ at: [a, t, bw, bh], top: n }) => x0 < a + bw && x1 > a && r >= n && r < t + bh)) return [];      /* the next stairs of the same landing */
            return [{ x0, x1, top, foot: y + up - (up > 8 ? 8 : 0) /* a high one has its rim drawn on the last rows of the floor */, z: z0 + up }]; }
        return []; })) : [];
    for (const { x0, x1, top, foot } of wings) for (let q = top; q < foot; q++) for (let u = x0; u < x1; u++) plan.floor[q * w + u] = 1;
    /** How high the floor lies that is drawn there. */
    const levelAt = (x: number, row: number): number => { const c = climbs.find(({ at: [a, y, fw, fh], top }) => x >= a - 2 && x <= a + fw + 2 && row >= top - 4 && row < y + fh); const g = !c && wings.find(o => x >= o.x0 && x < o.x1 && row >= o.top - 4 && row < o.foot - o.z); if (g) return g.z; return !c ? 0 : row < c.at[1] ? c.a + c.up : c.a + c.up * (c.at[1] + c.at[3] - row) / c.at[3]; };
    /* The picture's middle where he stands: he walks only inside his own room, so it never lies nearer to its sides than 56. */
    const eye = (x: number, row: number): [number, number, number] => { const q = plan.boxes.find(([a, t, bw, bh]) => x >= a - 4 && x <= a + bw + 4 && row >= t - 4 && row <= t + bh + 4) ?? [0, 0, w, h], in_ = (v: number, a: number, z: number): number => Math.max(a, Math.min(z, v));
        const lo = in_(q[0] + Math.min(56, q[2] / 2), 128, w - 128), hi = in_(q[0] + q[2] - Math.min(56, q[2] / 2), 128, w - 128); const at = follows([Math.min(lo, hi), Math.max(lo, hi)], [112, h - 112])(x, row); if (middle !== undefined) at[2] = in_(row + middle, 112, h - 112); return at; };
    /* What goes on behind a wall or a lamp: the nearest whole tile of the same paving, in step with its pattern. Carpet only where there is carpet, or its edge lies in strips beside the wall. */
    const whole = (cx: number, cy: number, is: RegExp): boolean => { if (!is.test(plan.cell(2, cx, cy)) || plan.cell(1, cx, cy)) return false; for (let k = 0; k < 256; k++) if (!plan.floor[(cy * S + (k >> 4)) * w + cx * S + (k & 15)]) return false; return true; };
    const from = (cx: number, cy: number): Point | undefined => {
        /* Under a table neither layer has floor: then the floor beside it in the same row says which one goes on below. */
        const own = (x: number): string => plan.cell(1, x, cy) + plan.cell(2, x, cy), any = /carpet|stone-floor|chequered/, beside = (step: number): string => { for (let k = 1; k <= 16; k++) if (any.test(own(cx + k * step))) return own(cx + k * step); return ''; };
        const sides = any.test(own(cx)) ? [own(cx)] : [beside(-1), beside(1)].filter(Boolean), is = [/carpet/, /stone-floor/, /chequered/].find(t => sides.length && sides.every(q => t.test(q))) ?? /stone-floor|chequered/;
        let best: Point | undefined, near = 1e9;
        for (let dy = -16; dy <= 16; dy += 2) for (let dx = -16; dx <= 16; dx += 2) { const far = dx * dx + dy * dy; if (far && far < near && whole(cx + dx, cy + dy, is)) near = far, best = [(cx + dx) * S, (cy + dy) * S]; }
        return best;
    };
    const made = furnish(d, plan, { level: levelAt, from, high, cut: true, leave, top: high, rubble: true, dark: [black[0], black[1], 8, 8] });
    const b = walls(d, id, { high, rock: [MASONRY], paint, black: { rect: black, layers: '1' }, mask: plan.floor, from, before: [1, 2, 3, 4, 5], stay: [1, 2, 3, 4, 5], exact: true, full: true,
        stands: new Set([...made.cells, ...plan.stands.flatMap(({ at: [x, y, , sh] }) => Array.from({ length: Math.ceil(sh / S) }, (_, k) => (y / S + k) * room.cw + x / S))]),
        seen: { eye, out: 9, past: 4 }, ...more });
    let paving: Rect | undefined;
    if (boxes) {
        /* The largest piece of bare paving, for what goes on behind the walls. */
        for (const n of [4, 2, 1]) for (let cy = 0; cy + n <= room.ch && !paving; cy++) for (let cx = 0; cx + n <= room.cw && !paving; cx++) if (Array.from({ length: n * n }, (_, k) => whole(cx + k % n, cy + (k / n | 0), /stone-floor|chequered/)).every(Boolean)) paving = [cx * S, cy * S, n * S, n * S];
        if (!paving) throw new Error(`${text}: no bare paving`);
        /* No ground beyond the drawn edge: what goes on there is hidden floor, and carpet from the row above lay there as a second strip. */
        const some = (f: Face): boolean => { const xs = f.corners.map(c => c[0]), ys = f.corners.map(c => c[1]); for (let y = Math.min(...ys); y < Math.max(...ys); y++) for (let x = Math.min(...xs); x < Math.max(...xs); x++) if (plan.floor[(y | 0) * w + (x | 0)]) return true; return false; };
        b.faces = [...b.faces.filter(f => f.id.startsWith('ground-') && some(f)), ...blocks(plan, { high, side: paint, black, paving, capped: lids, own: (cx, cy) => made.cells.has(cy * room.cw + cx) || HUNG.test(plan.cell(1, cx, cy)) || STANDS.test(plan.cell(1, cx, cy)) || /suit-of-armour/.test(plan.cell(1, cx, cy)) })];
        for (const at of lids) b.gone.push({ layers: '1', at });
        for (const at of sills(plan)) b.gone.push(/carpet/.test(plan.cell(2, at[0] / S, at[1] / S)) ? { layers: '12', hole: true, at } : { layers: '1', at });
        /* Under a black cap the back layer may have paving in the middle of a carpet: the carpet goes on, as it does north and south of it. */
        const capped = new Set(lids.map(([x, y]) => `${x},${y}`)), next = (x: number, y: number, step: number): Point | undefined => { for (let k = 1; k <= 4; k++) { const q = y + k * step * S; if (!capped.has(`${x},${q}`) || /carpet/.test(plan.cell(2, x / S, q / S))) return /carpet/.test(plan.cell(2, x / S, q / S)) ? [x, q] : undefined; } return undefined; };
        for (const [x, y] of lids) { if (/carpet/.test(plan.cell(2, x / S, y / S))) continue; const n = next(x, y, -1), t = next(x, y, 1); if (!n || !t) continue;
            b.faces.push({ id: `carpet-${x}-${y}`, corners: [[x, y, 0], [x + S, y, 0], [x + S, y + S, 0], [x, y + S, 0]], paint: [n[0], n[1], S, S], fit: 'stretch', layers: '2', ...{ part: 'bone' as const } }); b.gone.push({ layers: '12', hole: true, at: [x, y, S, S] }); }
    }
    const { floor } = plan, H = high, BONE = { part: 'bone' as const };
    for (const p of plan.pillars) { if (plan.rails.some(([x, y, rw, rh]) => p.at[0] < x + rw && p.at[0] + p.at[2] > x && p.at[1] < y + rh && p.at[1] + p.at[3] > y)) continue; /* the post of a railing */ pillar(p, black, b.faces, b.gone); const [x, y, pw, ph] = p.at, at: Rect = [x - 4, Math.floor(y / S) * S, pw + 8, Math.ceil((y + ph) / S) * S - Math.floor(y / S) * S + S]; for (const layers of ['1', '2'] as const) b.shapes.push({ id: `under-${x}-${y}-${layers}`, kind: 'floor', at, h: 0, layers }); }
    /* Stairs to the north climb half a dot a row, as everywhere; what lies above them, a landing or the rubble that fell on it, is as high as their head. */
    /* Light on the floor belongs to its window: the mod takes it off and casts its own, unless a level of the back layer holds it there. */
    const beams: Rect[] = []; for (let c = 0; c < room.cw * room.ch; c++) if (/light-beam/.test(plan.cell(2, c % room.cw, c / room.cw | 0))) beams.push([c % room.cw * S, (c / room.cw | 0) * S, S, S]);
    const level: Shape[] = plan.boxes.flatMap(([x, y, bw, bh], k): Shape[] => [{ id: `floor-${k}-1`, kind: 'floor', at: [x, y, bw, bh + H], h: 0, layers: '1' }, ...without([x, y, bw, bh + H], beams).map((at, n): Shape => ({ id: `floor-${k}-2-${n}`, kind: 'floor', at, h: 0, layers: '2' }))]);
    b.shapes.unshift(...level);
    /* A wall behind a landing stands on it: as far south as that is high, so every dot of it stays where it is drawn. */
    const moved: { x0: number; x1: number; y: number; up: number }[] = [];
    for (const f of b.faces) if (/^(wall|upper)/.test(f.id) && !(boxes && (/-south$/.test(f.id) || f.corners[1][0] - f.corners[0][0] < 2))) {
        const ys = f.corners.map(c => c[1]), xs = f.corners.map(c => c[0]), c = climbs.find(({ at: [x, , fw], top }) => Math.max(...ys) - Math.min(...ys) < 6 && Math.abs(ys[0] - top) < 8 && Math.min(...xs) >= x - 4 && Math.max(...xs) <= x + fw + 4);
        if (c) { if (!moved.some(m => m.x0 === xs[0] && m.y === ys[0])) moved.push({ x0: xs[0], x1: xs[1], y: ys[0], up: c.up }); f.corners = f.corners.map(([x, y, z]): Corner => [x, y + c.up, z + c.up]) as Face['corners']; }
    }
    /* What it moved by is rock too: a side at either end and a lid, or one looked between the front and the wall behind it. */
    if (boxes) for (const { x0, x1, y, up } of moved) {
        const side = { paint: [paint.rect[0], paint.rect[1], Math.min(paint.rect[2], Math.max(8, up)), paint.rect[3]] as Rect, fit: 'stretch' as const, layers: paint.layers, ...BONE };
        b.faces.push({ id: `close-${x0}-${y}-w`, corners: [[x0, y, H], [x0, y + up, H + up], [x0, y + up, 0], [x0, y, 0]], ...side }, { id: `close-${x1}-${y}-e`, corners: [[x1, y + up, H + up], [x1, y, H], [x1, y, 0], [x1, y + up, 0]], ...side },
            { id: `close-${x0}-${y}-lid`, corners: [[x0, y, H], [x1, y, H], [x1, y + up, H + up], [x0, y + up, H + up]], paint: black, fit: 'stretch', layers: '1', casts: 'solid', ...BONE });
    }
    /* The steps are their own ground: no level one under them, no hole in them. */
    const onSteps = (x: number, y: number): boolean => climbs.some(({ at: [a, t, fw, fh], top }) => x >= a && x < a + fw && y >= Math.floor(top / S) * S && y < t + fh);
    b.faces = b.faces.filter(f => !(f.id.startsWith('ground-') && onSteps(f.corners[0][0] + 1, f.corners[0][1] + 1)));
    b.gone = b.gone.flatMap((g): Gone[] => { const [x, y, gw, gh] = g.at as Rect; if (!(g as { hole?: boolean }).hole) return [g]; const out: Gone[] = []; for (let u = x; u < x + gw; u += S) for (let v = y; v < y + gh; v += S) if (!onSteps(u + 1, v + 1)) out.push({ ...g, at: [u, v, Math.min(S, x + gw - u), Math.min(S, y + gh - v)] }); return out.length * S * S >= gw * gh ? [g] : out; });
    for (const { at: [x, y, fw, fh], up, top, a: z0 } of climbs) {
        for (const layers of ['1', '2'] as const) { b.shapes.push({ id: `flight-${x}-${y}-${layers}`, kind: 'ramp', ...(layers === '2' ? { stand: true } : {}), at: [x, y, fw, fh], a: [x + fw / 2, y + fh, z0], b: [x + fw / 2, y, z0 + up], layers });
            if (top < y) b.shapes.push({ id: `landing-${x}-${y}-${layers}`, kind: 'floor', ...(layers === '2' ? { stand: true } : {}), at: [x, top, fw, y - top], h: z0 + up, layers }); }
    }
    for (const { x0, x1, top, foot, z } of wings) {
        for (const layers of ['1', '2'] as const) b.shapes.push({ id: `wing-${x0}-${top}-${layers}`, kind: 'floor', ...(layers === '2' ? { stand: true } : {}), at: [x0, top, x1 - x0, foot - z - top], h: z, layers });
        b.faces.push({ id: `wing-${x0}-${top}-front`, corners: [[x0, foot, z], [x1, foot, z], [x1, foot, 0], [x0, foot, 0]], layers: '12', ...BONE });
    }
    /* A railing: as high over its steps all along, its drawn top on top, stone down to the steps, a post at its foot. */
    const RAIL = 12;
    for (const [x, y, rw, rh] of plan.rails) {
        const on = /railing/.test(plan.cell(1, x / S, y / S)) ? '1' as const : '2' as const, top = (row: number): Point => { const z = levelAt(x + 8, Math.min(y + rh - 1, row + RAIL)) + RAIL; return [row + z, z]; }, end = y + rh - RAIL, id = `rail-${x}-${y}`, stone = { paint: [x, end, rw, RAIL] as Rect, layers: on, casts: 'solid' as const, ...BONE };
        for (let q = y; q < end; q += S) { const e = Math.min(end, q + S), [n, zn] = top(q), [f, zf] = top(e);
            b.faces.push({ id: `${id}-${q}`, corners: [[x, n, zn], [x + rw, n, zn], [x + rw, f, zf], [x, f, zf]], layers: on, ...BONE });
            for (const [k, u] of [['w', x], ['e', x + rw]] as const) b.faces.push({ id: `${id}-${k}-${q}`, corners: k === 'w' ? [[u, n, zn], [u, f, zf], [u, f, zf - RAIL], [u, n, zn - RAIL]] : [[u, f, zf], [u, n, zn], [u, n, zn - RAIL], [u, f, zf - RAIL]], ...stone }); }
        const [f, z] = top(end); b.faces.push({ id: `${id}-post`, corners: [[x, f, z], [x + rw, f, z], [x + rw, f, z - RAIL], [x, f, z - RAIL]], layers: on, ...BONE });
    }
    /** The row where the wall a dot is drawn on meets the floor. */
    const foot = (x: number, y: number): number => { let q = y; while (q < h && !floor[q * w + x]) q++; const door = plan.doors.find(o => x >= o.x0 && x < o.x1 && y < o.top); return door ? door.foot : q; };
    /** The row where the floor north of a door ends, in the drawing. */
    const rim = (x: number, y: number): number => { let q = y - 1; while (q > 0 && !floor[q * w + x]) q--; return q || -1e6; };
    for (const { x0, x1, foot: F, top } of plan.doors) {
        /* A passage one sees through and walks through: the front layer's stones with their opening, a vault that follows the drawn arch, paving as far as one sees in, and the dark of the next room at its end.
         * It reaches north as far as that room's floor, and no dot of it is drawn over that floor. */
        const id = `door-${x0}-${top}`, edge = rim(x0 + 16, top), N = Math.max(F - 112, edge + 2, boxes ? southEnd(edge, F, H) : 0), [px, py, pw, ph] = paint.rect, rock = { paint: [px, py + ph - H, Math.min(pw, 32), 32] as Rect, layers: paint.layers, casts: 'solid' as const, ...BONE };
        b.faces = b.faces.filter(f => !(/^(wall|upper)/.test(f.id) && f.corners.every(c => c[0] >= x0 - 2.5 && c[0] <= x1 + 2.5 && Math.abs(c[1] - F) < 6)));
        for (let x = x0; x < x1; x += S) b.faces.push({ id: `${id}-${x}`, corners: [[x, F, H], [x + S, F, H], [x + S, F, 0], [x, F, 0]], layers: '1', ...BONE });
        /** How high the opening is at a column: the front layer's own gap. */
        const open = (x: number): number => { const u = Math.min(x1 - 1, Math.max(x0, x)); let q = F - 3; while (q > F - H && !room.bg1.data[(q * w + u) * 4 + 3]) q--; return F - q - 1; };
        const at = Array.from({ length: (x1 - x0) / 4 + 1 }, (_, k) => ({ x: x0 + 4 * k, z: open(x0 + 4 * k) })), low = (y: number, z: number): number => Math.max(1, Math.min(z, y - edge - 1));
        /* Piece by piece to the north, lower where the next room's floor comes near. */
        const steps: number[] = []; for (let y = F; y > N; y -= 16) steps.push(y); steps.push(N);
        for (let n = 0; n + 1 < steps.length; n++) {
            const [s0, n0] = [steps[n], steps[n + 1]], name = `${id}-${n}`;
            for (let k = 0; k + 1 < at.length; k++) { const [p, q] = [at[k], at[k + 1]]; b.faces.push({ id: `${name}-vault-${k}`, corners: [[p.x, s0, low(s0, p.z)], [q.x, s0, low(s0, q.z)], [q.x, n0, low(n0, q.z)], [p.x, n0, low(n0, p.z)]], ...rock }); }
            b.faces.push({ id: `${name}-w`, corners: [[x0, s0, low(s0, at[0].z)], [x0, n0, low(n0, at[0].z)], [x0, n0, 0], [x0, s0, 0]], ...rock }, { id: `${name}-e`, corners: [[x1, n0, low(n0, at.at(-1)!.z)], [x1, s0, low(s0, at.at(-1)!.z)], [x1, s0, 0], [x1, n0, 0]], ...rock });
            /* The paving one sees through the arch is the back layer's; further in the same goes on. */
            b.faces.push({ id: `${name}-floor`, corners: [[x0, n0, 0], [x1, n0, 0], [x1, s0, 0], [x0, s0, 0]], ...(s0 > top + 16 && n0 >= top + 16 ? {} : { paint: [x0, top + 16, x1 - x0, Math.min(32, F - top - 16)] as Rect }), layers: '2', ...BONE });
        }
        const back = low(N, Math.max(...at.map(q => q.z)) + 2);      /* no higher than the vault, or it stands over the black behind it */
        b.faces.push({ id: `${id}-end`, corners: [[x0, N, back], [x1, N, back], [x1, N, 0], [x0, N, 0]], paint: black, fit: 'stretch', layers: '1', black: true, ...BONE });
        b.shapes.push({ id: `${id}-way`, kind: 'floor', stand: true, at: [x0, N, x1 - x0, F - N], h: 0 });
    }
    for (const { at: [x, y, hw, hh], layer } of plan.hung) for (let u = x; u < x + hw; u += S) for (let v = y; v < y + hh; v += S) {
        if (!HUNG.test(plan.cell(layer, u / S, v / S)) || plan.cell(layer, u / S, v / S) === 'keep/banner' /* furnish() */ || plan.torches.some(t => t[0] === u && (t[1] === v || t[1] + S === v))) continue;
        const F = foot(u + 8, v + 8), L = levelAt(u + 8, F + 1); if (F - v > H + 24 || F - v < 20) continue;      /* in profile before a side wall: not here */
        b.faces.push({ id: `hung-${u}-${v}-${layer}`, corners: ([[u, v], [u + S, v], [u + S, v + S], [u, v + S]] as Point[]).map(([x, q]): Corner => [x, F + L + 1, F + L + 1 - q]) as Face['corners'], layers: `${layer}`, takes: true, part: 'decoration' });
    }
    for (const { at: [x, y, sw, sh], foot: F } of plan.stands) { if (made.cells.has((Math.ceil(F / S) - 1) * room.cw + x / S)) continue; const L = levelAt(x + 8, F - 1), Y = F + L + 2 /* before the wall, where that has its foot in the same row */; b.faces.push({ id: `stands-${x}-${y}`, corners: [[x, Y, sh + L], [x + sw, Y, sh + L], [x + sw, Y, L], [x, Y, L]], paint: [x, y, sw, sh], fit: 'stretch', layers: '1', takes: true, part: 'widget' }); }
    for (const [x, y, aw, ah] of plan.armour) if (!made.cells.has(y / S * room.cw + x / S)) for (const [k, back] of [[0, 0], [1, 3]]) {
        /* Before the wall behind it, whose foot may lie further south in a slant. */
        const F = Math.max(y + ah - 2, ...[2, aw / 2, aw - 2].map(u => foot(x + u, y + ah / 2) + 4)) - back; b.faces.push({ id: `armour-${x}-${y}-${k}`, corners: [[x, F, ah], [x + aw, F, ah], [x + aw, F, 0], [x, F, 0]], paint: [x, y, aw, ah], fit: 'stretch', layers: '1', ...(k ? {} : { takes: true }), part: 'widget' });
    }
    /* A lamp in profile keeps its two cells as they are: the card that carries it (kRoughCard) and its light read them. */
    const lamp = (x: number, y: number): boolean => plan.torches.some(([a, t]) => x >= a && x < a + S && y >= t && y < t + 2 * S);
    b.faces = b.faces.filter(f => !(f.id.startsWith('ground-') && lamp(f.corners[0][0] + 1, f.corners[0][1] + 1)));
    b.gone = b.gone.flatMap((g): Gone[] => without(g.at as Rect, plan.torches.map(([a, t]): Rect => [a, t, S, 2 * S])).map(at => ({ ...g, at })));
    b.faces.push(...made.faces), b.gone.push(...made.gone), b.clean.push(...made.clean);
    /* Two chambers one above the other share the black between them. Where it is narrower than a wall is high, the southern wall of the upper one ends behind the northern wall of the lower one, and is lower by as much: its edge stays where it is drawn. */
    const of = new Int32Array(w * h); let rooms = 0;      // which floor each dot belongs to
    for (let i = 0; i < w * h; i++) if (floor[i] && !of[i]) { const all = [i]; of[i] = ++rooms; for (let k = 0; k < all.length; k++) { const x = all[k] % w; for (const o of [x ? all[k] - 1 : -1, x < w - 1 ? all[k] + 1 : -1, all[k] - w, all[k] + w]) if (o >= 0 && o < w * h && floor[o] && !of[o]) of[o] = rooms, all.push(o); } }
    const loop = (f: Face): number => +(/^(?:wall|rim)-(\d+)-/.exec(f.id)?.[1] ?? -1), owners = new Map<number, number>(), votes = new Map<number, Map<number, number>>();
    for (const f of b.faces) if (f.id.startsWith('wall-') && f.corners[1][0] > f.corners[0][0] + 4) { const [x, y] = [0, 1].map(k => Math.round((f.corners[0][k] + f.corners[1][k]) / 2)), o = of[Math.min(h - 1, y + 4) * w + Math.min(w - 1, x)]; if (o) { const v = votes.get(loop(f)) ?? new Map(); v.set(o, (v.get(o) ?? 0) + 1), votes.set(loop(f), v); } }
    for (const [l, v] of votes) owners.set(l, [...v].sort((p, q) => q[1] - p[1])[0][0]);
    let mine = 0;      // the floor of the wall in hand: its own northern walls are in nobody's way
    const next = (u: number, y: number): number => { let n = Math.max(1, Math.round(y) - H + 24); while (n < y && !(n < h && floor[n * w + u] && of[n * w + u] !== mine && !floor[(n - 1) * w + u])) n++; return n; };      // the foot of the northern wall it would stand before
    const at = (x: number, y: number): number => { const u = Math.max(0, Math.min(w - 1, Math.round(x))); return next(u, y) < y - 2 ? Math.min(...[-12, -6, 0, 6, 12].map(k => next(Math.max(0, Math.min(w - 1, u + k)), y))) - 8 : Infinity; };
    if (!boxes) b.faces = b.faces.flatMap((f): Face[] => {
        if (!/^(wall|rim)-/.test(f.id)) return [f];
        mine = owners.get(loop(f)) ?? 0;
        const c = f.corners as Corner[], n = c.map(([x, y]) => at(x, y)), cuts = c.map(([, y], k) => n[k] < y - 2); if (!cuts.some(Boolean)) return [f];
        const N = Math.min(...n), xs = c.map(p => p[0]), ys = c.map(p => p[1]), lower = (z: number, y: number): number => z > 0.5 ? Math.max(1, z - y + N) : z;
        /* A southern wall moves as a whole; a side wall ends there. Each corner by itself made a fan of it. */
        if (Math.max(...xs) - Math.min(...xs) >= Math.max(...ys) - Math.min(...ys)) return [{ ...f, corners: c.map(([x, y, z]): Corner => y > N ? [x, N, lower(z, y)] : [x, y, z]) as Face['corners'] }];
        if (Math.min(...ys) >= N) return [];
        const north = c.find(p => p[1] === Math.min(...ys))!, south = c.find(p => p[1] === Math.max(...ys))!, X = north[0] + (south[0] - north[0]) * (N - north[1]) / (south[1] - north[1]);
        return [{ ...f, corners: c.map(([x, y, z]): Corner => y > N ? [X, N, z] : [x, y, z]) as Face['corners'] }];
    });
    /* The southern wall of the room north of a passage stands on its vault, not in the way. */
    for (const { x0, x1, foot: F } of plan.doors) for (const f of b.faces) if (/^wall-/.test(f.id) && f.corners.some(c => c[0] > x0 + 1 && c[0] < x1 - 1) && f.corners.every(c => c[1] < F - 4 && c[1] > F - H)) f.corners = f.corners.map(([x, y, z]): Corner => [x, y, Math.max(z, H - 24)]) as Face['corners'];
    if (leave.length) {
        const inside = (x: number, y: number): boolean => leave.some(([a, t, lw, lh]) => x > a && y > t && x < a + lw && y < t + lh);
        b.faces = b.faces.filter(f => { const n = f.corners.length, x = f.corners.reduce((q, c) => q + c[0], 0) / n, y = f.corners.reduce((q, c) => q + c[1], 0) / n, z = f.corners.reduce((q, c) => q + c[2], 0) / n; return !inside(x, y) && !inside(x, y - z); });
        b.gone = b.gone.flatMap((g): Gone[] => without(g.at as Rect, leave).map(at => ({ ...g, at })));
        /* Stairs and the landing at their head stay one piece: half of them by another rule was a step of 31 under whoever came up (0x0E). */
        b.shapes = b.shapes.flatMap((q): Shape[] => /^(flight|landing)-/.test(q.id) ? [q] : q.kind === 'floor' ? without(q.at as Rect, leave).map((at, n) => ({ ...q, at, id: n ? `${q.id}-${n}` : q.id } as Shape)) : inside((q.at as Rect)[0] + 1, (q.at as Rect)[1] + 1) ? [] : [q]);
    }
    if (boxes) for (const { object, state, at: [x, y, bw, bh] } of emptied(d, room, plan)) for (let u = x; u < x + bw; u += S) {
        /* An open chest takes the back layer's cells behind it away: wall and paving go on there. */
        let F = y; while (F < y + bh && !floor[F * w + u + 8]) F++;
        const only = { fit: 'stretch' as const, ...BONE, when: [object, state] as [number, number] };
        if (F > y) b.faces.push({ id: `behind-${u}-${y}-wall`, corners: [[u, F - 0.5, F - y], [u + S, F - 0.5, F - y], [u + S, F - 0.5, 0], [u, F - 0.5, 0]], paint: [paint.rect[0], paint.rect[1], S, Math.min(paint.rect[3], F - y)], layers: paint.layers, ...only });
        if (F < y + bh) b.faces.push({ id: `behind-${u}-${y}-floor`, corners: [[u, F - 0.5, -0.5], [u + S, F - 0.5, -0.5], [u + S, y + bh, -0.5], [u, y + bh, -0.5]], paint: [paving![0], paving![1], S, S], layers: '2', ...only });
    }
    if (boxes) {
        /* Where a hole was cut into the floor and nothing was laid into it, the paving goes on. */
        const laid = new Uint8Array(w * h);
        for (const f of b.faces) { const xs = f.corners.map(c => c[0]), ys = f.corners.map(c => c[1]); if (f.corners.every(c => c[2] <= 0.6)) for (let y = Math.max(0, Math.floor(Math.min(...ys))); y < Math.min(h, Math.max(...ys)); y++) laid.fill(1, y * w + Math.max(0, Math.floor(Math.min(...xs))), y * w + Math.min(w, Math.ceil(Math.max(...xs)))); }
        for (const g of b.gone.filter(g => (g as { hole?: boolean }).hole)) { const [x, y, gw, gh] = g.at as Rect; for (let v = y; v < y + gh; v += S) for (let u = x; u < x + gw; u += S) { const i = (v + S / 2) * w + u + S / 2; if (!(floor[i] || floor[i - S * w] || floor[i - 2 * S * w]) || laid[i] || onSteps(u + 1, v + 1)) continue; b.log.push(`paved ${u},${v}`); b.faces.push({ id: `paved-${u}-${v}`, corners: [[u, v, 0], [u + S, v, 0], [u + S, v + S, 0], [u, v + S, 0]], paint: [paving![0], paving![1], S, S], fit: 'stretch', layers: '2', ...BONE }); } }
        b.gone = joined(b.gone);
    }
    console.log(`${text}: ${b.faces.length} faces, ${b.gone.length} gone, ${plan.pillars.length} pillars ${JSON.stringify(plan.pillars.map(p => [...p.at, p.head]))}; ${b.log.slice(0, 6).join(' | ')}; open: ${b.ends.join(' ')}`);
    return { room: text, partly: true, notes: ['Made by gen.mts beside it out of tools/renderer/rooms/castle.mts.'], clean: [...b.clean, ...(also.clean ?? [])], gone: b.gone, shapes: b.shapes, faces: b.faces };
}

/** Where a state of an object empties the back layer under a chest: in boxes of cells. */
function emptied(d: Decoder, room: Room, plan: { cell(layer: 1 | 2, cx: number, cy: number): string }): { object: number; state: number; at: Rect }[] {
    const m = (d as any).maps, dec = m.decodeRoom((d as any).rom, room.id), plain = m.applyObjectStates((d as any).rom, dec, {}).layer2VramWords as number[][], out: { object: number; state: number; at: Rect }[] = [];
    for (let object = 0; object < 64; object++) {
        let now: number[][]; try { now = m.applyObjectStates((d as any).rom, dec, { [object]: 1 }).layer2VramWords; } catch { continue; }
        let x0 = 1e9, y0 = 1e9, x1 = -1, y1 = -1; now.forEach((r, y) => r.forEach((v, x) => { if (v !== plain[y][x]) x0 = Math.min(x0, x), y0 = Math.min(y0, y), x1 = Math.max(x1, x + 1), y1 = Math.max(y1, y + 1); }));
        if (x1 < 0 || (x1 - x0) * (y1 - y0) > 16) continue; let chest = false; for (let y = y0; y <= y1; y++) for (let x = x0; x < x1; x++) chest ||= /chest/.test(plan.cell(1, x, y)); if (!chest) continue;
        const open = loadRoom(d, room.id, { [object]: 1 }).bg2, i = ((y1 * S - 4) * room.w + x0 * S + 8) * 4; if (!open.data[i + 3]) out.push({ object, state: 1, at: [x0 * S, y0 * S, (x1 - x0) * S, (y1 - y0) * S] });
    }
    return out;
}

/** What is left of a rectangle when others are cut out of it. */
function without(at: Rect, holes: Rect[]): Rect[] {
    let left = [at];
    for (const [a, t, w, h] of holes) left = left.flatMap(([x, y, lw, lh]): Rect[] => {
        const x0 = Math.max(x, a), y0 = Math.max(y, t), x1 = Math.min(x + lw, a + w), y1 = Math.min(y + lh, t + h);
        return x0 >= x1 || y0 >= y1 ? [[x, y, lw, lh]] : ([[x, y, lw, y0 - y], [x, y1, lw, y + lh - y1], [x, y0, x0 - x, y1 - y0], [x1, y0, x + lw - x1, y1 - y0]] as Rect[]).filter(r => r[2] > 0 && r[3] > 0);
    });
    return left;
}

/** A bundle of shafts: as wide as drawn, as deep as its black head is high in the drawing, its three other sides in the front's own paint. */
function pillar({ at: [x, y, w, h], foot, head }: Pillar, black: Rect, faces: Face[], gone: Gone[]): void {
    const deep = Math.max(12, Math.min(head, w)), tall = h - deep, cut = Math.min(w / 4, 8), N = foot - deep, id = `pillar-${x}-${y}`, W = { layers: '1' as const, part: 'widget' as const };
    /* Eight corners, from the western one along the front: the drawing lies over the three pieces one sees. */
    const ring: Point[] = [[x, N + cut], [x, foot - cut], [x + cut, foot], [x + w - cut, foot], [x + w, foot - cut], [x + w, N + cut], [x + w - cut, N], [x + cut, N]];
    const put = (k: number, paint?: Rect): void => { const p = ring[k], q = ring[(k + 1) % 8]; faces.push({ id: `${id}-${k}`, corners: [[...p, tall], [...q, tall], [...q, 0], [...p, 0]] as [Corner, Corner, Corner, Corner], ...(paint ? { paint, fit: 'stretch' as const } : {}), casts: 'solid', ...W }); };
    const row = foot - tall, front: Rect = [x + cut, row, w - 2 * cut, tall];
    put(1, [x, row, cut, tall]), put(2, front), put(3, [x + w - cut, row, cut, tall]), put(0, front), put(4, front), put(5, front), put(6, front), put(7, front);
    for (const [k, q] of [[0, [0, 1, 2, 7]], [1, [7, 2, 3, 6]], [2, [6, 3, 4, 5]]] as [number, number[]][]) { const [a, b, c, e] = q.map(i => [...ring[i], tall] as Corner); faces.push({ id: `${id}-top-${k}`, corners: [e, c, b, a], paint: black, fit: 'stretch', casts: 'solid', layers: '1', part: 'widget' }); }
    gone.push({ layers: '1', at: [x, y, w, h] });
}
