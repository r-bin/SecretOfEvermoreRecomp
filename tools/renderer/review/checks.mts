// What can be measured of the owner's questions about a room (docs/3d/reviewing.md): is it a box, is the floor level, does something float, does a wall lean, is paint
// drawn out, is there a hole, does the picture still show what the game shows, has every shadow a body. Each finding is one sentence with a place and numbers.
import type { Body } from './body.mts';
import { NODE } from './body.mts';
import { lowSides } from '../boxes.mts';
import { places as ways } from '../passages.mts';
import { above, camera, drawn, see, type Seen } from './see.mts';

export type Rect = [number, number, number, number];
/** `at`: x, y, wide, high in the room's own picture. `ground`: the same on the ground. `stand`: where one sees it best. `size`: ground dots it covers, or dots of a picture. */
export type Finding = { rule: Rule; at: Rect; ground: Rect; stand?: [number, number]; size: number; from: number; to: number; says: string; severity: 'A' | 'B' | 'C' };
export type Rule = 'crooked' | 'lean' | 'middle' | 'flat' | 'card' | 'floor' | 'float' | 'smear' | 'hole' | 'gone' | 'covered' | 'shadow' | 'unlit' | 'south' | 'way' | 'form' | 'tile' | 'canopy' | 'part' | 'border' | 'bare' | 'tunnel' | 'object' | 'ravine' | 'ceiling';

const WALL = 40, SPOT = 16;

/* ---- the room as the game draws it, and how high each dot of it is ---- */

const kept = new WeakMap<Body, { s: Seen; low: Float32Array }>();
/** Each dot of the game's own picture: the triangle one sees there, and its height. Worked out once a body. */
export function asDrawn(b: Body): { s: Seen; low: Float32Array } {
    const old = kept.get(b);
    if (old) return old;
    const s = see(b, drawn, b.w, b.h), low = new Float32Array(b.w * b.h).fill(NaN);
    for (let i = 0; i < low.length; i++) if (s.tri[i] >= 0) low[i] = (8192 - s.far[i] - Math.floor(i / b.w) - 0.5) / 2;        // far = 8192 - y - z, and the row = z - y
    const now = { s, low };
    kept.set(b, now);
    return now;
}

/** What a list tells that another one did not, of the same rule at the same place. C is no news. */
export function fresh(now: Finding[], before: Finding[]): Finding[] {
    const like = (a: Finding, b: Finding): boolean => a.rule === b.rule && a.at[0] < b.at[0] + b.at[2] + 8 && b.at[0] < a.at[0] + a.at[2] + 8 && a.at[1] < b.at[1] + b.at[3] + 8 && b.at[1] < a.at[1] + a.at[3] + 8;
    return now.filter(f => f.severity !== 'C' && !before.some(b => like(b, f)));
}

/* ---- what each triangle is ---- */

/** Dots of `s` that belong to a form the mod makes of its own from named drawings, with paint of its own (src/soe_maps3d_gutter.c, forms.json). */
const FORMS = 8;
export function ofForm(b: Body): (tri: number) => boolean {
    const is = new Uint8Array(b.at.length / 18);
    for (const m of b.meshes) if (m.texture === FORMS) is.fill(1, m.first / 3, (m.first + m.count) / 3);
    return tri => tri >= 0 && is[tri] === 1;
}
/** Triangles of the rows of blades that stand on a mat (src/soe_maps3d_faces.c, M3dBladesModel): the drawing itself lies there as well, so they say nothing of its form. Their mesh has the
 *  sheet of the things and comes before the faces. */
export function ofBlades(b: Body): (tri: number) => boolean {
    const [THINGS, FACES] = [3, 7], m = b.meshes.find((m, i) => m.texture === THINGS && b.meshes[i + 1]?.texture === FACES), from = m ? m.first / 3 : 0, to = m ? from + m.count / 3 : 0;
    return tri => tri >= from && tri < to;
}
/** How high the floor is, for a room's plan: one who walks in a trough is below the floor, but the floor is where its rim lies. */
export function rims(b: Body): Float32Array {
    const { level, w, h } = b.map, { s } = asDrawn(b), form = ofForm(b), out = Float32Array.from(level), own = new Uint8Array(w * h), REACH = 6;
    for (let i = 0; i < own.length; i++) { const x = i % w * NODE + 2, y = Math.floor(i / w) * NODE + 2; own[i] = x < b.w && y < b.h && form(s.tri[y * b.w + x]) ? 1 : 0; }
    for (let i = 0; i < own.length; i++) if (own[i]) for (let dy = -REACH; dy <= REACH; dy++) for (let dx = -REACH; dx <= REACH; dx++) {
        const x = i % w + dx, y = Math.floor(i / w) + dy, o = y * w + x;
        if (x >= 0 && y >= 0 && x < w && y < h && own[o] && level[o] > out[i] && level[o] < level[i] + 16) out[i] = level[o];
    }
    return out;
}

