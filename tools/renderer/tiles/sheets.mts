// Pictures to describe graphics from: pieces of rooms large enough that one sees what a tile belongs to, with a code on every graphic that still has no words. As few pieces as show each of them
// once. They hold the game's art and stay in out/.
import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import type { Decoder } from '../decoder.mts';
import { CELL, type Fact, type Scene } from './facts.mts';

export const WIDE = 14, HIGH = 11, NEAR_WIDE = 7, NEAR_HIGH = 5;
const ZOOM = 3, STEP = 3;
/** A piece of a room and the graphics it is there for. */
export type Piece = { scene: Scene; x: number; y: number; wide: number; high: number; tiles: string[] };

/** The fewest pieces, more or less: always the one that shows most of what is missing. Where a graphic is seen counts, else that it is there at all. What only one piece would show gets a small one. */
export function pieces(scenes: Scene[], want: Set<string>, seen: (s: Scene, c: number, layer: 0 | 1) => number): Piece[] {
    const out: Piece[] = [], left = new Set(want);
    for (const least of [40, 0]) {
        const spots: { scene: Scene; x: number; y: number; has: string[]; n: number }[] = [], by = new Map<string, number[]>(), before = new Set(left), later = new Set(left);
        for (const s of scenes) if (!s.state) for (const l of s.tile) for (const t of l) later.delete(t);
        for (const scene of scenes) {
            // A later state of a room is looked at only for what no room starts with.
            const look = scene.state ? later : before;
            if (!scene.tile.some(l => l.some(t => look.has(t)))) continue;
            const seenHere = scene.tile.map((l, n) => l.map((t, c) => look.has(t) && seen(scene, c, n as 0 | 1) >= least ? t : null));
            const wide = Math.min(WIDE, scene.cw), high = Math.min(HIGH, scene.ch), done = new Set<number>();
            for (let v = 0; v < scene.ch - high + STEP; v += STEP) for (let u = 0; u < scene.cw - wide + STEP; u += STEP) {
                const x = Math.min(u, scene.cw - wide), y = Math.min(v, scene.ch - high), has = new Set<string>();
                if (done.has(y * scene.cw + x)) continue;
                done.add(y * scene.cw + x);
                for (let j = y; j < y + high; j++) for (let i = x; i < x + wide; i++) for (const l of seenHere) { const t = l[j * scene.cw + i]; if (t) has.add(t); }
                if (!has.size) continue;
                for (const t of has) { const l = by.get(t) ?? []; if (!l.length) by.set(t, l); l.push(spots.length); }
                spots.push({ scene, x, y, has: [...has], n: has.size });
            }
        }
        for (;;) {
            let best = -1;
            for (let i = 0; i < spots.length; i++) if (spots[i].n && (best < 0 || spots[i].n > spots[best].n)) best = i;
            if (best < 0) break;
            const { scene, x, y, has } = spots[best], tiles = has.filter(t => left.has(t));
            for (const t of tiles) { left.delete(t); for (const k of by.get(t)!) spots[k].n--; }
            out.push(tiles.length > 5 ? { scene, x, y, wide: Math.min(WIDE, scene.cw), high: Math.min(HIGH, scene.ch), tiles } : closer(scene, x, y, tiles));
        }
    }
    return out;
}

/** The few graphics of a piece from nearby: a quarter of a sheet, if they lie that close together. */
function closer(scene: Scene, x: number, y: number, tiles: string[]): Piece {
    const wide = Math.min(WIDE, scene.cw), high = Math.min(HIGH, scene.ch), at = tiles.map(t => { for (let j = y; j < y + high; j++) for (let i = x; i < x + wide; i++) if (scene.tile[0][j * scene.cw + i] === t || scene.tile[1][j * scene.cw + i] === t) return [i, j]; return [x, y]; });
    const x0 = Math.min(...at.map(a => a[0])), x1 = Math.max(...at.map(a => a[0])), y0 = Math.min(...at.map(a => a[1])), y1 = Math.max(...at.map(a => a[1])), w = Math.min(NEAR_WIDE, scene.cw), h = Math.min(NEAR_HIGH, scene.ch);
    if (x1 - x0 >= w || y1 - y0 >= h) return { scene, x, y, wide, high, tiles };
    const mid = (a: number, b: number, size: number, most: number): number => Math.max(0, Math.min(most - size, Math.round((a + b + 1 - size) / 2)));
    return { scene, x: mid(x0, x1, w, scene.cw), y: mid(y0, y1, h, scene.ch), wide: w, high: h, tiles };
}

export type Pic = { width: number; height: number; data: Uint8Array };
type Rgba = [number, number, number, number];
/** Four views of a piece: as the game shows it; the front layer over a dimmed back, and the back layer alone, each with its codes; where one walks (green), the plane where it is not the room's
 *  usual one, S where it climbs. */
