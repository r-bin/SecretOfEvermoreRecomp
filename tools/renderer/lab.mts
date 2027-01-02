// The 3D maps lab: build the mod apart from everyone else's build, walk into any room headless, look at it, compare, replay.
// How to work with it: .agents/skills/maps3d/SKILL.md. Everything lands in out/renderer/lab/ (ignored: pictures hold the game's art).
//
//   node tools/renderer/lab.mts build                        # clone of build/ once, then only src/soe_maps3d*.c, ~5 s, and what others committed since
//        SOE_LAB_TRY='soe_room_tour.c soe_combat_rng.c': these uncommitted files of src/ too, to try them before a commit
//   node tools/renderer/lab.mts go <room ...> --from <everscript>       # a save state in each room, through the script of a door
//        [--wait 700]: frames after the door. A room whose enter script sends the Boy on needs fewer
//        [--door 1]: that one of its doors, with what its script sets first. A map of several huts or caves shows the one the door names
//   node tools/renderer/lab.mts empty <room[@x,y] ...>        # the same without the room's own script: teleport, fade in, nobody there.
//        For rooms no door leads into, or whose script leads on. What the script would set (palette, objects) is missing
//   node tools/renderer/lab.mts look <room[@x,y] ...> [--out name] [--frame 280] [--cols 3] [--view grid|shape|bones] [--script file]
//        [--objects 12=1,13=2]: map objects in these states (objects.mts <room> lists them)
//        [--collision on] [--decoration normal|marked|hidden] [--widgets normal|marked|hidden] [--canopy normal|marked|hidden]: docs/renderer/bones.md. Bones also prints faults and walls
//   node tools/renderer/lab.mts flat <room[@x,y] ...>        # the flat picture against a run without the mod
//   node tools/renderer/lab.mts sync                         # the recorded replays, each plain and with widescreen + 3D
//   node tools/renderer/lab.mts play                         # checked: copies the lab's program to build/, as ...-3d
//   SOE_LAB=<name> node tools/renderer/lab.mts freeze        # a lab of one's own: keeps today's program; look, flat and go with the same SOE_LAB use it
//   x,y: where the Boy is put, in room pixels (God mode is on: he may stand anywhere). SOE_MAPS3D_* pass through.
//   Where two ways cross, x,y,1 or x,y,2 says on which collision plane; elsewhere the place itself does.
//   SOE_LAB_GATE=2: at most so many games at once on this machine, of all who set it. For several agents side by side
//   No weather, nothing that flies or drifts, no smoke: pictures show the maps. SOE_MAPS3D_WEATHER=changing (or storm, …): all of it, as players see it.
import { execFileSync, spawn } from 'node:child_process';
import { constants, copyFileSync, cpSync, existsSync, linkSync, mkdirSync, readFileSync, readdirSync, realpathSync, renameSync, rmSync, statSync, symlinkSync, utimesSync, writeFileSync } from 'node:fs';
import { cpus } from 'node:os';
import { basename, join, resolve } from 'node:path';
import { REPO, defaultRom } from '../compare/paths.mts';
import { openDecoder, type Decoder } from './decoder.mts';
import { png } from './shots.mts';
import { heed } from './lock.mts';
import { statesOf, toggle } from './review/toggle.mts';

// SOE_LAB=<name>: a lab of one's own beside this one, with a program that stays the same while others build (`freeze`), its own runs and sheets.
const OWN = (process.env.SOE_LAB ?? '').replace(/[^\w-]/g, '');
export const LAB = join(REPO, 'out/renderer/lab'), WORK = OWN ? join(LAB, `lab-${OWN}`) : LAB, BUILD = join(LAB, 'build'), GAME = 'SecretOfEvermoreSNESRecomp', EXE = OWN ? join(WORK, GAME) : join(BUILD, GAME), STATES = join(LAB, 'states');
const JOBS = Math.min(4, cpus().length, +(process.env.SOE_LAB_JOBS || 4)), OBJECTS = 'CMakeFiles/SecretOfEvermoreSNESRecomp.dir';
type Run = { name: string; state?: string; script: string; env?: Record<string, string>; frame?: number; rom?: string; timeout?: number };

/* ---- scripts and WRAM, pure: tests/rooms-3d.test.mts ---- */

const word = (v: number): string => Buffer.from([v & 255, v >> 8 & 255]).toString('hex');

/** `06` or `06@430,960`. */
export function place(text: string): { room: string; x?: number; y?: number; plane?: number; name: string } {
    const m = text.toLowerCase().match(/^(?:0x)?([0-9a-f]{1,2})(?:@(\d+),(\d+)(?:,([12]))?)?$/);
    if (!m) throw new Error(`${text}: a room in hex, or room@x,y`);
    const room = m[1].padStart(2, '0');
    return m[2] ? { room, x: +m[2], y: +m[3], ...(m[4] ? { plane: +m[4] } : {}), name: [room, ...m.slice(2).filter(Boolean)].join('-') } : { room, name: room };
}