export type Tri = { up: Float32Array; stretch: Float32Array; low: Float32Array; high: Float32Array; x: Float32Array; z: Float32Array; row: Float32Array; full: Uint8Array };
/** up: 1 lies level, 0 stands upright. stretch: how many times its length the paint is drawn out. full: 0 nothing is painted on it, 1 one colour, 2 more. */
export function triangles(b: Body): Tri {
    const n = b.triangles, f = (): Float32Array => new Float32Array(n), t: Tri = { up: f(), stretch: f(), low: f(), high: f(), x: f(), z: f(), row: f(), full: new Uint8Array(n) }, v = b.at;
    for (let i = 0; i < n; i++) {
        const c = i * 18, ax = v[c + 6] - v[c], ay = v[c + 7] - v[c + 1], az = v[c + 8] - v[c + 2], bx = v[c + 12] - v[c], by = v[c + 13] - v[c + 1], bz = v[c + 14] - v[c + 2];
        const nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx, long = Math.hypot(nx, ny, nz);
        t.up[i] = long > 1e-6 ? Math.abs(ny) / long : 1;
        const du1 = v[c + 9] - v[c + 3], dv1 = v[c + 10] - v[c + 4], du2 = v[c + 15] - v[c + 3], dv2 = v[c + 16] - v[c + 4], det = du1 * dv2 - du2 * dv1;
        if (Math.abs(det) > 1e-6) {
            const U = [ax, ay, az].map((e, k) => (e * dv2 - [bx, by, bz][k] * dv1) / det), V = [ax, ay, az].map((e, k) => ([bx, by, bz][k] * du1 - e * du2) / det);
            const uu = U[0] ** 2 + U[1] ** 2 + U[2] ** 2, vv = V[0] ** 2 + V[1] ** 2 + V[2] ** 2, uv = U[0] * V[0] + U[1] * V[1] + U[2] * V[2];
            t.stretch[i] = Math.sqrt((uu + vv + Math.sqrt((uu - vv) ** 2 + 4 * uv * uv)) / 2);
        } else t.stretch[i] = long > 1 ? 99 : 1;
        t.low[i] = Math.min(v[c + 1], v[c + 7], v[c + 13]), t.high[i] = Math.max(v[c + 1], v[c + 7], v[c + 13]);
        t.x[i] = (v[c] + v[c + 6] + v[c + 12]) / 3, t.z[i] = (v[c + 2] + v[c + 8] + v[c + 14]) / 3, t.row[i] = t.z[i] - (v[c + 1] + v[c + 7] + v[c + 13]) / 3;
        const tex = b.textures[b.meshOf[i]], u0 = Math.max(0, Math.floor(Math.min(v[c + 3], v[c + 9], v[c + 15]) - tex.x + 0.01)), u1 = Math.min(tex.w, Math.ceil(Math.max(v[c + 3], v[c + 9], v[c + 15]) - tex.x - 0.01));
        const r0 = Math.max(0, Math.floor(Math.min(v[c + 4], v[c + 10], v[c + 16]) - tex.y + 0.01)), r1 = Math.min(tex.h, Math.ceil(Math.max(v[c + 4], v[c + 10], v[c + 16]) - tex.y - 0.01));
        let lo = 999, hi = -1;
        for (let r = r0; r < Math.max(r1, r0 + 1) && r < tex.h; r++) for (let u = u0; u < Math.max(u1, u0 + 1) && u < tex.w; u++) {
            const d = tex.dots[r * tex.w + u];
            if (!d) continue;
            const l = (d >> 16 & 255) * 0.3 + (d >> 8 & 255) * 0.6 + (d & 255) * 0.1;
            lo = Math.min(lo, l), hi = Math.max(hi, l);
        }
        t.full[i] = hi < 0 ? 0 : hi - lo > 10 ? 2 : hi < 12 ? 0 : 1;
        if (hi >= 0 && !t.full[i]) t.full[i] = 1;
    }
    return t;
}

/* ---- the room from above, a value every node ---- */

/** Two grids of nodes, 4 dots each: the map's own (`b.map`) goes by the rows of the game's picture, for that is what the game's collision knows; a plan goes by the ground,
 *  seen from above. A floor 48 high lies 48 further south in it than in the picture. */
export type Plan = { w: number; h: number; top: Float32Array; tri: Int32Array; floor: number; walk: Uint8Array; level: Float32Array; wall: number; near: Float32Array };
/** `top`: the highest thing at each node. `walk`, `level`: is there a floor one gets to, and how high. `floor`: the level most of it has; `wall`: how high most of what one cannot walk on
 *  is above it (0: no walls). `near`: the level of the floor next to each node: a room can have storeys, and a wall belongs to the floor it stands by. */
export function planOf(b: Body, reached: Uint8Array): Plan {
    const w = b.map.w, h = b.map.h + 64, s = see(b, above(NODE), w, h), top = new Float32Array(w * h).fill(NaN), walk = new Uint8Array(w * h), level = new Float32Array(w * h).fill(NaN);
    for (let i = 0; i < top.length; i++) if (s.tri[i] >= 0) top[i] = 8192 - s.far[i];
    const most = (list: number[]): number => { const n = new Map<number, number>(); let best = 0, many = 0; for (const v of list) { const k = Math.round(v / 4) * 4, c = (n.get(k) ?? 0) + 1; n.set(k, c); if (c > many) many = c, best = k; } return best; };
    const levels: number[] = [], rim = rims(b);
    for (let i = 0; i < reached.length; i++) {
        if (!reached[i]) continue;
        const up = rim[i], at = (Math.floor(i / w) + Math.round(up / NODE)) * w + i % w;
        levels.push(up);
        for (const o of [at, at + w]) if (o >= 0 && o < walk.length && (o === at || !walk[o]) && !(level[o] > up)) walk[o] = 1, level[o] = up;
    }
    const floor = most(levels), walls: number[] = [], near = Float32Array.from(level), todo: number[] = [];
    for (let i = 0; i < walk.length; i++) if (walk[i]) todo.push(i);
    for (let k = 0; k < todo.length; k++) { const i = todo[k], x = i % w; for (const o of [x ? i - 1 : -1, x + 1 < w ? i + 1 : -1, i - w, i + w]) if (o >= 0 && o < near.length && Number.isNaN(near[o])) near[o] = near[i], todo.push(o); }
    if (!todo.length) near.fill(floor);
    for (let i = 0; i < top.length; i++) if (!walk[i] && top[i] - near[i] >= WALL) walls.push(top[i] - near[i]);
    return { w, h, top, tri: s.tri, floor, near, walk, level, wall: walls.length > top.length * 0.02 ? most(walls) : 0 };
}

