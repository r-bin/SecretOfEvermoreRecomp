// Kits: the few sets of parts all rooms are put together from (docs/3d/kits.md, docs/3d/kits.json). Needs no ROM and no build, answers at once.
//
//   node tools/renderer/rooms/kits.mts                  # every kit: pilot, state, rooms, how many of its parts have a shared body
//   node tools/renderer/rooms/kits.mts plan [kit]       # which part to build next: drawings without a shared body, by how many rooms wait for them
//   node tools/renderer/rooms/kits.mts brief <room>     # the page an agent starts with: kit, twin, parts, the owner's words and our lessons about this room. Instead of reading those files
import { existsSync, readFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { formsIn, paths, read, type ThingFile } from '../tiles/book.mts';
import { pageOf } from './pages.mts';

const DOCS = resolve(import.meta.dirname, '../../../docs/3d'), HERE = import.meta.dirname;
export type State = 'open' | 'piloted' | 'approved';
/** `programs`: in tools/renderer/rooms, in git. `local`: not in git yet, in out/renderer/rooms or here: to be brought in (docs/3d/kits.md). `state`: piloted, a fresh reviewer passed the pilot; approved, the owner did. */
export interface Kit { says: string; rooms: string; sets: string[]; programs: string[]; local: string[]; pilot?: string; state: State; why: string }
export const kits = (file = join(DOCS, 'kits.json')): Record<string, Kit> => JSON.parse(readFileSync(file, 'utf8')) as Record<string, Kit>;
export const roomsOf = (k: Kit): string[] => k.rooms.split(' ').filter(Boolean);
export const kitOf = (room: string, all = kits()): string | undefined => Object.keys(all).find(k => roomsOf(all[k]).includes(room));

/** What is wrong with the list. `rooms`: all there are. */
export function faults(all: Record<string, Kit>, rooms: string[]): string[] {
    const out: string[] = [], seen = new Map<string, string>();
    for (const [name, k] of Object.entries(all)) {
        for (const r of roomsOf(k)) {
            if (!rooms.includes(r)) out.push(`${name}: there is no room ${r}`);
            if (seen.has(r)) out.push(`${r} is in ${seen.get(r)} and in ${name}`);
            seen.set(r, name);
        }
        for (const p of k.programs) if (!existsSync(join(HERE, `${p}.mts`))) out.push(`${name}: there is no program ${p}`);
        if (k.pilot ? !roomsOf(k).includes(k.pilot) : name !== 'single') out.push(`${name}: its pilot is none of its rooms`);
        if (!['open', 'piloted', 'approved'].includes(k.state) || !k.why) out.push(`${name}: state and why`);
    }
    return [...out, ...rooms.filter(r => !seen.has(r)).map(r => `${r} is in no kit`)];
}

/* What lies flat, is a hole, liquid or a shade needs no body of its own. */
const BODIES = new Set(['wall', 'cliff', 'bank', 'stairs', 'round', 'pipe', 'half pipe', 'ball', 'dome', 'hull', 'box', 'card', 'lattice', 'pole']);
export interface Part { thing: string; form: string; rooms: string[]; waits: string[]; by?: string }
/** Every drawing that has to stand, with the rooms that draw it and those that do not have the shared body yet. */
export function parts(things: [string, ThingFile][] = paths().map(p => [p, read(p)])): Part[] {
    return things.filter(([, t]) => t.is !== 'canopy' && t.is !== 'sprite' && formsIn(t.form).some(f => BODIES.has(f))).map(([thing, t]) => {
        const rooms = (t.rooms ?? '').split(' ').filter(Boolean), m = t.mesh;
        const has = !m ? [] : m.kind === 'built' ? m.in.split(' ') : m.kind === 'model' ? [...Object.values(m.poses).flatMap(r => r.split(' ')), ...Object.keys(m.not ?? {})] : rooms;
        const by = !m ? undefined : m.kind === 'built' ? m.by : m.kind === 'model' ? `tools/renderer/models/${m.model}.mts` : `tools/renderer/rooms/${m.kind === 'support' ? 'supports' : 'sloped-walls'}.mts`;
        return { thing, form: t.form, rooms, waits: rooms.filter(r => !has.includes(r)), by };
    });
}
export const ranked = (all: Part[], rooms?: string[]): Part[] => all.map(p => ({ ...p, waits: rooms ? p.waits.filter(r => rooms.includes(r)) : p.waits })).filter(p => p.waits.length).sort((a, b) => b.waits.length - a.waits.length || (a.thing < b.thing ? -1 : 1));

const short = (s: string, n: number): string => { const t = s.replace(/\]\([^)]*\)/g, ']').replace(/\s+/g, ' ').trim(); return t.length > n ? `${t.slice(0, n - 1)}…` : t; };
/** Lines of a page that name one of these words: table rows and list items. */
export function naming(text: string, words: RegExp, most: number, long = 420): string[] {
    const hits = text.split('\n').filter(l => /^(\||- )/.test(l) && words.test(l)).map(l => short(l.replace(/^\| ?|^- | ?\|$/g, ''), long));
    return hits.length > most ? [...hits.slice(-most), `(${hits.length - most} older ones: grep)`] : hits;
}
const id = (r: string): RegExp => new RegExp(`\`(0x)?${r}\``, 'i'), page = (f: string): string => existsSync(join(DOCS, f)) ? readFileSync(join(DOCS, f), 'utf8') : '';

