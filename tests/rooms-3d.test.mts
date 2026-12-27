// The shape language of docs/3d on a made-up room: dots go to the right thing, the plate has no hole, heights follow the
// rules, and the checks find what is wrong. No ROM. Run: node tests/rooms-3d.test.mts
import assert from 'node:assert';
import { readFileSync } from 'node:fs';
import type { Room } from '../tools/renderer/rooms/room.mts';
import { doorScript, emptyRoomRom, place, standScript } from '../tools/renderer/lab.mts';
import { faults, parse, picture, shade } from '../tools/renderer/heights.mts';
import { png, unpng } from '../tools/renderer/shots.mts';
import { apart } from '../tools/renderer/tour.mts';
import { closed, parseWays, places } from '../tools/renderer/passages.mts';
import { lowSides } from '../tools/renderer/boxes.mts';
import { findings, visits, type Frame } from '../tools/renderer/scenes.mts';
import { asks, ended, known, parseCondition, reached, startScript, starts, wish, type Cutscene, type Wish } from '../tools/renderer/cutscenes.mts';
import { buildModel, lint } from '../tools/renderer/rooms/shape.mts';
import type { Shape, ShapeFile, Thing, ThingsFile } from '../tools/renderer/rooms/shape.mts';

let failed = 0;
function test(name: string, fn: () => void): void { try { fn(); console.log(`ok   ${name}`); } catch (e) { failed++; console.error(`FAIL ${name}\n     ${(e as Error).message}`); } }

/** 8 x 6 cells: a wall on top (rows 0..47), floor below. BG1 has the same post twice; BG2 a stone at (96, 64). */
function room(): Room {
    const cw = 8, ch = 6, w = cw * 16, h = ch * 16, n = w * h;
    const pic = () => ({ width: w, height: h, data: new Uint8Array(n * 4) });
    const bg1 = pic(), bg2 = pic(), picture = pic(), front = new Uint8Array(n), open = new Uint8Array(n);
    const key1 = new Int32Array(cw * ch).fill(-1), key2 = new Int32Array(cw * ch).fill(4);
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
        const i = y * w + x, stone = x >= 100 && x < 108 && y >= 68 && y < 76, post = (x >= 20 && x < 28 || x >= 68 && x < 76) && y >= 52 && y < 76;
        open[i] = y >= 48 ? 1 : 0;
        bg2.data.set(stone ? [200, 200, 200, 255] : y < 48 ? [90, 60, 60, 255] : [60, 120 + (x & 15), 60, 255], i * 4);
        if (post) { bg1.data.set([250, 10, 10, 255], i * 4); front[i] = 1; key1[(y >> 4) * cw + (x >> 4)] = 40 + (y >> 4); }
        picture.data.set((post ? bg1 : bg2).data.subarray(i * 4, i * 4 + 4), i * 4);
    }
    return { id: 0, w, h, cw, ch, picture, under: bg2, bg1, bg2, front, open, key1, key2, stairs: new Uint8Array(cw * ch), animated: new Uint8Array(cw * ch),
        liquid: new Uint8Array(cw * ch), level: new Float32Array(n), rise: new Float32Array(n) };
}
const r = room(), at = (x: number, y: number): number => y * r.w + x;
const things = (...t: Partial<Thing>[]): ThingsFile => ({ room: '00', things: t.map((q, n) => ({ id: `t${n}`, what: '', layers: '1', class: 'decoration', form: 'card', ...q }) as Thing), fills: [] });
const shape = (...s: Partial<Shape>[]): ShapeFile => ({ room: '00', shapes: s.map((q, n) => ({ id: `s${n}`, ...q }) as Shape) });
const FLOOR: Partial<Shape> = { kind: 'floor', at: [0, 0, 128, 96], h: 0 }, WALL: Partial<Shape> = { kind: 'wall', foot: [[0, 48], [128, 48]], height: 48 };