/** Nodes that touch and are marked, as one patch each. */
export function patches(w: number, h: number, marked: (i: number) => boolean, alike?: (a: number, b: number) => boolean): number[][] {
    const seen = new Uint8Array(w * h), out: number[][] = [];
    for (let s = 0; s < seen.length; s++) {
        if (seen[s] || !marked(s)) continue;
        const todo = [s];
        seen[s] = 1;
        for (let k = 0; k < todo.length; k++) {
            const i = todo[k], x = i % w;
            for (const o of [x ? i - 1 : -1, x + 1 < w ? i + 1 : -1, i - w, i + w]) if (o >= 0 && o < seen.length && !seen[o] && marked(o) && (!alike || alike(i, o))) seen[o] = 1, todo.push(o);
        }
        out.push(todo);
    }
    return out;
}

const r5 = (v: number): number => Math.round(v);
/** A patch's box on the ground, and where the game's picture shows it. */
export function boxOf(p: Plan, patch: number[]): { ground: Rect; at: Rect; low: number; high: number } {
    let x0 = 1e9, z0 = 1e9, x1 = -1e9, z1 = -1e9, r0 = 1e9, r1 = -1e9, low = 1e9, high = -1e9;
    for (const i of patch) {
        const x = i % p.w * NODE, z = Math.floor(i / p.w) * NODE, t = Number.isNaN(p.top[i]) ? p.floor : p.top[i];
        x0 = Math.min(x0, x), x1 = Math.max(x1, x + NODE), z0 = Math.min(z0, z), z1 = Math.max(z1, z + NODE), r0 = Math.min(r0, z - t), r1 = Math.max(r1, z - t + NODE), low = Math.min(low, t), high = Math.max(high, t);
    }
    return { ground: [x0, z0, x1 - x0, z1 - z0], at: [x0, r0, x1 - x0, r1 - r0].map(r5) as Rect, low: r5(low), high: r5(high) };
}
const place = (r: Rect): string => `${r[0]}..${r[0] + r[2]},${r[1]}..${r[1] + r[3]}`;

/* ---- 1 and 2: a box with two heights ---- */

/** Does the game's picture show this node at all? What lies past its edge is the mirrored strip the mod adds. */
const inside = (b: Body, p: Plan, i: number): boolean => { const row = Math.floor(i / p.w) * NODE - p.top[i]; return row >= 0 && row < b.h; };

/** Is the ground painted as leaves of a thicket at this dot of the map? */
export type Leaves = (x: number, y: number) => boolean;
const thicket = (p: Plan, patch: number[], leaves: Leaves): boolean => patch.filter(i => leaves(i % p.w * NODE, Math.floor(i / p.w) * NODE)).length * 2 > patch.length;

/** How many of the nodes lie on a large flat piece: neighbours that go on in the same plane. A wall with a batter, a roof, a pyramid's side: nearly all. A crumpled one: few. */
export function plane(p: Plan, patch: number[]): number {
    const own = new Set(patch), slope = (i: number): [number, number] | null => own.has(i + 1) && own.has(i + p.w) ? [p.top[i + 1] - p.top[i], p.top[i + p.w] - p.top[i]] : null;
    const near = (i: number, o: number): boolean => { const a = slope(i), c = slope(o); return !!a && !!c && Math.abs(a[0] - c[0]) < 1.2 && Math.abs(a[1] - c[1]) < 1.2; };
    const pieces = patches(p.w, p.h, i => own.has(i) && !!slope(i), near), whole = pieces.reduce((n, l) => n + l.length, 0);
    return whole ? pieces.filter(l => l.length >= 20).reduce((n, l) => n + l.length, 0) / whole : 1;
}

/** Walls that are slopes: what one cannot walk on and is neither level nor upright. An even slope can be meant (a side wall between two outlines, a roof); one that is crumpled is
 *  a fault wherever people built something. `built`: they did here; else it is rock, and only much of it is told. `leaves`: a thicket is soft and no wall at all. */
export function leaning(b: Body, p: Plan, t: Tri, built: boolean, leaves: Leaves = () => false): Finding[] {
    const slant = (i: number): boolean => { const k = p.tri[i]; return !p.walk[i] && k >= 0 && t.up[k] > 0.2 && t.up[k] < 0.94 && t.high[k] - t.low[k] > 1 && inside(b, p, i); };
    return patches(p.w, p.h, slant).map(patch => ({ patch, box: boxOf(p, patch) })).filter(({ patch, box }) => patch.length >= (built ? 12 : 60) && box.high - box.low >= 12 && !thicket(p, patch, leaves)).map(({ patch, box }) => {
        const size = patch.length * NODE * NODE, even = plane(p, patch), crooked = even < 0.7, side = box.ground[3] >= 3 * box.ground[2], part = `${Math.round(even * 100)} % of it lies in even planes`;
        return { rule: crooked ? 'crooked' : 'lean', at: box.at, ground: box.ground, size, from: box.low, to: box.high, severity: !built ? crooked && size >= 3000 ? 'B' : 'C' : crooked ? size >= 800 ? 'A' : 'B' : side ? 'C' : 'B',
            says: crooked ? `a ${built ? 'wall or body' : 'rock'} is crumpled: it rises from ${box.low} to ${box.high}, and only ${part}` : side ? `a side wall that leans, from ${box.low} to ${box.high}, evenly: right where the game paints it as a slanting strip` : `an even slope from ${box.low} to ${box.high}: right for a roof or a wall with a batter, wrong for the side of a box` };
    });
}

/** Indoors a room is a hollow box: each place is floor or top of the wall. What lies between and is larger than a piece of furniture is a fault. */
export function middle(b: Body, p: Plan, t: Tri, leaves: Leaves = () => false): Finding[] {
    if (p.wall < WALL || b.outdoors) return [];
    const is = (i: number): boolean => { const up = p.top[i] - p.near[i]; return !p.walk[i] && up > 10 && up < p.wall - 12 && p.tri[i] >= 0 && t.up[p.tri[i]] >= 0.94 && inside(b, p, i); };
    return patches(p.w, p.h, is).map(patch => ({ patch, box: boxOf(p, patch) })).filter(({ patch, box }) => patch.length >= 64 && Math.max(box.ground[2], box.ground[3]) >= 64 && !thicket(p, patch, leaves)).map(({ patch, box }) => ({
        rule: 'middle', at: box.at, ground: box.ground, size: patch.length * NODE * NODE, from: box.low, to: box.high, severity: patch.length >= 200 ? 'A' : 'B',
        says: `neither floor nor top of the wall: ${box.low} to ${box.high} high, where the floor beside it is ${r5(p.near[patch[0]])} and the walls are ${p.wall} high` }));
}

