// Things cut out of the drawing dot by dot and laid on a few exact planes (docs/renderer/faces.md, "Cutouts"), for the programs that write a room's shape.json.
//
// A cart, a cage or a tub lies on both layers, tile by tile as it happened to fit. On the sheets each layer bends on its own net, and the thing is torn along its tiles. Here a thing is
// 1. a mask: its own dots on BG1 and on BG2, told from the floor by colour, 2. a few planes that say how far south each dot lies, 3. faces: the mask in strips on those planes.
// Coordinates are those of the room. `z` is the row of the ground below a dot, so the dot is `z - y` high.
import type { Corner, Face, Rect } from './shape.mts';
import type { Pic, Room } from './room.mts';

/** One layer's dots of a thing: 1 its own, 2 nothing drawn (a strip may run over it), 0 somebody else's. */
export interface Mask { x: number; y: number; w: number; h: number; dots: Uint8Array }
export type Dots = (x: number, y: number) => boolean;
/** A part on one plane: which dots, how far south each lies. `bands`: a round part, in upright strips so wide that each is flat. `below`: goes on for so many dots under the parts named before it. */
export interface Part { is: Dots; z: (x: number, y: number) => number; bands?: number; below?: number; casts?: Face['casts'] }

const colour = (p: Pic, i: number): number => p.data[i * 4 + 3] ? p.data[i * 4] << 16 | p.data[i * 4 + 1] << 8 | p.data[i * 4 + 2] : -1;

/** The colours of the floor, from places where nothing else is. */
export function floorColours(r: Room, places: Rect[]): Set<number> {
    const out = new Set<number>();
    for (const [x, y, w, h] of places) for (let j = y; j < y + h; j++) for (let i = x; i < x + w; i++) out.add(colour(r.bg2, j * r.w + i));
    return out;
}

/** The dots of a layer within `inside` that are no floor. A colour both have (`both`) goes with what lies round it. `hidden`: dots of something that stands before it;
 *  the strips run on under them, or its bars would be slits in what one sees through them. */
export function maskOf(r: Room, layer: 1 | 2, [x, y, w, h]: Rect, inside: Dots, floor: Set<number>, both: Set<number> = new Set(), hidden: Dots = () => false): Mask {
    const p = layer === 1 ? r.bg1 : r.bg2, dots = new Uint8Array(w * h), open: number[] = [], like = new Set<number>();
    for (let k = 0; k < w * h; k++) {
        const px = x + k % w, py = y + (k / w | 0);
        if (px < 0 || py < 0 || px >= r.w || py >= r.h) { dots[k] = 2; continue; }
        const c = colour(p, py * r.w + px);
        if (c < 0 || hidden(px, py)) { dots[k] = 2; continue; }
        if (!inside(px, py)) continue;
        if (both.has(c)) open.push(k); else if (floor.has(c)) like.add(k); else dots[k] = 1;
    }
    for (let round = 0; round < 6 && open.length; round++) {
        const now = open.filter(k => {
            let own = 0;
            for (let dy = -1; dy < 2; dy++) for (let dx = -1; dx < 2; dx++) { const a = k % w + dx, b = (k / w | 0) + dy; if (a >= 0 && b >= 0 && a < w && b < h && dots[b * w + a] === 1) own++; }
            return own >= 3;
        });
        for (const k of now) dots[k] = 1, open.splice(open.indexOf(k), 1);
    }
    /* A highlight in a colour of the floor: what no way over such dots leads out of is its own. */
    for (const first of like) {
        const all = [first];
        let out = false;
        like.delete(first);
        for (let n = 0; n < all.length; n++) {
            const x0 = all[n] % w, y0 = all[n] / w | 0;
            for (const [dx, dy] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) {
                const a = x0 + dx, b = y0 + dy, k = b * w + a;
                if (a < 0 || b < 0 || a >= w || b >= h || !inside(x + a, y + b)) out = true;
                else if (like.has(k)) like.delete(k), all.push(k);
                else if (dots[k] === 0 && !all.includes(k)) out = true;
            }
        }
        if (!out) for (const k of all) dots[k] = 1;
    }
    return { x, y, w, h, dots };
}

