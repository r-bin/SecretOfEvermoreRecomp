// outcrops.mts: rock that a room shows from the front only, as a body that grew: it leans back, its lit ridges stand out, its peaks stand before one another, and behind its crest it falls to the ground.
// Every dot of the drawing keeps its place: a point of height z on ground row g is drawn at row g - z, so a net over the drawing needs nothing but one height for each of its nodes (docs/renderer/faces.md).
// For a room's gen.mts. `crags.mts` stands such rock up as sheets; here no face is upright and no corner is square.
import type { Corner, Face, Rect } from './shape.mts';
import type { Room } from './room.mts';

export type Layers = '1' | '2' | '12';
/** What is rock: for a dot, and which layers show it in a cell. */
export interface Rock { dot: (x: number, y: number) => boolean; on: (cx: number, cy: number) => Layers | null; stone: Rect; stoneOn: '1' | '2' }
/** The upper edge of a peak that is drawn before other rock: one row for each column from `x0` on. */
export interface Edge { x0: number; rows: number[] }
export interface Outcrop {
    id: string; x0: number; x1: number;
    /** The first drawn row of a column, and the row after its last one. */
    crest: (x: number) => number; end: (x: number) => number;
    /** The row from which on a column is rock without gaps: its back begins there, and above it only the drawn tips stand. */
    solid?: (x: number) => number;
    /** The height at a dot before its relief, and how much relief may lie on it (0 at a foot). */
    height: (x: number, y: number) => number; loose: (x: number, y: number) => number;
    /** How high the ground is behind it; how steeply it falls to it (more than 1, or the game's view would see it). */
    behind: number; steep?: number;
    edges?: Edge[]; step?: number; rows?: number; relief?: number; /** the same for whole buttresses: a large mass */ broad?: number; jut?: number;
    /** Ends that are cut (beside a bridge) get a side. */
    west?: boolean; east?: boolean;
}

/** A soft noise between -1 and 1, the same in every run. */
export function noise(x: number, y: number, size: number, seed = 0): number {
    const at = (i: number, j: number): number => { const v = Math.sin(i * 127.1 + j * 311.7 + seed * 74.7) * 43758.5453; return (v - Math.floor(v)) * 2 - 1; }, u = x / size, v = y / size, i = Math.floor(u), j = Math.floor(v), s = (t: number): number => t * t * (3 - 2 * t), a = s(u - i), b = s(v - j);
    return (at(i, j) * (1 - a) + at(i + 1, j) * a) * (1 - b) + (at(i, j + 1) * (1 - a) + at(i + 1, j + 1) * a) * b;
}

/** How far a dot of rock stands out by its light: bright streaks are ridges, dark ones clefts. About -0.4 to 0.4. */
export function ridges(r: Room, dot: Rock['dot'], fine = 2.2, coarse = 11): Float32Array {
    const { w, h } = r, n = w * h, v = new Float32Array(n), m = new Float32Array(n), d = r.picture.data;
    for (let i = 0; i < n; i++) if (dot(i % w, i / w | 0)) m[i] = 1, v[i] = (d[i * 4] * 0.35 + d[i * 4 + 1] * 0.5 + d[i * 4 + 2] * 0.15) / 130;
    const blur = (a: Float32Array, s: number): Float32Array => {
        const k = Array.from({ length: Math.ceil(s * 2.5) * 2 + 1 }, (_, i) => Math.exp(-(((i - Math.ceil(s * 2.5)) / s) ** 2) / 2)), R = k.length >> 1, b = new Float32Array(n), c = new Float32Array(n);
        for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { let t = 0; for (let i = -R; i <= R; i++) t += k[i + R] * a[y * w + Math.min(w - 1, Math.max(0, x + i))]; b[y * w + x] = t; }
        for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { let t = 0; for (let i = -R; i <= R; i++) t += k[i + R] * b[Math.min(h - 1, Math.max(0, y + i)) * w + x]; c[y * w + x] = t; }
        return c;
    };
    const a = blur(v, fine), am = blur(m, fine), b = blur(v, coarse), bm = blur(m, coarse), out = new Float32Array(n);
    for (let i = 0; i < n; i++) out[i] = am[i] > 0.01 && bm[i] > 0.01 ? a[i] / am[i] - b[i] / bm[i] : 0;
    return out;
}

