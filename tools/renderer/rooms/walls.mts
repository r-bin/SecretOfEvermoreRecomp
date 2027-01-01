// The walls of a room cut into rock or stone, read off its drawing: upright all round, one height, the sides nobody painted in the northern wall's own paint (docs/renderer/halls.md, *The four walls*).
//
// The owner's rule (2026-12-30): in 3D the eastern, western and southern wall look like the northern one. What the drawing gives:
//   north   the wall is painted; its foot is the row where the rock ends, and its paint reaches `high` rows up from there. It stands tile by tile in its own paint
//   sides   a strip of rock 8 to 16 wide with black beyond: the *top* of the side wall. It lies at `high`, and below its edge at the floor stands an upright face nobody painted: in the northern wall's paint, as long as
//           drawn, twice as high (only the lit lower half), for from above one sees it squeezed to a third and rows of the drawn size run together into fibres
//   south   a painted rim with black below: the *top* of the southern wall. So it lies `high` rows further south than it is drawn, and the floor goes on to there
//           Near the map's southern edge that slides out of the picture, for what is high is drawn larger: there say `seen`, and the wall moves north and inwards along the line of sight, until its rim lies where 2D draws it
// So the floor's outline in the drawing is the outline on the ground, only that every point of a southern edge moves `high` rows to the south. Its edges are the walls; whatever is no floor is black at that height.
import type { Corner, Face, Gone, Point, Rect, Shape } from './shape.mts';
import type { Decoder } from '../decoder.mts';
import { loadRoom, type Room } from './room.mts';

export interface Paint { rect: Rect; layers: '1' | '2' | '12' }
export interface Said {
    sheet?: true;                        /** hidden floor inside the map is the room's own ground, drawn like the cell `from` names (`clean`), and no piece laid over a hole: water stays water */
    steep?: number;                      /** a piece of the outline more than 12 long and so many times as long as wide is a side (5): a slanting front takes the drawing as wide as it is seen, and at 3 to 1 that was drawn out six times */
    stands?: Set<number>;                /** cells of the front layer where a thing stands before the wall as a body of its own: the wall is not painted with it */
    mask?: Uint8Array;                   /** the floor, dot by dot, by the reader of a kind of room that knows its graphics (castle.mts): then no palette is asked */
    look?: (r: Room) => void;            /** the room as its walls are read: a layer that is only light or shade goes, the lamp of 0x4B */
    high: number;                        /** how high the wall stands */
    rock: number[];                      /** palettes of the wall and of the black outside */
    paint: Paint;                        /** a piece of the northern wall whose foot is one row: as high as the wall, or less where no straight piece is that high; a whole number of tiles wide */
    black: Paint;                        /** a cell of what lies outside */
    only?: Rect[];                       /** floors that touch one of these; without it all of them */
    floor?: Rect[]; wall?: Rect[];       /** drawing that is floor or wall whatever its palette: a rib cage in the wall's colours, a door's dark */
    tops?: Rect[];                       /** rock at the floor's side whose top is drawn, wider than the strip that stands for a wall: it lies at `high` as it is painted */
    within?: Rect[];                     /** only here, in rows of the drawing, whole tiles: elsewhere the general rules keep their walls */
    leave?: Rect[];                      /** northern feet in here get no face: something else stands there, the arch over a pipe */
    north?: false;                       /** the northern walls are somebody else's: no faces for them */
    keep?: Rect[];                       /** tiles at the wall that are no level floor: their height stays with the general rules */
    never?: number[];                    /** palettes of the back layer that are no ground to copy: pipes, water, lava */
    from?: (cx: number, cy: number) => Point | undefined;   /** the cell to paint the hidden floor from, where the usual choice is wrong */
    base?: (x: number, row: number) => number;              /** how high the floor lies at the wall's foot */
    small?: number;                      /** patches of floor with fewer dots are none */
    ground?: (cx: number, cy: number) => boolean;           /** where rock and floor share a palette: false for cells whose back layer shows no ground. Where the floor reaches into one it is painted from `from` */
    stay?: number[];                     /** palettes of the front layer whose things stand before the wall and stay with the general rules */
    before?: number[];                   /** palettes of the front layer that stand before the northern wall and are not painted on it: the wall behind them comes from the back layer */
    lit?: number;                        /** so many rows of the paint, from its foot up, cover the other three walls; without it the lower half */
    full?: true;                         /** every front stands `high`, slanting ones too, closed up to one level edge. Where the drawing shows less rock over a foot (floor or the black of a rim comes sooner), the rows above that take the top of `paint`; where the drawing closes a front lower, its dark upper edge moves up and `paint` fills in under it. Without it such
                                          *  a front ends where its rock does, and a piece leans from there to the rim behind: right for a low rock, but beside a wall a ledge, a spike and a hole. Tips of rock first go with `tips` */
    exact?: boolean;                     /** slanting fronts have a top up to their own edge, and nothing but the wall's rim lies on it: say it for every new room */
    cuts?: { floor?: true; poly: Point[] }[];   /** the outline by hand, where the drawn foot is a stair of small steps: these pieces are floor, or wall, in this order */
    part?: Face['part'];
    seen?: Seen;                         /** the southern rim is seen where 2D draws it, 4 dots off at most: its foot stands not `high` rows south of the drawing but on the line of sight, reckoned from the middle of the picture. The black lies as one lid over all that is no floor, the drawn rim on it (*The southern rim*, below) */
}
/** What is H high is drawn 600 / (600 - 2 (H - 16)) times as large as the ground, away from the middle of the picture. `eye`: that middle, where he stands at this place of the rim: the least and the most x it can have there,
 *  for the camera goes along with him only when he is far from it, and its row. The mean of the two is taken, but beside a way that leaves the drawing the one from which the wall covers least of whoever walks there. `past`: so many rows go on where a way leaves the drawing in the south.
 *  `lid`: where the black lies, in rows of the drawing; without it the whole map and 64 dots around it. A piece can have a paint of its own: dark rock that repeats every 16 dots, from an area of 48 by 48 and more, laid at its drawn size; `black`: black in any light.
 *  `strip`: which layer has the drawn strip in a cell, nothing for a cell that has something else there: shade, goods. Without it the front layer. `out`: so far beyond the drawn line the side walls stand, their strips with them.
 *  `lobes`: a rock that stands out from a side, with floor behind it, is so thick at least: its back is no further south than that before its own front's foot, though its rim says so.
 *  `comb`: ground and rim are drawn on one layer: only the strip beyond the outline is taken, in slices so wide.
 *  `glow`: so near to the walls' edge the lid throws no shadow: a lamp somebody carries burns below it, and the rim lay in the shadow of its own wall.
 *  `plain`: no drawn strip along the sides: where their paint fades into the dark above like the northern wall's, a lit strip beyond it hung there alone. The number is how many rows from its foot the paint is clear: a side between two pieces of the
 *  southern rim takes these alone, over and over, for its upper edge meets the lit rim.
 *  `bevel`: a side ends where it is drawn to end, and a slanting piece goes on from there to the rim's first corner. Without it the side goes on to the rim's row and the wall turns there at a right angle: seen from the way, a square corner over the floor. Only where the side comes from the north: one that goes on to the south, beside a rock's front, begins at the rim's row.
 *  `lip`: the southern walls stand so far back under the black's edge, less where the rock is thin. The edge stays on the drawn line; right below it the inner face of every piece that runs north to south showed as a lit wedge between rim and floor, and hid whoever walks there.
 *  `room`: says where he walks. There a rim that slants or runs north to south stands `out` further out as well, strip and wall together, at most a quarter of the rock's width: he is 18 wide, and on the drawn line it hid half of him. Give the outline unmoved there (`aside`, `rims`).
 *  `bare`: where the drawn wall is on the back layer, its rock and rim leave the ground between the drawn line and the moved wall (`clean` alone does nothing there: a dot has to be taken away first). It says what a dot of the drawing is: 1 wall, 0 floor (a few of them may go along: the same ground lies below), 2 water, which stays.
 *  `ledge`: a level piece of the drawn strip, a tile wide; it goes on with it from the drawn corner to the side wall, where only the wide picture looks. */
export interface Seen { eye: (x: number, row: number) => [number, number, number]; past?: number; lid?: { at: Rect; paint?: Paint; black?: true }[]; out?: number; lobes?: number; comb?: number; glow?: number; plain?: number; bevel?: true; lip?: number; room?: (x: number, y: number) => boolean; bare?: (x: number, y: number) => 0 | 1 | 2; ledge?: Rect; strip?: (cx: number, cy: number) => '1' | '2' | undefined }
/** The middle of the picture where the game's camera goes along with him inside these bounds: it moves when he is 56 dots to a side of it, 56 below or 8 above (measured in 0x30). So at one place it can lie anywhere between, and a rim made for the mean, 24 above him,
 *  is up to 17 rows lower than in 2D where he came from the north, up to 12 higher where he came from a way out below. */
export const follows = ([x0, x1]: Point, [y0, y1]: Point) => (x: number, row: number): [number, number, number] => [Math.min(x1, Math.max(x0, x - 56)), Math.max(x0, Math.min(x1, x + 56)), Math.min(y1, Math.max(y0, row - 24))];
export interface Built { shapes: Shape[]; faces: Face[]; gone: Gone[]; clean: { to: Rect; from: Point }[]; log: string[]; floor: Uint8Array; loops: Point[][]; stand: Point[][]; ends: string[] }

/** Tips: where rock juts out in front of a way, `wide` at most, with no more than `most` rows of it drawn before the floor behind shows again, beside rock that is much deeper. No wall as high as its neighbours fits in there: it would hide whoever walks behind.
 *  They become floor in `m`, so the side goes straight on to the front's line. Given back: columns [x, first row of rock, foot], for whoever wants to set a low stone there. */
export function tips(m: Uint8Array, w: number, h: number, most = 48, wide = 20): [number, number, number][][] {
    type Col = [number, number, number]; const runs: Col[][] = [], deep = (x: number, y: number): number => { let t = 0; while (y - 1 - t >= 0 && !m[(y - 1 - t) * w + x]) t++; return y - 1 - t < 0 ? 999 : t; };
    for (let x = 0; x < w; x++) for (let y = 1; y < h; y++) if (m[y * w + x] && !m[(y - 1) * w + x]) { const t = deep(x, y); if (t > most) continue; const r = runs.find(q => q.at(-1)![0] === x - 1 && Math.abs(q.at(-1)![2] - y) <= 12); if (r) r.push([x, y - t, y]); else runs.push([[x, y - t, y]]); }
    /* Beside one end the rock is much deeper, beside the other there is none. */
    const beside = ([x, a, f]: Col, step: number): number => { const u = x + step; if (u < 0 || u >= w) return 999; let any = false; for (let y = a; y < f; y++) any ||= !m[y * w + u]; if (!any) return 0; for (let y = f + 12; y >= a; y--) if (m[y * w + u] && !m[(y - 1) * w + u]) return deep(u, y); return 999; };
    const out = runs.filter(r => { const l = beside(r[0], -1), e = beside(r.at(-1)!, 1); return r.length <= wide && (l > most && !e || e > most && !l); });
    for (const r of out) for (const [x, a, f] of r) for (let y = a; y < f; y++) m[y * w + x] = 1;
    return out;
}

