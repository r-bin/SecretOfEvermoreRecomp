// Halls with columns along their walls, on a ground plan. What one sees of such a column from above, at its head, is a slice through it, and it keeps that form down to its foot: so a wall is the outline of the floor pulled
// upright, columns and all, and nothing of it is a flat picture of stripes.
//
//   loop     the floor's outline on the ground, hidden parts too: behind a southern wall the floor goes on as far as that wall is high, and the black contour drawn there is the wall's upper edge
//   fronts   show the dots drawn there; `from` borrows them from the same column elsewhere where a thing stands before this one
//   lids     lie at the walls' height and show what the game draws there: rims, the frames over the doors, notches. Painted black only where the drawing ends
//   low      a wall between two rooms that is lower than the columns at its ends: a box of its own
import type { Corner, Face, Point, Rect } from './shape.mts';

/** The slice of a column group beside a side wall, from that wall inwards: dots from the wall, rows from the group's foot. Read off its head: a round shaft between two fillets, a thinner one, and a third that turns the corner. */
export const GROUP: Point[] = [[0, -12], [2, -12], [3, -6], [6, -3], [10, -3], [13, -6], [14, -12], [17, -12], [18, -9], [22, -8], [25, -9], [28, -13], [32, -19]];
/** The same at a hall's southern end, seen from behind: rows from the row where its highest edge is drawn, plus the walls' height. */
export const SOUTH_GROUP: Point[] = [[0, 11], [2, 10], [3, 3], [6, 0], [10, 0], [13, 3], [14, 11], [16, 24], [20, 23], [24, 21], [27, 22], [30, 25], [32, 28]];
/** A single shaft in a corner beside a window, 16 wide. */
export const SHAFT: Point[] = GROUP.slice(0, 7).concat([[16, -12]]);

/** A profile put at a wall: x of the wall, row, 1 when the room lies east of it. */
export const at = (p: Point[], x: number, y: number, s: 1 | -1 = 1): Point[] => p.map(([a, b]) => [x + s * a, y + b]);

export interface Shell {
    loops: Point[][]; high: number;
    /** An outline's pieces north of this row, between these columns, reach higher: the wall with the great window. */
    taller?: { x0: number; x1: number; y: number; high: number }[];
    /** Stone for what nobody drew, sides and backs: a back wall from its cornice to its foot, so all four walls of a room are alike. */
    stone: { rect: Rect; layers: '1' | '2' }; black: Rect; room: { w: number; h: number };
    /** Where a front takes its dots from, moved by so much; 'stone' when nobody drew it. */
    from?: (x0: number, x1: number, y: number) => Point | 'stone' | undefined;
    /** Paint of a front that looks north: the same columns, seen at the hall's other end. */
    back?: (x0: number, x1: number) => Rect | undefined;
}

