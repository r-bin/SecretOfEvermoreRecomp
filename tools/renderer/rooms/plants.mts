// plants.mts: what grows and lies about, read off its paint. The general rules give every tile a height of its own, so a thicket of 5 by 4 tiles hung in 20 shreds and a
// weed stood in two halves. Here a cluster of dots of one palette is one thing: an upright card, or a thicket with a front and a top. For a room's gen.mts (docs/renderer/faces.md).
import type { Decoder } from '../decoder.mts';
import type { Room } from './room.mts';
import type { Panel, Point, Shape } from './shape.mts';

export type Cluster = { palette: number; x: number; y: number; w: number; h: number; dots: number[] };

/** The clusters of dots on BG1 in one of `palettes`, by the tiles' palette; dots up to `gap` apart belong together. */
export function clusters(decoder: Decoder, r: Room, palettes: number[], gap = 2): Cluster[] {
    const { maps, rom } = decoder as any, words = maps.applyObjectStates(rom, maps.decodeRoom(rom, r.id), {}).layer1VramWords, seen = new Uint8Array(r.w * r.h), out: Cluster[] = [];
    const palette = (i: number): number => r.bg1.data[i * 4 + 3] ? words[(i / r.w | 0) >> 4]?.[i % r.w >> 4] >> 10 & 7 : -1;
    for (let from = 0; from < r.w * r.h; from++) {
        const p = palette(from);
        if (seen[from] || !palettes.includes(p)) continue;
        const dots = [from];
        let x0 = r.w, y0 = r.h, x1 = 0, y1 = 0;
        seen[from] = 1;
        for (let k = 0; k < dots.length; k++) {
            const x = dots[k] % r.w, y = dots[k] / r.w | 0;
            x0 = Math.min(x0, x), x1 = Math.max(x1, x), y0 = Math.min(y0, y), y1 = Math.max(y1, y);
            for (let v = Math.max(0, y - gap); v <= Math.min(r.h - 1, y + gap); v++) for (let u = Math.max(0, x - gap); u <= Math.min(r.w - 1, x + gap); u++) {
                const i = v * r.w + u;
                if (!seen[i] && palette(i) === p) seen[i] = 1, dots.push(i);
            }
        }
        out.push({ palette: p, x: x0, y: y0, w: x1 - x0 + 1, h: y1 - y0 + 1, dots });
    }
    return out;
}

/** One upright card on its lowest row. */
export const card = (id: string, c: Cluster, base: number, bow = 0): Panel => ({ id, layers: '1', at: [c.x, c.y, c.w, c.h], foot: c.y + c.h, base, ...(bow ? { bow } : {}) });

/** Under a card its tiles say nothing more: the table's height of a plant would stay there as a block without a picture, and darken the ground in squares. */
export function bare(id: string, c: Cluster, r: Room, h: number): Shape[] {
    const cells = new Set(c.dots.map(i => ((i / r.w | 0) >> 4) * 4096 + (i % r.w >> 4)));
    return [...cells].sort((a, b) => a - b).map(k => ({ id: `${id}-${k >> 12}-${k & 4095}`, kind: 'floor', layers: '1', at: [(k & 4095) * 16, (k >> 12) * 16, 16, 16], h }));
}

/** A thicket: an upright front `tall` dots high and a top behind it that rises a little, joined at one edge, so no ground shows between them. On the net of 4 dots its twigs, a dot thin
 *  with ground between them, tore into shreds; as one card for each row of tiles it had gaps. Columns of tiles that end in the same row are one piece. */
export function thicket(id: string, c: Cluster, r: Room, base: number, tall = 14, rise = 0.12): Panel[] {
    const low = new Map<number, number>(), out: Panel[] = [], columns: { x: number; top: number; end: number }[] = [];       // low: per cell its lowest row of dots
    for (const i of c.dots) { const y = i / r.w | 0, cell = (y >> 4) * 4096 + (i % r.w >> 4); low.set(cell, Math.max(low.get(cell) ?? 0, y + 1)); }
    for (const cell of low.keys()) {
        if (low.has(cell + 4096)) continue;
        let top = cell;
        while (low.has(top - 4096)) top -= 4096;
        columns.push({ x: cell & 4095, top: top >> 12, end: cell >> 12 });
    }
    columns.sort((a, b) => a.end - b.end || a.x - b.x);
    for (let k = 0, from = 0; k < columns.length; k++) {
        if (columns[k + 1]?.end === columns[k].end && columns[k + 1].x === columns[k].x + 1) continue;
        const run = columns.slice(from, k + 1), x0 = run[0].x * 16, x1 = columns[k].x * 16 + 16, foot = Math.max(...run.map(e => low.get(e.end * 4096 + e.x)!)), edge = foot - tall;
        out.push({ id: `${id}-${run[0].end}-${run[0].x}-front`, layers: '1', poly: [[x0, edge], [x1, edge], [x1, foot], [x0, foot]], foot, base });
        const outline = run.flatMap(e => [[e.x * 16, Math.min(e.top * 16, edge)], [e.x * 16 + 16, Math.min(e.top * 16, edge)]] as Point[]);
        if (outline.some(p => p[1] < edge)) out.push({ id: `${id}-${run[0].end}-${run[0].x}-top`, layers: '1', poly: [...outline, [x1, edge], [x0, edge]], a: [0, edge, base + tall], b: [0, edge - 100, base + tall + 100 * rise] });
        from = k + 1;
    }
    return out;
}
