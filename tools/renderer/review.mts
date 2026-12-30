// Reviews the 3D maps mod room by room, the way its owner looks at it (docs/3d/reviewing.md): is it a box, is the floor level, does something hang in the air, is it still the
// game's picture, does it hold from every side, does the ground carry who walks there, has every shadow a body, has a drawing the same form everywhere. It measures the
// body the program really draws and answers in sentences with a place. Then it holds the room to the rules of its biome and tags (docs/3d/biomes.md, docs/3d/rooms/<room>).
// Needs `lab.mts build` (or SOE_LAB=<frozen>) and the lab's states.
//
//   node tools/renderer/review.mts                       # all rooms, two to three minutes, the worst first. Refreshes what is usual for each drawing
//   node tools/renderer/review.mts <room ...>            # these, a few seconds each: every fault A and B        [--all]: C too        [--lines 8]: so many a rule
//        [--against <folder>]: what is new and what is gone since that folder (a copy of out/renderer/review)
//   node tools/renderer/review.mts rules                 # from the last review of each room: which rule of the biomes is broken where
//   node tools/renderer/review.mts show <room> [n|x,y,w,h|whole ...]   # finding n of the last review, a place, or the whole room: 2D, 3D from where one stands, and four sides
//   node tools/renderer/review.mts is <room@x,y,w,h> <level|upright|round|trough|slope|box> "<name>" "<what it is>"      # gives the drawings there a name and a form for the whole game
//   node tools/renderer/review.mts meant <room> <rule> <x,y,w,h> "<why>"             # looked at, and right as it is: is not told again
import { spawn } from 'node:child_process';
import { existsSync, mkdirSync, readFileSync, readdirSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { REPO } from '../compare/paths.mts';
import { STATES } from './lab.mts';
import { BIOMES, RULES, judge, placedAt, questions, type Page, type Verdict } from './review/biomes.mts';
import { bodyOf, type Body } from './review/body.mts';
import { bonesOf } from './review/bones.mts';
import * as C from './review/checks.mts';
import { kinds, odd, formsOf, table, usual, word, type Cell, type Kind, type Named, type Usual } from './review/forms.mts';
import { asDrawn, type Finding, type Rect } from './review/checks.mts';
import { drawn, paint, see, side, type Look } from './review/see.mts';
import { canvas, frame as rim, text, type Rgb } from './rooms/draw.mts';
import { pageOf } from './rooms/pages.mts';
import { png } from './shots.mts';
import { gotTo, standing } from './review/reach.mts';
import { heed } from './lock.mts';

const OUT = process.env.SOE_REVIEW_OUT ?? join(REPO, 'out/renderer/review'), NAMES = join(REPO, 'tools/renderer/review/forms.json'), TABLE = join(REPO, 'src/soe_maps3d_forms.inc'), MEANT = join(REPO, 'tools/renderer/review/meant.json'), USUAL = join(OUT, 'usual.json'), WORKERS = Math.min(4, Number(process.env.SOE_LAB_JOBS ?? 3));
export type Meant = { room: string; rule: string; at: Rect; what?: string; why: string };
export type Review = { room: string; outdoors: boolean; floor: number; wall: number; w: number; h: number; findings: Finding[]; meant: number; cells: { w: number; h: number }; forms?: Cell[]; biome?: string; tags?: string[]; rules?: Verdict[] };
const read = <T,>(file: string, none: T): T => existsSync(file) ? JSON.parse(readFileSync(file, 'utf8')) as T : none, by = (f: Finding): number => 'ABC'.indexOf(f.severity) * 1e9 - f.size;

/** Everything that is measured of one body. `flat`: the same room without depth, the game's own picture. */
export function measure(b: Body, flat: Body | null, built = true, step = 160): Finding[] {
    const reached = gotTo(b), p = C.planOf(b, reached), t = C.triangles(b), pic = flat ? paint(flat, drawn, asDrawn(flat).s) : null;
    const dark = (x: number, row: number): boolean => { if (!pic) return false; const d = pic[Math.min(b.h - 1, Math.max(0, Math.floor(row))) * b.w + Math.min(b.w - 1, Math.max(0, Math.floor(x)))] ?? 0; return (d >> 16 & 255) + (d >> 8 & 255) + (d & 255) < 24; };
    return [...C.leaning(b, p, t, built), ...C.middle(b, p, t), ...C.floors(b, p, reached), ...C.edges(b, p, reached), ...C.lying(b, p, t, dark), ...C.cards(b, p), ...C.floating(b),
        ...C.walked(b, t, standing(b, reached, step), dark), ...flat ? C.sameAsGame(b, flat, (o, s) => paint(o, drawn, s)) : [], ...C.shadows(b, p)];
}

/** Has somebody built what stands there? In a wood, a cave or a swamp a wall is rock and may be crooked. */
export const made = (p: Page | null): boolean => p ? BIOMES[p.biome].built : true;

/** What somebody has looked at and found right: the same rule, and its middle in the place they named. */
export const accepted = (room: string, f: Finding, meant: Meant[]): Meant | undefined =>
    meant.find(m => m.room === room && m.rule === f.rule && (!m.what || f.says.includes(m.what)) && f.at[0] + f.at[2] / 2 >= m.at[0] && f.at[0] + f.at[2] / 2 <= m.at[0] + m.at[2] && f.at[1] + f.at[3] / 2 >= m.at[1] && f.at[1] + f.at[3] / 2 <= m.at[1] + m.at[3]);

/** How bad a room is: each kind of fault counts, the tenth of a kind hardly more than the third, and each broken rule of its biome. */
export function badness(findings: Finding[], rules: Verdict[] = []): number {
    const n = new Map<string, number>();
    for (const f of findings) n.set(f.rule + f.severity, (n.get(f.rule + f.severity) ?? 0) + 1);
    return Math.round([...n].reduce((sum, [k, v]) => sum + Math.log2(1 + v) * (k.endsWith('A') ? 10 : k.endsWith('B') ? 3 : 0), 0)) + 10 * rules.filter(r => r.ok === false).length;
}

async function one(room: string): Promise<Review | null> {
    const b = await bodyOf(room).catch(() => bodyOf(room));
    if (!b) return null;
    const flat = await bodyOf(room, 60, { SOE_MAPS3D_DEPTH: '2d' }).catch(() => null), p = C.planOf(b, gotTo(b)), page = pageOf(room), findings = measure(b, flat, made(page));
    return { room, outdoors: b.outdoors, floor: p.floor, wall: p.wall, w: b.w, h: b.h, findings, meant: 0, cells: { w: b.cells.w, h: b.cells.h }, forms: formsOf(b), ...page ? { biome: page.biome, tags: page.tags, rules: judge(bonesOf(b, gotTo(b), placedAt(page)), findings, page) } : {} };
}

/** Some processes, each with its own rooms: the measuring is sums, one core each. */
async function all(rooms: string[]): Promise<Record<string, Review>> {
    const found: Record<string, Review> = {}, todo = [...rooms];
    if (rooms.length === 1) { const r = await one(rooms[0]); if (r) found[rooms[0]] = r; return found; }
    await Promise.all(Array.from({ length: Math.min(WORKERS, rooms.length) }, () => new Promise<void>((done, fail) => {
        const child = spawn(process.execPath, [fileURLToPath(import.meta.url), 'worker'], { stdio: ['pipe', 'pipe', 'inherit'], env: process.env });
        let text = '';
        const next = (): void => { const r = todo.shift(); if (r) child.stdin.write(`${r}\n`); else child.stdin.end(); };
        child.stdout.setEncoding('utf8').on('data', (d: string) => {
            text += d;
            for (let at; (at = text.indexOf('\n')) >= 0; text = text.slice(at + 1)) { const r = JSON.parse(text.slice(0, at)) as Review & { none?: boolean }; if (r.none) console.error(`${r.room}: nothing drawn`); else found[r.room] = r; next(); }
        });
        child.on('error', fail).on('close', () => done());
        next();
    })));
    return found;
}
async function worker(): Promise<void> {
    process.stdin.setEncoding('utf8');
    for await (const chunk of process.stdin) for (const room of String(chunk).split('\n').filter(Boolean)) {
        const r = await one(room).catch(e => { console.error(`${room}: ${(e as Error).message.slice(0, 160)}`); return null; });
        process.stdout.write(JSON.stringify(r ?? { room, none: true }) + '\n');
    }
}

const say = (f: Finding, n: number): string => `  ${String(n).padStart(3)} ${f.severity} ${f.rule.padEnd(8)} ${C.rectName(f.at)}${f.stand ? `  seen from ${f.stand.join(',')}` : ''}  ${f.says}`;

async function review(argv: string[]): Promise<void> {
    const opt: Record<string, string> = {}, named: string[] = [];
    for (let i = 0; i < argv.length; i++) if (argv[i] === '--all') opt.all = '1'; else if (argv[i].startsWith('--')) opt[argv[i].slice(2)] = argv[++i]; else named.push(argv[i].toLowerCase().replace(/^0x/, ''));
    const every = readdirSync(STATES).filter(f => /^[0-9a-f]{2}\.sav$/.test(f)).map(f => f.slice(0, 2)).sort(), found = await all(named.length ? named : every), names = read<Named[]>(NAMES, []), meant = read<Meant[]>(MEANT, []);
    mkdirSync(OUT, { recursive: true });
    let use: Map<string, Usual>;
    if (!named.length) { use = usual(Object.fromEntries(Object.entries(found).map(([r, v]) => [r, v.forms!]))); writeFileSync(USUAL, JSON.stringify([...use])); } else use = new Map(read<[string, Usual][]>(USUAL, []));
    if (!use.size) console.log('(no usual forms yet: run it once for all rooms)');
    const list = Object.values(found);
    for (const r of list) {
        const f = [...r.findings, ...odd(r, r.forms!, use, names)].sort((a, b) => by(a) - by(b)), right = f.filter(x => accepted(r.room, x, meant));
        r.findings = f.filter(x => !right.includes(x)), r.meant = right.length, delete r.forms;
        const old = opt.against ? read<Review | null>(join(opt.against, `${r.room}.json`), null) : null;
        writeFileSync(join(OUT, `${r.room}.json`), JSON.stringify(r));
        if (old) {
            const like = (a: Finding, b: Finding): boolean => a.rule === b.rule && a.at[0] < b.at[0] + b.at[2] + 8 && b.at[0] < a.at[0] + a.at[2] + 8 && a.at[1] < b.at[1] + b.at[3] + 8 && b.at[1] < a.at[1] + a.at[3] + 8, bad = (l: Finding[]): Finding[] => l.filter(x => x.severity !== 'C');
            const fresh = bad(r.findings).filter(x => !old.findings.some(o => like(o, x))), gone = bad(old.findings).filter(o => !r.findings.some(x => like(o, x)));
            if (fresh.length || gone.length) console.log(`${r.room}: ${badness(old.findings, old.rules)} -> ${badness(r.findings, r.rules)}`);
            for (const x of fresh) console.log(`  new ${say(x, r.findings.indexOf(x) + 1)}`);
            for (const x of gone) console.log(`  gone${say(x, 0)}`);
            for (const v of r.rules ?? []) { const before = old.rules?.find(o => o.rule === v.rule); if (before && before.ok !== v.ok) console.log(`  rule ${v.rule}: ${v.ok === false ? 'broken' : 'kept'} now, ${v.is}`); }
        }
    }
    if (opt.against) return;
    list.sort((a, b) => badness(b.findings, b.rules) - badness(a.findings, a.rules));
    const most = Number(opt.lines ?? 6);
    for (const r of list) {
        const n = (s: string): number => r.findings.filter(f => f.severity === s).length;
        const broken = (r.rules ?? []).filter(v => v.ok === false);
        console.log(`${r.room}  ${String(badness(r.findings, r.rules)).padStart(3)}  ${r.outdoors ? 'under the sky' : 'indoors      '}  floor ${r.floor}${r.wall ? `, walls ${r.wall} high` : ''}  A ${n('A')}  B ${n('B')}  C ${n('C')}${r.meant ? `  (${r.meant} looked at and right)` : ''}${broken.length ? `  breaks ${broken.map(v => v.rule).join(' ')}` : ''}`);
        if (!named.length) continue;
        rules(r);
        const told = new Map<string, number>();
        r.findings.forEach((f, i) => { if (f.severity === 'C' && !opt.all) return; const k = (told.get(f.rule) ?? 0) + 1; told.set(f.rule, k); if (k <= most) console.log(say(f, i + 1)); });
        for (const [rule, k] of told) if (k > most) console.log(`          ${k - most} more of ${rule}: --lines ${k}`);
    }
}

/** What the room's biome asks for: broken rules first, then those that hold, then what only an eye can tell. */
function rules(r: Review): void {
    const page = pageOf(r.room);
    if (!page || !r.rules) { console.log(`  no folder docs/3d/rooms/${r.room}: what is this room, and which biome?`); return; }
    console.log(`  ${page.says}. Biome ${page.biome}${page.tags.length ? `, ${page.tags.join(', ')}` : ''}`);
    for (const v of r.rules.filter(q => q.ok === false)) console.log(`  BREAKS ${v.rule.padEnd(8)} ${RULES[v.rule].says}\n                  ${v.is}${v.at?.length ? `. Look at ${v.at.slice(0, 4).map(C.rectName).join('  ')}` : ''}`);
    for (const v of r.rules.filter(q => q.why)) console.log(`  excused ${v.rule}: ${v.why}`);
    console.log(`  holds: ${r.rules.filter(q => q.ok && !q.why).map(q => q.rule).join(' ')}${r.rules.some(q => q.ok === null) ? `   cannot be measured: ${r.rules.filter(q => q.ok === null).map(q => q.rule).join(' ')}` : ''}`);
    console.log(`  look yourself: ${questions(page).map(q => `${q}. ${RULES[q].says}`).join('\n                 ')}`);
}
/** Which rule is broken where, over all rooms the last reviews know. */
function broken(): void {
    const all = readdirSync(OUT).filter(f => /^[0-9a-f]{2}\.json$/.test(f)).sort().map(f => read<Review | null>(join(OUT, f), null)!).filter(r => r.rules);
    for (const rule of Object.keys(RULES)) {
        const asked = all.filter(r => r.rules!.some(v => v.rule === rule && v.ok !== null)), bad = asked.filter(r => r.rules!.some(v => v.rule === rule && v.ok === false));
        if (asked.length) console.log(`${rule.padEnd(8)} ${String(bad.length).padStart(3)} of ${String(asked.length).padStart(3)} rooms break it${bad.length ? `: ${bad.map(r => r.room).join(' ')}` : ''}`);
    }
}

/* ---- pictures: the room from where the owner stands, and from where the game never looks ---- */

function view(b: Body, look: Look, w: number, h: number, title: string, zoom = 1, mark?: Rect): ReturnType<typeof canvas> {
    const c = paint(b, look, see(b, look, w, h), true), p = canvas(w * zoom, h * zoom, [60, 0, 60]);
    for (let y = 0; y < h * zoom; y++) for (let x = 0; x < w * zoom; x++) { const d = c[Math.floor(y / zoom) * w + Math.floor(x / zoom)]; if (!d) continue; const o = (y * w * zoom + x) * 4; p.data[o] = d >> 16 & 255, p.data[o + 1] = d >> 8 & 255, p.data[o + 2] = d & 255; }
    if (mark) rim(p, mark[0], mark[1], mark[2], mark[3], [255, 60, 60]);
    text(p, 6, 6, title, [255, 255, 255] as Rgb, 2);
    return p;
}

async function show(room: string, what: string[]): Promise<void> {
    const [b, flat] = await Promise.all([bodyOf(room), bodyOf(room, 60, { SOE_MAPS3D_DEPTH: '2d' })]), last = read<Review | null>(join(OUT, `${room}.json`), null);
    if (!b || !flat) throw new Error(`${room}: nothing drawn`);
    const reached = gotTo(b), p = C.planOf(b, reached), W = 560, H = 400;
    for (const name of what.length ? what : ['whole']) {
        const f = /^\d+$/.test(name) ? last?.findings[Number(name) - 1] : undefined, whole = name === 'whole', at: Rect = whole ? [0, 0, b.w, b.h] : f ? f.at : name.split(',').map(Number) as Rect;
        if (at.length !== 4 || at.some(Number.isNaN)) throw new Error(`${name}: a number of the last review, x,y,w,h, or whole`);
        const cx = at[0] + at[2] / 2, row = at[1] + at[3] / 2, d = asDrawn(b), i = Math.min(b.h - 1, Math.max(0, Math.floor(row))) * b.w + Math.min(b.w - 1, Math.max(0, Math.floor(cx))), high = Number.isNaN(d.low[i]) ? p.floor : d.low[i];
        const wide = Math.max(at[2], at[3], 48) + 64, zoom = whole ? Math.min(W / b.w, H / b.h) * 0.9 : Math.min(4, Math.max(0.5, Math.min(W, H * 1.3) / wide)), cy = whole ? p.floor + p.wall / 2 : f ? (f.from + f.to) / 2 : high, cz = f && !whole ? f.ground[1] + f.ground[3] / 2 : row + high;
        const places2 = standing(b, reached, 32), stand = f?.stand ? { x: f.stand[0], y: f.stand[1] } : places2.reduce((a, q) => { const far = (o: { x: number; y: number }): number => Math.abs(o.x - cx) + Math.abs(o.y - row - 56) * 1.5; return far(q) < far(a) ? q : a; }, places2[0] ?? { x: cx, y: cz });
        // The game's picture, cut to the same size as what one sees.
        const flatLook: Look = (x, y, z, out, k) => { out[k] = W / 2 + (x - cx) * zoom, out[k + 1] = H / 2 + (z - y - row) * zoom, out[k + 2] = 8192 - y - z; }, mark: Rect = [W / 2 - at[2] / 2 * zoom, H / 2 - at[3] / 2 * zoom, at[2] * zoom, at[3] * zoom].map(Math.round) as Rect;
        const seen = C.from(b, stand), s = (turn: number, down: number): Look => {
            const t = turn * Math.PI / 180, d = down * Math.PI / 180, [ct, st] = [Math.abs(Math.cos(t)), Math.abs(Math.sin(t))];
            return side(cx, cy, cz, turn, down, whole ? Math.min(W / (b.w * ct + b.h * st), H / ((b.w * st + b.h * ct) * Math.sin(d) + (p.wall + 120) * Math.cos(d))) * 0.95 : zoom, W, H);
        };
        const pics = [view(flat, flatLook, W, H, `${room} ${name}: 2D`, 1, whole ? undefined : mark), whole ? view(b, (x, y, z, out, k) => { out[k] = W / 2 + (x - cx) * zoom, out[k + 1] = H / 2 + (z - p.floor - row) * zoom, out[k + 2] = 8192 - y; }, W, H, 'from above') : view(b, seen.look, W, H, `as one sees it from ${stand.x},${stand.y}`.replace(/[^ -~]/g, '')),
            view(b, s(35, 30), W, H, 'from the southeast'), view(b, s(-35, 30), W, H, 'from the southwest'), view(b, s(80, 12), W, H, 'from the east, low'), view(b, s(-80, 12), W, H, 'from the west, low')];
        if (whole) pics.push(view(b, s(0, 8), W, H, 'from the south, low'), view(b, s(180, 30), W, H, 'from the north'));
        const cols = 2, rows = Math.ceil(pics.length / cols), sheet = Buffer.alloc((W + 4) * cols * (H + 4) * rows * 4, 90);
        pics.forEach((q, n) => { for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) { const o = ((Math.floor(n / cols) * (H + 4) + y) * (W + 4) * cols + n % cols * (W + 4) + x) * 4, k = (y * W + x) * 4; sheet[o] = q.data[k + 2], sheet[o + 1] = q.data[k + 1], sheet[o + 2] = q.data[k]; } });
        const file = join(OUT, `${room}-${name.replaceAll(',', '_')}.png`);
        writeFileSync(file, png(sheet, (W + 4) * cols));
        console.log(`${file}${f ? `\n${say(f, Number(name))}` : ''}`);
    }
}

