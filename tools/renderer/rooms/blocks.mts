// Walls of a room as plain boxes, closed by construction: every 8 dots of the drawing are a column of floor and rock, and between two columns, or between floor and rock, stands exactly one upright piece. No outline, no slants.
//
//   floor    what the castle's plan calls floor, and the black caps at its southern edges: there the front layer draws the tops of the walls over paving that the back layer has in full rectangles
//   south    a wall hides the floor behind it. Its foot lies as far south of the drawn edge as it is high, so its upper edge is seen where it is drawn; where the next chamber's back wall comes sooner it is lower
//   lid      black from there to the top of that back wall, along the line of sight
import type { Corner, Face, Gone, Rect } from './shape.mts';
import type { Plan } from './castle.mts';

const S = 16, G = 8, LIP = 14 /* he walks up to 12 rows past the drawn edge, and would stand on the black to his waist */, LAP = 0.4; // lids lie that far over each other, or light shines through their joints
/** Floor as far as the back layer has it under black caps of the front layer. Changes `floor`; gives the cells whose cap leaves the front layer. */
export function caps(plan: Plan, dark = 130): Rect[] {
    const { room, floor, cell } = plan, { w, cw, ch } = room, out: Rect[] = [];
    for (let cy = 0; cy < ch; cy++) for (let cx = 0; cx < cw; cx++) {
        if (room.key1[cy * cw + cx] < 0) continue;
        if (/landing-rim|plain-colour/.test(cell(2, cx, cy)) && /columns|near-wall-top/.test(cell(1, cx, cy)) && floor[(cy * S + 8) * w + cx * S + 8]) { out.push([cx * S, cy * S, S, S]); continue; }      // over the rim of a shaft beside the wall
        if (!/stone-floor|chequered|carpet/.test(cell(2, cx, cy))) continue;
        let n = 0, black = 0, off = 0;
        for (let k = 0; k < 256; k++) { const i = (cy * S + (k >> 4)) * w + cx * S + (k & 15); if (!room.bg1.data[i * 4 + 3]) continue; n++; off += +!floor[i]; black += +(room.bg1.data[i * 4] + room.bg1.data[i * 4 + 1] + room.bg1.data[i * 4 + 2] < dark); }
        if (!off || black < n * 0.8) continue;
        for (let k = 0; k < 256; k++) floor[(cy * S + (k >> 4)) * w + cx * S + (k & 15)] = 1;
        out.push([cx * S, cy * S, S, S]);
    }
    return out;
}

/** Sills and wall tops the front layer draws across a floor's southern edge, over paving the back layer has whole: with the edge straight they would lie flat on that paving. */
export function sills({ room, cell }: Plan): Rect[] {
    const out: Rect[] = [];
    for (let cy = 0; cy < room.ch; cy++) for (let cx = 0; cx < room.cw; cx++) if (/near-wall-top|south-door/.test(cell(1, cx, cy)) && /stone-floor|chequered|carpet/.test(cell(2, cx, cy))) out.push([cx * S, cy * S, S, S]);
    return out;
}

/** How far a floor that ends in row `b` goes on, hidden by its southern wall, when the next one begins in row `n`: no passage may come up through it. */
export const southEnd = (b: number, n: number, high: number): number => b + LIP + lowOf(b, n, high);
const lowOf = (b: number, n: number, high: number): number => n === Infinity ? high : Math.max(4, Math.min(high, n - b - LIP - 6));

export interface Blocks { high: number; side: { rect: Rect; layers: '1' | '2' | '12' }; black: Rect; /** a piece of bare paving: it goes on behind a southern wall */ paving: Rect; /** a cell whose front layer stands before the wall as a thing of its own */ own: (cx: number, cy: number) => boolean; /** from caps(): there the edge lies in the row of its neighbours' drawn trim */ capped?: Rect[]; /** thinner than this is no wall */ thin?: number }
interface Run { a: number; b: number /* floor from row a to row b, as drawn */; to: number /* it goes on to here, hidden */; low: number /* the height of the wall that ends it */; n: number /* the next floor's first row, or Infinity */; z: number /* how high the lid is there */ }