/** The floor of a room indoors is level. A patch at another height without stairs to it is a fault; one with stairs is told as an exception. `reached`: the picture's nodes one gets to. */
export function floors(b: Body, p: Plan, reached: Uint8Array): Finding[] {
    const { w, h } = b.map, level = rims(b), off = (i: number): boolean => !!reached[i] && Math.abs(level[i] - p.floor) > 3;
    return patches(w, h, off, (a, o) => Math.abs(level[a] - level[o]) <= 6).filter(patch => patch.length >= 6).map(patch => {
        let edge = 0, sheer = 0, x0 = 1e9, x1 = 0, y0 = 1e9, y1 = 0, low = 1e9, high = -1e9;
        for (const i of patch) {
            x0 = Math.min(x0, i % w * NODE), x1 = Math.max(x1, i % w * NODE + NODE), y0 = Math.min(y0, Math.floor(i / w) * NODE), y1 = Math.max(y1, Math.floor(i / w) * NODE + NODE), low = Math.min(low, level[i]), high = Math.max(high, level[i]);
            for (const o of [i - 1, i + 1, i - w, i + w]) if (reached[o] && !off(o)) edge++, sheer += Math.abs(level[i] - level[o]) > 8 ? 1 : 0;
        }
        const at: Rect = [x0, y0, x1 - x0, y1 - y0], from = r5(low), to = r5(high);
        return { rule: 'floor', at, ground: [x0, y0 + from, x1 - x0, y1 - y0 + to - from], size: patch.length * NODE * NODE, from, to, severity: edge && sheer > edge / 2 && !b.outdoors ? 'B' : 'C',
            says: `floor at ${from === to ? from : `${from} to ${to}`} where the room's is ${p.floor}${edge ? sheer > edge / 2 ? ', a step nobody climbs between them' : ', a way of slopes between them' : ', no way from one to the other'}` } as Finding;
    });
}

/** What one cannot walk on, with ground one can walk on round it, and which lies in the floor like a picture of itself. */
export function lying(b: Body, p: Plan, t: Tri, dark: (x: number, row: number) => boolean): Finding[] {
    const is = (i: number): boolean => !p.walk[i] && p.tri[i] >= 0 && Math.abs(p.top[i] - p.near[i]) < 4 && t.up[p.tri[i]] > 0.94 && inside(b, p, i) && !dark(i % p.w * NODE + 2, Math.floor(i / p.w) * NODE - p.top[i] + 2);
    return patches(p.w, p.h, is).filter(patch => patch.length >= 24 && patch.length <= 1200).flatMap(patch => {
        let edge = 0, open = 0;
        const own = new Set(patch);
        for (const i of patch) for (const o of [i - 1, i + 1, i - p.w, i + p.w]) if (!own.has(o)) edge++, open += p.walk[o] ? 1 : 0;
        if (open < edge * 0.6) return [];
        const box = boxOf(p, patch);
        if (Math.min(box.ground[2], box.ground[3]) < 16) return [];
        return [{ rule: 'flat', at: box.at, ground: box.ground, size: patch.length * 16, from: box.low, to: box.high, severity: patch.length >= 64 ? 'B' : 'C', says: 'one cannot walk here, but it lies in the floor like a picture of itself: a thing without a body, or water' } as Finding];
    });
}

/* ---- 3: what floats ---- */

/** Every drawn piece that is no ground, dot by dot: is there something under its foot? Pieces near each other are told as one. A piece whose rim goes on beside it at the same height
 *  (a lamp on a wall, a sign on a post) hangs there and does not float. */