const where = (s: string): string => existsSync(join(HERE, `${s}.mts`)) ? `tools/renderer/rooms/${s}.mts` : `out/renderer/rooms/${s}.mts`;

export function brief(room: string): string {
    const all = kits(), name = kitOf(room, all), p = pageOf(room);
    if (!name || !p) throw new Error(`${room}: no such room`);
    const k = all[name], mine = parts().filter(t => t.rooms.includes(room)), has = mine.filter(t => !t.waits.includes(room)), could = mine.filter(t => t.by && t.waits.includes(room)), none = mine.filter(t => !t.by);
    const list = (head: string, l: string[]): string => l.length ? `\n## ${head}\n${l.map(s => `- ${s}`).join('\n')}\n` : '';
    const told = page(`rooms/${room}/README.md`).split('<!--')[0].split('\n').slice(1).join('\n').trim();
    const tools = [...k.programs, ...k.local].map(s => s.replace(/[-]/g, '\\-')).join('|');
    return `# 0x${room.toUpperCase()}: ${p.says}\n\nKit **${name}** (${k.state}; pilot 0x${(k.pilot ?? '--').toUpperCase()}): ${k.why}.\n`
        + `Programs: ${k.programs.map(s => `tools/renderer/rooms/${s}.mts`).join(', ') || 'none'}${k.local.length ? `; not in git yet: ${k.local.map(where).join(', ')}` : ''}.\n`
        + `Biome ${p.biome}${p.tags.length ? ` (${p.tags.join(', ')})` : ''}; walls ${p.walls?.join(', ') || '-'}; floors ${p.floors?.join(', ') || '-'}${p.twin ? `; twin 0x${p.twin.of.toUpperCase()}, ${p.twin.by}: what you repair here is repaired there` : ''}.\n\n${told}\n`
        + list('Shared bodies it has', has.map(t => `${t.thing} (${t.by})`))
        + list('Shared bodies it could have today: take these first', could.map(t => `${t.thing}: ${t.by}`))
        + list('Drawings that stand and have no shared body (the room may have one of its own)', none.sort((a, b) => b.rooms.length - a.rooms.length).slice(0, 14).map(t => `${t.thing}: ${t.form}, in ${t.rooms.length} rooms`))
        + list('What the owner said of it', naming(page('owner-rules.md'), id(room), 12))
        + list('State', naming(page('polish.md'), id(room), 5, 600))
        + list('Lessons about it or its programs', tools ? naming(page('lessons.md'), new RegExp(`${id(room).source}|\`(${tools})\\.mts\``, 'i'), 10, 300) : naming(page('lessons.md'), id(room), 10, 300))
        + '\nNext: docs/3d/done.md says when it is finished. Open no other page unless a line above sends you there.\n';
}

function main(args: string[]): void {
    const all = kits(), every = parts(), [command, what] = args;
    if (command === 'brief') {
        if (!what) throw new Error('kits.mts brief <room>');
        console.log(brief(what.toLowerCase().replace(/^0x/, '').padStart(2, '0')));
    } else if (command === 'plan') {
        if (what && !all[what]) throw new Error(`${what}: no kit. ${Object.keys(all).join(', ')}`);
        const list = ranked(every, what ? roomsOf(all[what]) : undefined);
        console.log(`${list.length} drawings wait for a shared body${what ? ` in ${what}` : ''}; the first 25. A program named: it exists, the rooms only have to ask for it.\n`);
        for (const p of list.slice(0, 25)) console.log(`${String(p.waits.length).padStart(3)} rooms  ${p.thing.padEnd(28)} ${p.form.padEnd(14)} ${(p.by ?? '').padEnd(36)} ${p.waits.join(' ').toUpperCase()}`);
    } else if (command) throw new Error(`${command}: unknown. kits.mts [plan [kit] | brief <room>]`);
    else for (const [name, k] of Object.entries(all)) {
        const rooms = roomsOf(k), own = every.filter(p => k.sets.includes(p.thing.split('/')[0]) && p.rooms.some(r => rooms.includes(r)));
        console.log(`${name.padEnd(9)} ${k.state.padEnd(9)} pilot ${(k.pilot ?? '--').toUpperCase()}  ${String(rooms.length).padStart(2)} rooms  ${String(own.filter(p => p.by).length).padStart(2)} of ${String(own.length).padStart(2)} parts shared  ${k.rooms.toUpperCase()}`);
    }
}
if (process.argv[1] && resolve(process.argv[1]) === import.meta.filename) { try { main(process.argv.slice(2)); } catch (e) { console.error((e as Error).message); process.exitCode = 1; } }
