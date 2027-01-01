// The reviewer of 3D rooms (tools/renderer/review*, docs/3d/reviewing.md) on made-up rooms: a sound one has no fault, and each kind of fault is found and named at its place.
// No ROM, no program. Run: node tests/review.test.mts
import assert from 'node:assert';
import { readFileSync } from 'node:fs';
import { accepted, badness, measure } from '../tools/renderer/review.mts';
import type { Body } from '../tools/renderer/review/body.mts';
import { floating, type Finding } from '../tools/renderer/review/checks.mts';
import { EMPTY, formsOf, odd, table, usual, word, type Cell, type Named } from '../tools/renderer/review/forms.mts';
import { flood } from '../tools/renderer/review/reach.mts';
import { pointAt, see, side } from '../tools/renderer/review/see.mts';
import { batches, broken, changesOf, statesOf, toggle, type Change, type Decoded } from '../tools/renderer/review/objects.mts';
import { STEP, behind, closed as shutFor, crossings, enter, everywhere, flood as onPlanes, form, passes, type Crossing } from '../tools/renderer/review/planes.mts';
import { borders } from '../tools/renderer/review/border.mts';
import { ravines } from '../tools/renderer/review/ravine.mts';
import { asked, canopies, ceilings, marked, mistagged, otherwise, thickets, type Book } from '../tools/renderer/review/tiles.mts';
import { plugs, remains } from '../tools/renderer/review/bare.mts';
import { plumb, tunnels, type Measured } from '../tools/renderer/review/tunnels.mts';
import type { Entry, Entry as BookEntry } from '../tools/renderer/tiles/book.mts';

let failed = 0;
function test(name: string, fn: () => void): void { try { fn(); console.log(`ok   ${name}`); } catch (e) { failed++; console.error(`FAIL ${name}\n     ${(e as Error).message}`); } }

type P = [number, number, number];
const W = 320, H = 256;
/** A room 320 x 256 of flat pieces: floor in the middle, 16 to 304 by 96 to 224, at height 0. A piece is painted where the game's picture shows it, at row z - y. */
class Room {
    corners: number[] = []; meshes: { texture: number; first: number; count: number; oneSided: number }[] = [];
    level = new Float32Array(W / 4 * H / 4); walk = new Uint8Array(W / 4 * H / 4); top = new Float32Array(W / 4 * H / 4).fill(-1); words = new Uint16Array(W / 16 * H / 16).fill(0x101F);
    outdoors: boolean;
    constructor(outdoors = false) { this.outdoors = outdoors; for (let y = 24; y < 56; y++) for (let x = 4; x < 76; x++) this.walk[y * 80 + x] = 1; for (let y = 6; y < 14; y++) for (let x = 1; x < 19; x++) this.words[y * 20 + x] = 0x1010; }
    quad(texture: number, a: P, b: P, c: P, d: P, squeeze = 1): this {
        const first = this.corners.length / 6;
        for (const p of [a, b, c, a, c, d]) this.corners.push(p[0], p[1], p[2], p[0], a[2] - a[1] + (p[2] - p[1] - a[2] + a[1]) * squeeze, 1);
        this.meshes.push({ texture, first, count: 6, oneSided: 0 });
        return this;
    }
    level4(texture: number, x0: number, z0: number, x1: number, z1: number, y: number): this { return this.quad(texture, [x0, y, z0], [x1, y, z0], [x1, y, z1], [x0, y, z1]); }
    /** A side wall's face: its paint goes on beside it. */
    side(x: number, z0: number, z1: number, high: number): this { this.quad(4, [x, high, z0], [x, high, z1], [x, 0, z1], [x, 0, z0]); const n = this.corners.length; [0, z1 - z0, z1 - z0, 0, z1 - z0, 0].forEach((u, k) => { this.corners[n - 36 + k * 6 + 3] = 40 + u, this.corners[n - 36 + k * 6 + 4] = [0, 0, high, 0, high, high][k]; }); return this; }
    front(texture: number, x0: number, x1: number, z: number, low: number, high: number): this { return this.quad(texture, [x0, high, z], [x1, high, z], [x1, low, z], [x0, low, z]); }
    /** The hollow box a room should be: floor, walls 64 high all round, their tops. */
    static sound(outdoors = false): Room {
        const r = new Room(outdoors).level4(0, 16, 96, 304, 224, 0).front(0, 16, 304, 96, 0, 64).level4(0, 0, 32, 320, 96, 64).level4(0, 0, 224, 320, 288, 64).side(16, 96, 224, 64).side(304, 96, 224, 64);
        for (const [x0, x1] of [[0, 16], [304, 320]]) r.level4(0, x0, 96, x1, 224, 64);
        for (let y = 0; y < 64; y++) for (let x = 0; x < 80; x++) { const i = y * 80 + x; r.top[i] = r.walk[i] ? 0 : 64; }
        return r;
    }
    body(): Body {
        const at = Float32Array.from(this.corners), n = at.length / 18, meshOf = new Uint8Array(n), dots = Uint32Array.from({ length: W * (H + 64) }, (_, i) => 0xFF000000 | ((i * 2654435761 >>> 8) & 0x3F3F3F) + 0x404040);
        for (const m of this.meshes) meshOf.fill(m.texture, m.first / 3, (m.first + m.count) / 3);
        const nodes = W / 4 * H / 4, sheet = { x: 0, y: -32, w: W, h: H + 64, dots }, zero = (): Float32Array => new Float32Array(nodes), cover = new Uint8Array(nodes), low = Float32Array.from(this.level, (v, i) => this.walk[i] ? v : 64);
        const cells = W / 16 * H / 16, none = (): Uint32Array => new Uint32Array(cells), bare = (): Uint16Array => new Uint16Array(cells);
        return { part: new Uint8Array(n).fill(1), walls: [], glued: [], room: 0xFF, outdoors: this.outdoors, meshes: this.meshes, textures: Array.from({ length: 8 }, () => sheet), at, triangles: n, meshOf, w: W, h: H, him: [160, 160],
            map: { w: W / 4, h: H / 4, low, high: zero(), level: this.level, walk: this.walk, cover, floor: [this.level, this.level, this.level, this.level], words: this.words, top: this.top, ground: cover, over: cover, crown: zero() },
            cells: { w: W / 16, h: H / 16, hash: [none(), none()], word: [bare(), bare()] } };
    }
}
const bad = (r: Room): Finding[] => measure(r.body(), null).filter(f => f.severity !== 'C'), rules = (r: Room): string => [...new Set(bad(r).map(f => f.rule))].sort().join();