/** The commands that put the Boy and the Dog somewhere; `plane`: the collision plane one is on there (0: leave it), or he stands below a bridge he should stand on.
 *  `cells`: which two cells of the grid they stand on. The game notes that (+$3A) only when somebody walks, and by it and the plane it draws him before the scenery or behind it ($8F:C773). */
export function putThere(x: number, y: number, plane = 0, cells: number[] = []): string[] {
    const planes = plane ? [[0x4EA1, plane << 4], [0x4F4F, plane << 4], ...cells.map((v, i) => [[0x4EC3, 0x4F71][i], v])] : [];
    return [[0x4EA3, x], [0x4EA5, y], [0x4F51, x - 20], [0x4F53, y + 6], ...planes].map(([a, v]) => `pokefor ${a.toString(16)} ${word(v)} 3`);
}

/** The collision plane of a place by the room's own data: 0 where two of them cross, and without EVERSCRIPT=<checkout>. */
const collisions = new Map<string, number[][]>();
const collisionOf = (room: string): number[][] => {
    if (!collisions.has(room)) {
        const from = process.env.EVERSCRIPT;      // without its decoder everybody keeps the plane he came on
        if (from && existsSync(join(from, 'dist/games'))) decoder ??= openDecoder();
        collisions.set(room, decoder ? decoder.maps.decodeRoom(decoder.rom, parseInt(room, 16)).collisionWords : []);
    }
    return collisions.get(room)!;
};
export const planeAt = (room: string, x: number, y: number): number => ((collisionOf(room)[y >> 4]?.[x >> 4] ?? 0) >> 4 & 3) % 3;
/** The Boy's cell and the Dog's, as putThere() wants them; none without the decoder. */
export function cellsAt(room: string, x: number, y: number): number[] {
    const wide = collisionOf(room)[0]?.length ?? 0;
    return wide ? [[x, y], [x - 20, y + 6]].map(([px, py]) => ((Math.max(0, py) >> 4) * wide + (Math.max(0, px) >> 4)) * 2) : [];
}
let decoder: Decoder | undefined;

/** Load the state, put the Boy (and the Dog beside him) somewhere, let the room settle, dump. Fast-forward shifts animations by a frame. `then`: commands once he stands there. */
export function standScript(at: { x?: number; y?: number; plane?: number; cells?: number[] }, frames: number, turbo = true, then: string[] = []): string {
    const put = at.x === undefined ? [] : putThere(at.x, at.y!, at.plane, at.cells);
    return ['loadstate 0', ...turbo ? ['turbo on'] : [], 'wait 10', ...put, ...then, `wait ${frames + 20}`, 'dump z', 'quit', ''].join('\n');
}

/** The script engine starts what lies in a free slot: 20 slots of 79 bytes at $28FC, the running ones listed at $2F28, `$86` bytes long. */
export function doorScript(wram: Uint8Array, address: number, frames = 700): string {
    const W = (a: number): number => wram[a] | wram[a + 1] << 8;
    let slot = -1;
    for (let i = 19; i >= 0 && slot < 0; i--) if (!W(0x28FC + 79 * i + 3)) slot = 0x28FC + 79 * i;
    if (slot < 0) throw new Error('no free script slot in the state one starts from');
    const end = W(0x86), entry = Buffer.alloc(79);
    entry.writeUIntLE(address, 0, 3), entry[3] = 2;
    return ['loadstate 0', 'turbo on', 'wait 60', `poke ${slot.toString(16)} ${entry.toString('hex')}`, `poke ${(0x2F28 + end).toString(16)} ${word(slot)}0000`,
        `poke 86 ${word(end + 2)}`, `wait ${frames}`, 'dump z', 'savestate 1', 'wait 10', 'quit', ''].join('\n');
}

/* ---- the private build ---- */

const clone = (from: string, to: string): void => cpSync(from, to, { recursive: true, verbatimSymlinks: true, mode: constants.COPYFILE_FICLONE });

