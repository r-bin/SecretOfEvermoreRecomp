// Every room has a folder, docs/3d/rooms/<room>/: README.md says in words what the place is, room.json what can be checked (its biome and tags, how high its walls end, its floors, what
// stands in it). This reads them, and writes what follows from them: the facts in each README, the index, the
// tables of docs/3d/biomes.md, and src/soe_maps3d_kinds.inc, where a room says better what a part of it is.
//
//   node tools/renderer/rooms/pages.mts             # after a change to a room.json or to the rules: writes them
//   node tools/renderer/rooms/pages.mts --check     # says what is out of date, writes nothing (tests/room-pages.test.mts)
import { existsSync, readFileSync, readdirSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { REPO } from '../../compare/paths.mts';
import { BIOMES, RULES, TAGS, type Page, type Placed } from '../review/biomes.mts';

export const ROOMS = join(REPO, 'docs/3d/rooms'), KINDS = join(REPO, 'src/soe_maps3d_kinds.inc'), GUIDE = join(REPO, 'docs/3d/biomes.md');
const PARTS = { bone: 'kM3dBone', decoration: 'kM3dAdorns', widget: 'kM3dWidget', roof: 'kM3dRoofs' } as const;
const FROM = '<!-- facts: written from room.json by tools/renderer/rooms/pages.mts -->', TO = '<!-- end of facts -->';
const TABLES = '<!-- tables: written from tools/renderer/review/biomes.mts by tools/renderer/rooms/pages.mts -->', DONE = '<!-- end of tables -->';

export function pageOf(room: string, from = ROOMS): Page | null {
    const file = join(from, room, 'room.json');
    return existsSync(file) ? { room, ...JSON.parse(readFileSync(file, 'utf8')) as Omit<Page, 'room'> } : null;
}
export const pages = (from = ROOMS): Page[] => readdirSync(from).filter(d => /^[0-9a-f]{2}$/.test(d)).sort().map(d => pageOf(d, from)!);

/** What is wrong with a page itself, before one looks at the room. */
export function faults(p: Page): string[] {
    const out: string[] = [], rect = (r: number[]): boolean => r.length === 4 && r.every(Number.isInteger) && r[2] > 0 && r[3] > 0;
    if (!BIOMES[p.biome]) out.push(`there is no biome ${p.biome}`);
    for (const t of p.tags) if (!TAGS[t]) out.push(`there is no tag ${t}`);
    if (!p.says) out.push('says nothing');
    for (const w of [...p.widgets, ...p.decoration]) if (!w.what || !(w.at ?? []).every(rect)) out.push(`${w.what || 'a thing'}: at is a list of [x, y, wide, high]`);
    for (const q of p.parts ?? []) if (!(q.is in PARTS) || !(q.at ?? []).every(rect) || !q.why) out.push(`parts: ${q.why || 'why?'}`);
    for (const e of p.except ?? []) if (!e.rule || (e.why ?? '').length < 12) out.push(`except ${e.rule}: say why`);
    return out;
}

/** Rooms that are nearly the same share what is said of them, or say why not. */
export function twins(all: Page[]): string[] {
    const out: string[] = [], by = new Map(all.map(p => [p.room, p]));
    for (const p of all) {
        if (p.mesh && !existsSync(join(import.meta.dirname, `${p.mesh}.mts`))) out.push(`${p.room}: there is no program ${p.mesh}`);
        if (!p.twin) continue;
        const q = by.get(p.twin.of);
        if (!q || q.twin?.of !== p.room || q.twin.by !== p.twin.by) { out.push(`${p.room}: its twin ${p.twin.of} does not say so`); continue; }
        for (const k of ['biome', 'tags', 'walls', 'floors', 'mesh'] as const) {
            const same = JSON.stringify(k === 'tags' ? [...p.tags].sort() : p[k]) === JSON.stringify(k === 'tags' ? [...q.tags].sort() : q[k]), why = p.twin.unlike?.[k] ?? q.twin.unlike?.[k];
            if (!same && !why) out.push(`${p.room}: "${k}" is not as in its twin ${q.room}: make them one, or say why under "unlike"`);
            if (same && p.twin.unlike?.[k]) out.push(`${p.room}: "unlike" ${k}, and it is the same as in ${q.room}`);
        }
    }
    return out;
}

const place = (r: number[]): string => r.slice(0, 2).join(','), some = (t: Placed): string => `${t.what}${(t.at?.length ?? 0) > 1 ? ` ×${t.at!.length}` : ''}${t.states ? ` (${t.states.join(', ')})` : ''}${t.wall ? ', in the wall' : ''}${t.at ? ` at ${t.at.slice(0, 4).map(place).join('; ')}${t.at.length > 4 ? ' …' : ''}` : ''}`;
export function facts(p: Page): string {
    const row = (a: string, b: string): string => b ? `| ${a} | ${b} |\n` : '';
    return `${FROM}\n| | |\n|---|---|\n${row('Biome', `[${p.biome}](../../biomes.md#${p.biome})${p.tags.length ? `; ${p.tags.join(', ')}` : ''}`)}${row('Nearly the same room', p.twin ? `[${p.twin.of.toUpperCase()}](../${p.twin.of}/README.md), ${p.twin.by}: what is found here holds there${Object.entries(p.twin.unlike ?? {}).map(([k, why]) => `; other ${k}: ${why}`).join('')}` : '')}${row('Walls built by', p.mesh ? `\`tools/renderer/rooms/${p.mesh}.mts\`` : '')}${row('Walls end at', p.walls.join(', '))}${row('Floors at', p.floors.join(', '))}${row('Widgets', p.widgets.map(some).join('<br>'))}${row('Decoration', p.decoration.map(some).join('<br>'))}`
        + `${row('Parts said by hand', (p.parts ?? []).map(q => `${q.is}${q.at ? '' : ' except what is named'}: ${q.why}`).join('<br>'))}${row('Not held to', (p.except ?? []).map(e => `*${e.rule}*: ${e.why}`).join('<br>'))}${TO}`;
}
export function readme(old: string, p: Page): string {
    const a = old.indexOf(FROM), b = old.indexOf(TO);
    return a < 0 || b < 0 ? `${old.trimEnd()}\n\n${facts(p)}\n` : old.slice(0, a) + facts(p) + old.slice(b + TO.length);
}

export function index(all: Page[]): string {
    const many = Object.keys(BIOMES).map(b => [b, all.filter(p => p.biome === b).length] as const);
    return `# The rooms, one folder each

Written by \`tools/renderer/rooms/pages.mts\`; what to change is in the folders. Each has two files:

- **\`README.md\`**: what the place is, what shape it has, what to look out for. In our own words, no pictures and nothing copied from the game.
- **\`room.json\`**: what can be checked: its biome and tags, where its walls end (\`walls\`, pixels above the room's zero), its floors, what stands in it (\`widgets\`, with their states and their place
  \`[x, y, wide, high]\` in the game's picture; \`wall\`: set into a wall, as a door is), what adorns it, \`parts\` where the mod takes a thing for the wrong part, \`except\` for a rule that does not hold there, with the reason.

What a biome and a tag ask for: [biomes.md](../biomes.md). The room as one picture with its measures: \`node tools/renderer/rooms/card.mts <room>\`. What is wrong with it: \`node tools/renderer/review.mts <room>\`.

${many.map(([b, n]) => `[${b}](../biomes.md#${b}) ${n}`).join(' · ')}

| Room | What it is | Biome | Tags | Walls | Floors |
|---|---|---|---|---|---|
${all.map(p => `| [\`${p.room.toUpperCase()}\`](${p.room}/README.md) | ${p.says} | ${p.biome} | ${p.tags.join(' ')} | ${p.walls.join(' ')} | ${p.floors.join(' ')} |`).join('\n')}
`;
}

/** Later rows win. A part without a place is the whole room, and then only what the page names with its place is anything else. */
export function kinds(all: Page[]): string {
    const row = (p: Page, is: keyof typeof PARTS, [x, y, w, h]: number[], why = ''): string => `{ 0x${p.room.toUpperCase()}, ${PARTS[is]}, ${x}, ${y}, ${x + w}, ${y + h} },${why && `   /* ${why} */`}\n`;
    const rows = (p: Page, is: keyof typeof PARTS, at: number[][], why: string): string => at.map((r, n) => row(p, is, r, n ? '' : why)).join('');
    return `/* Written by tools/renderer/rooms/pages.mts from docs/3d/rooms/<room>/room.json, "parts": where the mod takes a piece of a room for the wrong part. Room, part, x0, y0, x1, y1 in the game's picture. */\n`
        + all.map(p => {
            const parts = p.parts ?? [], whole = parts.filter(q => !q.at);
            return whole.map(q => row(p, q.is, [0, -512, 8192, 8704], q.why)).join('') + (whole.length ? p.decoration.map(t => rows(p, 'decoration', t.at ?? [], t.what)).join('') + p.widgets.map(t => rows(p, 'widget', t.at ?? [], t.what)).join('') : '')
                + parts.map(q => rows(p, q.is, q.at ?? [], q.why)).join('');
        }).join('');
}

/** Biomes, tags and rules as tables, for docs/3d/biomes.md. */
export function tables(all: Page[]): string {
    const rules = (l: string[] = []): string => l.map(r => `\`${r}\``).join(' '), list = (l: Page[]): string => l.map(p => p.room.toUpperCase()).join(' ');
    return `${TABLES}
## The biomes

${Object.entries(BIOMES).map(([b, v]) => `### ${b}\n\n${v.says} ${v.built ? 'People built it.' : 'Nature.'}\n\n- Rules: ${rules(v.rules)}\n- Rooms: ${list(all.filter(p => p.biome === b))}`).join('\n\n')}

## The tags

| Tag | Means | Adds | Takes away | Rooms |
|---|---|---|---|---|
${Object.entries(TAGS).map(([t, v]) => `| ${t} | ${v.says} | ${rules(v.adds)} | ${rules(v.drops)} | ${all.filter(p => p.tags.includes(t)).length} |`).join('\n')}

## The rules

| Rule | How the room should be | Asked by |
|---|---|---|
${Object.entries(RULES).map(([r, v]) => `| \`${r}\` | ${v.says} | ${v.test ? 'the tool' : 'the eye'} |`).join('\n')}
${DONE}`;
}
export function guide(old: string, all: Page[]): string { const a = old.indexOf(TABLES), b = old.indexOf(DONE); return a < 0 || b < 0 ? `${old.trimEnd()}\n\n${tables(all)}\n` : old.slice(0, a) + tables(all) + old.slice(b + DONE.length); }

/** The files that follow from the pages, and what they should hold. */
export function follows(all = pages()): [string, string][] {
    const read = (f: string): string => existsSync(f) ? readFileSync(f, 'utf8') : '';
    return [...all.map((p): [string, string] => { const f = join(ROOMS, p.room, 'README.md'); return [f, readme(read(f), p)]; }), [join(ROOMS, 'README.md'), index(all)], [GUIDE, guide(read(GUIDE), all)], [KINDS, kinds(all)]];
}

function main(argv: string[]): void {
    const all = pages(), wrong = [...all.flatMap(p => faults(p).map(f => `${p.room}: ${f}`)), ...twins(all)], old = follows(all).filter(([f, s]) => !existsSync(f) || readFileSync(f, 'utf8') !== s);
    for (const w of wrong) console.error(w);
    if (argv.includes('--check')) { for (const [f] of old) console.error(`out of date: ${f}`); process.exitCode = wrong.length || old.length ? 1 : 0; return; }
    if (wrong.length) { process.exitCode = 1; return; }
    for (const [f, s] of old) writeFileSync(f, s);
    console.log(`${all.length} rooms, ${old.length} files written`);
}
if (process.argv[1] && resolve(process.argv[1]) === import.meta.filename) main(process.argv.slice(2));
