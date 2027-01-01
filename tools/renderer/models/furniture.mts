// Furniture as bodies of their own: bookcase, table, chair, crate, barrel, banner (docs/3d-models/furniture.md). Pure: no room is known here, no ROM is read.
// A body stands at the place `at` where its drawing begins (upper left dot of its first tile) and at `up`, the height of what it stands on. A dot of it, `u` east, `v` south and `z` high, is drawn at column u, row v - z
// of the drawing: that gives every number below. What the camera sees shows the live drawing at its own place; the sides nobody painted get a piece of the same drawing.
import type { Corner, Face, Point, Rect } from '../rooms/shape.mts';

type Look = Partial<Pick<Face, 'paint' | 'moved' | 'fit' | 'layers' | 'air' | 'casts'>>;
type P = [number, number, number];
/** `layers`: where its own drawing is. `from`: where the same drawing stands whole, if something hides a part of this one. `id` begins the names of its faces. */
export interface Place { id: string; at: Point; up?: number; layers?: '1' | '2' | '12'; from?: Point; fromLayers?: '1' | '2' | '12' }

const WIDGET = { part: 'widget' as const };
/** Puts pieces of one body into the room. */
function body({ id, at: [x, y], up = 0, layers = '1', from, fromLayers = '1' }: Place): { faces: Face[]; put: (name: string, c: P[], look?: Look) => void; seen: Look; paint: (r: Rect) => Look } {
    const faces: Face[] = [], seen: Look = from ? { moved: [from[0] - x, from[1] - y], layers: fromLayers } : { layers }, [fx, fy] = from ?? [x, y];
    return { faces, seen, paint: ([u, v, w, h]) => ({ paint: [fx + u, fy + v, w, h], fit: 'stretch', layers: from ? fromLayers : layers }),
        put: (name, c, look = seen) => { faces.push({ id: `${id}-${name}`, corners: c.map(([u, v, z]): Corner => [x + u, y + v + up, z + up]) as Face['corners'], casts: 'solid', ...WIDGET, ...look }); } };
}
/** An upright piece from p to q (a stands left of b for whoever looks at it from outside). */
const wall = (a: Point, b: Point, z0: number, z1: number): P[] => [[...a, z1], [...b, z1], [...b, z0], [...a, z0]];
const flat = (u0: number, v0: number, u1: number, v1: number, z: number): P[] => [[u0, v0, z], [u1, v0, z], [u1, v1, z], [u0, v1, z]];
/** A block: its front and its top as drawn, the other sides in `side`. */
function block(b: ReturnType<typeof body>, name: string, [u0, v0, u1, v1]: [number, number, number, number], z0: number, z1: number, side: Look, front: Look = b.seen, top: Look = b.seen): void {
    b.put(`${name}-front`, wall([u0, v1], [u1, v1], z0, z1), front), b.put(`${name}-west`, wall([u0, v0], [u0, v1], z0, z1), side), b.put(`${name}-east`, wall([u1, v1], [u1, v0], z0, z1), side);
    b.put(`${name}-back`, wall([u1, v0], [u0, v0], z0, z1), side), b.put(`${name}-top`, flat(u0, v0, u1, v1, z1), top);
}

/** 32 wide, 16 deep, 16 high, corner forward: its top is the diamond as drawn. */
export const CRATE = { wide: 32, deep: 16, high: 16, rows: 32 };
export function crate(p: Place): Face[] {
    const b = body(p), W: Point = [0, 24], S: Point = [16, 32], E: Point = [32, 24], N: Point = [16, 16], H = CRATE.high, { moved: [mx, my] = [0, 0], ...on } = b.seen;
    b.put('sw', wall(W, S, 0, H)), b.put('se', wall(S, E, 0, H));
    /* Nobody painted the two sides behind. Each is drawn as steep as the one in front of it, half a crate away. */
    b.put('ne', wall(E, N, 0, H), { ...on, moved: [mx - 16, my + 8] }), b.put('nw', wall(N, W, 0, H), { ...on, moved: [mx + 16, my + 8] });
    b.put('top', [[...N, H], [...E, H], [...S, H], [...W, H]]);
    return b.faces;
}