test('a thing on BG1 is found again by its tiles and leaves the floor behind', () => {
    const m = buildModel(r, things({ at: [16, 48, 16, 32], repeat: true }), shape(FLOOR, WALL));
    assert.deepEqual(m.placed.map(p => [p.dx, p.mask.length, p.foot]), [[0, 192, 76], [48, 192, 76]]);
    assert.deepEqual([...m.plate.subarray(at(22, 60) * 4, at(22, 60) * 4 + 3)], [60, 126, 60]);
    assert.equal(m.over[at(22, 75)], 0.5); assert.equal(m.over[at(22, 52)], 23.5);
});
test('a thing on BG2 gives up only the dots that are not floor', () => {
    const t = things({ at: [96, 64, 16, 16], layers: '2' });
    t.fills = [{ to: [96, 64, 16, 16], from: [80, 64] }];
    const m = buildModel(r, t, null);
    assert.equal(m.placed[0].mask.length, 64);
    assert.equal(m.plate[at(102, 70) * 4], 60);
});
test('a thing on BG2 keeps the dots a thing on BG1 covers, where clean ground was named', () => {
    const q = room(), rug = { id: 'rug', at: [16, 64, 16, 16], layers: '2', form: 'flat' } as Partial<Thing>, post = { id: 'post', at: [16, 48, 16, 32] } as Partial<Thing>;
    for (let y = 66; y < 78; y++) for (let x = 18; x < 30; x++) { const i = at(x, y) * 4; q.bg2.data.set([30, 30, 220, 255], i); if (!q.front[i / 4]) q.picture.data.set([30, 30, 220, 255], i); }
    const hidden = (t: Partial<Thing>): number => buildModel(q, things(t, post), null).placed[0].hidden.length;
    assert.equal(hidden({ ...rug, behind: [32, 64] }), 8 * 10);
    assert.equal(hidden(rug), 0);
});
test('ground on BG1 has to be named; then it stays', () => {
    const post = { at: [16, 48, 16, 32] as [number, number, number, number] };
    assert.match(lint(r, buildModel(r, things(post), null), null).faults.join(), /no entry speaks for/);
    const m = buildModel(r, things(post, { class: 'ground', at: [64, 48, 16, 32] }), null);
    assert.ok(!lint(r, m, null).faults.join().includes('no entry'));
    assert.equal(m.owner[at(70, 60)], -1); assert.equal(m.plate[at(70, 60) * 4], 250);
});
test('water lies on a bed; a sample picks cells by their graphic', () => {
    const m = buildModel(r, things({ class: 'fixture', form: 'water', layers: '2', at: [0, 80, 32, 16] }), shape(FLOOR));
    assert.deepEqual([m.over[at(5, 90)], m.ground[at(5, 90)]], [0, -16]);
    const picked = buildModel(r, things({ at: [0, 48, 128, 32], like: [16, 48, 16, 16] }), null);
    assert.equal(picked.placed[0].mask.length, 2 * 8 * 12);
});
test('the bed of water goes on under what stands in it, and does not show it', () => {
    const m = buildModel(r, things({ class: 'fixture', form: 'water', layers: '2', at: [16, 48, 16, 32] }, { at: [16, 48, 16, 32] }), shape(FLOOR));
    assert.equal(m.ground[at(22, 60)], m.ground[at(17, 60)]);
    assert.deepEqual([...m.plate.subarray(at(22, 60) * 4, at(22, 60) * 4 + 3)], [21, 44, 21]);
});
test('heights: a wall climbs a dot per row, a ramp is straight, a box has a level top', () => {
    const m = buildModel(r, things({ at: [16, 48, 16, 32], form: 'box', deep: 8 }), shape(FLOOR, WALL, { kind: 'ramp', at: [0, 80, 16, 16], a: [0, 0, 0], b: [16, 0, 16] }));
    assert.equal(m.ground[at(60, 47)], 1); assert.equal(m.ground[at(60, 0)], 48); assert.equal(m.ground[at(60, 48)], 0);
    assert.equal(m.ground[at(8, 90)], 8.5);
    assert.equal(m.over[at(22, 53)], m.over[at(22, 59)]);
});
test('the checks: a good room has no fault; a ledge without a wall and a step in the floor are found', () => {
    assert.deepEqual(lint(r, buildModel(r, things({ at: [16, 48, 16, 32], repeat: true }), shape(FLOOR, WALL)), shape(FLOOR, WALL)).faults, []);
    const ledge = shape(FLOOR, { kind: 'floor', at: [0, 0, 128, 48], h: 40 }), step = shape(FLOOR, WALL, { kind: 'floor', at: [64, 48, 64, 48], h: 20 });
    assert.match(lint(r, buildModel(r, null, ledge), ledge).faults.join(), /no wall drawn/);
    assert.match(lint(r, buildModel(r, null, step), step).faults.join(), /a jump in height/);
});
test('a mistake in a file is named, not swallowed', () => {
    const m = buildModel(r, things({ id: 'ghost', at: [48, 80, 16, 16] }), shape({ id: 'bad', kind: 'wall' }));
    assert.match(m.errors.join('\n'), /ghost.*no dots[\s\S]*bad.*needs "foot"/);
});
test('the lab: a place is read, the Boy is put there, a door script takes the last free slot', () => {
    assert.deepEqual(place('0x6@430,960'), { room: '06', x: 430, y: 960, name: '06-430-960' });
    assert.throws(() => place('hut'), /a room in hex/);
    assert.match(standScript({ x: 430, y: 960 }, 280), /pokefor 4ea3 ae01 3\npokefor 4ea5 c003 3/);
    const wram = new Uint8Array(0x20000), last = 0x28FC + 79 * 19;
    wram[last + 3] = 1, wram[0x86] = 4;                                  /* the last slot is taken, two scripts run */
    const text = doorScript(wram, 0x96BF64);
    assert.match(text, new RegExp(`poke ${(last - 79).toString(16)} 64bf960200`));
    assert.match(text, /poke 2f2c 8a2e0000\npoke 86 0600/);
});
test('the lab: an empty room only fades in, and the teleport stands behind it', () => {
    const rom = Buffer.alloc(0x300000), pointer = 0x12801B;
    rom.writeUIntLE(0x18123, pointer, 3);                                /* packed: bank 3, offset $0123 */
    const { rom: out, teleport } = emptyRoomRom(rom, 5, 128, 256);
    assert.equal(teleport, 0x958126);                                    /* room 5 has no script: it takes room 0's */
    assert.deepEqual([...out.subarray(0x158123, 0x15812C)], [0xA3, 0x36, 0, 0x22, 16, 32, 5, 0, 0]);
    assert.equal(rom[0x158123], 0, 'the ROM given stays as it was');
});
test('height maps: a dump is read, floors get their colours, what sticks out is found', () => {
    assert.deepEqual([0, 48, 96, 20, -30].map(h => shade(h, 48)), [0, 1, 2, 8, 30]);
    const w = 20, h = 20, n = w * h, dump = Buffer.alloc(8 + 20 * n);
    dump.writeInt32LE(w, 0), dump.writeInt32LE(h, 4);
    for (let i = 0; i < n; i++) dump[8 + 16 * n + i] = 1;                  /* open everywhere */
    const flat = parse(dump);
    assert.deepEqual([flat.w, flat.h, flat.high.length, flat.walk[n - 1]], [w, h, n, 1]);
    assert.deepEqual(faults(flat), []);
    for (const k of [0, 1, 2]) dump.writeFloatLE(48, 8 + 4 * (n * k + 10 * w + 10));       /* one spot stands up in the middle of the floor */
    const found = faults(parse(dump));
    assert.ok(found.some(f => Math.abs(f.x - 40) <= 4 && Math.abs(f.y - 40) <= 4), JSON.stringify(found));
    assert.equal(picture(flat, 48).toString('latin1', 1, 4), 'PNG');
});
test('two tours: a picture is read back as it was written, and only the place that changed differs', () => {
    // two pictures of 4 x 4 side by side, one dot of the second one brighter
    const a = Buffer.alloc(8 * 4 * 4, 40), b = Buffer.from(a);
    b.fill(90, (1 * 8 + 6) * 4, (1 * 8 + 6) * 4 + 3);
    const back = unpng(png(b, 8));
    assert.equal(back.width, 8);
    assert.deepEqual([back.data[(1 * 8 + 6) * 4], back.data[0]], [90, 40]);
    assert.deepEqual(apart(a, back.data, 8, 4, 4, 2, 2), [0, 100 / 16]);
    assert.deepEqual(apart(a, a, 8, 4, 4, 2, 2), [0, 0]);
});