test('a sound box has nothing to tell', () => assert.equal(rules(Room.sound()), ''));
test('a wall that stands out of true is found, an even one is told apart from a crumpled one', () => {
    const even = Room.sound().quad(0, [100, 60, 120], [180, 60, 120], [180, 0, 160], [100, 0, 160]);
    for (let y = 30; y < 40; y++) for (let x = 25; x < 45; x++) even.walk[y * 80 + x] = 0, even.words[(y >> 2) * 20 + (x >> 2)] = 0x101F, even.top[y * 80 + x] = 60;
    const f = bad(even).filter(q => q.rule === 'lean');
    assert.equal(f.length, 1, rules(even)); assert.deepEqual([f[0].ground[0], f[0].ground[2]], [100, 80]); assert.match(f[0].says, /even slope from \d+ to \d+/);
});
test('indoors a surface between floor and top of the wall is neither', () => {
    const r = Room.sound().level4(0, 40, 120, 200, 168, 30);
    for (let y = 24; y < 56; y++) for (let x = 10; x < 50; x++) r.walk[y * 80 + x] = 0, r.words[(y >> 2) * 20 + (x >> 2)] = 0x101F;
    assert.ok(bad(r).some(f => f.rule === 'middle' && f.from === 30));
    r.outdoors = true;
    assert.ok(!bad(r).some(f => f.rule === 'middle'), 'outside a terrace is right');
});
test('a stone in the air is found, one on the ground is not', () => {
    assert.ok(!rules(Room.sound().front(3, 100, 124, 160, 0, 20)).includes('float'));
    const f = bad(Room.sound().front(3, 100, 124, 160, 24, 44)).find(q => q.rule === 'float')!;
    assert.deepEqual(f.at, [100, 116, 24, 20]); assert.match(f.says, /at least 2[345] between/);
});
test('a large picture that stands alone is paper; at the wall it hangs there', () => {
    assert.ok(measure(Room.sound().front(3, 100, 180, 170, 0, 60).body(), null).some(f => f.rule === 'card'));
    assert.ok(!measure(Room.sound().front(3, 100, 180, 98, 0, 60).body(), null).some(f => f.rule === 'card'));
});
test('paint drawn out is seen from where one walks', () => assert.ok(rules(Room.sound().quad(4, [120, 60, 140], [200, 60, 140], [200, 0, 141], [120, 0, 141], 0.05)).includes('smear')));
test('a hole with the room round it', () => {
    const r = new Room().level4(0, 0, 32, 320, 150, 0).level4(0, 0, 170, 320, 288, 0).level4(0, 0, 150, 140, 170, 0).level4(0, 180, 150, 320, 170, 0), f = bad(r).find(q => q.rule === 'hole')!;
    assert.ok(Math.abs(f.at[0] + f.at[2] / 2 - 160) < 6 && Math.abs(f.at[1] + f.at[3] / 2 - 160) < 6, String(f.at));
});
test('light stopped where nothing stands', () => { const r = Room.sound(); for (let y = 36; y < 46; y++) for (let x = 30; x < 40; x++) r.top[y * 80 + x] = 50; assert.ok(rules(r).includes('shadow')); });
test('a floor that jumps under who walks on, only where he gets to', () => {
    const r = Room.sound(); for (let y = 40; y < 56; y++) for (let x = 4; x < 76; x++) r.level[y * 80 + x] = 30;
    assert.ok(bad(r).some(f => f.rule === 'way' && f.from === 0 && f.to === 30));
    for (let x = 1; x < 19; x++) r.words[10 * 20 + x] = 0x101F;        // a wall between the two: he never comes to the other
    r.walk.fill(0, 40 * 80, 44 * 80);
    assert.ok(!bad(r).some(f => f.rule === 'way'));
});
test('indoors the south is as high as the north', () => {
    const r = Room.sound(), b = r.body(); for (let y = 56; y < 64; y++) for (let x = 0; x < 80; x++) b.map.low[y * 80 + x] = 0;
    assert.ok(measure(b, null).some(f => f.rule === 'south' && f.to >= 40));
});
test('who gets where: a tile open to both planes keeps the plane', () => {
    const m = new Room().body().map; m.words.fill(0x101F); m.walk.fill(1);
    m.words[21] = 0x1010, m.words[22] = 0x1010 | 0x40 | 0x20 ^ 0x10, m.words[23] = 0x1010, m.words[25] = 0x1010;
    const on = flood(m, [[24, 24]]);
    assert.ok(on[6 * 80 + 14] && on[6 * 80 + 6] && !on[6 * 80 + 22], 'the cell behind the wall is out of reach');
});
test('a drawing has one form: the room that differs is told, and a name decides over the crowd', () => {
    const cell = (tile: string, x: number, form: Cell['form']): Cell => ({ x, y: 0, layer: 0, tile, form }), up: Cell['form'] = [0, 1, 0, 0], flat: Cell['form'] = [1, 0, 0, 0], round: Cell['form'] = [0.1, 0.1, 0.8, 0.8];
    const all = { a: [cell('t', 0, up), cell('t', 16, up)], b: [cell('t', 0, up)], c: [cell('t', 0, up)], d: [cell('t', 0, flat), cell('p', 16, flat)] }, use = usual(all), grid = { cells: { w: 4, h: 1 } };
    assert.equal(word(use.get('t')!.form), 'stands upright');
    assert.equal(odd(grid, all.a, use, []).length, 0);
    assert.match(odd(grid, [all.d[0]], use, [])[0].says, /elsewhere stand upright \(4 of 5 places, in a b c\) lie level here/);
    const pipe = [{ name: 'half pipe', is: 'round' as const, says: 'a round trough', tiles: ['p'] }];
    assert.match(odd(grid, [all.d[1]], use, pipe)[0].says, /half pipe: a round trough; here it lies level/);
    assert.equal(odd(grid, [cell('p', 0, round)], use, pipe).length, 0);
});
test('the table the mod reads is written from the names', () => {
    const file = (f: string): string => readFileSync(new URL(`../${f}`, import.meta.url), 'utf8');
    assert.equal(file('src/soe_maps3d_forms.inc'), table(JSON.parse(file('tools/renderer/review/forms.json')) as Named[]));
});
test('what somebody looked at and found right is not told again, only that', () => {
    const f = { rule: 'way', at: [100, 100, 40, 16], ground: [100, 100, 40, 16], size: 9, from: 0, to: 9, says: '', severity: 'A' } as Finding, meant = [{ room: '4d', rule: 'way', at: [90, 90, 60, 40] as [number, number, number, number], why: 'nobody walks here' }];
    assert.ok(accepted('4d', f, meant)); assert.ok(!accepted('4e', f, meant)); assert.ok(!accepted('4d', { ...f, rule: 'smear' }, meant)); assert.ok(!accepted('4d', { ...f, at: [300, 100, 40, 16] }, meant));
});
test('worse is worse: A counts more than B, C nothing', () => { const f = (severity: 'A' | 'B' | 'C'): Finding => ({ severity, rule: 'way' }) as Finding; assert.ok(badness([f('A')]) > badness([f('B'), f('B')])); assert.equal(badness([f('C')]), 0); });
test('from the side one sees the box: a dot of the picture names its place', () => {
    const b = Room.sound().front(3, 100, 124, 160, 0, 20).body(), look = side(112, 10, 160, 0, 0, 2, 200, 100), s = see(b, look, 200, 100), i = 50 * 200 + 100, p = pointAt(b, look, s.tri[i], 100, 50);
    assert.ok(Math.abs(p[0] - 112) < 1 && Math.abs(p[1] - 10) < 1, p.join()); assert.equal(Math.round(p[2]), 160);
});

