// Which rooms are nearly the same room? Counted from the player's own ROM: the graphics two rooms share, and how many of their cells agree when one lies over the other, mirrored or not.
// Such rooms are twins: they share biome, tags, walls, floors and the program that builds their mesh (`twin` in docs/3d/rooms/<room>/room.json, checked by tests/room-pages.test.mts).
//
//   node tools/renderer/rooms/kin.mts               # all pairs (about half a minute), and what room.json does not say yet
//   node tools/renderer/rooms/kin.mts 0e 72         # only what is like these rooms
//   node tools/renderer/rooms/kin.mts --graphics    # also rooms that share their graphics but not their plan: the same mesh program, rooms of their own
import { openDecoder } from '../decoder.mts';
import { loadRoom } from './room.mts';
import { pageOf } from './pages.mts';

/** Cells on the back layer that occur this often are paving and say nothing about the plan. */
const COMMON = 40;
/** Twins agree in this share of the cells that say something, and in this share of their graphics. */
export const ALIKE = 0.5, GRAPHICS = 0.8;

interface Sheet { id: number; cw: number; key: Int32Array; rare: number[]; drawn: Set<number>; at: [Map<number, number[]>, Map<number, number[]>] }
export interface Kin { a: number; b: number; graphics: number; cells: number; mirrored: boolean; by: [number, number] }

export function compare(a: Sheet, b: Sheet): Kin {
    let both = 0; for (const k of a.drawn) both += +b.drawn.has(k);
    const graphics = both / Math.min(a.drawn.size, b.drawn.size), out: Kin = { a: a.id, b: b.id, graphics, cells: 0, mirrored: false, by: [0, 0] };
    if (graphics < 0.4) return out;
    let most = 0;
    for (const m of [0, 1] as const) {
        const votes = new Map<number, number>();
        for (const c of a.rare) { const x = m ? a.cw - 1 - c % a.cw : c % a.cw, y = c / a.cw | 0; for (const q of b.at[m].get(a.key[c]) ?? []) { const o = (q % b.cw - x + 500) * 1000 + (q / b.cw | 0) - y + 500; votes.set(o, (votes.get(o) ?? 0) + 1); } }
        for (const [o, v] of votes) if (v > most) most = v, out.mirrored = m === 1, out.by = [Math.floor(o / 1000) - 500, o % 1000 - 500];
    }
    out.cells = most / Math.max(1, Math.min(a.rare.length, b.rare.length));
    return out;
}

function sheet(d: ReturnType<typeof openDecoder>, id: number): Sheet {
    const r = loadRoom(d, id), key = Int32Array.from(r.key2), times = new Map<number, number>(), drawn = new Set<number>(), at: Sheet['at'] = [new Map(), new Map()];
    for (const k of key) times.set(k, (times.get(k) ?? 0) + 1);
    for (const k of [...r.key1, ...r.key2]) if (k >= 0) drawn.add(k >> 2);
    const rare = [...key.keys()].filter(c => key[c] >= 0 && times.get(key[c])! <= COMMON);
    for (const c of rare) for (const m of [0, 1] as const) { const l = at[m].get(key[c] ^ m); if (l) l.push(c); else at[m].set(key[c] ^ m, [c]); }
    return { id, cw: r.cw, key, rare, drawn, at };
}

if (import.meta.main) {
    const args = process.argv.slice(2), only = args.filter(a => /^[0-9a-f]{2}$/i.test(a)).map(a => parseInt(a, 16)), loose = args.includes('--graphics'), d = openDecoder(), hex = (i: number): string => i.toString(16).padStart(2, '0');
    const all = Array.from({ length: 127 }, (_, i) => sheet(d, i)), found: Kin[] = [];
    for (let a = 0; a < all.length; a++) for (let b = a + 1; b < all.length; b++) if (!only.length || only.includes(a) || only.includes(b)) { const k = compare(all[a], all[b]); if (k.graphics >= GRAPHICS && (loose || k.cells >= ALIKE)) found.push(k); }
    for (const k of found.sort((x, y) => y.cells - x.cells)) {
        const twins = k.cells >= ALIKE, said = [[k.a, k.b], [k.b, k.a]].some(([p, q]) => pageOf(hex(p))?.twin?.of === hex(q));
        console.log(`${hex(k.a)} ${hex(k.b)}  graphics ${(k.graphics * 100).toFixed(0)} %  cells ${(k.cells * 100).toFixed(0)} %  ${twins ? `${k.mirrored ? 'mirrored' : 'as is'}, by ${k.by.join(',')} cells${said ? '' : '  <- not said in room.json'}` : 'the same graphics, another plan'}`);
    }
}