export function draw(decoder: Decoder, piece: Piece, code: (tile: string) => string | undefined): Pic {
    const { maps, rom } = decoder, s = piece.scene, { wide: w, high: h } = piece, usual = commonest(s.way.map(v => maps.tilePlane(v) as number)), px = w * CELL * ZOOM, py = h * CELL * ZOOM, W = px * 2 + 6, H = py * 2 + 6, out = new Uint8Array(W * H * 4);
    for (let i = 0; i < W * H; i++) out.set([255, 255, 255, 255], i * 4);
    const cut = (words: number[][]): number[][] => words.slice(piece.y, piece.y + h).map(r => r.slice(piece.x, piece.x + w)), room = { ...s.data, header: { ...s.data.header, widthTiles: w, heightTiles: h }, layer1VramWords: cut(s.data.layer1VramWords), layer2VramWords: cut(s.data.layer2VramWords), collisionWords: cut(s.data.collisionWords) };
    const bg1: Pic = maps.renderVramLayer(rom, room, room.layer1VramWords), bg2: Pic = maps.renderVramLayer(rom, room, room.layer2VramWords), all: Pic = maps.compositeLayers(room, bg1, bg2);
    const VOID: Rgba = [38, 20, 52, 255], masks = Array.from({ length: w * h }, (_, n): Uint8Array => { const v = s.way[(piece.y + Math.floor(n / w)) * s.cw + piece.x + n % w]; return maps.geometryMask(maps.passability(v, maps.tilePlane(v))); });
    // The two views with codes are for reading a drawing, not for its mood: leaves by night are lifted until one sees them.
    const lift = [bg1, bg2].map(p => { let sum = 0, n = 0; for (let i = 0; i < p.data.length; i += 4) if (p.data[i + 3]) sum += p.data[i] + p.data[i + 1] + p.data[i + 2], n += 3; return n ? Math.min(1, Math.max(0.45, Math.log(110 / 255) / Math.log(Math.max(1, sum / n) / 255))) : 1; }), bright = (c: Rgba, by: number): Rgba => [255 * (c[0] / 255) ** by, 255 * (c[1] / 255) ** by, 255 * (c[2] / 255) ** by, c[3]];
    const colour = (view: number, x: number, y: number): Rgba => {
        const i = (y * all.width + x) * 4, at = (p: Pic): Rgba => [p.data[i], p.data[i + 1], p.data[i + 2], p.data[i + 3]], dim = (c: Rgba, k: number): Rgba => [c[0] * k, c[1] * k, c[2] * k, 255];
        if (view === 0) return at(all);
        if (view === 1) return at(bg1)[3] ? bright(at(bg1), lift[0]) : at(bg2)[3] ? dim(at(bg2), 0.3) : VOID;
        if (view === 2) return at(bg2)[3] ? bright(at(bg2), lift[1]) : VOID;
        const shut = masks[(y >> 4) * w + (x >> 4)][(y & 15) * CELL + (x & 15)], p = dim(at(all), 0.55);
        return [p[0] + (shut ? 90 : 0), p[1] + (shut ? 0 : 80), p[2], 255];
    };
    for (let view = 0; view < 4; view++) {
        const ox = (view & 1) * (px + 6), oy = (view >> 1) * (py + 6);
        for (let y = 0; y < h * CELL; y++) for (let x = 0; x < w * CELL; x++) {
            const c = colour(view, x, y).map(v => Math.min(255, v)), line = c.map((v, k) => k < 3 ? v * 0.6 + 60 : v);
            for (let j = 0; j < ZOOM; j++) for (let i = 0; i < ZOOM; i++) out.set(view && ((x % CELL === 0 && !i) || (y % CELL === 0 && !j)) ? line : c, ((oy + y * ZOOM + j) * W + ox + x * ZOOM + i) * 4);
        }
        if (!view) continue;
        for (let cy = 0; cy < h; cy++) for (let cx = 0; cx < w; cx++) {
            const c = (piece.y + cy) * s.cw + piece.x + cx, way = s.way[c], climbs = maps.stairsNibble(way) as number;
            const says = view < 3 ? code(s.tile[view - 1][c]) : [maps.tilePlane(way) !== usual ? `P${maps.tilePlane(way)}` : '', climbs ? `S${climbs}` : ''].filter(Boolean).join(' ');
            if (says && (view === 3 || piece.tiles.includes(s.tile[view - 1][c]))) text(maps, out, W, ox + cx * CELL * ZOOM + 3, oy + cy * CELL * ZOOM + 3, says, view === 3 ? [255, 255, 160, 255] : [255, 255, 255, 255]);
        }
    }
    return { width: W, height: H, data: out };
}
const commonest = (l: number[]): number => { const n = new Map<number, number>(); for (const v of l) n.set(v, (n.get(v) ?? 0) + 1); return [...n].sort((a, b) => b[1] - a[1])[0][0]; };

