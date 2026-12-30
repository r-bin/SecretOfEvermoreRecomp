// The palm of the oasis and of the villages (docs/renderer/props.md, *Palms*) as a body, for a room's gen.mts: a round trunk, and round its top the leaves, each a piece of its own that
// comes towards us, hangs at our side of the trunk or goes back. As one card a palm was a picture; on the sheets of the general rules its crown was a folded cloth and its trunk lay down.
// All of it is on BG1, and every dot stays where the game shows it: only how far south it lies is new (docs/renderer/faces.md, "Cutouts").
import { strips, type Dots, type Mask } from './cutouts.mts';
import type { Room } from './room.mts';
import type { Face, Point } from './shape.mts';

/** A leaf: its outline in the drawing; how far south of the trunk it lies at the crown's middle and at its tip, `long` dots to the side. */
interface Leaf { is: Point[]; from: number; to: number; long: number }
/* The drawing is 64 by 80 dots, its foot in the lowest row. The nearest leaf first; a line between two leaves is the rib of the nearer one. */
const LEFT: Point[] = [[39, 13.4], [35.7, 15], [31.8, 18], [28.2, 19.9], [25.3, 22.6], [23.4, 24.7], [21.6, 27.8], [19.9, 29.7], [18.9, 31.3], [18.9, 34.7]];
const RIGHT: Point[] = [[39, 13.4], [42.8, 15.9], [45.8, 18], [48, 20.1], [50.8, 23], [53.3, 26.1], [55.1, 28.8], [56.1, 31.3]];
const WEST: Point[] = [[35, 13], [32, 12], [26.2, 12], [22.8, 12.9], [20.8, 13.8], [17.8, 14.9], [15.3, 15.9], [13.3, 17.8], [11.2, 19.7]];
const EAST: Point[] = [[39, 11.3], [42, 9.9], [47, 9.9], [51.2, 10.9], [54.1, 12], [57.8, 13], [60.1, 14], [62, 15], [64, 16.4]];
const NORTHWEST: Point[] = [[35, 10.5], [33, 8.4], [31, 7.4], [28.7, 6.8], [22.8, 5.9], [13, 5.9]];
const LEAVES: Leaf[] = [
    { is: [...LEFT, [18.9, 40], [16, 42], [16, 45], [18, 46.5], [20.4, 45.2], [20.4, 43], [23.1, 43], [25, 41], [26.2, 38.4], [28.3, 35], [31, 33], [32.2, 31.4], [33.1, 28.8], [33.1, 26.2], [35, 24.3], [35, 20], [36.2, 18.8], [39, 14.4]], from: 10, to: 26, long: 20 },
    { is: [...RIGHT, [56.1, 35.5], [58.1, 36.2], [58.1, 42], [57, 46], [54.1, 48.2], [48.6, 48.2], [48.6, 46.8], [51.2, 43.4], [52, 41.8], [51, 39.7], [50, 37], [48.9, 35.5], [50, 34.2], [50.1, 33], [47.8, 34], [45.8, 33.2], [43.7, 32.8], [42.8, 31], [41.9, 29.3], [41, 26.1], [40.1, 23.9], [38.9, 23], [38.9, 20.5], [38, 18.8], [37.6, 15.5]], from: 10, to: 26, long: 20 },
    { is: [...WEST, [9, 20], [7.8, 22.2], [7, 24.2], [6, 25.9], [6, 33], [7, 35.9], [9.9, 40.1], [11.2, 40.1], [11.2, 38], [13, 37.2], [13.2, 34.9], [14.1, 34], [17.8, 34], [18.9, 34.7], ...[...LEFT].reverse()], from: 9, to: 19, long: 32 },
    { is: [...EAST, [64, 32.2], [62.8, 32.2], [62, 30.1], [59.9, 30.1], [59.1, 28], [58, 27.6], [58, 25.9], [55.1, 24.9], [53.3, 26.1], ...[...RIGHT].reverse().slice(3)], from: 9, to: 19, long: 28 },
    { is: [...NORTHWEST, [11.8, 7.2], [10.9, 8.4], [10.9, 18.8], [11.2, 19.7], ...[...WEST].reverse()], from: 8, to: 12, long: 28 },
    { is: [...NORTHWEST, [16.8, 5.9], [16.8, 4], [19.9, 0.9], [22.8, -0.1], [31.2, -0.1], [33.9, 0.9], [35.1, 2.6]], from: 6, to: 3, long: 24 },
    { is: [...EAST, [60.9, 14], [59.1, 9.9], [58.1, 8], [57, 5], [54.1, 3], [47, 1.9], [44.8, 2.8], [41.9, 5.9], [40, 9.2]], from: 6, to: 3, long: 24 },
];
/** The trunk: its row, its middle, how thick it is to each side. It leans, and gets thin up in the crown. */
const TRUNK = [[80, 23.4, 7.2], [64, 23.5, 7.4], [48, 25.5, 6.6], [44, 28.4, 5.2], [40, 31.8, 3.4], [36, 33, 2.8], [32, 34.2, 2], [24, 38, 1.8], [18, 37.2, 2.2]];
const STEM: Point[] = [[35, 19.9], [39.1, 19.9], [40.1, 26], [38.1, 29.4], [38.1, 31.4], [36.2, 34], [35.1, 38], [34, 41], [33.1, 41.2], [33.1, 48], [31, 50], [32, 80], [16, 80], [16, 50], [18.9, 45.7], [22, 45.2], [24.9, 45.2], [28.3, 41], [32, 34], [34.1, 32.2], [34.9, 28], [36.2, 26.8], [36.8, 24.3], [35, 21]];
/** So far under what lies before it a piece goes on: the crown is seen from other sides, too, and no light shall come between two leaves. */
const UNDER = 5, EDGE = 3;

