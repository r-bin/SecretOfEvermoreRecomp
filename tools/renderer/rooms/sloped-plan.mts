// Where the sloped walls of a room stand, read from the game itself: the graphics of the tiles, never a list of walls. For sloped-walls.mts.
// The drawing is an oblique view: a dot at (x, ground row, height) is drawn at row = ground row - height. A wall here is 24 high with sides of 45 degrees, so its northern
// slope is seen edge-on and what one sees of a wall covers exactly the ground it stands on. So the plan of the walls on the ground is the set of cells drawn as wall.
import type { Decoder } from '../decoder.mts';
import { paths, read, type SlopeMesh } from '../tiles/book.mts';
import { namer } from '../tiles/facts.mts';
import type { Room } from './room.mts';
import type { Rect } from './shape.mts';

/** What the drawings of a building are, by the names of their graphics (docs/3d/tiles). The wall itself is in no kit: its things say `"mesh": {"kind": "slope-wall"}`. `also`, `way`: whole things whose cells, on either layer, are wall (rock on its top), or ground (pipes). */
export interface Kit { rim: string; spine: string; ridge: string /* the one of them that runs along the building's rim */; stone1: string; gallery: string; nothing: string; crown: string; spot: string; rubble: string; broken: string; floor: string; stairs: string; pillar: string; figure: string; plate: string; jar: string; flame: string; iron: string; front: string; also?: string[]; way?: string[]; lip?: number /* so much ground lies between a floor's southern edge and the next wall's foot: a pipe's flange, drawn at the corners and hidden between them */; dark?: true /* the top is the plain dark one: its graphic is wall on either layer, and so is a cell nothing is drawn in. In the pyramid the same one colour is the canal's water */ }
const NONE: Kit = { rim: '', spine: '', ridge: '', stone1: '', gallery: '', nothing: '', crown: 'fa9e06a4 b95177ed', spot: '', rubble: '', broken: '', floor: '', stairs: '', pillar: '', figure: '', plate: '', jar: '', flame: '', iron: '', front: '' };
/** The pyramid's mazes: copings on the front layer, a dark spot the artist left on the back one where a crouching figure hides the wall, small stones that wall up an opening, and, half brick, half stones, the wall's own broken edge beside them. */
export const PYRAMID: Kit = {
    rim: '988f5a1d db2933b5 d93a9fd6 aa1da8da 20d2e68e 9bedf8af', spine: '77f0cc38 9f50a3df', ridge: '9f50a3df', stone1: '77f0cc38 9f50a3df 788ae99e d7fd04c3 20d2e68e 4131828a 9bedf8af 54fe56ea 7dac19c3 988f5a1d db2933b5',
    gallery: '5697e265 9e20738b 7d043d37 85c3aa2e 3a3dded6', nothing: '112f22e2', crown: NONE.crown, spot: 'd93d3800 793770c9 e5b181d0 4ad9d571 2ae4e0d3 0921ff41 22873a12',
    rubble: '094a0a99 67a728f0 7a96caa3 b120eee2 10985863 d34b13cb 6396ac06 fa694e24', broken: '10985863 d34b13cb', floor: '3ba27df5 f68338b0 aaa516dc 735b052b 5b05c317 d1079122', stairs: '653f58a7 2b2d2e55 7817f849 a89f0d68', pillar: '3f6cee86',
    figure: '16600058 b883df9e b0104229 68772a3d 9d7954e9 3471d567 18e390bc 7fda23a7 feb52814 e489abfb e2c9cbc8 22873a12', plate: 'ca61b5a1 4305540b d6ab1a89 a7b537c5', jar: '6cb74aae 93d49dee 3bf837c1 be86bf76', flame: 'f1e74d74', iron: '47f09f8b', front: '2cfff30e 7f50d40d' };
/** The sewers below the castles: the same blocks with a dark top, half pipes between them, cave rock over their tops. */
export const SEWER: Kit = { ...NONE, crown: `${NONE.crown} 7661139d`, also: ['volcano/scaled-cliff', 'volcano/dark-rim', 'common/plain-colour'], way: ['works/half-pipe', 'works/barricade', 'ebon/street-cobbles', 'works/pipe-water', 'common/chest', 'keep/plank-door'], lip: 8, dark: true };

