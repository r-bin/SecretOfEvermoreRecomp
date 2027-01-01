// The stone dog: a greyhound that lies as a sphinx does, with its headcloth (the owner, 2027-01-01). One solid for every room that draws it, docs/3d-models/stone-dog.md.
// It is found by its graphics: docs/3d/tiles/nobilia/seated-beast.json names this model (`mesh`).
// Numbers are those of 0x08: x from the middle line (352), y ground rows, z heights. The camera sees the front; the sides, the back and the tail are ours.
import type { Corner, Face, Rect } from '../rooms/shape.mts';
import { ball, clamp, corner, cut, join, limb, look, paintOf, pieces, wave, type Net, type Piece, type Put, type Solid, type Stone, type V } from './sculpt.mts';

const { abs, max, min, hypot } = Math;
export const MID = 352, HIGH = 24, LEDGE = 15;
/** The plinth: a block with four leaning sides. Foot and top, west, north, east, south. */
export const FOOT = [304, 273, 400, 368] as const, TOP = [315, 286, 389, 360] as const;
/** `throne`: on the plinth, forelegs stretched out on both sides of the stairs (0x08, 0x09). `folded`: on the ground, forelegs folded back under it (0x36). */
export type Pose = 'throne' | 'folded';

/* ---- the body, each part on the row it has in the drawing ---- */
const trunk: Solid = (x, y, z) => {
    let d = ball(x, y, z, [0, 301, 37], [15, 12.5, 12.5]);                                          // croup
    d = join(d, limb(x, y, z, [0, 303, 39], [0, 320, 43], 10, 10.5), 8);                            // loin, drawn in
    d = join(d, ball(x, y, z, [0, 324, 42], [13.5, 13, 17]), 7);                                    // ribs, down to the floor
    d = join(d, ball(x, y, z, [0, 333, 43], [8.5, 6, 14]), 6);                                      // breastbone
    d = join(d, ball(x, y, z, [19.9, 302.4, 38], [9, 12.6, 13.2]), 6);                              // thigh, grown out of the croup
    d = join(d, limb(x, y, z, [22, 311, 38], [24, 302, 28], 5.5, 4.2), 4);                          // knee and shank
    d = join(d, limb(x, y, z, [11, 325, 53], [17, 329, 40], 6.5, 6.5), 6);                          // shoulder blade
    d = join(d, limb(x, y, z, [0, 326, 53], [0, 334, 68], 9.5, 7), 7);                              // neck, arched
    return join(d, limb(x, y, z, [0, 334, 68], [0, 340, 79], 7, 6.3), 4);
};
const LEGS: Record<Pose, Solid> = {
    throne: (x, y, z) => {
        let d = limb(x, y, z, [25, 303, 27.3], [28, 317, 27], 3.5, 3.3);                            // hind foot, turned a little out
        d = join(d, limb(x, y, z, [28.5, 318, 27], [30.5, 321.5, 26.6], 3.8, 3.4), 1.2);
        d = min(d, limb(x, y, z, [17, 329, 40], [20.5, 322, 30], 6, 5.2));                          // upper arm, back to the elbow
        d = join(d, limb(x, y, z, [20.5, 322, 29.8], [22.5, 354, 29.2], 5.3, 4.7), 4);              // forearm, flat
        d = join(d, limb(x, y, z, [22.5, 355, 28.8], [22.5, 363, 23.5], 4.9, 5), 3);                // wrist, bent over the edge
        d = join(d, ball(x, y, z, [22.5, 362.5, 23.4], [5.6, 5, 5]), 1.5);
        return join(d, ball(x, y, z, [22.5, 364.5, 18.5], [6, 5, 4.4]), 0.5);                       // toes on the ledge
    },
    folded: (x, y, z) => {
        const d = join(limb(x, y, z, [17, 329, 40], [20.5, 329, 31], 6, 5.2), limb(x, y, z, [20, 329, 30], [25.5, 315, 29], 5.6, 5.2), 4);      // elbow in front, forearm back beside the ribs
        return join(d, ball(x, y, z, [25.6, 309.5, 29.2], [6.4, 7, 5]), 1.5);                       // and the paw at the haunch
    },
};
const tail: Solid = (x, y, z) => min(limb(x, y, z, [0, 289.5, 30], [9, 288.6, 26.3], 3, 2.5), limb(x, y, z, [9, 288.6, 26.3], [24, 289.5, 26], 2.5, 1.7));      // laid along the back edge: nobody ever drew it
const headOf: Solid = (x, y, z) => {
    let h = ball(x, y, z, [0, 344, 80.5], [9.4, 10.5, 7.4]);                                        // skull
    h = join(h, ball(x, y, z, [4.4, 349.5, 82.6], [4.8, 5, 3.4]), 1);                               // two plates of the forehead
    h = join(h, limb(x, y, z, [0, 350, 79.5], [0, 360, 76.6], 4.2, 4), 2);                          // bridge
    // The snout is a wedge with a flat top and steep sides, 8 wide at the cheeks, 4 at the nose, and the jaw under it.
    const t = clamp((y - 355) / 19.5, 0, 1), u = max(0, x - 5.2 + 3.5 * t), w = max(0, abs(z - (76.8 - t)) - 1.5 + 0.35 * t);
    h = join(h, hypot(u, w, max(0, 356 - y, y - 372.2)) - 2.1, 1.6);
    h = join(h, limb(x * 0.85, y, z, [0, 350, 73], [0, 368.6, 73.9], 3.7, 2.1), 1.2);
    return cut(h, limb(x, y, z, [5, 357.2, 81.2], [10.4, 350.6, 79.8], 2.1, 1.7), 0.7);             // slanted sockets
};
const cloth: Solid = (x, y, z) => {
    let c = ball(x, y, z, [0, 334.5, 82.2], [10.6, 9, 7.5]);                                        // over the skull
    for (const [at, up, r] of [[341, 80.4, 10.2], [337.2, 80.8, 10.4], [333.6, 80.9, 10.2]]) c = min(c, max(hypot(x * 0.94, z - up) - r * 0.87, abs(y - at) - 1.9));      // three arched bands, ear to ear
    c = join(c, ball(x, y, z, [0, 335, 89.8], [2.9, 2.9, 2.1]), 0.8);                               // the boss of the crest
    c = join(c, limb(x, y, z, [7, 331, 81], [13, 330, 60], 4.6, 5), 5), c = join(c, ball(x, y, z, [0, 325, 68], [11.5, 5.6, 16]), 6);      // down to the shoulders and the nape
    c = join(c, max(limb(x, y, z, [11.5, 335.4, 77], [16, 338.4, 50], 3, 4.2), 46 - z, y - 341.2), 3);                                     // its two ends before them, flat in front
    return cut(c, ball(x, y, z, [0, 353, 76], [10.6, 13, 13]), 0.8);                                // open round the face
};
const ear: Solid = (x, y, z) => cut(max(limb(x, y, z, [7.6, 347.4, 85.6], [10.2, 343.6, 97], 4.1, 0.9), abs((y - 345.4) + (z - 90) * 0.3) - 1.9), limb(x, y, z, [7.8, 349.2, 86.4], [9.9, 345.6, 94.4], 2.9, 0.5), 0.3);

