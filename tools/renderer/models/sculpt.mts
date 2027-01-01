// Sculpting a statue as a solid and turning it into the pieces (`faces`) of a room (docs/3d-models/README.md).
// A solid is a function: below 0 inside, above 0 outside, about as many dots as it is away. Space: x dots from the middle line, y ground row, z height. The picture shows a point at row y - z.
import type { Corner, Face, Rect } from '../rooms/shape.mts';

export type V = [number, number, number];
export type Solid = (x: number, y: number, z: number) => number;
const { hypot, max, min, abs } = Math;
export const clamp = (v: number, a: number, b: number): number => max(a, min(b, v));
/** Two solids become one, melted together over k dots. */
export const join = (a: number, b: number, k: number): number => { const h = max(k - abs(a - b), 0) / k; return min(a, b) - h * h * k / 4; };
/** a without b, its edge rounded over k dots. Both as they are: no minus sign at b. */
export const cut = (a: number, b: number, k: number): number => -join(-a, b, k);
export const ball = (x: number, y: number, z: number, c: V, r: V): number => {
    const u = (x - c[0]) / r[0], v = (y - c[1]) / r[1], w = (z - c[2]) / r[2], k = hypot(u, v, w), g = hypot(u / r[0], v / r[1], w / r[2]);
    return g < 1e-9 ? -min(...r) : k * (k - 1) / g;
};
/** A limb from a to b, as thick as ra at one end and rb at the other. */
export const limb = (x: number, y: number, z: number, a: V, b: V, ra: number, rb: number): number => {
    const d: V = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], t = clamp(((x - a[0]) * d[0] + (y - a[1]) * d[1] + (z - a[2]) * d[2]) / (d[0] ** 2 + d[1] ** 2 + d[2] ** 2), 0, 1);
    return hypot(x - a[0] - t * d[0], y - a[1] - t * d[1], z - a[2] - t * d[2]) - ra - (rb - ra) * t;
};

/** One net of the body: fine where it is thin. `name` goes into the names of its pieces. */
export interface Net { name: string; of: Solid; step: number; casts: Face['casts'] }
/** c: clockwise from the upper left as one looks at it from outside. seen: the game's camera sees it. */
export interface Piece { corners: [V, V, V, V]; seen: boolean; normal: V; net: Net }