/** The cross-section, from the book: one for every room that draws it. */
export function slopeMesh(): { mesh: SlopeMesh & { part: 'front' }; parts: Record<SlopeMesh['part'], Set<string>> } {
    const parts = { front: new Set<string>(), side: new Set<string>(), top: new Set<string>() }; let mesh: (SlopeMesh & { part: 'front' }) | undefined;
    for (const thing of paths()) { const t = read(thing); if (t.mesh?.kind !== 'slope-wall') continue; if (t.mesh.part === 'front') mesh = t.mesh; for (const g of Object.keys(t.tiles)) parts[t.mesh.part].add(g); }
    if (!mesh) throw new Error('no front with a mesh "slope-wall" in docs/3d/tiles');
    return { mesh, parts };
}

/** A kit in the numbers of this room's graphics. */
export type Sets = Record<Exclude<keyof Kit, 'also' | 'way' | 'dark' | 'lip'>, Set<number>> & { brick: Set<number>; top: Set<number>; also: Set<number>; way: Set<number>; dark: boolean };
export function setsOf(d: Decoder, r: Room, kit: Kit): Sets {
    const name = namer(d), used = new Map<string, number[]>(), { parts } = slopeMesh();
    for (const key of [r.key1, r.key2]) for (const g of new Set(Array.from(key, k => k < 0 ? -1 : k >> 2))) if (g >= 0) { const h = name(g), l = used.get(h) ?? []; if (!l.includes(g)) l.push(g); used.set(h, l); }
    const numbers = (names: Iterable<string>): Set<number> => new Set([...names].flatMap(h => used.get(h) ?? [])), things = (l: string[] = []): Set<number> => numbers(l.flatMap(t => { const f = read(t); return [...Object.keys(f.tiles), ...Object.keys(f.frames ?? {})]; }));
    const broken = new Set(kit.broken.split(' ')), out: Record<string, unknown> = { brick: numbers([...parts.front, ...parts.side, ...(kit.dark ? parts.top : [])].filter(h => !broken.has(h))), top: numbers(parts.top), also: things(kit.also), way: things(kit.way), dark: !!kit.dark };
    for (const [k, v] of Object.entries(kit)) if (typeof v === 'string') out[k] = numbers(v.split(' ').filter(Boolean));
    return out as Sets;
}

export interface Gate { x: number; y: number }      /** its western pillar's cell: 64 wide, pillars 48 tall below row y */
export interface Flight { at: Rect; up: boolean }
export interface Plan { w: number; h: number; solid: Uint8Array; raised: Uint8Array; gates: Gate[]; flights: Flight[]; g1: Int32Array; g2: Int32Array }

