// The tour: every room as a player sees it, from places spread over all the ground he can reach, on one sheet a room. The survey counts what is wrong with the
// net; whether a room looks right only a picture says, and one picture says it for one place.
//
//   node tools/renderer/tour.mts [room ...]        # needs `lab.mts build` and states (`lab.mts go`); a sheet and its places for each room in out/renderer/lab/tour/
//        [--places 9]: how many; the borders come first        [--at x,y;x,y]: these instead, for one room; x,y,2: on that collision plane, where two ways cross
//        [--view game]: or bones, shape, grid                 [--half 2]: a sheet shows every second dot, 1 all of them
//        [--like tour]: the places of that folder again: before and after a change, or the flat picture (SOE_MAPS3D_DEPTH=2d), which has no heights to find places by
//        [--against tour]: the same, and for every place how many dots differ by more than 10 from that folder's picture. A picture repeats itself to the dot
//                          but for a sparkle here and there (0.1 at most), so a room a change did not touch says 0.0. Before the change: --out before; after it: --against before --out after
//        [--part 1/4]: a share of the rooms                    [--out name]: another folder beside tour/
//        [--wait 150]: frames in each place; 60 where the room's script soon sends him on (0x6F)
//   The picture is what the environment says (SOE_MAPS3D_*, SOE_WIDESCREEN), as with `lab.mts look`: without weather unless SOE_MAPS3D_WEATHER names one.
import { existsSync, mkdirSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { measure } from './heights.mts';
import { LAB, STATES, each, planeAt, putThere, run, cellsAt } from './lab.mts';
import { png, unpng } from './shots.mts';
import { places } from './survey.mts';
import { heed } from './lock.mts';

const WAIT = 150, EVERY = 5;       // frames: what the view needs to come to rest; pictures drawn in between
type At = { x: number; y: number; plane?: number; cells?: number[] };

/** Those that lie furthest from each other, so that a few of them show most of the room. */
export function spread(all: At[], n: number): At[] {
    if (all.length <= n) return all;
    const mx = all.reduce((s, p) => s + p.x, 0) / all.length, my = all.reduce((s, p) => s + p.y, 0) / all.length, far = (a: At, b: At): number => Math.hypot(a.x - b.x, a.y - b.y);
    const out = [all.reduce((a, b) => far(b, { x: mx, y: my }) < far(a, { x: mx, y: my }) ? b : a)];
    while (out.length < n) out.push(all.reduce((a, b) => Math.min(...out.map(o => far(b, o))) > Math.min(...out.map(o => far(a, o))) ? b : a));
    return out;
}

/** The frames at which his view has come to rest in each place, and the script that takes him there. */
export function tourScript(at: At[], wait = WAIT): { script: string; frames: number[] } {
    const script = ['turbo on'], frames: number[] = [];
    let now = 1;
    for (const p of at) {
        const put = putThere(p.x, p.y, p.plane, p.cells), lead = 1 + 6 + put.length * 3 + 1;      // what the commands before the wait take
        script.push('loadstate 0', 'wait 5', ...put, `wait ${wait}`);
        frames.push(Math.floor((now + lead + wait - EVERY) / EVERY) * EVERY);
        now += lead + wait;
    }
    return { script: [...script, 'quit', ''].join('\n'), frames };
}

/** How many of a hundred dots differ by more than 10 in one of their colours, for each picture of two sheets. */
export function apart(a: Buffer, b: Buffer, wide: number, w: number, h: number, count: number, cols: number): number[] {
    const sum = new Array<number>(count).fill(0);
    for (let i = 0; i < a.length; i += 4) {
        const x = i / 4 % wide, y = Math.floor(i / 4 / wide), n = Math.floor(y / h) * cols + Math.floor(x / w);
        if (n < count && Math.max(Math.abs(a[i] - b[i]), Math.abs(a[i + 1] - b[i + 1]), Math.abs(a[i + 2] - b[i + 2])) > 10) sum[n]++;
    }
    return sum.map(v => v * 100 / (w * h));
}

async function main(argv: string[]): Promise<void> {
    const names: string[] = [], opt: Record<string, string> = {};
    for (let i = 0; i < argv.length; i++) if (argv[i].startsWith('--')) opt[argv[i].slice(2)] = argv[++i]; else names.push(argv[i].toLowerCase().replace(/^0x/, ''));
    heed(names);
    if (opt.against) opt.like = opt.against;
    if (opt.against && (opt.out ?? 'tour') === opt.against) throw new Error('--against: give another --out, or the pictures to compare with are written over');
    const [part, parts] = (opt.part ?? '1/1').split('/').map(Number), half = +(opt.half ?? 2), dir = join(LAB, opt.out ?? 'tour');
    const rooms = (names.length ? names : readdirSync(STATES).filter(f => /^[0-9a-f]{2}\.sav$/.test(f)).map(f => f.slice(0, 2)).sort()).filter((_, i) => i % parts === part - 1);
    mkdirSync(dir, { recursive: true });
    await each(rooms, async room => {
        let at: At[];
        if (opt.at) at = opt.at.split(';').map(p => { const [x, y, plane] = p.split(',').map(Number); return { x, y, plane }; });
        else if (opt.like) {
            const file = join(LAB, opt.like, `${room}.txt`);
            if (!existsSync(file)) { console.log(`${room}: not in ${opt.like}`); return; }
            at = [...readFileSync(file, 'utf8').matchAll(/^\d+\. (\d+),(\d+)/gm)].map(p => ({ x: +p[1], y: +p[2] }));
        } else {
            const m = await measure(room, 40) ?? await measure(room, 120);
            if (!m) { console.log(`${room}: draws nothing`); return; }
            const border = places(m, 256, true), n = +(opt.places ?? 9), edge = spread(border, Math.min(border.length, Math.floor(n / 3)));
            at = spread([...edge, ...places(m, 128)], 1e9), at = [...edge, ...spread(at.slice(edge.length).filter(p => edge.every(e => Math.hypot(e.x - p.x, e.y - p.y) > 60)), n - edge.length)];
        }
        if (!at.length) { console.log(`${room}: nowhere to stand`); return; }
        at.sort((a, b) => a.y - b.y || a.x - b.x);
        const { script, frames } = tourScript(at.map(p => ({ ...p, plane: p.plane ?? planeAt(room, p.x, p.y), cells: cellsAt(room, p.x, p.y) })), +(opt.wait ?? WAIT));
        const from = await run({ name: `tour-${room}`, state: join(STATES, `${room}.sav`), script, timeout: 60000 + 30000 * at.length,
            env: { SOE_MAPS3D_EVERY: String(EVERY), SOE_MAPS3D_SHOT_FRAMES: frames.join(','), SOE_MAPS3D_SEED: '7', ...(opt.view ? { SOE_MAPS3D_VIEW: opt.view } : {}) } });
        const shots = readdirSync(join(from, 'shot')), log = readFileSync(join(from, 'run.log'), 'utf8'), pics: { w: number; h: number; data: Buffer }[] = [], said: string[] = [];
        frames.forEach((f, k) => {
            const shot = shots.find(s => s.startsWith(`${f}-window-`)), w = shot ? +shot.match(/-(\d+)\.bgrx/)![1] : 0;
            if (!shot) { said.push(`${pics.length + 1}. ${at[k].x},${at[k].y}: no picture`); return; }
            const all = readFileSync(join(from, 'shot', shot)), h = all.length / 4 / w, sw = Math.floor(w / half), sh = Math.floor(h / half), small = Buffer.alloc(sw * sh * 4);
            for (let y = 0; y < sh; y++) for (let x = 0; x < sw; x++) for (let c = 0; c < 4; c++) {
                let sum = 0;
                for (let j = 0; j < half; j++) for (let i = 0; i < half; i++) sum += all[((y * half + j) * w + x * half + i) * 4 + c];
                small[(y * sw + x) * 4 + c] = sum / half / half;
            }
            pics.push({ w: sw, h: sh, data: small }), said.push(`${pics.length}. ${at[k].x},${at[k].y}`);
        });
        if (!pics.length) { console.log(`${room}: no picture, see ${join(from, 'run.log')}`); return; }
        const cols = 3, w = pics[0].w + 6, h = pics[0].h + 6, sheet = Buffer.alloc(Math.min(cols, pics.length) * w * h * Math.ceil(pics.length / cols) * 4, 90), wide = Math.min(cols, pics.length) * w;
        pics.forEach((p, n) => { for (let y = 0; y < p.h; y++) p.data.copy(sheet, ((Math.floor(n / cols) * h + y) * wide + n % cols * w) * 4, y * p.w * 4, (y + 1) * p.w * 4); });
        const old = opt.against && existsSync(join(LAB, opt.against, `${room}.png`)) ? unpng(readFileSync(join(LAB, opt.against, `${room}.png`))) : null;
        const other = old && (old.width !== wide || old.data.length !== sheet.length ? 'another size' : `differs by ${apart(sheet, old.data, wide, w, h, pics.length, cols).map(v => v.toFixed(1)).join(' ')} %`);
        writeFileSync(join(dir, `${room}.png`), png(sheet, wide));
        writeFileSync(join(dir, `${room}.txt`), `room ${room}, ${pics.length} places in reading order, ${cols} in a row\n${said.join('\n')}\n`);
        rmSync(from, { recursive: true, force: true });
        console.log(`${room}: ${pics.length} places, ${log.match(/[\d.]+ ms a frame/g)?.at(-1) ?? 'no time'}${other ? `, ${other}` : ''}`);
    });
    if (!existsSync(dir)) return;
    console.log(dir);
}

if (process.argv[1] === import.meta.filename) await main(process.argv.slice(2)).catch(e => { console.error((e as Error).message); process.exitCode = 1; });