/** The upper edges of peaks inside the rock: BG1's crest begins there and rock of BG2 goes on behind it. */
export function edges(r: Room, one: (cx: number, cy: number) => boolean, two: (cx: number, cy: number) => boolean, least = 10): Edge[] {
    const open: { x0: number; rows: number[] }[] = [], done: Edge[] = [], a = (x: number, y: number): boolean => y >= 0 && one(x >> 4, y >> 4) && r.bg1.data[(y * r.w + x) * 4 + 3] > 0;
    for (let x = 0; x <= r.w; x++) {
        const found: number[] = []; if (x < r.w) for (let y = 1; y < r.h; y++) if (a(x, y) && !a(x, y - 1) && two(x >> 4, y >> 4) && two(x >> 4, y - 4 >> 4)) { let n = 0; while (a(x, y + n)) n++; if (n > 5) found.push(y); }
        for (const o of [...open]) { const k = found.findIndex(y => Math.abs(y - o.rows.at(-1)!) <= 7); if (k >= 0) o.rows.push(found.splice(k, 1)[0]); else open.splice(open.indexOf(o), 1), done.push(o); }
        for (const y of found) open.push({ x0: x, rows: [y] });
    }
    return done.filter(e => e.rows.length >= least);
}

export class Outcrops {
    faces: Face[] = [];
    readonly r: Room; readonly rock: Rock; readonly light: Float32Array; private wide?: Float32Array;
    constructor(r: Room, rock: Rock) { this.r = r; this.rock = rock; this.light = ridges(r, rock.dot); }
    private stone(s: number, down: number, w: number, h: number): Rect { const [x, y, a, b] = this.rock.stone, W = Math.max(1, Math.min(a, Math.round(w))), H = Math.max(1, Math.min(b, Math.round(h))); return [x + (((Math.round(s) % (a - W + 1)) + a - W + 1) % (a - W + 1)), y + (((Math.round(down) % (b - H + 1)) + b - H + 1) % (b - H + 1)), W, H]; }
    private put(id: string, c: Corner[], more: Partial<Face>): void { const q = c.map(p => p.map(Math.round)) as Face['corners'], same = (a: Corner, b: Corner): boolean => a.every((v, i) => v === b[i]); if (same(q[0], q[3]) && same(q[1], q[2]) || same(q[0], q[1]) && same(q[3], q[2])) return; this.faces.push({ id, corners: q, part: 'bone', ...more } as Face); }