const normal = (p: V, of: Solid): V => { const e = 0.4, n: V = [of(p[0] + e, p[1], p[2]) - of(p[0] - e, p[1], p[2]), of(p[0], p[1] + e, p[2]) - of(p[0], p[1] - e, p[2]), of(p[0], p[1], p[2] + e) - of(p[0], p[1], p[2] - e)], l = hypot(...n) || 1; return [n[0] / l, n[1] / l, n[2] / l]; };
/** The corners as one sees them from outside. Which way round follows from the axis alone, never from rounded corners: so neighbours always agree and the net is closed. */
function turned(c: [V, V, V, V], out: V, net: Net): Piece {
    const mid = [0, 1, 2].map(n => c.reduce((s, p) => s + p[n], 0) / 4) as V;
    if (out[0] + out[1] + out[2] > 0) c = [c[3], c[2], c[1], c[0]];
    const top = c.map((p, i) => [p[2] * 2 - p[1] - c[(i + 1) % 4][1] + c[(i + 1) % 4][2] * 2, i]).sort((a, b) => b[0] - a[0])[0][1];
    return { corners: [0, 1, 2, 3].map(i => c[(top + i) % 4]) as Piece['corners'], seen: false, normal: normal(mid, net.of), net };
}
/** A solid as a closed net (surface nets), a node every `step` dots inside the box. Nodes are whole dots, as the game keeps them, so neighbours share them and no slit opens. */
export function pieces(net: Net, from: V, to: V): Piece[] {
    const { of, step } = net, size = [0, 1, 2].map(k => Math.ceil((to[k] - from[k]) / step) + 1), at = (i: number, j: number, k: number): number => (k * size[1] + j) * size[0] + i;
    const value = new Float32Array(size[0] * size[1] * size[2]), node = (i: number, j: number, k: number): V => [from[0] + i * step, from[1] + j * step, from[2] + k * step];
    for (let k = 0; k < size[2]; k++) for (let j = 0; j < size[1]; j++) for (let i = 0; i < size[0]; i++) value[at(i, j, k)] = of(...node(i, j, k));
    const points = new Map<number, V>();
    for (let k = 0; k + 1 < size[2]; k++) for (let j = 0; j + 1 < size[1]; j++) for (let i = 0; i + 1 < size[0]; i++) {
        let n = 0; const s: V = [0, 0, 0];
        for (let e = 0; e < 12; e++) {
            const ax = e >> 2, a = [i, j, k], b = [i, j, k], o = [(ax + 1) % 3, (ax + 2) % 3];
            a[o[0]] += e & 1, b[o[0]] += e & 1, a[o[1]] += e >> 1 & 1, b[o[1]] += e >> 1 & 1, b[ax]++;
            const va = value[at(a[0], a[1], a[2])], vb = value[at(b[0], b[1], b[2])];
            if (va < 0 === vb < 0) continue;
            const t = va / (va - vb), pa = node(a[0], a[1], a[2]), pb = node(b[0], b[1], b[2]);
            for (let c = 0; c < 3; c++) s[c] += pa[c] + (pb[c] - pa[c]) * t;
            n++;
        }
        if (!n) continue;
        let p: V = [s[0] / n, s[1] / n, s[2] / n];
        // Onto the surface itself: the mean of a cell's crossings lies inside every bulge.
        for (let r = 0; r < 3; r++) { const d = of(...p), m = normal(p, of); p = p.map((v, c) => v - clamp(d, -step / 2, step / 2) * m[c]) as V; }
        // Whole dots, but not simply the nearest: the one that lies on the surface. Rounding alone crumples every smooth flank.
        let best: V = [0, 0, 0], cost = 1e9;
        const r0 = p.map(Math.floor) as V;
        for (let a = 0; a < 2; a++) for (let b = 0; b < 2; b++) for (let c = 0; c < 2; c++) { const q: V = [r0[0] + a, r0[1] + b, r0[2] + c], w = abs(of(...q)) + 0.22 * hypot(q[0] - p[0], q[1] - p[1], q[2] - p[2]); if (w < cost - 1e-6) cost = w, best = q; }
        points.set(at(i, j, k), best);
    }
    const out: Piece[] = [];
    for (let k = 1; k + 1 < size[2]; k++) for (let j = 1; j + 1 < size[1]; j++) for (let i = 1; i + 1 < size[0]; i++) for (let ax = 0; ax < 3; ax++) {
        const b = [i, j, k]; b[ax]++;
        const va = value[at(i, j, k)] < 0, vb = value[at(b[0], b[1], b[2])] < 0;
        if (va === vb) continue;
        const o = [(ax + 1) % 3, (ax + 2) % 3], c = [[0, 0], [-1, 0], [-1, -1], [0, -1]].map(([u, w]) => { const q = [i, j, k]; q[o[0]] += u, q[o[1]] += w; return points.get(at(q[0], q[1], q[2]))!; }) as Piece['corners'];
        out.push(turned(c, [0, 1, 2].map(n => n === ax ? (va ? 1 : -1) : 0) as V, net));
    }
    return out.filter(p => new Set(p.corners.map(c => c.join())).size > 2);
}

const EDGE = 0.2;
/** Which pieces does the game's camera see? Every piece is drawn into a picture with depth, three samples a dot, and is seen when `share` of it is in front. `others` only hide.
 *  A face that is nearly edge-on would draw the picture out into streaks: it counts as unseen. */