/** A room of w x h nodes as M3dWorldDump writes it: BG2, BG1, the floors, where one walks, what BG1 covers, and a collision word a cell. */
function dumped(w: number, h: number, at: (x: number, y: number) => { low: number; level: number; walk: number; cover?: number; high?: number; floor?: number }, word: (x: number, y: number) => number): Buffer {
    const n = w * h, b = Buffer.alloc(8 + 36 * n + n / 8);
    b.writeInt32LE(w, 0), b.writeInt32LE(h, 4);
    for (let i = 0; i < n; i++) {
        const v = at(i % w, i / w | 0);
        [v.low, v.high ?? v.low, v.level, 0].forEach((q, k) => b.writeFloatLE(q, 8 + 4 * (n * k + i)));
        b[8 + 16 * n + i] = v.walk, b[8 + 17 * n + i] = v.cover ?? 0;
        for (let p = 0; p < 4; p++) b.writeFloatLE(v.floor ?? v.level, 8 + 20 * n + 4 * (n * p + i));
    }
    for (let c = 0; c < n / 16; c++) b.writeUInt16LE(word(c % (w / 4), c / (w / 4) | 0), 8 + 36 * n + 2 * c);
    return b;
}
test('ways: the collision of a cell is read as the game reads it, and a floor that jumps under an arch is found', () => {
    assert.deepEqual([closed(0x1F, 1, 8, 8), closed(0x10, 1, 8, 8), closed(0x10, 2, 8, 8), closed(0x17, 1, 2, 8), closed(0x17, 1, 12, 8)], [true, false, true, true, false]);
    // a way 8 nodes wide from north to south; an arch over it, and the floor there is the arch's roof
    const way = (roof: number): Buffer => dumped(32, 32, (x, y) => ({ low: 0, level: 0, walk: 1, cover: +(y >= 12 && y < 16), floor: y >= 12 && y < 16 ? roof : 0 }), x => x >= 2 && x < 4 ? 0x10 : 0x1F);
    assert.deepEqual(places(parseWays(way(0))), []);
    const found = places(parseWays(way(48)));
    assert.deepEqual(found.map(p => [p.y, p.kind, p.from, p.to, p.long]), [[46, 'over', 48, 0, 32], [62, 'over', 0, 48, 32]]);
});
test('boxes: a southern wall lower than the northern one is found, one as high is not', () => {
    // floor in rows 16 to 27; the northern wall climbs a row a row up to 48, the southern one stands there at once
    const room = (south: number): Buffer => dumped(32, 40, (x, y) => y >= 16 && y < 28 && x >= 4 && x < 28 ? { low: 0, level: 0, walk: 1 } : { low: y < 16 ? Math.min(48, (16 - y) * 4) : south, level: 0, walk: 0 }, () => 0);
    assert.deepEqual(lowSides(parseWays(room(48))).sides, []);
    assert.deepEqual(lowSides(parseWays(room(4))).sides, [{ x: 16, y: 112, wide: 96, north: 48, south: 4 }]);
});
test('scenes: a camera that rises on its own, one that climbs with the picture, a wall that jumps, somebody who is lost', () => {
    const boy = { id: 0x4E89, x: 128, y: 128, z: 0, plane: 1, floor: 0, row: 128, sx: 128, sy: 128, size: 1, game: 200, here: 200 };
    const scene = (at: (n: number) => Partial<Frame>): string[] => {
        const frames = Array.from({ length: 200 }, (_, n): Frame => ({ n, room: 1, scroll: [0, 400], cam: [128, 512], level: 0, want: 0, rule: 'boy', at: [0, 0, 0], size: [1, 1, 1, 1], bright: 1, who: [{ ...boy }], ...at(n) }));
        return visits(frames).flatMap(findings).map(f => `${f.who} ${f.kind}`);
    };
    const slope = (n: number): number => Math.max(0, Math.min(80, n - 60));
    assert.deepEqual(scene(() => ({})), []);
    assert.ok(scene(n => ({ level: slope(n), rule: 'room' })).includes('camera zoom'));
    assert.deepEqual(scene(n => ({ level: slope(n) / 2, scroll: [0, 400 - slope(n)], rule: 'room' })), []);
    assert.deepEqual(scene(n => ({ jump: n === 100 ? [40, 16, 16] : [0, 0, 0] })), ['room jump']);
    assert.deepEqual(scene(n => ({ jump: n === 100 ? [40, 16, 16] : [0, 0, 0], bright: n > 90 && n < 110 ? 0.1 : 1 })), []);      // a black or a white sheet hides it
    assert.deepEqual(scene(n => ({ who: [{ ...boy, here: n > 100 && n < 140 ? 0 : 200 }] })), ['Boy hidden']);
    assert.deepEqual(scene(n => ({ who: [{ ...boy, floor: n < 100 ? 0 : 48 }] })).filter(f => f === 'Boy step'), ['Boy step']);
    assert.equal(visits(Array.from({ length: 60 }, (_, n): Frame => ({ n, room: n < 30 ? 1 : 2, scroll: [0, 0], cam: [0, 0], level: 0, want: 0, rule: '', at: [0, 0, 0], size: [1, 1, 1, 1], bright: 1, who: [] }))).length, 2);
});

