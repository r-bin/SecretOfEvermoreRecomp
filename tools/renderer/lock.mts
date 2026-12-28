// Who works on which map, so that two agents do not search and repair the same one unawares. The rule: docs/3d/locks.md.
// One file per map, out/locks/<room>.lock of the main checkout: never in git, and the same for every worktree.
// A map belongs to a job, not to an agent. Whoever knows the job's name joins it: any number look, one repairs. Other jobs stay out until it is freed or runs out.
//   node tools/renderer/lock.mts                                                        # who has what
//   node tools/renderer/lock.mts take 5c --job cliffs --as fixer --fix --why "the rims" # the map is ours, and I am the one who changes it
//   node tools/renderer/lock.mts take 5c --job cliffs --as reviewer-2                   # joins: looks, changes nothing
//   node tools/renderer/lock.mts take 1d 0a 1e --first --job cliffs --as fixer --fix    # the first of them that is free
//   node tools/renderer/lock.mts free 5c --job cliffs --as fixer                        # I am done with it; no room: with all of mine; --all: the whole job is
// SOE_JOB and SOE_AS stand for --job and --as; lab.mts look, tour.mts and review.mts then renew the lock by themselves, and warn at the map of another job.
import { execFileSync } from 'node:child_process';
import { existsSync, mkdirSync, readFileSync, readdirSync, renameSync, rmSync, statSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { REPO } from '../compare/paths.mts';

export type Holder = { as: string; fix: boolean; since: string; until: string; hours: number; tree: string };
export type Lock = { room: string; job: string; why: string; holders: Holder[] };
export type Me = { job: string; as: string; fix?: boolean; why?: string; hours?: number };
const HOURS = 2, LAST = 0x7e;

/** The folder every worktree shares: beside the .git they have in common. */
export function lockDir(): string {
    if (process.env.SOE_LOCKS) return process.env.SOE_LOCKS;
    try { return join(dirname(execFileSync('git', ['rev-parse', '--path-format=absolute', '--git-common-dir'], { cwd: REPO, encoding: 'utf8', stdio: ['ignore', 'pipe', 'ignore'] }).trim()), 'out/locks'); }
    catch { return join(REPO, 'out/locks'); }
}

/** `0x5C`, `5c` and `5c@120,80` are the same map; null for what is none. */
export function roomOf(name: string): string | null {
    const m = /^(?:0x)?([0-9a-f]{1,2})(?:@.*)?$/i.exec(name);
    return m && parseInt(m[1], 16) <= LAST ? m[1].toLowerCase().padStart(2, '0') : null;
}

/** One at a time through `fn`: making a folder either works or it does not. One left by somebody who died is taken away after ten seconds. */
function alone<T>(dir: string, fn: () => T): T {
    const busy = join(dir, '.busy');
    mkdirSync(dir, { recursive: true });
    for (;;) {
        try { mkdirSync(busy); break; } catch (e) { if ((e as NodeJS.ErrnoException).code !== 'EEXIST') throw e; }
        try { if (Date.now() - statSync(busy).mtimeMs > 10_000) rmSync(busy, { recursive: true, force: true }); } catch { /* just freed */ }
        Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, 10);
    }
    try { return fn(); } finally { rmSync(busy, { recursive: true, force: true }); }
}

/** The lock of a map with those whose time has not run out; null when nobody has it. */
export function lockOf(dir: string, room: string, now = Date.now()): Lock | null {
    const file = join(dir, `${room}.lock`);
    let l: Lock;
    try { l = JSON.parse(readFileSync(file, 'utf8')) as Lock; } catch { return null; }
    const holders = l.holders.filter(h => Date.parse(h.until) > now);
    return holders.length ? { ...l, holders } : null;
}
export const locks = (dir: string, now = Date.now()): Lock[] =>
    existsSync(dir) ? readdirSync(dir).filter(f => f.endsWith('.lock')).sort().map(f => lockOf(dir, f.slice(0, -5), now)).filter((l): l is Lock => !!l) : [];

function put(dir: string, room: string, l: Lock | null): void {
    const file = join(dir, `${room}.lock`);
    if (!l || !l.holders.length) return rmSync(file, { force: true });
    writeFileSync(`${file}.new`, JSON.stringify(l, null, 2) + '\n');
    renameSync(`${file}.new`, file);
}

const clock = (iso: string): string => new Date(iso).toTimeString().slice(0, 5);
export const told = (l: Lock): string => `0x${l.room} job ${l.job}${l.why ? ` (${l.why})` : ''}: ${l.holders.map(h => `${h.as} ${h.fix ? 'repairs' : 'looks'} until ${clock(h.until)}`).join(', ')}`;

/** Why `me` cannot have the map, or null. */
function against(l: Lock | null, me: Me): string | null {
    if (!l) return null;
    if (l.job !== me.job) return `taken: ${told(l)}`;
    const other = me.fix && l.holders.find(h => h.fix && h.as !== me.as);
    return other ? `${other.as} already repairs 0x${l.room} in this job; one map has one fixer` : null;
}