const BACK = 0.7;
/** The drawn tip as a low stone at the wall's foot: an upright front in its own paint, and a back that falls away behind it, a little more steeply than the line of sight from the outermost place of the camera (0.75 rows for each dot of height, 1 in the middle): from there it was a streaked wedge on the floor. So it stands where he is stopped, and hides nobody. `out`: so far the wall behind it was moved; `foot`: the row of the front's foot there; `most`: the wall's height, no stone is higher. */
export function spurs(list: [number, number, number][][], out: number, foot: (x: number, row: number) => number, extra: Partial<Face> & { paint: Rect; layers: Face['layers'] }, most = 999): Face[] {
    return list.flatMap(t => {
        /* From the wall (0) to the point (1): the outline's two lines, straight. */
        const high = t.map(([, a, f]) => f - a), west = high[0] < high.at(-1)!, c = west ? [...t].reverse() : t, s = west ? -1 : 1, n = c.length, x0 = west ? c[0][0] + 1 : c[0][0], [, a0, f0] = c[0], [, a1, f1] = c[n - 1];
        const at = (k: number): [number, number, number] => { const f = k < 0 ? foot(x0 + s * k, f0) : f0 + (f1 - f0) * k / n; return [x0 + s * k, f, Math.max(0.5, Math.min(most, f - a0 - (a1 - a0) * k / n))]; }, cuts = [-out - 0.5, 0, n / 2, n], { paint, ...rest } = extra;
        return cuts.slice(1).flatMap((e, i): Face[] => {
            const [p, q] = [at(cuts[i]), at(e)].sort((u, v) => u[0] - v[0]), id = `spur-${c[0][0]}-${f0}-${i}`;
            return [{ id, corners: [p, q, [q[0], q[1], 0], [p[0], p[1], 0]], ...rest } as Face, { id: `${id}-back`, corners: [[p[0], p[1] - BACK * p[2], 0], [q[0], q[1] - BACK * q[2], 0], [q[0], q[1], q[2]], [p[0], p[1], p[2]]], paint: [paint[0], paint[1], Math.max(1, Math.round(q[0] - p[0])), Math.max(1, Math.min(paint[3], Math.round(Math.max(p[2], q[2]))))], fit: 'stretch', ...rest, takes: undefined } as Face];
        });
    });
}

/** An outline whose sides stand `by` further out wherever `walked` says he goes along them: he is 18 wide, and nearer the wall cut him. A run of upright pieces moves as one; a rock that stands out gets shorter, and in a
 *  corner the wall goes on, `by` wide. `short` takes the places where there was no room, `least` is the shortest side that moves. For `cuts`; say the same number in `seen.out`.
 *  `rims`: a short side between two pieces of a southern rim stays: the rim is seen where it is drawn, and moved the wall stood behind its own strip, with floor between the two. */
export function aside(l: Point[], walked: (x: number, y: number) => boolean, by: number, short: string[] = [], least = 8, rims = false): Point[] {
    const n = l.length, up = (a: Point, b: Point): boolean => Math.abs(b[0] - a[0]) <= 2 && Math.abs(b[1] - a[1]) > 4, out: Point[] = [];
    /* How far each side moves: a run of upright pieces moves as one. */
    const run = new Int32Array(n).fill(-1); let runs = 0; const first = l.findIndex((a, i) => !up(a, l[(i + 1) % n]));
    for (let k = 0; k < n; k++) { const i = (first + k) % n; if (up(l[i], l[(i + 1) % n])) run[i] = run[(i + n - 1) % n] >= 0 ? run[(i + n - 1) % n] : runs++; }
    const move = Array.from({ length: runs }, (_, r) => {
        let sum = 0, all = 0, way = 0;
        l.forEach((a, i) => { if (run[i] !== r) return; const b = l[(i + 1) % n], s = Math.sign(b[1] - a[1]); way += b[1] - a[1]; for (let y = Math.min(a[1], b[1]) + 1; y < Math.max(a[1], b[1]); y += 2) all++, sum += +walked(Math.round(a[0]) - s * 4 - (s > 0 ? 1 : 0), Math.round(y)); });
        const own = l.map((_, i) => i).filter(i => run[i] === r), west = (i: number): boolean => l[(i + 1) % n][0] < l[(i + n) % n][0];
        if (rims && west((own.find(i => run[(i + n - 1) % n] !== r)! + n - 1) % n) && west((own.find(i => run[(i + 1) % n] !== r)! + 1) % n)) return 0;
        return sum > all * 0.5 && Math.abs(way) >= least ? by * Math.sign(way) : 0;
    });
    /* A rock that stands out gets shorter: its sides end where the moved line cuts the edge before or after them. In a corner the wall goes on, 9 wide. */
    const drop = new Uint8Array(n), put = new Map<number, Point[]>();
    for (let r = 0; r < runs; r++) if (move[r]) {
        const own = l.map((_, i) => i).filter(i => run[i] === r), s = own.find(i => run[(i + n - 1) % n] !== r)!, e = (s + own.length) % n;
        for (const [v, step] of [[s, -1], [e, 1]] as [number, number][]) {
            const x1 = l[v][0] + move[r], next = l[(v + step + n) % n], inward = Math.sign(next[0] - l[v][0]) === Math.sign(move[r]);
            if (!inward) { put.set(v, step < 0 ? [l[v], [x1, l[v][1]]] : [[x1, l[v][1]], l[v]]); continue; }
            /* Along the outline to where it comes to the moved line. */
            let a = v, done = false;
            for (let k = 0; k < 6 && !done; k++) { const b = (a + step + n) % n, [ax, ay] = l[a], [bx, bY] = l[b]; if (run[step < 0 ? b : a] >= 0) break; if ((bx - x1) * (ax - x1) <= 0 && ax !== bx) { put.set(v, [[x1, ay + (bY - ay) * (x1 - ax) / (bx - ax)]]); for (let q = v; q !== a; ) q = (q + step + n) % n, drop[q] = 1; done = true; } a = b; }
            if (!done) short.push(`${l[v].map(Math.round)}`), put.set(v, [[x1, l[v][1]]]);
        }
        for (const i of own) if (i !== s) put.set(i, [[l[i][0] + move[r], l[i][1]]]);
    }
    l.forEach((a, i) => { if (!drop[i]) out.push(...put.get(i) ?? [a]); });
    return out;
}

/** Per dot: 1 floor. The front layer counts first, a dot of a rock palette is wall, and so is one nobody painted. */
export function floorOf(d: Decoder, r: Room, s: Said): Uint8Array {
    const maps = d.maps as any, raw = maps.applyObjectStates(d.rom, maps.decodeRoom(d.rom, r.id), {}), out = new Uint8Array(r.w * r.h);
    for (let y = 0; y < r.h; y++) for (let x = 0; x < r.w; x++) {
        const i = y * r.w + x, cy = y >> 4, cx = x >> 4, one = r.bg1.data[i * 4 + 3] > 0, two = r.bg2.data[i * 4 + 3] > 0;
        const pal = one ? raw.layer1VramWords[cy][cx] >> 10 & 7 : two ? raw.layer2VramWords[cy][cx] >> 10 & 7 : -1;
        out[i] = +(pal >= 0 && !s.rock.includes(pal));
    }
    if (s.mask) out.set(s.mask);
    const put = (list: Rect[] | undefined, v: number): void => { for (const [x, y, w, h] of list ?? []) for (let q = Math.max(0, y); q < Math.min(r.h, y + h); q++) out.fill(v, q * r.w + Math.max(0, x), q * r.w + Math.min(r.w, x + w)); };
    put(s.wall, 0), put(s.floor, 1);
    return out;
}

/** Patches of equal value, by their four neighbours. */
function patches(m: Uint8Array, w: number, h: number): { of: Int32Array; size: number[]; value: number[]; box: Rect[] } {
    const of = new Int32Array(w * h).fill(-1), size: number[] = [], value: number[] = [], box: Rect[] = [], todo = new Int32Array(w * h);
    for (let s = 0; s < w * h; s++) {
        if (of[s] >= 0) continue;
        const k = size.length; let end = 0, x0 = w, y0 = h, x1 = 0, y1 = 0;
        todo[end++] = s, of[s] = k;
        for (let n = 0; n < end; n++) {
            const i = todo[n], x = i % w, y = (i - x) / w;
            x0 = Math.min(x0, x), x1 = Math.max(x1, x), y0 = Math.min(y0, y), y1 = Math.max(y1, y);
            for (const j of [x ? i - 1 : -1, x + 1 < w ? i + 1 : -1, y ? i - w : -1, y + 1 < h ? i + w : -1]) if (j >= 0 && of[j] < 0 && m[j] === m[s]) of[j] = k, todo[end++] = j;
        }
        size.push(end), value.push(m[s]), box.push([x0, y0, x1 + 1 - x0, y1 + 1 - y0]);
    }
    return { of, size, value, box };
}

/** The foot of a painted wall is a row of round lobes, one per tile: they stand on their lowest row, the whole tile. */
function squareFeet(m: Uint8Array, w: number, h: number): void {
    for (let cx = 0; cx < w >> 4; cx++) {
        const starts: [number, number][] = [];
        for (let x = cx * 16; x < cx * 16 + 16; x++) for (let y = 1; y < h; y++) if (m[y * w + x] && !m[(y - 1) * w + x]) starts.push([x, y]);
        starts.sort((a, b) => a[1] - b[1]);
        for (let k = 0; k < starts.length;) {
            let e = k + 1;
            while (e < starts.length && starts[e][1] - starts[e - 1][1] <= 5 && starts[e][1] - starts[k][1] <= 14) e++;
            const group = starts.slice(k, e), low = group.at(-1)![1];
            const wide = new Set(group.map(g => g[0]));
            if (wide.size >= 9) {
                for (const [x, y] of group) for (let q = y; q < low; q++) m[q * w + x] = 0;
                /* A dot or three at the tile's edge are open further up: a seam between two columns of rock. */
                if (wide.size >= 12) for (let x = cx * 16; x < cx * 16 + 16; x++) if (!wide.has(x)) for (let q = low - 1; q > low - 40 && q >= 0 && m[q * w + x]; q--) m[q * w + x] = 0;
            }
            k = e;
        }
    }
}

/** Outlines of the floor, each a loop with the floor at its right hand: along a northern wall it runs east, along a southern one west. */
export function outlines(m: Uint8Array, w: number, h: number): Point[][] {
    const at = (x: number, y: number): number => x < 0 || y < 0 || x >= w || y >= h ? 0 : m[y * w + x], next = new Map<number, number[]>(), W = w + 1;
    const edge = (x0: number, y0: number, x1: number, y1: number): void => { const k = y0 * W + x0; (next.get(k) ?? next.set(k, []).get(k)!).push(y1 * W + x1); };
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) if (at(x, y)) {
        if (!at(x, y - 1)) edge(x, y, x + 1, y);
        if (!at(x + 1, y)) edge(x + 1, y, x + 1, y + 1);
        if (!at(x, y + 1)) edge(x + 1, y + 1, x, y + 1);
        if (!at(x - 1, y)) edge(x, y + 1, x, y);
    }
    const loops: Point[][] = [];
    for (const first of next.keys()) while (next.get(first)?.length) {
        const loop: number[] = [first];
        let from = first, p = next.get(first)!.pop()!;
        while (p !== first) {
            loop.push(p);
            const out = next.get(p)!, dir = p - from;
            /* Where two loops touch at a corner: turn right, so that they stay two. */
            const right = dir === 1 ? W : dir === W ? -1 : dir === -1 ? -W : 1, k = Math.max(0, out.findIndex(q => q - p === right));
            from = p, p = out.splice(k, 1)[0];
        }
        loops.push(loop.map(k => [k % W, Math.floor(k / W)] as Point));
    }
    return loops;
}

/** Fewer points: none further than `eps` off (Douglas and Peucker), on a closed loop. Straight runs of 9 and more keep their ends. */
export function simple(loop: Point[], eps: number): Point[] {
    const n = loop.length, corner = loop.map((p, i) => { const a = loop[(i + n - 1) % n], b = loop[(i + 1) % n]; return (b[0] - a[0] !== 0 && b[1] - a[1] !== 0); });
    let pts = loop.filter((_, i) => corner[i]);
    const m = pts.length, keep = new Uint8Array(m);
    pts.forEach((p, i) => { const q = pts[(i + 1) % m]; if (Math.abs(p[0] - q[0]) + Math.abs(p[1] - q[1]) >= 9) keep[i] = keep[(i + 1) % m] = 1; });
    if (!keep.some(v => v)) keep[0] = 1, keep[m >> 1] = 1;
    const marks = [...keep.keys()].filter(i => keep[i]);
    const cut = (a: number, b: number): void => {
        const [ax, ay] = pts[a % m], [bx, by] = pts[b % m], l = Math.hypot(bx - ax, by - ay) || 1;
        let far = eps, at = -1;
        for (let k = a + 1; k < b; k++) { const [x, y] = pts[k % m], d = Math.abs((bx - ax) * (y - ay) - (by - ay) * (x - ax)) / l; if (d > far) far = d, at = k; }
        if (at >= 0) keep[at % m] = 1, cut(a, at), cut(at, b);
    };
    marks.forEach((a, k) => cut(a, k + 1 < marks.length ? marks[k + 1] : marks[0] + m));
    return pts.filter((_, i) => keep[i]);
}