/* ---- the drawing's outline: what is dog, as [row, half width]; above these rows, by half width, nothing is drawn ---- */
const OUTLINE: Record<Pose, [number, number][]> = {
    throne: [[239.5, 3], [242, 6], [245, 9.5], [246, 23], [247, 25], [249, 27], [252, 28.5], [256, 29], [285, 29], [286.5, 31], [290, 33.5], [296, 34], [297.5, 31], [298, 29], [316, 28], [353.5, 29]],
    folded: [[239.5, 3], [242, 6], [245, 9.5], [246, 23], [247, 25], [249, 27], [252, 28.5], [256, 29], [270, 29], [271, 32], [277, 32], [278.5, 30.5], [287, 30], [288.5, 26.5], [296, 24.5], [300, 17.5], [318, 17]],
};
const DIP: [number, number][] = [[0, 239.5], [4, 240], [8, 244], [12, 248], [14.5, 251.5], [16, 250], [18, 246.5], [21, 245.5], [25, 247], [28, 252], [30, 269], [34, 272]], DIP_THRONE: [number, number][] = [...DIP.slice(0, -2), [30, 285], [34, 289]];
const along = (t: [number, number][], v: number): number => { if (v <= t[0][0]) return t[0][1]; for (let i = 1; i < t.length; i++) if (v <= t[i][0]) return t[i - 1][1] + (t[i][1] - t[i - 1][1]) * (v - t[i - 1][0]) / (t[i][0] - t[i - 1][0]); return t.at(-1)![1]; };
/** Cut along the line of sight to the outline: at the game's angle the model is exactly as large as the drawing. */
const trimmed = (of: Solid, pose: Pose): Solid => {
    const low = pose === 'throne' ? LEDGE - 0.5 : HIGH - 0.5, end = pose === 'throne' ? 353.5 : 318.5, dip = pose === 'throne' ? DIP_THRONE : DIP;
    return (X, y, z) => { const x = abs(X), q = y - z; return max(-join(-of(x, y, z), -max((x - along(OUTLINE[pose], q)) * 0.7, (along(dip, x) - q) * 0.6, (q - end) * 0.7), 1.5), low - z); };
};