export function floating(b: Body, leaves: Leaves = () => false): Finding[] {
    const w = b.w, h = b.h, { s, low } = asDrawn(b), HALF = 2, gw = Math.ceil(w / HALF), gh = Math.ceil(h / HALF) + 200, v = b.at;
    const ground = see(b, above(HALF), gw, gh, k => k !== 1 && k !== 3 && k !== 5);
    // Blades stand on a mat, and that is BG1: grass over water.
    const blades = ofBlades(b), mat = b.meshOf.some((_, t) => blades(t)) ? see(b, above(HALF), gw, gh, k => k !== 3 && k !== 5) : ground;
    // Water lies up to 24 below the floor (the swamp: 16), and what stands in it has its foot there, not at 0. Deeper is a pit or a shaft: what hangs on its wall is no plant.
    const under = (i: number): number => { const at = Math.floor((Math.floor(i / w) + 0.5 + low[i]) / HALF) * gw + Math.floor(i % w / HALF); return mat.tri[at] >= 0 ? 8192 - mat.far[at] : NaN; };
    const loose = (i: number): boolean => { const t = s.tri[i], g = under(i); return t >= 0 && [1, 3, 5].includes(b.meshOf[t]) && low[i] > (g < 0 && g >= -24 ? g : 0) + 2; }, seen = new Uint8Array(w * h);
    type Piece = { x0: number; y0: number; x1: number; y1: number; z0: number; z1: number; dots: number; gap: number; from: number; to: number; roof: number; pieces: number };
    const floor = (e: Piece): boolean => {
        for (let y = Math.max(0, Math.floor(e.y0 / NODE) - 4); y < Math.min(b.map.h, Math.ceil(e.y1 / NODE) + 4); y++) for (let x = Math.max(0, Math.floor(e.x0 / NODE) - 4); x < Math.min(b.map.w, Math.ceil(e.x1 / NODE) + 4); x++)
            if (b.map.walk[y * b.map.w + x] && Math.abs(b.map.level[y * b.map.w + x] - e.from) <= 2) return true;
        return false;
    };
    const found: Piece[] = [], stand: Piece[] = [];
    for (let start = 0; start < seen.length; start++) {
        if (seen[start] || !loose(start)) continue;
        const todo = [start], e: Piece = { x0: w, y0: h, x1: 0, y1: 0, z0: 1e9, z1: -1e9, dots: 0, gap: 1e9, from: 1e9, to: -1e9, roof: 0, pieces: 1 };
        let rim = 0, held = 0, feet = 0;
        seen[start] = 1;
        for (let k = 0; k < todo.length; k++) {
            const i = todo[k], x = i % w, y = Math.floor(i / w);
            e.x0 = Math.min(e.x0, x), e.x1 = Math.max(e.x1, x + 1), e.y0 = Math.min(e.y0, y), e.y1 = Math.max(e.y1, y + 1), e.from = Math.min(e.from, low[i]), e.to = Math.max(e.to, low[i]), e.z0 = Math.min(e.z0, y + low[i]), e.z1 = Math.max(e.z1, y + low[i]);
            const own = b.textures[b.meshOf[s.tri[i]]], c = s.tri[i] * 18;
            if (own.dots[Math.min(own.h - 1, Math.max(0, Math.floor(v[c + 4] - own.y))) * own.w + Math.min(own.w - 1, Math.max(0, Math.floor(v[c + 3] - own.x)))] >>> 24 === 0xFC) e.roof++;
            for (const o of [x ? i - 1 : -1, x + 1 < w ? i + 1 : -1, i - w, i + w]) {
                if (o < 0 || o >= seen.length) { held++, rim++; continue; }
                if (loose(o) && Math.abs(low[o] - low[i]) <= 5) { if (!seen[o]) seen[o] = 1, todo.push(o); continue; }
                rim++;
                if (Math.abs(low[o] - low[i]) <= 3) held++;
                if (o === i + w) {
                    const z = y + 0.5 + low[i], at = Math.floor(z / HALF) * gw + Math.floor(x / HALF), below = blades(s.tri[i]) ? mat : ground, g = below.tri[at] >= 0 ? 8192 - below.far[at] : NaN;
                    if (!Number.isNaN(g)) feet++, e.gap = Math.min(e.gap, low[i] - g);
                }
            }
        }
        e.dots = todo.length;
        if (e.dots < 10 || !feet) continue;
        if (e.to - e.from < 3 && floor(e)) continue;      // the path below a bridge, seen between its planks: it lies as high as where one walks on beside it
        if (todo.filter(i => leaves(i % w, Math.floor(i / w))).length * 2 > todo.length) { stand.push(e); continue; }       // a frond over its own bed: it bows out of it
        if (e.gap < 5 || held >= rim * 0.12) stand.push(e); else found.push(e);
    }
    // Blossoms of one plant, letters of one sign: parts of the same upright picture as something that stands beside them.
    const beside = (a: Piece, c: Piece): boolean => a.x0 - 12 <= c.x1 && c.x0 - 12 <= a.x1 && a.y0 - 12 <= c.y1 && c.y0 - 12 <= a.y1 && a.z0 <= c.z1 + 4 && c.z0 <= a.z1 + 4 && a.z1 - a.z0 <= 12;
    for (let again = true; again;) {
        again = false;
        for (let i = found.length - 1; i >= 0; i--) if (stand.some(c => beside(found[i], c))) stand.push(...found.splice(i, 1)), again = true;
    }
    // One sentence for what lies together.
    for (let again = true; again;) {
        again = false;
        for (let i = 0; i < found.length; i++) for (let j = found.length - 1; j > i; j--) {
            const a = found[i], c = found[j];
            if (Math.max(a.x1, c.x1) - Math.min(a.x0, c.x0) > 320 || Math.max(a.y1, c.y1) - Math.min(a.y0, c.y0) > 320 || a.x0 - 24 > c.x1 || c.x0 - 24 > a.x1 || a.y0 - 24 > c.y1 || c.y0 - 24 > a.y1) continue;
            a.x0 = Math.min(a.x0, c.x0), a.x1 = Math.max(a.x1, c.x1), a.y0 = Math.min(a.y0, c.y0), a.y1 = Math.max(a.y1, c.y1), a.z0 = Math.min(a.z0, c.z0), a.z1 = Math.max(a.z1, c.z1), a.dots += c.dots, a.gap = Math.min(a.gap, c.gap), a.from = Math.min(a.from, c.from), a.to = Math.max(a.to, c.to), a.roof += c.roof, a.pieces += c.pieces;
            found.splice(j, 1), again = true;
        }
    }
    return found.map(e => { const over = e.roof > e.dots / 2 || (b.outdoors && e.dots > 1500 * e.pieces); return { rule: 'float', at: [e.x0, e.y0, e.x1 - e.x0, e.y1 - e.y0], ground: [e.x0, e.z0, e.x1 - e.x0, e.z1 - e.z0].map(r5) as Rect, size: e.dots, from: r5(e.from), to: r5(e.to), severity: over || e.gap < 8 ? 'C' : e.dots >= 200 && e.gap >= 12 ? 'A' : 'B',
        says: `${e.pieces > 1 ? `${e.pieces} pieces hang` : 'a piece hangs'} in the air${over ? ' (a crown, a roof or a bridge: is it carried?)' : ''}: at least ${r5(e.gap)} between its lowest dots and what lies below them` } as Finding; });
}