function build(): void {
    /* In a worktree build/ is a link to the main one: copied as a link, the lab built into the owner's game (2026-12-31, 2027-01-01). */
    const at = join(REPO, 'build'), whole = existsSync(at) ? realpathSync(at) : at, linked = (dir: string): string[] => existsSync(join(dir, OBJECTS, 'link.txt')) ? [...readFileSync(join(dir, OBJECTS, 'link.txt'), 'utf8').matchAll(/\/src\/(soe_(?!maps3d)\w+\.c)\.o/g)].map(m => m[1]) : [];
    // The whole build gained a source file that is not the mod's (a new plugin): the copy could not link its caller, so it is made anew.
    const lacks = existsSync(BUILD) && existsSync(join(whole, GAME)) && linked(whole).some(f => !linked(BUILD).includes(f));
    const fresh = lacks || !existsSync(BUILD);     // its objects are as new as the copy, and still made from older sources
    if (fresh) {
        if (!existsSync(join(whole, GAME))) throw new Error('no whole build yet in build/: docs/setup.md');
        mkdirSync(LAB, { recursive: true });
        const next = `${BUILD}.${process.pid}`;
        clone(whole, next);
        rmSync(BUILD, { recursive: true, force: true });
        renameSync(next, BUILD);
    }
    const flags = readFileSync(join(BUILD, OBJECTS, 'flags.make'), 'utf8'), flag = (k: string): string => flags.match(new RegExp(`^${k} = (.*)$`, 'm'))?.[1] ?? '';
    // What CMakeLists.txt adds for a single file stands apart: without it the lab once measured, and drew, with -O1.
    const told = (f: string): string | undefined => flags.match(new RegExp(`/src/${f.replace('.', '\\.')}\\.o_OPTIONS = (.*)$`, 'm'))?.[1];
    // Bound C without its SOE_COST has no marks: a fade in 0x3F ended the program (2027-01-01).
    const named = (f: string): string => (flags.match(new RegExp(`/src/${f.replaceAll('.', '\\.')}\\.o_DEFINES = (.*)$`, 'm'))?.[1] ?? '').split(';').filter(Boolean).map(d => ` -D${d}`).join('');
    const own = (f: string): string => named(f) + ' ' + (told(f) ?? (flags.includes(`/src/${f}.o`) || !ours.includes(f) ? '' : told('soe_maps3d.c')) ?? '').replaceAll(';', ' ');     // a file newer than the copy: as its neighbours
    const src = join(REPO, 'src'), ours = readdirSync(src).filter(f => f.startsWith('soe_maps3d')), time = (f: string): number => existsSync(f) ? statSync(f).mtimeMs : 0;
    // A header concerns every file, a table (.inc) only the one that includes it.
    const shared = Math.max(...ours.filter(f => f.endsWith('.h')).map(f => time(join(src, f)))), tables = ours.filter(f => f.endsWith('.inc'));
    const newest = (f: string): number => { const text = readFileSync(join(src, f), 'utf8'); return Math.max(shared, time(join(src, f)), ...tables.filter(t => text.includes(`"${t}"`)).map(t => time(join(src, t)))); };
    const old = ours.filter(f => f.endsWith('.c')).filter(f => fresh || time(join(BUILD, OBJECTS, 'src', `${f}.o`)) <= newest(f));
    // The other files of src/ are as old as the copy: `play` once gave the owner a room tour from before its fix. Committed changes join, half-done ones do not.
    const made = (f: string): number => time(join(fresh ? join(REPO, 'build') : BUILD, OBJECTS, 'src', `${f}.o`));
    // The reconstructed C as well: `play` gave the owner a game that aborted in 0x17, two days after the routine was repaired.
    const all = [...readdirSync(src), ...readdirSync(join(src, 'bound-c'), { recursive: true, encoding: 'utf8' }).map(f => `bound-c/${f}`)];
    const late = all.filter(f => f.endsWith('.c') && !ours.includes(f) && made(f) && made(f) <= time(join(src, f)));
    // What the whole build has made since is taken from there; a pull touches a thousand files at once.
    const taken = late.filter(f => f.startsWith('bound-c/') && time(join(whole, OBJECTS, 'src', `${f}.o`)) > time(join(src, f)));
    for (const f of taken) copyFileSync(join(whole, OBJECTS, 'src', `${f}.o`), join(BUILD, OBJECTS, 'src', `${f}.o`), constants.COPYFILE_FICLONE);
    // A plugin that is new since the copy: CMakeLists.txt names it and the copy has never linked it.
    const listed = [...readFileSync(join(REPO, 'CMakeLists.txt'), 'utf8').matchAll(/\bsrc\/(soe_(?!maps3d)\w+\.c)\b/g)].map(m => m[1]), added = [...new Set(listed)].filter(f => existsSync(join(src, f)) && !linked(BUILD).includes(f));
    const others = [...late.filter(f => !taken.includes(f)), ...added];
    const half = others.length ? execFileSync('git', ['status', '--porcelain', '--', ...others.map(f => `src/${f}`)], { cwd: REPO, encoding: 'utf8' }).split('\n').map(l => l.slice(3)) : [];
    const tried = (process.env.SOE_LAB_TRY ?? '').split(/[\s,]+/);
    old.push(...others.filter(f => !half.includes(`src/${f}`) || tried.includes(f)));
    // After a failure the next build must not find nothing to do. Not deleted: of a file that is not the mod's only its old object says that the game links it at all.
    const again = (): void => { for (const f of old) { const o = join(BUILD, OBJECTS, 'src', `${f}.o`); if (existsSync(o)) utimesSync(o, 1, 1); } };
    // One shell runs them side by side; `wait` hides their exit codes, so each leaves a mark when it fails.
    const failed = join(BUILD, 'failed');
    rmSync(failed, { force: true });
    const cc = old.map((f, i) => `(/usr/bin/cc ${flag('C_DEFINES')} ${flag('C_INCLUDES')} ${flag('C_FLAGS')} ${own(f)} -c '${join(src, f)}' -o ${OBJECTS}/src/${f}.o || echo ${f} >> failed) &${i % 8 === 7 ? '\nwait' : ''}`).join('\n');
    execFileSync('/bin/sh', ['-c', `${cc}\nwait`], { cwd: BUILD, stdio: 'inherit' });
    if (existsSync(failed)) { again(); throw new Error(`does not compile: ${readFileSync(failed, 'utf8').trim()}`); }
    if (old.length || taken.length) {
        // The copy's list of objects is as old as the copy: a source file added since then joins it here, one that is gone leaves it.
        const list = join(BUILD, OBJECTS, 'link.txt'), was = readFileSync(list, 'utf8'), left = was.replace(/ \S*\/src\/(soe_maps3d\w*\.c)\.o/g, (m, f) => ours.includes(f) ? m : '');
        const now = [...ours, ...added.filter(f => old.includes(f))].filter(f => f.endsWith('.c') && !left.includes(`/src/${f}.o`)).reduce((s, f) => s.replace(/\S*\/src\/soe_maps3d\.c\.o/, m => `${m} ${m.replace('soe_maps3d.c', f)}`), left);
        if (now !== was) writeFileSync(list, now);
        try { execFileSync('/bin/sh', [join(OBJECTS, 'link.txt')], { cwd: BUILD, stdio: 'inherit' }); }
        catch (e) { again(); throw e; }
        // The runs of the program before this one: each holds on to its 180 MB. The sheets lie beside them and stay.
        rmSync(join(LAB, 'runs'), { recursive: true, force: true });
    }
    clone(join(REPO, 'mods/preloaded/packages'), join(BUILD, 'mods/preloaded/packages'));
    console.log(old.length || taken.length ? `built: ${old.join(' ')}${taken.length ? ` and ${taken.length} routines taken from build/` : ''}` : 'nothing to do');
}

