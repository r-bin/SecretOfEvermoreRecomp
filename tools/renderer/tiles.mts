// What every 16x16 graphic of the game is: the folder docs/3d/tiles/, and what the ROM says beside it. The folder is in our own words; the pictures to write them from stay in out/.
//   node tools/renderer/tiles.mts <hash ...>              what is said of these graphics, and what the game does with them
//   node tools/renderer/tiles.mts <room>@<x>,<y>[,<w>,<h>]   the graphics of a place, both layers
//   node tools/renderer/tiles.mts find <word ...>         things and graphics whose words hold all of these
//   node tools/renderer/tiles.mts check                   words, names, twice, missing (missing needs the ROM)
//   node tools/renderer/tiles.mts index                   the table docs/3d/tiles/index.md, src/soe_maps3d_canopy.inc and src/soe_maps3d_says.inc from the folder
//   node tools/renderer/tiles.mts renew                   asks the map editor again for what it knows of each graphic in the folder
//   node tools/renderer/tiles.mts say <hash ... | set/thing> is=canopy form=hang use=canopy [says="..."]   corrects the words of these graphics, or of a whole thing
//   node tools/renderer/tiles.mts move <hash ... | set/thing> <set/thing>   puts graphics, or a whole thing, into another thing; then `renew` and `index`
//   node tools/renderer/tiles.mts sheet <set/thing | hash ...>   pictures of these, each with its code
// To describe what has no words yet (docs/3d/tiles/README.md, "Writing"):
//   node tools/renderer/tiles.mts pack [--size 330]       packages in out/renderer/tiles/<package>/: sheets, pack.md, codes.json
//   node tools/renderer/tiles.mts take <package> [--try]  things.json of a package, checked and put into the folder; --try: only checked
// The ROM comes from an everscript-vscode checkout: EVERSCRIPT=<path> or --from <path>.
import { existsSync, mkdirSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { openDecoder } from './decoder.mts';
import { FOLDER, FORMS, SETS, entries, faults, formsIn, meshes, modelFiles, move, paths, read, resolveCodes, say, write, type Entry, type Said, type ThingFile, type Written, saysOf, unmodelled } from './tiles/book.mts';
import { CELL, askEditor, scenesOf, words, type Editor, type Fact, type Scene } from './tiles/facts.mts';
import { draw, packages, pieces, seenAt, told, under, type Piece } from './tiles/sheets.mts';

const ROOT = resolve(import.meta.dirname, '../..'), OUT = join(ROOT, 'out/renderer/tiles'), INC = join(ROOT, 'src/soe_maps3d_canopy.inc'), SAYS = join(ROOT, 'src/soe_maps3d_says.inc'), LIST = join(FOLDER, 'index.md');
const hex = (n: number): string => n.toString(16).padStart(2, '0');

let opened: Editor | null = null, painted: Scene[] | null = null;
/** Asked for only where it is needed: the folder alone needs no ROM. */
function editor(): Editor {
    const i = process.argv.indexOf('--from');
    return opened ??= askEditor(openDecoder(), i >= 0 ? process.argv[i + 1] : process.env.EVERSCRIPT!);
}
const scenes = (): Scene[] => painted ??= scenesOf(editor());
const biomes = new Map<number, string>();
function biomeOf(room: number): string {
    let b = biomes.get(room);
    if (b === undefined) biomes.set(room, b = existsSync(join(ROOT, 'docs/3d/rooms', hex(room), 'room.json')) ? (JSON.parse(readFileSync(join(ROOT, 'docs/3d/rooms', hex(room), 'room.json'), 'utf8')) as { biome: string }).biome : 'test');
    return b;
}
const roomsOf = (f: Fact): string => `${f.rooms.slice(0, 10).map(hex).join(' ')}${f.rooms.length > 10 ? ` and ${f.rooms.length - 10} more` : ''}`;

export function tell(tile: string, e: Entry | undefined, f: Fact | undefined): string {
    const out: string[] = [];
    if (!e) out.push(f && !f.colours ? `${tile}  draws nothing` : `${tile}  no words yet`);
    else {
        out.push(`${tile}  ${e.thing}${e.frameOf ? `, a picture of ${e.frameOf} while it moves` : ''}`, `  ${e.file.says}${e.own.says && e.own.says !== e.file.says ? `: ${e.own.says}` : ''}`,
            `  ${e.is}, ${e.material}, ${e.use}. In 3D: ${formsIn(e.form).map(k => `${k} (${FORMS[k as keyof typeof FORMS]?.says})`).join(', below it ')}${e.looks ? `, looks ${e.looks}` : ''}`);
        if (e.marks === 'ceiling') out.push('  MARKS THE CEILING: the upper bound of an indoor room. It lies flat on the walls\' top at their full height, never on the floor; its line is the outline of the chamber');
        if (e.file.widget) out.push(`  a piece of: ${e.file.widget}`);
        const m = e.file.mesh;
        if (m?.kind === 'model') out.push(`  HAS A MODEL, use it: ${modelFiles(m).code}, ${modelFiles(m).page}. Poses: ${Object.entries(m.poses).map(([p, r]) => `${p} (${r})`).join(', ')}`);
        else if (m?.kind === 'slope-wall') out.push(`  HAS A MESH, use it: tools/renderer/rooms/sloped-walls.mts, the ${m.part} of ${m.part === 'front' ? `a wall ${m.high} high, its sides ${m.side} wide` : m.of}, in every room that draws it`);
        else if (m?.kind === 'built') out.push(`  HAS A MESH, use it: ${m.by}, ${m.as}. Built so in ${m.in}`);
        else if (m) out.push(`  has a mesh in docs/3d/tiles/${e.thing}.json: ${m.kind}`);
        if (e.file.with?.length) out.push(`  goes with: ${e.file.with.join(', ')}`);
        if (e.own.beside?.length) out.push(`  always beside: ${e.own.beside.join(' ')}`);
    }
    if (f?.colours) out.push(`  the game: ${words(f).join(', ')}; ${f.cells} places in ${roomsOf(f)}. In the map editor: graphic ${f.numbers.join(', ')}, family ${f.families.join(', ')}${f.widgets.length ? `, widget ${f.widgets.slice(0, 6).join(', ')}` : ''}`);
    return out.join('\n');
}

function show(args: string[]): void {
    const book = entries(), { facts } = editor();
    for (const a of args) {
        const at = /^([0-9a-f]{2})@(\d+),(\d+)(?:,(\d+),(\d+))?$/i.exec(a);
        if (!at) { console.log(tell(a.toLowerCase(), book.get(a.toLowerCase()), facts.get(a.toLowerCase()))); continue; }
        const s = scenes().find(q => q.room === parseInt(at[1], 16) && !q.state);
        if (!s) { console.log(`there is no room ${at[1]}`); continue; }
        const x0 = +at[2] >> 4, y0 = +at[3] >> 4, x1 = +at[2] + +(at[4] ?? 1) - 1 >> 4, y1 = +at[3] + +(at[5] ?? 1) - 1 >> 4, seen = new Map<string, string[]>();
        for (let y = y0; y <= y1 && y < s.ch; y++) for (let x = x0; x <= x1 && x < s.cw; x++) for (const l of [0, 1] as const) { const t = s.tile[l][y * s.cw + x]; if (facts.get(t)?.colours) seen.set(t, [...seen.get(t) ?? [], `${l ? 'back' : 'front'} ${x * CELL},${y * CELL}`]); }
        for (const [t, where] of seen) console.log(`${tell(t, book.get(t), facts.get(t))}\n  here: ${where.slice(0, 6).join('; ')}${where.length > 6 ? ` and ${where.length - 6} more` : ''}`);
    }
}

function find(want: string[]): void {
    for (const thing of paths()) {
        const t = read(thing), head = `${thing} ${t.says} ${t.is} ${t.material} ${t.form} ${t.use} ${t.widget ?? ''}`.toLowerCase(), all = Object.entries(t.tiles), hit = want.every(w => head.includes(w)) ? all : all.filter(([, own]) => want.every(w => `${head} ${JSON.stringify(own)}`.toLowerCase().includes(w)));
        if (hit.length) console.log(`${thing}  ${t.says} [${t.is}, ${t.material}, ${t.form}, ${t.use}]${hit.length === all.length ? `  ${all.length} graphics` : hit.slice(0, 12).map(([h, o]) => `\n  ${h}  ${o.says}`).join('')}`);
    }
}

/* ---- packages --------------------------------------------------------------------------------- */

const letters = (n: number): string => (n < 26 ? '' : String.fromCharCode(64 + Math.floor(n / 26))) + String.fromCharCode(65 + n % 26);
function sheets(dir: string, title: string, groups: Piece[][]): Record<string, string> {
    const { decoder, facts } = editor(), codes: Record<string, string> = {}, named = new Map<string, string>(), lines = [`# ${title}`, '', 'Codes, what the game does with each graphic, in how many places and rooms.', ''];
    rmSync(dir, { recursive: true, force: true }), mkdirSync(dir, { recursive: true });
    groups.forEach((group, n) => {
        const letter = letters(n), file = `sheet-${letter}.png`, pics = [];
        let k = 0;
        lines.push(`## ${file}`, '');
        for (const p of group) {
            const mine = new Map<string, string>(), where = new Map<string, number>();
            for (const [l, list] of p.scene.tile.entries()) for (let y = p.y; y < p.y + p.high; y++) for (let x = p.x; x < p.x + p.wide; x++) { const t = list[y * p.scene.cw + x], at = (y - p.y) * 100 + x - p.x + l / 2; if (at < (where.get(t) ?? 1e9)) where.set(t, at); }
            for (const t of [...p.tiles].sort((a, b) => where.get(a)! - where.get(b)!)) mine.set(t, `${letter}${++k}`), codes[`${letter}${k}`] = t, named.set(t, `${letter}${k}`);
            pics.push(draw(decoder, p, t => mine.get(t)));
            lines.push(`${group.length > 1 ? `Part ${pics.length}: r` : 'R'}oom ${hex(p.scene.room)}${p.scene.state ? `, its map objects in state ${p.scene.state}` : ''}, from ${p.x * CELL},${p.y * CELL}: ${told(ROOT, p)}`, '');
            for (const [t, c] of mine) {
                const f = facts.get(t)!;
                lines.push(`- ${c}: ${words(f).join(', ')}; ${f.cells} in ${roomsOf(f)}${f.colours < 4 ? `; ${f.colours} colours` : ''}${f.beside.length ? `; beside ${f.beside.map(b => named.get(b) ?? b).join(' ')}` : ''}${f.widgets.length ? `; widget ${f.widgets.slice(0, 3).join(' ')}` : ''}`);
            }
            lines.push('');
        }
        const pic = under(pics);
        writeFileSync(join(dir, file), decoder.encodePng(pic.width, pic.height, pic.data));
    });
    writeFileSync(join(dir, 'pack.md'), lines.join('\n')), writeFileSync(join(dir, 'codes.json'), JSON.stringify(codes, null, 1));
    return codes;
}

function pack(size: number): void {
    const book = entries(), { dots, facts } = editor(), want = new Set([...facts.values()].filter(f => f.colours && !f.frameOf && !book.has(f.tile)).map(f => f.tile));
    const list = packages(pieces(scenes(), want, seenAt(dots)), biomeOf, size), shown = new Set(list.flatMap(p => p.sheets.flat().flatMap(q => q.tiles)));
    if (shown.size < want.size) console.log(`in no state of any room: ${[...want].filter(t => !shown.has(t)).join(' ')}`);
    for (const p of list) { const codes = sheets(join(OUT, p.name), `Package ${p.name}`, p.sheets); console.log(`${p.name}: ${p.sheets.length} sheets, ${Object.keys(codes).length} graphics`); }
}

function sheet(args: string[]): void {
    const { dots, facts } = editor(), want = new Set(args.flatMap(a => a.includes('/') ? Object.keys(read(a).tiles) : [a.toLowerCase()]).filter(t => facts.has(t))), all = pieces(scenes(), want, seenAt(dots)), small = all.filter(p => p.wide <= 7);
    const dir = join(OUT, `look-${args[0].replace(/[^\w]+/g, '-')}`), codes = sheets(dir, args.join(' '), [...all.filter(p => p.wide > 7).map(p => [p]), ...Array.from({ length: Math.ceil(small.length / 4) }, (_, i) => small.slice(i * 4, i * 4 + 4))]), book = entries();
    for (const [c, t] of Object.entries(codes)) console.log(`${c} ${t} ${book.get(t)?.own.says ?? ''}`);
    console.log(dir);
}

/** What the map editor knows beside the words: its number for a graphic, what the game does with it, what always lies beside it, in which rooms, the pictures it turns into. */
function counted(t: ThingFile, facts: Map<string, Fact>): ThingFile {
    const rooms = new Map<string, number>(), kinds = new Map<string, number>(), frames: Record<string, string> = {};
    for (const [tile, own] of Object.entries(t.tiles)) {
        const f = facts.get(tile);
        if (!f) continue;
        own.no = f.numbers, own.game = words(f).join(', ');
        if (f.beside.length) own.beside = f.beside; else delete own.beside;
        for (const r of f.rooms) rooms.set(hex(r), (rooms.get(hex(r)) ?? 0) + 1);
        for (const b of new Set(f.rooms.map(biomeOf))) kinds.set(b, (kinds.get(b) ?? 0) + 1);
    }
    for (const f of facts.values()) if (f.frameOf && f.frameOf in t.tiles) frames[f.tile] = f.frameOf;
    return { ...t, biomes: [...kinds].filter(([, n]) => n * 4 >= Object.keys(t.tiles).length).sort((a, b) => b[1] - a[1]).map(([b]) => b), rooms: [...rooms.keys()].sort().join(' '), tiles: t.tiles, frames };
}

function take(name: string, only: boolean): void {
    const dir = join(OUT, name), file = join(dir, 'things.json');
    if (!existsSync(file)) { console.error(`${file}: not written yet`); process.exit(1); }
    let text: Written;
    try { text = JSON.parse(readFileSync(file, 'utf8')) as Written; } catch (e) { console.error(`${file}: ${(e as Error).message}`); process.exit(1); }
    const { things, wrong } = resolveCodes(text, JSON.parse(readFileSync(join(dir, 'codes.json'), 'utf8')) as Record<string, string>);
    for (const w of wrong.slice(0, 60)) console.error(w);
    if (wrong.length) { console.error(`${wrong.length} faults, nothing taken`); process.exit(1); }
    const known = new Set([...paths(), ...things.keys()]);
    for (const [n, t] of things) for (const w of t.with ?? []) if (!known.has(w)) console.log(`${n}: "with" ${w} is not there yet`);
    console.log(`${name}: ${things.size} things, ${[...things.values()].reduce((n, t) => n + Object.keys(t.tiles).length, 0)} graphics, all right`);
    if (only) return;
    const { facts } = editor();
    for (const [n, t] of things) {
        // A thing that is there already gets the new graphics; where the two say different things of the whole, the new ones carry their own words.
        const old = paths().includes(n) ? read(n) : null;
        if (old) for (const [tile, own] of Object.entries(t.tiles)) old.tiles[tile] = { ...Object.fromEntries((['is', 'material', 'form', 'use', 'looks', 'marks'] as const).filter(k => t[k] !== undefined && t[k] !== old[k]).map(k => [k, t[k]])), ...own } as typeof own;
        write(n, counted(old ?? t, facts));
    }
}

function renew(): void {
    const { facts } = editor();
    for (const n of paths()) write(n, counted(read(n), facts));
    console.log(`${paths().length} things`);
}

/* ---- what is made of the folder --------------------------------------------------------------- */

/** The table of index.md, set by set. */
export function table(): string {
    const out: string[] = [];
    for (const [set, says] of Object.entries(SETS)) {
        const all = paths().filter(p => p.startsWith(`${set}/`));
        if (!all.length) continue;
        out.push(`### ${set}: ${says}`, '', '| Thing | What | Class, material, use | In 3D | Graphics |', '|---|---|---|---|---|');
        for (const p of all) { const t = read(p); out.push(`| [${p.split('/')[1]}](${p}.json) | ${t.says.replaceAll('|', '/')} | ${t.is}, ${t.material}, ${t.use} | ${t.form}${t.looks ? `, looks ${t.looks}` : ''}${t.mesh?.kind === 'model' ? `; [model](../../3d-models/${t.mesh.model}.md)` : ''} | ${Object.keys(t.tiles).length} |`); }
        out.push('');
    }
    return out.join('\n');
}
const FROM = '<!-- table: tools/renderer/tiles.mts index -->', TO = '<!-- /table -->';
export const withTable = (page: string, t: string): string => page.replace(new RegExp(`${FROM}[\\s\\S]*${TO}`), `${FROM}\n\n${t}\n${TO}`);

/** What hangs over our heads, for the running game: sorted hashes (src/soe_maps3d_parts.c). */
export function canopy(book: Map<string, Entry>): string {
    const list = [...book.values()].filter(e => e.is === 'canopy').map(e => `0x${e.tile.toUpperCase()},`).sort();
    return `/* Written by tools/renderer/tiles.mts from docs/3d/tiles/: graphics that hang over our heads, by the hash of their dots. */\n${Array.from({ length: Math.ceil(list.length / 12) }, (_, i) => list.slice(i * 12, i * 12 + 12).join(' ')).join('\n')}\n`;
}

export function says(book: Map<string, Entry>): string {
    const stand = new Set([...book.values()].filter(e => saysOf(e) === 'kSaysStands').map(e => e.thing));
    /* Planks one walks on, with nothing below them in the drawing: water may go on there. */
    const spans = (e: Entry): string => e.is === 'ground' && e.material === 'wood' && ['bridge', 'floor', 'ladder'].includes(e.use) && ['top', 'stairs'].includes(e.form) ? ' | kSpans' : '';
    const list = [...book.values()].map(e => [e.tile, saysOf(e) ? saysOf(e) + spans(e) : stand.has(e.thing) ? 'kSaysCrown' : null]).filter((q): q is [string, string] => q[1] !== null).sort((a, b) => a[0] < b[0] ? -1 : 1).map(([t, k]) => `{ 0x${t.toUpperCase()}, ${k} },`);
    return `/* Written by tools/renderer/tiles.mts from docs/3d/tiles/: what each graphic is, by the hash of its dots. Canopy has a list of its own; here is only what hangs on a thing that stands. */\n${Array.from({ length: Math.ceil(list.length / 6) }, (_, i) => list.slice(i * 6, i * 6 + 6).join(' ')).join('\n')}\n`;
}

function check(): void {
    const bad = faults(), page = existsSync(LIST) ? readFileSync(LIST, 'utf8') : '';
    if (page !== withTable(page, table())) bad.push('index.md: the table is old (tiles.mts index)');
    if (existsSync(INC) && readFileSync(INC, 'utf8') !== canopy(entries())) bad.push('src/soe_maps3d_canopy.inc is old (tiles.mts index)');
    if (!existsSync(SAYS) || readFileSync(SAYS, 'utf8') !== says(entries())) bad.push('src/soe_maps3d_says.inc is old (tiles.mts index)');
    const book = entries(), { facts } = editor(), missing = [...facts.values()].filter(f => f.colours && !book.has(f.tile)), strange = [...book.keys()].filter(t => !facts.has(t));
    if (missing.length) bad.push(`${missing.length} graphics have no words: ${missing.slice(0, 8).map(f => `${f.tile} (${roomsOf(f)})`).join(', ')}`);
    bad.push(...unmodelled(t => facts.get(t)?.rooms.map(hex) ?? []));
    if (strange.length) bad.push(`${strange.length} are no graphics of this ROM: ${strange.slice(0, 8).join(' ')}`);
    for (const b of bad) console.error(b);
    console.log(`${paths().length} things, ${book.size} graphics, ${bad.length} faults`);
    if (bad.length) process.exitCode = 1;
}

if (import.meta.main) {
    const argv = process.argv.slice(2), opt = (n: string): string | undefined => { const i = argv.indexOf(`--${n}`); return i < 0 ? undefined : argv[i + 1]; }, names = argv.filter((a, i) => !a.startsWith('--') && !['--from', '--size'].includes(argv[i - 1])), [command, ...rest] = names;
    if (command === 'pack') pack(+(opt('size') ?? 330));
    else if (command === 'take' && rest.length === 1) take(rest[0], argv.includes('--try'));
    else if (command === 'check') check();
    else if (command === 'renew') renew();
    else if (command === 'find' && rest.length) find(rest.map(w => w.toLowerCase()));
    else if (command === 'move' && rest.length > 1) console.log(`${move(rest.at(-1)!, rest.slice(0, -1))} graphics`);
    else if (command === 'say' && rest.length > 1) { const w = rest.filter(a => a.includes('=')); console.log(`${say(rest.filter(a => !a.includes('=')), Object.fromEntries(w.map(a => [a.slice(0, a.indexOf('=')), a.slice(a.indexOf('=') + 1)])) as Partial<Said>)} graphics`); }
    else if (command === 'sheet' && rest.length) sheet(rest);
    else if (command === 'index') { writeFileSync(LIST, withTable(readFileSync(LIST, 'utf8'), table())); writeFileSync(join(FOLDER, 'meshes.md'), meshes()); writeFileSync(INC, canopy(entries())); writeFileSync(SAYS, says(entries())); console.log(`${paths().length} things`); }
    else if (command && names.every(n => /^[0-9a-f]{8}$|@/i.test(n))) show(names);
    else { console.error('tiles.mts <hash ...> | <room>@<x>,<y> | find | check | index | renew | say | move | sheet | pack | take (see the head of this file)'); process.exit(2); }
}