export const STEP = { body: 4, head: 3, ears: 2 };
const nets = (pose: Pose, step: typeof STEP): Net[] => [
    { name: 'body', step: step.body, casts: 'solid', of: trimmed((x, y, z) => join(join(trunk(x, y, z), LEGS[pose](x, y, z), 4), tail(x, y, z), 2), pose) },
    { name: 'head', step: step.head, casts: 'air', of: trimmed(headOf, pose) }, { name: 'cloth', step: step.head, casts: 'solid', of: trimmed(cloth, pose) }, { name: 'ears', step: step.ears, casts: 'solid', of: trimmed(ear, pose) }];
/** The whole dog, without what it lies on. */
export const solidOf = (pose: Pose): Solid => { const all = nets(pose, STEP).map(n => n.of); return (x, y, z) => min(...all.map(f => f(x, y, z))); };

/* ---- its stone ---- */
export const STONE: Stone = { sheet: '1', plain: [324, 257, 9, 11], across: { rect: [365, 279, 6, 10], at: 284 }, down: { rect: [333, 300, 5, 5], at: 335 } };
/** The joints nobody drew go on with the drawn ones: the cloth's bands 7.2 apart, and the body's courses 11 high with blocks 18 long, every second course moved by half a block. */
const joints = (cloth: boolean) => ([x, y, z]: V, n: V): number[] => {
    const every = (v: number, k: number): number => v - k * Math.round(v / k);
    if (cloth) return [every(z - 49.4, 7.2)];
    if (abs(n[2]) > 0.75) return [every(y, 18)];
    const odd = Math.floor((z - HIGH) / 11) & 1;
    return [every(z - HIGH, 11), every((abs(n[0]) > abs(n[1]) ? y : x) + odd * 9, 18)];
};

/* ---- what it lies on ---- */
const plinth = ([x, y, z]: V): number => { const k = clamp(z / HIGH, 0, 1), m = (i: 0 | 1 | 2 | 3): number => FOOT[i] + (TOP[i] - FOOT[i]) * k; return max(z - HIGH, m(0) - MID - x, x - m(2) + MID, m(1) - y, y - m(3)); };
const ledge = ([x, y, z]: V): number => max(z - LEDGE, 15 - abs(x), abs(x) - 30, 356 - y, y - 368);
const dogOn = solidOf('throne');
/** Does the game's camera see this point of the plinth's top? It looks along (south, up) = (1, 1). */
function open([x, y, z]: V): boolean { for (let t = 1.2; t < 90; t += 0.8) { const q: V = [x, y + t, z + t]; if (dogOn(...q) < -0.25 || ledge(q) < -0.25) return false; } return true; }