/** The common lab's program as it is now, for this lab alone. */
function freeze(): void {
    mkdirSync(WORK, { recursive: true });
    copyFileSync(join(BUILD, GAME), `${EXE}.new`, constants.COPYFILE_FICLONE);
    renameSync(`${EXE}.new`, EXE);
    console.log(EXE);
}

/** One copy per build, hard-linked into every place: macOS checks a program once per file, with a window on the screen. */
function program(): string {
    if (!existsSync(EXE)) throw new Error('no program: run `lab.mts build` first');
    const s = statSync(EXE), dir = join(WORK, 'bin'), file = join(dir, `${s.ino}-${Math.round(s.mtimeMs)}`);
    if (existsSync(file)) return file;
    mkdirSync(dir, { recursive: true });
    for (const f of readdirSync(dir)) if (!f.startsWith(basename(file))) rmSync(join(dir, f), { force: true, recursive: true });
    // Whole before it has its name: another tool may start it the moment it is there.
    const mine = `${file}.${process.pid}`;
    copyFileSync(EXE, mine, constants.COPYFILE_FICLONE);
    renameSync(mine, file);
    try { execFileSync(file, ['--help'], { cwd: dir, stdio: 'ignore', timeout: 60000 }); } catch { /* only the first start counts */ }
    return file;
}

/** A place to run in. macOS also checks every new path of a program for 1.7 s, four times what a short run takes, and the program looks for its files beside
 * itself: so a few folders keep their link, whoever is free takes one, and what a run leaves is moved out of it. Several tools may ask at once. */
function takePlace(): { dir: string; free: () => void } {
    const file = program(), home = join(WORK, 'places', basename(file));
    if (!existsSync(home)) {
        mkdirSync(home, { recursive: true });
        for (const f of readdirSync(join(WORK, 'places'))) if (f !== basename(file)) rmSync(join(WORK, 'places', f), { recursive: true, force: true });
    }
    for (let n = 0; ; n++) {
        const dir = join(home, String(n)), lock = join(home, `${n}.lock`);
        try { writeFileSync(lock, String(process.pid), { flag: 'wx' }); } catch {
            try { process.kill(+readFileSync(lock, 'utf8') || process.pid, 0); continue; } catch (e) { if ((e as { code?: string }).code !== 'ESRCH') continue; }
            writeFileSync(lock, String(process.pid));        // its owner is gone
        }
        mkdirSync(dir, { recursive: true });
        for (const f of readdirSync(dir)) if (f !== 'game') rmSync(join(dir, f), { recursive: true, force: true });
        if (!existsSync(join(dir, 'game'))) linkSync(file, join(dir, 'game'));
        return { dir, free: () => rmSync(lock, { force: true }) };
    }
}

/* ---- runs ---- */

