// The reviewer of 3D rooms (tools/renderer/review*, docs/3d/reviewing.md) on made-up rooms: a sound one has no fault, and each kind of fault is found and named at its place.
// No ROM, no program. Run: node tests/review.test.mts
import assert from 'node:assert';
import { readFileSync } from 'node:fs';
import { accepted, badness, measure } from '../tools/renderer/review.mts';
import type { Body } from '../tools/renderer/review/body.mts';
import type { Finding } from '../tools/renderer/review/checks.mts';
import { odd, table, usual, word, type Cell, type Named } from '../tools/renderer/review/forms.mts';
import { flood } from '../tools/renderer/review/reach.mts';
import { pointAt, see, side } from '../tools/renderer/review/see.mts';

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
        return { room: 0xFF, outdoors: this.outdoors, meshes: this.meshes, textures: Array.from({ length: 8 }, () => sheet), at, triangles: n, meshOf, w: W, h: H, him: [160, 160],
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
if (failed) { console.error(`${failed} failed`); process.exit(1); }