const within = (is: Point[], x: number, y: number): boolean => {
    let inside = false;
    for (let i = 0, j = is.length - 1; i < is.length; j = i++) if (is[i][1] > y !== is[j][1] > y && x < (is[j][0] - is[i][0]) * (y - is[i][1]) / (is[j][1] - is[i][1]) + is[i][0]) inside = !inside;
    return inside;
};
const stem = (y: number): number[] => {
    const k = Math.max(1, TRUNK.findIndex(t => t[0] <= y)), a = TRUNK[k - 1], b = TRUNK[k] ?? a, t = a[0] === b[0] ? 0 : Math.min(1, Math.max(0, (a[0] - y) / (a[0] - b[0])));
    return [a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t];
};

/** Which piece each dot of the drawing is: 0.. a leaf, then the trunk, then the dark leaves behind it. */
export const palmPart = (x: number, y: number): number => within(STEM, x, y) ? LEAVES.length : ((n: number) => n < 0 ? LEAVES.length + 1 : n)(LEAVES.findIndex(l => within(l.is, x, y)));

/** The palm whose drawing begins at (x, y); `ground`: how high its foot stands. */
export function palm(id: string, r: Room, [x, y]: Point, ground = 0, more: Partial<Face> = {}): Face[] {
    const w = 64, h = 80, back = LEAVES.length + 1, axis = y + h - 6.5 + ground, part = new Int8Array(w * h).fill(-1), MIDDLE = 37;
    for (let k = 0; k < w * h; k++) if (r.bg1.data[((y + (k / w | 0)) * r.w + x + k % w) * 4 + 3]) part[k] = palmPart(k % w + 0.5, (k / w | 0) + 0.5);
    /* Not at the edge of the drawing: seen from the side, what lies behind a leaf would stand out there as a second one. */
    const inner = (u: number, v: number): boolean => {
        for (let dv = -EDGE; dv <= EDGE; dv++) for (let du = -EDGE; du <= EDGE; du++) if (u + du < 0 || v + dv < 0 || u + du >= w || v + dv >= h || part[(v + dv) * w + u + du] < 0) return false;
        return true;
    };
    const row = (n: number) => (px: number, py: number): number => {
        const u = px - x, v = py - y;
        if (n === back) return axis + 5 - Math.min(8, Math.max(0, v - 14));      /* the heart, and the leaves that hang behind the trunk */
        if (n < LEAVES.length) { const l = LEAVES[n]; return axis + l.from + (l.to - l.from) * Math.min(1, Math.abs(u - MIDDLE) / l.long); }
        const [middle, thick] = stem(v);
        return Math.max(axis + thick * 0.95 * Math.sqrt(Math.max(0, 1 - ((u - middle) / thick) ** 2)), py + ground);
    };
    const out: Face[] = [];
    for (let n = 0; n <= back; n++) {
        const near: Dots = (u, v) => {
            for (let dv = -UNDER; dv <= UNDER; dv++) for (let du = -UNDER; du <= UNDER; du++) if (du * du + dv * dv <= UNDER * UNDER && u + du >= 0 && v + dv >= 0 && u + du < w && v + dv < h && part[(v + dv) * w + u + du] === n) return true;
            return false;
        };
        const dots = part.map((q, k) => q === n ? 1 : q < 0 ? 0 : q < n && inner(k % w, k / w | 0) && near(k % w, k / w | 0) ? 1 : 0), z = row(n);
        const wide = n === LEAVES.length ? 2 : 4, layer: Partial<Face> = { layers: '1', takes: true, casts: n === LEAVES.length ? 'solid' : 'air', part: 'widget', ...more };
        /* Upright strips so narrow that each is flat; its edges lie on the leaf's own line, so two of them meet. */
        for (let a = 0; a < w; a += wide) {
            const band: Mask = { x, y, w, h, dots: Uint8Array.from(dots, (v, k) => k % w >= a && k % w < a + wide ? v : 0) };
            if (!band.dots.includes(1)) continue;
            const at = (px: number, py: number): number => { const t = (px - x - a) / wide; return z(x + a, py) * (1 - t) + z(x + a + wide, py) * t; };
            out.push(...strips(`${id}-${n}-${a}`, band, at, layer, 0));
        }
    }
    return out;
}
