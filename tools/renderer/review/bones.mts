// What a room is built of, in numbers: how its walls stand, where they end, on how many floors one walks, which things stand free. The same walls and parts as in the
// skeleton view (docs/renderer/bones.md); the rules of a room's biome ask for them (biomes.mts).
import { NODE, PART, type Body, type Wall } from './body.mts';
import { planOf } from './checks.mts';
import { above, see } from './see.mts';

export type Rect = [number, number, number, number];
/** A widget or a piece of decoration. `at`: in the game's picture; `foot`, `top`: heights; `on`: how much of the ground below it nobody gets to; `glued`: how long the seam is where it is one piece with a wall, in pixels. */
export type Thing = { at: Rect; ground: Rect; foot: number; top: number; area: number; on: number; glued: number };
/** What the floor ends at, looking one way: parts of its border with a wall behind them, with something deeper, with neither. */
export type Border = { wall: number; drop: number; open: number };
export type Bones = {
    /** Square pixels of the room's own walls and slopes; of these upright (84° and more), leaning (65 to 84), sloping (25 to 65). */
    area: number; upright: number; leans: number; slopes: number;
    /** Of what is upright, how much looks north, east, south or west: a room of boxes has only such walls. */
    square: number;
    /** Where upright walls end: height of the rim and its share of them, the commonest first. */
    rims: [number, number][];
    /** Floors one gets to: height and share, the largest first; and how far the lowest lies below the highest. */
    floors: [number, number][]; storeys: number;
    /** From the lowest floor to the highest rim or rock. */
    relief: number;
    glued: number; widgets: Thing[]; decoration: Thing[];
    /** Is it closed all round? North, east, south, west. */
    round: [Border, Border, Border, Border];
    /** How much of the picture hangs over people's heads: crowns, roofs, leaves. */
    roof: number;
    /** Widgets the room's page names that are none, and what is there instead. */
    missed: Missed[];
};
export type Missed = { at: Rect; is: 'part of the wall' | 'told as decoration' | 'flat' | 'nothing' };

export const degrees = (w: Wall): number => Math.acos(Math.min(1, Math.abs(w.normal[1]))) * 57.29578;
export const UPRIGHT = 84, LEANS = 65, SLOPES = 25;

/** Values that lie within `near` of each other are one; the commonest first, each with its share. */
export function shares(list: [number, number][], near: number): [number, number][] {
    const all = list.reduce((n, [, a]) => n + a, 0), left = [...list].sort((a, b) => a[0] - b[0]), out: [number, number][] = [];
    if (!all) return [];
    const sum = new Map<number, number>();
    for (const [v, a] of left) sum.set(Math.round(v), (sum.get(Math.round(v)) ?? 0) + a);
    while (sum.size) {
        const best = [...sum].reduce((a, b) => b[1] > a[1] ? b : a)[0];
        let much = 0;
        for (const [v, a] of [...sum]) if (Math.abs(v - best) <= near) much += a, sum.delete(v);
        out.push([best, much / all]);
    }
    return out.sort((a, b) => b[1] - a[1]);
}

/** A palm's crown hangs over our heads and is a piece of the palm all the same: what is drawn as a body of its own (textures 3 and 7) belongs to the widget it sits on. */
const crown = (b: Body, t: number): boolean => b.part[t] === PART.roof && (b.meshOf[t] === 3 || b.meshOf[t] === 7);

