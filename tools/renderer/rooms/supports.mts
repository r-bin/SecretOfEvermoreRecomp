// The slanting supports of Nobilia's town wall, in every room. Their graphics say how they stand (`mesh` in docs/3d/tiles/nobilia/wall-support.json); here they are found by those graphics, and built.
import type { Decoder } from '../decoder.mts';
import { graphicOf } from '../scene.mts';
import { read, type SupportMesh } from '../tiles/book.mts';
import { namer } from '../tiles/facts.mts';
import type { Corner, Face, Gone, Rect } from './shape.mts';
import { face } from './solids.mts';

export const THING = 'nobilia/wall-support';
const CELL = 16, MIRROR = 0x4000;
/** x: the edge of the wall's top it leans on; `dir` 1: it goes down to the east; t: the picture row of its highest graphic. rows: per row the graphics that are drawn here, others lie over the rest. */
export interface Support { x: number; dir: 1 | -1; t: number; rows: [number, number][]; whole: boolean }

/** All supports of a room, by their highest two rows: a piece may be cut by the picture's edge or covered. */
export function supportsIn(decoder: Decoder, id: number, mesh: SupportMesh = read(THING).mesh as SupportMesh): Support[] {
    const room = decoder.maps.decodeRoom(decoder.rom, id), words: number[][] = room.layer1VramWords, name = namer(decoder), out: Support[] = [];
    for (let cy = 0; cy < words.length; cy++) for (let cx = 0; cx < words[0].length; cx++) {
        const first = words[cy][cx], dir = first & MIRROR ? -1 : 1;
        const has = (row: number, col: number, tile: string): boolean => { const w = words[cy + row]?.[cx + dir * col]; return w !== undefined && (w & MIRROR) === (first & MIRROR) && name(graphicOf(room, w)) === tile; };
        if (!has(0, 0, mesh.drawn[0][0]!) || !has(1, 0, mesh.drawn[1][0]!)) continue;
        const rows = mesh.drawn.map((r, y): [number, number] => { const n = r.flatMap((g, x) => g && has(y, x, g) ? [x] : []); return n.length ? [n[0], n.at(-1)! + 1] : [0, 0]; });
        out.push({ x: (dir > 0 ? cx : cx + 1) * CELL, dir, t: cy * CELL, rows, whole: mesh.drawn.every((r, y) => r.every((g, x) => !g || has(y, x, g))) });
    }
    return out;
}

/** Where a support stands. `base`: the height of the ground at its foot (a terrace). `wall`: how the wall is built that it leans on: `upright`; `leans`: like a sheet, as it is drawn, and the triangle keeps the
 *  drawing's own corners; or the height of a battered front, whose crown is 96 rows up the picture and in whose plane the support then lies. */
export interface Place { base?: number; wall: 'upright' | 'leans' | number }

/** One support as faces. The drawing is an upright triangle as the game's camera sees it: a dot at height h lies h further up and h / 3 further out, like the wall behind it (uprightwall.mts). Laid back that way it
 *  begins at the wall's foot and is as wide as it was drawn there. `like`: a whole one of the same side, for the paint. */
export function support({ x, dir, t, rows }: Support, like: Support, { base = 0, wall }: Place, mesh: SupportMesh = read(THING).mesh as SupportMesh): { faces: Face[]; gone: Gone[] } {
    const { high, reach, deep, drawn } = mesh, tall = drawn.length * CELL, foot = t + tall + base, id = `butt-${x}-${t}`, faces: Face[] = [], gone: Gone[] = [];
    const wide = drawn.at(-1)!.length * CELL, lip = CELL * high / tall, inFront = typeof wall === 'number', more = { layers: '1' as const, casts: 'solid' as const };
    /* (dots from the wall's edge, height in the drawing) to its place in the room: the wall's foot stays, its top comes to 32, the outer end keeps its place. */
    const upright = (d: number, h: number, back = 0): Corner => [x + dir * (32 - tall / 4 + (wide - reach) * 7 / wide / 4 * d + h / 4), foot - back, base + h * high / tall];
    const drawnSo = (d: number, h: number, back = 0): Corner => [x + dir * d, foot - back, base + h * high / tall];
    const battered = (crown: number) => (d: number, h: number, back = 0): Corner => { const up = Math.min(h / high, 1) * crown; return [x + dir * d, foot - h + up - back, base + up]; };
    const at = wall === 'upright' ? upright : wall === 'leans' ? drawnSo : battered(wall);
    const turned = (q: Corner[]): any => dir > 0 ? q : [q[1], q[0], q[3], q[2]], col = (d: number, w: number): number => dir > 0 ? like.x + d : like.x - d - w;
    const full = drawn.map((r): [number, number] => [r.findIndex(g => g), r.length]);
    drawn.forEach((r, y) => {
        const a = r.findIndex(g => g), b = r.length, h1 = tall - y * CELL, h0 = h1 - CELL, w = (b - a) * CELL, paint = { rect: [col(a * CELL, w), like.t + y * CELL, w, CELL] as Rect, fit: 'stretch' as const };
        faces.push(face(`${id}-face-${y}`, turned([at(a * CELL, h1), at(b * CELL, h1), at(b * CELL, h0), at(a * CELL, h0)]), paint, more));
    });
    /* A battered front goes on behind it in the same plane: its masonry is drawn between the support and the wall's edge, and shows through where the support's tiles are open. Cut below the slope. */
    if (inFront) for (let d = 0; d < wide; d += CELL) {
        const top = (d: number): number => Math.min(high, tall - 4 - (tall - CELL) * d / wide), q = [[d, top(d)], [d + CELL, top(d + CELL)], [d + CELL, 0], [d, 0]].map(([d, h]): Corner => { const c = at(d, h); return [c[0], c[1] - 0.2, c[2] - 0.2]; });
        faces.push(face(`${id}-wall-${d}`, turned(q), undefined, { ...more, layers: '12' }));
    }
    /* The slope and the outer end: the pale stones of the wall's own top, which run along it. It starts at the crown: in a battered front the drawing's highest row already lies on that. */
    const from = inFront ? high : tall, start = (tall - from) * wide / (tall - CELL), S = at(start, from), N = at(start, from, deep), s = at(wide, CELL), n = at(wide, CELL, deep);
    const rim = (y: number, h: number): Rect => [dir > 0 ? like.x - 12 : like.x + 4, like.t + y, deep, h];
    faces.push({ ...face(`${id}-top`, dir > 0 ? [S, N, n, s] : [N, S, s, n], rim(0, 96), { layers: '12', casts: 'solid' }), fit: 'stretch' });
    /* From behind nobody drew it: bricks, cut along the slope. */
    const PIECES = 4, slope = (k: number): Corner => [0, 1, 2].map(i => N[i] + (n[i] - N[i]) * k / PIECES) as Corner, low = (k: number): Corner => [slope(k)[0], foot - deep, base];
    for (let k = 0; k < PIECES; k++) faces.push(face(`${id}-back-${k}`, turned([slope(k + 1), slope(k), low(k), low(k + 1)]), [col(20, 8), like.t + 80, 8, 16], more));
    const s0: Corner = [s[0], foot, base], n0: Corner = [n[0], foot - deep, base];
    faces.push(face(`${id}-end`, dir > 0 ? [s, n, n0, s0] : [n, s, s0, n0], rim(0, Math.round(lip)), { layers: '12' }));
    rows.forEach(([a, b], y) => { if (b > a) gone.push({ layers: '1', at: [dir > 0 ? x + a * CELL : x - b * CELL, t + y * CELL, (b - a) * CELL, CELL] }); });
    return { faces, gone };
}
