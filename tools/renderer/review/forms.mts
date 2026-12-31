// The same drawing is the same thing: a pipe is round and a column stands in every room that uses it. This measures how each 16x16 cell of a room stands in the 3D maps
// mod, by the hash of its graphic, and compares it with all the other places of that graphic (docs/3d/reviewing.md, *A drawing has one form*).
import type { Body, Texture } from './body.mts';
import { asDrawn, ofBlades, ofForm, patches, type Finding, type Rect } from './checks.mts';
import { drawn, paint } from './see.mts';

/** How a cell stands: the shares of its dots that lie level, stand upright, slope between the two, and turn sideways (a round thing does; a flat one does not). */
export type Form = [number, number, number, number];
export type Cell = { x: number; y: number; layer: 0 | 1; tile: string; form: Form };
const CELL = 16;
export const EMPTY = 0xA7B537C5;       // the hash of 256 empty dots
const THINGS = new Set([2, 3]);        // sheets of what BG1 had taken out of it: huts, things (body.mts, SHEET)

/** The cells of a room whose own drawing one sees (BG1 where it draws something, else BG2), with the form each has: of its own dots only. A statue taken out of BG1 stands before the floor BG2 draws
 *  behind it, and between the spikes of a fence one sees the floor beyond. */
export function formsOf(b: Body): Cell[] {
    const { s, low } = asDrawn(b), w = b.w, pipes = ofForm(b), blades = ofBlades(b), seen = paint(b, drawn, s), out: Cell[] = [], blank = blanks(b), plain = new Map<number, boolean>();
    for (let cy = 0; cy < b.cells.h; cy++) for (let cx = 0; cx < b.cells.w; cx++) {
        const c = cy * b.cells.w + cx, layer = b.drifts || blank.has(b.cells.hash[0][c]) ? 1 : 0, tile = b.cells.hash[layer][c];
        if (layer && blank.has(tile)) continue;
        // A cell of one or two colours is no drawing: black, sand, water. It lies on the floor here and closes a wall there.
        let few = plain.get(tile);
        if (few === undefined) {
            const tex = b.textures[layer ? 0 : 1], colours = new Set<number>();
            for (let j = 0; j < CELL; j++) for (let i = 0; i < CELL; i++) colours.add(tex.dots[(cy * CELL + j - tex.y) * tex.w + cx * CELL + i - tex.x] & 0xFFFFFF);
            plain.set(tile, few = colours.size < 5);
        }
        if (few) continue;
        const alone = layer === 1 && (b.cells.hash[0][c] === EMPTY || !b.cells.hash[0][c]), sheet = b.textures[1 - layer];      // alone: nothing before it, whatever stands here has its paint
        let n = 0, level = 0, upright = 0, slope = 0, turned = 0;
        for (let y = cy * CELL + 1; y < cy * CELL + CELL && y < b.h; y++) for (let x = cx * CELL + 1; x < cx * CELL + CELL && x < w; x++) {
            const i = y * w + x;
            if (s.tri[i] < 0 || s.tri[i - w] < 0 || s.tri[i - 1] < 0) continue;
            if (blades(s.tri[i])) continue;              // they stand on it
            if (layer && pipes(s.tri[i])) continue;      // a pipe hangs before this ground: its form, not the ground's
            if (layer ? !alone && b.meshOf[s.tri[i]] && (THINGS.has(b.meshOf[s.tri[i]]) || !near(sheet, x, y, seen[i])) : !b.meshOf[s.tri[i]] && !dot(sheet, x, y)) continue;
            const up = low[i - w] - low[i], side = Math.abs(low[i] - low[i - 1]);
            if (up < -0.2 || up > 1.6 || side > 3) continue;        // an edge between two things
            n++;
            if (up < 0.15) level++; else if (up > 0.85) upright++; else slope++;
            if (side > 0.15) turned++;
        }
        if (n >= 100) out.push({ x: cx * CELL, y: cy * CELL, layer, tile: tile.toString(16).padStart(8, '0'), form: [level / n, upright / n, slope / n, turned / n].map(v => Math.round(v * 100) / 100) as Form });
    }
    return out;
}