/** Triangles of one part that share corners, as a body each. `reached`: where one gets to; a hut's collision is a ring, and its tiles inside are open. */
export function things(b: Body, part: number, reached: Uint8Array): Thing[] {
    const v = b.at, parent = new Map<number, number>(), at = new Map<string, number>(), { w, h } = b.map;
    const root = (i: number): number => { let r = i; while (parent.get(r)! !== r) r = parent.get(r)!; for (let k = i; k !== r;) { const n = parent.get(k)!; parent.set(k, r), k = n; } return r; };
    for (let t = 0; t < b.triangles; t++) {
        if (b.part[t] !== part && !(part === PART.widget && crown(b, t))) continue;
        parent.set(t, t);
        for (let c = 0; c < 3; c++) {
            const k = t * 18 + c * 6, key = `${Math.round(v[k])},${Math.round(v[k + 1])},${Math.round(v[k + 2])}`, other = at.get(key);
            if (other === undefined) at.set(key, t); else parent.set(root(t), root(other));
        }
    }
    type Box = { x0: number; x1: number; y0: number; y1: number; z0: number; z1: number; r0: number; r1: number; area: number; nodes: Set<number>; glued: number };
    const boxes = new Map<number, Box>();
    for (const t of parent.keys()) {
        const r = root(t), k = t * 18, X = [v[k], v[k + 6], v[k + 12]], Y = [v[k + 1], v[k + 7], v[k + 13]], Z = [v[k + 2], v[k + 8], v[k + 14]];
        const o = boxes.get(r) ?? { x0: 1e9, x1: -1e9, y0: 1e9, y1: -1e9, z0: 1e9, z1: -1e9, r0: 1e9, r1: -1e9, area: 0, nodes: new Set<number>(), glued: 0 };
        o.x0 = Math.min(o.x0, ...X), o.x1 = Math.max(o.x1, ...X), o.y0 = Math.min(o.y0, ...Y), o.y1 = Math.max(o.y1, ...Y), o.z0 = Math.min(o.z0, ...Z), o.z1 = Math.max(o.z1, ...Z);
        o.r0 = Math.min(o.r0, ...Z.map((z, i) => z - Y[i])), o.r1 = Math.max(o.r1, ...Z.map((z, i) => z - Y[i]));
        const ux = X[1] - X[0], uy = Y[1] - Y[0], uz = Z[1] - Z[0], wx = X[2] - X[0], wy = Y[2] - Y[0], wz = Z[2] - Z[0];
        o.area += Math.hypot(uy * wz - uz * wy, uz * wx - ux * wz, ux * wy - uy * wx) / 2;
        o.nodes.add(Math.floor((X[0] + X[1] + X[2]) / 3 / NODE) * 65536 + Math.floor(((Z[0] + Z[1] + Z[2]) / 3 - 2) / NODE) + 16384);        // a flat picture stands on the last row one cannot walk on
        boxes.set(r, o);
    }
    const list = [...boxes.values()].filter(o => o.area >= 60);
    if (part === PART.widget) for (const g of b.glued) for (const o of list) if (g.x >= o.x0 - 1 && g.x <= o.x1 + 1 && g.y >= o.y0 - 1 && g.y <= o.y1 + 1 && g.z >= o.z0 - 1 && g.z <= o.z1 + 1) { o.glued += g.long; break; }
    return list.map(o => {
        // The ground below it, in the picture's rows: collision goes by those.
        let on = 0, all = 0;
        for (const n of o.nodes) { const x = Math.floor(n / 65536), z = n % 65536 - 16384, y = z - Math.round(o.y0 / NODE); if (x < 0 || y < 0 || x >= w || y >= h) continue; all++, on += reached[y * w + x] ? 0 : 1; }
        return { at: [o.x0, o.r0, o.x1 - o.x0, o.r1 - o.r0].map(Math.round) as Rect, ground: [o.x0, o.z0, o.x1 - o.x0, o.z1 - o.z0].map(Math.round) as Rect, foot: Math.round(o.y0), top: Math.round(o.y1), area: Math.round(o.area), on: all ? on / all : 1, glued: Math.round(o.glued) };
    }).sort((a, c) => c.area - a.area);
}

/** Does the game's picture show this place? What lies past its edge is the strip the mod adds. */
const shown = (b: Body, w: Wall): boolean => w.x >= 0 && w.x < b.w && w.z - w.y >= -8 && w.z - w.y < b.h + 8;

/** Where one can walk no further, what is there? Furniture says nothing about the room, and a floor that runs out of the picture is a way out. `wall`: how high the room's walls are; the southern one stands so much further south than the
 *  picture shows its rim, and hides that floor (docs/renderer/halls.md). */
export function around(b: Body, reached: Uint8Array, wall: number): [Border, Border, Border, Border] {
    const p = planOf(b, reached), { w, h } = p, bare = see(b, above(NODE), w, h, (_, t) => b.part[t] === PART.bone), sides = [0, 1, 2, 3].map((): Border => ({ wall: 0, drop: 0, open: 0 })) as [Border, Border, Border, Border], EDGE = 6, FAR = 12;
    for (let i = 0; i < p.walk.length; i++) {
        if (!p.walk[i]) continue;
        const x = i % w, z = Math.floor(i / w), row = z * NODE - p.level[i];
        [[0, -1], [1, 0], [0, 1], [-1, 0]].forEach(([dx, dz], d) => {
            if (p.walk[i + dz * w + dx] || x + dx * EDGE < 0 || x + dx * EDGE >= w || row + dz * EDGE * NODE < 0 || row + dz * EDGE * NODE >= b.h) return;
            let is: keyof Border = 'open', thing = false;
            for (let k = 1; k <= FAR + (d === 2 ? wall / NODE : 0); k++) {
                const o = (z + dz * k) * w + x + dx * k;
                if (x + dx * k < 0 || x + dx * k >= w || o < 0 || o >= bare.tri.length) break;
                if (p.walk[o]) return;                       // a table, a pit's rim: the floor goes on behind it
                if (p.tri[o] >= 0 && b.part[p.tri[o]] === PART.widget && p.top[o] > p.level[i] + 8) thing = true;
                const top = bare.tri[o] >= 0 ? 8192 - bare.far[o] : NaN;
                if (top >= p.level[i] + Math.max(12, wall * 0.6)) { is = 'wall'; break; }
                if (top < p.level[i] - 10) { is = 'drop'; break; }
            }
            if (is !== 'open' || !thing) sides[d][is]++;
        });
    }
    return sides;
}
/** Of the floor's border, how much is a wall or a drop. */
export const closedBy = (r: Border): number => { const all = r.wall + r.drop + r.open; return all ? (r.wall + r.drop) / all : 1; };

