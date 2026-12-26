// Cliffs read off the paint (docs/renderer/faces.md, "Cliffs"): which dot of a rocky room is ground, top or cliff. A program of a room says how high each patch lies.
import type { Decoder } from '../decoder.mts';
import type { Room } from './room.mts';
import type { Corner, Face, Rect, Shape } from './shape.mts';
import { loadRoom } from './room.mts';

export const GROUND = 0, TOP = 1, CLIFF = 2;
/** `on`, only where a room says its rock itself: bit 1 rock, 2 seen on BG2, 4 something else lies on BG1 there (thorns, claws). */
export type Kinds = { r: Room; w: number; h: number; is: Uint8Array; on?: Uint8Array };
/** `ground`: how much redder than blue the ground's paint is than the rock's; `light`: from which mean green a rock is a top; `few`, `ridge`: dots a patch, and a lit strip across a cliff, must have to count; `things`: where BG1 shows something that stands there, so only BG2 is read. */
export type Reading = { ground: number; light: number; reach?: number; few?: number; ridge?: number; things?: Rect[]; rock?: (r: Room) => Uint8Array };

const boxes = (w: number, h: number, of: (i: number) => number): Float64Array => {
    const s = new Float64Array((w + 1) * (h + 1));
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { const a = (y + 1) * (w + 1) + x + 1; s[a] = of(y * w + x) + s[a - 1] + s[a - w - 1] - s[a - w - 2]; }
    return s;
};

/** Patches of the same kind: the number of each dot's patch, and of every patch its size, its first dot and what it borders on (kind: length). */
export type Patch = { size: number; first: number; kind: number; beside: Record<number, number>; edge: boolean };
export function patches(is: Uint8Array, w: number, h: number, fence?: Uint8Array): { of: Int32Array; list: Patch[] } {
    const of = new Int32Array(w * h).fill(-1), list: Patch[] = [], todo = new Int32Array(w * h);
    for (let start = 0; start < w * h; start++) {
        if (of[start] >= 0) continue;
        const p: Patch = { size: 0, first: start, kind: is[start], beside: {}, edge: false }, id = list.push(p) - 1;
        let end = 1;
        todo[0] = start, of[start] = id;
        for (let k = 0; k < end; k++) {
            const i = todo[k], x = i % w;
            p.size++;
            for (const o of [x ? i - 1 : -1, x + 1 < w ? i + 1 : -1, i - w, i + w < w * h ? i + w : -1]) {
                if (o < 0) { p.edge = true; continue; }
                if (is[o] !== p.kind) { p.beside[is[o]] = (p.beside[is[o]] ?? 0) + 1; continue; }
                if (of[o] < 0 && !(fence && (fence[o] ^ fence[i]))) of[o] = id, todo[end++] = o;
            }
        }
    }
    return { of, list };
}

/** Small patches become what lies round them. */
function clean(is: Uint8Array, w: number, h: number, small: (p: Patch) => boolean): void {
    const { of, list } = patches(is, w, h), into = list.map(p => small(p) ? +(Object.entries(p.beside).sort((a, b) => b[1] - a[1])[0]?.[0] ?? p.kind) : p.kind);
    for (let i = 0; i < w * h; i++) is[i] = into[of[i]];
}

/** How long the row of cliff is that a dot lies in. */
function rows(is: Uint8Array, w: number, h: number, run: Uint16Array): void {
    run.fill(0);
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { const x0 = x; while (x < w && is[y * w + x] === CLIFF) x++; run.fill(x - x0, y * w + x0, y * w + x); }
}
/** A stone at the foot touches the cliff by a few dots: a neck, narrow between two broad ones. It is cut. */
function necks(is: Uint8Array, w: number, h: number): void {
    const run = new Uint16Array(w * h), neck: number[] = [];
    rows(is, w, h, run);
    for (let i = 4 * w; i < (h - 4) * w; i++) {
        const broad = (d: number): boolean => { for (let k = 1; k <= 4; k++) if (run[i + k * d * w] > Math.max(8, run[i] * 2)) return true; return false; };
        if (run[i] && run[i] <= 9 && broad(-1) && broad(1)) neck.push(i);
    }
    for (const i of neck) is[i] = GROUND;
}

