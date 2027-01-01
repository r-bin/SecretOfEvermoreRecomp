// Sloped walls: blocks of masonry with one cross-section, wherever the game draws them: the pyramid's mazes 0x55 0x56 0x57 and the sewers 0x12 0x79 (docs/renderer/halls.md). The same graphics, so the same
// mesh: docs/3d/tiles/works/sewer-wall.json says how high and how steep (`mesh`), sloped-plan.mts finds the walls by those graphics, here they are built. A room's gen.mts names its kit, its things
// (plan) and whatever only that room has.
//
// The cross-section: 64 wide at its foot, 16 at its top, 24 high, both sides 45 degrees. The drawing fixes it. row = ground row - height. A wall from north to south is drawn as a strip of
// 24, a rim of 16, a strip of 24: the strips are the slopes, so 24 wide. Where it meets a wall from west to east the edge between the two goes 24 across and 48 down the picture: 24 of these
// 48 rows are ground, as wide as the other slope, and 24 are height. The front of 48 rows is the same slope from the south, and the northern one projects to a line. So every dot of the
// drawing has one place on the body, and seen from the game's own place the picture is the drawing. The ground a wall covers is exactly what is drawn as wall (sloped-plan.mts).
//
// Every edge of the plan gives one slope, shortened by 24 at an outer corner and longer by 24 at an inner one: corners, joints, crossings and ends come out of that by themselves.
import type { Corner, Face, Gone, Panel, Point, Rect, Shape, ShapeFile } from './shape.mts';
import { loadRoom, type Room } from './room.mts';
import { openDecoder } from '../decoder.mts';
import { changesOf } from '../review/objects.mts';
import { box } from './solids.mts';
import { PYRAMID, planOf, setsOf, slopeMesh, type Gate, type Kit, type Plan, type Sets } from './sloped-plan.mts';

export const { high: HIGH, side: SIDE, period: PERIOD } = slopeMesh().mesh;      /* the courses repeat after PERIOD dots, across a front and along a strip */
const GATE = 48;      /* pillars, and what one walks through under */
const BONE = { layers: '2' as const, part: 'bone' as const }, SLAB = 5;
type P3 = Corner;
export type Cut = { x0: number; x1: number; y0: number; y1: number };
interface Tier { base: number; is: (i: number, j: number) => boolean /* solid at this square of 8 on the ground */; not?: (i: number, j: number) => boolean /* no top here */; cuts: Cut[]; box: Rect /* where to look, on the ground */ }
export interface Sloped { room: string; kit?: Kit /* the pyramid's without it */; plan: ShapeFile; tiers?: { at: Rect }[] /* a second wall right on the first: the cells that are drawn as it */; bare?: (cell: number, s: Sets, p: Plan) => boolean /* no top of the drawing here: something else covers it */; fix?: Parameters<typeof planOf>[2]; doors?: Cut[] /* openings in a wall, on the ground */; more?: (b: Built) => void /* what only this kit has */ }
/** What a kit's own builder gets: the room, its plan, the edges of the walls, and the lists it adds to. */
export interface Edge { side: 'S' | 'N' | 'E' | 'W'; at: number; a: number; b: number; a1: number; b1: number; tier: number }      /** a to b along it at the foot, a1 to b1 at the top */
export interface Built { r: Room; p: Plan; s: Sets; edges: Edge[]; faces: Face[]; gone: Gone[]; stands: Shape[]; tops: Shape[]; clean: NonNullable<ShapeFile['clean']>; hollow: { at: Rect; h: number }[]; notes: string[] }

/** What of a convex outline lies where `f` is at least (or at most) `v`. */
const half = (p: P3[], f: (q: P3) => number, v: number, sign: 1 | -1): P3[] => p.flatMap((a, i) => {
    const b = p[(i + 1) % p.length], fa = (f(a) - v) * sign, fb = (f(b) - v) * sign, out: P3[] = [];
    if (fa >= 0) out.push(a);
    if ((fa > 0 && fb < 0) || (fa < 0 && fb > 0)) { const t = fa / (fa - fb); out.push(a.map((c, k) => c + (b[k] - c) * t) as P3); }
    return out;
});
const between = (p: P3[], f: (q: P3) => number, a: number, b: number): P3[] => half(half(p, f, a, 1), f, b, -1);
const area = (p: P3[]): number => { let x = 0, y = 0, z = 0; for (let i = 1; i + 1 < p.length; i++) { const u = p[i].map((c, k) => c - p[0][k]), v = p[i + 1].map((c, k) => c - p[0][k]); x += u[1] * v[2] - u[2] * v[1], y += u[2] * v[0] - u[0] * v[2], z += u[0] * v[1] - u[1] * v[0]; } return Math.hypot(x, y, z) / 2; };
const without = (p: P3[], c: Cut): P3[][] => {
    const X = (q: P3): number => q[0], Y = (q: P3): number => q[1], mid = between(p, X, c.x0, c.x1);
    return [half(p, X, c.x0, -1), half(p, X, c.x1, 1), half(mid, Y, c.y0, -1), half(mid, Y, c.y1, 1)].filter(q => q.length > 2 && area(q) > 0.5);
};
const quads = (p: P3[]): [P3, P3, P3, P3][] => { const out: [P3, P3, P3, P3][] = []; for (let i = 1; i + 1 < p.length; i += 2) out.push([p[0], p[i], p[i + 1], p[Math.min(i + 2, p.length - 1)]]); return out; };