/** Leaves, roofs and bridges, seen from above: which of the picture's nodes lie below them. */
function roofed(b: Body): number {
    const { w, h } = b.map, s = see(b, above(NODE), w, h + 64, (_, t) => b.part[t] === PART.roof);
    return s.tri.reduce((n, t) => n + (t >= 0 ? 1 : 0), 0) / (w * h);
}

/** A widget that has grown into a wall: the seam is at least half as long as the thing is wide. A corner that touches is none. */
export const grown = (t: Thing): boolean => t.glued >= Math.max(16, Math.max(t.ground[2], t.ground[3]) / 2);
export const hit = (a: Rect, b: Rect): boolean => a[0] < b[0] + b[2] && b[0] < a[0] + a[2] && a[1] < b[1] + b[3] && b[1] < a[1] + a[3];

/** What is there instead of a widget that ought to be. */
function instead(b: Body, at: Rect): Missed {
    const v = b.at, many = new Map<number, [number, number, number]>();
    for (let t = 0; t < b.triangles; t++) {
        const k = t * 18, x = (v[k] + v[k + 6] + v[k + 12]) / 3, y = (v[k + 1] + v[k + 7] + v[k + 13]) / 3, row = (v[k + 2] + v[k + 8] + v[k + 14]) / 3 - y;
        if (x < at[0] || x > at[0] + at[2] || row < at[1] || row > at[1] + at[3]) continue;
        const m = many.get(b.part[t]) ?? [0, 1e9, -1e9];
        many.set(b.part[t], [m[0] + 1, Math.min(m[1], y), Math.max(m[2], y)]);
    }
    const all = [...many.values()].reduce((n, m) => n + m[0], 0), high = Math.max(-1e9, ...[...many.values()].map(m => m[2])), low = Math.min(1e9, ...[...many.values()].map(m => m[1])), flower = many.get(PART.decoration);
    return { at, is: !all ? 'nothing' : high - low < 10 ? 'flat' : flower && flower[0] >= all * 0.15 && flower[2] - flower[1] >= 10 ? 'told as decoration' : 'part of the wall' };
}

/** `reached`: the picture's nodes one gets to (reach.mts). `named`: where the room's page says that a widget stands. */
export function bonesOf(b: Body, reached: Uint8Array, named: Rect[] = []): Bones {
    const walls = b.walls.filter(w => shown(b, w)), sum = (l: Wall[]): number => l.reduce((n, w) => n + w.area, 0);
    const climbs = walls.filter(w => degrees(w) >= SLOPES), up = climbs.filter(w => degrees(w) >= UPRIGHT), lean = climbs.filter(w => degrees(w) >= LEANS && degrees(w) < UPRIGHT), area = sum(climbs), k = area || 1;
    const floors: [number, number][] = [];
    for (let i = 0; i < reached.length; i++) if (reached[i]) floors.push([Math.round(b.map.level[i] / 4) * 4, 1]);
    const levels = shares(floors, 4), heights = levels.filter(([, s]) => s >= 0.01).map(([l]) => l), low = heights.length ? Math.min(...heights) : 0;
    // A kerb and a step end somewhere, too; they count only where the room has nothing higher, as in a garden of hedges.
    const tall = up.filter(w => w.high - w.low >= 32), high = sum(tall) >= sum(up) * 0.2 ? tall : up.filter(w => w.high - w.low >= 14);
    const rims = shares(high.map(w => [w.high, w.area]), 6), wall = Math.max(24, (rims[0]?.[0] ?? 48) - (levels[0]?.[0] ?? 0));
    const widgets = things(b, PART.widget, reached);
    return {
        area, upright: sum(up) / k, leans: sum(lean) / k, slopes: 1 - (sum(up) + sum(lean)) / k, square: sum(up.filter(w => Math.max(Math.abs(w.normal[0]), Math.abs(w.normal[2])) > 0.985)) / (sum(up) || 1),
        rims, floors: levels, storeys: heights.length ? Math.max(...heights) - low : 0,
        relief: climbs.filter(w => w.area >= 400).reduce((n, w) => Math.max(n, w.high - low), 0), glued: b.glued.length, widgets, decoration: things(b, PART.decoration, reached), round: around(b, reached, Math.min(wall, 96)), roof: roofed(b),
        missed: named.filter(n => !widgets.some(t => hit(t.at, n))).map(n => instead(b, n)),
    };
}