export function read(decoder: Decoder, id: number, { ground, light, reach = 4, few = 260, ridge = 26, things = [], rock: said }: Reading): Kinds {
    const r = loadRoom(decoder, id), { w, h } = r, n = w * h, d = r.picture.data.slice(), rock = new Uint8Array(n), is = new Uint8Array(n), mine = said?.(r);
    if (mine) for (let i = 0; i < n; i++) if (mine[i] & 2) for (let k = 0; k < 4; k++) d[i * 4 + k] = r.bg2.data[i * 4 + k];
    for (const [x, y, wide, tall] of things) for (let v = y; v < y + tall; v++) for (let u = x; u < x + wide; u++) for (let k = 0; k < 4; k++) d[(v * w + u) * 4 + k] = r.bg2.data[(v * w + u) * 4 + k];
    const hue = (i: number): boolean => mine ? (mine[i] & 1) > 0 : d[i * 4] - d[i * 4 + 2] < ground;
    for (let i = 0; i < n; i++) rock[i] = +hue(i);
    clean(rock, w, h, p => p.size < few);
    const plain = (i: number): number => rock[i] && hue(i) ? 1 : 0;
    const sum = boxes(w, h, i => plain(i) * d[i * 4 + 1]), all = boxes(w, h, plain);
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
        const x0 = Math.max(0, x - reach), x1 = Math.min(w, x + reach + 1), y0 = Math.max(0, y - reach) * (w + 1), y1 = Math.min(h, y + reach + 1) * (w + 1);
        const box = (s: Float64Array): number => s[y1 + x1] - s[y0 + x1] - s[y1 + x0] + s[y0 + x0];
        is[y * w + x] = !rock[y * w + x] ? GROUND : box(sum) >= light * Math.max(1, box(all)) ? TOP : CLIFF;
    }
    // A lit ridge of a cliff is as light as a top: narrow, with cliff on both sides.
    for (let y = 0; y < h; y++) for (let x = 1; x < w; x++) {
        const row = y * w;
        if (is[row + x] !== TOP || is[row + x - 1] !== CLIFF) continue;
        let end = x;
        while (end < w && is[row + end] === TOP) end++;
        if (end < w && end - x < ridge && is[row + end] === CLIFF) is.fill(CLIFF, row + x, row + end);
        x = end;
    }
    for (let k = 0; k < 2; k++) clean(is, w, h, p => p.size < few);
    necks(is, w, h);
    return { r, w, h, is, on: mine };
}

/** Stones at a cliff's foot that touch it sideways were raised with it and stood there as shards. A room names one cell of each such drawing: wherever its tile lies, it is ground. */
export function loose({ r, w, is }: Kinds, cells: [number, number][]): void {
    const key = (c: number): string => `${r.key1[c]},${r.key2[c]}`, named = new Set(cells.map(([x, y]) => key((y >> 4) * r.cw + (x >> 4))));
    for (let i = 0; i < is.length; i++) { const c = (i / w >> 4) * r.cw + (i % w >> 4); if ((is[i] === CLIFF || (is[i] === TOP && r.key1[c] < 0)) && named.has(key(c))) is[i] = GROUND; }
}

/** A cliff as its columns run on side by side: from x0, the row where each column begins and the row after its last. */
type Strand = { x0: number; a: number[]; b: number[] };
/** `speck`: a run of fewer than 4 dots joins the next one if no more than so many dots lie between, and the foot may jump by a cell: moss hides it there. */
function strands(of: Int32Array, id: number, w: number, h: number, first: number, speck = 0): Strand[] {
    const done: Strand[] = [];
    let open: Strand[] = [];
    for (let x = 0; x < w; x++) {
        const here: [number, number][] = [];
        for (let y = first; y < h; y++) {
            if (of[y * w + x] !== id) continue;
            let end = y;
            while (end < h && of[end * w + x] === id) end++;
            const last = here[here.length - 1];
            if (last && (y - last[1] < 3 || (y - last[1] <= speck && Math.min(end - y, last[1] - last[0]) < 4))) last[1] = end; else here.push([y, end]);
            y = end;
        }
        const next: Strand[] = [], meets = (s: Strand, [a, b]: [number, number]): boolean => a < s.b[s.b.length - 1] && b > s.a[s.a.length - 1];
        for (const v of here) {
            const from = open.filter(s => meets(s, v)), only = from.length === 1 && here.filter(o => meets(from[0], o)).length === 1;
            if (only && Math.abs(from[0].a[from[0].a.length - 1] - v[0]) <= 10 && Math.abs(from[0].b[from[0].b.length - 1] - v[1]) <= (speck ? 18 : 10)) from[0].a.push(v[0]), from[0].b.push(v[1]), next.push(from[0]); else next.push({ x0: x, a: [v[0]], b: [v[1]] });
        }
        done.push(...open.filter(s => !next.includes(s)));
        open = next;
    }
    return [...done, ...open];
}

/** Where to cut a strand so that all its edges are straight between the cuts, each to its own number of dots. */
function cuts(rows: number[][], most: number[], long: number): number[] {
    const n = rows[0].length - 1, keep = new Set([0, n]), todo: [number, number][] = [[0, n]];
    while (todo.length) {
        const [a, b] = todo.pop()!;
        let far = -1, worst = 1;
        for (let i = a + 1; i < b; i++) rows.forEach((r, k) => { const d = Math.abs(r[i] - r[a] - (r[b] - r[a]) * (i - a) / (b - a)) / most[k]; if (d > worst) worst = d, far = i; });
        if (far < 0 && b - a > long) far = a + b >> 1;
        if (far > 0) keep.add(far), todo.push([a, far], [far, b]);
    }
    return [...keep].sort((a, b) => a - b);
}
/** The edges between two columns (or rows) of dots, from the numbers of the columns. */
const edges = (v: number[]): number[] => Array.from({ length: v.length + 1 }, (_, i) => i === 0 ? v[0] : i === v.length ? v[i - 1] : (v[i - 1] + v[i]) / 2);
const calm = (v: number[], reach: number): number[] => v.map((_, i) => { const part = v.slice(Math.max(0, i - reach), i + reach + 1).sort((a, b) => a - b); return part[part.length >> 1]; });

