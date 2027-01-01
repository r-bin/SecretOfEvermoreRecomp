// The sewers below the two castles, 0x12 and 0x79: the pyramid's sloped walls (sloped-walls.mts) with a dark top, half pipes between them (src/soe_maps3d_gutter.c knows those by their tiles) and what has come down
// through the roof: cave rock that stands on the walls' tops, its head lost in the dark. Everything is read from the tiles; no place is named.
import { readFileSync } from 'node:fs';
import type { Corner, Face, Rect, ShapeFile } from './shape.mts';
import { openDecoder } from '../decoder.mts';
import { changesOf } from '../review/objects.mts';
import { read } from '../tiles/book.mts';
import { namer } from '../tiles/facts.mts';
import { loadRoom, type Room } from './room.mts';
import { SEWER } from './sloped-plan.mts';
import { HIGH, PERIOD, slopedWalls, type Built, type Cut } from './sloped-walls.mts';

const C = 16, ROOF = 72 /* how high the rock stands over what it stands on; above that its drawing is black, and lies level */, STUMP = 48 /* the same where its head hides a pipe: a column that stands on the wall south of that pipe */,
    LIP = SEWER.lip!, HIDDEN = -10 /* a hidden way's floor: a wall is lower than he is tall */, STEP = 20 /* feet of neighbours that differ by less are one curtain */;