/** A large picture that stands up alone, thin as paper: a tree, a statue, a machine that should have a body. People and beasts are meant to be flat, and so is what hangs on a wall. */
export function cards(b: Body, p: Plan): Finding[] {
    const w = b.w, { s, low } = asDrawn(b), out: Finding[] = [], is = (i: number): boolean => s.tri[i] >= 0 && [3, 5].includes(b.meshOf[s.tri[i]]), seen = new Uint8Array(w * b.h);
    for (let start = 0; start < seen.length; start++) {
        if (seen[start] || !is(start)) continue;
        const todo = [start];
        let x0 = 1e9, x1 = 0, y0 = 1e9, y1 = 0, z0 = 1e9, z1 = -1e9, from = 1e9, to = -1e9;
        seen[start] = 1;
        for (let k = 0; k < todo.length; k++) {
            const i = todo[k], x = i % w, y = Math.floor(i / w), z = y + low[i];
            x0 = Math.min(x0, x), x1 = Math.max(x1, x + 1), y0 = Math.min(y0, y), y1 = Math.max(y1, y + 1), z0 = Math.min(z0, z), z1 = Math.max(z1, z), from = Math.min(from, low[i]), to = Math.max(to, low[i]);
            for (const o of [x ? i - 1 : -1, x + 1 < w ? i + 1 : -1, i - w, i + w]) if (o >= 0 && o < seen.length && !seen[o] && is(o) && Math.abs(Math.floor(o / w) + low[o] - z) <= 2) seen[o] = 1, todo.push(o);
        }
        if (x0 < 8 || x1 > w - 8 || y0 < 8 || y1 > b.h - 8 || x1 - x0 < 48 || to - from < 48 || z1 - z0 > 6 || todo.length < 1200) continue;
        let wall = 0, columns = 0;        // does something as high stand right behind it?
        for (let x = x0; x < x1; x += NODE, columns++) for (let k = 1; k <= 4; k++) { const q = (Math.floor(z0 / NODE) - k) * p.w + Math.floor(x / NODE); if (p.top[q] >= from + (to - from) * 0.6) { wall++; break; } }
        if (wall > columns * 0.6) continue;
        out.push({ rule: 'card', at: [x0, y0, x1 - x0, y1 - y0], ground: [x0, r5(z0), x1 - x0, 4], size: todo.length, from: r5(from), to: r5(to), severity: todo.length >= 3000 ? 'B' : 'C', says: `a picture ${x1 - x0} wide and ${r5(to - from)} high stands alone and is thin as paper: seen from the side it is a line` });
    }
    return out;
}

/** Ways: where the floor ends at once under somebody who walks on, and where one walks under something. And, indoors, a southern wall lower than the northern one. */
export function edges(b: Body, p: Plan, reached: Uint8Array): Finding[] {
    const { w: cols, level } = b.map, node = (x: number, y: number): number => Math.floor(y / NODE) * cols + Math.floor(x / NODE), there = (x: number, y: number, plane: number): boolean => (reached[node(x, y)] >> plane & 1) > 0 && y >= 8 && y < b.h - 8;
    // Only where somebody gets to on that plane, on both sides of the step.
    const steps: Finding[] = ways(b.map).filter(w => there(w.x, w.y, w.plane) && (there(w.x, w.y + NODE, w.plane) || there(w.x + NODE, w.y, w.plane))).map(w => { const step = Math.abs(w.from - w.to); return { rule: 'way', at: (w.down ? [w.x - w.long / 2, w.y - 8, w.long, 16] : [w.x - 8, w.y - w.long / 2, 16, w.long]).map(r5) as Rect, ground: (w.down ? [w.x - w.long / 2, w.y + w.to - 8, w.long, 16] : [w.x - 8, w.y + w.to - w.long / 2, 16, w.long]).map(r5) as Rect, stand: [w.x, w.y], size: w.long * 4,
        from: Math.min(w.from, w.to), to: Math.max(w.from, w.to), severity: step >= 16 && w.kind !== 'over' ? 'A' : 'B',
        says: w.kind === 'over' ? `under or on top of something the floor jumps from ${w.from} to ${w.to} for whoever is on plane ${w.plane}` : `the floor jumps from ${w.from} to ${w.to} under somebody who walks on` } as Finding; });
    // A step runs along an edge, and each corner of it cuts it in two: one sentence for all of them.
    const out: Finding[] = [];
    for (const f of steps.sort((a, c) => c.size - a.size)) {
        const near = out.find(o => o.says.startsWith('under') === f.says.startsWith('under') && Math.abs(o.to - f.to) <= 24 && Math.abs(o.from - f.from) <= 24 && o.at[0] - 24 < f.at[0] + f.at[2] && f.at[0] - 24 < o.at[0] + o.at[2] && o.at[1] - 24 < f.at[1] + f.at[3] && f.at[1] - 24 < o.at[1] + o.at[3]);
        if (!near) { out.push(f); continue; }
        const join = (a: Rect, c: Rect): Rect => { const x = Math.min(a[0], c[0]), y = Math.min(a[1], c[1]); return [x, y, Math.max(a[0] + a[2], c[0] + c[2]) - x, Math.max(a[1] + a[3], c[1] + c[3]) - y]; };
        near.at = join(near.at, f.at), near.ground = join(near.ground, f.ground), near.size += f.size, near.from = Math.min(near.from, f.from), near.to = Math.max(near.to, f.to);
    }
    if (!b.outdoors) for (const s of lowSides(b.map).sides) {
        // A gallery: what goes on beyond its edge lies deeper. A room that just ends there has nothing, or its own floor.
        const here = level[node(s.x, s.y - NODE)], z = s.y + here;
        let columns = 0, deep = 0;
        for (let x = s.x + 2; x < s.x + s.wide; x += NODE, columns++) for (let k = 0; k < 14; k++) { const i = Math.floor(z / NODE + k) * p.w + Math.floor(x / NODE); if (p.top[i] < here - 16 && p.tri[i] >= 0) { deep++; break; } }
        const gallery = deep > columns * 0.6;
        out.push({ rule: 'south', at: [s.x, s.y - 8, s.wide, 24], ground: [s.x, z, s.wide, 24].map(r5) as Rect, stand: [s.x + s.wide / 2, s.y - 12].map(r5) as [number, number], size: s.wide * 16, from: s.south, to: s.north,
        severity: gallery ? 'C' : s.wide >= 96 ? 'A' : s.wide >= 32 ? 'B' : 'C', says: gallery ? 'the floor ends in the south above something deeper: right for a gallery or a balcony' : `the southern wall is ${s.south} high where the northern one is ${s.north}: a room is a box. Right only for a way out, a balcony or a pit` });
    }
    return out;
}