/** The mask in strips with straight sides on the surface `z`. No own dot is left out; past a slanting side at most `slack` dots of others come along. */
export function strips(id: string, m: Mask, z: (x: number, y: number) => number, more: Partial<Face> = {}, slack = 1): Face[] {
    type Run = { y: number; a: number; b: number };
    const chains: Run[][] = [], out: Face[] = [], at = (x: number, y: number): number => x < m.x || y < m.y || x >= m.x + m.w || y >= m.y + m.h ? 2 : m.dots[(y - m.y) * m.w + x - m.x];
    let open: Run[][] = [];
    for (let y = m.y; y <= m.y + m.h; y++) {
        const runs: Run[] = [];
        for (let x = m.x, a = -1, b = -1; x <= m.x + m.w; x++) {
            const is = x < m.x + m.w && y < m.y + m.h ? at(x, y) : 0;
            if (is === 1) { if (a < 0) a = x; b = x + 1; }
            else if (is === 0 && a >= 0) runs.push({ y, a, b }), a = -1;
        }
        const next: Run[][] = [];
        for (const run of runs) {
            const above = open.filter(c => c.at(-1)!.a < run.b && c.at(-1)!.b > run.a), beside = above.length === 1 ? runs.filter(q => above[0].at(-1)!.a < q.b && above[0].at(-1)!.b > q.a) : [];
            if (above.length === 1 && beside.length === 1) above[0].push(run), next.push(above[0]);
            else { const c = [run]; chains.push(c), next.push(c); }
        }
        open = next;
    }
    /* How far a side from x0 (top) to x1 (bottom) lets others in; Infinity when it cuts off an own dot. */
    const cost = (c: Run[], from: number, to: number, x0: number, x1: number, left: boolean): number => {
        let sum = 0;
        for (let k = from; k <= to; k++) {
            const s = x0 + (x1 - x0) * (k - from + 0.5) / (to - from + 1), first = left ? Math.ceil(s - 0.5) : Math.ceil(s - 0.5) - 1, own = left ? c[k].a : c[k].b - 1;
            if (left ? first > own : first < own) return Infinity;
            let others = 0;
            for (let x = first; x !== own; x += left ? 1 : -1) if (at(x, c[k].y) === 0) others++;
            if (others > slack) return Infinity;
            sum += others * 4 + Math.abs(first - own);
        }
        return sum;
    };
    const side = (c: Run[], from: number, to: number, left: boolean): [number, number] | null => {
        const p = left ? c[from].a : c[from].b, q = left ? c[to].a : c[to].b;
        let best: [number, number] | null = null, least = Infinity;
        for (let d = -2; d < 3; d++) for (let e = -2; e < 3; e++) { const v = cost(c, from, to, p + d, q + e, left); if (v < least) least = v, best = [p + d, q + e]; }
        return best;
    };
    const corner = (x: number, y: number): Corner => { const g = Math.round(z(x, y)); return [x, g, g - y]; };
    chains.forEach((c, n) => {
        for (let from = 0; from < c.length;) {
            let to = c.length - 1, l = side(c, from, to, true), r = side(c, from, to, false);
            while (!l || !r) to--, l = side(c, from, to, true), r = side(c, from, to, false);
            const y0 = c[from].y, y1 = c[to].y + 1;
            out.push({ id: `${id}-${n}-${from}`, corners: [corner(l[0], y0), corner(r[0], y0), corner(r[1], y1), corner(l[1], y1)], ...more });
            from = to + 1;
        }
    });
    return out;
}

/** A thing's masks on its parts. The first part a dot fits is its own; the ones further back come later. */
export function cutout(id: string, masks: { layer: 1 | 2; mask: Mask }[], parts: Part[]): Face[] {
    return masks.flatMap(({ layer, mask: m }) => {
        const part = new Int16Array(m.w * m.h).fill(-1);
        for (let k = 0; k < part.length; k++) if (m.dots[k] === 1) part[k] = parts.findIndex(p => p.is(m.x + k % m.w, m.y + (k / m.w | 0)));
        return parts.flatMap((p, n) => {
            const far = p.below ?? 0, near = (k: number): boolean => {
                for (let d = 1; d <= far && k - d * m.w >= 0; d++) if (part[k - d * m.w] === n) return true;
                return false;
            };
            const own = Uint8Array.from(m.dots, (v, k) => part[k] === n ? 1 : v === 2 ? 2 : far && part[k] >= 0 && part[k] < n && near(k) ? 1 : 0);
            if (!own.includes(1)) return [];
            const more: Partial<Face> = { layers: layer === 1 ? '1' : '2', takes: true, ...(p.casts ? { casts: p.casts } : {}) };
            if (!p.bands) return strips(`${id}-${n}-${layer}`, { ...m, dots: own }, p.z, more);
            const out: Face[] = [];
            for (let x = 0; x < m.w; x += p.bands) {
                const a = m.x + x, b = Math.min(a + p.bands, m.x + m.w), band = own.map((v, k) => k % m.w >= x && k % m.w < b - m.x ? v : 0);
                const at = (q: number, y: number): number => { const t = (q - a) / (b - a); return p.z(a, y) + (p.z(b, y) - p.z(a, y)) * t; };
                out.push(...strips(`${id}-${n}-${layer}-${x}`, { ...m, dots: band }, at, more, 0));
            }
            return out;
        });
    });
}

/* ---- the things themselves: their planes, from the upper left corner (x, y) of the drawing ---- */

