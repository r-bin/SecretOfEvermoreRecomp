// What the map editor of everscript-vscode knows of every 16x16 graphic: its index of all rooms (src/games/evermore/maps/vanilla-index.ts there) and its library of widgets. Which graphics there are, on
// which layer, before whom, over which collision, what lies beside them, what moves: all of it is asked there and nothing is counted again. Here it is only put under the name the running game has for a
// graphic, a hash of its dots.
import { createRequire } from 'node:module';
import { join, resolve } from 'node:path';
import { type Decoder } from '../decoder.mts';
import { graphicOf } from '../scene.mts';

/** One graphic. `numbers`: the map editor's own for it (a few drawings are in the ROM twice). `front`, `back`: places on BG1, on BG2. `over`: share of them with the layer's
 *  priority; `hides`: in how many of the places where one can stand the game really draws it before him (the collision word's bit 12 decides, docs/3d/tunnels.md), -1: nobody stands there. `shut`, `part`, `climbs`:
 *  shares nobody walks on, or in part, or that are stairs. `beside`: what it is always drawn with, the nearest first. `widgets`: of which map objects it is a piece, as the editor's library has them. */
export type Fact = { tile: string; numbers: number[]; colours: number; cells: number; rooms: number[]; front: number; back: number; over: number; hides: number; shut: number; part: number; climbs: number; moves: boolean; frameOf: string | null;
    later: boolean; grass: boolean; families: number[]; beside: string[]; widgets: number[] };
/** An object of the editor's widget library: how large it is, in how many places the rooms have it, in which room one looks at it. */
export type Widget = { id: number; room: number; x: number; y: number; w: number; h: number; states: number; count: number; tiles: string[] };
export type Editor = { decoder: Decoder; name: (graphic: number) => string; dots: Map<string, Uint8Array>; facts: Map<string, Fact>; widgets: Map<number, Widget> };

export const CELL = 16;
const OPEN = 0x2000, FRONT = 0x1000;

/** The name of a graphic as the running game takes it (M3dGraphicHash). */
export function namer({ maps, rom }: Decoder): (graphic: number) => string {
    const known = new Map<number, string>();
    return graphic => {
        let h = known.get(graphic);
        if (h === undefined) { let n = 0x811C9DC5; for (const b of maps.decompressTile16x16(rom, graphic) as Uint8Array) n = Math.imul(n ^ b, 0x01000193) >>> 0; known.set(graphic, h = n.toString(16).padStart(8, '0')); }
        return h;
    };
}