/* ---- 4: from every place one can walk to ---- */

export type Place = { x: number; y: number };
const WIDE = 424, TALL = 224, MANY = 5;     // the wide window; so many times its length paint may be drawn out before it counts: a side wall is painted narrower than it is high
/** The game's picture, wide, when the Boy stands there (a row of the picture, as the game counts). */
export function from(b: Body, at: Place): { look: ReturnType<typeof camera>; level: number; cx: number; cz: number } {
    const i = Math.min(b.map.h - 1, Math.floor(at.y / NODE)) * b.map.w + Math.min(b.map.w - 1, Math.floor(at.x / NODE)), level = b.map.level[i];
    const cx = Math.min(Math.max(at.x, 128), Math.max(128, b.w - 128)), cz = Math.min(Math.max(at.y - 8, 112), Math.max(112, b.h - 112)) + level;
    return { look: camera(cx, cz, level, WIDE, TALL), level, cx, cz };
}

/** Paint drawn out, and places one looks through: an empty spot with the room all round it. */
export function walked(b: Body, t: Tri, places: Place[], dark: (x: number, row: number) => boolean): Finding[] {
    type Spot = { most: number; at: Place; tri: Set<number>; worst: number };
    const smear = new Map<string, Spot>(), hole = new Map<string, { most: number; at: Place; x: number; z: number; wide: number; tall: number; y: number }>(), G = 48;
    for (const at of places) {
        if (at.y < 8 || at.y > b.h - 8) continue;
        const v = from(b, at), s = see(b, v.look, WIDE, TALL), here = new Map<string, { n: number; tri: Set<number>; worst: number }>();
        for (let i = 0; i < s.tri.length; i++) {
            const k = s.tri[i];
            if (k < 0 || t.stretch[k] < MANY || t.full[k] < 2 || t.x[k] < 0 || t.x[k] > b.w || t.row[k] < 0 || t.row[k] > b.h) continue;
            const key = `${Math.floor(t.x[k] / G)},${Math.floor(t.z[k] / G)}`, e = here.get(key) ?? { n: 0, tri: new Set(), worst: 0 };
            e.n++, e.tri.add(k), e.worst = Math.max(e.worst, t.stretch[k]), here.set(key, e);
        }
        for (const [key, e] of here) if (e.n > (smear.get(key)?.most ?? 0)) smear.set(key, { most: e.n, at, tri: e.tri, worst: e.worst });
        for (const patch of patches(WIDE, TALL, i => s.tri[i] < 0)) {
            if (patch.length < 12) continue;
            let edge = false, high = 0, n = 0, x0 = 1e9, x1 = 0, y0 = 1e9, y1 = 0;
            for (const i of patch) {
                const x = i % WIDE, y = Math.floor(i / WIDE);
                if (!x || !y || x === WIDE - 1 || y === TALL - 1) { edge = true; break; }
                x0 = Math.min(x0, x), x1 = Math.max(x1, x), y0 = Math.min(y0, y), y1 = Math.max(y1, y);
                const o = s.tri[i + WIDE];        // what lies right below it in the picture says how high the place is
                if (o >= 0) high += t.low[o], n++;
            }
            if (edge || !n) continue;
            const y = high / n, mx = (x0 + x1 + 1) / 2 - WIDE / 2, my = (y0 + y1 + 1) / 2 - TALL / 2, up = y - v.level;
            // The camera backwards, at that height: one row down in the picture is 1 - (up + dz) / 600 dots of ground.
            const dz = (my * (600 - up) + 600 * up) / (600 + my), k = 600 / (600 - up - dz), x = v.cx + mx / k, z = v.cz + dz;
            if (x < 0 || x > b.w || z - y < 0 || z - y > b.h || dark(x, z - y)) continue;
            const key = `${Math.floor(x / G)},${Math.floor(z / G)}`;
            if (patch.length > (hole.get(key)?.most ?? 0)) hole.set(key, { most: patch.length, at, x, z, y, wide: x1 - x0 + 1, tall: y1 - y0 + 1 });
        }
    }
    const out: Finding[] = [];
    // One sentence for a wall, not one for each piece of it: spots of the grid that touch belong together, up to the width of a picture.
    const todo = [...smear].filter(([, s]) => s.most >= 60).sort((a, b) => b[1].most - a[1].most), taken = new Set<string>(), many = new Map(todo);
    for (const [key, s] of todo) {
        if (taken.has(key)) continue;
        const [kx, kz] = key.split(',').map(Number), group = [key];
        taken.add(key);
        for (let g = 0; g < group.length; g++) { const [x, z] = group[g].split(',').map(Number); for (const o of [`${x + 1},${z}`, `${x - 1},${z}`, `${x},${z + 1}`, `${x},${z - 1}`]) { const [ox, oz] = o.split(',').map(Number); if (many.has(o) && !taken.has(o) && Math.abs(ox - kx) <= 4 && Math.abs(oz - kz) <= 4) taken.add(o), group.push(o); } }
        let x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9, r0 = 1e9, r1 = -1e9, low = 1e9, high = -1e9, sum = 0;
        for (const g of group) { const e = many.get(g)!; sum += e.most; for (const k of e.tri) x0 = Math.min(x0, t.x[k] - 2), x1 = Math.max(x1, t.x[k] + 2), z0 = Math.min(z0, t.z[k] - 2), z1 = Math.max(z1, t.z[k] + 2), r0 = Math.min(r0, t.row[k] - 2), r1 = Math.max(r1, t.row[k] + 2), low = Math.min(low, t.low[k]), high = Math.max(high, t.high[k]); }
        out.push({ rule: 'smear', at: [x0, r0, x1 - x0, r1 - r0].map(r5) as Rect, ground: [x0, z0, x1 - x0, z1 - z0].map(r5) as Rect, stand: [s.at.x, s.at.y], size: sum, from: r5(low), to: r5(high), severity: s.most >= 800 || sum >= 2400 ? 'A' : s.most >= 250 ? 'B' : 'C',
            says: `paint drawn out to ${s.worst > 20 ? 'more than 20' : s.worst.toFixed(0)} times its length between ${r5(low)} and ${r5(high)}: ${s.most} dots of streaks in one picture` });
    }
    for (const s of hole.values()) out.push({ rule: 'hole', at: [s.x - s.wide / 2, s.z - s.y - s.tall / 2, s.wide, s.tall].map(r5) as Rect, ground: [s.x - s.wide / 2, s.z - s.tall / 2, s.wide, s.tall].map(r5) as Rect, stand: [s.at.x, s.at.y], size: s.most, from: r5(s.y), to: r5(s.y),
        severity: s.most >= 150 ? 'A' : s.most >= 30 ? 'B' : 'C', says: `one looks through into nothing: ${s.most} empty dots with the room round them` });
    return out;
}