/** Pictures under each other, two in a row where they are small. */
export function under(all: Pic[]): Pic {
    const gap = 14, half = all.every(p => p.width < 800), w = half && all.length > 1 ? all[0].width * 2 + gap : Math.max(...all.map(p => p.width)), rows = half ? all.reduce<Pic[][]>((l, p, i) => (i % 2 ? l.at(-1)!.push(p) : l.push([p]), l), []) : all.map(p => [p]);
    const h = rows.reduce((n, r) => n + Math.max(...r.map(p => p.height)) + gap, -gap), data = new Uint8Array(w * h * 4);
    for (let i = 0; i < w * h; i++) data.set([40, 90, 200, 255], i * 4);
    let y = 0;
    for (const r of rows) {
        r.forEach((p, k) => { for (let j = 0; j < p.height; j++) data.set(p.data.subarray(j * p.width * 4, (j + 1) * p.width * 4), ((y + j) * w + k * (all[0].width + gap)) * 4); });
        y += Math.max(...r.map(p => p.height)) + gap;
    }
    return { width: w, height: h, data };
}

/** Letters of 3x5 dots, twice as large, on black. */
function text(maps: any, out: Uint8Array, wide: number, x: number, y: number, says: string, colour: Rgba): void {
    const w = says.length * 4 + 1, h = 7, small = new Uint8Array(w * h * 4);
    maps.drawString3x5(small, w, 1, 1, says, colour, null);
    for (let j = 0; j < h * 2; j++) for (let i = 0; i < w * 2; i++) {
        const from = ((j >> 1) * w + (i >> 1)) * 4, to = ((y + j) * wide + x + i) * 4;
        if (to + 3 < out.length) out.set(small[from + 3] ? small.subarray(from, from + 4) : [0, 0, 0, 255], to);
    }
}

/** How many dots of a graphic one sees at a place. */
export function seenAt(dots: Map<string, Uint8Array>): (s: Scene, c: number, layer: 0 | 1) => number {
    const known = new Map<string, number>();
    return (s, c, l) => {
        const a = s.tile[0][c], b = s.tile[1][c], f = s.word[0][c] >> 14 & 3, g = s.word[1][c] >> 14 & 3, key = `${l}${a}${f}${b}${g}`;
        let n = known.get(key);
        if (n === undefined) {
            const at = (d: Uint8Array, how: number, i: number): number => d[(how & 2 ? 15 - (i >> 4) : i >> 4) * 16 + (how & 1 ? 15 - (i & 15) : i & 15)], one = dots.get(a)!, two = dots.get(b)!;
            n = 0;
            for (let i = 0; i < 256; i++) n += +(l ? !at(one, f, i) && !!at(two, g, i) : !!at(one, f, i));
            known.set(key, n);
        }
        return n;
    };
}

/** Packages to describe: pieces by biome and room, cut between rooms so that each has about `size` graphics and `most` pictures. A sheet is one large piece, or four small ones. */
export function packages(list: Piece[], biome: (room: number) => string, size = 330, most = 20): { name: string; sheets: Piece[][] }[] {
    const order = [...list].sort((a, b) => biome(a.scene.room).localeCompare(biome(b.scene.room)) || a.scene.room - b.scene.room || a.scene.state - b.scene.state || a.y - b.y || a.x - b.x), out: { name: string; sheets: Piece[][] }[] = [];
    const large = (p: Piece): boolean => p.wide > NEAR_WIDE, cost = (l: Piece[]): number => l.filter(large).length + Math.ceil(l.filter(p => !large(p)).length / 4), weigh = (l: Piece[]): number => Math.max(l.reduce((n, p) => n + p.tiles.length, 0) / size, cost(l) / most);
    const rooms: Piece[][] = [];
    for (const p of order) if (rooms.at(-1)?.[0].scene.room === p.scene.room) rooms.at(-1)!.push(p); else rooms.push([p]);
    let part: Piece[] = [];
    const close = (): void => {
        const kind = biome(part[0].scene.room), small = part.filter(p => !large(p)), n = out.filter(o => o.name.startsWith(kind)).length;
        if (part.length) out.push({ name: `${kind}-${n + 1}`, sheets: [...part.filter(large).map(p => [p]), ...Array.from({ length: Math.ceil(small.length / 4) }, (_, i) => small.slice(i * 4, i * 4 + 4))] });
        part = [];
    };
    for (const room of rooms) {
        if (part.length && weigh([...part, ...room]) > 1.15 && weigh(part) > 0.5) close();
        part.push(...room);
    }
    if (part.length) close();
    return out;
}

/** What a room's folder says of it and of the things in a piece of it (docs/3d/rooms/). */
export function told(repo: string, p: Piece): string {
    let r: any;
    try { r = JSON.parse(readFileSync(join(repo, 'docs/3d/rooms', p.scene.room.toString(16).padStart(2, '0'), 'room.json'), 'utf8')); } catch { return ''; }
    const box = [p.x * CELL, p.y * CELL, p.wide * CELL, p.high * CELL], here = (r.widgets ?? []).filter((w: any) => !w.at || [w.at].flat(1).length && (Array.isArray(w.at[0]) ? w.at : [w.at]).some((a: number[]) => a[0] < box[0] + box[2] && a[0] + (a[2] ?? 16) > box[0] && a[1] < box[1] + box[3] && a[1] + (a[3] ?? 16) > box[1])).map((w: any) => w.what);
    return `${r.says} (${r.biome}${r.tags?.length ? ': ' + r.tags.join(', ') : ''})${here.length ? `. Things: ${[...new Set(here)].join(', ')}` : ''}`;
}
export type { Fact };