/** Takes all of the maps or none, with `first` the first free one. Taking again renews, and changes looking into repairing or back. */
export function take(dir: string, rooms: string[], me: Me, first = false, now = Date.now()): { taken: Lock[]; no: string[] } {
    return alone(dir, () => {
        const no = rooms.map(r => against(lockOf(dir, r, now), me)), free = rooms.filter((_, i) => !no[i]), get = first ? free.slice(0, 1) : no.some(Boolean) ? [] : free, hours = me.hours ?? HOURS;
        const taken = get.map(room => {
            const l = lockOf(dir, room, now) ?? { room, job: me.job, why: '', holders: [] }, was = l.holders.find(h => h.as === me.as);
            const mine: Holder = { as: me.as, fix: !!me.fix, since: was?.since ?? new Date(now).toISOString(), until: new Date(now + hours * 3600_000).toISOString(), hours, tree: REPO };
            const next = { ...l, why: me.why ?? l.why, holders: [...l.holders.filter(h => h !== was), mine] };
            put(dir, room, next);
            return next;
        });
        return { taken, no: no.filter((s): s is string => !!s) };
    });
}

/** Gives maps back: one's own part, or with `all` the whole job's. Never another job's. */
export function free(dir: string, rooms: string[], me: Me, all = false, now = Date.now()): string[] {
    return alone(dir, () => (rooms.length ? rooms.map(r => lockOf(dir, r, now)).filter((l): l is Lock => !!l) : locks(dir, now)).filter(l => l.job === me.job && (all || l.holders.some(h => h.as === me.as))).map(l => {
        put(dir, l.room, all ? null : { ...l, holders: l.holders.filter(h => h.as !== me.as) });
        return l.room;
    }));
}

/** For the tools that look at a map: renews one's own lock, and says so when the map is another job's. It never stops anybody: a shared rule has to be looked at in other maps too. */
export function heed(names: string[], dir = lockDir(), env: NodeJS.ProcessEnv = process.env, now = Date.now()): string[] {
    const out: string[] = [];
    for (const room of new Set(names.map(roomOf).filter((r): r is string => !!r))) {
        const l = lockOf(dir, room, now), mine = l && l.job === env.SOE_JOB ? l.holders.find(h => h.as === env.SOE_AS) : undefined;
        if (l && l.job !== env.SOE_JOB) out.push(`${told(l)}. Look if you must, do not work on it: docs/3d/locks.md`);
        else if (mine) take(dir, [room], { job: l!.job, as: mine.as, fix: mine.fix, hours: mine.hours }, false, now);
    }
    for (const line of out) console.error(line);
    return out;
}

function main(argv: string[]): void {
    const opt: Record<string, string> = {}, names: string[] = [], dir = lockDir();
    for (let i = 0; i < argv.length; i++) if (!argv[i].startsWith('--')) names.push(argv[i]); else opt[argv[i].slice(2)] = ['fix', 'first', 'all'].includes(argv[i].slice(2)) ? 'yes' : argv[++i] ?? '';
    const verb = names.shift(), rooms = names.map(n => { const r = roomOf(n); if (!r) throw new Error(`${n} is no map: 00 to ${LAST.toString(16)}`); return r; });
    if (!verb) { const all = locks(dir); console.log(all.length ? all.map(told).join('\n') : 'no map is taken'); return; }
    const me: Me = { job: opt.job ?? process.env.SOE_JOB ?? '', as: opt.as ?? process.env.SOE_AS ?? '', fix: !!opt.fix, why: opt.why, hours: opt.hours ? +opt.hours : undefined };
    if (!me.job || !me.as && !(verb === 'free' && opt.all)) throw new Error('say --job <the work> and --as <a name nobody else in it has>');
    if (me.hours !== undefined && !(me.hours > 0 && me.hours <= 12)) throw new Error('--hours: up to 12');
    if (verb === 'take' && rooms.length) {
        const { taken, no } = take(dir, rooms, me, !!opt.first);
        for (const l of taken) { const h = l.holders.at(-1)!; console.log(`${told(l)}${Date.now() - Date.parse(h.since) > 1000 ? `; yours since ${clock(h.since)}, renewed. Was that not you? Then take another name` : ''}`); }
        if (!taken.length) { for (const s of no) console.error(s); process.exitCode = 1; }
    } else if (verb === 'free') console.log(`freed: ${free(dir, rooms, me, !!opt.all).join(' ') || 'nothing, none of these was yours'}`);
    else throw new Error('lock.mts | lock.mts take <room ...> | lock.mts free [room ...], see the head of the file');
}

if (process.argv[1] === import.meta.filename) try { main(process.argv.slice(2)); } catch (e) { console.error((e as Error).message); process.exitCode = 1; }
