// Every room's folder (docs/3d/rooms), the biomes and their rules (tools/renderer/review/biomes.mts), and the measures they stand on, on made-up rooms. And what every drawing is (docs/3d/tiles).
// No ROM, no program. Run: node tests/room-pages.test.mts
import assert from 'node:assert';
import { existsSync, readFileSync } from 'node:fs';
import { join } from 'node:path';
import { BIOMES, RULES, TAGS, judge, questions, rulesOf, type Page } from '../tools/renderer/review/biomes.mts';
import { PART, type Body, type Wall } from '../tools/renderer/review/body.mts';
import { bonesOf, closedBy, type Bones } from '../tools/renderer/review/bones.mts';
import { ROOMS, faults, follows, kinds, pages, twins } from '../tools/renderer/rooms/pages.mts';
import { canopy, says, table, withTable } from '../tools/renderer/tiles.mts';
import * as book from '../tools/renderer/tiles/book.mts';
import * as kits from '../tools/renderer/rooms/kits.mts';
import { pairs, verdict } from '../tools/renderer/rooms/gate.mts';
import * as library from '../tools/renderer/library.mts';

let failed = 0;
function test(name: string, fn: () => void): void { try { fn(); console.log(`ok   ${name}`); } catch (e) { failed++; console.error(`FAIL ${name}\n     ${(e as Error).message}`); } }