/** Where a run leaves its files. */
export const runDir = (name: string): string => join(WORK, 'runs', name);
/** Raw pictures of earlier looks, 7 MB a place: a lab somebody works in for hours had a gigabyte of them. The sheets lie beside them and stay. */
let swept = false;
function sweep(): void {
    if (swept) return;
    swept = true;
    for (const f of existsSync(join(WORK, 'runs')) ? readdirSync(join(WORK, 'runs')) : []) {
        const dir = join(WORK, 'runs', f), at = statSync(dir, { throwIfNoEntry: false });
        if (at && Date.now() - at.mtimeMs > 3600e3) rmSync(dir, { recursive: true, force: true });
    }
}
/** SOE_LAB_GATE=2: so many games at once on this machine, whoever starts them. One game draws on four cores: three reviewers with one worker each were a load of 16. A slot is a folder with its owner's pid. */
const GATE = Number(process.env.SOE_LAB_GATE ?? 0), SLOTS = join(REPO, 'out/locks/games');
async function slot(): Promise<() => void> {
    if (!(GATE > 0)) return () => {};
    mkdirSync(SLOTS, { recursive: true });
    for (;;) {
        for (let k = 0; k < GATE; k++) {
            const mine = join(SLOTS, `${k}`), owner = join(mine, 'pid');
            try { mkdirSync(mine); writeFileSync(owner, `${process.pid}`); return () => rmSync(mine, { recursive: true, force: true }); } catch { /* somebody has it */ }
            const at = statSync(mine, { throwIfNoEntry: false }); if (!at || Date.now() - at.mtimeMs < 2000) continue;       // just taken: its pid may not be written yet
            let alive = false; try { process.kill(Number(readFileSync(owner, 'utf8')), 0); alive = true; } catch { /* died, or left this moment */ }
            if (!alive) rmSync(mine, { recursive: true, force: true });
        }
        await new Promise(done => setTimeout(done, 60 + Math.random() * 60));
    }
}
export async function run(job: Run): Promise<string> {
    sweep();
    const kept = runDir(job.name), rom = job.rom ?? defaultRom();
    rmSync(kept, { recursive: true, force: true });
    if (!rom) throw new Error('no ROM: rom.cfg or SNESRECOMP_ROM');
    if (job.state && !existsSync(job.state)) throw new Error(`no state ${basename(job.state)}: run \`lab.mts go ${basename(job.state, '.sav')}\` first`);
    const leave = await slot(), place = takePlace(), dir = place.dir;
    try { await inPlace(job, dir, rom); } finally {
        leave();
        mkdirSync(kept, { recursive: true });
        for (const f of readdirSync(dir)) if (f !== 'game') renameSync(join(dir, f), join(kept, f));
        place.free();
    }
    return kept;
}

/** What moves over a map and hides it. Naming any weather brings all of it back: the owner's wish of 2026-12-26 (docs/3d/owner-rules.md). */
const QUIET: Record<string, string> = process.env.SOE_MAPS3D_WEATHER ? {} : { SOE_MAPS3D_WEATHER: 'off', SOE_MAPS3D_THUNDER: 'off', SOE_MAPS3D_SANDSTORM: 'off',
    ...Object.fromEntries(['CLOUDS', 'RAIN', 'SNOW', 'FOG', 'SWAMP', 'BOG', 'GODRAYS', 'FIREFLIES', 'ANTS', 'INSECTS', 'MACHINES', 'SAND', 'SMOKE'].map(n => [`SOE_MAPS3D_${n}`, '0'])) };

async function inPlace(job: Run, dir: string, rom: string): Promise<void> {
    for (const d of ['saves', 'dump', 'shot', 'mods/preloaded']) mkdirSync(join(dir, d), { recursive: true });
    symlinkSync(join(BUILD, 'assets'), join(dir, 'assets'));
    // No state.toml: only what the environment switches on.
    // A changed ROM is refused as long as there is a list of mods; one that cannot be read means: no mods.
    if (job.rom) { mkdirSync(join(dir, 'mods/preloaded/packages/none/1.0.0'), { recursive: true }); writeFileSync(join(dir, 'mods/preloaded/packages/none/1.0.0/manifest.toml'), 'none'); writeFileSync(join(dir, 'mods/preloaded/state.toml'), 'none'); }
    else clone(join(BUILD, 'mods/preloaded/packages'), join(dir, 'mods/preloaded/packages'));
    writeFileSync(join(dir, 'config.ini'), readFileSync(join(BUILD, 'config.ini'), 'utf8').replace(/^Autosave.*$/m, 'Autosave = 0'));
    if (existsSync(join(BUILD, 'keybinds.ini'))) copyFileSync(join(BUILD, 'keybinds.ini'), join(dir, 'keybinds.ini'));
    if (job.state) copyFileSync(job.state, join(dir, 'saves/save0.sav'));
    writeFileSync(join(dir, 'script.txt'), job.script);
    const env = { ...(job.rom ? {} : { SOE_GOD_MODE: '1', SOE_MAPS3D: '1' }), ...QUIET, SOE_MAPS3D_DEBUG: '1', SOE_MAPS3D_VIEW: 'game', SOE_MAPS3D_LOG: '1', ...process.env, SDL_VIDEODRIVER: 'dummy', SDL_VIDEO_DRIVER: 'dummy',
        SDL_AUDIODRIVER: 'dummy', SDL_AUDIO_DRIVER: 'dummy', SNESRECOMP_DUMP_DIR: join(dir, 'dump'), SOE_MAPS3D_SHOT: join(dir, 'shot'), SOE_MAPS3D_SHOT_FRAMES: String(job.frame ?? 0), ...job.env };
    const child = spawn('./game', ['--no-launcher', '--script', 'script.txt', rom], { cwd: dir, env, stdio: ['ignore', 'pipe', 'pipe'], timeout: job.timeout ?? 100000 });
    let log = '';
    child.stdout.on('data', d => log += d), child.stderr.on('data', d => log += d);
    const code = await new Promise(done => child.on('close', done));
    writeFileSync(join(dir, 'run.log'), log);
    // The game can crash and still leave with 0.
    if (code !== 0 || /\[brk\]/.test(log)) throw new Error(`${job.name}: ${code !== 0 ? `exit ${code}` : 'the game crashed (BRK)'}, see ${join(WORK, 'runs', job.name, 'run.log')}`);
}

