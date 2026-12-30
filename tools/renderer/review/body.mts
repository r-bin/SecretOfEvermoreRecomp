// The body of a room as the 3D maps mod draws it: every triangle with its paint, and the map it was made from. The program hands both over through a pipe,
// so nothing of it is written to the disk: a large room is 60 MB. Needs `lab.mts build` and a state of the room.
import { execFileSync } from 'node:child_process';
import { closeSync, constants, copyFileSync, mkdtempSync, openSync, readFileSync, rmSync } from 'node:fs';
import { open } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { STATES, run } from '../lab.mts';
import { parseWays, type Ways } from '../passages.mts';

export type Mesh = { texture: number; first: number; count: number; oneSided: number };
export type Texture = { x: number; y: number; w: number; h: number; dots: Uint32Array };      // 0xAARRGGBB, 0 empty; the alpha says what a dot is (src/soe_maps3d_model.h)
/** Bones that go on in one plane and are not level, as the skeleton view has them: square pixels, middle, where it looks, from where to where. */
export type Wall = { area: number; x: number; y: number; z: number; normal: [number, number, number]; low: number; high: number; west: number; east: number; north: number; south: number };
/** An edge along which a widget and a wall are one piece. */
export type Glued = { x: number; y: number; z: number; long: number };
/** `at`: six floats a corner: x east, y up, z the ground row, the paint's u and v, light. Three corners a triangle. A point is painted at row z - y.
 *  `drifts`: BG1 is a sheet over the whole room that scrolls by itself (leaves, darkness): its cells say nothing of the places below them.
 *  `him`: where the Boy stands, in the game's rows (-1: nowhere). `part`: per triangle what it is part of, PART. */
export type Body = { part: Uint8Array; walls: Wall[]; glued: Glued[]; room: number; outdoors: boolean; drifts?: boolean; meshes: Mesh[]; textures: Texture[]; at: Float32Array; triangles: number; meshOf: Uint8Array; w: number; h: number; map: Map3; cells: Cells; him: [number, number] };
/** Which graphic (docs/3d/tiles.md) and which word of the map each cell shows, BG1 and BG2. */
export type Cells = { w: number; h: number; hash: [Uint32Array, Uint32Array]; word: [Uint16Array, Uint16Array] };
/** The map, a node every 4 dots: BG2's height, BG1's, the floor's, what stops the light, and what stops it with air below (a crown). */
export type Map3 = Ways & { top: Float32Array; ground: Uint8Array; over: Uint8Array; crown: Float32Array };

export const SHEET = ['ground (BG2)', 'cover (BG1)', 'hut', 'things', 'sides', 'flat pieces', 'sides nobody painted', 'faces', 'pipes'];
export const NODE = 4;
/** kM3dBone and so on (src/soe_maps3d_model.h): the room itself, what adorns it, what stands in it, what hangs over it; a grey plug and plain paint where a hidden thing stood. */
export const PART = { bone: 1, decoration: 2, widget: 3, roof: 4, plug: 5, laid: 6 } as const;

export function parseBody(b: Buffer, world: Buffer): Body {
    if (b.length < 24 || b.toString('latin1', 0, 4) !== 'M3D3') throw new Error('no body');
    const int = (i: number): number => b.readInt32LE(i * 4), meshes: Mesh[] = [], textures: Texture[] = [], nm = int(3), nt = int(4), nv = int(5);
    let at = 24;
    for (let i = 0; i < nm; i++, at += 16) meshes.push({ texture: b.readInt32LE(at), first: b.readInt32LE(at + 4), count: b.readInt32LE(at + 8), oneSided: b.readInt32LE(at + 12) });
    for (let i = 0; i < nt; i++, at += 16) textures.push({ x: b.readInt32LE(at), y: b.readInt32LE(at + 4), w: b.readInt32LE(at + 8), h: b.readInt32LE(at + 12), dots: new Uint32Array(0) });
    const slice = (bytes: number): ArrayBuffer => { const s = b.buffer.slice(b.byteOffset + at, b.byteOffset + at + bytes) as ArrayBuffer; at += bytes; return s; };
    const v = new Float32Array(slice(nv * 24));
    for (const t of textures) t.dots = new Uint32Array(slice(t.w * t.h * 4));
    const cw = b.readInt32LE(at), ch = b.readInt32LE(at + 4), pairs = new Uint32Array(b.buffer.slice(b.byteOffset + at + 8, b.byteOffset + at + 8 + cw * ch * 16) as ArrayBuffer), pick = (k: number, j: number): Uint32Array => Uint32Array.from({ length: cw * ch }, (_, i) => pairs[(k * cw * ch + i) * 2 + j]);
    const cells: Cells = { w: cw, h: ch, hash: [pick(0, 0), pick(1, 0)], word: [Uint16Array.from(pick(0, 1)), Uint16Array.from(pick(1, 1))] };
    const meshOf = new Uint8Array(nv / 3);
    for (const m of meshes) meshOf.fill(m.texture, m.first / 3, (m.first + m.count) / 3);
    const ways = parseWays(world), n = ways.w * ways.h, from = 8 + 12 * n;
    const top = new Float32Array(world.buffer.slice(world.byteOffset + from, world.byteOffset + from + 4 * n) as ArrayBuffer);
    const crown = new Float32Array(b.buffer.slice(b.byteOffset + at + 8 + cw * ch * 16, b.byteOffset + at + 8 + cw * ch * 16 + 4 * n) as ArrayBuffer), map: Map3 = { ...ways, top, crown, ground: world.subarray(8 + 18 * n, 8 + 19 * n), over: world.subarray(8 + 19 * n, 8 + 20 * n) };
    const last = at + 8 + cw * ch * 16 + 4 * n, him: [number, number] = b.length >= last + 8 ? [b.readInt32LE(last), b.readInt32LE(last + 4)] : [-1, -1], part = Uint8Array.from(b.subarray(last + 8, last + 8 + nv / 3));
    let more = last + 8 + nv / 3;
    const walls = b.length > more ? b.readInt32LE(more) : 0, grown = walls || b.length > more ? b.readInt32LE(more + 4) : 0, floats = (n: number): number[] => { const f = Array.from({ length: n }, (_, k) => b.readFloatLE(more + 4 * k)); more += 4 * n; return f; };
    more += 8;
    const wall = Array.from({ length: walls }, (): Wall => { const [area, x, y, z, nx, ny, nz, low, high, west, east, north, south] = floats(13); return { area, x, y, z, normal: [nx, ny, nz], low, high, west, east, north, south }; });
    const glued = Array.from({ length: grown }, () => { const [x, y, z, x2, y2, z2] = floats(6); return { x: (x + x2) / 2, y: (y + y2) / 2, z: (z + z2) / 2, long: Math.hypot(x2 - x, y2 - y, z2 - z) }; });
    return { him, walls: wall, glued, part, room: int(1), outdoors: !!(int(2) & 1), drifts: !!(int(2) & 6), meshes, textures, at: v, triangles: nv / 3, meshOf, w: ways.w * NODE, h: ways.h * NODE, map, cells };
}

