// Whole sprites: the looks its manifest offers are those the code knows, it is off by default and changes only the picture.
// No ROM. Run: node tests/whole-sprites.test.mts
import assert from 'node:assert';
import { readFileSync } from 'node:fs';
import { join, resolve } from 'node:path';

const root = resolve(import.meta.dirname, '..'), read = (path: string): string => readFileSync(join(root, path), 'utf8');
const code = read('src/soe_whole_sprites.c'), manifest = read('mods/preloaded/packages/soe.enhancement.whole_sprites/1.0.0/manifest.toml'), page = read('docs/mods/whole-sprites.md');

assert.match(manifest, /default_enabled = false/);
assert.match(manifest, /presentation_only = true/);
assert.equal(manifest.match(/^id = "(soe\.whole_sprites)"$/m)?.[1], code.match(/register_presentation_plugin\("([\w.]+)"/)?.[1]);
assert.ok(code.includes('kModPackage[] = "soe.enhancement.whole_sprites", kModFeature[] = "whole_sprites"'));
const looks = [...manifest.matchAll(/^value = "(\w+)"$/gm)].map(m => m[1]).sort(), named = [...code.matchAll(/strcmp\(v, "(\w+)"\)/g)].map(m => m[1]);
assert.deepEqual(looks, ['colour', 'grey', 'none']);
assert.deepEqual([...named, 'grey'].sort(), looks, 'whatever the code does not name is grey');
assert.match(manifest, /^default = "grey"$/m);
assert.ok(manifest.includes('id = "inactive"') && code.includes('"inactive"'));
for (const look of looks) assert.ok(page.includes(look), `docs/mods/whole-sprites.md names ${look}`);
// Presentation only: nothing here writes to the game's memory.
for (const file of ['soe_whole_sprites.c', 'soe_memory_sprites.c', 'soe_ws_sprites.c']) assert.doesNotMatch(read(`src/${file}`), /g_ram\[[^\]]*\]\s*[|&^+-]?=[^=]/, `${file} writes WRAM`);
console.log('ok   whole sprites: its looks, its switch, reads only');