/* ---- 5: is it still the game's picture? ---- */

/** The body seen as the game draws it must give the game's picture. `flat`: the same room without depth. What differs is covered by something higher, or its paint is gone or wrong. */
export function sameAsGame(b: Body, flat: Body, paintOf: (b: Body, s: Seen) => Uint32Array): Finding[] {
    const w = b.w, h = b.h, now = asDrawn(b).s, a = paintOf(b, now), was = paintOf(flat, see(flat, drawn, w, h)), own = paintOf(b, see(b, drawn, w, h, k => k !== 7 && k !== 4 && k !== 6)), W = Math.ceil(w / 8), H = Math.ceil(h / 8);
    const differ = (p: number, q: number): boolean => Math.abs((p >> 16 & 255) - (q >> 16 & 255)) + Math.abs((p >> 8 & 255) - (q >> 8 & 255)) + Math.abs((p & 255) - (q & 255)) > 72;
    const gone = new Uint16Array(W * H), covered = new Uint16Array(W * H), height = new Float32Array(W * H);
    // The paint of a round form lies elsewhere than in the picture: the middle colour of its eight by eight dots must be the picture's, not each dot.
    const form = ofForm(b), sums = new Float64Array(W * H * 7);
    for (let i = 0; i < a.length; i++) {
        if (!was[i]) continue;
        const k = Math.floor(Math.floor(i / w) / 8) * W + Math.floor(i % w / 8);
        if (form(now.tri[i])) { for (let c = 0; c < 3; c++) sums[k * 7 + c] += a[i] >> c * 8 & 255, sums[k * 7 + 3 + c] += was[i] >> c * 8 & 255; sums[k * 7 + 6]++; continue; }
        if (!differ(a[i], was[i])) continue;
        (own[i] && !differ(own[i], was[i]) ? covered : gone)[k]++;
        if (now.tri[i] >= 0) height[k] = Math.max(height[k], b.at[now.tri[i] * 18 + 1]);
    }
    for (let k = 0; k < W * H; k++) {
        const n = sums[k * 7 + 6];
        if (n >= 10 && [0, 1, 2].reduce((d, c) => d + Math.abs(sums[k * 7 + c] - sums[k * 7 + 3 + c]) / n, 0) > 140) gone[k] += n;
    }
    const tell = (rule: 'gone' | 'covered', n: Uint16Array): Finding[] => patches(W, H, i => n[i] >= 10).map(patch => {
        let x0 = 1e9, y0 = 1e9, x1 = 0, y1 = 0, sum = 0, high = 0;
        for (const i of patch) x0 = Math.min(x0, i % W * 8), x1 = Math.max(x1, i % W * 8 + 8), y0 = Math.min(y0, Math.floor(i / W) * 8), y1 = Math.max(y1, Math.floor(i / W) * 8 + 8), sum += n[i], high = Math.max(high, height[i]);
        return { rule, at: [x0, y0, x1 - x0, y1 - y0] as Rect, ground: [x0, y0, x1 - x0, y1 - y0] as Rect, size: sum, from: 0, to: r5(high), severity: rule === 'gone' ? sum >= 600 ? 'A' : 'B' : 'C',
            says: rule === 'gone' ? `the game shows something else here: ${sum} dots have another colour or are missing` : `a body ${r5(high)} high stands before ${sum} dots the game shows` } as Finding;
    }).filter(f => f.size >= 120);
    return [...tell('gone', gone), ...tell('covered', covered)];
}

/* ---- 6: shadows ---- */

/** What stops the light against what one sees: a shadow without a body, and a body without a shadow. */
export function shadows(b: Body, p: Plan): Finding[] {
    const { top, crown } = b.map, out: Finding[] = [];
    const ghost = patches(p.w, p.h, i => !Number.isNaN(p.top[i]) && top[i] > p.top[i] + 14 && top[i] < 900 && top[i] > Math.max(p.floor, p.near[i]) + 10 && inside(b, p, i)), bare = patches(p.w, p.h, i => p.top[i] > Math.max(top[i], crown[i]) + 20 && p.top[i] > p.floor + 20 && inside(b, p, i));
    for (const patch of ghost) {
        if (patch.length < 10) continue;
        const box = boxOf(p, patch), high = r5(Math.max(...patch.map(i => top[i])));
        out.push({ rule: 'shadow', at: box.at, ground: box.ground, size: patch.length * 16, from: box.low, to: high, severity: patch.length >= 40 ? 'B' : 'C', says: `a shadow without a body: the light is stopped at ${high}, but one sees nothing higher than ${box.high}` });
    }
    for (const patch of bare) {
        if (patch.length < 20) continue;
        const box = boxOf(p, patch);
        out.push({ rule: 'unlit', at: box.at, ground: box.ground, size: patch.length * 16, from: box.low, to: box.high, severity: 'C', says: `a body ${box.low} to ${box.high} high throws no shadow` });
    }
    return out;
}

export { place as rectName, SPOT };