test('scenes: a glide is no zoom; one that swings, starts at once or outruns the picture is', () => {
    const scene = (level: (n: number) => number, pan: (n: number) => number): string[] => visits(Array.from({ length: 200 }, (_, n): Frame => ({ n, room: 1, scroll: [pan(n), 0], cam: [0, 0], level: level(n), want: 0, rule: n >= 50 && n < 150 ? 'to a place' : 'scene', at: [0, 0, 0], size: [1, 1, 1, 1], bright: 1, who: [] }))).flatMap(findings).map(f => f.kind);
    const t = (n: number): number => Math.max(0, Math.min(1, (n - 50) / 100)), pan = (n: number): number => Math.round(200 * t(n)), soft = (n: number): number => 3 * t(n) ** 2 - 2 * t(n) ** 3;
    assert.deepEqual(scene(n => 80 * soft(n), pan), []);
    assert.deepEqual(scene(n => 40 * Math.sin(Math.PI * soft(n)), pan), ['sway']);
    assert.ok(scene(n => 80 * Math.max(0, Math.min(1, (n - 90) / 20)), pan).includes('jerk'));
    assert.ok(scene(n => 300 * soft(n), pan).includes('whip'));
});
test('cutscenes: a condition is read, answered, and told in words', () => {
    const want = (text: string, yes = true): [Wish, boolean] => { const w: Wish = { set: new Map(), other: [] }; return [w, wish(w, parseCondition(text), yes, false)]; }, set = (w: Wish): Cutscene['set'] => [...w.set].map(([a, b]) => [a, b.mask, b.value]);
    const [a, ok] = want('<0x22eb, 0x20> && !<0x22f1, 0x40>');
    assert.ok(ok);
    assert.equal(asks(set(a)), '$22EB&$20, not $22F1&$40');
    const [b] = want('(Byte)<0x2356> > 2');
    assert.equal(asks(set(b)), '$2356 = 3');
    assert.equal(known(b.set, parseCondition('(Byte)<0x2356> == 3')), true);
    assert.equal(known(b.set, parseCondition('(Byte)<0x2356> < 3')), false);
    assert.equal(known(b.set, parseCondition('<0x22eb, 0x20>')), undefined);
    assert.equal(want('<0x22eb, 0x20> && !<0x22eb, 0x20>')[1], false);
    assert.equal(starts({ kind: 'step', at: [8, 16] }), 'he steps on 8,16');
    assert.equal(starts({ kind: 'event', mask: 0x300 }), 'somebody there dies');
});
test('cutscenes: a scene ends two seconds after its script lets the camera go, or when he leaves the room', () => {
    const c = { room: 1, pans: [{ at: 9, x: 40, y: null }, { at: 12, x: 80, y: 8 }] } as Cutscene, row = (n: number, to: [number, number], room = 1) => ({ n, room, to });
    const rows = Array.from({ length: 600 }, (_, n) => row(n, n >= 100 && n < 200 ? [40, 5] : [-1, -1]));
    assert.equal(ended(c, rows).at(-1)!.n, 199 + 120);
    assert.equal(ended(c, rows.map(r => r.n < 220 ? r : { ...r, room: 2 })).at(-1)!.n, 220);
    assert.equal(ended(c, rows.map(r => ({ ...r, to: [-1, -1] as [number, number] }))).at(-1)!.n, 300);
    assert.deepEqual(reached(c, rows), [9]);
});
test('cutscenes: a script is started in a free slot, at the end of those that run', () => {
    const wram = new Uint8Array(0x20000);
    wram[0x28FC + 79 * 19 + 3] = 2, wram[0x86] = 4;      // the last slot is taken, two scripts run
    const said = startScript(wram, 0x92ABCD, 0x4E89, 0x200);
    assert.equal(said.length, 3);
    assert.ok(said[0].startsWith(`poke ${(0x28FC + 79 * 18).toString(16)} cdab9202`));
    assert.deepEqual(said.slice(1), [`poke ${(0x2F28 + 4).toString(16)} 8a2e0000`, 'poke 86 0600']);
});

test('no line of the rooms is lost in a comment', () => {
    const table = readFileSync(new URL('../src/soe_maps3d_rough.inc', import.meta.url), 'utf8');
    assert.deepEqual((table.match(/\/\*[\s\S]*?\*\//g) ?? []).filter(c => /^\{ 0x/m.test(c)), []);
});
process.exitCode = failed ? 1 : 0;