/** `from`: the everscript-vscode checkout the decoder came from. */
export function askEditor(decoder: Decoder, from: string): Editor {
    const { maps, rom } = decoder, name = namer(decoder), index = maps.buildVanillaIndex(rom), dots = new Map<string, Uint8Array>(), facts = new Map<string, Fact>(), widgets = new Map<number, Widget>();
    const library = (createRequire(import.meta.url)(join(resolve(from), 'dist/games/evermore/rooms/rendering/deco-catalogue')) as { buildDecoCatalogue: (rom: Uint8Array) => (Omit<Widget, 'tiles'> & { graphics: number[] })[] }).buildDecoCatalogue(rom);
    const used = [...new Set<number>([...index.cells.keys(), ...index.objectCells.keys(), ...index.grass.keys(), ...index.animations.byFirst.keys(), ...index.animations.frameOf.keys()])].filter(g => !maps.isUnusedGraphic(index, g)).sort((a, b) => a - b);
    const by = new Map<string, number[]>(), part = new Map<number, number[]>();
    for (const w of library) { widgets.set(w.id, { id: w.id, room: w.room, x: w.x, y: w.y, w: w.w, h: w.h, states: w.states, count: w.count, tiles: w.graphics.map(name) }); for (const g of w.graphics) part.set(g, [...part.get(g) ?? [], w.id]); }
    for (const g of used) by.set(name(g), [...by.get(name(g)) ?? [], g]);
    for (const [tile, numbers] of by) {
        const d = maps.decodeTilePixels(maps.decompressTile16x16(rom, numbers[0])) as Uint8Array, sum = (of: (g: number) => number | undefined): number => numbers.reduce((n, g) => n + (of(g) ?? 0), 0);
        dots.set(tile, d);
        const front = sum(g => index.layers.get(g)?.canopy), back = sum(g => index.layers.get(g)?.terrain), cells = sum(g => index.cells.get(g)), p1 = sum(g => index.wordStats.get(g)?.p1), p0 = sum(g => index.wordStats.get(g)?.p0);
        let all = 0, shut = 0, half = 0, climbs = 0;
        for (const g of numbers) for (const a of [...(index.collisions.get(g) ?? []), ...(index.canopyCollisions.get(g) ?? [])] as { value: number; uses: number }[]) {
            all += a.uses;
            if (maps.stairsNibble(a.value)) climbs += a.uses;
            const form = a.value & OPEN ? 0 : a.value & 15;
            if (form === 15) shut += a.uses; else if (form) half += a.uses;
        }
        let stand = 0, hide = 0;
        for (const g of numbers) for (const a of (index.canopyCollisions.get(g) ?? []) as { value: number; uses: number }[]) if (a.value & OPEN || (a.value & 15) !== 15) stand += a.uses, hide += a.value & FRONT ? 0 : a.uses;
        const first = numbers.map(g => index.animations.frameOf.get(g)?.first as number | undefined).find(f => f !== undefined && name(f) !== tile), still = numbers.every(g => !index.cells.get(g) && !index.objectCells.get(g) && !index.grass.has(g)), over = (n: number): number => Math.round(100 * n / Math.max(1, all)) / 100;
        const beside = numbers.flatMap(g => maps.relatedGraphics(index, g, 8) as { graphic: number; score: number; uses: number }[]).filter(r => r.score >= 0.2).sort((a, b) => b.score - a.score || b.uses - a.uses).map(r => name(r.graphic));
        facts.set(tile, { tile, numbers, colours: new Set(d.filter(v => v)).size, cells, rooms: [...new Set(numbers.flatMap(g => index.graphicRooms.get(g) ?? []) as number[])].sort((a, b) => a - b), front, back, over: Math.round(100 * p1 / Math.max(1, p0 + p1)) / 100, hides: stand ? Math.round(100 * hide / stand) / 100 : -1,
            shut: over(shut), part: over(half), climbs: over(climbs), moves: first !== undefined || numbers.some(g => index.animations.byFirst.has(g)), frameOf: first !== undefined && still ? name(first) : null, later: !sum(g => (index.cells.get(g) ?? 0) - (index.objectCells.get(g) ?? 0)) && !!sum(g => index.objectCells.get(g)),
            grass: numbers.some(g => index.grass.has(g)), families: [...new Set(numbers.flatMap(g => ((index.families.get(g) ?? []) as { value: number }[]).map(f => f.value)))].slice(0, 4), beside: [...new Set(beside)].filter(t => t !== tile).slice(0, 4), widgets: [...new Set(numbers.flatMap(g => part.get(g) ?? []))] });
    }
    // A picture of a picture that is painted nowhere either.
    for (const f of facts.values()) for (let n = 0; n < 9 && f.frameOf && facts.get(f.frameOf)?.frameOf; n++) f.frameOf = facts.get(f.frameOf)!.frameOf;
    return { decoder, name, dots, facts, widgets };
}

/** What the game does with a graphic, in the few words of the folder. */
export function words(f: Fact): string[] {
    const n = f.front + f.back || 1, out = [f.front > n * 0.9 ? 'front layer' : f.back > n * 0.9 ? 'back layer' : 'both layers'];
    if (f.over > 0.5) out.push(f.hides < 0 ? 'over people' : f.hides >= 0.5 ? 'hides people' : f.hides >= 0.1 ? 'hides people here and there' : 'people stand before it');
    out.push(f.shut > 0.9 ? 'shut' : f.shut + f.part < 0.1 ? 'open' : f.part > 0.5 ? 'cut across' : 'open and shut');
    if (f.climbs > 0.5) out.push('climbs');
    if (f.moves) out.push('moves');
    if (f.grass) out.push('grass one cuts');
    if (f.later) out.push('only after a change');
    return out;
}

/** A room in one state, to draw pieces of: 0 is how it starts, n: every map object that has so many states is in its n-th. */
export type Scene = { room: number; state: number; data: any; cw: number; ch: number; tile: [string[], string[]]; word: [number[], number[]]; way: number[] };
export function scenesOf({ decoder: { maps, rom }, name, dots }: Editor): Scene[] {
    const out: Scene[] = [];
    for (let room = 0; room < maps.MAX_ROOMS; room++) {
        let data: any;
        try { data = maps.decodeRoom(rom, room); } catch { continue; }
        const most = Math.max(0, ...data.objects.map((o: any) => o.states.length));
        for (let state = 0; state <= most; state++) {
            const as = maps.applyObjectStates(rom, data, Object.fromEntries(data.objects.flatMap((o: any, n: number) => state && o.states.length >= state ? [[n, state]] : [])));
            const words = [as.layer1VramWords.flat(), as.layer2VramWords.flat()] as [number[], number[]], fast = new Map<number, string>();
            const tile = (w: number): string => { const k = w & 0x3ff; let t = fast.get(k); if (!t) { const g = graphicOf(as, w); fast.set(k, t = name(g)); if (!dots.has(t)) dots.set(t, maps.decodeTilePixels(maps.decompressTile16x16(rom, g))); } return t; };
            out.push({ room, state, data: as, cw: as.header.widthTiles, ch: as.header.heightTiles, word: words, tile: [words[0].map(tile), words[1].map(tile)], way: as.collisionWords.flat() });
        }
    }
    return out;
}