export function sewer(room: string): ShapeFile {
    const decoder = openDecoder(), id = parseInt(room, 16), r: Room = loadRoom(decoder, id), { cw: w, ch: h } = r, W = w * C, H = h * C, name = namer(decoder), notes: string[] = [];
    const names = new Map<number, string>(), things = (...l: string[]): Set<string> => new Set(l.flatMap(t => { const f = read(t); return [...Object.keys(f.tiles), ...Object.keys(f.frames ?? {})]; }));
    const is = (key: Int32Array, set: Set<string>) => (c: number): boolean => { const g = key[c] < 0 ? -1 : key[c] >> 2; if (g < 0) return false; let n = names.get(g); if (!n) names.set(g, n = name(g)); return set.has(n); };
    const PIPE = things('works/half-pipe', 'works/pipe-mouth', 'works/closed-pipe', 'works/barricade'), CAVE = things('volcano/scaled-cliff', 'volcano/dark-rim', 'common/plain-colour'), FRONT = things('works/sewer-wall');
    const pipe1 = is(r.key1, PIPE), front2 = is(r.key2, FRONT), cave1 = is(r.key1, CAVE), slime1 = is(r.key1, things('works/slime-spout')), ground2 = is(r.key2, things('ebon/street-cobbles')), ARCH = things('keep/door-arch', 'keep/wall-columns', 'keep/stair-railing'), arch1 = is(r.key1, ARCH), arch2 = is(r.key2, ARCH), planks = is(r.key2, things('keep/plank-door'));
    const walked = (c: number): boolean => { for (let y = 0; y < C; y++) for (let x = 0; x < C; x++) if (r.open[((c / w | 0) * C + y) * r.w + c % w * C + x]) return true; return false; };
    const bar1 = is(r.key1, things('works/barricade')), plain1 = is(r.key1, things('works/sewer-wall-top'));
    /* A pipe is three cells wide and its bed is the middle one (docs/renderer/pipes.md). */
    const bed1 = is(r.key1, new Set((JSON.parse(readFileSync(new URL('../review/forms.json', import.meta.url), 'utf8')) as { name: string; bed?: string[] }[]).find(f => f.name === 'half pipe')!.bed!));
    const bed = (x: number, y: number): boolean => x >= 0 && y >= 0 && x < w && y < h && (bed1(y * w + x) || bar1(y * w + x) && pipe1(y * w + x - 1) && pipe1(y * w + x + 1));

    const whole1 = is(r.key1, things('works/pipe-mouth', 'works/closed-pipe')), mouth = (x: number, y: number): boolean => pipe1(y * w + x) && [-1, 0, 1].some(i => [-4, -3, -2, -1, 0, 1].some(j => y + j >= 0 && whole1((y + j) * w + x + i)));

    const falls: { x0: number; x1: number; y: number }[] = [];      /* where a pipe goes on below fallen rock: its northern flange's row */

    const fix = (solid: Uint8Array): void => {
        /* Paving below the walls, where nobody gets to and the front layer hides it. */
        for (let c = 0; c < w * h; c++) if (ground2(c) && ![c, c - 1, c + 1, c - w, c + w].some(walked) && r.key1[c] >= 0 && (cave1(c) || plain1(c))) solid[c] = 1;
        for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
            const c = y * w + x;
            /* The flange of a pipe's corner, drawn over the next wall's northern edge. */
            if (pipe1(c) && !ground2(c) && !bar1(c) && [x - 1, x, x + 1].some(q => bed(q, y - 1)) && ![x - 1, x, x + 1].some(q => bed(q, y)) && ![x - 1, x, x + 1].some(q => bed(q, y + 1))) solid[c] = 1;
            /* A pipe that comes out of a wall, and a door in it: the wall goes on behind. */
            if (!solid[c]) { const to = (d: number): number => { let q = x; while (q >= 0 && q < w && solid[y * w + q] !== 1 && Math.abs(q - x) < 5) q += d; return y * w + q; }; if (!ground2(c) && front2(to(-1)) && front2(to(1)) && (mouth(x, y) || arch1(c) || planks(c))) solid[c] = 2; }
        }
        for (let c = 0; c < w * h; c++) if (solid[c] === 2) solid[c] = 1;
        /* Where the roof has come down on a pipe the way goes on below the rock; on paving too, where somebody gets to it. */
        for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) if (cave1(y * w + x)) {
            let q = x; while (q < w && cave1(y * w + q)) q++;
            const between = x > 0 && q < w && pipe1(y * w + x - 1) && pipe1(y * w + q);
            if (between && !front2(y * w + x) && !falls.some(f => f.x0 === x * C && f.y === (y - 1) * C)) falls.push({ x0: x * C, x1: q * C, y: y * C });
            for (let k = x; k < q; k++) if (between && !front2(y * w + k) || ground2(y * w + k) && [0, -1, 1, w].some(d => walked(y * w + k + d))) solid[y * w + k] = 0;
            x = q;
        }
    };

    /* The door: as wide as its planks, and as deep as the wall's slope and a little more. */
    const doors: Cut[] = [], leaves: Rect[] = [];
    for (let c = 0; c < w * h; c++) if (planks(c) && !planks(c - 1) && !planks(c - w)) {
        let a = 1, b = 1; while (planks(c + a)) a++; while (planks(c + b * w)) b++;
        const [x, y] = [c % w * C, (c / w | 0) * C]; let foot = y + b * C; while (!ground2((foot / C) * w + x / C) && foot < y + 96) foot += C;
        leaves.push([x, y, a * C, foot - y]), doors.push({ x0: x, x1: x + a * C, y0: foot - 2 * PERIOD, y1: foot });
    }

    const more = (b: Built): void => {
        const { faces, gone, p, edges } = b, put = (f: Face): void => { faces.push(f); }, south = edges.filter(e => e.side === 'S' && e.tier === 0);
        /** Where a dot of the drawing lies: on a front, on a top, on the ground. */
        const surface = (x: number, row: number): [number, number] => {
            const e = south.find(q => x >= Math.min(q.a, q.a1) && x < Math.max(q.b, q.b1) && row > q.at - PERIOD && row <= q.at);
            if (e) { const z = (e.at - row) * HIGH / PERIOD; return [row + z, z]; }
            return p.solid[Math.min(h - 1, Math.max(0, Math.ceil(row / C) - 1)) * w + (x / C | 0)] ? [row + HIGH, HIGH] : [row, 0];
        };
        const BONE = { part: 'bone' as const }, plain = ((): Rect => { for (let c = 0; c < w * h; c++) if (plain1(c) && name(r.key1[c] >> 2) === '65c6edc5' && r.key2[c] < 0) return [c % w * C, (c / w | 0) * C, C, C]; throw new Error(`${room}: no plain top`); })();

        const nothing1 = is(r.key1, things('common/plain-colour')), night = ((): Rect => { for (let c = 0; c < w * h; c++) if (nothing1(c)) return [c % w * C, (c / w | 0) * C, C, C]; throw new Error(`${room}: no dark`); })();

        /* ---- slime on the fronts, in the plane of the slope ---- */
        for (let c = 0; c < w * h; c++) if (slime1(c)) {
            const x = c % w * C, y = (c / w | 0) * C, e = south.find(q => x + 8 >= Math.min(q.a, q.a1) && x + 8 < Math.max(q.b, q.b1) && y >= q.at - PERIOD && y < q.at);
            if (!e) { notes.push(`slime at ${x},${y} on no front`); continue; }
            const at = (X: number, row: number): Corner => { const z = (e.at - row) * HIGH / PERIOD; return [X, row + z + 0.5, z + 0.5]; };
            put({ id: `slime-${x}-${y}`, corners: [at(x, y), at(x + C, y), at(x + C, y + C), at(x, y + C)], layers: '1', takes: true, part: 'decoration' });
        }

        /* ---- a pipe's southern flange, which 2D hides behind the wall's top but for the corners; paving at the foot of the others ---- */
        const flange = ((): Rect => { for (let c = w; c < w * (h - 1); c++) if ([0, 1, 2, 3].every(k => pipe1(c + k) && !bed(c % w + k, c / w | 0) && bed(c % w + k, (c / w | 0) + 1) && front2(c + k - w))) return [(c % w + 1) * C, (c / w | 0) * C + 2 /* clear above */, 2 * C, LIP]; throw new Error(`${room}: no straight flange`); })();
        for (const e of edges) if (e.side === 'N') for (let x = Math.max(0, e.a); x < Math.min(W, e.b); x += C) {
            const c = e.at / C * w + x / C, on = ground2(c - w) && !pipe1(c - w);
            if (!on && pipe1(c)) continue;
            put({ id: `foot-${x}-${e.at}`, corners: [[x, e.at + 1, 1], [x + C, e.at + 1, 1], [x + C, e.at + LIP + 1, 1], [x, e.at + LIP + 1, 1]], paint: on ? [x, e.at - LIP, C, LIP] : [flange[0] + x / C % 2 * C, flange[1], C, LIP], layers: on ? '2' : '1', ...BONE });
        }
        /* ---- the tops go on past the map's edge: from above one sees a little over it ---- */
        for (const [n, cx, x0, x1] of [['west', 0, -48, 0], ['east', w - 1, W, W + 48]] as const) for (let y = 0; y < h; y++) if (p.solid[y * w + cx]) {
            const a = y; while (y < h && p.solid[y * w + cx]) y++;      // below the rock that stands on them as well
            put({ id: `past-${n}-${a}`, corners: [[x0, a * C + HIGH, HIGH], [x1, a * C + HIGH, HIGH], [x1, y * C + HIGH, HIGH], [x0, y * C + HIGH, HIGH]], paint: plain, layers: '1', ...BONE });
        }
        /* ---- pipes that go on below what has come down ---- */
        for (const { x0, x1, y } of falls) {
            const piece = (n: string, a: [number, number], b2: [number, number], row: number, tall: number): void => { for (let x = x0 - C; x <= x1; x += C) { const end = x < x0 || x >= x1, d = end ? 1 : 0 /* below the last piece of the pipe in sight, whose end is open */; put({ id: `under-${n}-${x}-${y}`, corners: [[x, a[0] - d, a[1] - d], [x + C, a[0] - d, a[1] - d], [x + C, b2[0] - d, b2[1] - d], [x, b2[0] - d, b2[1] - d]], paint: [x0 - C, row, C, tall], layers: '12', ...BONE }); } };
            piece('north', [y, 0], [y + 8, 0], y, 8), piece('side', [y + 8, 0], [y + 15, -12], y + 8, 16), piece('bed', [y + 15, -12], [y + 29, -12], y + 18, 14), piece('south', [y + 29, -12], [y + 32, 0], y + 24, 8), piece('rim', [y + 32, 0], [y + 40, 0], y, 8);
            gone.push({ layers: '2', hole: true, at: [x0 - 8, y, x1 - x0 + 16, 40], part: 'bone' });
            b.stands.push({ id: `under-${x0}-${y}`, kind: 'floor', stand: true, at: [x0, y + C, x1 - x0, C], h: -12 });
        }
        /* ---- hidden ways through the walls: deep enough that the top hides whoever is in there, as in 2D ---- */
        const way = (X: number, y: number): boolean => X >= 0 && X < W && y >= 0 && y < H && !!p.solid[(y / C | 0) * w + (X / C | 0)] && !cave1((y / C | 0) * w + (X / C | 0)) && !!r.open[(y + 4) * r.w + X + 4];
        const in8At = (x: number, y: number, dy: number, n: number): boolean => { for (let k = 0; k < n; k += 8) if (way(x + k, y + dy)) return true; return false; };
        for (let y = 0; y < H; y += 8) for (let x = 0; x < W; x += 8) {
            const in8 = (X: number): boolean => way(X, y);
            if (!in8(x)) continue;
            let n = 8; while (in8(x + n)) n += 8;
            if (!in8At(x, y, -8, n) && !in8At(x, y, 8, n)) { x += n; continue; }      // one row of dots along a wall's foot is its border, no way
            b.stands.push({ id: `way-${x}-${y}`, kind: 'floor', stand: true, at: [x, y, n, 8], h: HIDDEN }), x += n;
        }

        /* ---- the cave's rock ---- */
        interface Body { x: number; y0: number; y1: number; z0: number; z1: number; r0: number; foot: number }
        /* The arch of each door; rock above it stands in its plane. */
        const has = (X: number, Y: number): boolean => arch1(Y * w + X);
        const arches = leaves.map(([x, y, dw, dh]) => {
            let x0 = x / C, x1 = x0 + dw / C, y0 = y / C, y1 = (y + dh) / C;
            while (has(x0 - 1, y1 - 1)) x0--; while (has(x1, y1 - 1)) x1++; while ([...Array(x1 - x0).keys()].some(k => has(x0 + k, y0 - 1))) y0--; while (has(x0, y1)) y1++;
            return { x0: x0 * C, x1: x1 * C, y0: y0 * C, y1: y1 * C };
        });
        const bodies: Body[][] = Array.from({ length: w }, () => []);
        for (let x = 0; x < w; x++) for (let y = h - 1; y >= 0; y--) if (cave1(y * w + x)) {
            const last = y; while (y >= 0 && cave1(y * w + x)) y--;
            const r0 = (y + 1) * C; let foot = (last + 1) * C;
            const drawn = (row: number): boolean => { let n = 0; for (let k = 0; k < C; k++) n += r.bg1.data[((row - 1) * r.w + x * C + k) * 4 + 3] ? 1 : 0; return n > 3; };
            while (foot > r0 + 4 && !drawn(foot)) foot--;
            const over = arches.find(q => x * C >= q.x0 && x * C < q.x1 && foot <= q.y0 + 2 * C && foot > q.y0 - C), [gy, z0] = over ? [over.y1 - 0.5, over.y1 - 0.5 - foot] : surface(x * C + 8, foot), stump = falls.some(f => f.y >= r0 && f.y < foot && x * C >= f.x0 && x * C < f.x1), up = Math.min(stump ? STUMP : ROOF + HIGH - z0, foot - r0);
            bodies[x].push({ x: x * C, y0: r0 + z0 + up, y1: gy, z0, z1: z0 + up, r0, foot });
        }
        /* A piece of rock without a clear dot, lit to its foot: its flanks are made of it. */
        const rock = ((): [number, number] => { const tall = ROOF + HIGH, full = (x: number, row: number): boolean => { for (let y = row - tall; y < row; y++) for (let k = 0; k < C; k++) if (!r.bg1.data[(y * r.w + x + k) * 4 + 3]) return false; return true; };
            let best: [number, number] | undefined, light = -1; for (const col of bodies) for (const q of col) for (let row = Math.floor(q.foot) - 2; row > q.foot - 14; row--) if (row - tall >= q.r0 && full(q.x, row)) { let n = 0; for (let y = row - tall; y < row; y++) for (let k = 0; k < C; k++) n += r.bg1.data[(y * r.w + q.x + k) * 4 + 1]; if (n > light) light = n, best = [q.x, row]; break; }
            if (!best) throw new Error(`${room}: no full piece of rock`); return best; })();
        for (const col of bodies) for (const q of col) {
            const { x, y0, y1, z0, z1, r0, foot } = q, mid = foot - (z1 - z0), id = `rock-${x}-${foot}`;
            /* Where two pieces meet both go half the way, along the line of sight: every dot stays in its row. */
            const half = (dir: -1 | 1): number => { const n = (bodies[x / C + dir] ?? []).find(o => Math.abs(o.y1 - y1) < STEP && Math.abs(o.z0 - z0) < 1); return n ? (n.y1 - y1) / 2 : 0; }, l = half(-1), m = half(1);
            put({ id, corners: [[x, y1 + l, z1 + l], [x + C, y1 + m, z1 + m], [x + C, y1 + m, z0 + m], [x, y1 + l, z0 + l]], layers: '1', takes: true, ...BONE });
            /* Its top is the black of the drawing: where that is one colour, one piece of it is enough. */
            for (let a = r0; a < mid;) {
                const dark = nothing1((a / C | 0) * w + x / C); let b = a; while (b < mid && nothing1((b / C | 0) * w + x / C) === dark) b = Math.min(mid, ((b / C | 0) + 1) * C);
                const lower = b >= mid, at: Face['corners'] = [[x, a + z1, z1], [x + C, a + z1, z1], lower ? [x + C, b + z1 + m, z1 + m] : [x + C, b + z1, z1], lower ? [x, b + z1 + l, z1 + l] : [x, b + z1, z1]];
                if (dark) put({ id: `${id}-top-${a}`, corners: at, paint: night, layers: '1', ...BONE }), gone.push({ layers: '1', at: [x, a, C, b - a], part: 'bone' }); else put({ id: `${id}-top-${a}`, corners: at, layers: '1', takes: true, ...BONE });
                a = b;
            }
            /* The wall's top goes on behind its ragged foot and below its head, as far as there is a wall. */
            let wall = Math.ceil(foot / C) - 1; while (wall > 0 && wall * C > r0 && p.solid[(wall - 1) * w + x / C]) wall--;
            if (z0 === HIGH) put({ id: `${id}-below`, corners: [[x, wall * C + HIGH, HIGH - 1], [x + C, wall * C + HIGH, HIGH - 1], [x + C, Math.ceil(foot / C) * C + HIGH, HIGH - 1], [x, Math.ceil(foot / C) * C + HIGH, HIGH - 1]], paint: plain, layers: '1', ...BONE });
            /* A thin piece, whose drawing ends at its head, goes on to the rock that stands further north beside it: else one looks through between the two. */
            const beside = (dir: -1 | 1): number => Math.max(...(bodies[x / C + dir] ?? []).filter(n => n.y1 < y1 - 1 && n.y1 > y1 - 4 * C).map(n => n.y1 - 1), -1e6), deep = Math.min(y0, ...([-1, 1] as const).map(beside).filter(v => v > -1e6));
            if (deep < y0 - 0.5) put({ id: `${id}-deep`, corners: [[x, deep, z1], [x + C, deep, z1], [x + C, y0, z1], [x, y0, z1]], paint: night, layers: '1', ...BONE });
            /* Its flanks, where the rock beside it ends sooner or there is none: as much of its own drawing as is rock. */
            for (const [dir, X] of [[-1, x], [1, x + C]] as const) {
                let open: [number, number][] = [[Math.min(y0, beside(dir) > -1e6 ? beside(dir) : y0), y1]];
                for (const n of bodies[x / C + dir] ?? []) open = open.flatMap(([a, b]): [number, number][] => [[a, Math.min(b, n.y0)], [Math.abs(n.y1 - y1) < STEP && Math.abs(n.z0 - z0) < 1 ? b /* one curtain, see half */ : Math.max(a, n.y1), b]]).filter(([a, b]) => b - a > 1);
                /* Its outermost dots are the round of the rock, with nothing beside them: the flank stands behind those. */
                const inset = ((): number => { const n: number[] = []; for (let q = Math.ceil(mid); q < foot - 6; q++) { let k = 0; while (k < 8 && !r.bg1.data[(q * r.w + (dir < 0 ? x + k : x + C - 1 - k)) * 4 + 3]) k++; n.push(k); } return n.sort((q, t) => q - t)[n.length * 3 >> 2] ?? 0; })(), XX = X - dir * inset, edge = dir < 0 ? x + inset + 1 : x + C - 2 - inset;
                /* Its head is round too: no flank further back than the head reaches there. */
                let back = Math.ceil(mid); while (back > r0 && r.bg1.data[((back - 1) * r.w + edge) * 4 + 3]) back--;
                const behind = beside(dir);
                open = open.map(([a, b]): [number, number] => [Math.max(a, Math.min(back + z1, behind > -1e6 ? behind : 1e6)), b]).filter(([a, b]) => b - a > 1);
                for (const [a, c] of open) for (let n = a; n < c - 0.5; n += C) { const e = Math.min(c, n + C), S: [number, number] = [XX, e], N: [number, number] = [XX, n], [l, m] = dir > 0 ? [S, N] : [N, S], tall = Math.round(z1 - z0); if (tall >= 1) put({ id: `${id}-side-${dir}-${Math.round(n)}`, corners: [[...l, z1], [...m, z1], [...m, z0], [...l, z0]], paint: [rock[0], rock[1] - tall, Math.max(1, Math.round(e - n)), tall], layers: '1', ...BONE }); }
            }
        }

        const changes = changesOf(s => decoder.maps.applyObjectStates(decoder.rom, decoder.maps.decodeRoom(decoder.rom, id), s));
        /* ---- the door and its arch: planks in the opening, the arch before the wall ---- */
        for (const [x, y, dw, dh] of leaves) {
            const F = y + dh, D = F - 24, o = changes.find(q => q.cells.includes((y / C) * w + x / C)), one = { layers: '12' as const, ...BONE };
            /* Shut: planks in the plane of the wall's foot. Open: a short way into the dark. */
            put({ id: `leaf-${x}`, corners: [[x, F - 1, dh], [x + dw, F - 1, dh], [x + dw, F - 1, 0], [x, F - 1, 0]], paint: [x, y, dw, dh], ...one, ...(o ? { when: [o.object, 0] as [number, number] } : {}) });
            put({ id: `leaf-${x}-dark`, corners: [[x, D, dh], [x + dw, D, dh], [x + dw, D, 0], [x, D, 0]], black: true, ...BONE });
            put({ id: `leaf-${x}-sill`, corners: [[x, D, 0], [x + dw, D, 0], [x + dw, F, 0], [x, F, 0]], paint: [x, F, dw, C], layers: '2', ...BONE });
            const { x0, x1, y0, y1 } = arches[leaves.findIndex(q => q[0] === x && q[1] === y)];
            for (let X = x0; X < x1; X += C) { let top = y0; while (!has(X / C, top / C)) top += C; put({ id: `arch-${x}-${X}`, corners: [[X, y1, y1 - top], [X + C, y1, y1 - top], [X + C, y1, 0], [X, y1, 0]], layers: '1', takes: true, part: 'bone' }); /* its shoulders, which the back layer has */ let up = top; while (up > 0 && arch2((up / C - 1) * w + X / C)) up -= C; if (up < top) put({ id: `arch-${x}-${X}-up`, corners: [[X, y1, y1 - up], [X + C, y1, y1 - up], [X + C, y1, y1 - top], [X, y1, y1 - top]], layers: '2', takes: true, part: 'bone' }); }
        }

        /* ---- barricades in the pipes: a card that stands in the bed, gone with its object ---- */
        for (let c = 0; c < w * h; c++) if (bar1(c) && !bar1(c - 1) && !bar1(c - w)) {
            const x = c % w * C, y = (c / w | 0) * C, o = changes.find(q => q.cells.includes(c)), F = y + 64 - 12;
            put({ id: `barricade-${x}-${y}`, corners: [[x, F, 52], [x + 48, F, 52], [x + 48, F, -12], [x, F, -12]], layers: '1', takes: true, part: 'widget', ...(o ? { when: [o.object, 0] as [number, number] } : {}) });
            if (!o) notes.push(`barricade at ${x},${y} belongs to no object`);
        }
        b.notes.push(...notes);
    };
    return slopedWalls({ room, kit: SEWER, fix, doors, bare: c => cave1(c), more, plan: { room, shapes: [{ id: 'floor', kind: 'floor', at: [0, 0, W, H], h: 0 }] } as unknown as ShapeFile });
}
