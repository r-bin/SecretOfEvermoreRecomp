// Levels, as the game itself keeps them. Every 16x16 cell of a room has a collision word; it says on which of four planes the cell lies and who passes through it. That is how a bridge and
// the way below it share one place. Pure: no ROM, no program. The rules are the game's own routines, read in full: whether one may enter ($90:9DE8), what plane one is on then
// ($8F:A914), and whether one is drawn before the scenery or behind it ($8F:C773). In words: docs/3d/tunnels.md.
import type { Rect } from './checks.mts';

/** Somebody's level: the plane 0 to 3, and `STEP` while he stands on a cell that is always open: from there he may step to the next lower plane. */
export type Level = number;
export const STEP = 4, NODE = 4, PLANES = [0, 1, 2, 3] as const;
export const planeOf = (word: number): number => word >> 4 & 3;
/** Open to whoever comes from another plane: he passes over it or below it and stays on his own. */
export const passes = (word: number): boolean => !!(word & 0x40);
/** Always open, whatever its low four bits say: they are a current here. */
export const always = (word: number): boolean => !!(word & 0x2000);

/** The form of a cell for somebody on a level: 0 open, 15 shut, the others a slant or a half. */
export function form(word: number, level: Level): number {
    if ((word & 0x100) && (word >> 8 & 15) === 7) return 15;       // shut for the Boy and the Dog
    const by = planeOf(word) - (level & 3) & 3;                     // how many planes the cell lies above him, going round
    if (passes(word)) return by ? 0 : word & 15;
    if (by === 0 || (by === 3 && level & STEP)) return always(word) ? 0 : word & 15;
    return by === 1 && always(word) ? 0 : 15;
}
/** Is this dot of a cell of that form shut? */
export function solid(code: number, x: number, y: number): boolean {
    switch (code) {
        case 15: return true;
        case 2: case 6: return y >= x;
        case 1: case 5: return x + y >= 15;
        case 10: case 14: return x + y <= 15;
        case 9: case 13: return y <= x;
        case 3: case 4: return y >= 8;
        case 11: case 12: return y < 8;
        case 8: return x >= 8;
        case 7: return x < 8;
        default: return false;
    }
}
export const closed = (word: number, level: Level, x: number, y: number): boolean => solid(form(word, level), x, y);
/** The level he is on once he stands there. */
export const enter = (word: number, level: Level): Level => passes(word) ? level & 3 : planeOf(word) | (always(word) ? STEP : 0);
/** Is somebody of a plane drawn behind what the room paints over people? The smaller plane is in front: of two at one place it is the one on top. */
export function behind(word: number, plane: number): boolean {
    const by = plane - planeOf(word);
    return by > 0 || (by === 0 && !(word & 0x1000));
}

export type Grid = { cw: number; ch: number; words: ArrayLike<number> };
const wordAt = (g: Grid, i: number): number => g.words[(Math.floor(i / (g.cw * 4)) >> 2) * g.cw + (i % (g.cw * 4) >> 2)];
/** Is a node in the way of somebody with this level? */
export const shut = (g: Grid, i: number, level: Level): boolean => closed(wordAt(g, i), level, (i % (g.cw * 4) & 3) * NODE + 2, (Math.floor(i / (g.cw * 4)) & 3) * NODE + 2);
const beside = (i: number, w: number, n: number): number[] => { const x = i % w, o: number[] = []; if (x) o.push(i - 1); if (x + 1 < w) o.push(i + 1); if (i >= w) o.push(i - w); if (i + w < n) o.push(i + w); return o; };

/** On which planes somebody gets to each node (4 dots), as bits, when he starts from these with these levels. */
export function flood(g: Grid, from: [number, Level][]): Uint8Array {
    const w = g.cw * 4, n = w * g.ch * 4, seen = new Uint8Array(n), todo: [number, Level][] = [];
    const go = (i: number, level: Level): void => {
        if (shut(g, i, level)) return;
        const now = enter(wordAt(g, i), level);
        if (seen[i] >> now & 1) return;
        seen[i] |= 1 << now, todo.push([i, now]);
    };
    for (const [i, level] of from) go(i, level);
    for (let k = 0; k < todo.length; k++) for (const o of beside(todo[k][0], w, n)) go(o, todo[k][1]);
    return seen.map(v => (v | v >> 4) & 15);
}
/** Every floor of the room, each from its own plane: for whoever does not know the doors. */
export const everywhere = (g: Grid): [number, Level][] => Array.from({ length: g.cw * g.ch * 16 }, (_, i): [number, Level] => [i, planeOf(wordAt(g, i))]).filter(([i]) => !passes(wordAt(g, i)));

