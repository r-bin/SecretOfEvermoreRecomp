// The options of the 3D maps (their manifest) and what the code asks for (src/soe_maps3d.c) are the same, with the same words and defaults.
// No ROM. Run: node tests/maps3d-options.test.mts
import assert from 'node:assert';
import { readFileSync } from 'node:fs';
import { join, resolve } from 'node:path';

const root = resolve(import.meta.dirname, '..'), read = (path: string): string => readFileSync(join(root, path), 'utf8');
const code = read('src/soe_maps3d.c'), manifest = read('mods/preloaded/packages/soe.enhancement.maps3d/1.0.0/manifest.toml'), page = read('docs/mods/maps3d.md');
const field = (text: string, name: string): string => text.match(new RegExp(`^${name} = "?(.*?)"?$`, 'm'))?.[1] ?? '';
const every = manifest.split(/^\[\[(?:option|plugin|feature|target)\]\]$/m).filter(b => field(b, 'label')).map(b => ({ id: field(b, 'id'), feature: field(b, 'feature'), type: field(b, 'type'),
    label: field(b, 'label'), group: field(b, 'group'), default: field(b, 'default'), values: [...b.matchAll(/^value = "(.*?)"$/gm)].map(m => m[1]) })), options = every.filter(o => o.feature === 'maps3d'), debug = every.filter(o => o.feature === 'debug');
assert.ok(options.length > 20);

/** `Option("light", ...)`, `Yes("rain", ...)`, `Choice("sun", ...)`: every one has its checkbox or list, and the other way round. */
const asked = new Set([...code.matchAll(/\b(?:Option|Yes|Choice)\("(\w+)"/g)].map(m => m[1]));
assert.deepEqual([...asked].sort(), options.map(o => o.id).sort());

for (const o of options) {
    if (o.type === 'choice') {
        assert.ok(o.values.includes(o.default), `${o.id}: default ${o.default}`);
        const list = code.match(new RegExp(`\\.${o.id} = (?:\\(\\w+\\))?Choice\\("${o.id}", "\\w+", (\\w+), \\w+, (\\w+)\\)`));
        if (!list) continue;
        const words = [...code.match(new RegExp(`${list[1]}\\[\\w*\\] = \\{([^}]*)\\}`))![1].matchAll(/"(\w+)"/g)].map(m => m[1]);
        assert.deepEqual(words, o.values, o.id);
        /* kWeatherChanging, kThunderGentle, kSandAtTimes: the default without a setting is the one the launcher shows. */
        const at = { kWeatherChanging: 'changing', kSunDrawn: 'drawn', kThunderGentle: 'gentle', kSandAtTimes: 'sometimes' }[list[2]];
        assert.equal(at, o.default, o.id);
    } else assert.equal(o.default, 'true', o.id);
    assert.ok(page.includes(o.label), `docs/mods/maps3d.md names ${o.label}`);
}
/* 3D debugging: the same for its options, and one key for each of its eleven switches, the last one right of 0, told on the page and in the launcher. */
const debugAsked = [...code.matchAll(/\b(?:DebugOption|PartShow)\((?:s_debug\.\w+, )?"(\w+)"/g)].map(m => m[1]);
assert.deepEqual([...new Set(debugAsked)].sort(), debug.map(o => o.id).sort());
for (const o of debug) assert.ok(o.values.includes(o.default), `${o.id}: default ${o.default}`);
const keys = code.match(/enum \{ (kKeySkeleton[^}]*), kDebugKeys \}/)![1].split(', '), told = manifest.match(/^description = "(Keys while you play\..*)"$/m)![1];
assert.deepEqual([...code.match(/kKeys\[kDebugKeys\] = \{([^}]*)\}/)![1].matchAll(/SCANCODE_(\w+)/g)].map(m => m[1]), keys.map((_, n) => n < 10 ? String((n + 1) % 10) : 'MINUS'));
keys.forEach((key, n) => {
    const name = key.slice('kKey'.length).toLowerCase(), said = { grid: 'lines and surfaces', lamps: 'the Boy and the Dog glow' }[name] ?? name;
    const at = n < 10 ? `${(n + 1) % 10}` : 'Right of 0:', row = n < 10 ? at : 'the key right of 0[^|]*';
    assert.ok(told.includes(`${at} ${said}`), `the launcher says what key ${at} does: ${said}`);
    assert.match(page, new RegExp(`^\\| ${row} \\| .*${name === 'lamps' ? 'lamp' : name === 'grid' ? 'Lines' : name}`, 'mi'), `docs/mods/maps3d.md: key ${at}`);
});
const groups = new Map<string, number>();
for (const o of options) if (o.group) groups.set(o.group, (groups.get(o.group) ?? 0) + 1);
assert.deepEqual([...groups.keys()], ['Weather', 'Environment']);
console.log(`ok   ${options.length} options, ${debug.length} for debugging, ${keys.length} keys, ${[...groups].map(([g, n]) => `${n} ${g}`).join(', ')}`);