/* ---- levels: docs/3d/tunnels.md ---- */
const P1 = 0x1010, P2 = 0x1020, SHUT = 0x101F, THROUGH = 0x40;
/** A room of cells from words, and who gets where from which cell on which plane. */
const grid = (rows: number[][]) => ({ cw: rows[0].length, ch: rows.length, words: rows.flat() });
const bits = (g: ReturnType<typeof grid>, from: [number, number, number][], cx: number, cy: number): number => onPlanes(g, from.map(([x, y, l]) => [(y * 4 + 2) * g.cw * 4 + x * 4 + 2, l]))[(cy * 4 + 2) * g.cw * 4 + cx * 4 + 2];
test('a level: another plane is shut, unless the cell passes one through, and then one keeps his own', () => {
    assert.equal(form(P1, 1), 0); assert.equal(form(P1, 2), 15); assert.equal(form(SHUT, 1), 15);
    assert.ok(passes(P1 | THROUGH)); assert.equal(form(SHUT | THROUGH, 2), 0, 'a shut cell of plane 1 lets plane 2 pass'); assert.equal(form(SHUT | THROUGH, 1), 15);
    assert.equal(enter(P1 | THROUGH, 2), 2); assert.equal(enter(P1, 1), 1); assert.equal(enter(P2 | 0x2000, 2), 2 | STEP, 'an open cell remembers that he may step down');
    assert.ok(shutFor(0x1012, 1, 2, 12) && !shutFor(0x1012, 1, 12, 2), 'a slant is half open');
});
test('the smaller plane is on top: who has the greater number is behind what the room paints over people', () => {
    assert.ok(behind(P1, 2)); assert.ok(!behind(P1, 1), 'on its own plane the cell says so itself'); assert.ok(behind(0x0010, 1)); assert.ok(!behind(P2, 1));
});
// A bridge from west to east on plane 1, a way from north to south on plane 2 below it; both meet at the middle cell.
const BRIDGE = grid([[SHUT, P2, SHUT], [P1, P1 | THROUGH, P1], [SHUT, P2, SHUT]]);
test('a bridge is found from the data: two get to one place, each on his own plane', () => {
    const from: [number, number, number][] = [[0, 1, 1], [1, 0, 2]];
    assert.equal(bits(BRIDGE, from, 1, 1), 1 << 1 | 1 << 2); assert.equal(bits(BRIDGE, [[0, 1, 1]], 1, 0), 0, 'from the bridge nobody gets below it');
    const on = onPlanes(BRIDGE, everywhere(BRIDGE)), [c, ...more] = crossings(BRIDGE, on, new Uint8Array(on.length));
    assert.equal(more.length, 0); assert.deepEqual([c.kind, c.top, c.under, c.at, c.ways], ['over', 1, 2, [16, 16, 16, 16], 'ns']);
});
test('a tunnel on one plane has two mouths; with one it is the back of a wall', () => {
    const row = (...w: number[]) => w, back = 0x0010, g = grid([row(P1, back, back, P1)]), roofs = Uint8Array.from({ length: 16 * 4 }, (_, i) => i % 16 >= 4 && i % 16 < 12 ? 1 : 0), on = onPlanes(g, everywhere(g));
    assert.deepEqual(crossings(g, on, roofs).map(c => [c.kind, c.at, c.ways]), [['below', [16, 0, 32, 16], 'ew']]);
    const dead = grid([row(P1, back, back, SHUT)]);
    assert.equal(crossings(dead, onPlanes(dead, everywhere(dead)), roofs).length, 0);
});
test('the body at a crossing: a deck, a floor and room for a head, or it is told which of them is missing', () => {
    const b = Room.sound().body(), whole: Measured = { kind: 'over', at: [100, 100, 16, 16], top: 1, under: 2, nodes: [2026], ways: 'ns', up: 48, low: 0, beside: 48, deck: 1, off: 0, floor: 1, head: 1, falls: [] }, told = (m: Partial<Measured>): string => tunnels(b, () => false, [{ ...whole, ...m }]).map(f => `${f.severity} ${f.says}`).join('; ');
    assert.equal(told({}), ''); assert.match(told({ up: 0 }), /^A .*both stand on one level/); assert.equal(told({ up: 0, beside: 0 }), '', 'a ladder: one floor');
    assert.match(told({ deck: 0.2, off: 20 }), /^B .*nothing carries the one on top/); assert.match(told({ floor: 0 }), /no floor is drawn beneath/); assert.match(told({ head: 0 }), /room for a head/);
    assert.match(told({ falls: [{ x: 1, y: 2, plane: 2, from: 0, to: 48 }] }), /plane 2 falls or leaps from 0 to 48 at 1,2/);
});
test('a plumb line meets every floor, the lowest first', () => { const down = plumb(Room.sound().level4(0, 100, 130, 180, 190, 48).body()); assert.deepEqual(down(150, 145), [0, 48]); assert.deepEqual(down(60, 160), [0]); });

