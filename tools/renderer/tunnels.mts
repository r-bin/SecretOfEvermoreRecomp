// Where one walks over something and beneath it: tunnels, bridges, arches, a rock with a way behind it. Every cell of a room says on which plane it lies and who passes through it (docs/3d/tunnels.md),
// so the ROM alone knows them; and the drawn body has to carry whoever is on top and leave room for whoever is beneath.
//
//   node tools/renderer/tunnels.mts                  # all rooms, from the ROM in a second: what a room has of them
//   node tools/renderer/tunnels.mts <room ...>       # each of them, measured in the body the program draws: heights, floor, room for a head. Then what is wrong with it
// Needs EVERSCRIPT=<checkout> for the ROM's list, and `lab.mts build` with the lab's states for the body.
import { openDecoder } from './decoder.mts';
import { bodyOf } from './review/body.mts';
import { crossings, everywhere, flood, type Crossing } from './review/planes.mts';
import { measured, tunnels } from './review/tunnels.mts';
import { rectName } from './review/checks.mts';

const WAYS: Record<string, string> = { n: 'north', e: 'east', s: 'south', w: 'west' };
const ways = (c: Crossing): string => [...new Set(c.ways)].map(w => WAYS[w]).join(' and ') || 'nowhere', room2 = (n: number): string => n.toString(16).padStart(2, '0');

/** From the ROM alone: every floor counts, also one nobody gets to. */
export function inRom(maps: any, rom: Uint8Array, id: number): Crossing[] {
    const r = maps.decodeRoom(rom, id), cw = r.header.widthTiles as number, ch = r.header.heightTiles as number, g = { cw, ch, words: r.collisionWords.flat() as number[] };
    const one = maps.renderVramLayer(rom, r, r.layer1VramWords).data, two = maps.renderVramLayer(rom, r, r.layer2VramWords).data, w = cw * 4, front = new Uint8Array(w * ch * 4);
    for (let i = 0; i < front.length; i++) {
        const x = i % w * 4, y = Math.floor(i / w) * 4, c1 = r.layer1VramWords[y >> 4][x >> 4] & 0x2000, c2 = r.layer2VramWords[y >> 4][x >> 4] & 0x2000;
        let dots = 0;
        if (c1 || c2) for (let k = 0; k < 16; k++) { const o = ((y + (k >> 2)) * cw * 16 + x + (k & 3)) * 4 + 3; dots += (c1 && one[o]) || (c2 && two[o]) ? 1 : 0; }
        front[i] = dots >= 8 ? 1 : 0;
    }
    return crossings(g, flood(g, everywhere(g)), front);
}

if (import.meta.url === `file://${process.argv[1]}`) {
    const rooms = process.argv.slice(2).filter(a => !a.startsWith('--')).map(a => a.toLowerCase().replace(/^0x/, '').padStart(2, '0'));
    if (!rooms.length) {
        const { maps, rom } = openDecoder(), n = { over: 0, below: 0 };
        for (let id = 0; id < 127; id++) {
            const all = inRom(maps, rom, id), over = all.filter(c => c.kind === 'over'), below = all.filter(c => c.kind === 'below');
            n.over += over.length, n.below += below.length;
            if (all.length) console.log(`${room2(id)}  ${over.length ? `over each other ${over.map(c => rectName(c.at)).slice(0, 6).join('  ')}${over.length > 6 ? ` and ${over.length - 6} more` : ''}` : ''}${over.length && below.length ? '; ' : ''}${below.length ? `${below.length} ways through below something` : ''}`);
        }
        console.log(`${n.over} places where one walks over another, ${n.below} ways through below something`);
    } else for (const room of rooms) {
        const b = await bodyOf(room), list = b ? measured(b) : [], num = (v: number): string => Number.isNaN(v) ? '-' : String(Math.round(v)), pc = (v: number): string => `${Math.round(v * 100)} %`;
        console.log(`${room}: ${list.length ? `${list.length} places` : b ? 'nobody walks over or below anything' : 'nothing drawn'}`);
        for (const m of list) {
            const mid = m.nodes[m.nodes.length >> 1], at = `${room}@${mid % b!.map.w * 4 + 2},${Math.floor(mid / b!.map.w) * 4 + 2}`;
            console.log(`  ${m.kind === 'over' ? `over   plane ${m.top} at ${num(m.up)}, below it plane ${m.under} at ${num(m.low)}` : `below  plane ${m.under} at ${num(m.low)}`}  ${rectName(m.at)}, out to the ${ways(m)}; ${m.kind === 'over' ? `carried on ${pc(m.deck)}, ` : ''}floor on ${pc(m.floor)}, room for a head on ${pc(m.head)}${m.falls.length ? `, ${m.falls.length} falls` : ''}   lab.mts look ${m.kind === 'over' ? `${at},${m.top} ${at},${m.under}` : `${at},${m.under}`}`);
        }
        for (const f of b ? tunnels(b, () => false, list) : []) console.log(`  ${f.severity} ${rectName(f.at)}  ${f.says}`);
    }
}