/** Where the dog's middle line and its rows lie in a room that draws it `by` so far from 0x08. On the ground it lies 24 lower, and 24 further north for it. */
export const putAt = (by: [number, number], pose: Pose = 'throne'): Put => ({ mid: MID + by[0], row: by[1] - (pose === 'folded' ? HIGH : 0), up: pose === 'folded' ? -HIGH : 0 });
export interface Wish { id: string; by: [number, number]; pose?: Pose; step?: typeof STEP; more?: Partial<Face>; /** is this dot of the room's sheets dog? */ drawn: (x: number, y: number) => boolean; /** the sheet a piece of the picture is on */ layer?: (at: Rect) => Face['layers'] }
/** The dog as pieces. What the camera sees shows the drawing at its own place, so every dot stays where it was drawn; the rest has plain stone and joints of the same drawing (from `by`, where that room has it). */
export function stoneDog({ id, by, pose = 'throne', step = STEP, more = {}, drawn, layer = () => '1' }: Wish, stone: Stone | null = shifted(STONE, by)): Face[] {
    const all = nets(pose, step), put = putAt(by, pose), inside = (p: Piece): boolean => all.some(n => n !== p.net && p.corners.every(c => n.of(...c) < -1.2));
    const buried = (p: Piece): boolean => pose === 'throne' ? p.corners.every(c => plinth(c) < -0.5 || ledge(c) < -0.5) : p.corners.every(c => c[2] <= HIGH);
    const list = all.flatMap(n => pieces(n, [-36, 276, 12], [36, 384, 108])).filter(p => !inside(p) && !buried(p));
    look(list, pose === 'throne' ? [[[FOOT[0] - MID, FOOT[3], 0], [FOOT[2] - MID, FOOT[3], 0], [FOOT[2] - MID, FOOT[1], 0], [FOOT[0] - MID, FOOT[1], 0]], [[TOP[0] - MID, TOP[1], HIGH], [TOP[2] - MID, TOP[1], HIGH], [TOP[2] - MID, TOP[3], HIGH], [TOP[0] - MID, TOP[3], HIGH]]] : [], step.body > 4 ? 0.6 : 0.34);
    const out: Face[] = [], hide = (p: Piece): Partial<Face> => stone ? { paint: paintOf(p, stone, joints(p.net.name === 'cloth')), fit: 'stretch', layers: stone.sheet } : {};
    list.forEach((p, i) => {
        const corners = p.corners.map(c => corner(c, put)) as Face['corners'], xs = corners.map(c => c[0]), qs = corners.map(c => c[1] - c[2]), at: Rect = [min(...xs), min(...qs), max(...xs) - min(...xs), max(...qs) - min(...qs)];
        const casts = p.normal[2] > 0.1 ? { casts: p.net.casts } : {}, name = `${p.net.name}-${i}`;
        out.push({ id: `${id}-${p.seen ? '' : 'hidden-'}${name}`, corners, part: 'widget', ...casts, ...(p.seen ? { layers: layer(at) } : hide(p)), ...more } as Face);
        if (!p.seen) return;
        // At the outline a piece reaches a dot or two past the drawing and is a hole there: plain stone one step behind it on the same line of sight closes it.
        let gap = false;
        for (let y = at[1]; y < at[1] + at[3]; y++) for (let x = at[0]; x < at[0] + at[2]; x++) gap ||= !drawn(x, y);
        if (gap) out.push({ id: `${id}-hidden-rim-${name}`, corners: corners.map(([x, y, z]) => [x, y - 1, z - 1]) as Face['corners'], part: 'widget', ...hide(p), ...more } as Face);
    });
    return out;
}
export const shifted = (s: Stone, [x, y]: [number, number]): Stone => { const r = (q: Rect): Rect => [q[0] + x, q[1] + y, q[2], q[3]]; return { sheet: s.sheet, plain: r(s.plain), across: { rect: r(s.across.rect), at: s.across.at + y }, down: { rect: r(s.down.rect), at: s.down.at + x } }; };
/** How high the body stands where the drawing shows this dot of it (numbers of 0x08), 0 beside it: for whoever walks over it. */
export function highAt(x: number, q: number): number { for (let z = 100; z > HIGH; z -= 0.5) if (dogOn(x - MID, q + z, z) < 0) return z; return 0; }

