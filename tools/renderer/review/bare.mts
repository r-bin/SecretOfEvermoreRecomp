// The room with its decoration and its widgets hidden, beside the room with them (docs/renderer/bones.md, "Hidden, a part leaves plain ground"): is there plain ground where each stood? The eye
// finds what is left by its colour, by a dark spot, by an edge along the map's squares, by a stump; so does this, against the ground that lies around the place.
import type { Body } from './body.mts';
import { NODE, PART } from './body.mts';
import { asDrawn, patches, type Finding, type Rect } from './checks.mts';
import { EMPTY } from './forms.mts';
import { drawn, paint, see } from './see.mts';

const CELL = 16, SQUARE = 8, FAR = 10 /* squares: so far off the ground is still that of the place */, SAME = 3 /* dots of height */;
/** What a square of 8 x 8 shows: its mean colour, and how high it lies; NaN where it is not level or nothing is there. */
type Square = { rgb: [number, number, number]; high: number; low: number };
type Look = { W: number; H: number; at: Square[]; dots: Uint32Array };

const thing = (b: Body, t: number): boolean => t >= 0 && (b.part[t] === PART.decoration || b.part[t] === PART.widget);

function squares(b: Body): Look {
    // What is hidden may still be in the body: it is not drawn.
    const s = see(b, drawn, b.w, b.h, (_, t) => !thing(b, t)), low = Float32Array.from(s.far, (far, i) => s.tri[i] < 0 ? NaN : (8192 - far - Math.floor(i / b.w) - 0.5) / 2), dots = paint(b, drawn, s, true), W = Math.floor(b.w / SQUARE), H = Math.floor(b.h / SQUARE), at: Square[] = [];
    for (let i = 0; i < W * H; i++) {
        const sum = [0, 0, 0];
        let min = Infinity, max = -Infinity, holes = 0;
        for (let k = 0; k < SQUARE * SQUARE; k++) {
            const o = ((i / W | 0) * SQUARE + (k >> 3)) * b.w + i % W * SQUARE + (k & 7), c = dots[o];
            sum[0] += c >> 16 & 255, sum[1] += c >> 8 & 255, sum[2] += c & 255;
            if (Number.isNaN(low[o])) holes++; else min = Math.min(min, low[o]), max = Math.max(max, low[o]);
        }
        at.push({ rgb: sum.map(v => v / 64) as Square['rgb'], high: holes ? NaN : max, low: holes || max - min > SAME ? NaN : (min + max) / 2 });
    }
    return { W, H, at, dots };
}

/** Of each square: did something stand there that is hidden now? */
function stood(b: Body, W: number, H: number): Uint8Array {
    const { s } = asDrawn(b), n = new Uint8Array(W * H);
    for (let i = 0; i < s.tri.length; i++) {
        const x = Math.floor(i % b.w / SQUARE), y = Math.floor(Math.floor(i / b.w) / SQUARE);
        if (thing(b, s.tri[i]) && x < W && y < H) n[y * W + x]++;
    }
    return n.map(v => +(v >= 16));
}