/* ---- what changes: docs/3d/objects.md ---- */
/** 6 x 4 cells; object 0 opens a wall in two steps, object 1 only blinks, object 2 shuts a way without a new picture. */
const decoded = (states: Record<number, number>): Decoded => {
    const field = (v: number): number[][] => Array.from({ length: 4 }, () => Array<number>(6).fill(v)), d = { layer1VramWords: field(1), layer2VramWords: field(2), collisionWords: field(P1), objects: [{ states: [0, 0] }, { states: [0] }, { states: [0] }] };
    d.collisionWords[1][1] = d.collisionWords[1][2] = SHUT;
    if (states[0] >= 1) d.layer1VramWords[1][1] = 7, d.collisionWords[1][1] = P1;
    if (states[0] >= 2) d.layer1VramWords[1][2] = 7, d.collisionWords[1][2] = P1;
    if (states[2]) d.collisionWords[3][5] = SHUT;
    return d;
};
test('what a state changes is in the data: picture, ways, and the box of both', () => {
    assert.deepEqual(changesOf(decoded).map(c => [c.object, c.state, c.picture, c.ways, c.at]), [[0, 1, 1, 1, [16, 16, 16, 16]], [0, 2, 2, 2, [16, 16, 32, 16]], [2, 1, 0, 1, [80, 48, 16, 16]]]);
    assert.deepEqual(changesOf(decoded, { 0: 2 }).map(c => [c.object, c.state]), [[0, 0], [0, 1], [2, 1]], 'from where the room is now');
});
test('states far apart share a run, near ones and two of one object do not', () => {
    const c = (object: number, x: number, cells = 1): Change => ({ object, state: 1, cells: Array<number>(cells).fill(0), picture: 1, ways: 0, at: [x, 0, 16, 16] });
    assert.deepEqual(batches([c(0, 0), c(1, 40), c(2, 200), c(0, 400)], 1000).map(l => l.map(q => q.object)), [[0, 2], [1, 0]]);
    assert.equal(batches([c(0, 0, 60), c(1, 400, 60)], 1000).length, 2, 'too many new tiles at once are another room');
});
test('the commands that change an object are the ones a script of the room gives', () => {
    assert.deepEqual(toggle({ 13: 2, 12: 1 }), ['poke 108a 0102', 'poke 112a 0000', 'poke fb0 0100']); assert.deepEqual(toggle({}), []);
    assert.deepEqual(statesOf('12=1,13'), { 12: 1, 13: 1 }); assert.throws(() => statesOf('gate'), /<object>=<state>/);
});
test('a state that leaves the old wall standing on the new way is told, one that clears it is not', () => {
    const change: Change = { object: 3, state: 1, cells: [10 * 20 + 9, 10 * 20 + 10], picture: 2, ways: 2, at: [144, 160, 32, 16] }, wall = (r: Room): Room => r.level4(0, 144, 160, 176, 176, 12), shut = wall(Room.sound());
    for (let y = 40; y < 44; y++) for (let x = 36; x < 44; x++) shut.walk[y * 80 + x] = 0;
    for (const c of change.cells) shut.words[c] = SHUT;
    const was = shut.body(), stays = wall(Room.sound()).body(), gone = Room.sound().body(), told = (now: Body): string => broken([change], was, now, now, [], []).map(f => f.says).join('; ');
    assert.match(told(stays), /object 3 in state 1: it opens a way, and a body up to 12 high still stands on 100 % of it/); assert.doesNotMatch(told(gone), /it opens a way/);
    const still = wall(Room.sound()); for (const c of change.cells) still.words[c] = SHUT;
    assert.doesNotMatch(told(still.body()), /it opens a way/, 'shut before and after: a coil in the bog goes, and nobody wades there');
});