/* ---- the throne ---- */
/** Rows of the drawing where a riser (dark) and a tread (light) begin, in turn. Their risers add up to the plinth's height. */
export const RISE = [340, 345, 349, 353, 357, 361, 365, 369, 373, 377, 381, 384];
const DARK: Rect = [305, 288, 8, 24];
/** Bricks in the dog's own shadow, for the floor right below it. */
const SHADE: Rect = [344, 318, 16, 8];
/** The plinth, its two ledges and the flight of stairs between the paws. `cell`: how fine its top is. */
export function seat(id: string, by: [number, number], more: Partial<Face>, cell = 4): Face[] {
    const out: Face[] = [], [x0, y0, x1, y1] = FOOT, [a0, b0, a1, b1] = TOP, H = HIGH;
    const put = (name: string, c: [V, V, V, V], paint?: Rect, extra: Partial<Face> = {}): void => { out.push({ id: `${id}-${name}`, corners: c.map(([x, y, z]): Corner => [x + by[0], y + by[1], z]) as Face['corners'], layers: '1', part: 'widget', ...(paint ? { paint: [paint[0] + by[0], paint[1] + by[1], paint[2], paint[3]] as Rect } : {}), ...extra, ...more } as Face); };
    put('west', [[a0, b0, H], [a0, b1, H], [x0, y1, 0], [x0, y0, 0]], undefined, { casts: 'solid' });
    put('east', [[a1, b1, H], [a1, b0, H], [x1, y0, 0], [x1, y1, 0]], undefined, { casts: 'solid' });
    put('hidden-north', [[a1, b0, H], [a0, b0, H], [x0, y0, 0], [x1, y0, 0]], DARK);
    // The front: both blocks beside the paws as drawn; what paws and stairs hide is dark stone.
    for (const [n, a, b, c, d] of [['front-west', a0, MID - 30, x0, MID - 30], ['front-east', MID + 30, a1, MID + 30, x1]] as const) put(n, [[a, b1, H], [b, b1, H], [d, y1, 0], [c, y1, 0]]);
    put('hidden-front', [[MID - 30, b1, H], [MID + 30, b1, H], [MID + 30, y1, 0], [MID - 30, y1, 0]], DARK);
    // The ledge below each paw.
    for (const [n, a, b] of [['west', MID - 30, MID - 16], ['east', MID + 16, MID + 30]] as const) {
        put(`ledge-${n}`, [[a, 368, LEDGE], [b, 368, LEDGE], [b, 368, 0], [a, 368, 0]]);
        put(`ledge-top-${n}`, [[a, 356, LEDGE], [b, 356, LEDGE], [b, 368, LEDGE], [a, 368, LEDGE]], undefined, { casts: 'solid' });
        put(`hidden-ledge-w-${n}`, [[a, 356, LEDGE], [a, 368, LEDGE], [a, 368, 0], [a, 356, 0]], DARK), put(`hidden-ledge-e-${n}`, [[b, 368, LEDGE], [b, 356, LEDGE], [b, 356, 0], [b, 368, 0]], DARK);
    }
    // The floor it sits on, cell by cell: as drawn where the camera sees it, else the bricks of its edge.
    const cols = [a0, 319, 323, 328, 332, 336, 340, 344, 348, 352], xs = [...cols, ...cols.slice(0, -1).reverse().map(x => 2 * MID - x)];
    for (let i = 0; i + 1 < xs.length; i++) for (let y = b0; y < b1; y += cell) {
        const x = xs[i], w = xs[i + 1] - x, h = Math.min(cell, b1 - y), yes = [[0.5, 0.5], [0.2, 0.2], [0.8, 0.2], [0.2, 0.8], [0.8, 0.8]].filter(([u, v]) => open([x + w * u - MID, y + h * v, H + 0.1])).length >= 1, shade = x >= MID - 24 && x < MID + 24 && y > 300;
        put(`${yes ? '' : 'hidden-'}floor-${x}-${y}`, [[x, y, H], [x + w, y, H], [x + w, y + h, H], [x, y + h, H]], yes ? undefined : shade ? SHADE : [315 + wave(x, 4), y - H, w, h], yes ? { casts: 'solid' } : {});
    }
    // The stairs between the paws, one flight with two cheeks.
    let row = b1, z = H;
    const L = 336, R = 368, step = (n: string, r: number, h: number): void => {
        if (r > row) for (const [k, x, a, b] of [['w', L, row, r], ['e', R, r, row]] as const) put(`hidden-step-${n}-${k}`, [[x, a, z], [x, b, z], [x, b, 0], [x, a, 0]], DARK);
        put(`step-${n}`, [[L, row, z], [R, row, z], [R, r, h], [L, r, h]], undefined, r > row ? { casts: 'solid' } : {}), row = r, z = h;
    };
    step('landing', RISE[0] + H, H);
    for (let k = 0; k + 1 < RISE.length; k++) { const tall = RISE[k + 1] - RISE[k]; k % 2 ? step(`${k}`, row + tall, z) : step(`${k}`, row, z - tall); }
    if (z !== 0) throw new Error(`the stairs end at ${z}`);
    return out;
}