/** 16 wide, upright: three rings of eight corners, widest in the middle. */
export const BARREL = { wide: 16, high: 15, rows: 31 };
const around = (a: number, b: number): Point[] => [[-a, -b / 2], [-a, b / 2], [-a / 2, b], [a / 2, b], [a, b / 2], [a, -b / 2], [a / 2, -b], [-a / 2, -b]].map(([u, v]) => [Math.round(8 + u), Math.round(26 + v)]);
/** `low`: the layer its lower half is on, where the front one shows the lid of the next barrel in the row. */
export function barrel(p: Place, low?: '1' | '2'): Face[] {
    const b = body(p), ring = [around(6, 5), around(8, 5), around(7, 5)], z = [0, 7, BARREL.high], stave = low ? { ...b.paint([5, 18, 6, 8]), layers: low } : b.paint([5, 18, 6, 8]), front = low ? { ...b.seen, layers: low } : b.seen;
    for (let n = 0; n < 2; n++) for (let k = 0; k < 8; k++) { const j = (k + 1) % 8, [a, c, e, f] = [ring[n + 1][k], ring[n + 1][j], ring[n][j], ring[n][k]]; b.put(`${n}-${k}`, [[...a, z[n + 1]], [...c, z[n + 1]], [...e, z[n]], [...f, z[n]]], k >= 1 && k <= 3 ? front : stave); }
    for (const [k, q] of [[0, 7, 2, 1], [7, 6, 3, 2], [6, 5, 4, 3]].entries()) b.put(`lid-${k}`, q.map((n): P => [...ring[2][n], BARREL.high]));
    return b.faces;
}

/** A barrel on its side, its head to the south. `at`: the middle of its head in the drawing, `foot`: the row its pile stands on; `long`: as far as the wall behind leaves room. `stave`: a piece of its wood above the head. */
export function lying({ id, at: [x, y], up = 0, layers = '1' }: Place, foot: number, long: number, stave: Rect = [x - 4, y - 8, 8, 3], r = 7): Face[] {
    const faces: Face[] = [], z = foot - y, o = Array.from({ length: 8 }, (_, k): Point => { const t = (k + 0.5) * Math.PI / 4; return [Math.round(x + r * 1.08 * Math.cos(t)), Math.round(z + r * 1.08 * Math.sin(t))]; }), F = foot + up;
    const put = (name: string, corners: Corner[], look: Look): void => { faces.push({ id: `${id}-${name}`, corners: corners as Face['corners'], casts: 'solid', layers, ...WIDGET, ...look }); };
    const at = (k: number, v: number): Corner => [o[k & 7][0], v, Math.max(0, o[k & 7][1]) + up];
    for (const [k, q] of [[3, 2, 5, 4], [2, 1, 6, 5], [1, 0, 7, 6]].entries()) put(`head-${k}`, q.map(c => at(c, F)), {});
    for (let k = 0; k < 8; k++) put(`stave-${k}`, [at(k + 1, F - long), at(k, F - long), at(k, F), at(k + 1, F)], { paint: stave, fit: 'stretch' });
    return faces;
}

/** `wide` and `books` (rows of books) in tiles: a board 16 deep on top, 16 high for each row of books. Without `front` only the board is seen: a wall hides the rest. */
export const SHELF = 16;
export function bookcase(p: Place, wide: number, books: number, front = true): Face[] {
    const b = body(p), H = Math.max(1, books) * SHELF, W = wide * 16, foot = SHELF + H;
    block(b, 'case', [0, foot - SHELF, W, foot], 0, H, b.paint([2, 3, 12, 10]), front ? b.seen : b.paint([2, 3, 12, 10]));
    return b.faces;
}