const dot = (t: Texture, x: number, y: number): number => x < t.x || y < t.y || x >= t.x + t.w || y >= t.y + t.h ? 0 : t.dots[(y - t.y) * t.w + x - t.x];
/** Is that this sheet's paint? A piece of its own (a wall's side, a thing) has it a dot or two away. */
function near(t: Texture, x: number, y: number, colour: number): boolean {
    for (let j = -2; j <= 2; j++) for (let i = -2; i <= 2; i++) if (!((dot(t, x + i, y + j) ^ colour) & 0xFFFFFF)) return true;
    return false;
}

/** The graphics that draw nothing: BG1's most frequent one where the cover has no dots. */
function blanks(b: Body): Set<number> {
    const many = new Map<number, number>();
    for (const t of b.cells.hash[0]) many.set(t, (many.get(t) ?? 0) + 1);
    const tex = b.textures[1], out = new Set<number>([0]);
    for (const [t, n] of many) {
        if (n < 4) continue;
        let empty = true;
        for (let c = 0; c < b.cells.hash[0].length && empty; c++) {
            if (b.cells.hash[0][c] !== t) continue;
            const x = c % b.cells.w * CELL - tex.x, y = Math.floor(c / b.cells.w) * CELL - tex.y;
            for (let j = 0; j < CELL && empty; j += 3) for (let i = 0; i < CELL; i += 3) if (tex.dots[(y + j) * tex.w + x + i]) { empty = false; break; }
        }
        if (empty) out.add(t);
    }
    return out;
}

/** Zero for alike, two for opposite. What turns sideways counts half: a wall's end has some of it. */
export const apart = (a: Form, b: Form): number => Math.abs(a[0] - b[0]) + Math.abs(a[1] - b[1]) + Math.abs(a[2] - b[2]) + Math.abs(a[3] - b[3]) / 2;
/** In words. */
export function word(f: Form): string {
    const kind = f[0] >= 0.7 ? 'lies level' : f[1] >= 0.7 ? 'stands upright' : f[2] >= 0.6 ? 'slopes' : f[0] >= 0.25 && f[1] >= 0.25 ? 'is a box, part level, part upright' : 'is bent';
    return f[3] >= 0.4 ? `${kind} and turns sideways` : kind;
}

export type Usual = { form: Form; places: number; of: number; rooms: string[] };
/** The form most places of a graphic have. Only what is known from enough places and shared by most of them. Each room has one vote, however often it repeats a drawing. */
export function usual(all: Record<string, Cell[]>, least = 4): Map<string, Usual> {
    const by = new Map<string, { room: string; form: Form }[]>(), out = new Map<string, Usual>();
    for (const [room, cells] of Object.entries(all)) for (const c of cells) { const l = by.get(c.tile) ?? []; if (!l.length) by.set(c.tile, l); l.push({ room, form: c.form }); }
    for (const [tile, l] of by) {
        if (l.length < least) continue;
        const kinds = new Map<string, { n: number; form: Form }>();
        for (const p of l) { const k = p.form.map(v => Math.round(v * 4)).join(), e = kinds.get(k); if (e) e.n++; else kinds.set(k, { n: 1, form: p.form }); }
        const heads = [...kinds.values()].sort((a, b) => b.n - a.n).slice(0, 6).map(k => ({ form: k.form, near: l.filter(p => apart(p.form, k.form) <= 0.6) })), best = heads.reduce((a, b) => b.near.length > a.near.length ? b : a);
        const votes = [...new Set(l.map(p => p.room))].map(r => best.near.filter(p => p.room === r).length / l.filter(p => p.room === r).length), agree = votes.reduce((n, v) => n + v, 0) / votes.length;
        if (best.near.length < l.length * 0.6 || agree < 0.7) continue;
        out.set(tile, { form: [0, 1, 2, 3].map(k => best.near.reduce((n, p) => n + p.form[k], 0) / best.near.length) as Form, places: best.near.length, of: l.length, rooms: [...new Set(best.near.map(p => p.room))].sort() });
    }
    return out;
}

/** A name for some graphics, and what such a thing looks like everywhere. The table is `forms.json`; `review.mts is` adds to it. */
/** `bed`: of a half pipe's drawings those of its middle, along which it runs; the others are its flanges; `lip`: its rounded end, seen from the south. `corners`: a basin's northern and southern ones. */
export type Named = { name: string; is: Kind; says: string; tiles: string[]; bed?: string[]; lip?: string[]; corners?: [string[], string[]] };
export type Kind = 'level' | 'upright' | 'round' | 'trough' | 'slope' | 'box';
export const kinds: Record<Kind, (f: Form) => boolean> = { level: f => f[0] >= 0.6, upright: f => f[1] >= 0.5 && f[3] < 0.5, round: f => f[3] + f[2] >= 0.45, trough: f => f[3] + f[2] + f[1] >= 0.2, slope: f => f[2] >= 0.5, box: f => f[0] + f[1] >= 0.7 };