/** Pieces of the northern wall that can paint the other three: `high` rows of nothing but rock over one straight foot, a whole number of tiles wide. The widest first. */
export function straight(d: Decoder, id: number, s: Pick<Said, 'high' | 'rock' | 'floor' | 'wall'>): { rect: Rect; bright: number }[] {
    const r = loadRoom(d, id), m = floorOf(d, r, s as Said), out: { rect: Rect; bright: number }[] = [];
    squareFeet(m, r.w, r.h);
    const feet = Array.from({ length: r.cw }, (_, cx) => { const f: number[] = []; for (let y = s.high + LOBES; y < r.h; y++) { let all = true; for (let x = cx * 16; x < cx * 16 + 16 && all; x++) all = !m[(y - 1) * r.w + x] && !!m[y * r.w + x]; if (all) f.push(y); } return f.filter(y => { for (let q = y - s.high - LOBES; q < y; q++) for (let x = cx * 16; x < cx * 16 + 16; x++) if (m[q * r.w + x]) return false; return true; }); });
    for (let cx = 0; cx < r.cw; cx++) for (const y of feet[cx]) {
        if (cx && feet[cx - 1].includes(y)) continue;
        let e = cx; while (e < r.cw && feet[e].includes(y)) e++;
        const rect: Rect = [cx * 16, y - LOBES - s.high, (e - cx) * 16, s.high]; let sum = 0;
        for (let q = y - 40; q < y; q++) for (let x = rect[0]; x < rect[0] + rect[2]; x++) sum += r.picture.data[(q * r.w + x) * 4] + r.picture.data[(q * r.w + x) * 4 + 1] + r.picture.data[(q * r.w + x) * 4 + 2];
        out.push({ rect, bright: Math.round(sum / 120 / rect[2]) });
    }
    return out.sort((a, b) => b.rect[2] - a.rect[2] || b.bright - a.bright);
}
/** The dark upper edge drawn on a rock front, in rows (see `full`). */
const BAND = 16;
/** So many rows at the foot of a painted wall are its round lobes, with floor between them. */
const LOBES = 5;