/* ---- what a drawing is: docs/3d/tiles ---- */
const entry = (tile: number, e: Partial<Entry>): [string, Entry] => { const t = tile.toString(16).padStart(8, '0'); return [t, { tile: t, thing: 'common/thing', says: '', is: 'fixture', material: 'stone', use: 'wall', form: 'wall', ...e } as Entry]; };
test('a frond that bows out of its own thicket does not hang; over anything else it does', () => {
    const b = Room.sound().front(3, 100, 124, 160, 24, 44).body(), book: Book = new Map([entry(5, { is: 'ground', use: 'undergrowth', material: 'leaves', form: 'bank' })]), told = (): number => floating(b, thickets(b, book)).length;
    assert.equal(told(), 1);
    b.cells.hash[1].fill(5);
    assert.equal(told(), 0);
});
test('what a drawing should look like can be measured, or nothing is said', () => {
    assert.deepEqual(['wall', 'top', 'half pipe', 'top, wall', 'top, level', 'stairs', 'wall, opening', 'round'].map(asked), ['upright', 'level', 'trough', 'box', 'level', null, null, 'round']);
});
test('a drawing is measured by its own dots: a statue before the floor does not make the floor stand', () => {
    const seen = (front: number): Cell[] => {
        const b = Room.sound().front(3, 96, 160, 160, 0, 48).body(), c = b.cells;
        b.textures[1] = { ...b.textures[1], dots: new Uint32Array(b.textures[1].dots.length) };       // BG1 gave its dots to the statue
        for (let y = 7; y < 12; y++) for (let x = 6; x < 10; x++) { const i = y * c.w + x; c.hash[1][i] = 7; if (y < 10) c.hash[0][i] = front; }
        return formsOf(b).filter(q => q.tile === '00000007');
    }, stands = (l: Cell[]): number => l.filter(q => q.form[1] > 0.5).length;
    assert.equal(stands(seen(5)), 0); assert.equal(seen(5).length, 8, 'the two rows below it are measured');
    assert.equal(stands(seen(EMPTY)), 12, 'nothing before it: what stands has its paint');
});
test('a wall that lies is told, in one finding for all of its cells; one that stands is not, nor one another check answers for', () => {
    const book: Book = new Map([entry(1, {})]), cell = (x: number, form: Cell['form']): Cell => ({ x, y: 0, layer: 0, tile: '00000001', form }), lies = [0, 16, 32, 48, 64, 80].map(x => cell(x, [1, 0, 0, 0])), b = { cells: { w: 8, h: 1 } };
    const [f, ...more] = otherwise(b, lies, book);
    assert.equal(more.length, 0); assert.deepEqual([f.rule, f.severity, f.at], ['tile', 'B', [0, 0, 96, 16]]); assert.match(f.says, /6 of 6 cells of common\/thing \(wall: .*90 degrees\): here it lies level/);
    const two = otherwise(b, lies.filter(c => c.x !== 48), book); assert.equal(two.length, 1); assert.match(two[0].says, /5 of 5 .*in 1 more places: 64,0/); assert.equal(two[0].severity, 'C');
    assert.equal(otherwise(b, lies, new Map([entry(1, { form: 'bank' })]))[0].severity, 'C', 'a bank is drawn in many ways'); assert.equal(otherwise(b, lies.map(c => ({ ...c, form: [0, 1, 0, 0] as Cell['form'] })), new Map([entry(1, { form: 'round' })])).length, 0, 'a statue may be a flat piece that stands');
    assert.equal(otherwise(b, lies.map(c => ({ ...c, form: [0, 1, 0, 0] as Cell['form'] })), book).length, 0); assert.equal(otherwise(b, lies, book, new Set(['00000001'])).length, 0);
});
test('a face that looks east stands where it climbs sideways, and lies where it is as high as the top beside it', () => {
    const cells = (form: Cell['form']): Cell[] => [0, 16, 32, 48, 64, 80].map(x => ({ x, y: 0, layer: 0, tile: '00000001', form })), b = { cells: { w: 8, h: 1 } }, told = (form: Cell['form'], looks?: Entry['looks']): number => otherwise(b, cells(form), new Map([entry(1, { looks })])).length;
    assert.deepEqual([told([1, 0, 0, 1], 'w'), told([1, 0, 0, 0], 'w'), told([1, 0, 0, 1])], [0, 1, 1]);
});
test('rock that fades to black is a ravine: it falls, and the ground on both sides is one level', () => {
    const book: Book = new Map([entry(9, { is: 'ground', form: 'cliff', use: 'wall', material: 'rock' })]);
    // The rock is painted from row 96 to 160, black down to 172, then lit ground.
    const pic = (foot: number): Uint32Array => Uint32Array.from({ length: W * H }, (_, i) => { const y = Math.floor(i / W), v = y < 96 || y >= 172 ? 90 : y < 160 ? Math.round(70 + (foot - 70) * (y - 96) / 64) : foot; return (0xFF000000 | v << 16 | v << 8 | v) >>> 0; });
    const room = (r: Room, foot = 4): Finding[] => {
        const b = r.body();
        b.cells.hash[0].fill(EMPTY), b.cells.hash[1].fill(1);
        for (let y = 6; y < 10; y++) for (let x = 0; x < b.cells.w; x++) b.cells.hash[1][y * b.cells.w + x] = 9;
        return ravines(b, pic(foot), book);
    };
    const wall = (): Room => new Room(true).level4(0, 0, 0, W, 160, 64).front(0, 0, W, 160, 0, 64).level4(0, 0, 160, W, H, 0), falls = (): Room => new Room(true).level4(0, 0, 0, W, 96, 0).front(0, 0, W, 96, -64, 0).level4(0, 0, 160, W, H, 0);
    const [f, ...more] = room(wall());
    assert.equal(more.length, 0); assert.deepEqual([f?.rule, f?.severity, f?.at[0], f?.at[2]], ['ravine', 'A', 0, W]); assert.match(f.says, /stands 6\d above the ground beside it/);
    assert.equal(room(falls()).length, 0, 'the far side of a ravine');
    assert.equal(room(wall(), 60).length, 0, 'a cliff that ends on lit ground rises');
});
test('what marks the ceiling lies at the upper bound, on the floor it is told', () => {
    const told = (up: number, e: Partial<BookEntry> = {}): Finding[] => {
        const b = { ...Room.sound().level4(3, 128, 112 + up, 192, 144 + up, up).body(), outdoors: false };
        for (let y = 7; y < 9; y++) for (let x = 8; x < 12; x++) b.cells.hash[0][y * b.cells.w + x] = 9;
        return ceilings(b, new Map([entry(9, { form: 'top', marks: 'ceiling', file: {} as BookEntry['file'], ...e })]), 0, 96);
    };
    assert.equal(told(96).length, 0, told(96).map(f => f.says).join()); assert.match(told(0)[0]?.says ?? '', /8 of 8 cells of .* mark the room's upper bound, 96 high, and lie at 0/);
    assert.equal(told(0, { marks: undefined }).length, 0);
    assert.equal(told(0, { file: { mesh: { kind: 'slope-wall' } } as BookEntry['file'] }).length, 0, 'a sloped wall says itself how high it is');
});
test('leaves over a way hang a head above it, or they are told', () => {
    const book: Book = new Map([entry(9, { is: 'canopy', form: 'hang' })]), room = (high: number, drifts = false): Finding[] => {
        const b = { ...Room.sound().level4(3, 128, 112 + high, 192, 144 + high, high).body(), drifts }, reached = new Uint8Array(b.map.w * b.map.h).fill(1);
        for (let y = 7; y < 9; y++) for (let x = 8; x < 12; x++) b.cells.hash[0][y * b.cells.w + x] = 9;
        b.map.cover.fill(1);
        return canopies(b, book, reached);
    };
    assert.equal(room(40).length, 0, room(40).map(f => f.says).join()); assert.match(room(8)[0].says, /8 cells of canopy one walks beneath hang 8 over the ground/);
    assert.equal(room(8, true).length, 0, 'leaves that scroll by themselves lie over other cells at every step');
});
test('what the program takes for canopy is what the folder calls so', () => {
    const book: Book = new Map([entry(9, { is: 'canopy', form: 'hang' })]), room = (part: number, hash = 9): Finding[] => {
        const r = Room.sound();
        for (let k = 0; k < 60; k++) r.level4(1, 100 + k, 128, 101 + k, 160, 0);
        const b = r.body();
        b.cells.hash[0].fill(hash), b.meshOf.fill(1), b.part = new Uint8Array(b.triangles).fill(part), b.map.cover.fill(1);
        return marked(b, book);
    };
    assert.equal(room(4).length, 0); assert.match(room(1)[0]?.says ?? '', /pieces of canopy are not taken for it/); assert.match(room(4, 8)[0]?.says ?? '', /something else are taken for canopy/); assert.equal(room(1, 8).length, 0);
});
test('a wall stands where the way ends: no strip before it, and nobody on its mesh', () => {
    const at = (r: Room): string[] => { const b = r.body(); return borders(b, Uint8Array.from(b.map.walk)).filter(f => f.severity !== 'C').map(f => f.says); };
    assert.deepEqual(at(Room.sound()), []);
    const open = (): Room => new Room(true).level4(0, 16, 96, 304, 224, 0).front(0, 16, 304, 96, 0, 64).level4(0, 0, 32, 320, 96, 64), early = open(), far = Room.sound();
    // The way ends 32 pixels before the northern wall.
    for (let y = 24; y < 32; y++) for (let x = 4; x < 76; x++) far.walk[y * 80 + x] = 0;
    assert.match(at(far).join(), /northern wall begins only 32 pixels further on, 288 long/);
    // A rock whose face is painted over ground one walks on: the back layer never hides who stands there.
    early.front(0, 100, 140, 170, 0, 40).level4(0, 100, 150, 140, 170, 40);
    assert.match(at(early).join(), /one stands on the mesh of a wall/);
    // Raised on the front layer he is behind it, and that is how it should be.
    const hidden = open().front(1, 100, 140, 170, 0, 40).level4(1, 100, 150, 140, 170, 40);
    assert.deepEqual(at(hidden), []);
});
test('a piece of the room told as decoration, and a thing told as the room', () => {
    const book: Book = new Map([entry(9, { is: 'ground', form: 'wall', use: 'wall' }), entry(8, { is: 'decoration', form: 'card', use: 'plant' })]), room = (hash: number, part: number): string => {
        const b = Room.sound().body();
        b.cells.hash[0].fill(EMPTY), b.cells.hash[1].fill(hash), b.part.fill(part);
        return mistagged(b, book).map(f => f.says).join();
    };
    assert.equal(room(9, 1), ''); assert.equal(room(8, 2), ''); assert.equal(room(8, 3), '', 'a flower that stops one is a widget');
    assert.match(room(9, 2), /is the room, and 100 % of it is told as decoration/); assert.match(room(8, 1), /is a thing, and 100 % of it is told as the room/);
});
test('hidden things leave plain ground: a grey plug is told, paint is not', () => {
    const room = (part: number): number => { const b = Room.sound().level4(0, 120, 130, 160, 170, 0.5).body(); b.part.fill(part, b.triangles - 2); return plugs(b).length; };
    assert.equal(room(5), 1); assert.equal(room(6), 0); assert.equal(room(1), 0);
});
test('hidden things leave the ground of the place: a dark spot, an edge, a stump and a floor that moved are told', () => {
    const with_ = Room.sound().front(3, 120, 168, 152, 0, 24).level4(3, 120, 120, 168, 152, 24).body(), first = Room.sound().body().triangles;
    with_.part.fill(3, first);
    // Without the thing: `paint` where it stood, on even ground.
    const without = (paint: number, r = Room.sound(), at = [120, 96, 48, 56], tile = 7): Body => {
        const b = r.body(), t = b.textures[0];
        for (const x of [with_.textures[0], t]) x.dots.fill(0xFF606060);
        for (let y = at[1]; y < at[1] + at[3]; y++) for (let x = at[0]; x < at[0] + at[2]; x++) t.dots[(y - t.y) * t.w + x] = paint, b.cells.hash[1][(y >> 4) * b.cells.w + (x >> 4)] = tile;
        return b;
    }, says = (b: Body): string => remains(with_, b).map(f => f.says).join('; ');
    assert.equal(says(without(0xFF606060)), '');
    assert.match(says(without(0xFF101010, undefined, [136, 112, 16, 32])), /^with decoration and widgets hidden the ground here has another colour than all of it around: 512 dots/);
    assert.match(says(without(0xFF6A6A6A, undefined, [128, 112, 32, 32])), /^with decoration and widgets hidden the ground ends in a straight edge here/);
    assert.equal(says(without(0xFF6A6A6A, undefined, [128, 112, 32, 32], 0)), '', 'where the artist put the same two side by side');
    assert.match(says(without(0xFF606060, Room.sound().front(0, 136, 144, 144, 0, 8).level4(0, 136, 136, 144, 144, 8))), /^with decoration and widgets hidden a stump is left standing here/);
    const sunk = without(0xFF606060);
    sunk.map.level = sunk.map.level.map(() => -32);
    assert.match(says(sunk), /the floor lies at -32 here, and at 0 with them/);
    const hidden = without(0xFF606060, Room.sound().level4(3, 120, 120, 168, 152, 24));
    hidden.part[hidden.triangles - 1] = hidden.part[hidden.triangles - 2] = 2;
    assert.equal(says(hidden), '', 'what is still in the body and hidden is not drawn');
});
if (failed) { console.error(`${failed} failed`); process.exit(1); }