/** A table 16 high. `deep`: rows of its top in tiles. `cloth`: closed all round to the floor; otherwise four legs and a rail. `cells`: the layer its top is drawn on, tile by tile. */
export const TABLE = 16;
export function table(p: Place, wide: number, deep: number, cloth: boolean, cells: (i: number, j: number) => '1' | '2', front = true): Face[] {
    const b = body(p), W = wide * 16, D = deep * 16, H = TABLE, v0 = H, v1 = D + H, wood = b.paint([1, 17 % Math.max(16, D - 4), 14, 3]);
    for (let j = 0; j < deep; j++) for (let i = 0; i < wide; i++) b.put(`top-${i}-${j}`, flat(i * 16, v0 + j * 16, i * 16 + 16, v0 + j * 16 + 16, H), { layers: cells(i, j) });
    if (cloth) {
        const drape: Look = { paint: [p.at[0] + 16, p.at[1] + D, 32, 16], fit: 'straight', layers: '12' };
        b.put('front', wall([0, v1], [W, v1], 0, H), { layers: '12' }), b.put('west', wall([0, v0], [0, v1], 0, H), drape), b.put('east', wall([W, v1], [W, v0], 0, H), drape), b.put('back', wall([W, v0], [0, v0], 0, H), drape);
        return b.faces;
    }
    const rail: P[][] = [wall([0, v1], [W, v1], H - 3, H), wall([0, v0], [0, v1], H - 3, H), wall([W, v1], [W, v0], H - 3, H), wall([W, v0], [0, v0], H - 3, H)];
    rail.forEach((c, k) => { if (front || k) b.put(`rail-${k}`, c, wood); });
    for (const [u, v] of [[2, v0 + 1], [W - 5, v0 + 1], ...front ? [[2, v1 - 4], [W - 5, v1 - 4]] : []]) for (const [k, c] of [wall([u, v + 3], [u + 3, v + 3], 0, H - 3), wall([u, v], [u, v + 3], 0, H - 3), wall([u + 3, v + 3], [u + 3, v], 0, H - 3), wall([u + 3, v], [u, v], 0, H - 3)].entries()) b.put(`leg-${u}-${v}-${k}`, c, wood);
    return b.faces;
}

/** Which way somebody on it looks. `throne` is the stone one, 32 wide. */
export type Sits = 'south' | 'north' | 'east' | 'west' | 'throne';
/** A seat 8 high, its back up to 24. */
export const SEAT = 8;
/** `whole`: its legs are drawn too, no table hides them. */
export function chair(p: Place, sits: Sits, whole = true): Face[] {
    const b = body(p), H = SEAT, wood = b.paint([4, 17, 8, 4]), legs = b.paint([1, 23, 14, 8]);
    if (sits === 'south') {
        b.put('seat', flat(0, 24, 16, 31, H)), b.put('legs', wall([0, 31], [16, 31], 0, H));
        for (const [n, c] of [['west', wall([1, 24], [1, 31], 0, H)], ['east', wall([15, 31], [15, 24], 0, H)], ['under', wall([16, 24], [0, 24], 0, H)]] as [string, P[]][]) b.put(n, c, legs);
        const back = b.paint([0, 0, 16, 16]);
        b.put('back', wall([0, 24], [16, 24], H, 24)), b.put('behind', wall([16, 22], [0, 22], 0, 24), back);
        for (const [n, u] of [['post-w', 0], ['post-e', 16]] as const) b.put(n, u ? wall([u, 24], [u, 22], 0, 24) : wall([u, 22], [u, 24], 0, 24), wood);
        b.put('edge', flat(0, 22, 16, 24, 24), wood);
    } else if (sits === 'north') {
        b.put('back', wall([0, 30], [16, 30], 0, 30));                                        // the back hides the seat
        b.put('front', wall([16, 28], [0, 28], 9, 30), b.paint([0, 0, 16, 20])), b.put('edge', flat(0, 28, 16, 30, 30), b.paint([5, 2, 6, 4]));
        for (const [n, u] of [['post-w', 0], ['post-e', 16]] as const) b.put(n, u ? wall([u, 30], [u, 28], 0, 30) : wall([u, 28], [u, 30], 0, 30), b.paint([1, 2, 2, 16]));
        b.put('seat', flat(1, 20, 15, 28, 9), b.paint([4, 5, 8, 6]));
        for (const [n, c] of [['west', wall([1, 20], [1, 28], 0, 9)], ['east', wall([15, 28], [15, 20], 0, 9)], ['legs', wall([15, 20], [1, 20], 0, 9)]] as [string, P[]][]) b.put(n, c, b.paint([1, 21, 14, 7]));
    } else if (sits === 'throne') {
        /* Of stone, 20 wide in its two tiles: the back from row 4, the seat from row 26, its feet in row 41 or behind a table. */
        const stone = b.paint([8, 26, 16, 5]), back = b.paint([6, 4, 20, 22]);
        b.put('back', wall([6, 34], [26, 34], H, 30)), b.put('behind', wall([26, 31], [6, 31], H, 30), back), b.put('low', wall([26, 31], [6, 31], 0, H), stone);
        for (const [n, u] of [['side-w', 6], ['side-e', 26]] as const) b.put(n, u > 16 ? wall([u, 34], [u, 31], 0, 22) : wall([u, 31], [u, 34], 0, 22), stone), b.put(`${n}-seat`, u > 16 ? wall([u, 41], [u, 34], 0, H) : wall([u, 34], [u, 41], 0, H), stone);
        b.put('seat', flat(6, 34, 26, 41, H)), b.put('legs', wall([6, 41], [26, 41], 0, H), whole ? b.seen : stone);
    } else {
        /* Seen from its side: the back is one post wide, and goes as deep as the seat. */
        const east = sits === 'east', B = east ? 2 : 14, u0 = east ? 2 : 0, u1 = east ? 16 : 14, post = b.paint([east ? 2 : 13, 2, 1, 12]);
        b.put('seat', flat(u0, 23, u1, 31, H)), b.put('legs', wall([u0, 31], [u1, 31], 0, H)), b.put('far', wall([u1, 23], [u0, 23], 0, H), b.paint([u0, 23, 14, 8]));
        b.put('west', wall([u0, 23], [u0, 31], 0, H), b.paint([2, 23, 12, 8])), b.put('east', wall([u1, 31], [u1, 23], 0, H), b.paint([2, 23, 12, 8]));
        /* Two posts with a board between them. */
        for (const v of [23, 29]) for (const [k, c] of [wall([B - 1, v + 2], [B + 1, v + 2], H, 24), wall([B - 1, v], [B - 1, v + 2], H, 24), wall([B + 1, v + 2], [B + 1, v], H, 24), wall([B + 1, v], [B - 1, v], H, 24)].entries()) b.put(`post-${v}-${k}`, c, post);
        for (const [n, c] of [['board-w', wall([B, 25], [B, 29], 14, 23)], ['board-e', wall([B, 29], [B, 25], 14, 23)]] as [string, P[]][]) b.put(n, c, wood);
    }
    return b.faces;
}