export function slopedWalls({ room, kit = PYRAMID, plan, tiers = [], bare, fix, doors = [], more }: Sloped): ShapeFile & { faces: Face[]; gone: Gone[] } {
    const decoder = openDecoder(), id = parseInt(room, 16), r: Room = loadRoom(decoder, id), sets = setsOf(decoder, r, kit), p: Plan = planOf(r, sets, fix), { w, h, solid, raised, g1, g2 } = p, W = w * 16, H = h * 16;
    const brick = (g: number): boolean => sets.brick.has(g), faces: Face[] = [], gone: Gone[] = [], stands: Shape[] = [], tops: Shape[] = [], clean: NonNullable<ShapeFile['clean']> = [], hollow: { at: Rect; h: number }[] = [], panels: Panel[] = [], notes: string[] = [];
    const clamp = (v: number, n: number): number => Math.max(0, Math.min(n - 1, v)), cell = (x: number, y: number): number => clamp(Math.floor(y / 16), h) * w + clamp(Math.floor(x / 16), w);
    const wall = (i: number, j: number): boolean => { const c = cell(i * 8, j * 8); return solid[c] === 1 || raised[c] === 1 || p.flights.some(f => f.up && i * 8 >= f.at[0] && i * 8 < f.at[0] + f.at[2] && j * 8 >= f.at[1] && j * 8 < f.at[1] + f.at[3]); };
    const gallery = (() => { for (let y = 0; y < h; y++) if (sets.gallery.has(g2[y * w + 1])) { let q = y; while (sets.gallery.has(g2[q * w + 1]) || !brick(g2[q * w + 1])) q++; return q * 16; } return 0; })();      /* the row below its ledge */

    /* ---- what stands where ---- */
    const cutsAt = (g: Gate): { tower: boolean; cut: Cut; base: number } => {
        const F = g.y + 32, tower = raised[cell(g.x + 20, F + 4)] === 1, base = tower ? HIGH : 0;
        let y0 = F;
        while (y0 > 0 && solid[cell(g.x + 20, y0 - 4)] && !raised[cell(g.x + 20, y0 - 4)]) y0 -= 16;
        return { tower, base, cut: { x0: g.x + 16, x1: g.x + 48, y0: y0 + base, y1: F + base } };
    };
    const gates = p.gates.map(g => ({ ...g, ...cutsAt(g) })), towers = gates.filter(g => g.tower);
    const flights = p.flights.filter(f => f.up).map(f => ({ ...f, cut: { x0: f.at[0], x1: f.at[0] + f.at[2], y0: f.at[1] + f.at[3] - (f.at[3] - HIGH), y1: f.at[1] + f.at[3] } }));
    /* A piece walled up with small stones and no pillars: one of the room's objects takes it away. */
    const changes = changesOf(s => decoder.maps.applyObjectStates(decoder.rom, decoder.maps.decodeRoom(decoder.rom, id), s));
    const objectAt = (x: number, y: number): { object: number; last: number } | undefined => { const c = Math.floor(y / 16) * w + Math.floor(x / 16), all = changes.filter(q => q.cells.includes(c)); return all.length ? { object: all[0].object, last: Math.max(...all.filter(q => q.object === all[0].object).map(q => q.state)) } : undefined; };
    const breaches: (Cut & { object: number; last: number })[] = [];
    const loose = (c: number): boolean => sets.rubble.has(g2[c]) && !sets.broken.has(g2[c]);
    for (let c = 0; c < w * h; c++) if (loose(c) && !loose(c - 1) && !loose(c - w) && !p.gates.some(g => Math.abs(g.x + 32 - c % w * 16) < 48 && Math.abs(g.y - (c / w | 0) * 16) < 48)) {
        let k = 1; while (loose(c + k)) k++;
        let y0 = (c / w | 0) * 16, y1 = y0; const x0 = c % w * 16, x1 = x0 + k * 16;
        while (solid[cell(x0 + 20, y0 - 4)]) y0 -= 16;
        while (solid[cell(x0 + 20, y1 + 4)]) y1 += 16;
        const o = objectAt(x0 + 20, y1 - 20);
        if (o) breaches.push({ x0, x1, y0, y1, ...o }); else notes.push(`stones at ${x0},${y0} belong to no object`);
    }
    const inTower = (i: number, j: number): boolean => towers.some(g => i * 8 >= g.x - 16 && i * 8 < g.x + 80 && j * 8 >= g.y - 96 + HIGH && j * 8 < g.y + 32 + HIGH);
    const second = (i: number, j: number): boolean => tiers.some(({ at: [x, y, tw, th] }) => i * 8 >= x && (i * 8 < x + tw || x + tw >= W) && (j * 8 >= y + HIGH || y <= 0) && j * 8 < y + th + HIGH);
    const upper = (i: number, j: number): boolean => inTower(i, j) || second(i, j);

    /* ---- the paint ---- */
    /* A front is read in columns of three cells, a strip in rows of two. What the artist did not paint, a dark spot behind a figure, the round end of a strip, comes from a place of the
       same drawing whose neighbour is the same: so the courses go on. */
    type Lane = { key: string; good: boolean; x: number; y: number };
    const good = (c: number): boolean => brick(g2[c]) && !sets.spot.has(g2[c]), laneKey = (cells: number[]): string => cells.map(c => `${r.key2[c]}.${r.tint2[c]}`).join();
    const column = (x: number, top: number): Lane => { const cs = [0, 1, 2].map(k => cell(x, top + k * 16)); return { key: laneKey(cs), good: x >= 0 && x < W && top >= 0 && top + PERIOD <= H && cs.every(good), x, y: top }; };
    const row = (x: number, y: number): Lane => { const cs = [0, 1].map(k => cell(x + k * 16, y)); return { key: laneKey(cs), good: y >= 0 && y < H && x >= 0 && x + 32 <= W && cs.every(good), x, y }; };
    const all: Tier[] = [{ base: 0, is: wall, not: (i, j) => upper(i, j) || (gallery > 0 && j * 8 < gallery - 16 + HIGH), cuts: [...gates.filter(g => !g.tower).map(g => g.cut), ...flights.map(f => f.cut), ...breaches, ...doors], box: [-32, -32, W + 64, H + 64 + HIGH] },
        ...towers.map(g => ({ base: HIGH, is: (i: number, j: number) => i * 8 >= g.x - 16 && i * 8 < g.x + 80 && j * 8 >= g.y - 96 + HIGH && j * 8 < g.y + 32 + HIGH, cuts: [{ ...g.cut, y0: g.y - 32 + HIGH - 32 }], box: [g.x - 32, g.y - 128 + HIGH, 128, 192] as Rect })),
        ...(tiers.length ? [{ base: HIGH, is: second, cuts: [], box: [-32, -32, W + 64, H + 64] as Rect }] : [])];
    const edges: Edge[] = [];
    all.forEach((t, tier) => {
        const [bx, by, bw, bh] = t.box, i0 = Math.floor(bx / 8), i1 = Math.ceil((bx + bw) / 8), j0 = Math.floor(by / 8), j1 = Math.ceil((by + bh) / 8);
        for (const side of ['S', 'N', 'E', 'W'] as const) {
            const flat = side === 'S' || side === 'N', out = side === 'S' || side === 'E' ? 1 : -1, [u0, u1, v0, v1] = flat ? [i0, i1, j0, j1] : [j0, j1, i0, i1];
            const is = (u: number, v: number): boolean => flat ? t.is(u, v) : t.is(v, u);
            for (let v = v0 + 1; v < v1 - 1; v++) for (let u = u0; u < u1; u++) {
                const edge = (q: number): boolean => q < u1 && is(q, v) && !is(q, v + out);
                if (!edge(u)) continue;
                const a = u; while (edge(u)) u++;
                const at = (v + (out > 0 ? 1 : 0)) * 8, turn = (q: number, end: number): number => is(q, v) ? end : -end;      /* beside its end more wall: an inner corner, it goes on; else an outer one */
                edges.push({ side, at, a: a * 8, b: u * 8, a1: a * 8 - turn(a - 1, SIDE), b1: u * 8 + turn(u, SIDE), tier });
            }
        }
    });
    /* A pipe's flange lies before a wall's northern foot: the foot moves, the rim stays. Each side wall ends where that foot begins: its northern end at an outer corner, its southern one at an inner. */
    const lip = kit.lip ?? 0;
    for (const e of edges) if (e.side === 'E' || e.side === 'W') { if (e.a1 > e.a) e.a += lip; if (e.b1 > e.b) e.b += lip; }
    const lanesOf = (e: Edge): { lanes: Lane[]; from: number } => {
        const base = all[e.tier].base, lo = Math.min(e.a, e.a1), hi = Math.max(e.b, e.b1);
        if (e.side === 'S') { const from = Math.floor(lo / 16) * 16, top = e.at - base - PERIOD; return { from, lanes: Array.from({ length: Math.ceil((hi - from) / 16) }, (_, k) => column(from + k * 16, top)) }; }
        /* A strip's drawn rows: its northern end lies level, its southern one runs 24 further up. */
        const x = e.side === 'E' ? e.at - 32 : e.at, from = Math.floor((Math.min(e.a, e.a1 - HIGH) - base) / 16) * 16, end = Math.max(e.b, e.b1 - HIGH) - base;
        return { from, lanes: Array.from({ length: Math.ceil((end - from) / 16) }, (_, k) => row(x, from + k * 16)) };
    };
    const kind = (e: Edge): string => e.side + (e.side === 'S' ? '' : Math.abs(e.at % 16)), follow: Record<string, Map<string, Map<string, Lane>>> = {};
    for (const e of edges) if (e.side !== 'N') {
        const { lanes, from } = lanesOf(e), pure = lanes.map((l, k) => { const q = from + k * 16, shift = e.side === 'S' ? 0 : all[e.tier].base; return l.good && q >= Math.max(e.a, e.a1) - shift && q + 16 <= Math.min(e.b, e.b1) - shift - (e.side === 'S' ? 0 : HIGH); }), map = follow[kind(e)] ??= new Map();
        for (let k = 0; k + 1 < lanes.length; k++) if (pure[k] && pure[k + 1]) { const m = map.get(lanes[k].key) ?? new Map<string, Lane>(); if (!m.has(lanes[k + 1].key)) m.set(lanes[k + 1].key, lanes[k + 1]); map.set(lanes[k].key, m); if (!map.has(lanes[k + 1].key)) map.set(lanes[k + 1].key, new Map()); }
    }
    let borrowed = 0, unjoined = 0;
    /** `n` lanes that go on after `a` and lead to `b`; either may be missing. */
    const chain = (k: string, a: Lane | undefined, b: Lane | undefined, n: number): Lane[] => {
        const map = follow[k] ?? new Map(), where = new Map<string, Lane>();
        for (const m of map.values()) for (const [key, l] of m) where.set(key, l);
        for (const e of edges) if (kind(e) === k) for (const l of lanesOf(e).lanes) if (l.good && map.has(l.key) && !where.has(l.key)) where.set(l.key, l);
        const step = (from: Map<string, Lane[]>): Map<string, Lane[]> => { const to = new Map<string, Lane[]>(); for (const [key, path] of from) for (const [next, l] of map.get(key) ?? []) if (!to.has(next)) to.set(next, [...path, where.get(next) ?? l]); return to; };
        let now = new Map<string, Lane[]>(a && map.has(a.key) ? [[a.key, []]] : [...where].map(([key]) => [key, []]));
        if (!(a && map.has(a.key))) { now = new Map([...where].map(([key, l]) => [key, [l]])); n--; }
        for (let i = 0; i < n; i++) { const next = step(now); if (!next.size) { unjoined++; break; } now = next; }
        const all = [...now], end = b && all.find(([key]) => map.get(key)?.has(b.key));
        if (b && !end) unjoined++;
        return (end ?? all[0])?.[1] ?? [];
    };
    const seen = new Map<string, Point>();
    /** A piece of a slope as the drawing shows it at `from` instead of at `to`; the first place that looks the same is taken by all, so they share its paint. */
    const lay = (name: string, poly: P3[], drawn: Rect, src: Lane[], more: Partial<Face>): void => {
        const key = src.map(l => l.key).join('|') + `:${drawn[2]}x${drawn[3]}`, at = seen.get(key) ?? [src[0].x, src[0].y] as Point;
        seen.set(key, at);
        const moved: Point = [at[0] - drawn[0], at[1] - drawn[1]];
        quads(poly).forEach((c, k) => faces.push({ id: `${name}${k ? `-${k}` : ''}`, corners: c, ...BONE, ...(moved[0] || moved[1] ? { moved } : {}), ...more }));
    };
    const straight = edges.filter(e => e.side === 'S' && e.tier === 0).map(e => ({ e, ...lanesOf(e) })).flatMap(({ e, lanes, from }) => lanes.map((_, k) => ({ x: from + k * 16, y: e.at - PERIOD, run: lanes.slice(k, k + 6) }))).find(q => q.run.length === 6 && q.run.every(l => l.good) && [0, 1, 2].every(k => q.run[k].key === q.run[k + 3].key));
    if (!straight) throw new Error(`${room}: no straight piece of a front to paint the backs with`);
    const [sx, sy] = [straight.x, straight.y];

    /** An upright (or leaning) piece of the same bricks, `a` to `b` from left to right as one sees it: heights at both ends. */
    const upright = (name: string, a: Point, b: Point, la: number, lb: number, ha: number, hb: number, more: Partial<Face> = {}): void => {
        const long = Math.hypot(b[0] - a[0], b[1] - a[1]), n = Math.ceil(long / PERIOD), hi = Math.max(ha, hb), lo = Math.min(la, lb), mix = (u: number, v: number, t: number): number => u + (v - u) * t;
        for (let k = 0; k < n; k++) {
            const s = k * PERIOD / long, e = Math.min(1, (k + 1) * PERIOD / long), x = (t: number): number => mix(a[0], b[0], t), y = (t: number): number => mix(a[1], b[1], t);
            faces.push({ id: `${name}${k ? `-${k}` : ''}`, corners: [[x(s), y(s), mix(ha, hb, s)], [x(e), y(e), mix(ha, hb, e)], [x(e), y(e), mix(la, lb, e)], [x(s), y(s), mix(la, lb, s)]], paint: [sx, sy + (hi - lo <= 24 ? 24 : 0), Math.max(1, Math.round((e - s) * long)), Math.min(PERIOD - 3, Math.max(1, hi - lo))], fit: 'straight', ...BONE, ...more });
        }
    };

    /* ---- the slopes ---- */
    edges.forEach((e, n) => {
        const t = all[e.tier], z = t.base, top = z + HIGH, name = `slope-${e.side}-${e.at}-${e.a}${e.tier ? `-t${e.tier}` : ''}`, solidCast = { casts: 'solid' as const };
        const poly: P3[] = e.side === 'S' ? [[e.a1, e.at - SIDE, top], [e.b1, e.at - SIDE, top], [e.b, e.at, z], [e.a, e.at, z]]
            : e.side === 'E' ? [[e.at - SIDE, e.b1, top], [e.at - SIDE, e.a1, top], [e.at, e.a, z], [e.at, e.b, z]] : [[e.at + SIDE, e.a1, top], [e.at + SIDE, e.b1, top], [e.at, e.b, z], [e.at, e.a, z]];
        const drawn = (q: P3): number => q[1] - q[2], X = (q: P3): number => q[0], cutAll = (q: P3[]): P3[][] => t.cuts.reduce((l, c) => l.flatMap(o => without(o, c)), [q]);
        if (e.side === 'N') {      /* nobody painted it: the lower course of a front, one row a dot (two courses squeezed together looked like wood). The middle in one piece, the slanted ends in four bands */
            const [m0, m1] = [Math.max(e.a, e.a1), Math.min(e.b, e.b1)], Y = (d: number): number => e.at + d + lip * (1 - d / SIDE), put = (tag: string, d0: number, d1: number, x: [number, number, number, number]): void => {      /* x: west and east below, west and east above */
                const mid0 = (x[0] + x[2]) / 2, mid1 = (x[1] + x[3]) / 2; if (Math.max(x[1] - x[0], x[3] - x[2]) < 1 || mid1 <= 0 || mid0 >= W || e.at + d0 >= H + HIGH) return;
                const u = ((-mid1 % PERIOD) + PERIOD) % PERIOD;
                faces.push({ id: `${name}-${tag}`, corners: [[x[3], Y(d1), z + d1], [x[2], Y(d1), z + d1], [x[0], Y(d0), z + d0], [x[1], Y(d0), z + d0]], paint: [sx + Math.floor(u), sy + PERIOD - d1, Math.max(1, Math.round(mid1 - mid0)), d1 - d0], fit: 'stretch', ...BONE, ...solidCast });
            };
            const parts: [number, number][] = t.cuts.filter(c => c.y0 <= e.at + 1 && c.y1 > e.at).reduce((l, c) => l.flatMap(([a, b]): [number, number][] => [[a, Math.min(b, c.x0)], [Math.max(a, c.x1), b]]).filter(([a, b]) => b > a), [[m0, m1]] as [number, number][]);
            for (const [a, b] of parts) for (let x = a; x < b;) { const to = Math.min(b, (Math.floor(x / PERIOD) + 1) * PERIOD); put(`${x}`, 0, SIDE, [x, to, x, to]), x = to; }
            for (const [foot, up, west] of [[e.a, e.a1, true], [e.b, e.b1, false]] as const) for (let d = 0; d < SIDE; d += 6) {
                const at = (q: number): number => foot + (up - foot) * q / SIDE, inner = west ? Math.max(foot, up) : Math.min(foot, up);
                put(`${west ? 'w' : 'e'}${d}`, d, d + 6, west ? [at(d), inner, at(d + 6), inner] : [inner, at(d), inner, at(d + 6)]);
            }
            return;
        }
        const south = e.side === 'S', { lanes, from } = lanesOf(e), use = lanes.map(l => l.good ? l : undefined) as (Lane | undefined)[], along = south ? X : drawn;
        const [p0, p1] = [Math.min(...poly.map(along)), Math.max(...poly.map(along))];
        for (let k = 0; k < use.length; k++) if (!use[k] && from + k * 16 < (south ? W : H) && from + k * 16 >= 0) {
            let q = k; while (q < use.length && !use[q] && from + q * 16 < (south ? W : H)) q++;
            /* Beside the corner the lanes are half another wall's: what goes on is the nearest one that is all this wall's. */
            const map = follow[kind(e)], known = (l?: Lane): boolean => !!l && !!map?.has(l.key);
            let a = k; if (known(use[k - 1]) === false && k > 0) a = k;
            const got = chain(kind(e), known(use[a - 1]) ? use[a - 1] : undefined, known(use[q]) ? use[q] : undefined, q - k);
            for (let i = k; i < q; i++) use[i] = got[i - k] ?? got.at(-1), borrowed++;
            k = q;
        }
        for (let k = 0; k < use.length;) {
            const src = use[k], next = (i: number): boolean => i < use.length && !!use[i] && i - k < 3;
            if (!src) { k++; continue; }
            let q = k + 1;
            while (next(q) && (south ? use[q]!.x === src.x + (q - k) * 16 && use[q]!.y === src.y : use[q]!.y === src.y + (q - k) * 16 && use[q]!.x === src.x)) q++;
            const at = from + k * 16, end = from + q * 16, piece = between(poly, along, Math.max(at, p0), Math.min(end, p1)), here: Rect = south ? [at, e.at - z - PERIOD, end - at, PERIOD] : [lanes[k].x, at, 32, end - at];
            if (piece.length > 2) cutAll(piece).filter(o => o.length > 2 && area(o) > 0.5).forEach((o, i) => lay(`${name}-${at}${i ? `-c${i}` : ''}`, o, here, use.slice(k, q) as Lane[], solidCast));
            k = q;
        }
    });

    /* ---- the tops: flat pieces of the drawing itself, 24 up ---- */
    const plane = (name: string, at: Rect, hi: number, more: Partial<Shape> = {}): void => { tops.push({ id: name, kind: 'floor', at, h: hi, lift: true, thick: 1, ...more }); };
    const covered = new Uint8Array(W / 8 * H / 8);      /* squares of the drawing a top shows */
    const nw = W / 8, nh = H / 8;
    all.forEach((t, tier) => {
        const on = new Uint8Array(nw * nh), z = t.base + HIGH, [bx, by, bw, bh] = t.box;
        for (let j = 0; j < nh; j++) for (let i = 0; i < nw; i++) {
            const gj = j + z / 8;
            if (i * 8 < bx || i * 8 >= bx + bw || gj * 8 < by || gj * 8 >= by + bh || t.not?.(i, gj) || bare?.((j >> 1) * w + (i >> 1), sets, p)) continue;
            let is = !t.cuts.some(c => i * 8 >= c.x0 && i * 8 < c.x1 && gj * 8 >= c.y0 && gj * 8 < c.y1);
            for (let dj = -3; dj <= 3 && is; dj++) for (let di = -3; di <= 3 && is; di++) is = t.is(i + di, gj + dj);
            if (is && tier && towers.some(g => j * 8 >= g.y - 80 && j * 8 < g.y - 32 && (i * 8 === g.x + 8 || i * 8 === g.x + 48))) is = false;      /* beside the house: faces, below */
            if (is) on[j * nw + i] = 1, covered[j * nw + i] = 1;
        }
        for (let j = 0; j < nh; j++) for (let i = 0; i < nw; i++) if (on[j * nw + i]) {
            let a = 1, b = 1;
            while (i + a < nw && on[j * nw + i + a]) a++;
            while (j + b < nh && Array.from({ length: a }, (_, k) => on[(j + b) * nw + i + k]).every(Boolean)) b++;
            for (let q = 0; q < b; q++) for (let k = 0; k < a; k++) on[(j + q) * nw + i + k] = 0;
            plane(`top-${tier}-${i * 8}-${j * 8}`, [i * 8, j * 8, a * 8, b * 8], z);
        }
    });
    /* Raised floors are walked on. */
    for (let c = 0; c < w * h; c++) if (raised[c] && !raised[c - 1]) { let k = 1; while (raised[c + k]) k++; stands.push({ id: `raised-${c}`, kind: 'floor', stand: true, at: [c % w * 16, (c / w | 0) * 16, k * 16, 16], h: HIGH }); }

    /* ---- openings ---- */
    const trapeze = (name: string, x: number, c: Cut, z: number, east: boolean): void => {      /* the wall's own cross-section, where it is cut */
        const seg = (tag: string, s: number, n: number, hs: number, hn: number): void => east ? upright(`${name}-${tag}`, [x, s], [x, n], z, z, z + hs, z + hn) : upright(`${name}-${tag}`, [x, n], [x, s], z, z, z + hn, z + hs);
        seg('s', c.y1, c.y1 - SIDE, 0, HIGH), seg('m', c.y1 - SIDE, c.y0 + SIDE, HIGH, HIGH), seg('n', c.y0 + SIDE, c.y0, HIGH, 0);
    };
    const floorIn = (x0: number, x1: number, y0: number, y1: number, from: Point): void => { for (let y = y0; y < y1; y += 16) for (let x = x0; x < x1; x += 16) clean.push({ to: [x, y, 16, 16], from: [from[0] + (x - x0), from[1]], under: true }); };
    for (const g of gates) {
        const { x, base, cut, tower } = g, F = g.y + 32 + base, roof = base + GATE, id = `gate-${x}-${g.y}`;
        /* The lintel: both rows of coping, on the pillars and on a pier behind each. */
        plane(`${id}-lintel`, [x, g.y - 32, 64, 32], roof, { thick: SLAB });
        const rim = (n: string, a: Point, b: Point): void => { faces.push({ id: `${id}-${n}`, corners: [[...a, roof], [...b, roof], [...b, roof - SLAB], [...a, roof - SLAB]], paint: [sx, sy + 24, Math.round(Math.hypot(b[0] - a[0], b[1] - a[1])), SLAB], fit: 'straight', ...BONE }); };
        rim('edge-s', [x, F + 16], [x + 64, F + 16]), rim('edge-w', [x, F - 16], [x, F + 16]), rim('edge-e', [x + 64, F + 16], [x + 64, F - 16]);
        faces.push({ id: `${id}-below`, corners: [[x + 64, F - 16, roof - SLAB], [x, F - 16, roof - SLAB], [x, F + 16, roof - SLAB], [x + 64, F + 16, roof - SLAB]], paint: [sx, sy + 26, PERIOD, 18], ...BONE });
        for (const [a, b] of [[x, x + 16], [x + 48, x + 64]]) {
            upright(`${id}-pier-${a}-w`, [a, F - 16], [a, F], base, base, roof - SLAB, roof - SLAB), upright(`${id}-pier-${a}-e`, [b, F], [b, F - 16], base, base, roof - SLAB, roof - SLAB);
            upright(`${id}-pier-${a}-n`, [b, F - 16], [a, F - 16], base, base, roof - SLAB, roof - SLAB), upright(`${id}-pier-${a}-s`, [a, F], [b, F], base, base, roof - SLAB, roof - SLAB);
            panels.push({ id: `${id}-pillar-${a}`, at: [a, g.y, 16, 48], foot: g.y + 48, base, round: 5 });
        }
        if (!tower) {
            trapeze(`${id}-west`, cut.x0, cut, base, true), trapeze(`${id}-east`, cut.x1, cut, base, false);
            hollow.push({ at: [cut.x0, F - 16, 32, 32], h: 0 });
            floorIn(cut.x0, cut.x1, cut.y0, F, [x + 16, g.y + 32]);
        }
        /* Walled up: a wall of small stones between the piers, for as long as the object shows them. */
        const c = cell(x + 20, F - base - 4);
        if (sets.rubble.has(g2[c])) {
            const o = objectAt(x + 20, F - base - 4);
            for (let s = 0; s < (o?.last ?? 1); s++) for (const [n, G, moved] of [['front', F, [0, 0]], ['back', F - 12, [0, 12]]] as [string, number, Point][]) {
                const q = (a: P3, b: P3): Face['corners'] => n === 'front' ? [a, b, [b[0], G, 0], [a[0], G, 0]] : [b, a, [a[0], G, 0], [b[0], G, 0]];
                faces.push({ id: `${id}-stones-${n}-${s}`, corners: q([x + 16, G, 32], [x + 48, G, 32]), ...(moved[1] ? { moved } : {}), ...BONE, ...(o ? { when: [o.object, s] as [number, number] } : {}) });
            }
        }
    }
    for (const f of flights) {      /* stairs in a wall: one ramp from its foot to the terrace, its cheeks upright */
        const [x, y, fw, fh] = f.at, { y0, y1 } = f.cut, id = `flight-${x}-${y}`;
        stands.push({ id: `${id}-way`, kind: 'ramp', stand: true, at: f.at, a: [x + fw / 2, y + fh, 0], b: [x + fw / 2, y, HIGH] });
        tops.push({ id, kind: 'ramp', lift: true, at: f.at, a: [x + fw / 2, y + fh, 0], b: [x + fw / 2, y, HIGH] });
        const cheek = (X: number, east: boolean): void => { const S: P3 = [X, y1, 0], T: P3 = [X, y1 - SIDE, HIGH], N: P3 = [X, y0, HIGH]; faces.push({ id: `${id}-cheek-${X}`, corners: east ? [T, N, S, S] : [N, T, S, S], paint: [sx, sy, 16, 24], fit: 'stretch', ...BONE }); };
        cheek(x, true), cheek(x + fw, false);
        for (let j = y / 8; j < (y + fh) / 8; j++) for (let i = x / 8; i < (x + fw) / 8; i++) covered[j * nw + i] = 1;
    }
    for (const b of breaches) {
        trapeze(`breach-${b.x0}-west`, b.x0, b, 0, true), trapeze(`breach-${b.x0}-east`, b.x1, b, 0, false);
        for (let s = 0; s < b.last; s++) {
            const when: [number, number] = [b.object, s], put = (n: string, c: Face['corners'], more: Partial<Face> = {}): void => { faces.push({ id: `breach-${b.x0}-${n}-${s}`, corners: c, ...BONE, when, ...more }); }, { x0, x1, y0, y1 } = b;
            put('front', [[x0, y1 - SIDE, HIGH], [x1, y1 - SIDE, HIGH], [x1, y1, 0], [x0, y1, 0]]), put('top', [[x0, y0 + SIDE, HIGH], [x1, y0 + SIDE, HIGH], [x1, y1 - SIDE, HIGH], [x0, y1 - SIDE, HIGH]]);
            put('back', [[x1, y0 + SIDE, HIGH], [x0, y0 + SIDE, HIGH], [x0, y0, 0], [x1, y0, 0]], { paint: [x0, y0 + 16, x1 - x0, PERIOD], fit: 'stretch' });
        }
        floorIn(b.x0, b.x1, b.y0, b.y1, [b.x0, b.y1]);
    }
    for (const [n, d] of doors.entries()) trapeze(`door-${n}-west`, d.x0, d, 0, true), trapeze(`door-${n}-east`, d.x1, d, 0, false);
    for (const g of towers) {      /* the house on a tower: a passage under a roof as high as the gate, which leads into the dark */
        const x0 = g.x + 16, x1 = g.x + 48, N = g.y - 80 + 3 * HIGH, S = g.y - 32 + 3 * HIGH, roof = HIGH + GATE, id = `tower-${g.x}`, in0 = g.cut.y1;
        plane(`${id}-roof`, [x0, g.y - 80, 32, 48], roof);
        for (let j = (g.y - 80) / 8; j < g.y / 8; j++) for (let i = x0 / 8; i < x1 / 8; i++) covered[j * nw + i] = 1;
        /* Behind the house the tower's top goes on to its northern rim. The game's own angle hides it under the roof, so it shows the same bricks. */
        plane(`${id}-rim`, [x0, g.y - 88, 32, 8], 2 * HIGH);
        for (let i = x0 / 8; i < x1 / 8; i++) covered[(g.y - 88) / 8 * nw + i] = 1;
        faces.push({ id: `${id}-behind`, corners: [[x0, g.y - 80 + 2 * HIGH, 2 * HIGH], [x1, g.y - 80 + 2 * HIGH, 2 * HIGH], [x1, N, 2 * HIGH], [x0, N, 2 * HIGH]], ...BONE });
        upright(`${id}-w`, [x0, N], [x0, S], 2 * HIGH, 2 * HIGH, roof, roof), upright(`${id}-e`, [x1, S], [x1, N], 2 * HIGH, 2 * HIGH, roof, roof), upright(`${id}-n`, [x1, N], [x0, N], HIGH, HIGH, roof, roof);
        upright(`${id}-in-w`, [x0, in0], [x0, N], HIGH, HIGH, roof, roof), upright(`${id}-in-e`, [x1, N], [x1, in0], HIGH, HIGH, roof, roof);
        faces.push({ id: `${id}-dark`, corners: [[x0, N + 24, roof], [x1, N + 24, roof], [x1, N + 24, HIGH], [x0, N + 24, HIGH]], black: true, part: 'bone' });
        faces.push({ id: `${id}-floor`, corners: [[x0, N, HIGH], [x1, N, HIGH], [x1, in0, HIGH], [x0, in0, HIGH]], paint: [x0, g.y + 48, 32, 16], ...BONE });
        stands.push({ id: `${id}-way`, kind: 'floor', stand: true, at: [x0, g.y - 64, 32, 112], h: HIGH });
        /* The spikes along its sides stand on the edges of its roof, on to those of the lintel. */
        for (const [side, X] of [['w', x0], ['e', x1]] as [string, number][]) {
            const a = side === 'w' ? X - 8 : X, S1 = g.y - 32 + 2 * HIGH;
            faces.push({ id: `${id}-beside-${side}`, corners: [[a, g.y - 80 + 2 * HIGH, 2 * HIGH], [a + 8, g.y - 80 + 2 * HIGH, 2 * HIGH], [a + 8, S1, 2 * HIGH], [a, S1, 2 * HIGH]], paint: [side === 'w' ? x0 : x1 - 8, g.y - 80, 8, 48], fit: 'straight', ...BONE });      /* its own stone is drawn on the front layer, in one with the spikes: the same bricks from the roof next to it */
            tops.push({ id: `${id}-spikes-${side}`, kind: 'floor', at: [a, g.y - 80, 8, 48], h: roof });
            hollow.push({ at: [a, g.y - 80 + roof, 8, 48], h: 2 * HIGH });      /* for the light the top beside the house stays what it is */
        }
    }

    /* ---- stairs down to the south: a shallow flight, the drawing once from the sill to the far wall ---- */
    for (const f of p.flights.filter(q => !q.up)) {
        const [x, y0, fw, fh0] = f.at, sill = g1[cell(x + 4, y0 + 4)] >= 0 ? 16 : 0 /* drawn over the first step */, y = y0 + sill, fh = fh0 - sill, x1 = x + fw, deep = 11, end = y + fh, id = `well-${x}`;
        /* The drawing once, from the sill to the far end. No deeper than 11: lamps light nothing that lies 12 or more below their floor, and a deeper flight was brown down to there and black below. */
        faces.push({ ...BONE, id: `${id}-steps`, corners: [[x, y, 0], [x1, y, 0], [x1, end, -deep], [x, end, -deep]], paint: [x, y, fw, fh], fit: 'stretch' });
        upright(`${id}-west`, [x, end], [x, y], -deep, -deep, 0, 0), upright(`${id}-east`, [x1, y], [x1, end], -deep, -deep, 0, 0), upright(`${id}-south`, [x, end], [x1, end], -deep, -deep, 0, 0);
        gone.push({ layers: '2', hole: true, at: [x, y, fw, fh], part: 'bone' });
        stands.push({ id: `${id}-way`, kind: 'ramp', stand: true, at: [x, y, fw, fh], a: [x + fw / 2, y, 0], b: [x + fw / 2, end, -Math.round(deep * fh / (fh + deep))], layers: '2' });
        tops.unshift({ id: `${id}-sheet`, kind: 'floor', at: [x, y, fw, fh], h: 0 });
    }

    /* ---- a spine on the very rim of the building: its spikes stand half over nothing, and take their height from there too ---- */
    for (let x = 1; x < w; x++) for (let y = 0; y < h; y++) {
        const on = (q: number): boolean => q < h && sets.ridge.has(g1[q * w + x]) && sets.nothing.has(g2[q * w + x - 1]);
        if (!on(y)) continue;
        let n = 1; while (on(y + n)) n++;
        tops.push({ id: `rim-${x * 16}-${y * 16}`, kind: 'floor', at: [x * 16 - 8, y * 16, 8, n * 16], h: HIGH });
        y += n;
    }

    /* ---- torches: upright cards; one on a front touches the slope with its lower end, one on a side is drawn in profile and stands out from it ---- */
    let torches = 0;
    const torch = (x: number, y: number, G: number): void => { faces.push({ id: `torch-${x}-${y}`, corners: [[x, G, G - y], [x + 16, G, G - y], [x + 16, G, G - y - 32], [x, G, G - y - 32]], layers: '1', takes: true, part: 'decoration' }), torches++; };
    for (let c = 0; c < w * (h - 1); c++) {
        const x = c % w * 16, y = (c / w | 0) * 16;
        if (sets.flame.has(g1[c]) && sets.iron.has(g1[c + w])) { if (edges.some(e => (e.side === 'E' || e.side === 'W') && Math.abs(e.at - x - 8) < 12 && y + 16 >= e.a - PERIOD && y < e.b + HIGH)) torch(x, y, y + 42); }
        else if (sets.front.has(g1[c])) {
            const e = edges.filter(q => q.side === 'S' && x >= Math.min(q.a, q.a1) - 16 && x < Math.max(q.b, q.b1) + 16 && q.at - all[q.tier].base >= y + 24 && q.at - all[q.tier].base - PERIOD <= y + 16).sort((a, b) => a.at - b.at)[0];
            if (e) { const F = e.at, low = y + 29, z = (F - all[e.tier].base - low) / 2; torch(x, y, Math.round(F - z) + 1); } else notes.push(`a torch at ${x},${y} hangs on no front`);
        }
    }

    /* ---- the crouching figures, on sockets before the wall ---- */
    const figure = /^statue/, side = (x0: number, x1: number, foot: number): number => { for (const s of [1, -1]) if (solid[cell(s > 0 ? x0 - 2 : x1 + 2, foot + 8)] || solid[cell(s > 0 ? x0 + 6 : x1 - 6, foot + 24)]) return s; return 0; };
    for (const q of (plan.panels ?? []).filter(o => figure.test(o.id))) for (const [dx, dy] of [[0, 0], ...(q.repeat ?? [])]) {
        const [X, Y, fw, fh] = [q.at![0] + dx, q.at![1] + dy, q.at![2], q.at![3]], left = q.id === 'statue-left', wallFoot = q.foot! + dy + 1, s0 = left ? X + 6 : X - 4, s1 = s0 + 40, away = left ? 1 : -1, foot = left ? s0 : s1, id = `figure-${X}-${Y}`;
        /* The slope beside it ends where the ground begins; the drawing sets the socket 12 into it. A jar or a floor plate beside it leaves only so much room. */
        let into = 0; for (let k = 0; k < 32; k++) if (solid[cell(foot + away * k - (away < 0 ? 1 : 0), wallFoot + 20)]) into = k + 1;
        const jar = (k: number): boolean => { const c = cell(left ? s1 + k : s0 - k - 1, wallFoot + 8); return sets.jar.has(g1[c]); }, plate = (k: number): boolean => sets.plate.has(g1[cell(left ? s1 + k - 1 : s0 - k, wallFoot + 8)]);
        let room_ = jar(8) || jar(12) ? 8 : 32; for (let k = 1; k <= room_; k++) if (plate(k)) room_ = k - 1;
        const by = away * Math.min(into, room_);
        const [a, b] = [s0 + by, s1 + by], S = wallFoot + 16, N = wallFoot, z = 8, thing = { layers: '12' as const, part: 'widget' as const }, front: Rect = [left ? s0 + 8 : s0, S - 9, 32, 8];
        faces.push({ id: `${id}-front`, corners: [[a, S, z], [b, S, z], [b, S, 0], [a, S, 0]], paint: front, fit: 'straight', ...thing }, { id: `${id}-top`, corners: [[a, N, z], [b, N, z], [b, S, z], [a, S, z]], paint: [s0 + 8, S - 15, 24, 5], casts: 'solid', ...thing },
            { id: `${id}-west`, corners: [[a, N, z], [a, S, z], [a, S, 0], [a, N, 0]], paint: [front[0], front[1], 16, 8], fit: 'straight', ...thing }, { id: `${id}-east`, corners: [[b, S, z], [b, N, z], [b, N, 0], [b, S, 0]], paint: [front[0], front[1], 16, 8], fit: 'straight', ...thing },
            { id: `${id}-north`, corners: [[b, N, z], [a, N, z], [a, N, 0], [b, N, 0]], paint: front, fit: 'straight', ...thing });
        const G = wallFoot + 7;
        /* Its own cells only: the coping of the wall beside it and its spikes lie in the same rectangle. */
        for (let y = Math.floor(Y / 16) * 16; y < N + 16; y += 16) for (let x = Math.floor(X / 16) * 16; x < X + fw + 4; x += 16) {
            if (!sets.figure.has(g1[cell(x, y)])) continue;
            let e = x + 16; while (e < X + fw + 4 && sets.figure.has(g1[cell(e, y)])) e += 16;
            gone.push({ layers: '1', at: [x, y, e - x, 16] });
            if (y < N) for (const [k, M] of [[0, G], [1, G - 2]]) faces.push({ id: `${id}-body-${y}${k ? '-back' : ''}`, corners: [[x + by, M, M - y - k * 2], [e + by, M, M - y - k * 2], [e + by, M, M - y - 16 - k * 2], [x + by, M, M - y - 16 - k * 2]], layers: '1', ...(by || k ? { moved: [-by, 0] as Point } : {}), part: 'widget' });
            x = e;
        }
        gone.push({ layers: '2', at: [s0 - 4, N, 48, 16] });
        for (let x = Math.floor((s0 - 4) / 16) * 16; x < s1 + 4; x += 16) if (!solid[cell(x, N + 4)]) clean.push({ to: [x, N, 16, 16], from: [x, N + 16], under: true });
    }

    /* ---- things the plan names: coffins, the beasts' sockets, small pyramids ---- */
    const THING = { layers: '12' as const, part: 'widget' as const }, blocks = plan.shapes.filter(s => s.kind === 'wall' && s.deep && /^(beast-podium|sarcophagus)/.test(s.id));
    for (const { id, foot, height, deep } of blocks) {
        const [[x0, F], [x1]] = foot!, coffin = /^sarc/.test(id), sideOf: Rect = [coffin ? x0 : x0 + 14, F - height!, coffin ? deep! : 28, height!];
        for (const f of box(id, [x0, F - (coffin ? deep! : 18), x1, F], 0, height!, { west: sideOf, east: sideOf, ...(coffin ? { north: [x0, F - height!, x1 - x0, height!] as Rect } : {}) }, { layers: '12' })) faces.push({ ...f, part: 'widget' });
        if (!coffin) continue;
        faces.push({ ...THING, id: `${id}-front`, corners: [[x0, F, height!], [x1, F, height!], [x1, F, 0], [x0, F, 0]], takes: true }, { ...THING, id: `${id}-lid`, corners: [[x0, F - deep!, height!], [x1, F - deep!, height!], [x1, F, height!], [x0, F, height!]], takes: true, casts: 'solid' });
        for (let y = Math.floor((F - deep! - height!) / 16) * 16; y < F; y += 16) for (let x = Math.floor(x0 / 16) * 16; x < x1; x += 16) clean.push({ to: [x, y, 16, 16], from: [x, y + PERIOD], under: true });
    }
    const low = <T extends { base?: number }>(s: T): T => ({ ...s, base: s.base === PERIOD ? HIGH : s.base });
    const kept = plan.shapes.filter(s => /^(floor|black|small|gallery|beast-podium|gate$)/.test(s.id)).map(s => {
        if (/^gallery/.test(s.id)) return low(s);
        if (/^beast-podium-.*top$/.test(s.id)) { const [x, y, bw, bh] = s.at!; return { ...s, at: [x, y + bh - 18, bw, 18] as Rect }; }
        if (!blocks.includes(s)) return s;
        const { deep: _d, lid: _l, ...more } = s; return more;
    });
    panels.push(...(plan.panels ?? []).filter(q => /^(gate$|beast|gallery|gate-column)/.test(q.id)).map(low));

    /* ---- what the drawing shows of the walls leaves the sheets: the body has it ---- */
    const open = [...gates.filter(g => !g.tower).map(g => ({ x0: g.x + 16, x1: g.x + 48, y0: g.y, y1: g.y + 32 })), ...breaches];
    const off = new Uint8Array(nw * nh);
    for (let j = 0; j < nh; j++) for (let i = 0; i < nw; i++) off[j * nw + i] = solid[(j >> 1) * w + (i >> 1)] && !raised[(j >> 1) * w + (i >> 1)] && !covered[j * nw + i] && j * 8 >= gallery && !open.some(o => i * 8 >= o.x0 && i * 8 < o.x1 && j * 8 >= o.y0 && j * 8 < o.y1) && !gates.some(g => i * 8 >= g.x && i * 8 < g.x + 64 && j * 8 >= g.y - 32 && j * 8 < g.y) ? 1 : 0;
    for (let j = 0; j < nh; j++) for (let i = 0; i < nw; i++) if (off[j * nw + i]) {
        let a = 1, b = 1;
        while (i + a < nw && off[j * nw + i + a]) a++;
        while (j + b < nh && Array.from({ length: a }, (_, k) => off[(j + b) * nw + i + k]).every(Boolean)) b++;
        for (let q = 0; q < b; q++) for (let k = 0; k < a; k++) off[(j + q) * nw + i + k] = 0;
        gone.push({ layers: '2', hole: true, at: [i * 8, j * 8, a * 8, b * 8], part: 'bone' });
    }
    for (let c = 0; c < w * h; c++) if (sets.crown.has(g1[c])) for (const dx of [0, 8]) if (!covered[(c / w | 0) * 2 * nw + (c % w) * 2 + dx / 8]) gone.push({ layers: '1', at: [c % w * 16 + dx, (c / w | 0) * 16, 8, 16], part: 'bone' });

    more?.({ r, p, s: sets, edges, faces, gone, stands, tops, clean, hollow, notes });
    const out = { room, planes: true, shapes: [...kept.filter(s => /^(floor|black)/.test(s.id)), ...stands, ...kept.filter(s => /^gallery/.test(s.id)), ...tops, ...kept.filter(s => !/^(floor|black|gallery)/.test(s.id))], panels, hollow, clean, faces, gone, notes };
    const edge = (s: string): number => edges.filter(e => e.side === s).length;
    console.log(`${room}: ${edges.length} edges (south ${edge('S')}, north ${edge('N')}, east ${edge('E')}, west ${edge('W')}), ${p.gates.length} gates, ${flights.length} flights up, ${breaches.length} breaches, ${torches} torches; ${tops.length} tops, ${faces.length} faces, ${gone.length} gone; ${borrowed} lanes borrowed, ${unjoined} without a neighbour that fits. ${notes.join('; ')}`);
    return out;
}
