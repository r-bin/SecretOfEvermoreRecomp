// Does rock rise, or does it fall? The same drawings of rock serve both; what tells them apart is the light. A cliff that rises ends on lit ground. Rock that gets darker row by row down to black
// has no foot one could see: it is the far side of a ravine or a pit, and the ground before and behind it is one level (the owner's rule, docs/3d/reviewing.md).
import { NODE, type Body } from './body.mts';
import { asDrawn, type Finding, type Rect } from './checks.mts';
import { EMPTY } from './forms.mts';
import type { Book } from './tiles.mts';
import { formsIn } from '../tiles/book.mts';

const CELL = 16, FACE = new Set(['wall', 'cliff']), ROCK = new Set(['rock', 'earth']);      // a dark wall of a hall ends in black too, and stands
/** Brightness, 0 to 255: black, what is lit, the ground on the other side. Rows of 4 dots: how many get darker one after the other. A little noise is no light. */
const BLACK = 12, LIT = 25, GROUND = 40, ROWS = 5, NOISE = 1.5;
/** Dots: higher than the ground beside it is raised; as wide as this one sees it while playing. */
const RAISED = 12, SEEN = 64;
/** A column of rock that fades, in the picture: the rock begins at `rim`, it gets darker from `fades` on, is black at `dark` and down to `end`; `beyond`: something lit lies there. */
export type Fade = { x: number; rim: number; fades: number; dark: number; end: number; beyond: boolean };

/** `pic`: the game's own picture, 0xAARRGGBB, w wide. One column a node. */
export function fades(b: Pick<Body, 'w' | 'h' | 'cells' | 'drifts'>, pic: Uint32Array, book: Book): Fade[] {
    const { w, h, cells } = b, rows = Math.floor(h / NODE), out: Fade[] = [], light = (x: number, y: number): number => { const d = pic[y * w + x]; return ((d >> 16 & 255) + (d >> 8 & 255) + (d & 255)) / 3; };
    const rock = Uint8Array.from({ length: cells.w * cells.h }, (_, c) => {
        const e = book.get((b.drifts || cells.hash[0][c] === EMPTY ? cells.hash[1][c] : cells.hash[0][c]).toString(16).padStart(8, '0'));
        return e?.is === 'ground' && ROCK.has(e.material) && formsIn(e.form).some(f => FACE.has(f)) ? 1 : 0;
    });
    for (let x = 0; x + NODE <= w; x += NODE) {
        // Twelve dots wide, for a drawing of rock is full of cracks.
        const from = Math.max(0, x - NODE), to = Math.min(w, x + 2 * NODE), v = Array.from({ length: rows }, (_, r) => { let sum = 0; for (let y = r * NODE; y < (r + 1) * NODE; y++) for (let i = from; i < to; i++) sum += light(i, y); return sum / NODE / (to - from); });
        for (let dark = 1; dark < rows; dark++) {
            if (v[dark] > BLACK || v[dark - 1] <= BLACK) continue;
            let rim = dark, end = dark, falls = 0;
            while (rim > 0 && rock[Math.floor((rim - 1) * NODE / CELL) * cells.w + Math.floor(x / CELL)]) rim--;
            while (end < rows && v[end] <= BLACK) end++;
            for (let r = dark; r > rim && v[r - 1] <= v[Math.max(rim, r - 3)] + NOISE; r--) falls++;
            if (dark - rim >= ROWS && falls >= ROWS && Math.max(...v.slice(rim, dark)) >= LIT) out.push({ x, rim: rim * NODE, fades: (dark - falls) * NODE, dark: dark * NODE, end: end * NODE, beyond: Math.max(0, ...v.slice(end, end + 3)) >= GROUND });
            dark = end;
        }
    }
    return out;
}

/** What fades to black and yet stands above the ground beside it: beyond the black, or behind the rim where nothing lies beyond. */
export function ravines(b: Body, pic: Uint32Array, book: Book): Finding[] {
    const { low } = asDrawn(b), at = (x: number, y: number): number => low[Math.min(b.h - 1, Math.max(0, y)) * b.w + x + 2], found: { f: Fade; by: number }[] = [], out: Finding[] = [];
    for (const f of fades(b, pic, book)) {
        const floor = f.beyond ? at(f.x, f.end + 2 * NODE + 2) : at(f.x, f.rim - NODE - 2);
        let top = -Infinity;
        for (let y = f.fades + 2; y < f.dark; y += NODE) { const up = at(f.x, y); if (up > top) top = up; }
        if (top - floor > RAISED) found.push({ f, by: Math.round(top - floor) });
    }
    for (const it of found) {
        const last = out.at(-1), side = found.filter(o => o !== it && Math.abs(o.f.x - it.f.x) <= 2 * NODE && Math.abs(o.f.dark - it.f.dark) <= 8 * NODE);
        if (!side.length) continue;                                                                     // one column alone is a crack
        const r = last?.at, y = it.f.fades, high = it.f.dark - y;
        if (last && r && it.f.x - (r[0] + r[2]) <= 2 * NODE && y < r[1] + r[3] + 2 * CELL && r[1] < it.f.dark + 2 * CELL) {
            const top = Math.min(r[1], y), box: Rect = [r[0], top, it.f.x + NODE - r[0], Math.max(r[1] + r[3], it.f.dark) - top];
            last.at = last.ground = box, last.size += NODE * high, last.to = Math.max(last.to, it.by);
        } else out.push({ rule: 'ravine', at: [it.f.x, y, NODE, high], ground: [it.f.x, y, NODE, high], size: NODE * high, from: 0, to: it.by, severity: 'B', says: '' });
    }
    for (const f of out) f.severity = f.at[2] >= SEEN ? 'A' : 'B', f.says = `rock that fades to black stands ${f.to} above the ground beside it: nobody sees its foot, so it falls, and the ground on both sides is one level`;
    return out;
}