/** At most four at a time; one that fails is named and does not stop the others. */
export async function each<T>(list: T[], work: (item: T) => Promise<void>): Promise<void> {
    const todo = [...list];
    await Promise.all(Array.from({ length: Math.min(JOBS, todo.length) }, async () => { for (let i = todo.shift(); i !== undefined; i = todo.shift()) await work(i).catch(e => { console.error((e as Error).message); process.exitCode = 1; }); }));
}

/** Pictures of one size side by side; the title line is the caller's: the names in reading order. */
function sheet(file: string, pics: { width: number; data: Buffer }[], cols: number): void {
    const w = Math.max(...pics.map(p => p.width)) + 6, h = Math.max(...pics.map(p => p.data.length / 4 / p.width)) + 6, wide = Math.min(cols, pics.length) * w;
    const out = Buffer.alloc(wide * h * Math.ceil(pics.length / cols) * 4, 90);
    pics.forEach((p, n) => { for (let y = 0; y < p.data.length / 4 / p.width; y++) p.data.copy(out, ((Math.floor(n / cols) * h + y) * wide + n % cols * w) * 4, y * p.width * 4, (y + 1) * p.width * 4); });
    writeFileSync(file, png(out, wide));
}

async function go(rooms: string[], from: string | undefined, frames: number, only?: number): Promise<void> {
    if (!from) throw new Error('--from <everscript>: its door graph says which script leads into a room');
    const graph = join(resolve(from), 'out/door-graph.json');
    if (!existsSync(graph)) throw new Error(`${graph} is missing: npm run door:graph there`);
    const edges = (JSON.parse(readFileSync(graph, 'utf8')) as { edges: { targetMap: number; sourceMap: number; changeMapAt: number; scriptEntry: number }[] }).edges;
    mkdirSync(STATES, { recursive: true });
    // Any room where the Boy can walk does as a start; 08 has been the one.
    const start = ['08', ...readdirSync(STATES).map(f => basename(f, '.sav'))].map(r => join(STATES, `${r}.sav`)).find(existsSync);
    if (!start) throw new Error(`no state to start from: put one of a walkable room into ${STATES}/08.sav (docs/headless-exploration.md)`);
    const wram = readFileSync(join(await run({ name: 'go-start', state: start, script: 'loadstate 0\nturbo on\nwait 60\ndump z\nquit\n' }), 'dump/z.wram.bin'));
    await each(rooms.map(r => place(r).room), async room => {
        const id = parseInt(room, 16), doors = edges.filter(e => e.targetMap === id && e.changeMapAt);
        for (const door of only === undefined ? doors.slice(0, 4) : doors.slice(only, only + 1)) {
            const dir = await run({ name: `go-${room}`, state: start, script: doorScript(wram, only === undefined ? door.changeMapAt : door.scriptEntry, frames) }), now = readFileSync(join(dir, 'dump/z.wram.bin'));
            const there = now[0xADB];
            if (there !== id) { console.log(`${room}: the door at ${door.changeMapAt.toString(16)} led to ${there.toString(16)}`); continue; }
            copyFileSync(join(dir, 'saves/save1.sav'), join(STATES, `${room}.sav`));
            console.log(`${room}: from ${door.sourceMap.toString(16)}, the Boy at ${now.readUInt16LE(0x4EA3)},${now.readUInt16LE(0x4EA5)}`);
            return;
        }
        console.log(`${room}: ${doors.length ? 'none of its doors led there' : 'no door leads there'}`), process.exitCode = 1;
    });
}

