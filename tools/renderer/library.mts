// The library of widgets and decoration (docs/3d/library/): one entry a thing, whatever room it stands in. Its two pages come from the words of docs/3d/tiles/, the places of
// docs/3d/rooms/ and what only an eye knows, widgets.json and decoration.json beside them. No ROM, no program.
//
//   node tools/renderer/library.mts                  # writes widgets.md and decoration.md
//   node tools/renderer/library.mts missing [set]    # things of tiles/ nobody has described yet, with what tiles/ says of them
//   node tools/renderer/library.mts check            # words, names, pages that are old
import { existsSync, readFileSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { FORMS, SETS, formsIn, paths, read, type ThingFile } from './tiles/book.mts';
import { pages } from './rooms/pages.mts';

export const LIBRARY = resolve(import.meta.dirname, '../../docs/3d/library');
export const COLLISIONS = {
    solid: 'nobody walks through any of it', foot: 'only where it touches the ground; one walks behind it and is hidden', passable: 'one walks over it or through it',
    hangs: 'one walks beneath it', wall: 'set into a wall or hung on it; the wall stops one',
} as const;
export const KINDS = ['widget', 'decoration'] as const;
export type Kind = (typeof KINDS)[number];
/** `size`: wide, deep, high in pixels, the body in 3D. `hidden`: what one sees where it was. `also`: other things of tiles/ that are pieces of the same whole. `covers`: which of its tiles stop one, where not all do. */
export type Entry = { name: string; colour: string; size: [number, number, number]; form: string; collision: keyof typeof COLLISIONS; hidden: string; covers?: string; states?: string[]; also?: string[]; note?: string };
export type Book = Record<string, Entry>;
export const FILES: Record<Kind, string> = { widget: 'widgets', decoration: 'decoration' };

/** How much of a thing stops one, by the game's own collision: 0 to 1. */
export function stops(t: Pick<ThingFile, 'tiles'>): number {
    const said = Object.values(t.tiles).map(v => v.game ?? '').filter(Boolean), some = (r: RegExp): number => said.filter(v => r.test(v)).length;
    return said.length ? (some(/shut|cut across/) - some(/open and shut/) / 2) / said.length : 0;
}

/** Which list a thing belongs to; null: it is the room itself, a floor, a wall, water. The owner's line between the two (2026-12-30): a widget stops one, decoration does not. tiles/ calls a barrel
 * decoration, for one can take it away. Leaves and awnings adorn, unless they are a piece of something that stands there. Whoever describes a thing may put it into the other list. */
export function kindOf(t: Pick<ThingFile, 'is' | 'widget' | 'tiles'>): Kind | null {
    return t.is === 'decoration' ? stops(t) > 0.4 ? 'widget' : 'decoration' : t.is === 'fixture' || t.is === 'sprite' ? 'widget' : t.is === 'canopy' ? t.widget ? 'widget' : 'decoration' : null;
}
/** Every thing somebody has described, in either list. */
const described = (): Set<string> => new Set(KINDS.flatMap(k => Object.entries(load(k)).flatMap(([id, e]) => [id, ...e.also ?? []])));
export const load = (kind: Kind): Book => { const f = join(LIBRARY, `${FILES[kind]}.json`); return existsSync(f) ? JSON.parse(readFileSync(f, 'utf8')) as Book : {}; };

/** What the game itself does with its graphics, in a few words. */
export function inGame(t: ThingFile): string {
    const said = Object.values(t.tiles).map(v => v.game ?? ''), n = said.filter(Boolean).length, some = (r: RegExp): number => said.filter(v => r.test(v)).length;
    if (!n) return '';
    const share = stops(t), out = [share > 0.85 ? 'stops one' : share > 0.4 ? 'stops one in part' : share > 0.1 ? 'mostly open' : 'open'];
    if (some(/hides people|over people/) * 3 > n) out.push('hides who is behind');
    if (some(/moves/) * 3 > n) out.push('moves');
    return out.join(', ');
}

export function faults(kind: Kind, book: Book, things: Map<string, ThingFile>): string[] {
    const out: string[] = [], at = new Map<string, string>();
    for (const [id, e] of Object.entries(book)) {
        const bad = (s: string): void => { out.push(`${FILES[kind]}.json ${id}: ${s}`); };
        for (const t of [id, ...e.also ?? []]) { if (!things.has(t)) bad(`${t} is no thing of docs/3d/tiles/`); if (at.has(t)) bad(`${t} is in ${at.get(t)} as well`); at.set(t, id); }
        for (const k of ['name', 'colour', 'hidden'] as const) if (!e[k] || typeof e[k] !== 'string') bad(`no "${k}"`);
        if (!(e.collision in COLLISIONS)) bad(`"collision": ${e.collision}`);
        if (/#[0-9a-f]{3,6}\b|rgb/i.test(`${e.colour} ${e.note ?? ''}`)) bad('a colour in numbers: say it in words');
        for (const f of formsIn(e.form ?? '')) if (!(f in FORMS)) bad(`"form": ${f}`);
        if (!Array.isArray(e.size) || e.size.length !== 3 || e.size.some(v => !(v >= 0 && v <= 1024))) bad('"size": wide, deep, high in pixels');
    }
    return out;
}

/** A room's `16 38 5b` in capitals, the first few. */
const roomsOf = (all: string[]): string => { const l = [...new Set(all.flatMap(r => r.split(/[ ,]+/)).filter(Boolean))].sort(); return l.slice(0, 8).map(r => `\`${r.toUpperCase()}\``).join(' ') + (l.length > 8 ? ` and ${l.length - 8} more` : ''); };
const cell = (s: string): string => s.replaceAll('|', '/').replaceAll('\n', ' ');

export function page(kind: Kind, book: Book, things: Map<string, ThingFile>, placed: Map<string, number>, told: Set<string>): string {
    const mine = [...things].filter(([, t]) => kindOf(t) === kind).map(([id]) => id), left = mine.filter(id => !told.has(id));
    const out = [`# ${kind === 'widget' ? 'Widgets: what stands in a room' : 'Decoration: what adorns a room'}`, '', '<!-- written by tools/renderer/library.mts: change widgets.json, decoration.json or docs/3d/tiles/, then run it -->', '',
        `${Object.keys(book).length} described${left.length ? `, ${left.length} still without colour and size (*Not described yet*)` : ', all of them'}. What the columns mean: [README.md](README.md). Collision is what we **recommend**: ${Object.entries(COLLISIONS).map(([k, v]) => `*${k}*, ${v}`).join('; ')}.`, ''];
    for (const set of Object.keys(SETS) as (keyof typeof SETS)[]) {
        const rows = Object.entries(book).filter(([id]) => id.startsWith(`${set}/`)).sort((a, b) => a[1].name < b[1].name ? -1 : 1);
        if (!rows.length) continue;
        out.push(`## ${set[0].toUpperCase()}${set.slice(1)}: ${SETS[set]}`, '', '| Thing | What one sees | Colour | Form, wide × deep × high | Collision | In the game | Hidden, one sees | Rooms |', '|---|---|---|---|---|---|---|---|');
        for (const [id, e] of rows) {
            const t = things.get(id)!, all = [id, ...e.also ?? []], n = placed.get(e.name.toLowerCase());
            out.push(`| **${cell(e.name)}**<br>[${id}](../tiles/${id}.json)${e.states?.length ? `<br>states: ${cell(e.states.join(', '))}` : ''} | ${cell(t.says)}${e.note ? `. *${cell(e.note)}*` : ''} | ${cell(e.colour)} | ${e.form}, ${e.size.join(' × ')} | **${e.collision}**${e.covers ? `: ${cell(e.covers)}` : ''} | ${inGame(t)} | ${cell(e.hidden)} | ${roomsOf(all.map(a => things.get(a)?.rooms ?? ''))}${n ? `; ${n} placed` : ''} |`);
        }
        out.push('');
    }
    if (left.length) out.push('## Not described yet', '', '| Thing | What one sees | Rooms |', '|---|---|---|', ...left.sort().map(id => `| [${id}](../tiles/${id}.json) | ${cell(things.get(id)!.says)} | ${roomsOf([things.get(id)!.rooms ?? ''])} |`), '');
    return out.join('\n');
}

export function all(): { things: Map<string, ThingFile>; placed: Map<string, number>; files: [string, string][]; bad: string[] } {
    const things = new Map(paths().map(id => [id, read(id)])), placed = new Map<string, number>();
    for (const w of pages().flatMap(p => p.widgets)) placed.set(w.what.toLowerCase(), (placed.get(w.what.toLowerCase()) ?? 0) + (w.at?.length ?? 1));
    const bad = KINDS.flatMap(k => faults(k, load(k), things)), twice = Object.keys(load('widget')).filter(id => id in load('decoration'));
    bad.push(...twice.map(id => `${id}: in both lists`));
    return { things, placed, bad, files: bad.length ? [] : KINDS.map(k => [join(LIBRARY, `${FILES[k]}.md`), page(k, load(k), things, placed, described())]) };
}

if (process.argv[1] && resolve(process.argv[1]) === import.meta.filename) {
    const [command, set] = process.argv.slice(2), { things, files, bad } = all();
    if (command === 'missing') {
        const told = described();
        for (const k of KINDS) { for (const [id, t] of things) if (kindOf(t) === k && !told.has(id) && (!set || id.startsWith(`${set}/`))) console.log(`${k.padEnd(10)} ${id}  [${t.form}; ${t.material}${t.widget ? `; ${t.widget}` : ''}; ${inGame(t)}; ${Object.keys(t.tiles).length} graphics]  ${t.says}`); }
    } else if (command === 'check') { const old = files.filter(([f, s]) => !existsSync(f) || readFileSync(f, 'utf8') !== s).map(([f]) => `${f} is old: node tools/renderer/library.mts`); for (const b of [...bad, ...old]) console.error(b); process.exitCode = bad.length || old.length ? 1 : 0; }
    else if (bad.length) { for (const b of bad) console.error(b); process.exitCode = 1; }
    else for (const [f, s] of files) { writeFileSync(f, s); console.log(f); }
}
