// Fluids: the manifest's options, choices and defaults match src/soe_fluids.c, it is off by default and presentation only.
// No ROM. Run: node tests/fluids.test.mts
import assert from 'node:assert';
import { readFileSync } from 'node:fs';
import { join, resolve } from 'node:path';

const root = resolve(import.meta.dirname, '..');
const read = (path: string): string => readFileSync(join(root, path), 'utf8');
const code = read('src/soe_fluids.c');
const shaders = read('src/soe_fluids_shaders.c');
const manifest = read('mods/preloaded/packages/soe.enhancement.fluids/1.0.0/manifest.toml');
const page = read('docs/mods/fluids.md');

assert.match(manifest, /default_enabled = false/);
assert.match(manifest, /presentation_only = true/);
assert.equal(manifest.match(/^id = "(soe\.fluids)"$/m)?.[1], code.match(/register_presentation_plugin\("([\w.]+)"/)?.[1]);
assert.ok(code.includes('kModPackage[] = "soe.enhancement.fluids"'));
assert.ok(code.includes('kModFeature[] = "fluids"'));

const field = (text: string, name: string): string => text.match(new RegExp(`^${name} = "?(.*?)"?$`, 'm'))?.[1] ?? '';
const options = manifest.split(/^\[\[(?:option|plugin|feature|target)\]\]$/m)
    .filter(b => field(b, 'label'))
    .map(b => ({
        id: field(b, 'id'),
        type: field(b, 'type'),
        label: field(b, 'label'),
        default: field(b, 'default'),
        values: [...b.matchAll(/^value = "(\w+)"$/gm)].map(m => m[1]),
    }));

assert.deepEqual(options.map(o => o.id).sort(), ['animate', 'lava', 'shoreline', 'swamp', 'water', 'waterfall']);
const lava = options.find(o => o.id === 'lava')!;
assert.equal(lava.default, 'v20');

for (const o of options) {
    assert.ok(code.includes(`"${o.id}"`), `src/soe_fluids.c checks option ${o.id}`);
    assert.ok(page.includes(o.label), `docs/mods/fluids.md names ${o.label}`);
    if (o.type === 'choice') {
        assert.ok(o.values.includes(o.default), `${o.id}: default ${o.default} in choices`);
        for (const v of o.values) {
            if (v === o.default) continue;
            assert.ok(code.includes(`"${v}"`), `src/soe_fluids.c parses ${o.id}=${v}`);
        }
    }
}

// Presentation only: nothing writes to guest RAM.
assert.doesNotMatch(code, /g_ram\[[^\]]*\]\s*[|&^+-]?=[^=]/, 'src/soe_fluids.c writes WRAM');
assert.doesNotMatch(shaders, /g_ram/, 'src/soe_fluids_shaders.c touches WRAM');

console.log(`ok   fluids: ${options.length} options, lava default v20, reads only`);