/* ---- names and exceptions ---- */

const rows = (list: unknown[]): string => `[\n${list.map(v => `  ${JSON.stringify(v)}`).join(',\n')}\n]\n`;
async function named(where: string, is: string, name: string, says: string): Promise<void> {
    const [room, at] = where.toLowerCase().split('@'), [x, y, w, h] = (at ?? '').split(',').map(Number), [b, flat] = await Promise.all([bodyOf(room), bodyOf(room, 60, { SOE_MAPS3D_DEPTH: '2d' })]), list = read<Named[]>(NAMES, []);
    if (!(is in kinds) || !name || !says || !h || !b || !flat) throw new Error('is <room@x,y,w,h> <level|upright|round|trough|slope|box> "<name>" "<what it is>"');
    // Every drawing of the game's picture there, also one the mod hides today.
    const cells = formsOf(flat).filter(c => c.x + 8 >= x && c.x + 8 < x + w && c.y + 8 >= y && c.y + 8 < y + h), now = formsOf(b), old = list.find(n => n.name === name) ?? { name, is: is as Kind, says, tiles: [] };
    for (const n of list) if (n !== old) n.tiles = n.tiles.filter(t => !cells.some(c => c.tile === t));
    old.is = is as Kind, old.says = says, old.tiles = [...new Set([...old.tiles, ...cells.map(c => c.tile)])].sort();
    if (!list.includes(old)) list.push(old);
    writeFileSync(NAMES, rows(list.filter(n => n.tiles.length))), writeFileSync(TABLE, table(list));
    console.log(`${name}: ${old.tiles.length} drawings. Here ${cells.map(c => { const o = now.find(q => q.x === c.x && q.y === c.y); return `${c.x},${c.y} ${o ? word(o.form) : 'is not seen'}`; }).slice(0, 12).join('; ')}`);
}
function right(room: string, rule: string, at: string, why: string): void {
    const list = read<Meant[]>(MEANT, []), r = at.split(',').map(Number) as Rect;
    if (r.length !== 4 || r.some(Number.isNaN) || !why || why.length < 12) throw new Error('meant <room> <rule> <x,y,w,h> "<why it is right>"');
    writeFileSync(MEANT, rows([...list.filter(m => m.room !== room || m.rule !== rule || m.at.join() !== r.join()), { room, rule, at: r, why }].sort((a, b) => a.room < b.room ? -1 : a.room > b.room ? 1 : 0)));
}

if (import.meta.url === `file://${process.argv[1]}`) {
    const [verb, ...rest] = process.argv.slice(2), id = (s: string): string => s.toLowerCase().replace(/^0x/, '');
    if (verb !== 'worker' && verb !== 'rules') heed(['show', 'is', 'meant'].includes(verb) ? rest.slice(0, 1) : process.argv.slice(2));
    if (verb === 'worker') await worker();
    else if (verb === 'rules') broken();
    else if (verb === 'show') await show(id(rest[0]), rest.slice(1));
    else if (verb === 'is') await named(id(rest[0]), rest[1], rest[2], rest[3]);
    else if (verb === 'meant') right(id(rest[0]), rest[1], rest[2], rest[3]);
    else await review(process.argv.slice(2));
}