/** An edge of a top without a painted cliff, followed row by row (its west and east) or column by column (its north). */
type Edge = { from: number; at: number[]; high: number; low: number; east: boolean };
function rims(z: Float32Array, w: number, h: number, along: 'rows' | 'columns', tops?: Uint8Array): Edge[] {
    const [n, m] = along === 'rows' ? [h, w] : [w, h], at = (i: number, k: number): number => along === 'rows' ? z[i * w + k] : z[k * w + i], done: Edge[] = [];
    let open: Edge[] = [];
    for (let i = 0; i < n; i++) {
        const next: Edge[] = [];
        for (let k = 1; k < m; k++) {
            const a = at(i, k - 1), b = at(i, k);
            if (!(Math.abs(a - b) >= 8)) continue;                     // also where one of them is a cliff
            const east = a > b;                                         // the top ends here; else it begins
            if (tops) { const c = east ? k - 1 : k; if (tops[along === 'rows' ? i * w + c : c * w + i] !== TOP) continue; }      // moss that rises beside a rock is none
            if (along === 'columns' && east) continue;                  // a southern edge has a cliff
            const high = Math.max(a, b), low = Math.min(a, b), same = open.find(e => e.east === east && e.high === high && e.low === low && Math.abs(e.at[e.at.length - 1] - k) <= 4 && !next.includes(e));
            if (same) same.at.push(k), next.push(same); else next.push({ from: i, at: [k], high, low, east });
        }
        done.push(...open.filter(e => !next.includes(e)));
        open = next;
    }
    return [...done, ...open].filter(e => e.at.length > 3);
}

/** The outline of a cliff is ragged: every few rows a dot or three of the ground lie between two ledges. Such a notch belongs to the rock. Returns the filled dots. */
function close(is: Uint8Array, w: number, h: number, tall = 16, deep = 5): Uint8Array {
    const filled = new Uint8Array(w * h), run = new Uint16Array(w * h);
    rows(is, w, h, run);
    for (let x = 0; x < w; x++) for (let y = 1, last = -99; y < h; y++) {
        const i = y * w + x;
        if (is[i] !== CLIFF) { if (is[i] === TOP) last = -99; continue; }
        const beside = (v: number): boolean => { for (let d = 1; d <= deep; d++) if ((x - d >= 0 && run[v * w + x - d] >= 10) || (x + d < w && run[v * w + x + d] >= 10)) return true; return false; };
        if (y - last > 1 && y - last <= tall && Array.from({ length: y - last - 1 }, (_, k) => last + 1 + k).every(beside)) for (let v = last + 1; v < y; v++) filled[v * w + x] = 1;
        last = y;
    }
    for (let i = 0; i < w * h; i++) if (filled[i]) is[i] = CLIFF;
    return filled;
}

/** The levels are said by hand, with outlines that never follow a cliff to the dot. A sliver of one level beside a cliff takes the level of the ground it touches most. */
function settle(z: Float32Array, w: number, h: number, tops?: Uint8Array, small = 420): void {
    const seen = new Uint8Array(w * h), todo = new Int32Array(w * h);
    for (let start = 0; start < w * h; start++) {
        if (seen[start] || Number.isNaN(z[start]) || (tops && tops[start] !== TOP)) continue;
        const beside = new Map<number, number>();
        let end = 1;
        todo[0] = start, seen[start] = 1;
        for (let k = 0; k < end; k++) for (const o of [todo[k] - 1, todo[k] + 1, todo[k] - w, todo[k] + w]) {
            if (o < 0 || o >= w * h || Number.isNaN(z[o])) continue;
            if (z[o] !== z[start]) beside.set(z[o], (beside.get(z[o]) ?? 0) + 1); else if (!seen[o]) seen[o] = 1, todo[end++] = o;
        }
        const [to, edge] = [...beside].sort((a, b) => b[1] - a[1])[0] ?? [0, 0];
        if (end < small && edge > 2) for (let k = 0; k < end; k++) z[todo[k]] = to;
    }
}

/** A top may end to the west, the east or the north without a painted cliff, never to the south: there an outline said by hand has left the cliff it was meant to run through, and a strip of the ground below it rises. */
function open(z: Float32Array, w: number, h: number): string[] {
    const done: { x: number; ys: number[]; step: string }[] = [];
    let going: typeof done = [];
    for (let x = 0; x < w; x++) {
        const next: typeof done = [];
        for (let y = 1; y < h; y++) {
            const a = z[(y - 1) * w + x], b = z[y * w + x], step = `${a} above ${b}`;
            if (!(a >= b + 8)) continue;
            const same = going.find(e => e.step === step && Math.abs(e.ys[e.ys.length - 1] - y) <= 4 && !next.includes(e));
            if (same) same.ys.push(y), next.push(same); else next.push({ x, ys: [y], step });
        }
        done.push(...going.filter(e => !next.includes(e)));
        going = next;
    }
    return [...done, ...going].filter(e => e.ys.length > 5).map(e => `${e.step} from ${e.x},${e.ys[0]} to ${e.x + e.ys.length},${e.ys[e.ys.length - 1]}`);
}