/** A copy of the ROM in which a room's enter script only fades in (call_id $36), with a teleport into the room right behind it. */
export function emptyRoomRom(rom: Uint8Array, room: number, x: number, y: number): { rom: Buffer; teleport: number } {
    const out = Buffer.from(rom), head = out.length % 0x8000, at = (r: number): number => head + 0x12801B + 5 * r;
    if (!out.readUIntLE(at(room), 3)) out.copy(out, at(room), at(0), at(0) + 3);      // no script of its own: borrow the title's
    const packed = out.readUIntLE(at(room), 3);
    const enter = 0x928000 + (packed & 0x7FFF) + ((packed & 0xFF8000) << 1);
    Buffer.from([0xA3, 0x36, 0x00, 0x22, x >> 3, y >> 3, room, 0x00, 0x00]).copy(out, head + (enter & 0x3FFFFF));
    return { rom: out, teleport: enter + 3 };
}

async function empty(places: string[], frames: number): Promise<void> {
    const start = join(STATES, '08.sav'), rom = readFileSync(defaultRom() ?? '');
    const wram = readFileSync(join(await run({ name: 'go-start', state: start, script: 'loadstate 0\nturbo on\nwait 60\ndump z\nquit\n' }), 'dump/z.wram.bin'));
    await each(places.map(place), async p => {
        const id = parseInt(p.room, 16), made = emptyRoomRom(rom, id, p.x ?? 128, p.y ?? 128), file = join(LAB, `empty-${p.room}.sfc`);
        writeFileSync(file, made.rom);
        try {
            const dir = await run({ name: `go-${p.room}`, state: start, rom: file, script: doorScript(wram, made.teleport, frames) }), now = readFileSync(join(dir, 'dump/z.wram.bin'));
            if (now[0xADB] !== id) { console.log(`${p.room}: ended in ${now[0xADB].toString(16)}`), process.exitCode = 1; return; }
            copyFileSync(join(dir, 'saves/save1.sav'), join(STATES, `${p.room}.sav`));
            console.log(`${p.room}: empty, the Boy at ${now.readUInt16LE(0x4EA3)},${now.readUInt16LE(0x4EA5)}`);
        } finally { rmSync(file, { force: true }); }
    });
}

/** Where nobody said it: the plane of the place itself. */
const onPlane = (p: ReturnType<typeof place>): ReturnType<typeof place> & { cells?: number[] } => p.x === undefined ? p : { ...p, plane: p.plane ?? planeAt(p.room, p.x, p.y!), cells: cellsAt(p.room, p.x, p.y!) };

/** `--view`, `--collision`, `--decoration`, `--widgets`, `--canopy` as the mod's own switches. */
const shown = (opt: Record<string, string>): Record<string, string> => Object.fromEntries(['view', 'collision', 'decoration', 'widgets', 'canopy'].filter(k => opt[k]).map(k => [`SOE_MAPS3D_${k.toUpperCase()}`, opt[k]]));

async function look(places: string[], opt: Record<string, string>): Promise<void> {
    const at = places.map(place), frame = +(opt.frame ?? 280), pics: { width: number; data: Buffer }[] = [];
    const objects = opt.objects ? toggle(statesOf(opt.objects)) : [];
    await each(at.map((p, n) => ({ p, n })), async ({ p, n }) => {
        const dir = await run({ name: `look-${p.name}`, state: join(STATES, `${p.room}.sav`), frame, script: opt.script ? readFileSync(opt.script, 'utf8') : standScript(onPlane(p), frame, true, objects), env: shown(opt) });
        const shot = readdirSync(join(dir, 'shot')).find(f => f.startsWith(`${frame}-window-`));
        if (!shot) throw new Error(`${p.name}: the mod drew nothing at frame ${frame}, see ${join(dir, 'run.log')}`);
        pics[n] = { width: +shot.match(/-(\d+)\.bgrx/)![1], data: readFileSync(join(dir, 'shot', shot)) };
        console.log(`${p.name}: ${readFileSync(join(dir, 'run.log'), 'utf8').match(/[\d.]+ ms a frame, worst [\d.]+/g)?.at(-1) ?? 'no time'}`);
    });
    // The skeleton view says what is wrong with the net: docs/renderer/bones.md.
    for (const p of opt.view === 'bones' ? at : []) {
        const log = readFileSync(join(WORK, 'runs', `look-${p.name}`, 'run.log'), 'utf8'), last = (what: RegExp): string | undefined => log.match(what)?.at(-1);
        console.log([last(/room \$.. faults: .*/g) ?? `${p.name}: no faults measured`, last(/room \$.. walls: .*/g)].filter(Boolean).join('\n'));
    }
    const file = join(WORK, `${opt.out ?? 'look'}.png`), seen = at.filter((_, n) => pics[n]);
    if (!seen.length) return;
    sheet(file, pics.filter(Boolean), +(opt.cols ?? 3));
    console.log(`${file}: ${seen.map(p => p.name).join('  ')}`);
}