export function walls(d: Decoder, id: number, s: Said): Built {
    const r = loadRoom(d, id); s.look?.(r); const { w, h } = r, H = s.high, floor = floorOf(d, r, s), log: string[] = [], faces: Face[] = [], gone: Gone[] = [], shapes: Shape[] = [], clean: Built['clean'] = [];
    const front1: number[][] = s.before || s.exact ? (d.maps as any).applyObjectStates(d.rom, (d.maps as any).decodeRoom(d.rom, id), {}).layer1VramWords : [];
    /* 1. Which floors. Specks of either kind go. */
    for (const kind of [1, 0]) {
        const p = patches(floor, w, h);
        for (let i = 0; i < w * h; i++) if (floor[i] === kind && p.size[p.of[i]] < (s.small ?? 400)) floor[i] = 1 - kind;
    }
    const all = patches(floor, w, h), ours = new Set<number>();
    all.box.forEach((b, k) => { if (all.value[k] && (!s.only || s.only.some(o => b[0] < o[0] + o[2] && o[0] < b[0] + b[2] && b[1] < o[1] + o[3] && o[1] < b[1] + b[3]))) ours.add(k); });
    for (let i = 0; i < w * h; i++) if (floor[i] && !ours.has(all.of[i])) floor[i] = 0;
    squareFeet(floor, w, h);
    for (const { floor: is, poly } of s.cuts ?? []) for (let y = Math.max(0, Math.floor(Math.min(...poly.map(p => p[1])))), y1 = Math.min(h, Math.ceil(Math.max(...poly.map(p => p[1])))), x0 = Math.max(0, Math.floor(Math.min(...poly.map(p => p[0])))), x1 = Math.min(w, Math.ceil(Math.max(...poly.map(p => p[0])))); y < y1; y++) for (let x = x0; x < x1; x++) {
        let odd = false;
        for (let i = 0, j = poly.length - 1; i < poly.length; j = i++) { const [ax, ay] = poly[i], [bx, by] = poly[j]; if (ay > y + 0.5 !== by > y + 0.5 && x + 0.5 < (bx - ax) * (y + 0.5 - ay) / (by - ay) + ax) odd = !odd; }
        if (odd) floor[y * w + x] = is ? 1 : 0;
    }

    /* 2. The outline on the ground: southern edges lie `high` further south. */
    type Kind = 'n' | 's' | 'v';
    const kindsOf = (l: Point[]): Kind[] => l.map((p, i) => { const q = l[(i + 1) % l.length], dx = q[0] - p[0], dy = q[1] - p[1]; return Math.abs(dx) <= 2 && Math.abs(dy) > 2 * Math.abs(dx) || (Math.abs(dy) > 12 && Math.abs(dy) > (s.steep ?? 5) * Math.abs(dx)) ? 'v' : dx > 0 ? 'n' : 's'; });
    /* Where a way leaves the drawing: no rock at all along its end. */
    const bare = (a: Point, b: Point): boolean => {
        const l = Math.hypot(b[0] - a[0], b[1] - a[1]), ox = (b[1] - a[1]) / l, oy = -(b[0] - a[0]) / l;
        for (let t = 2; l >= 12 && t < l - 1; t += 2) for (const k of [1.5, 3.5, 5.5]) { const x = Math.floor(a[0] + (b[0] - a[0]) * t / l + ox * k), y = Math.floor(a[1] + (b[1] - a[1]) * t / l + oy * k), i = (y * w + x) * 4; if (x >= 0 && y >= 0 && x < w && y < h && r.picture.data[i] + r.picture.data[i + 1] + r.picture.data[i + 2] > 90) return false; }
        return l >= 12;
    };
    const loops = outlines(floor, w, h).filter(l => l.length > 60).map(l => simple(l, 2)), ground: Point[][] = [], kinds: Kind[][] = [], ends: boolean[][] = [];
    /* A rock lower than the wall is no thicker than its own front: floor again further south, within `high` rows. */
    const thick = (x: number, y: number): number => {
        let out = Infinity, own = -1;
        for (let j = 0; j < 12 && own < 0; j++) for (const k of [x - 1, x, x + 1, x - 4, x + 4]) if (own < 0 && k >= 0 && k < w && y - j >= 0 && y - j < h && floor[(y - j) * w + k]) own = all.of[(y - j) * w + k];
        for (const k of [x - 1, x, x + 1]) if (k >= 0 && k < w) for (let q = y + 8; q < Math.min(h, y + H); q++) if (floor[q * w + k] && all.of[q * w + k] === own && !floor[(q - 1) * w + k] && (() => { for (let j = 1; j < 8; j++) if (floor[(q - j) * w + k]) return false; return true; })()) { out = Math.min(out, q - 3); break; }
        return out;
    };
    const eye = s.seen, sideEnds: { x: number; row: number; to: number; drawn: number; eye: Point }[] = [];
    /* Where a point of the top must lie to be seen at (x, y) of the drawing. He himself is drawn a little larger than in 2D, away from the middle: the rim goes along with him, 4 dots at most, or it would hide more of him. */
    const onTop = (x: number, y: number, [cx, cy]: Point): Point => {
        const v = y - cy, r = Math.hypot(x - cx, v) || 1, k = 1 + Math.max(-6 / r, Math.min(6 / r, 600 / (632 - Math.min(v, 200)) - 1)), tv = v * k, far = 600 - 2 * (H - 16), p = tv * far / (600 + tv);
        return [cx + (x - cx) * k * (far - p) / 600, cy + p + H];
    };
    /* At a corner of the outline: which way is out, and from where it is looked at. */
    const outward = (l: Point[], kind: Kind[], i: number): { out: Point; eye: Point } => {
        const n = l.length, sum = [0, 0], [least, most, row] = eye!.eye(...l[i]); let way = 0;
        /* Beside a way out: along the sides one comes to its end. */
        const beside = (j: number): boolean => kind[j] === 'v' && [1, n - 1].some(step => { let q = j; while (kind[q] === 'v') { q = (q + step) % n; if (q === j) return false; } return kind[q] === 's' && bare(l[q], l[(q + 1) % n]); });
        for (const j of [(i + n - 1) % n, i]) { const a = l[j], b = l[(j + 1) % n], d = Math.hypot(b[0] - a[0], b[1] - a[1]) || 1; if (kind[j] !== 'n') sum[0] += (b[1] - a[1]) / d, sum[1] -= (b[0] - a[0]) / d; if (beside(j)) way = Math.sign(b[1] - a[1]); }
        const d = Math.hypot(sum[0], sum[1]) || 1;
        return { out: [sum[0] / d, sum[1] / d], eye: [(least + most) / 2 + (most - least) / 2 * way, row] };
    };
    /* With `room`: how far each point of a rim moves sideways. */
    const roomFor = (l: Point[], kind: Kind[]): number[] => {
        const n = l.length, rim = (i: number): boolean => kind[i] === 's' || kind[i] === 'v' && [1, n - 1].every(step => { for (let c = 0, j = i; c < n; c++, j = (j + step) % n) if (kind[j] !== 'v') return kind[j] === 's'; return false; });
        if (!eye?.room) return l.map(() => 0);
        const by = l.map((a, i) => {
            const b = l[(i + 1) % n], d = Math.hypot(b[0] - a[0], b[1] - a[1]) || 1, nx = (b[1] - a[1]) / d, ny = (a[0] - b[0]) / d; if (!rim(i) || Math.abs(nx) < 0.2) return 0;
            let on = 0, all = 0; for (let t = 1; t < d; t += 2) for (const k of [3, 7]) all++, on += +eye!.room!(Math.round(a[0] + (b[0] - a[0]) * t / d - nx * k), Math.round(a[1] + (b[1] - a[1]) * t / d - ny * k));
            return on > all * 0.3 ? Math.max(-1, Math.min(1, nx * 1.6)) * (eye!.out ?? 0) : 0;
        });
        return l.map(([x, y], i) => {
            const [p, q] = [by[(i + n - 1) % n], by[i]], want = p * q < 0 ? 0 : Math.abs(p) > Math.abs(q) ? p : q; if (!want) return 0;
            let thick = 0; for (const row of [y - 6, y, y + 6]) { let t = 0; for (; t < 60; t++) { const u = Math.round(x + Math.sign(want) * (t + 3) - 0.5), v = Math.max(0, Math.min(h - 1, Math.round(row))); if (u >= 0 && u < w && floor[v * w + u]) break; } thick = Math.max(thick, t); }
            return Math.sign(want) * Math.min(Math.abs(want), thick / 4);
        });
    };
    /* Where the front of a rock with floor behind it has its foot, in the column of a point of its back. */
    const fronts0 = eye?.lobes ? loops.flatMap(l => kindsOf(l).flatMap((k, i) => k === 'n' ? [[l[i], l[(i + 1) % l.length]] as const] : [])) : [];
    const footBefore = (x: number, y: number): number => { let row = Infinity; for (const [a, b] of fronts0) if (x > a[0] - 1.5 && x < b[0] + 1.5) { const q = a[1] + (b[1] - a[1]) * Math.max(0, Math.min(1, (x - a[0]) / (b[0] - a[0]))), m = Math.round((y + q) / 2); if (q > y + 6 && [x - 3, x, x + 3].some(u => !floor[m * w + Math.max(0, Math.min(w - 1, Math.round(u)))])) row = Math.min(row, q - eye!.lobes!); } return row; };
    if (eye?.lobes) loops.forEach((l, n) => { const k = kindsOf(l); loops[n] = l.flatMap((a, i) => { const b = l[(i + 1) % l.length], m = k[i] === 's' ? Math.floor(Math.abs(b[0] - a[0]) / 12) : 1; return Array.from({ length: Math.max(1, m) }, (_, q): Point => [a[0] + (b[0] - a[0]) * q / Math.max(1, m), a[1] + (b[1] - a[1]) * q / Math.max(1, m)]); }); });
    for (const l of loops) {
        const n = l.length, kind = kindsOf(l), room = roomFor(l, kind), open = l.map((p, i) => bare(p, l[(i + 1) % n]));
        const near = (i: number, step: number): Kind => { for (let k = 0, j = i; k < n; k++, j = (j + step + n) % n) if (kind[j] !== 'v') return kind[j]; return 'n'; };
        const out: Point[] = [], ks: Kind[] = [], cut: boolean[] = [];
        for (let i = 0; i < n; i++) {
            const [x, y] = l[i], before = near((i + n - 1) % n, -1), after = near(i, 1), direct = [kind[(i + n - 1) % n], kind[i]];
            if (eye) {
                /* The tip of a rock that stands out: front and back meet in one point. */
                if (eye.lobes) {
                    const p = l[(i + n - 1) % n], q = l[(i + 1) % n], turn = (x - p[0]) * (q[1] - y) - (y - p[1]) * (q[0] - x);
                    if (direct[0] !== 'v' && direct[1] !== 'v' && direct[0] !== direct[1] && turn < 0) { out.push([x, y]), ks.push(kind[i]), cut.push(open[i]); continue; }
                    const short = (a: Point, b: Point): boolean => Math.abs(b[1] - a[1]) < 12, k0 = kind[(i + n - 1) % n], k2 = kind[(i + 1) % n], k_ = kind[(i + n - 2) % n];
                    if (kind[i] === 'v' && short([x, y], q) && k0 !== 'v' && k2 !== 'v' && k0 !== k2 && (k0 === 'n') === (q[1] < y) || kind[(i + n - 1) % n] === 'v' && short(p, [x, y]) && k_ !== 'v' && kind[i] !== 'v' && k_ !== kind[i] && (k_ === 'n') === (y < p[1])) { out.push([x, y]), ks.push(kind[i]), cut.push(open[i]); continue; }
                }
                const past = (kind[i] === 's' && open[i]) || (direct[0] === 's' && open[(i + n - 1) % n]) ? eye.past ?? 24 : 0, { out: away, eye: from } = outward(l, kind, i);
                /* The lid ends 2 dots behind the drawn strip's edge: that is a comb, and the strip itself draws it. */
                const top = onTop(x + room[i] + 2 * away[0], y + 2 * away[1] + past, from), stop = eye.lobes ? footBefore(x, y) : Infinity;
                if (top[1] > stop) top[1] = stop, top[0] = x;
                /* The line of sight may not lead a rock's back out past its own side: that was a spike. */
                /* But a side between two pieces of a rim is no rock's side: there the line of sight holds, or the wall stands beside its own strip. */
                const inRim = (e: number, step: number): boolean => { for (let c = 0; c < n; c++, e = (e + step) % n) if (kind[e] !== 'v') return kind[e] === 's'; return false; };
                if (eye.lobes) for (const [step, k] of [[1, i], [n - 1, (i + n - 1) % n]]) for (let j = i, e = k, c = 0; c < 6 && (kind[e] === 's' || !c); c++) {
                    /* `e` the edge that leaves point `j` this way. */
                    if (kind[e] === 'v' && (c || direct.includes('s'))) { if (inRim(e, step)) break; const [vx, up] = [l[j][0], Math.sign(l[(e + 1) % n][1] - l[e][1])], other = l[(j + (step === 1 ? n - 1 : 1)) % n][0]; if (Math.sign(other - vx) === up) top[0] = up > 0 ? Math.max(top[0], vx) : Math.min(top[0], vx); break; }
                    j = (j + step) % n, e = (e + step) % n; if (kind[e] === 'v') c = Math.max(c, 0);
                    if (kind[e] === 'n') break;
                    if (kind[e] === 'v') { if (inRim(e, step)) break; const vx = l[j][0], up = Math.sign(l[(e + 1) % n][1] - l[e][1]), other = l[(j + (step === 1 ? n - 1 : 1)) % n][0]; if (Math.sign(other - vx) === up) top[0] = up > 0 ? Math.max(top[0], vx) : Math.min(top[0], vx); break; }
                }
                const side: Point = [x, top[1]];
                const first = direct[0] === 'v' ? before : direct[0], last = direct[1] === 'v' ? after : direct[1];
                const put = (p: Point, k: Kind, c: boolean): void => { out.push(p), ks.push(k), cut.push(c); };
                const corner = first !== last && (first === 'n' ? kind[i] === 's' : direct[0] === 's');
                if (corner) sideEnds.push({ x, row: side[1] - H, to: top[0], drawn: y, eye: from });
                /* Between a side and the southern wall: the side goes on to that wall's row, and there the wall begins. */
                if (!corner) put(first === 's' && last === 's' ? top : [x, y], kind[i], open[i]);
                else if (eye.bevel && l[(i + (first === 'n' ? n - 1 : 1)) % n][1] <= y) { if (first === 'n') put([x, y], 's', false), put(top, kind[i], open[i]); else put(top, 's', false), put([x, y], kind[i], open[i]); }
                else if (first === 'n') { if (direct[0] === 'n') put([x, y], 'v', false); put(side, 's', false), put(top, 's', open[i]); }
                else { put(top, 's', false), put(side, 'v', false); if (kind[i] === 'n') put([x, y], 'n', open[i]); }
                continue;
            }
            const low = [x, y] as Point, moved = [x, Math.min(y + H, thick(x, y))] as Point;
            if (direct[0] !== 'v' && direct[1] !== 'v' && direct[0] !== direct[1]) { out.push(direct[0] === 'n' ? low : moved), ks.push('v'), out.push(direct[0] === 'n' ? moved : low), ks.push(kind[i]), cut.push(false, open[i]); continue; }
            /* The corner of a southern edge moves; between a northern and a southern one the line along the side only gets longer. */
            const to = direct[0] === 's' || direct[1] === 's' || (before === 's' && after === 's') ? moved : low;
            out.push(to), ks.push(kind[i]), cut.push(open[i]);
        }
        /* A side between a northern and a southern edge: what lies between its ends stays between them. */
        for (let i = 0; i < out.length; i++) if (ks[i] === 'v' && ks[(i + out.length - 1) % out.length] !== 'v') {
            let e = i; while (ks[e % out.length] === 'v' && e < i + out.length) e++;
            const a = out[i][1], b = out[e % out.length][1];
            for (let k = i + 1; k < e; k++) out[k % out.length][1] = Math.max(Math.min(a, b), Math.min(Math.max(a, b), out[k % out.length][1]));
        }
        /* The back of a rock runs one way: a point the line of sight pushed past its neighbour goes, or the outline would cross itself. */
        if (eye?.lobes) for (let i = 0; i < out.length; i++) if (ks[i] === 's' && ks[(i + out.length - 1) % out.length] !== 's') {
            const run = [i]; while (ks[run.at(-1)! % out.length] === 's' && run.length < out.length) run.push(run.at(-1)! + 1);
            const at = run.map(k => k % out.length), z = out[at.at(-1)!], way = Math.sign(z[0] - out[at[0]][0]), drop: number[] = [];
            if (process.env.TIPS) console.log('back', at.map(k => out[k].map(Math.round).join()).join(' '));
            for (let k = 1, x = out[at[0]][0]; k < at.length - 1 && way; k++) { const q = out[at[k]][0]; if ((q - x) * way < 0.5 || (z[0] - q) * way < 0.5) drop.push(at[k]); else x = q; }
            for (const k of drop.sort((p, q) => q - p)) out.splice(k, 1), ks.splice(k, 1), cut.splice(k, 1), i -= +(k < i);
        }
        ground.push(out), kinds.push(ks), ends.push(cut);
    }

    /* Where the walls stand: on the outline, the southern ones `lip` behind it. */
    const crossed = ([x, y]: Point, [u, v]: Point): number => { let best = Infinity; for (const g of ground) g.forEach(([ax, ay], i) => { const [bx, by] = g[(i + 1) % g.length], ex = bx - ax, ey = by - ay, det = u * ey - v * ex; if (Math.abs(det) < 1e-9) return; const t = ((ax - x) * ey - (ay - y) * ex) / det, k = ((ax - x) * v - (ay - y) * u) / det; if (t > 1 && k >= 0 && k <= 1) best = Math.min(best, t); }); return best; };
    const stand: Point[][] = !eye?.lip ? ground : ground.map((g, n) => {
        const k = kinds[n], m = g.length, rim = (i: number): boolean => k[i] === 's' || k[i] === 'v' && [1, m - 1].every(step => { for (let c = 0, j = i; c < m; c++, j = (j + step) % m) if (k[j] !== 'v') return k[j] === 's'; return false; });
        return g.map((p, i): Point => {
            const h = (i + m - 1) % m; if (!rim(h) || !rim(i)) return p;
            const of = (j: number): Point => { const a = g[j], b = g[(j + 1) % m], l = Math.hypot(b[0] - a[0], b[1] - a[1]) || 1; return [(b[1] - a[1]) / l, (a[0] - b[0]) / l]; }, [q, r2] = [of(h), of(i)], sum: Point = [q[0] + r2[0], q[1] + r2[1]], l = Math.hypot(...sum); if (l < 0.2) return p;
            const away: Point = [sum[0] / l, sum[1] / l], far = eye.lip! / Math.max(0.65, away[0] * q[0] + away[1] * q[1]), by = Math.min(far, crossed(p, away) * 0.45); return [p[0] + away[0] * by, p[1] + away[1] * by];
        });
    });

    const inside = (x: number, y: number): boolean => !s.within || s.within.some(q => x >= q[0] && y >= q[1] && x < q[0] + q[2] && y < q[1] + q[3]);

    /* 3. The walls. */
    const cell = (cx: number, cy: number): number => cy * r.cw + cx, dots = new Int16Array(r.cw * r.ch);
    for (let i = 0; i < w * h; i++) dots[cell(i % w >> 4, Math.floor(i / w) >> 4)] += floor[i];
    /* A side between two northern walls, one behind the other: it fades into the dark above like both. All others are lit up to their rim. */
    const between = (k: Kind[], i: number): boolean => k[i] === 'v' && [1, -1].every(step => { for (let c = 0, j = i; c < k.length; c++, j = (j + step + k.length) % k.length) if (k[j] !== 'v') return k[j] === 'n'; return false; });
    /* A way that leaves the drawing to the south: he walks on into the black, so that lies as low as the way. */
    const lowBlack = new Uint8Array(r.cw * r.ch);
    const goesOn = (a: Point, b: Point): boolean => {
        let any = false;
        for (let cx = b[0] >> 4; cx * 16 < a[0]; cx++) for (let cy = a[1] - H >> 4; cy < Math.min(r.ch, Math.ceil(a[1] / 16)); cy++) if (!dots[cell(cx, cy)]) { let walk = 0; for (let k = 0; k < 256; k++) walk += r.open[(cy * 16 + (k >> 4)) * w + cx * 16 + (k & 15)]; if (walk > 100) lowBlack[cell(cx, cy)] = 1, any = true; }
        return any;
    };
    const own = { part: s.part ?? 'bone' as const }, [px, py, pw, P] = s.paint.rect, base = s.base ?? (() => 0);
    if (py + P > r.h || P > H) throw new Error(`the paint must be at most ${H} high`);
    const feet: number[][] = Array.from({ length: w >> 4 }, () => []), part: Rect[] = [], fronts: [number, number, number, number, number][] = [], tops = new Map<string, number>();          // rows of the northern feet, per tile column, and where the wall over one begins: `high` further up, or below the floor that lies behind a lower rock
    const topOf = (cx: number, f: number): number => tops.get(`${cx},${f}`) ?? f - H;
    stand.forEach((g, n) => {
        let run = 0;
        g.forEach((a, i) => {
            const b = g[(i + 1) % g.length], kind = kinds[n][i], long = Math.hypot(b[0] - a[0], b[1] - a[1]), name = `wall-${n}-${i}`;
            if (long < 0.5) return;
            /* The map's own edge: there the way goes on. */
            if ((a[1] <= 0 && b[1] <= 0) || (a[1] >= h + H && b[1] >= h + H) || (a[0] <= 0 && b[0] <= 0) || (a[0] >= w && b[0] >= w)) return;
            if (ends[n][i] && kind !== 'n') { run += long; if (kind === 'v' || eye || !goesOn(a, b)) faces.push({ id: `${name}-end`, corners: [[...a, H], [...b, H], [...b, base(...b)], [...a, base(...a)]] as Face['corners'], paint: s.black.rect, layers: s.black.layers, fit: 'stretch', ...own }); return; }
            const mid: Point = [(a[0] + b[0]) / 2 + 4 * Math.sign(b[1] - a[1]), (a[1] + b[1]) / 2 - (kind === 's' ? H - 4 : kind === 'n' ? 4 : 0)];
            if (!inside(mid[0], mid[1]) && !(kind === 'v' && inside(mid[0], mid[1] - H))) { run += long; return; }
            const row = (t: number): number => a[1] + (b[1] - a[1]) * t;
            if (kind === 'n') {
                /* As it is painted, tile by tile; where the lower half of a tile is on the other layer over the floor, only that layer. */
                for (let x = a[0]; x < b[0];) {
                    const e = Math.min(b[0], (Math.floor(x / 16) + 1) * 16), y0 = row((x - a[0]) / (b[0] - a[0])), y1 = row((e - a[0]) / (b[0] - a[0])), foot = Math.max(y0, y1);
                    feet[x >> 4].push(foot), fronts.push([x, e, foot, y0, y1]);
                    let from = Math.floor(foot) - H;
                    for (let q = Math.floor(s.exact ? Math.min(y0, y1) : foot) - 16; q > Math.max(0, foot - H); q--) { let any = false; for (let k = Math.floor(x); k < e; k++) if (floor[q * w + k]) any = true; if (any) { from = q + 1; break; } }
                    /* With `full`: how high over their own foot all its columns are rock; at most to the black between a rock and the rim behind it. */
                    let clear = H, rimmed = false;
                    if (s.full) {
                        const foots = Array.from({ length: Math.max(1, Math.ceil(e) - Math.floor(x)) }, (_, k) => Math.round(row((Math.max(a[0], Math.min(b[0], Math.floor(x) + k + 0.5)) - a[0]) / (b[0] - a[0])))), at = (k: number, up: number): number => (foots[k] - up) * w + Math.max(0, Math.min(w - 1, Math.floor(x) + k));
                        const dark = (k: number, y: number): boolean => { const i = y * w + Math.max(0, Math.min(w - 1, Math.floor(x) + k)); return y < 0 || r.picture.data[i * 4] + r.picture.data[i * 4 + 1] + r.picture.data[i * 4 + 2] < 24; };
                        for (let up = 9; up <= H && clear === H; up++) if (foots.some((_, k) => foots[k] - up >= 0 && floor[at(k, up)])) clear = up - 1;
                        /* The black lies level in the drawing, also over a slanting foot. */
                        const end = Math.floor(foot);
                        for (let q = end - Math.ceil(H / 3); q > end - H; q--) if (foots.every((_, k) => dark(k, q) && dark(k, q - 1))) { if (end - q - 1 < clear && end - q > 2 * BAND && foots.some((_, k) => { for (let y = q - 2; y > end - H; y--) if (!dark(k, y)) return true; return false; })) clear = foot - q - 1, rimmed = true; break; }
                        from = Math.floor(foot) - H;
                    }
                    if (from > foot - H) tops.set(`${x >> 4},${foot}`, from);
                    if (x % 16) part.push([x >> 4 << 4, Math.floor(foot) - H, x % 16, H]);
                    if (e % 16) part.push([e, Math.floor(foot) - H, 16 - e % 16, H]);
                    if (s.north !== false && !s.leave?.some(q => x >= q[0] && x < q[0] + q[2] && foot >= q[1] && foot <= q[1] + q[3])) {
                        const flat = y0 === y1, begin = Math.max(topOf(x >> 4, foot), foot - H), upper = foot - clear, cuts = clear < H ? rimmed ? [upper, upper + BAND] : [begin, upper] : [begin], lift = (yy: number, t: number): number => rimmed && t < upper + BAND ? yy - (H - clear) : yy;
                        for (let c = Math.floor(begin / 16) * 16 + 16; c < foot; c += 16) if (c > cuts.at(-1)! && (c - 16 < 0 || isRock2((c - 1 >> 4) * r.cw + (x >> 4)) !== isRock2((c >> 4) * r.cw + (x >> 4)) || !!s.mask && behind((c - 1 >> 4) * r.cw + (x >> 4)) !== behind((c >> 4) * r.cw + (x >> 4)))) cuts.push(c);
                        cuts.push(foot);
                        /* The dark upper edge of the drawing closes the wall at its full height; what is missing under it is rock out of the middle of `paint`. */
                        if (rimmed) { const [z1, z0] = [H - BAND, clear - BAND], q0 = Math.max(1, Math.min(P, z1 - z0)); faces.push({ id: `${name}-${x}-more`, corners: [[x, y0, z1], [e, y1, z1], [e, y1, z0], [x, y0, z0]], paint: [px + Math.floor(x) % (pw - 15), Math.max(py, Math.min(py + P - q0, py + P - z1)), Math.max(1, Math.round(e - x)), q0], fit: 'stretch', layers: s.paint.layers, ...own }); }
                        /* A lower rock: from its front's upper edge up to the rim behind it. */
                        if (begin > foot - H + 0.5 && !(s.sheet && nothing(x, e, begin, foot))) faces.push({ id: `${name}-${x}-edge`, corners: [[x, begin + H, H], [e, begin + H, H], [e, y1, foot - begin], [x, y0, foot - begin]], ...eye?.comb ? { paint: [px + Math.floor(x) % (pw - 15), py, Math.max(1, Math.floor(e) - Math.floor(x)), Math.max(1, Math.min(P, Math.round(Math.hypot(begin + H - (y0 + y1) / 2, H - foot + begin))))] as Rect, layers: s.paint.layers } : { paint: [Math.floor(x), begin, Math.max(1, Math.floor(e) - Math.floor(x)), 1] as Rect, layers: '12' as const }, fit: 'stretch', ...own });
                        for (let k = 0; k + 1 < cuts.length; k++) {
                            const [t, u] = [cuts[k], cuts[k + 1]], cell = (t >> 4) * r.cw + (x >> 4), at = (yy: number, q: number): Corner => [q === 0 ? x : e, q === 0 ? y0 : y1, Math.max(base(x, foot), foot - lift(yy, t))];
                            if (t < 0) { faces.push({ id: `${name}-${x}-${t}`, corners: [at(t, 0), at(t, 1), at(Math.min(u, 0), 1), at(Math.min(u, 0), 0)], paint: s.black.rect, fit: 'stretch', layers: s.black.layers, ...own }); if (u <= 0) continue; }
                            if (clear < H && !rimmed && u <= upper) { faces.push({ id: `${name}-${x}-${t}`, corners: [at(t, 0), at(t, 1), at(u, 1), at(u, 0)], paint: [px + Math.floor(x) % (pw - 15), py + Math.max(0, P - H), Math.max(1, Math.round(e - x)), Math.max(1, Math.round(u - t))], fit: 'stretch', layers: s.paint.layers, ...own }); continue; }
                            /* A way that leaves the drawing to the north: there is nothing, and one looked through at the hidden floor. */
                            if (s.sheet && nothing(x, e, t, u)) { faces.push({ id: `${name}-${x}-${t}`, corners: [at(t, 0), at(t, 1), at(u, 1), at(u, 0)], paint: s.black.rect, fit: 'stretch', layers: s.black.layers, ...own }); continue; }
                            const top = Math.max(0, t), rockBelow = t >= 0 && (!!s.mask || isRock2(cell) || !!s.exact && !rock1(cell));
                            faces.push({ id: `${name}-${x}-${top}`, corners: [at(top, 0), at(top, 1), at(u, 1), at(u, 0)], ...rimmed && t < upper + BAND ? { paint: [Math.floor(x), Math.floor(top), Math.max(1, Math.ceil(e) - Math.floor(x)), Math.max(1, Math.round(u - top))] as Rect, fit: 'stretch' as const } : {}, layers: rockBelow ? behind(cell) ? '2' : '12' : '1', ...own, ...s.stands?.has(cell) && r.key2[cell] < 0 ? { paint: [px + Math.floor(x) % (pw - 15), Math.max(py, py + P - Math.round(foot - top)), Math.max(1, Math.round(e - x)), Math.max(1, Math.round(u - top))] as Rect, fit: 'stretch' as const, layers: s.paint.layers } : {} });
                            /* Behind the front layer's half tile: rock, or one looks between two columns into nothing. The round feet stay open, there the floor goes on. */
                            const low = Math.min(u, foot - LOBES);
                            if (!rockBelow && low > top) faces.push({ id: `${name}-${x}-${top}-back`, corners: [[x, y0 - 1, foot - lift(top, t)], [e, y1 - 1, foot - lift(top, t)], [e, y1 - 1, foot - lift(low, t)], [x, y0 - 1, foot - lift(low, t)]], paint: [px, Math.max(py, py + P - (foot - top) + LOBES), e - x, Math.min(P, low - top)], fit: 'stretch', layers: s.paint.layers, ...own });
                            if (!flat && !k) log.push(`slanting northern foot at ${x},${foot}`);
                        }
                    }
                    x = e;
                }
                run += long;
                return;
            }
            /* In the northern wall's paint, dot for dot along the wall. Across it the lit lower half is drawn over the whole height: from the camera a side is a strip a third as wide as it is high, and all its rows in there are
             * nothing but fibres (tried on 0x3F, both ways). And the rim above it is lit, so the dark upper half has no place here. */
            const lit = Math.min(P, s.lit ?? Math.ceil(H / 2));
            /* With `full`: a step of a dot or two between two fronts is no side of its own. In plain rock it was a bright hair up through the dark edge: it takes the drawing beside it. */
            if (s.full && long < 3 && kind === 'v' && between(kinds[n], i) && Math.max(a[1], b[1]) >= H) { const f = Math.floor(Math.max(a[1], b[1])); faces.push({ id: `${name}-step`, corners: [[...a, H], [...b, H], [...b, base(...b)], [...a, base(...a)]] as Face['corners'], paint: [Math.min(w - 1, Math.floor(a[0])), f - H, 1, H], fit: 'stretch', layers: s.paint.layers, ...own }); run += long; return; }
            for (let t = 0; t < long - 0.25;) {
                const u = run % pw, piece = Math.min(long - t, pw - u, 64), p = t / long, q = (t + piece) / long, whole = Math.max(1, Math.min(pw - Math.floor(u), Math.round(piece)));
                const A: Point = [a[0] + (b[0] - a[0]) * p, row(p)], B: Point = [a[0] + (b[0] - a[0]) * q, row(q)], z0 = base(A[0], A[1]), z1 = base(B[0], B[1]);
                const south = (step: number): boolean => { for (let c = 0, j = i; c < g.length; c++, j = (j + step + g.length) % g.length) if (kinds[n][j] !== 'v') return kinds[n][j] === 's'; return false; };
                if (eye?.plain && south(1) && south(-1)) { const P0 = Math.min(eye.plain, P), up = (z: number): Corner[] => [[...A, z], [...B, z]]; for (let z = 0; z < H; z += P0) { const e = Math.min(H, z + P0), [c0, c1] = up(e), [c2, c3] = up(z); faces.push({ id: `${name}-${Math.round(t)}-${z}`, corners: [c0, c1, c3, c2] as Face['corners'], paint: [px + Math.floor(u), py + P - (e - z), whole, e - z], fit: 'stretch', layers: s.paint.layers, ...own }); } }
                else if (!between(kinds[n], i)) faces.push({ id: `${name}-${Math.round(t)}`, corners: [[...A, H], [...B, H], [...B, z1], [...A, z0]] as Face['corners'], paint: [px + Math.floor(u), py + P - lit, whole, lit], fit: 'stretch', layers: s.paint.layers, ...own });
                else faces.push({ id: `${name}-${Math.round(t)}`, corners: [[...A, H], [...B, H], [...B, z1], [...A, z0]] as Face['corners'], paint: [px + Math.floor(u), py, whole, Math.min(P, Math.round(H - Math.min(z0, z1)))], fit: 'stretch', layers: s.paint.layers, ...own });
                t += piece, run += piece;
            }
        });
    });
    /* Is nothing at all drawn here? */
    function nothing(x0: number, x1: number, y0: number, y1: number): boolean { for (let y = Math.max(0, Math.floor(y0)); y < Math.min(h, y1); y++) for (let x = Math.max(0, Math.floor(x0)); x < Math.min(w, x1); x++) if (r.bg1.data[(y * w + x) * 4 + 3] || r.bg2.data[(y * w + x) * 4 + 3] && r.bg2.data[(y * w + x) * 4] + r.bg2.data[(y * w + x) * 4 + 1] + r.bg2.data[(y * w + x) * 4 + 2]) return false; return true; }
    /* Does the front layer draw rock in this tile? */
    function rock1(cell: number): boolean { for (let k = 0; k < 256; k++) if (r.bg1.data[((Math.floor(cell / r.cw) * 16 + (k >> 4)) * w + cell % r.cw * 16 + (k & 15)) * 4 + 3]) return s.rock.includes(tint1(cell)); return false; }
    function tint1(cell: number): number { return front1[Math.floor(cell / r.cw)][cell % r.cw] >> 10 & 7; }
    /** The back layer shows one colour there: nothing to see behind what hangs before it. */
    /** The front layer has something there that stands before the wall, and the back layer has the wall. */
    function behind(cell: number): boolean { return !!s.stands?.has(cell) || !!s.before?.includes(tint1(cell)) && !(s.mask && (r.key2[cell] < 0 || bare2(cell))); }
    function bare2(cell: number): boolean { let first = -1; for (let k = 0; k < 256; k++) { const i = ((Math.floor(cell / r.cw) * 16 + (k >> 4)) * w + cell % r.cw * 16 + (k & 15)) * 4, c = r.bg2.data[i + 3] ? r.bg2.data[i] << 16 | r.bg2.data[i + 1] << 8 | r.bg2.data[i + 2] : 0; if (first < 0) first = c; else if (c !== first) return false; } return true; }
    function isRock2(cell: number): boolean { return (r.bg2.data[((Math.floor(cell / r.cw) * 16 + 8) * w + cell % r.cw * 16 + 8) * 4 + 3] === 0) || s.rock.includes(r.tint2[cell]); }

    /* 4. The top: the painted rim where the floor ends to the south, black everywhere else. Per tile and column. */
    const rim = new Uint8Array(r.cw * r.ch);
    for (const l of loops) kindsOf(l).forEach((kind, i, all) => {
        const a = l[i], b = l[(i + 1) % l.length], dx = b[0] - a[0], dy = b[1] - a[1], k = Math.max(Math.abs(dx), Math.abs(dy)), none = bare(a, b);
        for (let t = 0; kind !== 'n' && !none && !between(all, i) && t <= k; t++) {
            const x = a[0] + dx * t / k, y = a[1] + dy * t / k;
            if (kind === 'v') { const px = Math.round(x) + 8 * Math.sign(dy), py = Math.round(y); if (px >= 0 && px < w && py >= 0 && py < h) rim[cell(px >> 4, py >> 4)] = 2; }
            for (const [ox, oy] of [[-4, 0], [4, 0], [0, 4], [0, 12], [0, -2]]) { const px = Math.round(x) + ox, py = Math.round(y) + oy; if (px >= 0 && py >= 0 && px < w && py < h) rim[cell(px >> 4, py >> 4)] ||= 1; }
        }
    });
    for (const [x, y, ww, hh] of s.tops ?? []) for (let cy = y >> 4; cy * 16 < y + hh; cy++) for (let cx = x >> 4; cx * 16 < x + ww; cx++) if (!dots[cell(cx, cy)]) rim[cell(cx, cy)] = 2;
    /* Where a front slants, from the row its northern end begins at. */
    const inFront = (cx: number, y: number): boolean => feet[cx].some(f => y >= topOf(cx, f) && y < f) || !!s.exact && fronts.some(([x, , foot, y0, y1]) => x >> 4 === cx && y < foot && y >= topOf(cx, foot) - Math.abs(y0 - y1));
    if (eye) lidAndRim();
    const blacks: Rect[] = [], rims: Rect[] = [], rocks: Rect[] = [];
    /* The strip's edge at the floor is a comb, a dot in and a dot out: between its teeth the ground shows in the drawing, on top of the wall it would be black. Its own next dots lie below it. */
    const teeth: [Rect[], Rect[]] = [[], []];
    const comb = (x: number, y: number, a: number, b: number): void => {
        let left = 0, right = 0;
        for (let v = y; v < y + 16; v++) for (let u = 0; u < 16; u++) if (r.bg1.data[(v * w + x + u) * 4 + 3] === 0) { if (u < 4) left++; else if (u > 11) right++; else return; }
        if (left && !right) teeth[0].push([x, a, 4, b - a]); else if (right && !left) teeth[1].push([x + 12, a, 4, b - a]);
    };
    for (let cx = 0; cx < r.cw && !eye; cx++) for (let cy = 0; cy < r.ch; cy++) {
        const c = cell(cx, cy), x = cx * 16, y = cy * 16;
        /* The rows of this tile that show the front of the wall south of it belong to that. */
        let a = y, b = y + 16;
        while (a < b && inFront(cx, a)) a++;
        while (b > a && inFront(cx, b - 1)) b--;
        /* And rows of nothing but floor are no top: a thing on the front layer there would hang in the air. */
        if (s.exact) { const all = (q: number): boolean => { for (let k = 0; k < 16; k++) if (!floor[q * w + x + k]) return false; return true; }; while (a < b && all(a)) a++; while (b > a && all(b - 1)) b--; }
        /* The last rows of a slanting foot's point are its front, no top. */
        if (s.exact && dots[c] && b - a < 4) continue;
        if (a >= b || dots[c] === 256 || lowBlack[c] || !inside(x, y)) continue;
        if (rim[c] || dots[c]) {
            (dots[c] || rim[c] < 2 ? rims : rocks).push([x, a, 16, b - a]);
            if (dots[c] && rim[c] === 2) comb(x, y, a, b);
            if (!dots[c] && rim[c] < 2 && r.bg1.data[((y + 8) * w + x + 8) * 4 + 3] === 0) blacks.push([x, a, 16, b - a]);
        } else if (!dots[c]) blacks.push([x, a, 16, b - a]);
    }
    /* Large pieces: down a column first, then side by side. */
    const merged = (list: Rect[], most: number): Rect[] => {
        const down: Rect[] = [], wide: Rect[] = [];
        for (const q of list) { const l = down.at(-1); if (l && l[0] === q[0] && l[1] + l[3] === q[1]) l[3] += q[3]; else down.push([...q]); }
        for (const q of down) { const l = wide.find(o => o[1] === q[1] && o[3] === q[3] && o[0] + o[2] === q[0] && o[2] < most); if (l) l[2] += q[2]; else wide.push([...q]); }
        return wide;
    };
    for (const [list, layers] of [[rims, '1'], [rocks, '12']] as const) for (const [x, a, ww, hh] of merged(list, 256)) faces.push({ id: `rim-${x}-${a}`, corners: [[x, a + H, H], [x + ww, a + H, H], [x + ww, a + hh + H, H], [x, a + hh + H, H]], layers, casts: 'solid', ...own });
    teeth.forEach((list, side) => { for (const [x, a, ww, hh] of merged(list, 4)) faces.push({ id: `teeth-${x}-${a}`, corners: [[x, a + H - 0.5, H - 0.5], [x + ww, a + H - 0.5, H - 0.5], [x + ww, a + hh + H - 0.5, H - 0.5], [x, a + hh + H - 0.5, H - 0.5]], paint: [x + (side ? -4 : 4), a, ww, hh], fit: 'stretch', layers: '1', ...own }); });
    /* Beside a front that begins in the middle of a tile there is rock too, but only as far as the front next to it, which may stand further south. */
    for (const q of part) for (const [a, b, foot] of fronts) if (a < q[0] + q[2] - 0.5 && b > q[0] + 0.5 && foot > q[1] + H) q[3] = Math.min(q[3], Math.max(0, Math.floor(foot) - H - q[1]));
    for (const [x, y, ww, hh] of part) if (hh > 0 && ![0, H / 2, H - 2].some(q => dots[cell(x >> 4, Math.max(0, y + q >> 4))])) blacks.push([x, y, ww, hh]);
    for (const [x, y, ww, hh] of merged(blacks, 128)) faces.push({ id: `top-${x}-${y}`, corners: [[x, y + H, H], [x + ww, y + H, H], [x + ww, y + hh + H, H], [x, y + hh + H, H]], paint: s.black.rect, layers: s.black.layers, fit: 'straight', casts: 'solid', ...own });

    /* The black stops, a tile wide, where the first front of its column begins: from there to a front's own upper edge. */
    if (s.exact && !eye) for (const [x, e, own1, y0, y1] of fronts) {
        const row = Math.min(...fronts.filter(f => f[0] >> 4 === x >> 4 && Math.abs(f[2] - own1) < H).map(([, , f, a, b]) => topOf(x >> 4, f) - Math.abs(a - b))) + H;
        if (Math.max(y0, y1) > row + 0.25) faces.push({ id: `top-front-${x}`, corners: [[x, Math.min(row, y0), H], [e, Math.min(row, y1), H], [e, y1, H], [x, y0, H]], paint: s.black.rect, layers: s.black.layers, fit: 'straight', casts: 'solid', ...own });
    }

    /* With `seen`. The lid: black at `high` over all that is no floor, cut along the walls' own upper edges, so that nothing is open and nothing hangs over. The drawn strips lie on it, in the south where they are seen as in 2D, at the sides beside the wall. */
    function lidAndRim(): void {
        const PIECE = 32;
        const atEdge = (c: Corner[]): boolean => { const x = c.reduce((v, q) => v + q[0], 0) / 4, y = c.reduce((v, q) => v + q[1], 0) / 4; return ground.some(g => g.some((a, i) => { const b = g[(i + 1) % g.length], dx = b[0] - a[0], dy = b[1] - a[1], t = Math.max(0, Math.min(1, ((x - a[0]) * dx + (y - a[1]) * dy) / (dx * dx + dy * dy || 1))); return Math.hypot(x - a[0] - dx * t, y - a[1] - dy * t) < eye!.glow!; })); };
        const edges = ground.flatMap(g => g.map((a, i) => [a, g[(i + 1) % g.length]] as const)).filter(([a, b]) => Math.abs(a[1] - b[1]) > 0.01), at = ([a, b]: readonly [Point, Point], z: number): number => a[0] + (b[0] - a[0]) * (z - a[1]) / (b[1] - a[1]);
        for (const { at: [lx, ly, lw, lh], paint: dark, black } of eye!.lid ?? [{ at: [-64, -64, w + 128, h + 128] }]) {
            const x0 = lx, x1 = lx + lw, z0 = ly + H, z1 = ly + lh + H, rows = [...new Set([z0, z1, ...Array.from({ length: Math.floor(lh / PIECE) }, (_, i) => z0 + i * PIECE), ...ground.flat().map(p => p[1])])].filter(z => z >= z0 && z <= z1).sort((a, b) => a - b).filter((z, i, all) => !i || z - all[i - 1] > 0.05);
            const done: { l: (z: number) => number; r: (z: number) => number; key: string; from: number; to: number }[] = [];
            rows.slice(1).forEach((to, i) => {
                const from = rows[i], mid = (from + to) / 2, cross = edges.map((e, k) => ({ e, k })).filter(({ e: [a, b] }) => a[1] > mid !== b[1] > mid).sort((a, b) => at(a.e, mid) - at(b.e, mid));
                const lines = [{ k: -1, x: () => x0 }, ...cross.map(({ e, k }) => ({ k, x: (z: number) => Math.max(x0, Math.min(x1, at(e, z))) })), { k: -2, x: () => x1 }];
                for (let q = 0; q + 1 < lines.length; q += 2) {
                    if (lines[q + 1].x(mid) - lines[q].x(mid) < 0.02) continue;
                    const key = `${lines[q].k} ${lines[q + 1].k}`, over = done.find(o => o.key === key && o.to === from && to - o.from <= PIECE);
                    if (over) over.to = to; else done.push({ l: lines[q].x, r: lines[q + 1].x, key, from, to });
                }
            });
            /* In small pieces: a large one is drawn a dot or two too near in its middle, and the strips on it are gone there. */
            done.forEach((o, i) => { const n = Math.max(1, Math.ceil(Math.max(o.r(o.from) - o.l(o.from), o.r(o.to) - o.l(o.to)) / PIECE)), x = (k: number, z: number): number => o.l(z) + (o.r(z) - o.l(z)) * k / n;
                for (let k = 0; k < n; k++) {
                    const c: Corner[] = [[x(k, o.from), o.from, H], [x(k + 1, o.from), o.from, H], [x(k + 1, o.to), o.to, H], [x(k, o.to), o.to, H]], left = Math.min(c[0][0], c[3][0]);
                    /* A pattern goes on from piece to piece. */
                    const mod = (v: number): number => (Math.floor(v) % 16 + 16) % 16, at: Rect | undefined = dark && [dark.rect[0] + mod(left), dark.rect[1] + mod(o.from - H), Math.max(1, Math.round((c[1][0] - c[0][0] + c[2][0] - c[3][0]) / 2)), Math.max(1, Math.round(o.to - o.from))];
                    faces.push({ id: `top-${lx}-${ly}-${i}-${k}`, corners: c as Face['corners'], paint: at ?? s.black.rect, layers: dark?.layers ?? s.black.layers, fit: 'stretch', ...eye!.glow && atEdge(c) ? {} : { casts: 'solid' as const }, ...black ? { black } : {}, ...own });
                } });
        }
        /* Which edge of the drawing a strip belongs to: the nearest one. */
        type Edge = { a: Point; b: Point; from: Point; to: Point; south: boolean; out: number; loop: number; at: number; room: Point };
        const near: Edge[] = loops.flatMap((l, loop) => { const k = kindsOf(l), n = l.length, by = roomFor(l, k), end = (i: number, step: number): Kind => { for (let c = 0, j = i; c < n; c++, j = (j + step + n) % n) if (k[j] !== 'v') return k[j]; return 'n'; };
            return l.map((a, i): Edge => ({ a, b: l[(i + 1) % n], from: outward(l, k, i).eye, to: outward(l, k, (i + 1) % n).eye, loop, at: i, room: [by[i], by[(i + 1) % n]], south: k[i] === 's' || k[i] === 'v' && end(i, -1) === 's' && end(i, 1) === 's', out: k[i] === 'v' ? Math.sign(l[(i + 1) % n][1] - a[1]) * (eye!.out ?? 0) : 0 })).filter((_, i) => k[i] !== 'n'); });
        const off = ({ a, b }: Edge, x: number, y: number): number => { const dx = b[0] - a[0], dy = b[1] - a[1], t = Math.max(0, Math.min(1, ((x - a[0]) * dx + (y - a[1]) * dy) / (dx * dx + dy * dy || 1))); return Math.hypot(x - a[0] - dx * t, y - a[1] - dy * t); };
        const all = (x: number, q: number): boolean => { for (let k = 0; k < 16; k++) if (!floor[q * w + x + k]) return false; return true; }, U = 3;
        const drawn = eye!.ledge && eye!.strip?.(eye!.ledge[0] >> 4, eye!.ledge[1] >> 4) || '1';
        if (eye!.ledge) for (const q of sideEnds) {
            const [lx, ly, lw, lh] = eye!.ledge, wide = Math.abs(q.to - q.x), n = Math.max(1, Math.round(wide * 1.5 / lw)), z0 = q.row + H + U, deep = onTop(q.x, q.drawn + lh, q.eye)[1] - onTop(q.x, q.drawn, q.eye)[1];
            for (let i = 0; i < n && wide > 1; i++) { const [u, v] = [q.x + (q.to - q.x) * i / n, q.x + (q.to - q.x) * (i + 1) / n].sort((a, b) => a - b); faces.push({ id: `ledge-${Math.round(q.x)}-${Math.round(q.drawn)}-${i}`, corners: [[u, z0, H + U], [v, z0, H + U], [v, z0 + deep, H + U], [u, z0 + deep, H + U]], paint: [lx, ly, lw, lh], fit: 'stretch', layers: drawn, ...own }); }
        }
        /* Under the strips a narrow band of the same rock along the wall's upper edge: at a point the drawn strip is rounder than the wall, and the black showed through. */
        if (eye!.ledge) ground.forEach((g, n) => g.forEach((a, i) => {
            const b = g[(i + 1) % g.length], l = Math.hypot(b[0] - a[0], b[1] - a[1]), [lx, ly, lw] = eye!.ledge!, ox = (b[1] - a[1]) / l * 5, oy = -(b[0] - a[0]) / l * 5, z = H + U / 2;
            if (l < 0.5 || kinds[n][i] === 'n' || ends[n][i] || !inside((a[0] + b[0]) / 2, (a[1] + b[1]) / 2 - H)) return;
            for (let k = 0, m = Math.max(1, Math.round(l / lw)); k < m; k++) { const [p, q] = [k / m, (k + 1) / m].map((t): Point => [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]); faces.push({ id: `band-${n}-${i}-${k}`, corners: [[p[0] + ox, p[1] + oy + U / 2, z], [q[0] + ox, q[1] + oy + U / 2, z], [q[0], q[1] + U / 2, z], [p[0], p[1] + U / 2, z]], paint: [lx, ly + 5, lw, 6], fit: 'stretch', layers: drawn, ...own }); }
        }));
        /* A side moved `out` takes its strip along: with `comb` cells so near to it count too. */
        const wideAll = (x: number, q: number): boolean => { if (!all(x, q)) return false; if (eye!.comb) for (let k = Math.max(0, x - (eye!.out ?? 0)); k < Math.min(w, x + 16 + (eye!.out ?? 0)); k++) if (!floor[q * w + k]) return false; return true; };
        for (let cx = 0; cx < r.cw; cx++) for (let cy = 0; cy < r.ch; cy++) {
            const c = cell(cx, cy), x = cx * 16, y = cy * 16; let a = y, b = y + 16, any = false;
            while (a < b && (inFront(cx, a) || wideAll(x, a))) a++;
            while (b > a && (inFront(cx, b - 1) || wideAll(x, b - 1))) b--;
            if (a >= b || dots[c] === 256 && !eye!.comb || !rim[c] && !dots[c] || !inside(x, y)) continue;
            const layer = eye!.strip ? eye!.strip(cx, cy) : '1', dots1 = layer === '2' ? r.bg2.data : r.bg1.data;
            for (let i = a * w + x; i < b * w && !any && layer; i += i % w === x + 15 ? w - 15 : 1) any = dots1[i * 4 + 3] > 0 && dots1[i * 4] + dots1[i * 4 + 1] + dots1[i * 4 + 2] > 24;
            const e = near.reduce<Edge | undefined>((m, q) => !m || off(q, x + 8, (a + b) / 2) < off(m, x + 8, (a + b) / 2) ? q : m, undefined);
            if (!any || !e || off(e, x + 8, (a + b) / 2) > 40 || eye!.plain && !e.south) continue;
            /* From where a dot of the strip is looked at: as the outline next to it, on this side of a pier. */
            const mine = near.filter(q => q.loop === e.loop && q.south && Math.min(Math.abs(q.at - e.at), loops[e.loop].length - Math.abs(q.at - e.at)) <= 3);
            const eyeAt = (u: number, v: number): Point => { const q = mine.reduce((m, o) => off(o, u, v) < off(m, u, v) ? o : m), dx = q.b[0] - q.a[0], dy = q.b[1] - q.a[1], t = Math.max(0, Math.min(1, ((u - q.a[0]) * dx + (v - q.a[1]) * dy) / (dx * dx + dy * dy || 1))); moved = q.room[0] + (q.room[1] - q.room[0]) * t; return [q.from[0] + (q.to[0] - q.from[0]) * t, q.from[1] + (q.to[1] - q.from[1]) * t]; }; let moved = 0;
            if (eye!.comb) {
                /* Runs of rock in each slice, equal neighbours in one piece. */
                const n = eye!.comb, runs: [number, number, number, number][] = [];
                for (let u = x; u < x + 16; u += n) for (let v = a; v < b;) { const rock = (q: number): boolean => !floor[q * w + Math.max(0, Math.min(w - 1, u + (n >> 1) + (e.south ? 0 : e.out)))] && (e.south || !r.open[q * w + u + (n >> 1)]); if (!rock(v)) { v++; continue; } let z = v; while (z < b && rock(z)) z++; const l = runs.find(o => o[1] === u && o[2] === v && o[3] === z); if (l) l[1] += n; else runs.push([u, u + n, v, z]); v = z; }
                const last = e.south ? b : Math.min(...sideEnds.filter(q => Math.abs(q.x - (e.a[0] + e.b[0]) / 2) < 24).map(q => q.row), b);
                for (const [u0, u1, v0, v1] of runs) { const z = Math.min(v1, last); if (z - v0 >= 1) faces.push({ id: `rim-${u0}-${v0}`, corners: ([[u0, v0], [u1, v0], [u1, z], [u0, z]] as Point[]).map(([u, v]): Corner => { if (!e.south) return [u + e.out, v + H + U, H + U]; const from = eyeAt(u, v), [p, q] = onTop(u + moved, v, from); return [p, q + U, H + U]; }) as Face['corners'], paint: [u0, v0, u1 - u0, Math.max(1, Math.round(z - v0))], fit: 'stretch', layers: layer, ...own }); }
            } else if (e.south) faces.push({ id: `rim-${x}-${a}`, corners: ([[x, a], [x + 16, a], [x + 16, b], [x, b]] as Point[]).map(([u, v]): Corner => { const [p, z] = onTop(u, v, eyeAt(u, v)); return [p, z + U, H + U]; }) as Face['corners'], paint: [x, a, 16, b - a], fit: 'stretch', layers: layer, ...own });
            else {
                const last = Math.min(...sideEnds.filter(q => Math.abs(q.x - (e.a[0] + e.b[0]) / 2) < 24).map(q => q.row), b);
                if (last > a) faces.push({ id: `rim-${x}-${a}`, corners: [[x + e.out, a + H + U, H + U], [x + 16 + e.out, a + H + U, H + U], [x + 16 + e.out, last + H + U, H + U], [x + e.out, last + H + U, H + U]], paint: [x, a, 16, Math.max(1, Math.round(last - a))], fit: 'stretch', layers: layer, ...own });
            }
        }
    }

    /* 5. The floor: it goes on to the foot of the southern wall, and the sheets of all that is wall go. */
    const laid: number[][] = [];
    const need = new Uint8Array(r.cw * (r.ch + Math.ceil(H / 16) + 1));
    for (let x = 0; x < w; x++) for (let y = 0, run = 0; y < h + H; y++) {
        const f = y < h ? floor[y * w + x] : 0;
        run = f ? H : run - 1;
        if (run >= 0 && !f && !(y < h && floor[y * w + x])) { if (!feet[x >> 4].some(q => y < q && !tops.has(`${x >> 4},${q}`) && y >= topOf(x >> 4, q) && run < H - 4 && y - (H - run) < topOf(x >> 4, q))) need[(y >> 4) * r.cw + (x >> 4)] = 1; }
    }
    const between0 = eye?.bare ? new Uint8Array(w * h) : undefined;
    if (eye) {
        /* Whatever lies between the walls and is not drawn as floor. */
        need.fill(0);
        const lines = stand.flatMap(g => g.map((a, i) => [a, g[(i + 1) % g.length]] as const));
        for (let y = 0; y < need.length / r.cw * 16; y++) {
            const cross = lines.filter(([a, b]) => a[1] > y + 0.5 !== b[1] > y + 0.5).map(([a, b]) => a[0] + (b[0] - a[0]) * (y + 0.5 - a[1]) / (b[1] - a[1])).sort((a, b) => a - b);
            for (let k = 0; k + 1 < cross.length; k += 2) for (let x = Math.max(0, Math.floor(cross[k])); x < Math.min(w, cross[k + 1]); x++) { if (y >= h || !floor[y * w + x]) need[(y >> 4) * r.cw + (x >> 4)] = 1; if (between0 && y < h && eye.bare!(x, y) === 1) between0[y * w + x] = 1, need[(y >> 4) * r.cw + (x >> 4)] = 1; }
        }
    }
    feet.forEach((f, cx) => f.forEach(y => { for (const q of [y - LOBES, y - 1]) if (s.north !== false && q >= 0 && q < h) need[(q >> 4) * r.cw + cx] = 1; }));
    const good = (cx: number, cy: number): boolean => {
        if (cx < 0 || cy < 0 || cx >= r.cw || cy >= r.ch || s.ground && !s.ground(cx, cy) || s.rock.includes(r.tint2[cell(cx, cy)]) || s.never?.includes(r.tint2[cell(cx, cy)])) return false;
        for (let k = 0; k < 256; k++) if (!r.bg2.data[((cy * 16 + (k >> 4)) * w + cx * 16 + (k & 15)) * 4 + 3]) return false;
        return true;
    };
    /* A cell the game leaves empty takes no other cell's drawing. */
    const opaque = (cx: number, cy: number): boolean => { for (let k = 0; k < 256; k += 5) if (r.bg2.data[((cy * 16 + (k >> 4)) * w + cx * 16 + (k & 15)) * 4 + 3]) return true; return false; };
    const rocky = (cx: number, cy: number): boolean => {
        if (!eye || !dots[cell(cx, cy)] || good(cx, cy) || eye.comb && !s.rock.includes(r.tint2[cell(cx, cy)])) return false;
        for (let k = 0; k < 256; k++) { const i = (cy * 16 + (k >> 4)) * w + cx * 16 + (k & 15); const t = tint1(cell(cx, cy)); if (r.bg1.data[i * 4 + 3] && !s.rock.includes(t) && (!s.stay || s.stay.includes(t))) return false; }
        return true;
    };
    const nearest = (cx: number, cy: number): Point | undefined => {
        for (let l = 1; l < 40; l++) for (let dx = -l; dx <= l; dx++) for (const dy of [-l, l]) { if (good(cx + dx, cy + dy)) return [(cx + dx) * 16, (cy + dy) * 16]; if (good(cx + dy, cy + dx)) return [(cx + dy) * 16, (cy + dx) * 16]; }
        return undefined;
    };
    const holes = new Uint8Array(r.cw * r.ch), stays = (cx: number, cy: number): boolean => !!s.stay && r.key1[cell(cx, cy)] >= 0 && s.stay.includes(tint1(cell(cx, cy)));
    for (let cy = 0; cy < need.length / r.cw; cy++) for (let cx = 0; cx < r.cw; cx++) {
        const c = cell(cx, cy), x = cx * 16, y = cy * 16, shown = cy < r.ch;
        if (shown && dots[c] === 256 && !rocky(cx, cy)) continue;
        if (!inside(x, Math.min(y, r.h - 1))) continue;
        const none = shown && !!s.ground && !s.ground(cx, cy), mixed = shown && dots[c] > 0 && !none, front = feet[cx].some(f => y + 16 > topOf(cx, f) && y < f);
        /* With `seen` the floor reaches in under the painted, leaning rock of the sides: no sheet there, a piece of ground. */
        if (s.sheet && shown && opaque(cx, cy) && (rocky(cx, cy) || dots[c] < 256 && !good(cx, cy) && !(mixed && !s.rock.includes(r.tint2[c])))) {
            if (!need[c] && !dots[c]) { holes[c] = 1; continue; }
            const at = s.from?.(cx, cy) ?? nearest(cx, cy);
            if (at) { clean.push({ to: [x, y, 16, 16], from: at }); for (const layers of ['2', '1'] as const) shapes.push({ id: `floor-${x}-${y}-${layers}`, kind: 'floor', at: [x, y, 16, 16], h: base(x + 8, y + 8), layers }); gone.push({ layers: '1', at: [x, y, 16, 16] }); } else log.push(`no floor to go on with at ${x},${y}`);
            continue;
        }
        if (shown && rocky(cx, cy)) { holes[c] = 1; const at = s.from?.(cx, cy) ?? nearest(cx, cy); if (at) laid.push([x, y, 16, 16, ...at, 0]); continue; }
        if (shown && !mixed && !(s.north === false && front && !need[c])) holes[c] = 1;
        if (!need[c] && !mixed && !(none && dots[c]) || s.north === false && front && !need[c]) continue;
        if (mixed) {
            let rock1 = false;
            for (let k = 0; k < 256 && !rock1; k++) rock1 = r.bg1.data[((y + (k >> 4)) * w + x + (k & 15)) * 4 + 3] > 0 && !floor[(y + (k >> 4)) * w + x + (k & 15)];
            if (rock1 && !stays(cx, cy)) gone.push({ layers: '1', at: [x, y, 16, 16] });
            if (!s.keep?.some(q => x >= q[0] && y >= q[1] && x < q[0] + q[2] && y < q[1] + q[3])) for (const layers of stays(cx, cy) ? ['2'] as const : ['2', '1'] as const) shapes.push({ id: `floor-${x}-${y}-${layers}`, kind: 'floor', at: [x, y, 16, 16], h: base(x + 8, y + 8), layers });
            if (good(cx, cy)) continue;
        }
        let from = s.from?.(cx, cy);
        if (shown && good(cx, cy)) from ??= [x, y];
        /* The nearest floor to the north, a whole number of its pattern's repeats away: a strip of it is seen beside the southern wall. */
        for (let k = 1; !from && k < 14; k++) for (const dx of [0, 2, -2, 4, -4]) if (!from && good(cx + dx, cy - 2 * k)) from = [(cx + dx) * 16, (cy - 2 * k) * 16];
        for (let l = 2; !from && l < 40; l += 2) for (let dx = -l; dx <= l; dx += 2) for (const dy of [-l, l]) if (!from) from = good(cx + dx, cy + dy) ? [(cx + dx) * 16, (cy + dy) * 16] : good(cx + dy, cy + dx) ? [(cx + dy) * 16, (cy + dx) * 16] : undefined;
        if (shown && lowBlack[c]) { laid.push([x, y, 16, 16, s.black.rect[0], s.black.rect[1], 0]); continue; }
        /* The way the game never shows: a face, for the back layer has nothing there or something else. */
        if (from) laid.push([x, y, 16, 16, ...from, mixed ? 1 : 0]); else log.push(`no floor to go on with at ${x},${y}`);
    }
    if (between0) {
        /* A piece that lies under the lid from every place where the camera can be stays: nobody sees it. */
        const free = new Uint8Array(w * (h + H)), edges = ground.flatMap(g => g.map((a, i) => [a, g[(i + 1) % g.length]] as const));
        for (let y = 0; y < h + H; y++) { const cross = edges.filter(([a, b]) => a[1] > y + 0.5 !== b[1] > y + 0.5).map(([a, b]) => a[0] + (b[0] - a[0]) * (y + 0.5 - a[1]) / (b[1] - a[1])).sort((a, b) => a - b); for (let k = 0; k + 1 < cross.length; k += 2) free.fill(1, y * w + Math.max(0, Math.min(w, Math.floor(cross[k]))), y * w + Math.max(0, Math.min(w, Math.ceil(cross[k + 1])))); }
        const seen = ([u, v]: Point): boolean => [-12, 0, 12].some(k => u + k >= 0 && u + k < w && free[(v + H - 16) * w + u + k]);
        /* In pieces of four rows; a piece may take a few dots of floor along, but no water. */
        const raw: number[][] = [], off: number[][] = [], put = (...q: number[]): void => { raw.push(q); };
        for (const { to: [x, y] } of clean) for (let q = y; q < y + 16; q += 4) {
            const on: Point[] = []; for (let v = q; v < q + 4; v++) for (let u = x; u < x + 16; u++) if (between0[v * w + u]) on.push([u, v]);
            if (!on.some(seen)) continue;
            const x0 = Math.min(...on.map(o => o[0])), x1 = Math.max(...on.map(o => o[0])) + 1; let wet = false; for (let v = q; v < q + 4; v++) for (let u = x0; u < x1; u++) if (eye!.bare!(u, v) === 2) wet = true;
            if (!wet) { put(x0, q, x1 - x0, 4); continue; }
            for (let v = q; v < q + 4; v++) for (let u = x; u < x + 16; u++) if (between0[v * w + u]) { let e = u + 1; while (e < x + 16 && between0[v * w + e]) e++; put(u, v, e - u, 1); u = e; }
        }
        /* Side by side first, then one below the other. */
        raw.sort((a, b) => a[1] - b[1] || a[3] - b[3] || a[0] - b[0]);
        const wide: number[][] = []; for (const q of raw) { const l = wide.at(-1); if (l && l[1] === q[1] && l[3] === q[3] && l[0] + l[2] === q[0]) l[2] += q[2]; else wide.push([...q]); }
        for (const q of wide) { const l = off.findLast(o => o[1] + o[3] === q[1] && o[0] === q[0] && o[2] === q[2]); if (l) l[3] += q[3]; else off.push([...q]); }
        for (const q of off) gone.push({ layers: '2', part: 'bone', at: q as Rect });
        log.push(`${off.length} pieces of drawn wall leave the ground`);
    }
    /* Side by side where the paint lies side by side too, then one below the other. */
    const rows: number[][] = [], blocks: number[][] = [];
    for (const q of laid) { const l = rows.at(-1); if (l && l[1] === q[1] && l[0] + l[2] === q[0] && l[4] + l[2] === q[4] && l[5] === q[5] && l[6] === q[6] && q[6] === 0 && base(l[0] + 8, l[1] + 8) === base(q[0] + 8, q[1] + 8)) l[2] += 16; else rows.push([...q]); }
    for (const q of rows) { const l = blocks.find(o => o[0] === q[0] && o[2] === q[2] && o[1] + o[3] === q[1] && o[4] === q[4] && o[5] + o[3] === q[5] && o[6] === q[6] && q[6] === 0 && base(o[0] + 8, o[1] + 8) === base(q[0] + 8, q[1] + 8)); if (l) l[3] += 16; else blocks.push([...q]); }
    for (const [x, y, ww, hh, fx, fy, under] of blocks) { const z = base(x + 8, y + 8) - (under ? 0.5 : 0), o = eye && under ? 1 : 0; faces.push({ id: `ground-${x}-${y}`, corners: [[x - o, y + z - o, z], [x + ww + o, y + z - o, z], [x + ww + o, y + hh + z + o, z], [x - o, y + hh + z + o, z]], paint: [fx, fy, ww, hh], fit: 'stretch', layers: s.black.layers === '1' && fx === s.black.rect[0] && fy === s.black.rect[1] ? '1' : '2', ...own }); }
    const empty: Rect[] = [];
    for (let cx = 0; cx < r.cw; cx++) for (let cy = 0; cy < r.ch; cy++) if (holes[cell(cx, cy)]) { if (stays(cx, cy)) gone.push({ layers: '2', hole: true, at: [cx * 16, cy * 16, 16, 16] }), shapes.push({ id: `wall-${cx * 16}-${cy * 16}-2`, kind: 'floor', at: [cx * 16, cy * 16, 16, 16], h: 0, layers: '2' }); else empty.push([cx * 16, cy * 16, 16, 16]); }
    for (const q of merged(empty, 4096)) {
        gone.push({ layers: '12', hole: true, at: q });
        for (const layers of ['2', '1'] as const) shapes.push({ id: `wall-${q[0]}-${q[1]}-${layers}`, kind: 'floor', at: q, h: 0, layers });
    }
    /* Is every place either floor or covered at `high`? */
    const covered = new Uint8Array(w * (h + H)), open = new Set<string>();
    for (const f of faces) if (/^(rim|top)-/.test(f.id)) { const [p, , q] = f.corners; for (let y = Math.max(0, p[1]); y < Math.min(h + H, q[1]); y++) covered.fill(1, y * w + p[0], y * w + q[0]); }
    for (let x = 0; x < w; x++) for (let y = 0, run = 0; y < h; y++) { run = floor[y * w + x] ? H : run - 1; if (run < 0 && inside(x, y) && !lowBlack[(y >> 4) * r.cw + (x >> 4)] && !covered[y * w + x] && !(s.north === false && inFront(x >> 4, y)) && y < h && y >= H) open.add(`${x >> 4 << 4},${y >> 4 << 4}`); }
    if (open.size && !eye) log.push(`no top at ${open.size} cells: ${[...open].slice(0, 12).join(' ')}`);
    return { shapes, faces, gone, clean, log, floor, loops: ground, stand, ends: ground.flatMap((g, n) => g.flatMap((p, i) => ends[n][i] ? [`${kinds[n][i]} ${p.map(Math.round)}..${g[(i + 1) % g.length].map(Math.round)}`] : [])) };
}

export const round = (_: string, v: unknown): unknown => typeof v === 'number' ? Math.round(v * 100) / 100 : v;