export type Terraces = { odd: string[]; faces: Face[]; gone: { layers: '12' | '2'; poly: [number, number][] }[]; shapes: Shape[]; clean: { to: Rect; from: [number, number]; under?: true; behind?: true }[] };
/** `apart`: the upper layer scrolls on its own (a roof of leaves), so there is one sheet only and all rock lies on it. `sliver`: a patch of one level with fewer dots takes the level beside it; small for a slope, which is nothing but narrow strips. `seam`: where a room says that one cliff ends and the next begins (`of` differs), and how high they meet. `level`: how high the ground or top of each dot lies (a cliff's dots do not count). `floors`: for a level, cells of plain ground to go on under what a face took. `side`: a piece of cliff for the sides nobody painted. */
export function terraces({ r, w, h, is: paint, on: said }: Kinds, level: (x: number, y: number) => number, floors: (z: number, x: number, y: number) => [number, number][], side: Rect, { rim = 2, foot = 4, lip = 10, small = 200, name = 'cliff', things = [] as Rect[], arches = [] as { at: Rect; h: number }[], rest = false, moss = false, apart = false, sliver = 420, seam = undefined as { of: Uint8Array; h: number } | undefined } = {}): Terraces {
    const is = paint.slice(), ragged = close(is, w, h), { of, list } = patches(is, w, h, seam?.of), z = new Float32Array(w * h), faces: Face[] = [], low = new Float32Array(w * h).fill(NaN), high_ = new Float32Array(w * h).fill(NaN), gone: Terraces['gone'] = [], taken = new Uint8Array(w * h);
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) z[y * w + x] = is[y * w + x] === CLIFF ? NaN : level(x, y);
    settle(z, w, h, moss ? is : undefined, sliver);
    const odd = moss ? [] : open(z, w, h);
    const near = (x: number, y: number, dy: number): number => { for (let k = 0; k < 6; k++) { const v = y + k * dy; if (v < 0 || v >= h) break; if (!Number.isNaN(z[v * w + x])) return z[v * w + x]; } return NaN; };
    // One cliff right above another: the upper one stands, and the lower one ends, as high as the room says.
    const met = (x: number, y: number, dy: number): number => { const v = near(x, y, dy); return seam && Number.isNaN(v) && y >= 0 && y < h && is[y * w + x] === CLIFF ? seam.h : v; };
    const take = (x: number, y: number, under: number): void => { if (x < 0 || y < 0 || x >= w || y >= h) return; taken[y * w + x] = 1; if (Number.isNaN(low[y * w + x])) low[y * w + x] = under; };
    list.forEach((p, id) => {
        if (p.kind !== CLIFF || p.size < small) return;
        const all = strands(of, id, w, h, p.first / w | 0, moss ? 8 : 0), most = Math.max(...all.flatMap(s => s.a.map((a, i) => near(s.x0 + i, a - 1, -1))).filter(v => !Number.isNaN(v)), 0);
        // Its foot is hidden where the next rock's top begins right below it: there it goes on down to the lowest ground the cliff touches (`deepest`).
        const deepest = Math.min(...all.flatMap(s => s.b.map((b, i) => near(s.x0 + i, b, 1))).filter(v => !Number.isNaN(v)), most);
        const hangs = all.some(s => s.a.some((a, i) => a > 0 && is[(a - 1) * w + s.x0 + i] === TOP));
        const ends: { x: number; east: boolean; a: number; b: number; t: number; f: number }[] = [];
        all.forEach((s, k) => {
            const n = s.a.length, up: number[] = [], down: number[] = [], cleft: boolean[] = [];
            // The outline that says the levels cuts off a dot or three at the cliff's side: there the same ground lies above and below. Such a column hangs from what its neighbour hangs from.
            const over = s.a.map((a, i) => met(s.x0 + i, a - 1, -1)), beneath_ = s.b.map((b, i) => met(s.x0 + i, b, 1)), even = over.map((v, i) => !moss && v < most && v === beneath_[i]);
            for (const dir of [1, -1]) { const at = (i: number): number => dir > 0 ? i : n - 1 - i; let i = 0; while (i < n && even[at(i)]) i++; if (i && i < 6 && i < n) for (let q = 0; q < i; q++) over[at(q)] = over[at(i)]; }
            for (let i = 0; i < n; i++) {
                const x = s.x0 + i, tall = s.b[i] - s.a[i], above = over[i], below = beneath_[i], under = Number.isNaN(below) ? 0 : below;
                // Under a top it hangs from it. A stone, a patch without any top above it, stands on the ground there. Without either (the side of a rock) it stands on the ground below.
                const stone = !hangs && !Number.isNaN(above) && above <= under, rimmed = !stone && !Number.isNaN(above) && (above > under || above === most || is[(s.a[i] - 1) * w + x] === TOP);
                const top = stone ? above + tall : rimmed ? above : Math.min(most, under + tall), stands = stone ? above : under < top ? Math.max(under, top - tall * 2.4) : !moss && deepest < top ? Math.max(deepest, top - tall) : top - tall;
                const hidden = !moss && !stone && under >= top && stands > deepest && s.b[i] < h && is[s.b[i] * w + x] === TOP;
                up.push(top), down.push(stands), cleft.push(hidden);
                for (let y = s.a[i]; y < s.b[i]; y++) high_[y * w + x] = top - (top - stands) * (y - s.a[i]) / tall, take(x, y, hidden ? deepest : under < top ? under : Math.max(0, Math.min(under, stands)));
            }
            const a = edges(s.a), b = edges(s.b), t = edges(calm(up, 3)), f = edges(calm(down, moss ? 8 : 3)), at = cuts([a, b, t, f], [rim, foot, 2, 6], 40);
            // The ragged columns at both ends show the whole rock beside them.
            const torn = (i: number): boolean => { for (let y = s.a[i]; y < s.b[i]; y++) if (ragged[y * w + s.x0 + i]) return true; return false; }, bad = [0, 0];
            while (bad[0] < 6 && bad[0] < n / 3 && torn(bad[0])) bad[0]++;
            while (bad[1] < 6 && bad[1] < n / 3 && torn(n - 1 - bad[1])) bad[1]++;
            // A few ragged columns at the outline: the rock begins beside them.
            const goes = (east: boolean): boolean => all.some(o => (east ? o.x0 === s.x0 + n : o.x0 + o.a.length === s.x0) && Math.min(o.b[east ? 0 : o.b.length - 1], s.b[east ? n - 1 : 0]) - Math.max(o.a[east ? 0 : o.a.length - 1], s.a[east ? n - 1 : 0]) > 8);
            if (n <= 5 && !(goes(true) && goes(false)) && Array.from({ length: n }, (_, i) => torn(i)).some(Boolean)) { gone.push({ layers: '12', poly: [[s.x0, Math.min(...s.a)], [s.x0 + n, Math.min(...s.a)], [s.x0 + n, Math.max(...s.b)], [s.x0, Math.max(...s.b)]] }); return; }
            for (const c of [bad[0], n - bad[1]]) if (!at.includes(c)) at.push(c);
            at.sort((p, q) => p - q);
            ends.push({ x: s.x0, east: false, a: a[0], b: b[0], t: t[0], f: f[0] }, { x: s.x0 + n, east: true, a: a[n], b: b[n], t: t[n], f: f[n] });
            for (let q = 0; q + 1 < at.length; q++) {
                const pair = [at[q], at[q + 1]], xs = pair.map(e => s.x0 + e), high = pair.map((e, m): Corner => [xs[m], a[e] + t[e], t[e]]), feet = pair.map((e, m): Corner => [xs[m], b[e] + f[e], f[e]]);
                const shift = pair[1] <= bad[0] ? bad[0] : pair[0] >= n - bad[1] ? -bad[1] : 0;
                faces.push({ id: `${name}-${id}-${k}-${q}`, corners: [high[0], high[1], feet[1], feet[0]], ...(shift ? { moved: [shift, 0] } : { takes: true }) } as Face);
                if (cleft.slice(pair[0], pair[1]).every(Boolean)) {
                    // Only as far down as the rock before it hides it: a rock that leans is painted low.
                    let to = deepest;
                    for (let i = pair[0]; i < pair[1]; i++) { let y = s.b[i]; while (y < h && is[y * w + s.x0 + i] !== GROUND) y++; if (y < h) to = Math.max(to, s.b[i] + down[i] - y + 2); }
                    if (to < Math.min(feet[0][2], feet[1][2]) - 1) faces.push({ id: `${name}-${id}-${k}-${q}-cleft`, corners: [feet[0], feet[1], [feet[1][0], feet[1][1], to], [feet[0][0], feet[0][1], to]], paint: side } as Face);
                }
                if (shift) gone.push({ layers: '12', poly: [[xs[0], a[pair[0]]], [xs[1], a[pair[1]]], [xs[1], b[pair[1]]], [xs[0], b[pair[0]]]].map(p => p.map(Math.round) as [number, number]) });
                if (!pair.every(e => t[e] === t[pair[0]] && near(s.x0 + Math.min(e, n - 1), Math.floor(a[e]) - 1, -1) === t[e] && !(moss && is[Math.max(0, Math.floor(a[e]) - 2) * w + s.x0 + Math.min(e, n - 1)] !== TOP))) continue;
                faces.push({ id: `${name}-${id}-${k}-${q}-lip`, corners: [[xs[0], high[0][1] - lip, t[pair[0]]], [xs[1], high[1][1] - lip, t[pair[0]]], high[1], high[0]], casts: 'solid' });
                gone.push({ layers: '12', poly: [[xs[0], high[0][1] - t[pair[0]] - lip + 1], [xs[1], high[1][1] - t[pair[1]] - lip + 1], [xs[1], a[pair[1]]], [xs[0], a[pair[0]]]].map(p => p.map(Math.round) as [number, number]) });
                for (let e = pair[0]; e < pair[1]; e++) for (let y = Math.floor(a[e] - lip); y < a[e]; y++) take(s.x0 + e, y, low[s.a[e] * w + s.x0 + e]);
            }
        });
        // Two strands side by side at different depths: what joins them, over the rows both have.
        for (const p1 of ends) for (const p2 of ends) if (p1.east && !p2.east && p1.x === p2.x) {
            const rows = [Math.max(p1.a, p2.a), Math.min(p1.b, p2.b)], on = (e: typeof p1, y: number): Corner => { const v = e.t + (e.f - e.t) * (y - e.a) / Math.max(1, e.b - e.a); return [e.x, y + v, v]; };
            if (rows[1] - rows[0] < 4) continue;
            const c: Corner[] = [on(p1, rows[0]), on(p2, rows[0]), on(p2, rows[1]), on(p1, rows[1])], deep = Math.max(Math.abs(c[0][1] - c[1][1]), Math.abs(c[2][1] - c[3][1]));
            if (deep > 1 && deep < 80) faces.push({ id: `${name}-${id}-joint-${p1.x}-${rows[0]}`, corners: c, ...(deep > (moss ? 16 : 3) ? { paint: side } : {}) } as Face);
        }
    });
    // Beside a notch the top ends sideways at a cliff that lies deeper there: the notch's inner side, or one looked in under the top. In every row it reaches from the top's edge
    // to the cliff's own surface; down to the ground it stood out below rocks that lean.
    if (!moss) {
        type Side = { from: number; at: number[]; deep: number[]; t: number; east: boolean };
        const sides: Side[] = [];
        let going: Side[] = [];
        for (let y = 0; y < h; y++) {
            const next: Side[] = [];
            for (let x = 1; x < w; x++) for (const east of [true, false]) {
                const [i, j] = east ? [y * w + x - 1, y * w + x] : [y * w + x, y * w + x - 1];         // the top's dot, the cliff's
                if (is[i] !== TOP || is[j] !== CLIFF || Number.isNaN(high_[j])) continue;
                // A stray column at the cliff's outline hangs from a dot of its own: the ones behind it count too.
                const deep = [0, 1, 2].map(d => j + (east ? d : -d)).reduce((m, q) => is[q] === CLIFF && high_[q] < m ? high_[q] : m, 1e9);
                if (!(z[i] - deep > 6)) continue;
                const same = going.find(e => e.east === east && e.t === z[i] && Math.abs(e.at[e.at.length - 1] - x) <= 4 && !next.includes(e));
                if (same) { while (same.from + same.at.length < y) same.at.push(x), same.deep.push(deep); same.at.push(x), same.deep.push(deep), next.push(same); } else next.push({ from: y, at: [x], deep: [deep], t: z[i], east });
            }
            const waits = going.filter(e => !next.includes(e) && y - e.from - e.at.length < 3);
            sides.push(...going.filter(e => !next.includes(e) && !waits.includes(e)));
            going = [...next, ...waits];
        }
        [...sides, ...going].filter(e => e.at.length > 6).forEach((e, k) => {
            const v = edges(calm(e.at, 2)), d = edges(calm(e.deep, 2)), at = cuts([v, d], [rim, 3], 48), c = (n: number, up: number): Corner => [v[n], e.from + n + up, up];
            for (let q = 0; q + 1 < at.length; q++) { const [n_, s_] = [at[q], at[q + 1]]; faces.push({ id: `${name}-notch-${k}-${q}`, corners: e.east ? [c(s_, e.t), c(n_, e.t), c(n_, d[n_]), c(s_, d[s_])] : [c(n_, e.t), c(s_, e.t), c(s_, d[s_]), c(n_, d[n_])], paint: side } as Face); }
        });
    }
    for (const along of ['rows', 'columns'] as const) rims(z, w, h, along, moss ? is : undefined).forEach((e, k) => {
        const v = edges(calm(e.at, 2)), at = cuts([v], [rim], 48), rows = along === 'rows';
        // Where the cliff at its southern end is painted lower than the top is high, the rock leans back: its side does too, or it would hang below its foot. A piece of top may lie between the two.
        let lean = 0;
        if (rows) for (const x of [2, 5].map(d => e.at[e.at.length - 1] + (e.east ? -d : d))) if (x >= 0 && x < w) {
            let y = e.from + e.at.length - 1;
            while (y < h && (y < e.from + e.at.length + 5 || (!moss && y < e.from + e.at.length + e.high - e.low && is[y * w + x] === TOP)) && is[y * w + x] !== CLIFF) y++;
            if (y >= h || is[y * w + x] !== CLIFF) continue;
            while (y < h && is[y * w + x] === CLIFF) y++;
            lean = Math.max(lean, Math.min((e.high - e.low) * 0.7, e.from + e.at.length + e.high - e.low - y));
        }
        const spot = (i: number, k_: number, up: number): Corner => rows ? [k_, i + up, up] : [i, k_ + up, up];
        for (let q = 0; q + 1 < at.length; q++) {
            const [i, j] = [at[q], at[q + 1]], [a, b] = [e.from + i, e.from + j], into = e.east ? -lip : lip, out = (e.east ? 1 : -1) * (moss ? 1 : 4), id = `${name}-${rows ? 'side' : 'back'}-${k}-${q}`;
            // The rim of the top as drawn. The sheets keep the row of dots at its inner edge, or a slit would show between the two.
            faces.push({ id: `${id}-lip`, corners: [spot(a, v[i], e.high), spot(b, v[j], e.high), spot(b, v[j] + into, e.high), spot(a, v[i] + into, e.high)], casts: 'solid' });
            const inner = into - Math.sign(into), poly = [[a, v[i] + inner], [b, v[j] + inner], [b, v[j] + out], [a, v[i] + out]].map(([m, n_]): [number, number] => (rows ? [n_, m] : [m, n_]).map(Math.round) as [number, number]);
            gone.push({ layers: '12', poly });
            for (let m = i; m < j; m++) for (let d = Math.min(into, out); d < Math.max(into, out); d++) { const p = Math.round(v[m] + d); if (rows) take(p, e.from + m, e.low); else take(e.from + m, p, e.low); }
            const arch = arches.some(({ at: [ax, ay, aw, ah] }) => { const m = (a + b) / 2, k_ = (v[i] + v[j]) / 2; return rows && k_ >= ax && k_ <= ax + aw && m >= ay && m <= ay + ah; }), foot_ = arch ? e.high - 14 : e.low;
            if (rows) { const [n_, s_] = [[a, v[i]], [b, v[j]]], c = (t: number[], up: number): Corner => [t[1], t[0] + e.high - (up === e.low ? lean : 0), up]; faces.push({ id, corners: e.east ? [c(s_, e.high), c(n_, e.high), c(n_, foot_), c(s_, foot_)] : [c(n_, e.high), c(s_, e.high), c(s_, foot_), c(n_, foot_)], paint: side } as Face); }
        }
    });
    // Where thorns or claws lie on BG1 over the rock, the rock's paint is BG2's.
    const beneath = (pts: number[][]): boolean => {
        if (apart) return true;
        if (!said) return false;
        let other = 0, own = 0;
        const [x0, x1, y0, y1] = [0, 1].flatMap(k => [Math.min(...pts.map(q => q[k])), Math.max(...pts.map(q => q[k]))]).map(Math.round);
        for (let y = Math.max(0, y0); y < Math.min(h, y1); y++) for (let x = Math.max(0, x0); x < Math.min(w, x1); x++) { const v = said[y * w + x]; if (v & 4) other++; else if (v & 1 && !(v & 2)) own++; }
        return other > own;
    };
    for (const f of faces) if (!f.paint && beneath(f.corners.map(c => [c[0], c[1] - c[2]]))) f.layers = '2';
    for (const g of gone) if (beneath(g.poly)) g.layers = '2';
    // The net: every node as high as the top it shows, lifted off the ground, which goes on below it.
    const gw = w >> 2, gh = h >> 2, node = new Float32Array(gw * gh), below = new Float32Array(gw * gh), stand = new Float32Array(gw * gh).fill(NaN), clean: Terraces['clean'] = [], shapes: Shape[] = [], full = new Uint8Array(gw * gh), wild = new Uint8Array(gw * gh), said1 = new Float32Array(gw * gh), said2 = new Float32Array(gw * gh);
    for (let ny = 0; ny < gh; ny++) for (let nx = 0; nx < gw; nx++) {
        const count = new Map<number, number>(), n = ny * gw + nx;
        let covered = 0, base = 1e9, open = 0, other = 0, rock = 0, green = 0;
        for (let k = 0; k < 16; k++) {
            const i = (ny * 4 + (k >> 2)) * w + nx * 4 + (k & 3), v = z[i];
            if (said && said[i] & 4) other++;
            if (taken[i] || is[i] !== GROUND) rock++;
            if (is[i] === GROUND) green++;
            if (taken[i]) covered++, base = Math.min(base, low[i]);
            if (!Number.isNaN(v)) count.set(v, (count.get(v) ?? 0) + 1), open += r.open[i];
        }
        const [most, dots] = [...count].sort((a, b) => b[1] - a[1])[0] ?? [0, 0];
        full[n] = +(covered === 16), node[n] = covered === 16 || !dots ? 0 : most, below[n] = covered ? base : 0;
        if (dots > 8 && open > 4) stand[n] = most;
        // It stays on the lower sheet with its rock.
        if (other > 4 && node[n]) below[n] = node[n], node[n] = 0;
        if (moss && !rock) node[n] = 0, below[n] = 0, stand[n] = NaN;      // the general rules' own
        wild[n] = +(moss && green > 8);
        if (rest) said1[n] = +(rock > 0 && other < 5), said2[n] = +(rock > 0);
    }
    // Terraces above terraces: the lower sheet does not go on at the height of the ground but at each top's own. Lower, it dropped as deep as the room is high and its cuts showed as bars; only 2 lower,
    // it left the upper one at every border with higher moss and came out above the leaves.
    for (let n = 0; moss && n < gw * gh; n++) if (node[n] && !below[n]) below[n] = node[n];
    // One node more under what the faces took, so that the last dots of the top beside them do not hang on a slope. Not where moss grows: BG2's rock would come up over its leaves.
    const seen = node.slice();
    // The ground beside a rock goes on a little way under its top. At 0 it fell away there, and the slit beside a notch showed a pit of sand.
    for (let step = 0; !moss && step < 5; step++) { const was = below.slice(); for (let ny = 1; ny + 1 < gh; ny++) for (let nx = 1; nx + 1 < gw; nx++) { const n = ny * gw + nx; if (!was[n] && node[n]) below[n] = Math.max(...[-1, 1, -gw, gw].map(d => was[n + d] < node[n] ? was[n + d] : 0)); } }
    for (let ny = 1; ny + 1 < gh; ny++) for (let nx = 1; nx + 1 < gw; nx++) if (!seen[ny * gw + nx] && full[ny * gw + nx] && !wild[ny * gw + nx])
        for (const d of [-1, 1, -gw, gw, -gw - 1, -gw + 1, gw - 1, gw + 1]) node[ny * gw + nx] = Math.max(node[ny * gw + nx], seen[ny * gw + nx + d]);
    if (apart) node.forEach((v, n) => { if (v) below[n] = v, node[n] = 0; });
    // What stands on the ground (a bush, a gourd) is cut out by a rule of its own, and that one knows the lower sheet only.
    for (const [x, y, tw, th] of things) { const up = level(x + tw / 2, y + th - 4); for (let ny = (y >> 2) - 1; up && ny <= y + th >> 2; ny++) for (let nx = (x >> 2) - 1; nx <= x + tw >> 2; nx++) { const n = ny * gw + nx; below[n] = up; if (nx * 4 >= x && ny * 4 >= y && nx * 4 < x + tw && ny * 4 < y + th) node[n] = 0; } }
    // Under an arch the way goes on, and who walks there walks below it.
    for (const { at: [ax, ay, aw, ah], h: up } of arches) for (let ny = ay >> 2; ny < ay + ah >> 2; ny++) for (let nx = ax >> 2; nx < ax + aw >> 2; nx++) { const n = ny * gw + nx; if (node[n] > up) below[n] = up; if (!Number.isNaN(stand[n])) stand[n] = up; }
    const rects = (values: Float32Array, id: string, skip: (v: number) => boolean, more: Partial<Shape>): void => {
        let open: { at: Rect; h: number }[] = [];
        for (let ny = 0; ny <= gh; ny++) {
            const next: typeof open = [];
            for (let nx = 0; nx < gw && ny < gh; nx++) {
                const v = values[ny * gw + nx], from = nx;
                while (nx + 1 < gw && values[ny * gw + nx + 1] === v) nx++;
                if (skip(v)) continue;
                const at: Rect = [from * 4, ny * 4, (nx + 1 - from) * 4, 4], same = open.find(o => o.h === v && o.at[0] === at[0] && o.at[2] === at[2]);
                if (same) same.at[3] += 4, next.push(same); else next.push({ at, h: v });
            }
            for (const o of open) if (!next.includes(o)) shapes.push({ id: `${id}-${shapes.length}`, kind: 'floor', at: o.at, h: o.h, ...more } as Shape);
            open = next;
        }
    };
    // The people first: what is said later for a sheet beats it (docs/renderer/faces.md, "Something people walk on").
    rects(stand, 'stand', v => !v || Number.isNaN(v), { stand: true });
    if (rest) rects(said1.map(v => v ? 0 : 1), 'ground-1', v => v > 0, { layers: '1' } as Partial<Shape>), rects(said2.map(v => v ? 0 : 1), 'ground-2', v => v > 0, { layers: '2' } as Partial<Shape>);
    else for (const layers of ['1', '2'] as const) shapes.push({ id: `ground-${layers}`, kind: 'floor', at: [0, 0, w, h], h: 0, layers } as Shape);
    rects(below, 'below', v => v <= 0, {}), rects(node, 'top', v => !v, { lift: true });
    // Ground on a height goes on as the nearest whole cell of it.
    const cw = w >> 4, ch = h >> 4, whole = new Float32Array(cw * ch).fill(NaN);
    for (let c = 0; c < cw * ch; c++) { const o = (c / cw | 0) * 16 * w + c % cw * 16, z0 = z[o], kind = is[o]; let same = true; for (let k = 0; same && k < 256; k++) { const i = o + (k >> 4) * w + (k & 15); same = z[i] === z0 && is[i] === kind && !taken[i]; } if (same) whole[c] = z0; }
    const nearest = (cx: number, cy: number, up: number): [number, number] | null => { let best: [number, number] | null = null, far = 26; for (let y = Math.max(0, cy - 5); y < Math.min(ch, cy + 6); y++) for (let x = Math.max(0, cx - 5); x < Math.min(cw, cx + 6); x++) { const d = (x - cx) ** 2 + (y - cy) ** 2; if (whole[y * cw + x] === up && d < far) far = d, best = [x * 16, y * 16]; } return best; };
    for (let cy = 0; cy < ch; cy++) for (let cx = 0; cx < cw; cx++) {
        let lifted = false; const bases = new Map<number, number>();
        for (let k = 0; k < 256; k++) { const i = (cy * 16 + (k >> 4)) * w + cx * 16 + (k & 15); if (taken[i]) bases.set(low[i], (bases.get(low[i]) ?? 0) + 1); }
        const under = arches.find(({ at: [ax, ay, aw, ah] }) => cx * 16 < ax + aw && cx * 16 + 16 > ax && cy * 16 < ay + ah && cy * 16 + 16 > ay);
        for (let k = 0; k < 16; k++) if (node[(cy * 4 + (k >> 2)) * gw + cx * 4 + (k & 3)]) lifted = true;
        let beside = 0; for (let k = 0; !moss && !bases.size && k < 16; k++) beside = Math.max(beside, below[(cy * 4 + (k >> 2)) * gw + cx * 4 + (k & 3)]);
        const on = things.find(([x, y, tw, th]) => cx * 16 < x + tw && cx * 16 + 16 > x && cy * 16 < y + th && cy * 16 + 16 > y);      // the ground lies up here
        const base = under ? under.h : on ? level(on[0] + on[2] / 2, on[1] + on[3] - 4) : [...bases].sort((a, b) => b[1] - a[1])[0]?.[0] ?? beside;
        if (bases.size || lifted) { const all = floors(base, cx * 16, cy * 16), [x, y] = (base ? nearest(cx, cy, base) : null) ?? all[(cx * 7 + cy * 5) % all.length]; clean.push({ to: [cx * 16, cy * 16, 16, 16], from: [x, y], ...(lifted ? { behind: true } : { under: true }) }); }
    }
    return { odd, faces, gone, shapes, clean };
}