/** All that comes through a pipe. It is opened for both ways, so nobody waits for the other end; `done` says that the program has ended. */
async function drain(path: string, done: Promise<unknown>): Promise<Buffer> {
    const fd = openSync(path, constants.O_RDWR | constants.O_NONBLOCK), parts: Buffer[] = [], file = await open(path, constants.O_RDONLY | constants.O_NONBLOCK);
    let ended = false;
    void done.finally(() => { ended = true; });
    const chunk = Buffer.alloc(1 << 20);
    try {
        for (;;) {
            const n = await file.read(chunk, 0, chunk.length).then(r => r.bytesRead, e => { if ((e as NodeJS.ErrnoException).code === 'EAGAIN') return 0; throw e; });
            if (n) parts.push(Buffer.from(chunk.subarray(0, n)));
            else if (ended) return Buffer.concat(parts);
            else await new Promise(r => setTimeout(r, 2));
        }
    } finally { await file.close(); closeSync(fd); }
}

let runs = 0;      // several may run at once, also of one room
/** `state`: a save state other than the room's own. `first`: commands for the running game before the body is taken, `SETTLE` frames after the state is loaded. `keep`: where to put a state of
 *  the room as it is then. */
export type From = { state?: string; first?: string[]; keep?: string };
const SETTLE = 24;
export async function bodyOf(room: string, frame = 60, env: Record<string, string> = {}, from: From = {}): Promise<Body | null> {
    const dir = mkdtempSync(join(tmpdir(), 'body-')), pipe = join(dir, 'body'), at = frame + (from.first ? SETTLE + 2 * from.first.length : 0);       // a command takes two frames
    try {
        execFileSync('mkfifo', [pipe, `${pipe}.world`]);
        const script = ['loadstate 0', 'turbo on', ...from.first ? [`wait ${SETTLE}`, ...from.first] : [], `wait ${frame + 20}`, ...from.keep ? ['savestate 1', 'wait 10'] : [], 'quit', ''].join('\n');
        const name = `body-${room}-${process.pid}-${++runs}`, going = run({ name, state: from.state ?? join(STATES, `${room}.sav`), script, timeout: 40000,
            env: { SOE_MAPS3D_SCALE: '1', SOE_MAPS3D_SMOKE: '0', SOE_MAPS3D_LIGHT: 'dramatic', SOE_MAPS3D_EVERY: '10', SOE_MAPS3D_WHOLE: '1', SOE_MAPS3D_MODEL: pipe, SOE_MAPS3D_MODEL_FRAME: String(at), SOE_MAPS3D_SEED: '7', ...env } });
        const [body, world] = await Promise.all([drain(pipe, going), drain(`${pipe}.world`, going), going]), left = await going;
        if (from.keep) copyFileSync(join(left, 'saves/save1.sav'), from.keep);
        rmSync(left, { recursive: true, force: true });
        return body.length ? parseBody(body, world) : null;
    } finally { rmSync(dir, { recursive: true, force: true }); }
}

export const readBody = (file: string): Body => parseBody(readFileSync(file), readFileSync(`${file}.world`));
