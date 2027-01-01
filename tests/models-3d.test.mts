// Modelled bodies (docs/3d-models): each is one body on whole dots, inside its drawing's outline, and the tiles that draw it lead to it. No ROM. Run: node tests/models-3d.test.mts
import assert from 'node:assert';
import { mkdirSync, mkdtempSync, readFileSync, readdirSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { basename, join, resolve } from 'node:path';
import { highAt, seat, stoneDog, type Pose } from '../tools/renderer/models/stone-dog.mts';
import { barrel, bookcase, chair, crate, table } from '../tools/renderer/models/furniture.mts';
import type { Face } from '../tools/renderer/rooms/shape.mts';
import { entries, faults, modelFiles, paths, read, unmodelled, write, type ThingFile } from '../tools/renderer/tiles/book.mts';
import { tell } from '../tools/renderer/tiles.mts';

const root = resolve(import.meta.dirname, '..');
let failed = 0;
function test(name: string, fn: () => void): void { try { fn(); console.log(`ok   ${name}`); } catch (e) { failed++; console.error(`FAIL ${name}\n     ${(e as Error).message}`); } }

const dog = (pose: Pose, by: [number, number] = [0, 0]) => stoneDog({ id: 'dog', by, pose, drawn: () => true });

test('the stone dog lies on whole dots, above its ground, mirrored about its middle', () => {
    for (const pose of ['throne', 'folded'] as Pose[]) {
        const c = dog(pose).flatMap(f => f.corners), xs = c.map(p => p[0]), low = Math.min(...c.map(p => p[2]));
        assert.ok(c.flat().every(Number.isInteger), `${pose}: a corner between two dots`);
        assert.ok(Math.abs(Math.min(...xs) + Math.max(...xs) - 704) <= 1, `${pose}: ${Math.min(...xs)}..${Math.max(...xs)} about 352`);
        assert.ok(low >= 0, `${pose}: ${low} high`);
    }
});
test('moved to another room it is the same body', () => {
    const at = (by: [number, number]) => dog('throne', by).map(f => f.corners.map(([x, y, z]) => [x - by[0], y - by[1], z]));
    assert.deepEqual(at([-96, -96]), at([0, 0]));
});
test('furniture stands on whole dots on its floor, whatever height that is', () => {
    const at = (up: number): [string, Face[]][] => { const p = { id: 'x', at: [64, 64] as [number, number], up }; return [['crate', crate(p)], ['barrel', barrel(p)], ['bookcase', bookcase(p, 48, 2)], ['table', table(p, 64, 32, true, () => '1')], ['chair', chair(p, 'south')]]; };
    for (const up of [0, 26]) for (const [name, faces] of at(up)) {
        const c = faces.flatMap(f => f.corners), z = c.map(q => q[2]);
        assert.ok(c.length && c.flat().every(Number.isInteger), `${name}: a corner between two dots`);
        assert.ok(Math.min(...z) >= up && Math.max(...z) > up + 7, `${name} on ${up}: ${Math.min(...z)}..${Math.max(...z)}`);
    }
});
test('with its throne it leaves a room space for more', () => { const n = dog('throne').length + seat('throne', [0, 0]).length; assert.ok(n > 500 && n < 4000, `${n} faces`); });
test('who walks over it walks on it', () => { assert.ok(highAt(352, 250) > 60); assert.equal(highAt(420, 250), 0); });

const things = paths().map(p => [p, read(p)] as const).filter((t): t is readonly [string, ThingFile & { mesh: { kind: 'model' } & NonNullable<ThingFile['mesh']> }] => t[1].mesh?.kind === 'model');
test('every model is named by its tiles and has a page', () => {
    assert.deepEqual(faults().filter(f => f.includes('mesh')), []);
    const named = new Set(things.map(([, t]) => t.mesh.kind === 'model' && basename(modelFiles(t.mesh).code, '.mts')));
    const pages = readdirSync(join(root, 'docs/3d-models')).filter(f => f !== 'README.md').map(f => basename(f, '.md')), list = readFileSync(join(root, 'docs/3d-models/README.md'), 'utf8');
    for (const p of paths()) { const m = read(p).mesh; if (m?.kind === 'built') for (const [, code] of readFileSync(join(root, m.by), 'utf8').matchAll(/models\/([\w-]+)\.mts/g)) named.add(code); }
    for (const p of pages) { assert.ok(named.has(p), `${p}: no tiles name it`); assert.ok(list.includes(`(${p}.md)`), `${p}: not in the README's table`); }
});
test('who asks for a tile of it is told of the model', () => {
    const book = entries();
    for (const [, t] of things) for (const tile of Object.keys(t.tiles)) assert.match(tell(tile, book.get(tile), undefined), /HAS A MODEL, use it: tools\/renderer\/models\//);
});
test('a room that draws it without building it is found', () => {
    const folder = mkdtempSync(join(tmpdir(), 'models-'));
    try {
        mkdirSync(join(folder, 'nobilia'));
        write('nobilia/statue', { says: 'a statue', is: 'fixture', material: 'stone', use: 'statue', form: 'round', mesh: { kind: 'model', model: 'stone-dog', poses: { throne: '08', folded: '36' }, not: { '2b': 'a strip' } }, tiles: { '00000001': { says: 'a part' } } }, folder);
        assert.deepEqual(unmodelled(() => ['08', '36', '2b'], folder), []);
        const [one, two, ...more] = unmodelled(() => ['08', '2b', '44'], folder);
        assert.match(one, /room 44 draws it/), assert.match(two, /names room 36, which draws none/), assert.equal(more.length, 0);
    } finally { rmSync(folder, { recursive: true }); }
});
if (failed) { console.error(`${failed} failed`); process.exit(1); }
