// Bodies for shape.json's `faces` (docs/renderer/faces.md), for the programs that write a room: out/renderer/rooms/<room>/gen.mts.
// x to the east, y the row of the ground (to the south), z up. Every face is given as one sees it from outside.
import type { Corner, Face, Point, Rect } from './shape.mts';

export type Paint = Rect | { rect?: Rect; layers?: Face['layers']; fit?: Face['fit'] };
export type More = Pick<Face, 'casts' | 'takes' | 'layers'>;

export function face(id: string, corners: [Corner, Corner, Corner, Corner], paint?: Paint, more: More = {}): Face {
    const p = Array.isArray(paint) ? { rect: paint } : paint ?? {};
    return { id, corners, ...more, ...(p.rect ? { paint: p.rect } : {}), ...(p.layers ? { layers: p.layers } : {}), ...(p.fit ? { fit: p.fit } : {}) };
}

/** A cuboid from (x0, y0) to (x1, y1), z0 up to z1; only the sides that have a paint. */
export interface Sides { south?: Paint; north?: Paint; west?: Paint; east?: Paint; top?: Paint }
export function box(id: string, [x0, y0, x1, y1]: [number, number, number, number], z0: number, z1: number, s: Sides, more: More = {}): Face[] {
    const out: Face[] = [], add = (k: keyof Sides, c: [Corner, Corner, Corner, Corner]): void => { if (s[k]) out.push(face(`${id}-${k}`, c, s[k], k === 'top' ? more : { layers: more.layers })); };
    add('south', [[x0, y1, z1], [x1, y1, z1], [x1, y1, z0], [x0, y1, z0]]);
    add('north', [[x1, y0, z1], [x0, y0, z1], [x0, y0, z0], [x1, y0, z0]]);
    add('west', [[x0, y0, z1], [x0, y1, z1], [x0, y1, z0], [x0, y0, z0]]);
    add('east', [[x1, y1, z1], [x1, y0, z1], [x1, y0, z0], [x1, y1, z0]]);
    add('top', [[x0, y0, z1], [x1, y0, z1], [x1, y1, z1], [x0, y1, z1]]);
    return out;
}

/** The skin between two lines of equally many points: `up` its upper edge, `low` its lower one, from left to right as one sees it. A paint is laid across piece by piece. */
export function skin(id: string, up: Corner[], low: Corner[], paint: (i: number) => Paint | undefined, more: More = {}): Face[] {
    if (up.length !== low.length) throw new Error(`${id}: two lines of ${up.length} and ${low.length} points`);
    return up.slice(1).map((_, i) => face(`${id}-${i}`, [up[i], up[i + 1], low[i + 1], low[i]], paint(i), more));
}

/** Points on a circle seen from above, from the west over the south to the east (`from` 180, `to` 0 degrees; 270 is the north). */
export function round(x: number, y: number, rx: number, ry: number, n: number, from = 180, to = 0): Point[] {
    return Array.from({ length: n + 1 }, (_, i) => { const a = (from + (to - from) * i / n) * Math.PI / 180; return [x + rx * Math.cos(a), y + ry * Math.sin(a)] as Point; });
}

/** An upright column: its southern half shows its own paint, from the left edge to the right one; the northern half has it once more. */
export function column(id: string, x: number, y: number, r: number, z0: number, z1: number, paint: Rect, more: More = {}, n = 8, top = r): Face[] {
    const half = (north: boolean): Face[] => {
        const low = round(x, y, r, r, n, north ? 0 : 180, north ? -180 : 0), up = round(x, y, top, top, n, north ? 0 : 180, north ? -180 : 0);
        /* As wide a strip of the paint as one sees of this piece from the front. */
        const at = (i: number): number => paint[0] + paint[2] * (1 - Math.cos(Math.PI * i / n)) / 2;
        return skin(`${id}-${north ? 'n' : 's'}`, up.map(([a, b]): Corner => [a, b, z1]), low.map(([a, b]): Corner => [a, b, z0]),
            i => ({ rect: [Math.floor(at(i)), paint[1], Math.max(1, Math.round(at(i + 1)) - Math.floor(at(i))), paint[3]], fit: 'stretch' }), more);
    };
    return [...half(false), ...half(true)];
}

/** A body from the drawing itself: `row(x, y)` is how far south the surface lies that the dot (x, y) shows, so its height is row - y; the dots keep their place, only their depth is new. `xs` and `ys`
 *  are the lines of the net, close together where the depth bends. Where `row` jumps, both sides end on what stands further south: no gaps. For statues, wagons, whatever is no cuboid. */
export function relief(id: string, xs: number[], ys: number[], row: (x: number, y: number) => number, more: More = {}, leave: (x: number, y: number) => boolean = () => false): Face[] {
    const at = (x: number, y: number): Corner => { const r = Math.max(...[-0.02, 0.02].flatMap(dx => [-0.02, 0.02].map(dy => row(x + dx, y + dy)))); return [x, r, r - y]; };
    return ys.slice(1).flatMap((low, j) => xs.slice(1).flatMap((b, i) => {
        const a = xs[i], up = ys[j];
        return leave((a + b) / 2, (up + low) / 2) ? [] : [face(`${id}-${a}-${up}`, [at(a, up), at(b, up), at(b, low), at(a, low)], undefined, more)];
    }));
}