/** How far a banner hangs before its wall, at `u` of its 32 dots and `row` below its rod: flat above, in folds below. */
export const fold = (u: number, row: number): number => 2 + Math.round(Math.min(1, row / 24) * (1.6 + 1.6 * Math.cos(u / 32 * Math.PI * 3)));
/** A small thing that lies or stands on a table: an upright piece of its drawing. `row`: its lowest dot in the drawing. */
export const popUp = (id: string, [x, y, w, h]: Rect, row: number, up: number, layers: '1' | '2' = '1'): Face => ({ id, corners: [[x, row + up, up + row - y], [x + w, row + up, up + row - y], [x + w, row + up, up + row - y - h], [x, row + up, up + row - y - h]], layers, casts: 'bars', ...WIDGET });

/** A shaft with a raised stone rim, 48 wide, with steps down from the gap in its side: the way into a castle's cellars. `gap`: on which side one walks in. `floor`: a whole tile of the paving round it. */
export const RIM = 9;
export function shaft(p: Place, gap: 'west' | 'east', floor: Point, black: Rect): Face[] {
    const b = body(p), Z = RIM, deep = p.up > 1 ? 1 - p.up : -28 /* the ground goes on below a raised floor: it must not show in the shaft */, east = gap === 'east', S = 41, band = b.paint([12, 7, 24, 6]), dark: Look & { black?: boolean } = { paint: black, fit: 'stretch', layers: '1', black: true }, edge = b.paint([1, 8, 5, 5]);
    const top = (n: string, u0: number, r0: number, u1: number, r1: number): void => b.put(`rim-${n}`, flat(u0, r0 + Z, u1, r1 + Z, Z)), side = (n: string, u0: number, v0: number, v1: number, look: Look, z0 = 0, z1 = Z): void => { b.put(`${n}-out`, n[0] === 'w' ? wall([u0, v0], [u0, v1], z0, z1) : wall([u0, v1], [u0, v0], z0, z1), look); };
    top('n', 0, 0, 48, 6);
    for (const [n, u, is] of [['w', 0, !east], ['e', 41, east]] as const) for (const [k, r0, r1] of is ? [[0, 6, 16], [1, 25, 32]] : [[0, 6, 32]]) {
        top(`${n}${k}`, u, r0, u + 7, r1);
        const v0 = (k ? r0 : 0) + Z, v1 = r1 + Z + (r1 === 32 ? 6 : 0); side(`${n}${k}`, n === 'w' ? 0 : 48, v0, v1, band);
        b.put(`in-${n}${k}`, n === 'w' ? wall([7, r1 + Z], [7, r0 + Z], 0, Z) : wall([41, r0 + Z], [41, r1 + Z], 0, Z), band);
        if (is) b.put(`jamb-${n}${k}`, k ? wall([u + 7, r0 + Z], [u, r0 + Z], 0, Z) : wall([u, r1 + Z], [u + 7, r1 + Z], 0, Z), edge);
    }
    b.put('back', wall([48, Z], [0, Z], 0, Z), band), b.put('in-n', wall([7, 6 + Z], [41, 6 + Z], 0, Z));
    top('s', 0, 32, 48, 38), b.put('front', wall([0, 38 + Z], [48, 38 + Z], 0, Z)), b.put('in-s', wall([41, S], [7, S], 0, Z), band);
    /* The shaft itself is black; three steps lead down from the gap. */
    for (const [n, c] of [['n', wall([7, 6 + Z], [41, 6 + Z], deep, 0)], ['w', wall([7, S], [7, 6 + Z], deep, 0)], ['e', wall([41, 6 + Z], [41, S], deep, 0)], ['s', wall([41, S], [7, S], deep, 0)], ['floor', flat(7, 6 + Z, 41, S, deep)]] as [string, P[]][]) b.put(`dark-${n}`, c, dark);
    for (let k = 0; k < 3; k++) { const z = -5 * (k + 1), a = east ? 41 - 7 * (k + 1) : 7 + 7 * k, e = a + 7; b.put(`step-${k}`, flat(a, 25, e, 34, z), edge), b.put(`riser-${k}`, east ? wall([e, 25], [e, 34], z, z + 5) : wall([a, 34], [a, 25], z, z + 5), edge), b.put(`cheek-${k}`, wall([a, 34], [e, 34], deep, z), dark); }
    /* The paving goes on up to the rim. */
    const ground: Look = { paint: [...floor, 16, 16], layers: '2' };
    for (const [n, u0, v0, u1, v1] of [['n', 0, 0, 48, 15], ['w', 0, 15, 7, S], ['e', 41, 15, 48, S], ['s', 0, S, 48, 48]] as [string, number, number, number, number][]) b.put(`floor-${n}`, flat(u0, v0, u1, v1, 0), ground);
    return b.faces.map(f => ({ ...f, part: 'bone' as const }));
}