const all = pages();
test('every room has a folder that can be read', () => {
    assert.deepEqual(all.map(p => p.room), Array.from({ length: 127 }, (_, i) => i.toString(16).padStart(2, '0')));
    assert.deepEqual(all.flatMap(p => faults(p).map(f => `${p.room}: ${f}`)), []);
});
test('each says in words what the place is, its shape and what to look out for', () => {
    for (const p of all) {
        const text = readFileSync(join(ROOMS, p.room, 'README.md'), 'utf8');
        assert.ok(text.startsWith(`# ${p.room.toUpperCase()}: ${p.says}\n`), `${p.room}: the title is not what room.json says`);
        assert.ok(text.includes('**Shape.**') && text.includes('**Look out for.**'), `${p.room}: shape, look out for`);
    }
});
test('nearly equal rooms share biome, tags, walls, floors and program, or say why not', () => {
    assert.deepEqual(twins(all), []);
    const room = (r: string, of: string, more: object = {}) => ({ ...all[0], room: r, mesh: undefined, twin: { of, by: 'as is' as const }, ...more }), told = (...l: Parameters<typeof twins>[0]): string[] => twins(l);
    assert.deepEqual(told(room('01', '02'), room('02', '01')), []);
    assert.match(told(room('01', '02'), room('02', '03')).join(), /01: its twin 02 does not say so/);
    assert.match(told(room('01', '02', { walls: [1] }), room('02', '01', { walls: [2] }))[0], /"walls" is not as in its twin/);
    assert.deepEqual(told(room('01', '02', { walls: [1], twin: { of: '02', by: 'as is', unlike: { walls: 'a storey more' } } }), room('02', '01', { walls: [2] })), []);
});
test('the list of bodies is up to date, and drawings of the ceiling lie (node tools/renderer/tiles.mts index)', () => {
    assert.equal(readFileSync(join(book.FOLDER, 'meshes.md'), 'utf8'), book.meshes());
    const marks = [...book.entries().values()].filter(e => e.marks === 'ceiling'); assert.ok(marks.length > 60);
    for (const e of marks) assert.ok(book.formsIn(e.form).some(f => ['top', 'hole', 'round', 'level'].includes(f)), `${e.thing} ${e.tile}: ${e.form}`);
});
test('index, facts, tables and the parts in C are up to date (node tools/renderer/rooms/pages.mts)', () => assert.deepEqual(follows(all).filter(([f, s]) => !existsSync(f) || readFileSync(f, 'utf8') !== s).map(([f]) => f), []));
test('every room is in one kit, and a kit names what exists (docs/3d/kits.md)', () => {
    const list = kits.kits(), rooms = all.map(p => p.room);
    assert.deepEqual(kits.faults(list, rooms), []);
    const bad = { a: { ...list.castle, rooms: '00 01', pilot: '02', programs: ['nothing'] }, b: { ...list.castle, rooms: '01', pilot: '01' } };
    assert.equal(kits.faults(bad, ['00', '01', '02']).length, 4);       // the program, the pilot, 01 twice, 02 nowhere
});
test('the next part is the one most rooms wait for', () => {
    const thing = (form: string, rooms: string, mesh?: object) => ({ is: 'fixture', form, rooms, mesh, tiles: {} }) as unknown as book.ThingFile;
    const list = kits.parts([['k/floor', thing('level', '01 02 03')], ['k/wall', thing('wall', '01 02 03')], ['k/barrel', thing('round', '01 02', { kind: 'built', by: 'x.mts', as: 'a', in: '01' })]]);
    assert.deepEqual(kits.ranked(list).map(p => [p.thing, p.waits.length]), [['k/wall', 3], ['k/barrel', 1]]);
    assert.deepEqual(kits.ranked(list, ['01']).map(p => p.thing), ['k/wall']);
});
test('a brief is short enough to start with', () => { for (const p of all) { const n = kits.brief(p.room).length; assert.ok(n > 300 && n < 9000, `${p.room}: ${n} letters`); } });
test('the gate stops what costs the player something, and only points at the rest', () => {
    const f = (rule: string, severity: string) => ({ rule, severity, at: [0, 0, 8, 8], says: 's' }) as unknown as Parameters<typeof verdict>[0][number];
    assert.equal(verdict([f('crooked', 'A'), f('hole', 'B')], 0.2).go, true); assert.equal(verdict([f('hole', 'A')], 0.2).go, false);
    assert.equal(verdict([], 1.5).go, false); assert.equal(verdict([], null).go, false);
});
test('the sheet puts each place beside itself', () => {
    const sheet = (from: number) => ({ width: 3, data: Buffer.from(Array.from({ length: 3 }, (_, i) => [from + i, 0, 0, 0]).flat()) }), made = pairs(sheet(1), sheet(11), 3);
    assert.equal(made.width, 4); assert.deepEqual([...made.data].filter((_, i) => i % 4 === 0), [1, 11, 2, 12, 3, 13, 90, 90]);
});
test('rules are known, and each is asked somewhere', () => {
    const asked = new Set([...Object.values(BIOMES).flatMap(b => b.rules), ...Object.values(TAGS).flatMap(t => t.adds ?? [])]);
    for (const r of [...asked, ...Object.values(TAGS).flatMap(t => t.drops ?? [])]) assert.ok(RULES[r], `there is no rule ${r}`);
    assert.deepEqual(Object.keys(RULES).filter(r => !asked.has(r)), []);
});
test('a page with a slip is found', () => {
    const p = { ...all[0], biome: 'moon', tags: ['blue'], widgets: [{ what: 'gourd', at: [[1, 2, 3]] }], except: [{ rule: 'upright', why: 'so' }] } as unknown as Page;
    assert.equal(faults(p).length, 4);
});
test('a part said by hand goes into C as a rectangle from corner to corner', () => assert.match(kinds([{ ...all[0], room: '3a', parts: [{ is: 'bone', at: [[8, 16, 32, 64]], why: 'a wall' }] }]), /\{ 0x3A, kM3dBone, 8, 16, 40, 80 \}, +\/\* a wall \*\//));

/* ---- a room of boxes, 320 x 256 in the picture, floor 32 to 288 by 96 to 224, walls 64 high ---- */
type P = [number, number, number];
const W = 320, H = 256;
function room(o: { wedge?: boolean; west?: boolean; south?: boolean; gourd?: boolean; glued?: boolean } = {}): Body {
    const corners: number[] = [], part: number[] = [], walls: Wall[] = [];
    const quad = (is: number, a: P, b: P, c: P, d: P): void => { for (const p of [a, b, c, a, c, d]) corners.push(...p, 0.5, 0.5, 1); part.push(is, is); };
    const wall = (normal: P, area: number, x: number, z: number, low = 0, high = 64): void => { walls.push({ area, x, y: (low + high) / 2, z, normal, low, high, west: x, east: x, north: z, south: z }); };
    quad(PART.bone, [32, 0, 96], [288, 0, 96], [288, 0, 288], [32, 0, 288]);
    quad(PART.bone, [0, 64, 32], [320, 64, 32], [320, 64, 96], [0, 64, 96]), quad(PART.bone, [32, 64, 96], [288, 64, 96], [288, 0, 96], [32, 0, 96]), wall([0, 0, 1], 256 * 64, 160, 96);
    quad(PART.bone, [288, 64, 96], [320, 64, 96], [320, 64, 288], [288, 64, 288]), wall([-1, 0, 0], 128 * 64, 288, 160);
    if (o.west !== false) quad(PART.bone, [0, 64, 96], [32, 64, 96], [32, 64, 288], [0, 64, 288]), wall([1, 0, 0], 128 * 64, 32, 160);
    // The southern wall stands where its rim is painted: 64 further south than the floor's last row.
    if (o.south !== false) quad(PART.bone, [0, 64, 288], [320, 64, 288], [320, 64, 320], [0, 64, 320]), wall([0, 0, -1], 256 * 64, 160, 288);
    if (o.wedge) wall([0.7, 0.7, 0], 200 * 90, 60, 160);
    if (o.gourd !== false) for (const [a, b, c, d] of [[[96, 28, 148], [128, 28, 148], [128, 0, 148], [96, 0, 148]], [[96, 28, 124], [128, 28, 124], [128, 28, 148], [96, 28, 148]]] as P[][]) quad(PART.widget, a, b, c, d);
    const at = Float32Array.from(corners), n = at.length / 18, w = W / 4, h = H / 4, nodes = w * h, zero = new Float32Array(nodes), none = new Uint8Array(nodes), walk = new Uint8Array(nodes);
    for (let y = 24; y < 56; y++) for (let x = 8; x < 72; x++) walk[y * w + x] = x >= 24 && x < 32 && y >= 31 && y < 37 ? 0 : 1;
    const sheet = { x: 0, y: 0, w: 1, h: 1, dots: new Uint32Array([0xFFFFFFFF]) }, cells = W / 16 * H / 16;
    return { room: 0xFF, outdoors: false, him: [160, 160], meshes: [{ texture: 0, first: 0, count: n * 3, oneSided: 0 }], textures: [sheet], at, triangles: n, meshOf: new Uint8Array(n), part: Uint8Array.from(part), walls, w: W, h: H,
        glued: o.glued ? [0, 1, 2].map(k => ({ x: 96, y: 8 * k, z: 140, long: 8 })) : [],
        map: { w, h, low: zero, high: zero, level: zero, walk, cover: none, floor: [zero, zero, zero, zero], words: new Uint16Array(cells), top: zero, ground: none, over: none, crown: zero },
        cells: { w: W / 16, h: H / 16, hash: [new Uint32Array(cells), new Uint32Array(cells)], word: [new Uint16Array(cells), new Uint16Array(cells)] } } as unknown as Body;
}
const bones = (o?: Parameters<typeof room>[0]): Bones => { const b = room(o); return bonesOf(b, b.map.walk, [[96, 120, 32, 32]]); };
const page = (o: Partial<Page> = {}): Page => ({ room: 'ff', says: 'a box', biome: 'indoor', tags: [], walls: [64], floors: [0], widgets: [{ what: 'gourd', at: [[96, 120, 32, 32]] }], decoration: [], ...o });
const broken = (b: Bones, p = page(), findings: Parameters<typeof judge>[1] = []): string => judge(b, findings, p).filter(v => v.ok === false).map(v => v.rule).join(' ');

test('a box with a gourd in it keeps every rule of a room indoors', () => assert.equal(broken(bones()), ''));
test('the southern wall counts, though it stands a wall’s height further south', () => {
    assert.ok(bones().round.every(s => closedBy(s) > 0.9), JSON.stringify(bones().round));
    assert.equal(broken(bones({ south: false })), 'round');
    assert.equal(broken(bones({ west: false })), 'round');
    assert.equal(broken(bones({ south: false }), page({ tags: ['cut-away'] })), '');
});
test('a wedge breaks the angle, a wrong height the height', () => {
    assert.equal(broken(bones({ wedge: true })), 'upright');
    assert.equal(broken(bones(), page({ walls: [96] })), 'height');
});
test('a widget that is one with the wall, or not there at all, is told with its place', () => {
    assert.equal(broken(bones({ glued: true })), 'apart');
    const v = judge(bones({ gourd: false }), [], page()).find(q => q.rule === 'there')!;
    assert.equal(v.ok, false); assert.match(v.is, /gourd at 96,120: nothing/);
});
test('a wood of upright walls is no wood, and a flat one is flat', () => {
    assert.match(broken(bones(), page({ biome: 'forest' })), /inclines/);
    const flat = { ...bones(), area: 0, relief: 0, rims: [] } as Bones;
    assert.match(broken(flat, page({ biome: 'forest' })), /relief/);
    assert.equal(broken(flat, page({ biome: 'test', tags: ['flat'], widgets: [] })), '');
});
test('a hole breaks the first rule', () => assert.equal(broken(bones(), page(), [{ rule: 'hole', severity: 'A', at: [1, 2, 3, 4], ground: [1, 2, 3, 4], size: 200, from: 0, to: 0, says: '' }]), 'closed'));
test('a tag adds and takes away; what an eye must tell is a question', () => {
    const p = page({ tags: ['pit', 'flat'] });
    assert.ok(rulesOf(p).includes('pit') && !rulesOf(p).includes('upright'));
    assert.ok(questions(p).includes('pit') && questions(p).every(q => !RULES[q].test));
});
test('an excuse needs the rule and keeps its reason', () => {
    const v = judge(bones({ wedge: true }), [], page({ except: [{ rule: 'upright', why: 'the wedge is a tent' }] })).find(q => q.rule === 'upright')!;
    assert.equal(v.ok, true); assert.equal(v.why, 'the wedge is a tent');
});
test('ways and objects are the room’s rules too: B breaks one, C is a remark, and not looked at is no verdict', () => {
    const f = (rule: string, severity: string) => ({ rule, severity, at: [1, 2, 3, 4], ground: [1, 2, 3, 4], size: 1, from: 0, to: 0, says: '' }) as Parameters<typeof judge>[1][number], say = (list: ReturnType<typeof f>[], more = {}): string[] => judge(bones(), list, page({ tags: ['canopy'] }), more).filter(v => v.ok === false).map(v => v.rule);
    assert.ok(say([f('tunnel', 'B')]).includes('carried') && say([f('way', 'A')]).includes('carried') && !say([f('tunnel', 'C')]).includes('carried'));
    assert.ok(!say([f('object', 'A')]).includes('objects'), 'without a run for them'); assert.ok(say([f('object', 'A')], { changes: 3, looked: 3 }).includes('objects'));
    assert.match(judge(bones(), [f('canopy', 'B')], page({ tags: ['canopy'] })).find(v => v.rule === 'canopy')!.is, /lie on the way beneath/);
});

/* ---- every drawing: docs/3d/tiles ---- */
const README = readFileSync(join(book.FOLDER, 'README.md'), 'utf8'), LIST = readFileSync(join(book.FOLDER, 'index.md'), 'utf8');
test('the words for the drawings are known ones, each drawing is in one file, and each name leads somewhere', () => assert.deepEqual(book.faults(), []));
test('the table and the list of canopy are up to date (node tools/renderer/tiles.mts index)', () => {
    assert.ok(LIST === withTable(LIST, table()), 'docs/3d/tiles/index.md');
    assert.ok(readFileSync(join(book.FOLDER, '../../../src/soe_maps3d_canopy.inc'), 'utf8') === canopy(book.entries()), 'src/soe_maps3d_canopy.inc');
    assert.ok(readFileSync(join(book.FOLDER, '../../../src/soe_maps3d_says.inc'), 'utf8') === says(book.entries()), 'src/soe_maps3d_says.inc');
});
test('the page explains every form there is, and no other', () => {
    const rows = README.slice(README.indexOf('**Forms**'), README.indexOf('**Canopy**')).split('\n').filter(l => l.startsWith('| `')).flatMap(l => [...l.split('|')[1].matchAll(/`([^`]+)`/g)].map(m => m[1]));
    assert.deepEqual(rows.sort(), Object.keys(book.FORMS).sort());
});
test('a slip in the words is told', () => {
    const good = { says: 'a wall', is: 'fixture', material: 'stone', form: 'top, wall', use: 'wall' } as const;
    assert.deepEqual(book.wrong(good, true), []); assert.deepEqual(book.wrong({ says: 'its left end' }, false), []);
    assert.equal(book.wrong({ ...good, material: 'cheese' as string, form: 'top wall', looks: 'up' }, true).length, 3); assert.equal(book.wrong({ says: 'a wall' }, true).length, 4);
});
test('codes of a sheet become drawings, each once and none forgotten', () => {
    assert.deepEqual(book.codesIn('A1-A3 b7,AA2'), ['A1', 'A2', 'A3', 'B7', 'AA2']); assert.throws(() => book.codesIn('A3-B4')); assert.throws(() => book.codesIn('A9-A2'));
    const thing = (tiles: Record<string, string>) => ({ things: [{ name: 'common/wall', says: 'a wall', is: 'fixture', material: 'stone', form: 'wall', use: 'wall', tiles }] }) as book.Written, code = { A1: '00000001', A2: '00000002' };
    const { things, wrong } = book.resolveCodes(thing({ 'A1-A2': 'a piece' }), code);
    assert.deepEqual(wrong, []); assert.deepEqual(things.get('common/wall')!.tiles, { '00000001': { says: 'a piece' }, '00000002': { says: 'a piece' } });
    assert.match(book.resolveCodes(thing({ A1: 'a piece' }), code).wrong.join(), /1 without words: A2/); assert.match(book.resolveCodes(thing({ 'A1-A2': 'a piece', A1: 'again' }), code).wrong.join(), /A1 is in/);
    assert.deepEqual(JSON.parse(book.print(things.get('common/wall')!)), things.get('common/wall'));
});
test('what a graphic is told as: walls and stairs are the room, a flower adorns, a gourd stands in it, and canopy has a list of its own', () => {
    const as = (is: string, form: string, use: string): string | null => book.saysOf({ is, form, use } as book.Entry);
    assert.deepEqual([as('ground', 'level', 'floor'), as('ground', 'wall', 'wall'), as('ground', 'stairs', 'stairs'), as('ground', 'top, wall', 'wall')], ['kSaysFloor', 'kSaysWall', 'kSaysRoom', 'kSaysRoom']);
    assert.deepEqual([as('decoration', 'card', 'plant'), as('fixture', 'ball', 'container'), as('fixture', 'water', 'water'), as('canopy', 'hang', 'canopy')], ['kSaysAdorns', 'kSaysStands', 'kSaysRoom', null]);
});
test('what hangs is written for the game in rising order, as it looks it up', () => {
    const of = (tile: string, is: string) => [tile, { tile, is }] as [string, book.Entry], text = canopy(new Map([of('f0000000', 'canopy'), of('0000abcd', 'canopy'), of('00000001', 'ground')]));
    assert.deepEqual(text.match(/0x[0-9A-F]{8}/g), ['0x0000ABCD', '0xF0000000']);
});

/* ---- widgets and decoration: docs/3d/library ---- */
test('the library names things there are, and its two pages are up to date (node tools/renderer/library.mts)', () => {
    const { bad, files } = library.all();
    assert.deepEqual(bad, []); assert.deepEqual(files.filter(([f, s]) => !existsSync(f) || readFileSync(f, 'utf8') !== s).map(([f]) => f), []);
});
test('what stops one is a widget, what one walks over adorns, and walls are in neither list', () => {
    const of = (is: string, game: string, widget?: string) => library.kindOf({ is, ...(widget ? { widget } : {}), tiles: { a: { says: 'a piece', game } } } as never);
    assert.equal(of('decoration', 'back layer, shut'), 'widget'); assert.equal(of('decoration', 'back layer, open'), 'decoration'); assert.equal(of('ground', 'back layer, shut'), null);
    assert.equal(of('canopy', 'front layer, hides people, open'), 'decoration'); assert.equal(of('canopy', 'front layer, hides people, open', 'palm'), 'widget');
});
test('a slip in the library is told', () => {
    const things = new Map(book.paths().slice(0, 1).map(id => [id, book.read(id)])), id = [...things.keys()][0], good = { name: 'Thing', colour: 'grey', size: [16, 16, 8], form: 'box', collision: 'solid', hidden: 'floor' } as library.Entry;
    assert.deepEqual(library.faults('widget', { [id]: good }, things), []);
    assert.equal(library.faults('widget', { [id]: { ...good, colour: '#aabbcc', collision: 'maybe' as 'solid', form: 'blob', size: [1, 2] as never } }, things).length, 4);
    assert.equal(library.faults('widget', { 'moon/cheese': good }, things).length, 1);
});
process.exitCode = failed ? 1 : 0;