/** The handcart: a box on its corner, 38 high at the rim, its bed 22 high, the wheel at its south-eastern side. 80 x 96 dots. */
export function cartParts(x: number, y: number): Part[] {
    const high = 38, bed = 22, west = [7, 33], south = [34, 57], east = [64, 36], north = [39, 18];
    const line = (a: number[], b: number[]) => (px: number): number => y + a[1] + (px - x - a[0]) * (b[1] - a[1]) / (b[0] - a[0]);
    const sw = line(west, south), se = line(south, east), nw = line(west, north), ne = line(north, east);
    const front = (px: number, py: number): number => (px + 0.5 < x + south[0] ? sw : se)(px + 0.5) - (py + 0.5);      /* above 0: over the front boards' rim */
    const post = (px: number, py: number): boolean => { const u = px - x, v = py - y; return u < 9 || u > 61 || (u > 31 && u < 37 && v > 49) || (u > 44 && u < 49 && v > 42); };
    const back = (px: number, py: number): boolean => py + 0.5 < (px + 0.5 < x + north[0] ? nw : ne)(px + 0.5) + high - bed;
    return [
        { is: (px, py) => px < x + south[0] && (front(px, py) < 0 || post(px, py)), z: px => sw(px) + high },
        { is: (px, py) => px >= x + south[0] && (front(px, py) < 0 || post(px, py)), z: px => se(px) + high },
        { is: (px, py) => !back(px, py), z: (_, py) => py + bed, below: 14, casts: 'solid' },
        { is: px => px < x + north[0], z: px => nw(px) + high, below: 2 },
        { is: () => true, z: px => ne(px) + high, below: 2 },
    ];
}

/** The outline of the cart: the shade below it has its colours. */
export const cartInside = (x: number, y: number): Dots => {
    const hull = [[3, 26], [10, 26], [20, 19], [36, 12], [43, 12], [46, 20], [62, 31], [69, 31], [69, 61], [65, 63], [65, 72], [60, 79], [52, 84], [44, 83], [37, 79], [30, 80], [14, 65], [5, 53], [3, 41]];
    return (px, py) => {
        const u = px + 0.5 - x, v = py + 0.5 - y;
        let is = false;
        for (let i = 0, j = hull.length - 1; i < hull.length; j = i++) if (hull[i][1] > v !== hull[j][1] > v && u < (hull[j][0] - hull[i][0]) * (v - hull[i][1]) / (hull[j][1] - hull[i][1]) + hull[i][0]) is = !is;
        return is;
    };
};

/** The wicker cage: a box on its corner, 32 high and see-through; a bird in it (`bird`) stands upright in the middle. 32 x 64 dots. */
export function cageParts(x: number, y: number, bird: Dots = () => false): Part[] {
    const high = 32, rim = (px: number): number => y + 15 + Math.min(px - x, x + 32 - px);
    return [
        { is: bird, z: () => y + 49 },
        { is: (px, py) => px < x + 16 && py + 0.5 >= rim(px + 0.5), z: px => rim(px) + high },
        { is: (px, py) => px >= x + 16 && py + 0.5 >= rim(px + 0.5), z: px => rim(px) + high },
        { is: () => true, z: (_, py) => py + high, below: 1, casts: 'air' },
    ];
}

/** Something round with a flat top: its middle and half width, the uppermost and the lowest row, how long the top is from north to south. */
export interface Round { cx: number; rx: number; top: number; low: number; deep: number }
const across = (t: Round, px: number): number => Math.sqrt(Math.max(0, 1 - ((px - t.cx) / t.rx) ** 2));
export function roundParts(t: Round): Part[] {
    const ry = t.deep / 2, high = t.low - t.top - t.deep, bow = (px: number): number => t.top + ry + ry * across(t, px);
    return [
        { is: (px, py) => py + 0.5 >= bow(px + 0.5), z: px => bow(px) + high, bands: 4 },
        { is: () => true, z: (_, py) => py + high, below: 2, casts: 'solid' },
    ];
}
/** Its outline: the top is an ellipse, the foot a rounder one, for it gets narrower. */
export const roundInside = (t: Round): Dots => (px, py) => {
    const a = across(t, px + 0.5), y = py + 0.5, ry = t.deep / 2, mid = t.top + ry;
    return Math.abs(px + 0.5 - t.cx) < t.rx + 0.5 && y > mid - ry * a - 1 && y < mid + ry * 0.9 + (t.low - mid - ry * 0.9) * a + 1;
};
/** The outline of the cage. */
export const cageInside = (x: number, y: number): Dots => (px, py) => { const u = px + 0.5 - x, v = py + 0.5 - y, d = Math.min(u, 32 - u); return u > 0 && u < 32 && v > 14.5 - d && v < 48.5 + d; };

/** Somebody or something flat, upright on the row `foot`. */
export const cardParts = (foot: number): Part[] => [{ is: () => true, z: () => foot }];