/** What the mod itself has to know of the names: src/soe_maps3d_forms.inc, sorted, for the forms it makes in every room (src/soe_maps3d_gutter.c). */
const list = (name: string, tiles: string[]): string => `static const uint32_t ${name}[] = {
${[...new Set(tiles)].sort().map(t => `0x${t.toUpperCase()},`).reduce((l, t, i) => l + (i % 12 ? ' ' : i ? '\n    ' : '    ') + t, '')}
};
`;
export const table = (named: Named[]): string => {
    const pipes = named.filter(n => n.is === 'trough');
    return `/* Written by tools/renderer/review.mts from tools/renderer/review/forms.json: drawings that are one thing in every room, by the hash of their dots. */
/* Half pipes, and those of them that are their bed. */
${list('kTroughs', pipes.flatMap(n => n.tiles))}${list('kBeds', pipes.flatMap(n => n.bed ?? []))}/* Its rounded end, seen from the south. */
${list('kLips', pipes.flatMap(n => n.lip ?? []))}/* Two of them screwed together. */
${list('kTubes', named.filter(n => n.name === 'whole pipe').flatMap(n => n.tiles))}/* The corners of a basin they run into: northern, southern. */
${list('kBasinNorth', named.flatMap(n => n.corners?.[0] ?? []))}${list('kBasinSouth', named.flatMap(n => n.corners?.[1] ?? []))}`;
};

/** Cells of a room that do not have the form their drawing has elsewhere, or the one its name asks for. */
export function odd(b: { cells: { w: number; h: number } }, cells: Cell[], use: Map<string, Usual>, named: Named[]): Finding[] {
    const w = b.cells.w, at = new Map<number, { c: Cell; why: string; key: string; far: number }>(), name = new Map(named.flatMap(n => n.tiles.map(t => [t, n] as const)));
    for (const c of cells) {
        const i = c.y / CELL * w + c.x / CELL, n = name.get(c.tile), u = use.get(c.tile);
        if (n?.bed && !n.bed.includes(c.tile)) continue;      // a flange lies level, stands at its outer edge or slopes down into the bed: each is right
        if (n) { if (!kinds[n.is](c.form)) at.set(i, { c, far: 2, key: n.name, why: `${n.name}: ${n.says}; here it ${word(c.form)}` }); continue; }
        if (!u) continue;
        const far = apart(c.form, u.form);
        if (far >= 1.1) at.set(i, { c, far, key: `${word(u.form)}|${word(c.form)}`, why: `drawings that elsewhere ${plural(word(u.form))} (${u.places} of ${u.of} places, in ${u.rooms.slice(0, 5).join(' ')}) ${plural(word(c.form))} here` });
    }
    return patches(w, b.cells.h, i => at.has(i)).map(patch => {
        const xs = patch.map(i => i % w * CELL), ys = patch.map(i => Math.floor(i / w) * CELL), r: Rect = [Math.min(...xs), Math.min(...ys), Math.max(...xs) - Math.min(...xs) + CELL, Math.max(...ys) - Math.min(...ys) + CELL], say = new Map<string, number>();
        for (const i of patch) say.set(at.get(i)!.why, (say.get(at.get(i)!.why) ?? 0) + 1);
        const named = patch.filter(i => at.get(i)!.far === 2).length;
        return { rule: 'form', at: r, ground: r, size: patch.length * CELL * CELL, from: 0, to: 0, severity: named >= 2 || patch.length >= 12 ? 'A' : patch.length >= 4 ? 'B' : 'C', says: `${patch.length} cells: ${[...say].sort((a, b) => b[1] - a[1])[0][0]}` } as Finding;
    });
}
const plural = (s: string): string => s.replace(/^lies/, 'lie').replace(/^stands/, 'stand').replace(/^slopes/, 'slope').replace(/^is/, 'are').replace('turns', 'turn').replace('a box', 'boxes');
