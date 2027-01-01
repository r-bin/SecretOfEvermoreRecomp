// The folder docs/3d/tiles/: every graphic the rooms use, in our own words. One file is one thing (a palm, a cliff face, a riveted floor) with all its graphics; this reads, checks and writes them.
import { existsSync, mkdirSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';

export const FOLDER = resolve(import.meta.dirname, '../../../docs/3d/tiles');

/** Which of the five classes (docs/3d/classes.md). */
export const CLASSES = ['ground', 'canopy', 'fixture', 'decoration', 'sprite'] as const;
/** How it has to stand in the 3D room. The words are explained in docs/3d/tiles/README.md; `as` is what review.mts can measure of it. */
export const FORMS = {
    level: { as: 'level', says: 'lies flat: a floor, a path, a rug, paint on the ground' }, top: { as: 'level', says: 'the level top of something raised: a wall, a crate, a table, a plateau' },
    wall: { as: 'upright', says: 'an even face, upright, 90 degrees' }, cliff: { as: 'upright', says: 'rough rock or earth, as good as upright' }, bank: { as: 'slope', says: 'a slope between two heights' },
    stairs: { as: null, says: 'steps' }, round: { as: 'round', says: 'an upright cylinder: a trunk, a column, a barrel, an urn' }, pipe: { as: 'round', says: 'a cylinder that lies' },
    'half pipe': { as: 'trough', says: 'a pipe cut in half along its length, open above' }, ball: { as: 'round', says: 'round on all sides: a bush, a boulder, a gourd' }, dome: { as: null, says: 'the upper half of a ball: a cupola, a hut' }, hull: { as: null, says: 'bent in one direction and steep: a ship, a capsule' }, box: { as: 'box', says: 'a block of which one sees top and front in this one tile' },
    card: { as: 'upright', says: 'thin and upright: a fence, a fern, a sign, a railing, a painted person' }, lattice: { as: 'upright', says: 'thin, upright, and one sees through it: bars, a wire fence, a bare scaffold' }, pole: { as: null, says: 'a thin pole or rope that leans' }, ladder: { as: null, says: 'upright, and one climbs it' }, hang: { as: null, says: 'hangs over our heads with air below' }, water: { as: 'level', says: 'the surface of a liquid' },
    fall: { as: 'upright', says: 'liquid that falls' }, opening: { as: null, says: 'a door, an arch, a window one looks or walks into' }, hole: { as: null, says: 'a pit, or the nothing around a room' }, shade: { as: null, says: 'a painted shadow or light, no body at all' }, far: { as: null, says: 'a picture far behind everything: sky, a land deep below' },
} as const satisfies Record<string, { as: 'level' | 'upright' | 'round' | 'trough' | 'slope' | 'box' | null; says: string }>;
export const MATERIALS = ['grass', 'leaves', 'wood', 'bark', 'straw', 'earth', 'mud', 'sand', 'rock', 'stone', 'brick', 'plaster', 'clay', 'marble', 'metal', 'glass', 'crystal', 'cloth', 'hide', 'bone', 'rope', 'paper', 'air', 'water', 'lava', 'slime', 'tar', 'ice', 'fire', 'light', 'food', 'flesh', 'chitin', 'gold', 'flowers', 'mushroom', 'wicker', 'steam', 'shadow', 'nothing'] as const;
/** What it is there for. */
export const USES = ['floor', 'path', 'edge', 'wall', 'wall top', 'roof', 'door', 'window', 'stairs', 'bridge', 'railing', 'fence', 'ladder', 'chimney', 'support', 'canopy', 'undergrowth', 'hedge', 'tree', 'water', 'light', 'furniture', 'container', 'machine', 'screen', 'switch', 'trap', 'wheel', 'well', 'goods', 'pipe', 'statue', 'sign', 'food', 'weapon', 'person', 'animal', 'remains', 'ornament', 'rubble', 'shadow', 'reflection', 'void', 'scenery', 'picture', 'letters', 'tool'] as const;
/** The folders: where such drawings belong, not in which room they happen to be. */
export const SETS = { jungle: 'the jungle and its undergrowth', village: 'the prehistoric village, huts of hide and bone', volcano: 'the volcano, its lava and its pipes', swamp: 'the swamp, the bog and the tar pits', desert: 'sand, dunes, dry river', nobilia: 'the antique town, its market and arena',
    antique: 'ruins, temples, the pyramid, halls of columns', woods: 'the forests and gardens of the middle ages', ebon: 'the streets and houses of the middle ages, from outside', keep: 'castles and houses of the middle ages, from inside', works: 'scaffolds, sewers, chimneys, ships and their planks',
    station: 'the space station, its domes and laboratories', podunk: 'the town of the beginning and the end, and its mansion', cave: 'caves and tunnels', coast: 'beaches, cliffs by the sea, waterfalls', common: 'what every world uses: gourds, pots, chests, torches, shadows', picture: 'title, maps, end, test rooms' } as const;

export type Class = (typeof CLASSES)[number];
export type Form = keyof typeof FORMS;
/** What is said of a thing holds for each of its graphics, unless that says otherwise. `form`: what one sees in a tile from its top row down, `top wall`: two, joined by a comma. `looks`: which way a
 *  face looks, by the points of the compass (the viewer stands in the south). */
export type Said = { says: string; is: Class; material: string; form: string; use: string; looks?: string; marks?: Marks };
/** What a drawing tells of the whole room, beyond its own body. `ceiling`: it is used at the upper bound of an indoor room alone: the edge of the black above the walls, and the ledges over doors in it. So it lies flat on
 *  the walls' top, at their full height, one level for the whole chamber, and its line is the chamber's outline. Never on the floor, never upright (review.mts, `ceiling`). */
export const MARKS = ['ceiling'] as const;
export type Marks = (typeof MARKS)[number];
/** From the map editor, put in by the tool: `no`, its number for the graphic; `game`, what the game does with it; `beside`, what is always drawn next to it.
 *  `clean`: this ground has a painted shade; that graphic is the same ground in full light, and takes its place while there is real light (tools/renderer/rooms/shapes.mts). */
export type Tile = Partial<Said> & { says: string; clean?: string; no?: number[]; game?: string; beside?: string[] };
/** How a thing stands in 3D wherever it is drawn, for the program that builds it. `support`: a thin triangle square to a wall, `high` at the wall, its foot `reach` before it, `deep` from front to back; `drawn`: its
 *  graphics, row by row from the highest at the wall, the first at the wall's edge (tools/renderer/rooms/supports.mts). */
export type SupportMesh = { kind: 'support'; high: number; reach: number; deep: number; drawn: (string | null)[][] };
/** `model`: a body of its own, tools/renderer/models/<model>.mts, explained in docs/3d-models/<model>.md. `poses`: in which pose each room that draws it builds it; `not`: rooms that draw a few of its graphics
 *  for something else, and why. A room in neither is a fault (`unmodelled`). */
export type ModelMesh = { kind: 'model'; model: string; poses: Record<string, string>; not?: Record<string, string> };
/** `slope-wall`: a wall with one cross-section, `side` from its foot to its rim and `high` up, its top level, its drawing going on after `period` dots. The thing with `part` `front` holds the numbers, the others name
 *  it with `of`: its side faces and its top (tools/renderer/rooms/sloped-walls.mts builds them, in every room that draws them). */
export type SlopeMesh = { kind: 'slope-wall'; part: 'front'; high: number; side: number; period: number; of?: undefined } | { kind: 'slope-wall'; part: 'side' | 'top'; of: string; high?: undefined; side?: undefined; period?: undefined };
/** `built`: a program finds the thing by its graphics and builds it, the same body in every room. `by`: that program, `as`: what it makes of it, `in`: the rooms that have it so. The other rooms that draw it still show what the
 *  general rules make: work to do, listed in docs/3d/tiles/meshes.md. */
export type BuiltMesh = { kind: 'built'; by: string; as: string; in: string };
export type Mesh = SupportMesh | ModelMesh | SlopeMesh | BuiltMesh;
/** Which program makes a thing's body, and in which rooms. */
export function meshes(folder = FOLDER): string {
    const row = (p: string): string => {
        const t = read(p, folder), m = t.mesh!, all = (t.rooms ?? '').split(' ').filter(Boolean), up = (r: string[]): string => r.map(q => q.toUpperCase()).join(' ');
        const [what, by, done] = m.kind === 'built' ? [m.as, m.by, m.in.split(' ')] : m.kind === 'model' ? ['a model', modelFiles(m).code, Object.values(m.poses).flatMap(r => r.split(' '))]
            : m.kind === 'slope-wall' ? [m.part === 'front' ? `a wall ${m.high} high, its sides ${m.side} wide` : `the ${m.part} of ${m.of}`, 'tools/renderer/rooms/sloped-walls.mts', null] : [`a support ${m.high} high`, 'tools/renderer/rooms/supports.mts', null];
        const not = m.kind === 'model' ? Object.keys(m.not ?? {}) : [], left = done ? all.filter(r => !done.includes(r) && !not.includes(r)) : [];
        return `| [${p}](${p}.json) | ${what} | \`${by}\` | ${done ? up(done) : 'all that draw it'} | ${up(left)} |`;
    };
    return `# Which drawing has which body\n\nWritten by \`tools/renderer/tiles.mts index\` from \`mesh\` in each thing's file. **Ask here before you build a shape: what the same graphics draw gets the same body, from the same program, in every room.**\n\n`
        + `| Drawing | Body | Program | Has it in | Draws it, without that body yet |\n|---|---|---|---|---|\n${paths(folder).filter(p => read(p, folder).mesh).map(row).join('\n')}\n`;
}
export const modelFiles = (m: ModelMesh): { code: string; page: string } => ({ code: `tools/renderer/models/${m.model}.mts`, page: `docs/3d-models/${m.model}.md` });
export type ThingFile = Said & { widget?: string; mesh?: Mesh; with?: string[]; rooms?: string; biomes?: string[]; tiles: Record<string, Tile>; frames?: Record<string, string> };
export type Entry = Said & { tile: string; thing: string; file: ThingFile; own: Tile; frameOf?: string };

export const formsIn = (form: string): string[] => form.split(',').map(f => f.trim());
const LOOKS = /^(n|s|e|w|ne|nw|se|sw)$/, NAME = /^[a-z0-9]+(-[a-z0-9]+)*$/;

let stopping: Set<string> | null = null;
/** The things on the list of widgets that stop one, all of them or their foot. */
function stops(): Set<string> {
    if (stopping) return stopping;
    const list = JSON.parse(readFileSync(join(FOLDER, '../library/widgets.json'), 'utf8')) as Record<string, { collision?: string }>;
    return stopping = new Set(Object.keys(list).filter(k => ['solid', 'foot'].includes(list[k].collision ?? '')));
}

/** What the program takes a graphic for when it says what is wall, what adorns and what stands in the room (src/soe_maps3d_parts.c). Water, hedges, bridges and what one steps on are the room's own shape,
 * whatever class they have; a painted shadow goes with what throws it, and with a patch of light it adorns. Decoration that stops one is a widget: the list of widgets says which does
 * (docs/3d/library/widgets.json), so that a pile of crates is whole in a corner nobody gets to as well. Of what is on no list the program asks the collision of the place. */
export function saysOf(e: Pick<Entry, 'is' | 'form' | 'use' | 'material'> & { thing?: string }): Says | null {
    const f = formsIn(e.form), shade = f.every(k => k === 'shade');
    if (e.is === 'canopy') return null;
    if (shade) return 'kSaysShade';
    if (e.is === 'decoration') return e.thing && stops().has(e.thing) ? 'kSaysStands' : 'kSaysAdorns';
    if (e.is !== 'ground' && !f.some(k => k === 'water' || k === 'fall') && !['water', 'hedge', 'bridge', 'path', 'floor', 'stairs'].includes(e.use)) return 'kSaysStands';
    if (e.use === 'undergrowth' && e.material === 'leaves' && !f.every(k => k === 'level')) return 'kSaysLeaves';
    if (e.use === 'edge' && e.material === 'earth' && f.every(k => k === 'bank')) return 'kSaysRoots';
    return f.every(k => k === 'level') && (e.use === 'floor' || e.use === 'path') ? 'kSaysFloor' : f.every(k => k === 'wall' || k === 'cliff') ? 'kSaysWall' : 'kSaysRoom';
}
export type Says = 'kSaysFloor' | 'kSaysWall' | 'kSaysRoom' | 'kSaysLeaves' | 'kSaysRoots' | 'kSaysAdorns' | 'kSaysStands' | 'kSaysShade';

/** What is wrong with some words. */
export function wrong(s: Partial<Said>, whole: boolean): string[] {
    const out: string[] = [], one = (key: keyof Said, list: readonly string[]): void => { const v = s[key]; if (v === undefined) { if (whole) out.push(`no "${key}"`); } else if (!list.includes(v)) out.push(`"${key}": ${JSON.stringify(v)} is none of ${list.join(', ')}`); };
    if (!s.says || s.says.length < 3) out.push('no "says"'); else if (s.says.length > 220) out.push(`"says" has ${s.says.length} letters, 220 are enough`);
    one('is', CLASSES), one('material', MATERIALS), one('use', USES);
    if (s.form === undefined) { if (whole) out.push('no "form"'); } else { const f = formsIn(s.form); if (f.length > 3) out.push('"form": three at most, from the top down'); for (const k of f) if (!(k in FORMS)) out.push(`"form": ${JSON.stringify(k)} is none of ${Object.keys(FORMS).join(', ')}`); }
    if (s.looks !== undefined && !LOOKS.test(s.looks)) out.push(`"looks": ${JSON.stringify(s.looks)} is no point of the compass`);
    if (s.marks !== undefined && !MARKS.includes(s.marks)) out.push(`"marks": ${JSON.stringify(s.marks)} is none of ${MARKS.join(', ')}`);
    return out;
}

export const paths = (folder = FOLDER): string[] => !existsSync(folder) ? [] : readdirSync(folder, { withFileTypes: true }).filter(d => d.isDirectory()).flatMap(d => readdirSync(join(folder, d.name)).filter(f => f.endsWith('.json')).map(f => `${d.name}/${f.slice(0, -5)}`)).sort();
export const read = (thing: string, folder = FOLDER): ThingFile => JSON.parse(readFileSync(join(folder, `${thing}.json`), 'utf8')) as ThingFile;

/** One line a graphic, so that a change shows which. */
export function print(t: ThingFile): string {
    const { tiles, frames, ...head } = t, lines = Object.entries(head).filter(([, v]) => v !== undefined).map(([k, v]) => `  ${JSON.stringify(k)}: ${JSON.stringify(v)}`);
    lines.push(`  "tiles": {\n${Object.entries(tiles).sort(([a], [b]) => a < b ? -1 : 1).map(([k, v]) => `    ${JSON.stringify(k)}: ${JSON.stringify(v)}`).join(',\n')}\n  }`);
    if (frames && Object.keys(frames).length) lines.push(`  "frames": {\n${Object.entries(frames).sort(([a], [b]) => a < b ? -1 : 1).map(([k, v]) => `    ${JSON.stringify(k)}: ${JSON.stringify(v)}`).join(',\n')}\n  }`);
    return `{\n${lines.join(',\n')}\n}\n`;
}
export function write(thing: string, t: ThingFile, folder = FOLDER): void { const f = join(folder, `${thing}.json`); mkdirSync(dirname(f), { recursive: true }); writeFileSync(f, print(t)); }

/** Every graphic of the folder, with all that is said of it: its own words over its thing's. */
export function entries(folder = FOLDER): Map<string, Entry> {
    const out = new Map<string, Entry>();
    for (const thing of paths(folder)) {
        const file = read(thing, folder), { says, is, material, form, use, looks, marks } = file;
        for (const [tile, own] of Object.entries(file.tiles)) out.set(tile, { says, is, material, form, use, ...(looks ? { looks } : {}), ...(marks ? { marks } : {}), ...own, tile, thing, file, own });
        for (const [tile, first] of Object.entries(file.frames ?? {})) { const f = out.get(first); if (f) out.set(tile, { ...f, tile, frameOf: first }); }
    }
    return out;
}

/** All that is wrong with the folder, without a ROM: words, names, a graphic in two files, a `with` that leads nowhere. */
export function faults(folder = FOLDER): string[] {
    const out: string[] = [], at = new Map<string, string>(), all = new Set(paths(folder));
    for (const thing of all) {
        const t = read(thing, folder), [set, name] = thing.split('/');
        const say = (l: string[], where = ''): void => { for (const w of l) out.push(`${thing}${where}: ${w}`); };
        if (!(set in SETS)) say([`${set} is no set`]);
        if (!NAME.test(name)) say(['a name is small letters, digits and hyphens']);
        say(wrong(t, true));
        for (const w of t.with ?? []) if (!all.has(w)) say([`"with": there is no ${w}`]);
        if (!Object.keys(t.tiles).length) say(['no graphics']);
        if (t.mesh?.kind === 'model') {
            for (const f of Object.values(modelFiles(t.mesh))) if (!existsSync(join(FOLDER, '../../..', f))) say([`"mesh": there is no ${f}`]);
            if (!Object.keys(t.mesh.poses).length) say(['"mesh": no pose']);
        } else if (t.mesh?.kind === 'built') {
            const m = t.mesh, all = (t.rooms ?? '').split(' ');
            if (!existsSync(join(FOLDER, '../../..', m.by)) || !m.as) say([`"mesh": there is no ${m.by}, or it does not say "as"`]);
            for (const r of m.in.split(' ')) if (!all.includes(r)) say([`"mesh": room ${r} draws none of it`]);
        } else if (t.mesh?.kind === 'slope-wall') {
            if (t.mesh.part === 'front' ? ![t.mesh.high, t.mesh.side, t.mesh.period].every(n => n > 0) : !all.has(t.mesh.of) || read(t.mesh.of, folder).mesh?.kind !== 'slope-wall') say(['"mesh": a front needs high, side and period, its side and its top name it with "of"']);
        } else for (const g of t.mesh?.drawn.flat() ?? []) if (g && !(g in t.tiles)) say([`"mesh": ${g} is not in this file`]);
        for (const [tile, own] of Object.entries(t.tiles)) {
            if (!/^[0-9a-f]{8}$/.test(tile)) say(['no hash of a graphic'], ` ${tile}`);
            say(wrong(own, false), ` ${tile}`);
            if (own.clean !== undefined && !(own.clean in t.tiles)) say([`"clean": ${own.clean} is not in this file`], ` ${tile}`);
            if (at.has(tile)) say([`is in ${at.get(tile)} too`], ` ${tile}`); else at.set(tile, thing);
        }
        for (const [tile, first] of Object.entries(t.frames ?? {})) if (!(first in t.tiles)) say([`a frame of ${first}, which is not here`], ` ${tile}`);
    }
    return out;
}

/** Rooms that draw a thing which has a model, and are not said to build it. `rooms`: in which rooms the game draws a graphic, in any state of their map objects. */
export function unmodelled(rooms: (tile: string) => string[], folder = FOLDER): string[] {
    const out: string[] = [];
    for (const thing of paths(folder)) {
        const t = read(thing, folder);
        if (t.mesh?.kind !== 'model') continue;
        const drawn = new Set(Object.keys(t.tiles).flatMap(rooms)), said = new Set([...Object.values(t.mesh.poses).flatMap(r => r.split(' ')), ...Object.keys(t.mesh.not ?? {})]);
        for (const r of [...drawn].filter(r => !said.has(r)).sort()) out.push(`${thing}: room ${r} draws it and is in no pose of "mesh": build it with ${modelFiles(t.mesh).code}`);
        for (const r of [...said].filter(r => !drawn.has(r)).sort()) out.push(`${thing}: "mesh" names room ${r}, which draws none of it`);
    }
    return out;
}

/** What somebody wrote about a package: things by their path, graphics by the codes on the sheets, `a1 a2 b3-b9`. */
export type Written = { things: ({ name: string; tiles: Record<string, string | Tile> } & Said & { widget?: string; with?: string[] })[] };
export function codesIn(text: string): string[] {
    return text.split(/[\s,]+/).filter(Boolean).flatMap(p => {
        const m = /^([A-Z]+)(\d+)(?:-([A-Z]+)?(\d+))?$/.exec(p.toUpperCase());
        if (!m || (m[3] && m[3] !== m[1]) || (m[4] && +m[4] < +m[2])) throw new Error(`${p} is no code: A7, or A7-A12`);
        return Array.from({ length: m[4] ? +m[4] - +m[2] + 1 : 1 }, (_, i) => `${m[1]}${+m[2] + i}`);
    });
}
/** Puts graphics, or a whole thing, into another one. What its old head said of a graphic and the new one does not say goes with it; a thing left empty is gone, and who named it names the other. */
export function move(to: string, what: string[], folder = FOLDER): number {
    const target = read(to, folder), all = entries(folder), from = new Map<string, string[]>();
    let n = 0;
    for (const w of what) {
        const list = w.includes('/') ? Object.keys(read(w, folder).tiles) : [w];
        for (const t of list) { const e = all.get(t); if (!e || e.frameOf) throw new Error(`${t}: not in the folder`); if (e.thing !== to) from.set(e.thing, [...from.get(e.thing) ?? [], t]); }
    }
    for (const [thing, tiles] of from) {
        const old = read(thing, folder);
        for (const t of tiles) {
            const kept = Object.fromEntries((['is', 'material', 'form', 'use', 'looks', 'marks'] as const).filter(k => old[k] !== undefined && old[k] !== target[k]).map(k => [k, old[k]])), own = { ...kept, ...old.tiles[t] } as Tile;
            for (const k of ['is', 'material', 'form', 'use', 'looks', 'marks'] as const) if (own[k] === target[k]) delete own[k];
            target.tiles[t] = own, delete old.tiles[t], n++;
            for (const [f, first] of Object.entries(old.frames ?? {})) if (first === t) (target.frames ??= {})[f] = t, delete old.frames![f];
        }
        if (Object.keys(old.tiles).length) { write(thing, old, folder); continue; }
        rmSync(join(folder, `${thing}.json`));
        for (const p of paths(folder)) { const t = p === to ? target : read(p, folder); if (!t.with?.includes(thing)) continue; t.with = [...new Set(t.with.map(w => w === thing ? to : w))].filter(w => w !== p); if (p !== to) write(p, t, folder); }
    }
    write(to, target, folder);
    return n;
}
/** Says something else of graphics, or of a whole thing's head: `form=lattice is=canopy says=...`. */
export function say(what: string[], words: Partial<Said>, folder = FOLDER): number {
    const bad = wrong({ says: 'as before', ...words }, false), all = entries(folder);
    if (bad.length) throw new Error(bad.join('; '));
    let n = 0;
    for (const w of what) {
        const thing = w.includes('/') ? w : all.get(w)?.thing;
        if (!thing) throw new Error(`${w}: not in the folder`);
        const t = read(thing, folder);
        if (w.includes('/')) { Object.assign(t, words); for (const own of Object.values(t.tiles)) for (const k of Object.keys(words) as (keyof Said)[]) if (k !== 'says' && own[k] === t[k]) delete own[k]; n += Object.keys(t.tiles).length; }
        else { const own = t.tiles[w]; for (const [k, v] of Object.entries(words) as [keyof Said, never][]) if (k !== 'says' && v === t[k]) delete own[k]; else own[k] = v; n++; }
        write(thing, t, folder);
    }
    return n;
}

/** From codes to graphics; what is wrong with it: words, a code nobody gave, one twice or not at all. */
export function resolveCodes(w: Written, code: Record<string, string>): { things: Map<string, ThingFile>; wrong: string[] } {
    const things = new Map<string, ThingFile>(), bad: string[] = [], used = new Map<string, string>();
    for (const { name, tiles, ...said } of w.things ?? []) {
        if (!name || !/^[a-z]+\/[a-z0-9-]+$/.test(name) || !(name.split('/')[0] in SETS)) { bad.push(`${name}: a name is <set>/<thing>, the set one of ${Object.keys(SETS).join(', ')}`); continue; }
        if (things.has(name)) bad.push(`${name}: twice`);
        for (const e of wrong(said, true)) bad.push(`${name}: ${e}`);
        const t: ThingFile = { ...said, tiles: {} };
        for (const [codes, own] of Object.entries(tiles ?? {})) {
            const words: Tile = typeof own === 'string' ? { says: own } : own;
            for (const e of wrong(words, false)) bad.push(`${name} ${codes}: ${e}`);
            let list: string[] = [];
            try { list = codesIn(codes); } catch (e) { bad.push(`${name}: ${(e as Error).message}`); }
            for (const c of list) {
                if (!code[c]) { bad.push(`${name}: there is no ${c}`); continue; }
                if (used.has(c)) bad.push(`${c} is in ${used.get(c)} and in ${name}`);
                used.set(c, name), t.tiles[code[c]] = { ...words };
            }
        }
        things.set(name, t);
    }
    const missing = Object.keys(code).filter(c => !used.has(c));
    if (missing.length) bad.push(`${missing.length} without words: ${missing.join(' ')}`);
    return { things, wrong: bad };
}
