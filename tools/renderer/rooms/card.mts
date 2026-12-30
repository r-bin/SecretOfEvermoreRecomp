// One picture that says what a room is built of, whole, whatever its size: the game's own picture, its skeleton (walls by their angle, widgets orange, decoration purple), the bare
// room with collision, and the bare room from the southeast and from the north. For whoever describes a room (docs/3d/rooms/README.md) or judges its shape. Needs `lab.mts build` and a state.
//
//   node tools/renderer/rooms/card.mts <room ...> [--size 420]      # out/renderer/rooms/<room>/card.png each
//   node tools/renderer/rooms/card.mts <room ...> --sheet <file>    # small ones below each other, for a look at many
//   colours and lines: docs/renderer/bones.md. The rows and columns are the game's own picture, 64 dots a tick
import { mkdirSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { REPO } from '../../compare/paths.mts';
import { closed } from '../review/planes.mts';
import { NODE, PART, bodyOf, type Body } from '../review/body.mts';
import { bonesOf, degrees, type Bones } from '../review/bones.mts';
import { gotTo } from '../review/reach.mts';
import { drawn, paint, see, side, type Look, type Seen } from '../review/see.mts';
import { png } from '../shots.mts';
import { box, canvas, text, type Rgb } from './draw.mts';
import type { Pic } from './room.mts';

/** As src/soe_maps3d_parts.c paints them. */
const LEVEL: Rgb = [48, 52, 63], GENTLE: Rgb = [94, 122, 51], SLOPE: Rgb = [199, 154, 34], LEAN: Rgb = [208, 74, 34], UP: Rgb = [44, 134, 180], WIDGET: Rgb = [240, 138, 36], DECOR: Rgb = [168, 104, 232], ROOF: Rgb = [63, 122, 69], PLUG: Rgb = [74, 79, 92];

/** Every triangle's colour in the skeleton. */
export function tones(b: Body): Rgb[] {
    const v = b.at, { w, walk, level } = b.map;
    return Array.from({ length: b.triangles }, (_, t) => {
        const k = t * 18, a = [v[k + 6] - v[k], v[k + 7] - v[k + 1], v[k + 8] - v[k + 2]], c = [v[k + 12] - v[k], v[k + 13] - v[k + 1], v[k + 14] - v[k + 2]];
        let n = [a[1] * c[2] - a[2] * c[1], a[2] * c[0] - a[0] * c[2], a[0] * c[1] - a[1] * c[0]];
        const long = Math.hypot(...n) || 1, to = n[1] + n[2] >= 0 ? long : -long;
        n = n.map(q => q / to);
        const angle = Math.acos(Math.min(1, Math.abs(n[1]))) * 57.29578, light = 0.62 + 0.16 * n[1] + 0.32 * Math.max(0, n[2]) - 0.14 * n[0], dim = (q: Rgb, by: number): Rgb => q.map(e => Math.min(255, e * by)) as Rgb;
        const part = b.part[t];
        if (part === PART.widget) return dim(WIDGET, light);
        if (part === PART.decoration) return dim(DECOR, light);
        if (part === PART.roof) return dim(ROOF, light);
        if (angle >= 6) return dim(angle < 25 ? GENTLE : angle < 65 ? SLOPE : angle < 84 ? LEAN : UP, light * 1.15);
        const x = (v[k] + v[k + 6] + v[k + 12]) / 3, y = (v[k + 1] + v[k + 7] + v[k + 13]) / 3, row = (v[k + 2] + v[k + 8] + v[k + 14]) / 3 - y, at = Math.floor(row / NODE) * w + Math.floor(x / NODE);
        return at >= 0 && at < walk.length && walk[at] ? dim(LEVEL, 1.7) : dim(LEVEL, at >= 0 && at < walk.length && y > level[at] + 8 ? 0.35 : 1);
    });
}

const put = (p: Pic, i: number, c: Rgb | number[]): void => { p.data[i * 4] = c[0], p.data[i * 4 + 1] = c[1], p.data[i * 4 + 2] = c[2]; };
function coloured(b: Body, look: Look, w: number, h: number, tone: Rgb[], only?: (triangle: number) => boolean): { pic: Pic; seen: Seen } {
    const seen = see(b, look, w, h, only ? (_, t) => only(t) : undefined), pic = canvas(w, h, PLUG);
    for (let i = 0; i < seen.tri.length; i++) if (seen.tri[i] >= 0) put(pic, i, tone[seen.tri[i]]);
    return { pic, seen };
}

/** Collision over the bare room: green to walk on, red not, the border between them; faint where something stands before it. */
function collision(b: Body, pic: Pic, seen: Seen, zoom: number): void {
    const { w, h, words, level } = b.map, cw = w / 4, on = (x: number, y: number): number => {
        if (x < 0 || y < 0 || x >= w * NODE || y >= h * NODE) return 1;
        const word = words[(y >> 4) * cw + (x >> 4)];
        return closed(word, word >> 4 & 3, x & 15, y & 15) ? 1 : 0;
    };
    for (let j = 0; j < pic.height; j++) for (let i = 0; i < pic.width; i++) {
        const x = Math.floor(i / zoom), y = Math.floor(j / zoom), o = j * pic.width + i, node = Math.min(h - 1, y >> 2) * w + Math.min(w - 1, x >> 2), no = on(x, y);
        const high = seen.tri[o] >= 0 ? (8192 - seen.far[o] - y - 0.5) / 2 : 0, free = Math.abs(high - level[node]) < 6, step = Math.max(1, Math.round(1 / zoom)), rim = on(x + step, y) !== no || on(x, y + step) !== no;
        const c: Rgb = no ? [255, 74, 61] : [59, 224, 106], k = rim ? free ? 0.95 : (i + j >> 2) % 2 ? 0.7 : 0 : free ? 0.34 : 0.07, q = rim ? [255, 40, 40] : c;
        for (let n = 0; n < 3; n++) pic.data[o * 4 + n] = pic.data[o * 4 + n] * (1 - k) + q[n] * k;
    }
}

const percent = (v: number): string => `${Math.round(v * 100)}`;
export const inShort = (m: Bones): string[] => [`upright ${percent(m.upright)} leans ${percent(m.leans)} slopes ${percent(m.slopes)}  square ${percent(m.square)}  of ${Math.round(m.area / 256)} tiles`, `rims ${m.rims.slice(0, 5).map(([r, s]) => `${r}:${percent(s)}`).join(' ')}`,
    `floors ${m.floors.filter(([, s]) => s >= 0.01).slice(0, 6).map(([r, s]) => `${r}:${percent(s)}`).join(' ')}  relief ${Math.round(m.relief)}  roof ${percent(m.roof)}`, `widgets ${m.widgets.length} glued ${m.glued}  decoration ${m.decoration.length}`];

export async function card(room: string, size: number): Promise<{ pic: Pic; bones: Bones } | null> {
    const [b, flat] = await Promise.all([bodyOf(room), bodyOf(room, 60, { SOE_MAPS3D_DEPTH: '2d' })]);
    if (!b || !flat) return null;
    const reached = gotTo(b), m = bonesOf(b, reached), zoom = Math.min(2, size / b.w, size / b.h), W = Math.round(b.w * zoom), H = Math.round(b.h * zoom), tone = tones(b), bare = (t: number): boolean => b.part[t] === PART.bone;
    // From aside: only what the game's picture shows, not the strip the mod adds around it, nor what merely closes a gap between two heights.
    const v = b.at, fills = new Uint8Array(b.triangles), inside = (t: number): boolean => { const k = t * 18, x = (v[k] + v[k + 6] + v[k + 12]) / 3, row = (v[k + 2] + v[k + 8] + v[k + 14] - v[k + 1] - v[k + 7] - v[k + 13]) / 3; return bare(t) && !fills[t] && x >= 0 && x < b.w && row > 1 && row < b.h; };
    for (const q of b.meshes) if (q.oneSided === 2) fills.fill(1, q.first / 3, (q.first + q.count) / 3);
    const look: Look = (x, y, z, out, i) => { out[i] = x * zoom, out[i + 1] = (z - y) * zoom, out[i + 2] = 8192 - y - z; };
    const game = canvas(W, H, [60, 0, 60]), colours = paint(flat, look, see(flat, look, W, H));
    for (let i = 0; i < colours.length; i++) if (colours[i]) put(game, i, [colours[i] >> 16 & 255, colours[i] >> 8 & 255, colours[i] & 255]);
    const bones = coloured(b, look, W, H, tone).pic, open = coloured(b, look, W, H, tone, bare);
    // How high and how steep the largest walls are.
    for (const w of b.walls.filter(q => degrees(q) >= 25 && q.area >= 700).sort((p, q) => q.area - p.area).slice(0, 14)) {
        const s = `${Math.round(w.high - w.low)} ${Math.round(degrees(w))}`, x = Math.round(w.x * zoom) - s.length * 3, y = Math.round((w.z - w.y) * zoom) - 3;
        if (x > 0 && y > 0 && x < W - 20 && y < H - 8) text(bones, x, y, s, degrees(w) >= 84 ? [255, 255, 255] : [255, 200, 90], 1);
    }
    collision(b, open.pic, open.seen, zoom);
    for (const p of [game, bones, open.pic]) for (let t = 64; t < Math.max(b.w, b.h); t += 64) box(p, Math.round(t * zoom), 0, 1, t % 256 ? 4 : 9, [255, 255, 255]), box(p, 0, Math.round(t * zoom), t % 256 ? 4 : 9, 1, [255, 255, 255]);
    const top = m.rims[0]?.[0] ?? 48, base = m.floors[0]?.[0] ?? 0, from = (turn: number, down: number): Look => {
        const t = turn * Math.PI / 180, d = down * Math.PI / 180, ct = Math.abs(Math.cos(t)), st = Math.abs(Math.sin(t)), k = Math.min(size / (b.w * ct + b.h * st), size / ((b.w * st + b.h * ct) * Math.sin(d) + (top - base + 60) * Math.cos(d))) * 0.98;
        return side(b.w / 2, base + (top - base) / 2, b.h / 2 + base, turn, down, k, size, size);
    };
    const south = coloured(b, from(32, 42), size, size, tone, inside).pic, north = coloured(b, from(180 - 25, 42), size, size, tone, inside).pic, pics = [game, bones, open.pic, south, north], gap = 6;
    const out = canvas(Math.max(1500, pics.reduce((n, p) => n + p.width + gap, 0)), size + 34, [14, 14, 18]);
    let at = 0;
    for (const p of pics) { for (let y = 0; y < p.height; y++) for (let x = 0; x < p.width; x++) { const o = ((y + 34) * out.width + at + x) * 4, k = (y * p.width + x) * 4; for (let n = 0; n < 3; n++) out.data[o + n] = p.data[k + n]; } at += p.width + gap; }
    text(out, 4, 4, `${room}  ${b.w}x${b.h}  ${b.outdoors ? 'under the sky' : 'indoors'}`, [255, 255, 120], 2);
    inShort(m).forEach((s, n) => text(out, 330 + (n >> 1) * 590, 4 + (n & 1) * 14, s, [220, 220, 220], 2));
    return { pic: out, bones: m };
}

const save = (file: string, p: Pic): void => { const d = Buffer.from(p.data); for (let i = 0; i < d.length; i += 4) { const r = d[i]; d[i] = d[i + 2], d[i + 2] = r; } writeFileSync(file, png(d, p.width)); };

async function main(argv: string[]): Promise<void> {
    const opt: Record<string, string> = {}, rooms: string[] = [];
    for (let i = 0; i < argv.length; i++) if (argv[i].startsWith('--')) opt[argv[i].slice(2)] = argv[++i]; else rooms.push(argv[i].toLowerCase().replace(/^0x/, '').padStart(2, '0'));
    if (!rooms.length) throw new Error('card.mts <room ...> [--size 420] [--sheet <file>]');
    const done: Pic[] = [], size = Number(opt.size ?? (opt.sheet ? 330 : 420)), todo = rooms.map((room, n) => ({ room, n }));
    await Promise.all([0, 1, 2].map(async () => {
        for (let next; (next = todo.shift());) {
            const c = await card(next.room, size);
            if (!c) { console.log(`${next.room}: nothing drawn`); continue; }
            console.log(`${next.room}  ${inShort(c.bones).join('  ')}`);
            if (opt.sheet) { done[next.n] = c.pic; continue; }
            const dir = join(REPO, 'out/renderer/rooms', next.room);
            mkdirSync(dir, { recursive: true }), save(join(dir, 'card.png'), c.pic);
        }
    }));
    const list = done.filter(Boolean);
    if (!opt.sheet || !list.length) return;
    const all = canvas(Math.max(...list.map(p => p.width)), list.reduce((n, p) => n + p.height + 4, 0));
    let y = 0;
    for (const p of list) { for (let j = 0; j < p.height; j++) all.data.set(p.data.subarray(j * p.width * 4, (j + 1) * p.width * 4), ((y + j) * all.width) * 4); y += p.height + 4; }
    save(resolve(opt.sheet), all);
}
if (process.argv[1] && resolve(process.argv[1]) === import.meta.filename) await main(process.argv.slice(2)).catch(e => { console.error((e as Error).message); process.exitCode = 1; });