/**
 * A place where the game leads people over each other, or below something. `over`: somebody walks on top on the plane `top` while another passes beneath on the plane `under`. `below`: one floor
 * only, and a stretch of it lies behind what the room paints over people, with two ways out that are not one: a tunnel, an arch, a gate. `at`: its box in the room's picture. `nodes`: its nodes.
 * `ways`: the sides (n e s w) on which the way below comes out into the open, a letter for each opening.
 */
export type Crossing = { kind: 'over' | 'below'; at: Rect; top: number; under: number; nodes: number[]; ways: string };
const count = (v: number): number => (v & 1) + (v >> 1 & 1) + (v >> 2 & 1) + (v >> 3 & 1);

/** The openings of a patch: runs of nodes beyond its rim where somebody walks in the open, each with the side it lies on. Runs that touch round a corner are one: whoever walks along the back
 *  of a wall has the open ground beside him all the way, and that is no tunnel. */
function mouths(patch: number[], w: number, n: number, open: (i: number) => boolean): string[] {
    const own = new Set(patch), side = new Map<number, string>(), out: string[] = [];
    for (const i of patch) for (const o of beside(i, w, n)) if (!own.has(o) && open(o)) side.set(o, o === i - w ? 'n' : o === i + w ? 's' : o < i ? 'w' : 'e');
    while (side.size) {
        const s = side.keys().next().value!, run = [s], many: Record<string, number> = {};
        for (let k = 0; k < run.length; k++) {
            if (!k) { many[side.get(s)!] = 1, side.delete(s); }
            const x = run[k] % w;
            for (const dy of [-w, 0, w]) for (const dx of [-1, 0, 1]) { const o = run[k] + dy + dx; if (x + dx < 0 || x + dx >= w || !side.has(o)) continue; many[side.get(o)!] = (many[side.get(o)!] ?? 0) + 1, side.delete(o), run.push(o); }
        }
        if (run.length >= 3) out.push(Object.entries(many).sort((a, b) => b[1] - a[1])[0][0]);
    }
    return out;
}

/**
 * Found without looking at the picture: `on` is flood()'s answer, `front` marks the nodes where the room paints something over people. LEAST: nobody fits through less.
 */
export function crossings(g: Grid, on: Uint8Array, front: ArrayLike<number>, LEAST = 12): Crossing[] {
    const w = g.cw * 4, n = on.length, out: Crossing[] = [], word = (i: number): number => wordAt(g, i);
    const gather = (is: (i: number) => boolean): number[][] => {
        const seen = new Uint8Array(n), all: number[][] = [];
        for (let s = 0; s < n; s++) {
            if (seen[s] || !is(s)) continue;
            const at = [s];
            seen[s] = 1;
            for (let k = 0; k < at.length; k++) for (const o of beside(at[k], w, n)) if (!seen[o] && is(o)) seen[o] = 1, at.push(o);
            all.push(at);
        }
        return all.filter(p => p.length >= LEAST);
    };
    const box = (p: number[]): Rect => { let x0 = 1e9, y0 = 1e9, x1 = 0, y1 = 0; for (const i of p) { const x = i % w, y = (i - x) / w; x0 = Math.min(x0, x), x1 = Math.max(x1, x + 1), y0 = Math.min(y0, y), y1 = Math.max(y1, y + 1); } return [x0 * NODE, y0 * NODE, (x1 - x0) * NODE, (y1 - y0) * NODE]; };
    const planes = PLANES.filter(p => on.some(v => v >> p & 1));
    for (const top of planes) for (const under of planes) if (under > top)
        for (const nodes of gather(i => !!(on[i] >> top & 1) && !!(on[i] >> under & 1))) out.push({ kind: 'over', at: box(nodes), top, under, nodes, ways: mouths(nodes, w, n, i => !!(on[i] >> under & 1)).sort().join('') });
    // One floor: he goes in behind something and comes out again. What has one opening only is the back of a wall, the foot of a tree, a cave's dark end, a door.
    for (const plane of planes) {
        const covered = (i: number): boolean => !!(on[i] >> plane & 1) && count(on[i]) === 1 && !!front[i] && behind(word(i), plane), clear = (i: number): boolean => !!(on[i] >> plane & 1) && !covered(i);
        for (const nodes of gather(covered)) { const ways = mouths(nodes, w, n, clear); if (ways.length > 1) out.push({ kind: 'below', at: box(nodes), top: -1, under: plane, nodes, ways: ways.sort().join('') }); }
    }
    return out.sort((a, b) => a.at[1] - b.at[1] || a.at[0] - b.at[0]);
}