export function blocks(plan: Plan, { high: H, side, black, paving, own, capped = [], thin = 24 }: Blocks): Face[] {
    const { room, floor } = plan, { w, h } = room, faces: Face[] = [], BONE = { part: 'bone' as const }, N = Math.floor(w / G), END = h + H + 32;
    const cob = { paint: side.rect, fit: 'stretch' as const, layers: side.layers, ...BONE }, dark = { paint: black, fit: 'stretch' as const, layers: '1' as const, casts: 'solid' as const, ...BONE };
    const cols: Run[][] = [];
    for (let c = 0; c < N; c++) {
        const x = c * G + 4, on = (y: number): boolean => !!floor[y * w + x], runs: Run[] = []; let y = 0;
        while (y < h) { while (y < h && !on(y)) y++; if (y >= h) break; const a = y; while (y < h && on(y)) y++; const last = runs.at(-1); if (last && a - last.b < thin) last.b = y; else if (y - a >= 6) runs.push({ a, b: y, to: 0, low: 0, n: 0, z: 0 }); }
        cols.push(runs);
    }
    /* One straight edge: where the front layer has a cap the trim is not drawn, so the row is that of the columns beside it on the same floor; most of them have it. */
    const under = (c: number, r: Run): boolean => capped.some(([x, y, rw, rh]) => c * G >= x && c * G < x + rw && r.b > y && r.b <= y + rh + 1), group = new Map<Run, Run[]>();
    for (let c = 0; c < N; c++) for (const r of cols[c]) { const g = group.get(r) ?? [r]; group.set(r, g); for (const q of cols[c + 1] ?? []) if (q.a < r.b && r.a < q.b && Math.abs(q.b - r.b) <= 48) { const o = group.get(q); if (o && o !== g) { g.push(...o); for (const t of o) group.set(t, g); } else if (!o) g.push(q), group.set(q, g); } }
    const capOf = new Set<Run>(); cols.forEach((runs, c) => runs.forEach(r => under(c, r) && capOf.add(r)));
    for (const g of new Set(group.values())) { const n = new Map<number, number>(); for (const r of g) if (!capOf.has(r)) n.set(r.b, (n.get(r.b) ?? 0) + 1); const best = [...n].sort((p, q) => q[1] - p[1])[0]; if (best && best[1] >= 4) for (const r of g) if ((capOf.has(r) || Math.abs(r.b - best[0]) < 17 /* and the bay of a window below, the mouth of a passage */) && best[0] > r.a) r.b = best[0]; }
    for (const runs of cols) {
        runs.forEach((r, k) => { r.n = runs[k + 1]?.a ?? Infinity; r.z = Math.min(H, r.n - r.b - LIP); r.low = lowOf(r.b, r.n, H); r.to = r.b >= h - 1 ? r.b : r.b + r.low + LIP; if (r.n !== Infinity && r.to > r.n - 2) r.to = r.n - 2; });
    }

    /** The lid's height: one line of sight for all columns whose floor ends in the same row, whatever lies south of them; each with a slope of its own stood there like teeth. */
    const over = (r: Run, y: number): number => Math.max(0, Math.min(H, y - r.b - LIP));
    /** What a column is at a row: floor, or rock of this height. */
    const at = (c: number, y: number): number => {        // -1: floor
        if (c < 0 || c >= N) return H; let before: Run | undefined; for (const r of cols[c]) { if (y >= r.a && y < r.to) return -1; if (r.to <= y) before = r; }
        return !before ? H : over(before, y);
    };
    const same = (p: Run[], q: Run[]): boolean => p.length === q.length && p.every((r, k) => r.a === q[k].a && r.b === q[k].b);
    /** Each piece as wide as the same one goes on from column to column: `key` tells two apart, whatever else the columns have. */
    const wide = (pick: (runs: Run[]) => [string, Run | undefined][], put: (x0: number, x1: number, r: Run | undefined, c: number) => void): void => {
        for (let c = 0, open = new Map<string, { c: number; r: Run | undefined }>(); c <= N; c++) {
            const now = new Map(c < N ? pick(cols[c]) : []);
            for (const [k, o] of open) if (!now.has(k)) put(o.c * G, c * G, o.r, o.c), open.delete(k);
            for (const [k, r] of now) if (!open.has(k)) open.set(k, { c, r });
        }
    };
    /* Fronts: every dot where it is drawn. Cell by cell, for what stands before a wall is not painted on it; pieces of one kind hang together. */
    wide(runs => runs.map((r, k) => [`${runs[k - 1]?.b ?? -1},${r.a}`, r]), (x0, x1, r, c) => {
        const A = r!.a, first = A - Math.min(at(c, A - 0.01), A), kind = (cx: number): string => { let t = ''; for (let q = Math.floor(first) >> 4; q * S < A; q++) t += own(cx, q) ? 1 : 0; return t; };
        for (let u = x0; u < x1;) { const cx = u >> 4; let v = Math.min(x1, (cx + 1) * S); while (v < x1 && v - u < 128 && kind(v >> 4) === kind(cx)) v = Math.min(x1, v + S);
            for (let top = first; top < A - 0.5;) { const o = own(cx, Math.floor(top) >> 4); let q = Math.min(A, (Math.floor(top / S) + 1) * S); while (q < A && own(cx, q >> 4) === o) q = Math.min(A, q + S);
                faces.push({ id: `wall-${u}-${A}-${Math.round(top)}`, corners: [[u, A, A - top], [v, A, A - top], [v, A, A - q], [u, A, A - q]], layers: o ? '2' : '12', ...BONE }); top = q; }
            u = v; }
    });
    /* Southern walls, the paving they hide, and the black behind them. */
    wide(runs => runs.filter(r => r.to > r.b).map(r => [`${r.b},${r.n}`, r]), (x0, x1, run) => {
        const r = run!, [px, py, pw, ph] = paving;
        for (let u = x0; u < x1;) { const v = Math.min(x1, u - (u % pw) + pw); for (let q = r.b; q < r.to; q += ph) { const e = Math.min(r.to, q + ph); faces.push({ id: `hidden-${u}-${q}`, corners: [[u, q, -0.5], [v, q, -0.5], [v, e, -0.5], [u, e, -0.5]], paint: [px + u % pw, py, v - u, e - q], fit: 'stretch', layers: '2', ...BONE }); } u = v; }
        for (let u = x0; u < x1; u += 96 /* it faces away from the camera */) { const v = Math.min(x1, u + 96); faces.push({ id: `wall-${u}-${r.b}-south`, corners: [[v, r.to, r.low], [u, r.to, r.low], [u, r.to, 0], [v, r.to, 0]], ...cob }); }
    });
    wide(runs => runs.filter(r => r.to < h).map(r => [`${r.b},${r.n}`, r]), (x0, x1, run) => {
        const r = run!, end = r.n === Infinity ? END : r.n, flat = r.b + LIP + H, ys = [r.to, ...flat > r.to + 0.5 && flat < end - 0.5 ? [flat] : [], end];
        for (let k = 0; k + 1 < ys.length; k++) faces.push({ id: `lid-${x0}-${r.b}-${k}`, corners: [[x0 - LAP, ys[k], over(r, ys[k])], [x1 + LAP, ys[k], over(r, ys[k])], [x1 + LAP, ys[k + 1], over(r, ys[k + 1])], [x0 - LAP, ys[k + 1], over(r, ys[k + 1])]], ...dark });
    });
    wide(runs => [[`${runs[0]?.a ?? END}`, runs[0]]], (x0, x1, r) => { const e = r?.a ?? END; faces.push({ id: `lid-${x0}-north`, corners: [[x0 - LAP, -64, H], [x1 + LAP, -64, H], [x1 + LAP, e, H], [x0 - LAP, e, H]], ...dark }); });
    for (const [x0, x1] of [[-96, 0], [N * G, w + 96]]) faces.push({ id: `lid-${x0}-side`, corners: [[x0, -64, H], [x1, -64, H], [x1, END, H], [x0, END, H]], ...dark });
    /* Between two columns: where one is floor the other's side, where both are rock the step between their tops. */
    for (let c = -1; c < N; c++) {
        const p = cols[c] ?? [], q = cols[c + 1] ?? [], x = (c + 1) * G; if (same(p, q)) continue;
        const ys = [...new Set([0, h + H, ...[...p, ...q].flatMap(r => [r.a, r.to, ...r.b + LIP + H < r.n ? [r.b + LIP + H] : []])])].filter(v => v <= h + H).sort((a, b) => a - b);
        for (let k = 0; k + 1 < ys.length; k++) {
            const a = ys[k], b = ys[k + 1]; if (b - a < 0.5) continue; const [l0, l1, r0, r1] = [at(c, a + 0.01), at(c, b - 0.01), at(c + 1, a + 0.01), at(c + 1, b - 0.01)];
            const put = (id: string, east: boolean, top: [number, number], foot: [number, number], look: Partial<Face>): void => { for (let u = a; u < b; u += 64) { const v = Math.min(b, u + 64), t = (y: number, [m, n]: [number, number]): number => m + (n - m) * (y - a) / (b - a);
                const n: Corner[] = [[x, u, t(u, top)], [x, v, t(v, top)], [x, v, t(v, foot)], [x, u, t(u, foot)]]; faces.push({ id: `${id}-${x}-${Math.round(u)}`, corners: (east ? [n[1], n[0], n[3], n[2]] : n) as Face['corners'], ...look } as Face); } };
            if (l0 < 0 && r0 < 0) continue;
            const long = (): Partial<Face> => { const [rx, ry, rw, rh] = side.rect, l = Math.min(64, b - a); const t = Math.max(8, Math.min(rw, Math.round(l))); return { ...cob, paint: [rx + (rw - t >> 1) /* from its middle: at its edge lies the dark joint beside a column, and a narrow side was all joint */, ry, t, rh] as Rect, id: undefined as never }; };
            const clean = (f: Partial<Face>): Partial<Face> => { const { id: _, ...rest } = f; return rest; };
            if (l0 < 0) put('wall', false, [r0, r1], [0, 0], clean(long())); else if (r0 < 0) put('wall', true, [l0, l1], [0, 0], clean(long()));
            else if (Math.abs(l0 - r0) > 0.05 || Math.abs(l1 - r1) > 0.05) { const up = l0 + l1 > r0 + r1; put('step', up, [Math.max(l0, r0), Math.max(l1, r1)], [Math.min(l0, r0), Math.min(l1, r1)], dark); }
        }
    }
    return faces;
}