export function shell({ loops, high, taller = [], stone, black, room, from = () => undefined, back = () => undefined }: Shell): Face[] {
    const faces: Face[] = [], BONE = { part: 'bone' as const }, dark = { paint: black, fit: 'stretch' as const, layers: '1' as const, casts: 'solid' as const, ...BONE };
    const top = (x0: number, x1: number, y0: number, y1: number): number => taller.find(t => Math.min(x0, x1) >= t.x0 - 0.1 && Math.max(x0, x1) <= t.x1 + 0.1 && Math.max(y0, y1) <= t.y + 0.1)?.high ?? high;
    const edges = loops.flatMap(l => l.map((p, k) => [p, l[(k + 1) % l.length]] as [Point, Point])).filter(([p, q]) => p[0] !== q[0] || p[1] !== q[1]);
    const inside = (x: number, y: number): boolean => { let n = 0; for (const [p, q] of edges) if ((p[0] > x) !== (q[0] > x) && y > p[1] + (q[1] - p[1]) * (x - p[0]) / (q[0] - p[0])) n++; return n % 2 === 1; };
    edges.forEach(([p, q], n) => {
        if (p[0] === q[0]) {                                     // a side: stone, in pieces as wide as its paint
            const x = p[0], a = Math.min(p[1], q[1]), b = Math.max(p[1], q[1]), east = inside(x + 0.01, (a + b) / 2), H = top(x, x, a, b), wide = Math.max(1, Math.round((b - a) / 32)), [rx, ry, rw, rh] = stone.rect;
            for (let k = 0; k < wide; k++) { const u = a + (b - a) * k / wide, v = a + (b - a) * (k + 1) / wide, c: Corner[] = [[x, v, H], [x, u, H], [x, u, 0], [x, v, 0]], w = Math.max(8, Math.min(32, Math.round(v - u)));
                faces.push({ id: `wall-${x}-${n}-${k}`, corners: (east ? c : [c[1], c[0], c[3], c[2]]) as Face['corners'], paint: [rx + (k * 32) % Math.max(32, rw - 31), ry, w, rh], fit: 'stretch', layers: stone.layers, ...BONE }); }
            return;
        }
        const [l, r] = p[0] < q[0] ? [p, q] : [q, p], m = (l[0] + r[0]) / 2, y = (l[1] + r[1]) / 2, H = top(l[0], r[0], l[1], r[1]);
        if (inside(m, y + 0.01)) { const moved = from(l[0], r[0], y), c: Face['corners'] = [[...l, H], [...r, H], [...r, 0], [...l, 0]];
            faces.push({ id: `wall-${l[0]}-${Math.round(y)}-${n}`, corners: c, ...(moved === 'stone' ? { paint: stone.rect, fit: 'stretch' as const, layers: stone.layers } : { layers: '12' as const, ...(moved ? { moved } : {}) }), ...BONE }); }
        else faces.push({ id: `wall-${l[0]}-${Math.round(y)}-${n}-back`, corners: [[...r, H], [...l, H], [...l, 0], [...r, 0]], paint: back(l[0], r[0]) ?? stone.rect, fit: 'stretch', layers: back(l[0], r[0]) ? '1' : stone.layers, ...BONE });
    });
    /* Lids: between two columns of the plan where its outline turns, rock lies between every second pair of edges. */
    const xs = [...new Set([-96, 0, room.w, room.w + 96, ...edges.flat().map(c => c[0]), ...taller.flatMap(t => [t.x0, t.x1])])].sort((a, b) => a - b), END = room.h + high + 32;
    type Cut = [number, number];                                 // the rows of an edge at the two sides of a strip
    /* Strips without an outline between them are one. */
    for (let k = 0; k + 1 < xs.length; k++) {
        const [a, b] = [xs[k], xs[k + 1]], m = (a + b) / 2, row = ([p, q]: [Point, Point], x: number): number => p[1] + (q[1] - p[1]) * (x - p[0]) / (q[0] - p[0]);
        const cuts: Cut[] = edges.filter(([p, q]) => Math.min(p[0], q[0]) <= a && Math.max(p[0], q[0]) >= b && p[0] !== q[0]).sort((e, f) => row(e, m) - row(f, m)).map(e => [row(e, a), row(e, b)]);
        const all: Cut[] = [[-64, -64], ...cuts, [END, END]];
        for (let n = 0; n + 1 < all.length; n += 2) {
            const [n0, n1] = all[n], [s0, s1] = all[n + 1], t = n === 0 ? taller.find(t => a >= t.x0 && b <= t.x1) : undefined, H = t && cuts.length ? t.high : high, lap = 0.3;
            const put = (ya: Cut, yb: Cut, drawn: boolean): void => { if (Math.max(yb[0] - ya[0], yb[1] - ya[1]) < 0.1) return; faces.push({ id: `top-${a}-${Math.round(ya[0])}-${n}`, corners: [[a - lap, ya[0], H], [b + lap, ya[1], H], [b + lap, yb[1], H], [a - lap, yb[0], H]], ...(drawn && a >= 0 && b <= room.w ? { layers: '1' as const, casts: 'solid' as const, ...BONE } : dark) }); };
            /* The drawing begins at row 0 and ends with the map. */
            const stops = [H, ...Array.from({ length: 8 }, (_, q) => H + 192 * (q + 1)).filter(v => v < room.h + H), room.h + H], clip = (v: number, [p, q]: Cut): Cut => [Math.max(p, v), Math.max(q, v)], low = (v: number, [p, q]: Cut): Cut => [Math.min(p, v), Math.min(q, v)];
            let from: Cut = [n0, n1]; const to: Cut = [s0, s1];
            stops.forEach((v, q) => { const e = low(v, to); put(from, e, q > 0); from = clip(v, from); if (from[0] > to[0]) from[0] = to[0]; if (from[1] > to[1]) from[1] = to[1]; });
            put(from, to, false);
        }
    }
    /* Where a taller wall ends, its side stands over the lower ones. */
    for (const t of taller) for (const [x, west] of [[t.x0, true], [t.x1, false]] as const) { const c: Corner[] = [[x, -64, t.high], [x, t.y, t.high], [x, t.y, high], [x, -64, high]]; faces.push({ id: `top-${x}-side`, corners: (west ? c : [c[1], c[0], c[3], c[2]]) as Face['corners'], ...dark }); }
    return faces;
}

/** A piece of a wall that runs north to south: its plane, 1 when it looks east, its rows, and how high it begins (over a door). */
export interface Span { x: number; s: 1 | -1; a: number; b: number; from: number }
/** Such walls with the back wall's own texture, whole and at its own scale (the owner, 2027-01-02: no textures of ours; the northern wall's, or the drawn side's where the game has one). Neighbours become one face, so that the pattern runs through. */
export function sides(id: string, spans: Span[], high: number, paint: Rect, layers: '1' | '2'): Face[] {
    const runs: Span[] = []; for (const q of [...spans].sort((p, q) => p.x - q.x || p.s - q.s || p.from - q.from || p.a - q.a)) { const l = runs.at(-1); if (l && l.x === q.x && l.s === q.s && l.from === q.from && q.a <= l.b + 0.6 && q.b - l.a <= 480) l.b = Math.max(l.b, q.b); else runs.push({ ...q }); }
    return runs.map(({ x, s, a, b, from }) => { const c: Corner[] = [[x, b, high], [x, a, high], [x, a, from], [x, b, from]]; return { id: `${id}-${x}-${Math.round(a)}-${s > 0 ? 'e' : 'w'}`, corners: (s > 0 ? c : [c[1], c[0], c[3], c[2]]) as Face['corners'], paint, layers, part: 'bone' as const }; });
}