/** `fix`: what only a kit knows of its plan, before the general passes. */
export function planOf(r: Room, s: Sets, fix?: (solid: Uint8Array, g1: Int32Array, g2: Int32Array) => void): Plan {
    const brick = (g: number): boolean => s.brick.has(g);
    const w = r.cw, h = r.ch, n = w * h, g1 = r.key1.map(k => k < 0 ? -1 : k >> 2), g2 = r.key2.map(k => k < 0 ? -1 : k >> 2), solid = new Uint8Array(n), raised = new Uint8Array(n);
    const near = (c: number): number[] => [c % w ? c - 1 : -1, c % w < w - 1 ? c + 1 : -1, c - w, c + w].filter(q => q >= 0 && q < n);
    for (let c = 0; c < n; c++) solid[c] = brick(g2[c]) || s.rim.has(g2[c]) || s.gallery.has(g2[c]) || s.spot.has(g2[c]) || s.crown.has(g1[c]) || s.stone1.has(g1[c]) || s.top.has(g1[c]) && s.dark || s.also.has(g1[c]) || s.also.has(g2[c]) || s.dark && g1[c] < 0 && g2[c] < 0 ? 1 : 0;
    fix?.(solid, g1, g2);
    /* The black outside is solid; the same black below a jar or a figure is ground nobody painted. */
    for (let c = 0, all: number[], been = new Uint8Array(n); c < n; c++) if (s.nothing.has(g2[c]) && g1[c] < 0 && !been[c]) {
        all = [c], been[c] = 1;
        for (let k = 0; k < all.length; k++) for (const q of near(all[k])) if (s.nothing.has(g2[q]) && g1[q] < 0 && !been[q]) been[q] = 1, all.push(q);
        if (all.length > 12) for (const q of all) solid[q] = 1;
    }
    /* Whatever is painted above the northern wall belongs to it. */
    for (let x = 0; x < w; x++) for (let y = 0; y < 8 && !brick(g2[y * w + x]); y++) solid[y * w + x] = 1;
    /* A gate: two pillars 48 apart; between them the wall is open, and it goes on over them. */
    const gates: Gate[] = [];
    for (let c = 0; c < n; c++) if (s.pillar.has(g1[c]) && s.pillar.has(g1[c + 3]) && solid[c - 2 * w] && solid[c - w]) gates.push({ x: c % w * 16, y: (c / w | 0) * 16 });
    /* Its opening counts as wall here; sloped-walls.mts cuts it. So does a piece walled up with small stones that has no pillars, and what a coffin hides of a front it stands at. */
    for (const { x, y } of gates) for (const j of [0, 1]) for (const i of [0, 1, 2, 3]) solid[(y / 16 + j) * w + x / 16 + i] = 1;
    const ground = (c: number): boolean => s.floor.has(g2[c]) || s.stairs.has(g2[c]) || s.stairs.has(g1[c]) || s.way.has(g1[c]) || s.way.has(g2[c]);
    for (let c = 0; c < n; c++) if (s.rubble.has(g2[c])) solid[c] = 1;
    for (let c = w; c < n; c++) if (!solid[c] && solid[c - 1] && solid[c - w] && !ground(c)) {
        let k = 1;
        while (k < 6 && !solid[c + k] && solid[c + k - w] && !ground(c + k)) k++;
        if (k < 6 && solid[c + k]) for (let i = 0; i < k; i++) solid[c + i] = 1;
    }
    /* The sill before stairs that lead down is ground, not a coping. */
    for (let c = 0; c + w < n; c++) if (s.rim.has(g2[c]) && s.stairs.has(g2[c + w])) solid[c] = 0;
    /* The end of a socket drawn over the strip of a wall from north to south: wall above it, below it and beside it. */
    for (let c = w; c < n - w; c++) if (!solid[c] && solid[c - w] && solid[c + w] && (solid[c - 1] || solid[c + 1]) && !ground(c) && !s.pillar.has(g2[c])) solid[c] = 1;
    /* A gate that stands free is no wall. */
    for (let c = 0, been = new Uint8Array(n); c < n; c++) if (solid[c] && !been[c]) {
        const all = [c]; been[c] = 1;
        for (let k = 0; k < all.length; k++) for (const q of near(all[k])) if (solid[q] && !been[q]) been[q] = 1, all.push(q);
        if (all.length < 8) for (const q of all) solid[q] = 0;
    }
    /* Stairs: which are drawn on either layer. */
    const flights: Flight[] = [], seen = new Uint8Array(n), step = (c: number): boolean => s.stairs.has(g1[c]) || s.stairs.has(g2[c]);
    for (let c = 0; c < n; c++) if (step(c) && !seen[c]) {
        let wide = 1, tall = 1;
        while (step(c + wide)) wide++;
        while (step(c + tall * w)) tall++;
        for (let j = 0; j < tall; j++) for (let i = 0; i < wide; i++) seen[c + j * w + i] = 1;
        flights.push({ at: [c % w * 16, (c / w | 0) * 16, wide * 16, tall * 16], up: false });
    }
    /* A floor that touches a rim from the side, with no slope between the two, lies as high as the rim: the terraces of the towers and the plateau of 0x57. */
    const plain = (c: number): boolean => s.spine.has(g1[c]) && !brick(g2[c]), open = (c: number): boolean => !solid[c] && !step(c), done = new Uint8Array(n);
    const wall = (c: number): boolean => gates.some(q => c % w * 16 >= q.x && c % w * 16 < q.x + 64 && (c / w | 0) * 16 >= q.y - 32 && (c / w | 0) * 16 < q.y + 32);
    for (let c = 0; c < n; c++) if (open(c) && !done[c] && !wall(c)) {
        const all = [c]; done[c] = 1;
        for (let k = 0; k < all.length; k++) for (const [dx, dy] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) {
            const x = all[k] % w + dx, y = (all[k] / w | 0) + dy, q = y * w + x;
            if (x >= 0 && y >= 0 && x < w && y < h && open(q) && !done[q] && !wall(q)) done[q] = 1, all.push(q);
        }
        const beside = all.filter(q => (q % w && plain(q - 1)) || (q % w < w - 1 && plain(q + 1))).length;
        if (beside >= 2 && beside * 8 > Math.sqrt(all.length)) for (const q of all) raised[q] = 1;
    }
    for (const f of flights) { const [x, y, fw] = f.at, above = (y / 16 - 1) * w + x / 16; f.up = !!raised[above] && fw > 0; }
    return { w, h, solid, raised, gates, flights, g1, g2 };
}
