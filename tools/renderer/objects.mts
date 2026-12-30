// What can change in a room: its map objects, gourds, doors, bridges, walls that break. A state of an object puts other tiles into the room, and the room's body is made of tiles
// (docs/3d/objects.md). The review of a named room looks at them by itself; this lists them, and looks at every state there is.
//
//   node tools/renderer/objects.mts                       # all rooms, from the ROM: how many objects, and what they change
//   node tools/renderer/objects.mts <room ...>            # each object of these and each of its states: where, how many tiles, does it open or shut a way
//   node tools/renderer/objects.mts check <room ...>      # all of these states in the running game, against the body from before; [--runs 6]: no more than so many runs a room
//   node tools/renderer/review.mts show <room> <x,y,w,h> --objects 12=1       # before and after, 2D and 3D: judge by that
//   node tools/renderer/lab.mts look <room>@<x,y> --objects 12=1              # the same in the game's own light
// Needs EVERSCRIPT=<checkout>, whose decoder reads the ROM; `check` also `lab.mts build` and a state of the room.
import { openDecoder } from './decoder.mts';
import { rectName } from './review/checks.mts';
import { bodyOf } from './review/body.mts';
import { batches, changesOf, objectsOf, type Change, type Decoded } from './review/objects.mts';
import { decodedOf, made, measure } from './review.mts';
import { pageOf } from './rooms/pages.mts';

const id = (a: string): string => a.toLowerCase().replace(/^0x/, '').padStart(2, '0');
const does = (c: Change): string => [c.picture ? `${c.picture} tiles look different` : 'looks the same', c.ways ? `one walks differently on ${c.ways}` : ''].filter(Boolean).join(', ');

if (import.meta.url === `file://${process.argv[1]}`) {
    const argv = process.argv.slice(2), at = argv.indexOf('--runs'), runs = at < 0 ? 999 : Number(argv.splice(at, 2)[1]), check = argv[0] === 'check', rooms = argv.slice(check ? 1 : 0).map(id);
    if (!rooms.length) {
        const { maps, rom } = openDecoder(), sum = [0, 0, 0];
        for (let n = 0; n < 127; n++) {
            const r = maps.decodeRoom(rom, n) as Decoded, list = changesOf(s => maps.applyObjectStates(rom, r, s) as Decoded), seen = new Set(list.filter(c => c.picture).map(c => c.object)), ways = new Set(list.filter(c => c.ways).map(c => c.object));
            sum[0] += r.objects.length, sum[1] += seen.size, sum[2] += ways.size;
            if (list.length) console.log(`${id(n.toString(16))}  ${r.objects.length} objects: ${seen.size} change the picture, ${ways.size} the ways; ${list.length} states in ${batches(list, r.collisionWords.length * r.collisionWords[0].length).length} runs`);
        }
        console.log(`${sum[0]} objects, ${sum[1]} change the picture, ${sum[2]} the ways`);
    } else for (const room of rooms) {
        const as = decodedOf(room);
        if (!as) throw new Error('name the everscript-vscode checkout: EVERSCRIPT=<path>');
        const list = changesOf(as);
        if (!check) { console.log(`${room}: ${as({}).objects.length} objects, ${list.length} states`); for (const c of list) console.log(`  ${`${c.object}=${c.state}`.padEnd(6)} ${rectName(c.at).padEnd(22)} ${does(c)}`); continue; }
        const [body, flat] = await Promise.all([bodyOf(room), bodyOf(room, 60, { SOE_MAPS3D_DEPTH: '2d' })]), page = pageOf(room);
        if (!body) { console.log(`${room}: nothing drawn`); continue; }
        const seen = await objectsOf(room, as, { body, findings: measure(body, flat, made(page)) }, (b, f, near) => measure(b, f, made(page), 160, near), runs, 3), names = (l: Change[]): string => l.map(c => `${c.object}=${c.state}`).join(' ');
        console.log(`${room}: ${seen.changes.length} states, ${seen.findings.length} faults${Object.keys(seen.shown).length ? `; in its state already ${Object.entries(seen.shown).map(p => p.join('=')).join(' ')}` : ''}${seen.missed.length ? `; the game itself moves ${names(seen.missed)}` : ''}${seen.left.length ? `; not looked at ${names(seen.left)}` : ''}`);
        for (const f of seen.findings) console.log(`  ${f.severity} ${rectName(f.at)}${f.stand ? `  seen from ${f.stand.join(',')}` : ''}  ${f.says}`);
    }
}