async function flat(places: string[]): Promise<void> {
    const off = { SOE_MAPS3D_DEPTH: '2d', SOE_MAPS3D_LIGHT: 'off', SOE_MAPS3D_WATER: '0', SOE_MAPS3D_SMOKE: '0', SOE_MAPS3D_SCALE: '1' };
    const at = places.map(place), pic = (n: string): Buffer => readFileSync(join(WORK, 'runs', n, 'dump/z.fb.bgrx'));
    await each(at.flatMap(p => [0, 1].map(m => ({ p, m }))), async ({ p, m }) => {
        await run({ name: `flat${m}-${p.name}`, state: join(STATES, `${p.room}.sav`), script: standScript(onPlane(p), 280, false), env: { ...off, SOE_MAPS3D: String(m) } });
    });
    for (const p of at) {
        if (![0, 1].every(m => existsSync(join(WORK, 'runs', `flat${m}-${p.name}`, 'dump/z.fb.bgrx')))) continue;
        const a = pic(`flat0-${p.name}`), b = pic(`flat1-${p.name}`);
        let n = 0, x0 = 256, y0 = 256, x1 = 0, y1 = 0;
        for (let i = 0; i < a.length; i += 4) if ([0, 1, 2].some(k => Math.abs(a[i + k] - b[i + k]) > 2)) { const x = i / 4 % 256, y = Math.floor(i / 1024); n++, x0 = Math.min(x0, x), x1 = Math.max(x1, x), y0 = Math.min(y0, y), y1 = Math.max(y1, y); }
        console.log(`${p.name}: ${(n * 400 / a.length).toFixed(2)} %${n ? ` between ${x0},${y0} and ${x1},${y1}` : ''}`);
    }
}

async function sync(): Promise<void> {
    const all = { SOE_WIDESCREEN: '1', SNESRECOMP_WS_EXTRA: '96', SOE_HUD: '1', SOE_HUD_POSITION: 'top', SOE_HUD_LAYOUT: 'edges', SOE_DEBUG_OVERLAY: '1', SOE_MAPS3D: '1', SOE_MAPS3D_SCALE: '1' };
    const jobs = ['01-no-inputs-1-loop', '02-new-game-to-flowers'].flatMap(r => [{ r, env: {}, how: 'plain' }, { r, env: all, how: 'widescreen and 3D' }]);
    await each(jobs, async ({ r, env, how }) => {
        const child = spawn('bash', [join(REPO, 'tests/replay_recorded.sh'), EXE, defaultRom() ?? '', r], { env: { ...process.env, ...env }, stdio: ['ignore', 'pipe', 'pipe'] });
        let log = '';
        child.stdout.on('data', d => log += d), child.stderr.on('data', d => log += d);
        const code = await new Promise(done => child.on('close', done));
        console.log(`${r}, ${how}: exit ${code}${code ? `\n${log.slice(-600)}` : ''}`);
        if (code) process.exitCode = 1;
    });
}

/** The owner's copy: beside whatever build/ holds, swapped in one step so that a running game keeps its own file. */
function play(): void {
    const to = join(REPO, 'build', `${GAME}-3d`), next = join(REPO, 'build', '.new-3d'), packs = 'mods/preloaded/packages';
    copyFileSync(EXE, next, constants.COPYFILE_FICLONE);
    renameSync(next, to);
    clone(join(BUILD, packs), join(REPO, 'build', packs));
    console.log(to);
}

async function main(argv: string[]): Promise<void> {
    const names: string[] = [], opt: Record<string, string> = {};
    for (let i = 1; i < argv.length; i++) if (argv[i].startsWith('--')) opt[argv[i].slice(2)] = argv[++i]; else names.push(argv[i]);
    if (OWN && (argv[0] === 'build' || argv[0] === 'play')) throw new Error(`${argv[0]}: not in the lab ${OWN}, only in the common one (unset SOE_LAB)`);
    if (argv[0] === 'look' || argv[0] === 'empty') heed(names);
    if (argv[0] === 'build') build();
    else if (argv[0] === 'freeze' && OWN) freeze();
    else if (argv[0] === 'go' && names.length) await go(names, opt.from ?? process.env.EVERSCRIPT, +(opt.wait ?? 700), opt.door === undefined ? undefined : +opt.door);
    else if (argv[0] === 'empty' && names.length) await empty(names, +(opt.wait ?? 700));
    else if (argv[0] === 'look' && names.length) await look(names, opt);
    else if (argv[0] === 'flat' && names.length) await flat(names);
    else if (argv[0] === 'sync') await sync();
    else if (argv[0] === 'play') play();
    else console.log(readFileSync(import.meta.filename, 'utf8').split('\n').filter(l => l.startsWith('//')).map(l => l.slice(3)).join('\n'));
}

if (process.argv[1] && resolve(process.argv[1]) === import.meta.filename) await main(process.argv.slice(2)).catch(e => { console.error((e as Error).message); process.exitCode = 1; });