export function look(list: Piece[], others: Piece['corners'][], share: number): void {
    const FINE = 3, all = list.flatMap(p => p.corners), flat = [...all, ...others.flat()], x0 = min(...flat.map(c => c[0])) - 1, y0 = min(...flat.map(c => c[1] - c[2])) - 1;
    const W = Math.ceil((max(...flat.map(c => c[0])) - x0 + 1) * FINE), H = Math.ceil((max(...flat.map(c => c[1] - c[2])) - y0 + 1) * FINE);
    const near = new Float32Array(W * H).fill(-1e9), who = new Int32Array(W * H).fill(-1), whole = new Uint32Array(list.length), front = new Uint32Array(list.length);
    const draw = (c: V[], i: number): void => {
        const p = c.map(([x, y, z]) => [(x - x0) * FINE, (y - z - y0) * FINE, y + z]), area = (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[2][0] - p[0][0]) * (p[1][1] - p[0][1]);
        if (abs(area) < 1e-6) return;
        for (let y = max(0, Math.ceil(min(...p.map(q => q[1])) - 0.5)); y + 0.5 <= max(...p.map(q => q[1])) && y < H; y++) for (let x = max(0, Math.ceil(min(...p.map(q => q[0])) - 0.5)); x + 0.5 <= max(...p.map(q => q[0])) && x < W; x++) {
            const fx = x + 0.5 - p[0][0], fy = y + 0.5 - p[0][1], k1 = (fx * (p[2][1] - p[0][1]) - (p[2][0] - p[0][0]) * fy) / area, k2 = ((p[1][0] - p[0][0]) * fy - fx * (p[1][1] - p[0][1])) / area;
            if (k1 < 0 || k2 < 0 || k1 + k2 > 1) continue;
            const d = p[0][2] + k1 * (p[1][2] - p[0][2]) + k2 * (p[2][2] - p[0][2]), o = y * W + x;
            if (i >= 0) whole[i]++;
            if (d > near[o]) near[o] = d, who[o] = i;
        }
    };
    for (const c of others) draw([c[0], c[1], c[2]], -1), draw([c[0], c[2], c[3]], -1);
    list.forEach(({ corners: c }, i) => { draw([c[0], c[1], c[2]], i), draw([c[0], c[2], c[3]], i); });
    for (const i of who) if (i >= 0) front[i]++;
    list.forEach((p, i) => { p.seen = front[i] > 0 && front[i] >= whole[i] * share && (p.normal[1] + p.normal[2]) * Math.SQRT1_2 > EDGE; });
}

/** Paint for what nobody drew: a smooth patch of the same drawing, and two patches with one dark joint, `across` a level one in row `at`, `down` an upright one in column `at`. */
export interface Stone { /** the sheet they are on */ sheet: '1' | '2'; plain: Rect; across: { rect: Rect; at: number }; down: { rect: Rect; at: number } }
/** Runs there and back over n steps, so the paint goes on without a seam. */
export const wave = (v: number, n: number): number => { const k = ((Math.round(v) % (2 * n)) + 2 * n) % (2 * n); return k < n ? k : 2 * n - 1 - k; };
/** `joints`: numbers that go through 0 at a joint of the masonry. Where one does so inside the piece, its paint has the joint at that very place. */
export function paintOf(p: Piece, stone: Stone, joints: (at: V, normal: V) => number[]): Rect {
    const c = p.corners, half = (a: V, b: V): V => [(a[0] + b[0]) / 2, (a[1] + b[1]) / 2, (a[2] + b[2]) / 2], size = 4;
    const ends = (a: V, b: V): number | undefined => { const u = joints(a, p.normal), v = joints(b, p.normal); for (let i = 0; i < u.length; i++) if (u[i] < 0 !== v[i] < 0 && abs(u[i] - v[i]) < size * 2) return u[i] / (u[i] - v[i]); return undefined; };
    const down = ends(half(c[0], c[3]), half(c[1], c[2])), across = ends(half(c[0], c[1]), half(c[3], c[2]));
    const place = (from: number, room: number, at: number, t: number): number => clamp(Math.round(at - t * (size - 1)), from, from + room - size);
    if (across !== undefined) { const { rect: [x, y, w, h], at } = stone.across; return [x + wave(c[0][0], w - size + 1), place(y, h, at, across), size, size]; }
    if (down !== undefined) { const { rect: [x, y, w, h], at } = stone.down; return [place(x, w, at, down), y + wave(c[0][2], h - size + 1), size, size]; }
    const m = half(half(c[0], c[1]), half(c[2], c[3])), [nx, ny, nz] = p.normal.map(abs), W = 3, [x, y, w, h] = stone.plain;
    return [x + wave(nx > ny && nx > nz ? m[1] : m[0], w - W + 1), y + wave(nz > nx && nz > ny ? m[1] : m[2], h - W + 1), W, W];
}

/** From the model's space into a room: its middle line, and how far the ground rows and heights are shifted. */
export interface Put { mid: number; row: number; up: number }
export const corner = ([x, y, z]: V, { mid, row, up }: Put): Corner => [x + mid, y + row, z + up];
