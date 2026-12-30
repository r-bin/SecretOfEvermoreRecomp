// Random walks, no window: does the game survive them? The recorded replays play the same input at the same clock every time; a fault that needs a
// slice to end at one certain instruction shows only when the input varies (docs/bugs-and-todos.md, "The desert froze"). A walk is repeatable: the
// same state, seed and number of frames give the same run.
//
//   node tools/compare/probes/soak.mts <game executable> <rom> <save state> [--seeds 1,2,3] [--frames 6000] [--mods <state.toml>] [--jobs 2]
//        --mods: a mod selection to play with (default: none). The state is a file of the game, such as saves/save0.sav.
//   6,000 frames take about 30 s a walk. Environment variables pass through: SOE_HLE_LOG=1 names every bound routine, SNESRECOMP_TRAP_ANCESTOR=<name>
//   shows the compiled frames at a return that skips some.
import { spawn } from 'node:child_process';
import { constants, copyFileSync, cpSync, existsSync, linkSync, mkdirSync, mkdtempSync, readFileSync, rmSync, symlinkSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join, resolve } from 'node:path';

const names: string[] = [], opt: Record<string, string> = {};
for (let i = 2; i < process.argv.length; i++) if (process.argv[i].startsWith('--')) opt[process.argv[i].slice(2)] = process.argv[++i]; else names.push(resolve(process.argv[i]));
const [exe, rom, state] = names;
if (!state) { console.error('usage: soak.mts <game executable> <rom> <save state> [--seeds 1,2] [--frames 6000] [--mods <state.toml>] [--jobs 2]'); process.exit(2); }
const frames = +(opt.frames ?? 6000), home = dirname(exe), KEYS = ['up', 'down', 'left', 'right', 'b'];

function script(seed: number): string {
    let r = Math.imul(seed, 2654435761) >>> 0;
    const next = (n: number): number => (r = (Math.imul(r, 1664525) + 1013904223) >>> 0, Math.floor(r / 4294967296 * n));
    const lines = ['loadstate 0', 'turbo on', 'wait 30'];
    for (let n = 0; n < frames;) { const key = KEYS[next(5)], held = key === 'b' ? 3 : 10 + next(60); lines.push(`press ${key} ${held}`, `wait ${1 + next(20)}`); n += held + 10; }
    return [...lines, 'quit', ''].join('\n');
}

async function walk(seed: number): Promise<boolean> {
    const dir = mkdtempSync(join(tmpdir(), 'soe-soak-'));
    for (const d of ['saves', 'mods/preloaded']) mkdirSync(join(dir, d), { recursive: true });
    if (existsSync(join(home, 'assets'))) symlinkSync(join(home, 'assets'), join(dir, 'assets'));
    if (opt.mods) {
        cpSync(join(home, 'mods/preloaded/packages'), join(dir, 'mods/preloaded/packages'), { recursive: true, mode: constants.COPYFILE_FICLONE });
        copyFileSync(opt.mods, join(dir, 'mods/preloaded/state.toml'));
    }
    if (existsSync(join(home, 'config.ini'))) writeFileSync(join(dir, 'config.ini'), readFileSync(join(home, 'config.ini'), 'utf8').replace(/^Autosave.*$/m, 'Autosave = 0'));
    copyFileSync(state, join(dir, 'saves/save0.sav'));
    try { linkSync(exe, join(dir, 'game')); } catch { copyFileSync(exe, join(dir, 'game'), constants.COPYFILE_FICLONE); }
    writeFileSync(join(dir, 'script.txt'), script(seed));
    const child = spawn('./game', ['--no-launcher', '--script', 'script.txt', rom], { cwd: dir, timeout: 20 * frames + 30000, stdio: ['ignore', 'pipe', 'pipe'],
        env: { ...process.env, SDL_VIDEODRIVER: 'dummy', SDL_VIDEO_DRIVER: 'dummy', SDL_AUDIODRIVER: 'dummy', SDL_AUDIO_DRIVER: 'dummy' } });
    let log = '';
    child.stdout.on('data', d => log += d), child.stderr.on('data', d => log += d);
    const code = await new Promise(done => child.on('close', done));
    const bad = log.split('\n').filter(l => /NLR exit|\[brk\]|soe_bindings:|ran away|CRASH/.test(l)), well = code === 0 && !bad.length;
    if (!well) writeFileSync(join(dir, 'run.log'), log); else rmSync(dir, { recursive: true, force: true });
    console.log(`seed ${seed}: ${well ? 'well' : `exit ${code}, ${bad[0]?.slice(0, 200) ?? 'no message'}\n  ${join(dir, 'run.log')}`}`);
    return well;
}

const todo = (opt.seeds ?? '1,2,3').split(',').map(Number);
await Promise.all(Array.from({ length: Math.min(4, +(opt.jobs ?? 2)) }, async () => { for (let s = todo.shift(); s !== undefined; s = todo.shift()) if (!await walk(s)) process.exitCode = 1; }));