    add(o: Outcrop): (x: number) => { tip: number; row: number } {
        const { r, rock } = this, step = o.step ?? 4, by = o.rows ?? 8, A = o.relief ?? 20, jut = o.jut ?? 14, steep = o.steep ?? 1.5, xs: number[] = []; for (let x = o.x0; x < o.x1; x += step) xs.push(x); xs.push(o.x1);
        const wide = o.broad ? this.wide ??= ridges(r, rock.dot, 5.5, 24) : this.light, B = o.broad ?? 0, inRoom = (x: number): number => Math.max(0, Math.min(r.w - 1, x));
        /* Edges per column: how far the peak stands out there, nothing at its two ends. */
        const cutsAt = (x: number): { e: Edge; y: number; j: number }[] => (o.edges ?? []).flatMap(e => { const k = x - e.x0, n = e.rows.length; if (k < 0 || k >= n) return []; const near = e.rows.slice(Math.max(0, k - step + 1), k + step); return [{ e, y: Math.min(...near), j: Math.round(jut * Math.max(0, Math.min(1, (Math.min(k, n - 1 - k) - step + 1) / 15))) }]; }).filter(c => c.y > o.crest(x) + 3 && c.y < o.end(x) - 4).sort((a, b) => a.y - b.y);
        type Column = { x: number; top: number; end: number; cuts: { e: Edge; y: number }[]; z: (y: number, below: boolean) => number };
        const cols = xs.map((x): Column => {
            const top = Math.round(o.crest(x)), end = Math.max(top, Math.round(o.end(x))), cuts = cutsAt(x), n = end - top + 1, z = new Float32Array(n), above = new Map<number, number>(), X = inRoom(x);
            const raw = (y: number): number => { const Y = Math.min(r.h - 1, y < r.h ? y : 2 * r.h - 1 - y), free = o.loose(x, y); let v = o.height(x, y) + free * (A * this.light[Math.max(0, Y) * r.w + X] + B * wide[Math.max(0, Y) * r.w + X]); for (const c of cuts) if (y >= c.y && free > 0) v += c.j * Math.max(0, 1 - (y - c.y) / 34) * Math.min(1, free); return v; };
            z[n - 1] = o.height(x, end);
            for (let k = n - 2; k >= 0; k--) {
                const y = top + k, was = z[k + 1], edge = cuts.find(c => c.y === y + 1);
                if (edge) { above.set(y + 1, edge.j ? Math.min(was, raw(y)) : was); z[k] = above.get(y + 1)!; continue; }
                z[k] = Math.max(was - 2, Math.min(was + 1, raw(y)));       // never over itself: what the game shows would be hidden
            }
            return { x, top, end, cuts, z: (y, below) => !below && above.has(y) ? above.get(y)! : y < top ? z[0] + (top - y) * 0.6 : z[Math.min(n - 1, y - top)] };
        });
        /* Above its own crest a column goes on beside a higher neighbour as that one does: only the tips' last dots are drawn there. */
        const at = (c: Column, y: number, below = true, by_?: Column): Corner => { const z = Math.round(by_ && y < c.top && by_.top < c.top ? c.z(c.top, true) + by_.z(y, true) - by_.z(c.top, true) : c.z(y, below)); return [c.x, y + z, z]; };
        for (let i = 0; i + 1 < cols.length; i++) {
            const a = cols[i], b = cols[i + 1], joint = a.cuts.filter(c => b.cuts.some(q => q.e === c.e)).map(c => [c.y, b.cuts.find(q => q.e === c.e)!.y] as [number, number]).filter((c, k, all) => !k || c[1] > all[k - 1][1]);
            const t = Math.min(a.top, b.top), e_ = Math.max(a.end, b.end), marks: [number, number][] = [[t, t], ...joint, [e_, e_]];       // both columns from one row to one row: a slanting end would leave its cell
            for (let m = 0; m + 1 < marks.length; m++) {
                const [a0, b0] = marks[m], [a1, b1] = marks[m + 1], rows = [Math.min(a0, b0)]; for (let y = Math.floor(rows[0] / by) * by + by; y < Math.max(a1, b1); y += by) rows.push(y); rows.push(Math.max(a1, b1));
                const ca = (y: number): number => Math.max(a0, Math.min(a1, y)), cb = (y: number): number => Math.max(b0, Math.min(b1, y));
                for (let k = 0; k + 1 < rows.length; k++) {
                    const y0 = rows[k], y1 = rows[k + 1], [p0, p1, q0, q1] = [ca(y0), ca(y1), cb(y0), cb(y1)]; if (p0 === p1 && q0 === q1) continue;
                    const mid = (y0 + y1) / 2, cx = Math.floor((a.x + b.x) / 32), cy = Math.floor(mid / 16), inside = a.x >= 0 && b.x <= r.w && mid < r.h;
                    let any = false; if (inside) for (let y = Math.max(0, Math.min(p0, q0)); y < Math.max(p1, q1) && !any; y++) for (let x = a.x; x < b.x; x++) if (rock.dot(x, y)) { any = true; break; }
                    if (inside && !any) continue;
                    if (!inside) { const u = Math.max(0, Math.min(r.w - step, a.x)), v = 2 * r.h - Math.ceil(y1); any = rock.dot(u + 1, Math.min(r.h - 1, v + 2)); if (!any) continue; }
                    const c: Corner[] = [at(a, p0, true, b), at(b, q0, true, a), at(b, q1, !joint.some(j => j[1] === q1) || q1 !== b1, a), at(a, p1, !joint.some(j => j[0] === p1) || p1 !== a1, b)], on = inside ? rock.on(cx, cy) : null; if (inside && !on) continue;
                    this.put(`${o.id}-${a.x}-${m}-${y0}`, c, on ? { layers: on, takes: true, casts: 'solid' } : { paint: this.stone(a.x, y0, b.x - a.x, y1 - y0), layers: rock.stoneOn, casts: 'solid' });
                }
                /* The back of a peak before other rock: it lies along the line of sight. */
                if (m + 2 < marks.length) { const [f, g] = [at(a, a1), at(b, b1)], [e, h] = [at(a, a1, false), at(b, b1, false)]; if (f[2] > e[2] || g[2] > h[2]) this.put(`${o.id}-${a.x}-${m}-rear`, [h, e, f, g], { paint: this.stone(a.x, 0, b.x - a.x, 14), layers: rock.stoneOn }); }
            }
        }
        /* Behind the crest: round at first, then down to the ground, never as flat as one looks. */
        const depth = (c: Column): number => { const y = Math.round(Math.max(c.top, Math.min(c.end, o.solid?.(c.x) ?? c.top))); return Math.max(0, c.z(y, false) - o.behind) / steep; };
        const rear = cols.map((c, i): Corner[] => {
            const y = Math.round(Math.max(c.top, Math.min(c.end, o.solid?.(c.x) ?? c.top))), z = c.z(y, false), [x, g, t] = [c.x, y + z, z], fall = Math.max(0, t - o.behind), s = steep * (1 + 0.25 * noise(x, c.top, 22, 5)), all = fall / s, thin = Math.min(1, all ? Math.min(...cols.filter((_, k) => Math.abs(k - i) * step <= 9).map(depth).map(d => d + 5)) / all : 1), p = (f: number, k: number): Corner => [x, Math.round(g - fall * f / k * thin), Math.round(t - fall * f)];      // a narrow tooth is narrow from beside, too
            return [[x, Math.round(g), Math.round(t)], p(0.22, 1.12), p(0.55, s * 0.92), p(1, s)];
        });
        for (let i = 0; i + 1 < rear.length; i++) for (let k = 0; k < 3; k++) { const a = rear[i], b = rear[i + 1]; if (a[0][2] <= o.behind && b[0][2] <= o.behind) continue; const t = Math.max(a[k][2] - a[k + 1][2], b[k][2] - b[k + 1][2]); this.put(`${o.id}-${xs[i]}-back-${k}`, [b[k], a[k], a[k + 1], b[k + 1]], { paint: this.stone(xs[i], k * 21, xs[i + 1] - xs[i], t * 1.2), layers: rock.stoneOn }); }
        /* A cut end: from the front's profile to the back's, row by row. */
        const side = (i: number, west: boolean): void => {
            const c = cols[i], f: Corner[] = []; for (let y = c.top; y < c.end; y += by) f.push(at(c, y)); f.push(at(c, c.end)); const back = rear[i], behindAt = (z: number): number => { for (let k = 0; k < 3; k++) if (z >= back[k + 1][2]) { const d = back[k][2] - back[k + 1][2]; return d > 0 ? back[k + 1][1] + (back[k][1] - back[k + 1][1]) * (z - back[k + 1][2]) / d : back[k][1]; } return back[3][1]; };
            for (let k = 0; k + 1 < f.length; k++) { const a = f[k], b = f[k + 1], A_: Corner = [c.x, Math.min(a[1], behindAt(a[2])), a[2]], B_: Corner = [c.x, Math.min(b[1], behindAt(b[2])), b[2]]; this.put(`${o.id}-${west ? 'west' : 'east'}-${k}`, west ? [A_, a, b, B_] : [a, A_, B_, b], { paint: this.stone(0, a[2], Math.max(4, b[1] - B_[1]), Math.max(2, Math.abs(a[2] - b[2]))), layers: rock.stoneOn }); }
        };
        if (o.west) side(0, true); if (o.east) side(cols.length - 1, false);
        return x => { const c = cols[Math.max(0, Math.min(cols.length - 1, Math.round((x - o.x0) / step)))]; return { tip: c.z(c.top, true), row: c.top }; };
    }
}
