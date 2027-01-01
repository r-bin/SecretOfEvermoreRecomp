// The described space of every room (shape.json: floors, walls, ramps) for the running game: src/soe_maps3d_shapes.inc.
//   node tools/renderer/rooms/shapes.mts --from <everscript>
//   node tools/renderer/rooms/shapes.mts --from <everscript> --out <file> --only 0f,6e   a trial table with nothing but these rooms, in seconds (never without --out)
//   node tools/renderer/rooms/shapes.mts --from <everscript> --out <file>   for SOE_MAPS3D_SHAPES=<file>: tried without a build; several may do so at once, each with a file of their own
// With it every upright thing of these rooms (things.json) with its own foot: the table of tiles knows only the usual one.
// Outlines and heights only, as the game's table of tiles: no name, no text, no picture.
import { createHash } from 'node:crypto';
import { existsSync, mkdirSync, readFileSync, readdirSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { openDecoder } from '../decoder.mts';
import { loadRoom } from './room.mts';
import { buildModel, offsets, spotsOf } from './shape.mts';
import { entries } from '../tiles/book.mts';
import { namer } from '../tiles/facts.mts';
import type { Room } from './room.mts';
import type { Face, Model, Point, Rect, Shape, ShapeFile, Thing, ThingsFile } from './shape.mts';

/* Without --out it writes the game's own table: a word it does not know must not do that. */
const unknown = process.argv.slice(2).find((a, i, all) => !['--from', '--out', '--only'].includes(a) && !['--from', '--out', '--only'].includes(all[i - 1]));
if (unknown) throw new Error(`${unknown}: unknown. shapes.mts --from <everscript> [--out <file> [--only <room,room>]]`);
const ONLY = process.argv.includes('--only') ? process.argv[process.argv.indexOf('--only') + 1].toLowerCase().split(',') : null;
if (ONLY && !process.argv.includes('--out')) throw new Error('--only makes a trial table: say --out <file>, or every other room is gone from the game');
const ROOT = resolve(import.meta.dirname, '../../..'), OUT = join(ROOT, 'out/renderer/rooms'), TARGET = process.argv.includes('--out') ? resolve(process.argv[process.argv.indexOf('--out') + 1]) : join(ROOT, 'src/soe_maps3d_shapes.inc');
const KIND: Record<Shape['kind'], string> = { floor: 'kFloorAt', liquid: 'kPoolAt', wall: 'kWallOn', ramp: 'kRampAlong', bank: 'kBankUp', dome: 'kDomeOver', cone: 'kConeOver', void: 'kEmpty' };
/** The stones of the hidden bridges that the Revealer shows. A face painted with them is magical by itself, whatever the room says (docs/renderer/faces.md). */
const BRIDGE = new Set([622, 623, 627, 628, 632, 633, 639, 640]);
const kColumn = 100;     // as in src/soe_maps3d_panel.c
const points: number[] = [], lines: string[] = [], faces: string[] = [];
const decoder = openDecoder();
let rooms = 0, unmatched = 0;
const clean: string[] = [], sunny: string[] = [], partly: string[] = [];
/* Only while an object is in that state: its number + 1, 0 being always. The numbers before it are all written out then. */
const NO_AIR = ', { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }', held = (when?: [number, number]): string => when ? `, { ${when[0] + 1}, ${when[1]} }` : '';
const corners = ([x, y, w, h]: Rect): Point[] => [[x, y], [x + w, y], [x + w, y + h], [x, y + h]];

/** A rectangle without others, as rectangles: rows cut at every edge, equal neighbours joined. */
function without(at: number[], not: number[][]): number[][] {
    const [x0, y0, w, h] = at, cut = (from: number, to: number, of: number[]): number[] => [...new Set([from, to, ...of.filter(v => v > from && v < to)])].sort((a, b) => a - b);
    const xs = cut(x0, x0 + w, not.flatMap(q => [q[0], q[0] + q[2]])), ys = cut(y0, y0 + h, not.flatMap(q => [q[1], q[1] + q[3]])), out: number[][] = [];
    for (let j = 0; j + 1 < ys.length; j++) for (let i = 0; i + 1 < xs.length; i++) {
        if (not.some(q => xs[i] >= q[0] && xs[i] < q[0] + q[2] && ys[j] >= q[1] && ys[j] < q[1] + q[3])) continue;
        const last = out.at(-1);
        if (last && last[1] === ys[j] && last[0] + last[2] === xs[i]) last[2] += xs[i + 1] - xs[i];
        else out.push([xs[i], ys[j], xs[i + 1] - xs[i], ys[j + 1] - ys[j]]);
    }
    for (let k = out.length - 1; k > 0; k--) {
        const above = out.findIndex(q => q[0] === out[k][0] && q[2] === out[k][2] && q[1] + q[3] === out[k][1]);
        if (above >= 0) out[above][3] += out[k][3], out.splice(k, 1);
    }
    return out;
}

function put(p: Point[]): [number, number] {
    const first = points.length / 2;
    for (const [x, y] of p) points.push(Math.round(x), Math.round(y));
    return [first, p.length];
}
/** Cells of BG2 that hold only floor and a painted shadow, each with a cell of the room that shows the same floor without it. */
function shades(r: Room, m: Model, said: Thing[]): void {
    const cell = (i: number): number => (i / r.w >> 4) * r.cw + (i % r.w >> 4), dark = new Set<number>(), other = new Set<number>(), of = new Map<string, number[]>();
    for (const p of m.placed) if (p.thing.layers !== '1') for (const i of [...p.mask, ...p.hidden]) if (p.thing.shade) dark.add(cell(i)); else if (!r.front[i] || p.hidden.length) other.add(cell(i));
    const look = (d: Uint8Array, c: number): string => {
        const rows: string[] = [], at = ((c / r.cw | 0) * r.w + c % r.cw) * 16;
        for (let y = 0; y < 16; y++) rows.push(Buffer.from(d.subarray((at + y * r.w) * 4, (at + y * r.w + 16) * 4)).toString('latin1'));
        return rows.join('');
    };
    if (dark.size) for (let c = 0; c < r.cw * r.ch; c++) { const k = look(r.bg2.data, c); of.set(k, [...(of.get(k) ?? []), c]); }
    for (const c of [...dark].filter(q => !other.has(q)).sort((a, b) => a - b)) {
        const twin = of.get(look(m.plate, c))?.find(q => q !== c);
        if (twin === undefined) unmatched++; else clean.push(`{ 0x${r.id.toString(16).toUpperCase()}, ${c}, ${twin} },`);
    }
    // Said to be ground: nothing was cut out, so the clean floor is the same graphic in brighter colours.
    const told = new Set<number>(), light = (c: number): number => { let s = 0; const at = ((c / r.cw | 0) * r.w + c % r.cw) * 16; for (let y = 0; y < 16; y++) for (let x = 0; x < 64; x++) s += r.bg2.data[(at + y * r.w) * 4 + x]; return s; };
    for (const t of said) if (t.shade && t.class === 'ground' && t.layers !== '1') for (const [dx, dy] of offsets(r, t)) for (const i of spotsOf(r, t, dx, dy)) told.add(cell(i));
    const common = new Uint32Array(8);
    for (let q = 0; q < r.cw * r.ch; q++) if (!told.has(q)) common[r.tint2[q]]++;
    for (const c of [...told].filter(q => !dark.has(q) && r.key2[q] >= 0).sort((a, b) => a - b)) {
        // The same graphic can also have other colours (moss, lava): the commonest colours of the room's floor count, not the brightest.
        const ways = new Map<number, number[]>(), least = light(c) * 1.05;
        for (let q = 0; q < r.cw * r.ch; q++) if (!told.has(q) && r.key2[q] === r.key2[c] && light(q) > least) { const k = r.tint2[q]; ways.set(k, [...(ways.get(k) ?? []), q]); }
        const twin = [...ways].sort((a, b) => common[b[0]] - common[a[0]])[0]?.[1][0] ?? -1;
        if (twin < 0) unmatched++; else clean.push(`{ 0x${r.id.toString(16).toUpperCase()}, ${c}, ${twin} },`);
    }
}
/** Ground whose drawing is a painted shade (`clean` in docs/3d/tiles names the same ground in full light): in every room that is described, wherever that ground is there too, in the same colours. */
const lit = new Map([...entries()].filter(([, e]) => e.own.clean).map(([tile, e]) => [tile, e.own.clean!])), nameOf = namer(decoder);
if (!lit.size) throw new Error('docs/3d/tiles names no ground without its shade: is the folder missing?');
function lightened(id: string): void {
    const r = loadRoom(decoder, parseInt(id, 16)), name = (c: number): string => r.key2[c] < 0 ? '' : nameOf(r.key2[c] >> 2), twins = new Map<string, number>();
    const said = new Set(clean.filter(l => l.startsWith(`{ 0x${id.toUpperCase()},`)).map(l => +l.split(', ')[1]));
    for (let c = 0; c < r.cw * r.ch; c++) { const k = `${name(c)} ${r.tint2[c]}`; if (!twins.has(k) && r.key1[c] < 0) twins.set(k, c); }
    for (let c = 0; c < r.cw * r.ch; c++) {
        const is = lit.get(name(c)), twin = is && twins.get(`${is} ${r.tint2[c]}`);
        if (twin !== undefined && twin !== '' && !said.has(c)) clean.push(`{ 0x${id.toUpperCase()}, ${c}, ${twin} },`);
    }
}
const number = (n: number): string => String(Math.round(n * 10) / 10);

/** Every lifted wall, ramp and floor on the plane it is said to have, and an upright back where a raised floor ends in the north with
 *  nothing raised behind it: nobody painted that side. */
function planes(id: string, file: ShapeFile): void {
    const room = `0x${id.toUpperCase()}`, raised = file.shapes.filter(s => s.lift && ['wall', 'ramp', 'floor'].includes(s.kind));
    const outline = (s: Shape): Point[] => s.poly ?? (s.at ? corners(s.at) : [...s.foot!, ...[...s.foot!].reverse().map(([x, y]): Point => [x, y - s.height!])]);
    const heights = (s: Shape): number[] => s.kind === 'floor' ? [0, 0, s.h ?? 0, 0, 100, s.h ?? 0]
        : s.kind === 'ramp' ? [...s.a!, ...s.b!] : [0, s.foot![0][1], s.base ?? 0, 0, s.foot![0][1] - 100, (s.base ?? 0) + 100];
    for (const s of raised) {
        const [a, an] = put(outline(s));
        lines.push(`{ ${room}, kPlaneOn, 3, ${a}, ${an}, 0, 0, { ${heights(s).map(number).join(', ')} } },`);
        if (!s.sides || !s.at) continue;
        const v = heights(s), [x, y, w, h] = s.at, high = (row: number): number => v[2] + (v[5] - v[2]) * (row - v[1]) / (v[4] - v[1]);
        for (const side of [x, x + w]) lines.push(`{ ${room}, kSideOn, 3, 0, 0, 0, 0, { ${[side, y, high(y), y + h, high(y + h), s.sides].map(number).join(', ')} } },`);
    }
    const inside = (p: Point[], x: number, y: number): boolean => {
        let within = false;
        for (let i = 0, j = p.length - 1; i < p.length; j = i++) if ((p[i][1] > y) !== (p[j][1] > y) && x < (p[j][0] - p[i][0]) * (y - p[i][1]) / (p[j][1] - p[i][1]) + p[i][0]) within = !within;
        return within;
    };
    const height = (x: number, y: number): number => {
        const s = raised.findLast(q => inside(outline(q), x, y));
        if (!s) return 0;
        const v = heights(s), dx = v[3] - v[0], dy = v[4] - v[1];
        return v[2] + (v[5] - v[2]) * ((x - v[0]) * dx + (y - v[1]) * dy) / (dx * dx + dy * dy);
    };
    for (const s of raised.filter(q => q.kind === 'floor' && q.at && q.h! > 2)) {
        const [x0, y0, w] = s.at!;
        for (let x = x0, from = -1, low = 0; x <= x0 + w; x += 4) {
            // A step in the picture's row is one in height only: what is painted right above lies behind, and its foot is where it stands.
            const above = x < x0 + w ? height(x + 2, y0 - 1.5) : NaN, open = x < x0 + w && y0 > 0 && above < s.h! - 4 && height(x + 2, y0 + 2) > s.h! - 1;
            if (from >= 0 && (!open || above !== low)) { lines.push(`{ ${room}, kBackOn, 3, 0, 0, 0, 0, { ${[from, x, y0, s.h!, s.thick ? s.h! - s.thick : low].map(number).join(', ')}, 0 } },`); from = -1; }
            if (open && from < 0) from = x, low = above;
        }
    }
}

/* What a room gives stays the same while its files and these tools do: kept in out/, by their hash. Points are counted from the room's own first one. */
const CACHE = join(ROOT, 'out/renderer/rooms/.shapes'), tools = createHash('sha256');
for (const f of ['shapes.mts', 'shape.mts', 'room.mts', '../decoder.mts', '../scene.mts', '../tiles/facts.mts']) tools.update(readFileSync(join(import.meta.dirname, f)));
const toolsHash = tools.digest('hex');
type Kept = { points: number[]; lines: string[]; clean: string[]; faces: string[]; unmatched: number };
/** `{ room, kind, layers, area, areas, foot, feet, ...`: the two places in the list of points move by `by`; a place nobody uses stays 0. */
const moved = (line: string, by: number): string => line.replace(/^(\{ \w+, \w+, \d+, )(\d+), (\d+), (\d+), (\d+)/, (_, a, area, areas, foot, feet) => `${a}${line.includes('kBackOn') || line.includes('kSideOn') ? area : +area + by}, ${areas}, ${USES_FOOT.test(line) ? +foot + by : foot}, ${feet}`);
const USES_FOOT = /, k(FloorAt|PoolAt|WallOn|RampAlong|BankUp|DomeOver|ConeOver|Empty), /;

for (const id of readdirSync(OUT).filter(d => existsSync(join(OUT, d, 'shape.json')) && (!ONLY || ONLY.includes(d))).sort()) {
    const text = readFileSync(join(OUT, id, 'shape.json'), 'utf8'), things_ = join(OUT, id, 'things.json');
    const key = createHash('sha256').update(toolsHash).update(JSON.stringify([...lit])).update(decoder.rom).update(text).update(existsSync(things_) ? readFileSync(things_) : '').digest('hex'), kept = join(CACHE, `${id}-${key.slice(0, 16)}.json`);
    rooms++;
    if ((JSON.parse(text) as ShapeFile).sun) sunny.push(`0x${id.toUpperCase()}`);
    if ((JSON.parse(text) as ShapeFile).partly) partly.push(`0x${id.toUpperCase()}`);
    if (existsSync(kept)) {
        const k = JSON.parse(readFileSync(kept, 'utf8')) as Kept, by = points.length / 2;
        points.push(...k.points), lines.push(...k.lines.map(l => moved(l, by))), clean.push(...k.clean), faces.push(...k.faces), unmatched += k.unmatched;
        continue;
    }
    const from = { points: points.length, lines: lines.length, clean: clean.length, faces: faces.length, unmatched };
    describe(id, JSON.parse(text) as ShapeFile);
    lightened(id);
    mkdirSync(CACHE, { recursive: true });
    writeFileSync(kept, JSON.stringify({ points: points.slice(from.points), lines: lines.slice(from.lines).map(l => moved(l, -from.points / 2)), clean: clean.slice(from.clean), faces: faces.slice(from.faces), unmatched: unmatched - from.unmatched } satisfies Kept));
}

/** The cells of BG2 that are such stones, as `x,y`, for every state of an object (`object,state`) and for the room as it is entered (''). */
function stones(id: string): Map<string, Set<string>> {
    const plain = decoder.maps.decodeRoom(decoder.rom, parseInt(id, 16)), out = new Map<string, Set<string>>();
    const look = (m: typeof plain, when: string): void => {
        const all = m.tilePalette as number[];
        if (!all.some(g => BRIDGE.has(g))) return;
        const own = new Set<string>();
        (m.layer2VramWords as number[][]).forEach((row, y) => row.forEach((c, x) => { const slot = c & 0x3FF; if (BRIDGE.has(all[(slot >> 5) * 8 + ((slot & 15) >> 1)])) own.add(`${x},${y}`); }));
        if (own.size) out.set(when, own);
    };
    look(plain, '');
    for (const o of plain.objects as { objectIndex: number; maxState: number }[]) for (let s = 1; s <= o.maxState; s++) look(decoder.maps.applyObjectStates(decoder.rom, plain, { [o.objectIndex]: s }), `${o.objectIndex},${s}`);
    return out;
}

function describe(id: string, file: ShapeFile): void {
    const bridge = stones(id), bare = new Set([...bridge.values()].flatMap(q => [...q]));
    const magical = (f: Face): boolean => {
        // Without a paint of its own it shows what is drawn where it stands: a dot's row less its height.
        const xs = f.corners.map(c => c[0]), ys = f.corners.map(c => c[1] - c[2]), [dx, dy] = f.moved ?? [0, 0];
        const [px, py, w, h] = f.paint ?? [Math.min(...xs) + dx, Math.min(...ys) + dy, Math.max(...xs) - Math.min(...xs), Math.max(...ys) - Math.min(...ys)];
        let own = 0;
        // Only what it shows while it is there: the rock in the same place before the spell is rock.
        if (f.layers !== '1') for (const at of bridge.get(f.when?.join() ?? '') ?? []) {
            const [x, y] = at.split(',').map(v => +v * 16), wide = Math.min(px + w, x + 16) - Math.max(px, x), tall = Math.min(py + h, y + 16) - Math.max(py, y);
            if (wide <= 0 || tall <= 0) continue;
            own += wide * tall;
            if (wide * tall >= 100) bare.delete(at);
        }
        return !!f.magic || own * 2 > w * h;
    };
    for (const s of file.shapes) {
        const area: Point[] = s.poly ?? (s.at ? corners(s.at) : []);
        const line = [...(s.foot ?? [])].sort((a, b) => a[0] - b[0]);
        const v = s.kind === 'floor' || s.kind === 'liquid' || s.kind === 'void' ? [s.h ?? 0]
            : s.kind === 'wall' ? [s.base ?? 0, s.height ?? 0, s.deep ?? 0, s.ridge ?? (s.base ?? 0) + (s.height ?? 0), s.lid ? 1 : 0]
            : s.kind === 'ramp' ? [...s.a!, ...s.b!]
            : s.kind === 'bank' ? [s.height ?? 0] : [...s.peak!, s.base ?? 0, s.top!];
        const [a, an] = put(area), [l, ln] = put(line);
        lines.push(`{ 0x${id.toUpperCase()}, ${KIND[s.kind]}, ${(s.layers === '1' ? 1 : s.layers === '2' ? 2 : 3) + (s.lift ? 8 : 0) + (s.stand ? 32 : 0)}, ${a}, ${an}, ${l}, ${ln}, { ${[...v, ...(s.when ? Array(6 - v.length).fill(0) : [])].map(number).join(', ')} }${held(s.when)} },`);
    }
    if (file.planes) planes(id, file);
    if (file.clean) {
        const across = loadRoom(decoder, parseInt(id, 16)).cw;
        for (const { to: [x, y, w, h], from, behind, under } of file.clean) for (let dy = 0; dy < h; dy += 16) for (let dx = 0; dx < w; dx += 16)
            clean.push(`{ 0x${id.toUpperCase()}, ${((y + dy >> 4) * across + (x + dx >> 4)) + (behind ? 0x8000 : 0)}, ${behind ? (from[1] >> 4) * across + (from[0] >> 4) : ((from[1] + dy >> 4) * across + (from[0] + dx >> 4)) + (under ? 0x8000 : 0)} },`);
    }
    for (const p of file.panels ?? []) for (const [dx, dy] of [[0, 0], ...(p.repeat ?? [])]) {
        const [a, an] = put((p.poly ?? corners(p.at!)).map(([x, y]) => [x + dx, y + dy])), foot = p.foot ?? 0, base = p.base ?? 0;
        const [from, to] = p.a && p.b ? [p.a, p.b] : [[0, foot, base], [0, foot - 100, base + 100]];
        lines.push(`{ 0x${id.toUpperCase()}, kPanelOn, ${p.layers === '2' ? 2 : p.layers === '12' ? 3 : 1}, ${a}, ${an}, 0, ${p.round ? kColumn + p.round : p.bow ?? 0}, { ${[from[0] + dx, from[1] + dy, from[2], to[0] + dx, to[1] + dy, to[2]].map(number).join(', ')} } },`);
    }
    for (const f of file.faces ?? []) {
        if (f.corners?.length !== 4 || f.corners.flat().some(v => !Number.isFinite(v))) throw new Error(`room ${id}, face ${f.id}: it needs four corners [x, row, height]`);
        if (f.moved && (f.paint || f.takes)) throw new Error(`room ${id}, face ${f.id}: moved is for a face without paint, and it takes nothing`);
        const how = +({ 1: 1, 2: 2, 12: 3 })[f.layers ?? '12']! + (f.fit === 'stretch' ? 4 : f.fit === 'straight' ? 8 : 0) + (f.casts ? { bars: 16, solid: 32, air: 64 }[f.casts] : 0) + (f.takes ? 128 : 0) + (f.air ? 1024 : 0) + (f.day || f.black ? 2048 : 0) + (f.dim || f.black ? 8192 : 0) + (f.part ? { bone: 16384, decoration: 32768, widget: 49152 }[f.part] : 0) + (f.blades ? 65536 : 0) + (magical(f) ? 131072 : 0);
        faces.push(`{ 0x${id.toUpperCase()}, ${how}, { ${f.corners.map(c => `{ ${c.map(Math.round).join(', ')} }`).join(', ')} }, { ${(f.paint ?? [...(f.moved ?? [0, 0]), 0, 0]).map(Math.round).join(', ')} }${f.air ? `, { ${[0, 1, 2, 3, 4].flatMap(k => f.air![k] ?? f.air![0]).join(', ')} }` : f.when ? NO_AIR : ''}${held(f.when)} },`);
    }
    if (bare.size) console.log(`room ${id}: ${bare.size} stones of a hidden bridge have no face, so they do not glow: ${[...bare].slice(0, 4).join(' ')} (cells)`);
    for (const { layers, poly, when } of file.gone ?? []) if (poly)
        faces.push(`{ 0x${id.toUpperCase()}, ${256 + { 1: 1, 2: 2, 12: 3 }[layers]}, { ${poly.map(([x, y]) => `{ ${x}, ${y}, 0 }`).join(', ')} }, { 0, 0, 0, 0 }${when ? NO_AIR + held(when) : ''} },`);
    for (const { layers, at, hole, part, when } of file.gone ?? []) if (at) for (const [x, y, w, h] of [at])
        faces.push(`{ 0x${id.toUpperCase()}, ${256 + (hole ? 4096 : 0) + (part === 'bone' ? 16384 : 0) + { 1: 1, 2: 2, 12: 3 }[layers]}, { { ${x}, ${y}, 0 }, { ${x + w}, ${y}, 0 }, { ${x + w}, ${y + h}, 0 }, { ${x}, ${y + h}, 0 } }, { ${x}, ${y}, ${w}, ${h} }${when ? NO_AIR + held(when) : ''} },`);
    for (const { at: [x, y, w, h], h: z } of file.hollow ?? [])
        faces.push(`{ 0x${id.toUpperCase()}, 512, { { ${x}, ${y}, ${z} }, { ${x + w}, ${y}, ${z} }, { ${x + w}, ${y + h}, ${z} }, { ${x}, ${y + h}, ${z} } }, { 0, 0, 1, 1 } },`);
    if (!existsSync(join(OUT, id, 'things.json'))) return;
    const r = loadRoom(decoder, parseInt(id, 16)), things = JSON.parse(readFileSync(join(OUT, id, 'things.json'), 'utf8')) as ThingsFile, m = buildModel(r, things, file);
    shades(r, m, things.things);
    for (const p of m.placed) {
        const t = p.thing;
        if (!p.mask.length || t.faces || !['card', 'box', 'round', 'hang'].includes(t.form ?? '')) continue;
        const top = p.mask.reduce((low, i) => Math.min(low, i / r.w | 0), r.h);
        /* Leaves on BG2 fill their outline whatever the tiles are (layers 6 in soe_maps3d_tiles.c): what `not` leaves out is cut away here. */
        const outlines = t.layers === '2' && t.class === 'canopy' && t.not && t.at ? without(t.at, t.not).map(corners) : [t.poly ?? corners(t.at!)];
        for (const outline of outlines) {
            const [a, an] = put(outline.map(([x, y]) => [x + p.dx, y + p.dy]));
            lines.push(`{ 0x${id.toUpperCase()}, kThingOn, ${(t.layers === '1' ? 1 : t.layers === '2' ? 2 : 3) + (t.class === 'canopy' ? 4 : t.class === 'sprite' ? 16 : 0)}, ${a}, ${an}, 0, 0, { ${(t.form === 'hang' ? [p.base + (t.up ?? 44), 0, 1] : [p.base, p.foot, Math.max(1, p.foot - top - (t.form === 'box' ? t.deep ?? 0 : 0))]).map(number).join(', ')} } },`);
        }
    }
}
/* How many rows the paint of these faces needs: the sum of Pack in src/soe_maps3d_faces.c. */
function tallness(own: string[]): number {
    const all = own.flatMap(l => {
        const [, how, ...n] = l.match(/-?\w+/g)!.map(Number), at = [0, 3, 6, 9].map(k => [n[k], n[k + 1] - n[k + 2]]), [px, py, pw, ph, ...air] = n.slice(12), xs = at.map(p => p[0]), ys = at.map(p => p[1]);
        const box = pw ? [px, py, pw, ph] : [Math.min(...xs) + px, Math.min(...ys) + py, Math.max(...xs) - Math.min(...xs), Math.max(...ys) - Math.min(...ys)];
        return how & (768 | 65536) || box[2] <= 0 || box[3] <= 0 || box[2] > 512 ? [] : [[...box, [how & 1027, ...air].join()] as [number, number, number, number, string]];
    }).sort((a, b) => b[3] - a[3]);
    let rows = 0, shelf = 0, across = 0;
    all.forEach(([x, y, w, h, on], i) => {
        for (let k = 0; k < i; k++) { const o = all[k]; if (o[4] === on && x >= o[0] && y >= o[1] && x + w <= o[0] + o[2] && y + h <= o[1] + o[3]) return; }
        if (across + w > 512) rows += shelf, shelf = across = 0;
        across += w, shelf = Math.max(shelf, h);
    });
    return rows + shelf;
}
/* The program keeps no more (kMaxPanels in src/soe_maps3d_panel.c, the others in src/soe_maps3d_faces.c), and what is over the limit would lie on the ground without a word. */
const kMaxPanels = 1024, kMaxFaces = 12288, kMaxBars = 64, pieces = new Map<string, number>();
for (const l of lines) if (/ k(Panel|Plane|Thing)On,/.test(l)) pieces.set(l.slice(2, 6), (pieces.get(l.slice(2, 6)) ?? 0) + 1);
for (const [room, count] of pieces) if (count > kMaxPanels) throw new Error(`room ${room}: ${count} planes and panels, the program keeps ${kMaxPanels}`);
for (const room of new Set(faces.map(l => l.slice(2, 6)))) {
    const own = faces.filter(l => l.startsWith(`{ ${room},`)), bars = own.filter(l => +l.split(', ')[1] & 16).length;
    if (own.length > kMaxFaces || bars > kMaxBars) throw new Error(`room ${room}: ${own.length} faces, ${bars} of them with bars; the program keeps ${kMaxFaces} and ${kMaxBars}`);
    const tall = tallness(own);
    if (tall > 4096) throw new Error(`room ${room}: the paint of its faces is ${tall} rows high, the program keeps 4096 (kMaxTall)`);
    if (tall > 1024) console.log(`room ${room}: the paint of its ${own.length} faces takes ${tall} of 4096 rows`);
}
const rows: string[] = [];
for (let i = 0; i < points.length; i += 24) rows.push(points.slice(i, i + 24).join(', ') + ',');
writeFileSync(TARGET, `/* Generated by tools/renderer/rooms/shapes.mts from ${rooms} rooms (docs/3d/shape-language.md); do not edit. */
static const int16_t kPoints[] = {
${rows.join('\n') || '0,'}
};
/* room, kind, layers, outline (first point, points), foot line (first, points), numbers */
static const Described kDescribed[] = {
${lines.join('\n') || '{ 0 },'}
};
/* room, a cell of BG2 with a painted shadow, a cell with the same floor and none; cell + 0x8000: ground hidden behind a wall, and what it is; clean + 0x8000: only where a face takes a dot away */
static const Clean kClean[] = {
${clean.join('\n') || '{ 0 },'}
};
/* rooms whose drawing is dark all over and that have a sun (or a moon) all the same */
static const uint8_t kSunny[] = { ${sunny.join(', ') || '0xFF'} };
/* rooms of the general rules, of which only some rock is described */
static const uint8_t kPartly[] = { ${partly.join(', ') || '0xFF'} };
/* the pieces of 3D models: room, how, corners (x, ground row, height), paint (soe_maps3d_faces.h) */
static const M3dFaceSaid kFaces[] = {
${faces.join('\n') || '{ 0 },'}
};
`);
console.log(`${TARGET}: ${lines.length} shapes, ${points.length / 2} points, ${rooms} rooms; ${faces.length} faces; ${clean.length} cells of painted shadow, ${unmatched} without a clean twin`);
