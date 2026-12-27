// The flights' checkboxes (their manifest) and the list in src/soe_flights.c are the same flights in the same order.
// No ROM. Run: node tests/flights.test.mts
import assert from 'node:assert';
import { readFileSync } from 'node:fs';
import { join, resolve } from 'node:path';

const root = resolve(import.meta.dirname, '..'), read = (path: string): string => readFileSync(join(root, path), 'utf8');
const code = read('src/soe_flights.c'), manifest = read('mods/preloaded/packages/soe.practice.flights/1.0.0/manifest.toml'), page = read('docs/mods/flights.md');

const list = code.match(/kFlights\[\] = \{([\s\S]*?)\n\};/)![1].split('\n').filter(l => l.trim()).map(l => {
    const m = l.match(/^\s*\{ "(\w+)", "([^"]+)", (\w+), .*0x([0-9A-F]{6}) \},$/);
    assert.ok(m, l);
    return { id: m[1], name: m[2], scene: Number(m[3]), after: m[4] };
});
assert.equal(list.length, 11);
assert.equal(new Set(list.map(f => f.after)).size, 11);
assert.ok(list.every(f => [1, 2, 4, 5, 0x0B, 0x14, 0x15, 0x16, 0x17].includes(f.scene)));

const options = manifest.split('[[option]]').slice(1).map(o => Object.fromEntries([...o.matchAll(/^(\w+) = "?(.*?)"?$/gm)].map(m => [m[1], m[2]])));
assert.deepEqual(options.map(o => o.id), list.map(f => `flight_${f.id}`));
assert.ok(options.every(o => o.type === 'boolean' && o.default === 'true'));
for (const f of list) assert.ok(page.includes(f.name), `docs/mods/flights.md names ${f.name}`);
console.log('ok   11 flights, each with its checkbox');