/** What is left where things stood. `b`: the room with them, `bare`: without. */
export function remains(b: Body, bare: Body): Finding[] {
    const g = squares(bare), { W, H } = g, was = stood(b, W, H), out: Finding[] = [];
    const told = (at: (i: number) => boolean, least: number, bad: number, says: (n: number, p: number[]) => string): void => {
        for (const p of patches(W, H, at)) {
            if (p.length < least) continue;
            const xs = p.map(i => i % W * SQUARE), ys = p.map(i => Math.floor(i / W) * SQUARE), x = Math.min(...xs), y = Math.min(...ys), r: Rect = [x, y, Math.max(...xs) - x + SQUARE, Math.max(...ys) - y + SQUARE];
            out.push({ rule: 'bare', at: r, ground: r, size: p.length * SQUARE * SQUARE, from: 0, to: 0, severity: p.length >= bad ? 'B' : 'C', says: says(p.length, p) });
        }
    };
    // The level ground round each square that belongs to no thing, nearest first, and how high most of it lies.
    const round = (i: number): number[] => {
        const list: [number, number][] = [], x0 = i % W, y0 = Math.floor(i / W);
        for (let y = Math.max(0, y0 - FAR); y <= Math.min(H - 1, y0 + FAR); y++) for (let x = Math.max(0, x0 - FAR); x <= Math.min(W - 1, x0 + FAR); x++) if (!was[y * W + x] && !Number.isNaN(g.at[y * W + x].low)) list.push([(x - x0) ** 2 + (y - y0) ** 2, y * W + x]);
        return list.sort((p, q) => p[0] - q[0]).slice(0, 48).map(p => p[1]);
    };
    const odd = new Uint8Array(W * H), stump = new Uint8Array(W * H), much = new Map<number, number>();
    for (let i = 0; i < W * H; i++) {
        if (!was[i]) continue;
        const near = round(i), own = g.at[i];
        if (near.length < 12) continue;
        if (Number.isNaN(own.low)) { stump[i] = 1; continue; }
        const same = near.filter(o => Math.abs(g.at[o].low - own.low) <= SAME);
        if (same.length < 12) { stump[i] = +(own.low > g.at[near[0]].low + SAME); continue; }
        // As far as each colour lies outside what the ground of the place has: a dark doorway, a pale stone, leaves on sand.
        const off = Math.hypot(...own.rgb.map((v, k) => { const all = same.map(o => g.at[o].rgb[k]); return Math.max(0, v - Math.max(...all), Math.min(...all) - v); }));
        if (off > 6 + 0.12 * Math.max(...own.rgb)) odd[i] = 1, much.set(i, off);
    }
    told(i => odd[i] === 1, 2, 6, (n, p) => `with decoration and widgets hidden the ground here has another colour than all of it around: ${n * SQUARE * SQUARE} dots, off by ${Math.round(Math.max(...p.map(i => much.get(i)!)))}`);
    // Something small that still rises out of level ground on all its sides: a foot, a post, a corner. A cliff or a thicket that goes on behind the thing is larger, and goes on beside it.
    for (const p of patches(W, H, i => stump[i] === 1)) {
        const mine = new Set(p), rim = new Set(p.flatMap(i => [i % W ? i - 1 : -1, i % W + 1 < W ? i + 1 : -1, i - W, i + W]).filter(o => o >= 0 && o < W * H && !mine.has(o)));
        if (p.length > 24 || [...rim].some(o => Number.isNaN(g.at[o].low)) || Math.max(...[...rim].map(o => g.at[o].low)) - Math.min(...[...rim].map(o => g.at[o].low)) > SAME) for (const i of p) stump[i] = 0;
    }
    told(i => stump[i] === 1, 1, 3, n => `with decoration and widgets hidden a stump is left standing here, ${n * SQUARE * SQUARE} dots`);
    seams(b, bare, g, was, told);
    // A floor that rises or sinks because something on it is hidden drags its cliffs along. The black outside is no floor.
    const m = b.map, moved = new Uint8Array(W * H);
    for (let i = 0; i < W * H; i++) {
        const node = Math.floor(i / W) * SQUARE / NODE * m.w + i % W * SQUARE / NODE;
        moved[i] = +(!was[i] && Math.max(...g.at[i].rgb) > 12 && m.walk[node] !== 0 && bare.map.walk[node] !== 0 && Math.abs(m.level[node] - bare.map.level[node]) > SAME);
    }
    told(i => moved[i] === 1, 8, 24, (_, p) => { const node = Math.floor(p[0] / W) * SQUARE / NODE * m.w + p[0] % W * SQUARE / NODE; return `with decoration and widgets hidden the floor lies at ${Math.round(bare.map.level[node])} here, and at ${Math.round(m.level[node])} with them`; });
    return out;
}