/** Cells of one kind that touch as few rectangles: each entry counts towards the room's faces. */
export function joined(gone: Gone[]): Gone[] {
    const out: Gone[] = [], kinds = new Map<string, { like: Gone; cells: Set<string> }>();
    for (const g of gone) {
        const at = (g as { at?: Rect }).at; if (!at || at.some(v => v % S)) { out.push(g); continue; }
        const key = JSON.stringify({ ...g, at: 0 }), k = kinds.get(key) ?? { like: g, cells: new Set<string>() }; kinds.set(key, k);
        for (let y = at[1]; y < at[1] + at[3]; y += S) for (let x = at[0]; x < at[0] + at[2]; x += S) k.cells.add(`${x},${y}`);
    }
    for (const { like, cells } of kinds.values()) for (const first of [...cells].map(c => c.split(',').map(Number)).sort((a, b) => a[1] - b[1] || a[0] - b[0])) {
        const [x, y] = first, has = (u: number, v: number): boolean => cells.has(`${u},${v}`); if (!has(x, y)) continue;
        let w = S; while (has(x + w, y)) w += S; let h = S; while (Array.from({ length: w / S }, (_, k) => has(x + k * S, y + h)).every(Boolean)) h += S;
        for (let v = y; v < y + h; v += S) for (let u = x; u < x + w; u += S) cells.delete(`${u},${v}`);
        out.push({ ...like, at: [x, y, w, h] } as Gone);
    }
    return out;
}