/** A heap as a mound: every dot stays where it is drawn, and rises the more the further inside the heap it lies. `on`: is a dot heap? `up`: the height of the floor under a dot. Nodes `step` dots apart. */
export const HEAP = 22;
export function heap(id: string, [x, y, w, h]: Rect, on: (x: number, y: number) => boolean, up: (x: number, row: number) => number, layers: '1' | '2' | '12' = '12', step = 8): Face[] {
    const faces: Face[] = [], high = (u: number, r: number): number => {
        if (!on(Math.min(x + w - 1, u), r)) return 0;
        const far = (du: number, dr: number): number => { let n = 0; while (n < HEAP * 1.5 && on(u + du * n, r + dr * n)) n++; return n; };
        return Math.round(Math.min(HEAP, 0.8 * far(0, 1), 1.1 * far(-1, 0) + 1, 1.1 * far(1, 0) + 1));
    };
    const at = (u: number, r: number): Corner => { const z = high(u, Math.min(y + h - 1, r)) + up(u, r); return [u, r + z, z]; };
    for (let r = y; r < y + h; r += step) for (let u = x; u < x + w; u += step) {
        const q: [number, number][] = [[u, r], [u + step, r], [u + step, r + step], [u, r + step]]; let some = false;
        for (let k = 0; k < step * step && !some; k++) some = on(u + k % step, r + (k / step | 0));
        if (!some) continue;
        const c = q.map(([a, b]) => at(a, b)) as Face['corners']; faces.push({ id: `${id}-${u}-${r}`, corners: c, layers, ...WIDGET });
        /* Behind its crest it falls to the floor. */
        if (!on(u + step / 2, r - 1) && Math.max(c[0][2], c[1][2]) > 2) { const z0 = up(u, r); faces.push({ id: `${id}-back-${u}-${r}`, corners: [c[1], c[0], [c[0][0], c[0][1] - 4, z0], [c[1][0], c[1][1] - 4, z0]], paint: [u, r + step, step, step], fit: 'stretch', layers, ...WIDGET }); }
    }
    return faces;
}