/** Edges along the map's squares in and round the ground that was laid, where the paint of this room has none elsewhere. The end of a paving is one, too: two tiles the artist put side by side somewhere are no fault. */
function seams(b: Body, bare: Body, g: Look, was: Uint8Array, told: (at: (i: number) => boolean, least: number, bad: number, says: (n: number, p: number[]) => string) => void): void {
    const { W, H } = g, grey = (o: number): number => { const c = g.dots[o]; return ((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)) / 3; };
    // How much more the paint changes across the line than on both sides of it.
    const across = (i: number, down: boolean): number => {
        const x = i % W * SQUARE, y = Math.floor(i / W) * SQUARE, one = down ? b.w : 1, along = down ? 1 : b.w, from = y * b.w + x;
        let line = 0, inner = 0;
        for (let k = 0; k < SQUARE; k++) { const o = from + k * along; line += Math.abs(grey(o) - grey(o - one)), inner += (Math.abs(grey(o + one) - grey(o)) + Math.abs(grey(o - one) - grey(o - 2 * one)) + Math.abs(grey(o + 2 * one) - grey(o + one)) + Math.abs(grey(o - 2 * one) - grey(o - 3 * one))) / 4; }
        const a = g.at[i].rgb, c = g.at[down ? i - W : i - 1].rgb;
        return Math.min((line - inner) / SQUARE, Math.hypot(a[0] - c[0], a[1] - c[1], a[2] - c[2]));
    };
    const cut = new Uint8Array(W * H), level = (i: number, o: number): boolean => Math.abs(g.at[i].low - g.at[o].low) <= SAME;
    const tile = (of: Body, i: number): string => { const c = Math.floor(Math.floor(i / W) * SQUARE / CELL) * of.cells.w + Math.floor(i % W * SQUARE / CELL); return [0, 1].map(k => of.cells.hash[k][c] === EMPTY ? '' : `${of.cells.hash[k][c]}.${of.cells.word[k][c] >> 14}`).join(); };
    const pair = (of: Body, i: number, o: number, down: boolean): string => `${down} ${tile(of, o)} ${tile(of, i)}`, known = new Set<string>();
    let usual = 0, all = 0;
    const list: [number, number, string][] = [];
    for (let i = 0; i < W * H; i++) for (const down of [false, true]) {
        const line = down ? Math.floor(i / W) : i % W, o = down ? i - W : i - 1;
        if (!line || line % (CELL / SQUARE) || !level(i, o)) continue;
        const hard = across(i, down) > 9;
        if (!was[i] && !was[o]) all++, usual += +hard, known.add(pair(b, i, o, down)); else if (hard) list.push([i, o, pair(bare, i, o, down)]);
    }
    if (all && usual / all > 0.06) return;      // paving, boards: the room is full of such edges
    for (const [i, o, is] of list) if (!known.has(is)) cut[i] = cut[o] = 1;
    told(i => cut[i] === 1, 4, 10, n => `with decoration and widgets hidden the ground ends in a straight edge here, about ${n / 2 * SQUARE} dots long`);
}

/** Of the room with its decoration and its widgets hidden: a grey plug is what the program lays where it finds no plain ground near. */
export function plugs(b: Body): Finding[] {
    const { s } = asDrawn(b), grey = (i: number): boolean => s.tri[i] >= 0 && b.part[s.tri[i]] === PART.plug, W = Math.ceil(b.w / 8), H = Math.ceil(b.h / 8), n = new Uint8Array(W * H);
    for (let i = 0; i < s.tri.length; i++) if (grey(i)) n[Math.floor(Math.floor(i / b.w) / 8) * W + Math.floor(i % b.w / 8)]++;
    return patches(W, H, i => n[i] >= 16).filter(p => p.length >= 4).map(p => {
        const xs = p.map(i => i % W * 8), ys = p.map(i => Math.floor(i / W) * 8), x = Math.min(...xs), y = Math.min(...ys), r: Rect = [x, y, Math.max(...xs) - x + 8, Math.max(...ys) - y + 8], size = p.reduce((sum, i) => sum + n[i], 0);
        return { rule: 'bare', at: r, ground: r, size, from: 0, to: 0, severity: size >= 1024 ? 'B' : 'C', says: 'with decoration and widgets hidden a grey patch is left here: no plain ground is painted near' } as Finding;
    });
}
