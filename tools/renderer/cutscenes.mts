// Every scene in which the game's own scripts take the camera: found by reading the scripts of your ROM, started with the flags it asks for, recorded by scenes.mts.
// The list in words, and what came of it: docs/3d/cutscenes.md. Everything lands in out/renderer/scenes/ (ignored: saved states hold the game's memory).
//
//   node tools/renderer/cutscenes.mts find --from <everscript>       # reads all scripts, writes cutscenes.json: room, what starts it, flags, the places the camera goes to. Seconds
//   node tools/renderer/cutscenes.mts make [scene|room ...]          # a saved state of each, just before it, how long it is and which of its camera moves come.
//        Without a name only what is new, or never came; all of them take five minutes
//   node tools/renderer/cutscenes.mts list                           # the list; `list <record> --md`: the table of the page, with what that record says about each camera
//   then: node tools/renderer/scenes.mts record <scene ...>, `look` and the rest as for the two recorded replays
//
//   A scene's name: the room, how it starts (enter, step, press, event), and a number.
//   A scene that starts with an event (a boss dies, somebody is spoken to) is started by its script, with the one it belongs to as its owner.
import { copyFileSync, existsSync, mkdirSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { join, resolve } from 'node:path';
import { REPO, defaultRom } from '../compare/paths.mts';
import { STATES as ROOMS, each, putThere, run } from './lab.mts';

const HOME = join(REPO, 'out/renderer/scenes'), STATES = join(HOME, 'states'), LIST = join(HOME, 'cutscenes.json');
/** `set`: bytes the scene asks for, `[address, mask, value]` with the bits that matter; `or`: other answers that lead there too, where the first one does not. `doors`: the scripts that lead into the room, from other rooms first. `at`: where the Boy stands, room pixels. */
type Asks = [number, number, number][];
export type Cutscene = {
    id: string; room: number; kind: 'enter' | 'step' | 'press' | 'event'; script: number; doors: number[]; set: Asks; or: Asks[]; at?: [number, number]; hook?: number; mask?: number;
    pans: { at: number; x: number | null; y: number | null }[]; other: string[]; end: number; came?: number[];
};
export const cutscenes = (): Cutscene[] => existsSync(LIST) ? JSON.parse(readFileSync(LIST, 'utf8')) : [];

/* ---- what a condition asks for, pure: tests/rooms-3d.test.mts ---- */

export type Node = { op: string; a?: Node; b?: Node; addr?: number; mask?: number; width?: 1 | 2; n?: number; text?: string };
const TEMP = 0x2834, stateFile = (id: string): string => join(STATES, `${id}-0.sav`);
/** The decoder's spelling of a condition as a tree. What is not memory or a number stays a name. */
export function parseCondition(text: string): Node {
    const t = [...text.matchAll(/&&|\|\||==|!=|<=|>=|<(?=0x)|[()<>!&|,\[\]+*-]|0x[0-9a-f]+|\d+|[A-Za-z_]\w*/g)].map(m => m[0]);
    let i = 0;
    const eat = (s: string): boolean => t[i] === s ? (i++, true) : false, num = (s: string): number => Number(s);
    const atom = (): Node => {
        if (eat('!')) return { op: '!', a: atom() };
        if (eat('-')) return { op: 'n', n: -num(t[i++]) };
        if (t[i] === '(' && t[i + 1] === 'Byte') { i += 3; const a = atom(); return { ...a, width: 1 }; }
        if (eat('(')) { const a = level(0); eat(')'); return a; }
        if (eat('signed')) return atom();
        if (t[i] === '<' && /^0x/.test(t[i + 1] ?? '')) { i++; const addr = num(t[i++]); if (eat(',')) { const mask = num(t[i++]); eat('>'); return { op: 'flag', addr, mask }; } eat('>'); return { op: 'mem', addr, width: 2 }; }
        if (/^(0x|\d)/.test(t[i] ?? '')) return { op: 'n', n: num(t[i++]) };
        const name = t[i++] ?? '';
        if (name === 'temp' && eat('[')) { const n = num(t[i++]); eat(']'); return { op: 'mem', addr: TEMP + n, width: 2, text: 'temp' }; }
        if (name === 'temp_flag' && eat('[')) { const n = num(t[i++]); eat(','); const mask = num(t[i++]); eat(']'); return { op: 'flag', addr: TEMP + n, mask, text: 'temp' }; }
        let deep = 0, said = name;
        while (i < t.length && (deep || t[i] === '(' || t[i] === '[')) { if ('(['.includes(t[i])) deep++; if (')]'.includes(t[i])) deep--; said += t[i++]; }
        return { op: 'name', text: said };
    };
    const ORDER = [['||'], ['&&'], ['|', '&'], ['==', '!=', '<', '>', '<=', '>='], ['+', '-', '*']];
    function level(k: number): Node {
        if (k === ORDER.length) return atom();
        let a = level(k + 1);
        while (ORDER[k].includes(t[i])) { const op = t[i++]; a = { op, a, b: level(k + 1) }; }
        return a;
    }
    return level(0);
}

export type Wish = { set: Map<number, { mask: number; value: number }>; other: string[] };
const clash = (w: Wish, addr: number, mask: number, value: number): boolean => { const was = w.set.get(addr); return !!was && ((was.value ^ value) & was.mask & mask) !== 0; };
const put = (w: Wish, addr: number, mask: number, value: number): boolean => {
    if (clash(w, addr, mask, value)) return false;
    const was = w.set.get(addr) ?? { mask: 0, value: 0 };
    w.set.set(addr, { mask: was.mask | mask, value: was.value & ~mask | value & mask });
    return true;
};
const flip: Record<string, string> = { '==': '!=', '!=': '==', '<': '>=', '>': '<=', '<=': '>', '>=': '<' };
/** Makes the condition true (or false) with as little memory as it takes. False: nothing in memory decides it, or something before it already said otherwise. */
export function wish(w: Wish, c: Node, yes: boolean, temps: boolean): boolean {
    if (c.text === 'temp' && !temps) return false;
    switch (c.op) {
        case '!': return wish(w, c.a!, !yes, temps);
        case 'flag': return put(w, c.addr!, c.mask!, yes ? c.mask! : 0);
        case 'mem': return yes ? put(w, c.addr!, 0xFF, 1) : put(w, c.addr!, 0xFF, 0) && (c.width === 1 || put(w, c.addr! + 1, 0xFF, 0));
        case '&&': case '||': case '|': {
            if ((c.op === '&&') === yes) { const a = wish(w, c.a!, yes, temps), b = wish(w, c.b!, yes, temps); return a && b; }
            return wish(w, c.a!, yes, temps) || wish(w, c.b!, yes, temps);
        }
        case '==': case '!=': case '<': case '>': case '<=': case '>=': {
            const op = yes ? c.op : flip[c.op], [m, n] = [c.a!, c.b!];
            if (m.op !== 'mem' || n.op !== 'n' || (m.text === 'temp' && !temps)) return false;
            const v = op === '==' || op === '<=' || op === '>=' ? n.n! : op === '<' ? n.n! - 1 : n.n! + 1;
            return put(w, m.addr!, 0xFF, v & 255) && (m.width === 1 || put(w, m.addr! + 1, 0xFF, v >> 8 & 255));
        }
    }
    return false;
}

/** What is known of the memory decides it: true, false, or undefined. */
export function known(m: Wish['set'], c: Node): boolean | undefined {
    const byte = (addr: number): number | undefined => { const b = m.get(addr); return b && b.mask === 0xFF ? b.value : undefined; };
    const value = (n: Node): number | undefined => {
        if (n.op === 'n') return n.n;
        if (n.op !== 'mem') return undefined;
        const lo = byte(n.addr!), hi = n.width === 1 ? 0 : byte(n.addr! + 1);
        return lo === undefined || hi === undefined ? undefined : n.width === 1 ? lo : (lo | hi << 8) << 16 >> 16;
    };
    switch (c.op) {
        case '!': { const a = known(m, c.a!); return a === undefined ? a : !a; }
        case 'flag': { const b = m.get(c.addr!); return b && b.mask & c.mask! ? (b.value & c.mask!) !== 0 : undefined; }
        case '&&': { const a = known(m, c.a!), b = known(m, c.b!); return a === false || b === false ? false : a && b ? true : undefined; }
        case '||': case '|': { const a = known(m, c.a!), b = known(m, c.b!); return a || b ? true : a === false && b === false ? false : undefined; }
        case '==': case '!=': case '<': case '>': case '<=': case '>=': {
            const a = value(c.a!), b = value(c.b!);
            return a === undefined || b === undefined ? undefined : c.op === '==' ? a === b : c.op === '!=' ? a !== b : c.op === '<' ? a < b : c.op === '>' ? a > b : c.op === '<=' ? a <= b : a >= b;
        }
        default: { const a = value(c); return a === undefined ? undefined : a !== 0; }
    }
}

/* ---- reading the scripts ---- */

type Ins = { address: number; opcode: number; next: number; target: number | null; flow: string; operands: { value?: number }[] };
type Vm = {
    ScriptRom: new (rom: Uint8Array) => { triggerScript(id: number): number; contains(a: number): boolean };
    decodeAt(rom: unknown, at: number): Ins; callee(i: Ins): number | null; facts(i: Ins): { k: string; area?: string; mask?: number; width?: number; yAddr?: number; addr?: number; xAddr?: number; x?: number; y?: number; value?: number | null }; text(i: Ins): string;
    walk(rom: unknown, from: number[], calls: boolean): { instructions: Map<number, Ins> }; roomCount(rom: unknown): number;
    roomScripts(rom: unknown, room: number): { enter: number | null; originX: number; originY: number; triggers: { kind: 'step' | 'b'; x1: number; y1: number; x2: number; y2: number; script: number }[] };
};
const CAMERA_X = 0x242B;
/** `now`: what the way knows of the memory; `wants`: what must hold before it; `lost`: bits it wrote itself; `other`: questions no memory answers. */
type Way = { pc: number; stack: number[]; now: Wish['set']; wants: Wish['set']; lost: Map<number, number>; other: string[]; cost: number; hook?: { id: number; mask: number; script: number } };

const WAYS = 4, CENTRE = 0x30;      // ways kept to one place; a script writes the middle of the picture and then, within so many bytes, takes half a picture off
/** The maze (`0x22`) moves the camera whenever one walks round a corner; the island map (`0x61`) is flat. */
const NO_SCENE = new Set([0x22]);

function find(from: string): Cutscene[] {
    const V = createRequire(import.meta.url)(join(resolve(from), 'dist/games/evermore/script-vm/index.js')) as Vm, rom = new V.ScriptRom(readFileSync(defaultRom() ?? ''));
    const edges = (JSON.parse(readFileSync(join(resolve(from), 'out/door-graph.json'), 'utf8')) as { edges: { targetMap: number; sourceMap: number; changeMapAt: number }[] }).edges;
    const read = new Map<number, Ins | null>(), at = (a: number): Ins | null => { if (!read.has(a)) { let i: Ins | null = null; try { i = V.decodeAt(rom, a); } catch { /* no script */ } read.set(a, i); } return read.get(a)!; };
    /** Each instruction is read once: its text, its question, what it writes. */
    const memo = <T,>(make: (i: Ins) => T): ((i: Ins) => T) => { const m = new Map<number, T>(); return i => { if (!m.has(i.address)) m.set(i.address, make(i)); return m.get(i.address)!; }; };
    const factsOf = memo(i => V.facts(i)), question = memo(i => { const m = V.text(i).match(/^if(!?) \((.*)\) goto/), text = m?.[2] ?? V.text(i); return { text, node: parseCondition(text), falls: m?.[1] === '!' }; });      // `if!` jumps when it is false
    const pan = (i: Ins): { x: number | null; y: number | null } | null => { const f = factsOf(i); return f.k === 'tilePair' && f.xAddr === CAMERA_X ? { x: f.x!, y: f.y! } : f.k === 'write' && f.addr === CAMERA_X && f.value !== -1 && f.value !== 0xFFFF ? { x: f.value ?? null, y: null } : null; };
    const hookOf = (i: Ins): { id: number; mask: number; script: number } | null => {
        if (i.opcode !== 0x3D && i.opcode !== 0x3F) return null;
        const n = i.operands.filter(o => o.value !== undefined).map(o => o.value!), id = n.at(-1)!;
        try { const script = rom.triggerScript(id); return rom.contains(script) ? { id, mask: i.opcode === 0x3D ? 0x40 : n.at(-2)!, script } : null; } catch { return null; }
    };
    const callee = (i: Ins): number | null => { const c = V.callee(i); return c !== null && rom.contains(c) ? c : null; };
    /** Everything that moves the camera and can come of this script, also through others it starts or hangs on somebody. */
    const reach = new Map<number, Set<number>>();
    const pansFrom = (root: number): Set<number> => {
        if (reach.has(root)) return reach.get(root)!;
        const seen = new Set([root]), todo = [root], out = new Set<number>();
        while (todo.length) for (const i of V.walk(rom, [todo.pop()!], false).instructions.values()) {
            if (pan(i)) out.add(i.address);
            for (const c of [callee(i), hookOf(i)?.script ?? null]) if (c !== null && !seen.has(c)) seen.add(c), todo.push(c);
        }
        reach.set(root, out);
        return out;
    };
    /** The way with the fewest questions to each of them. A question the way has answered before, or answered itself by writing, is none. */
    const ways = (root: number, goals: Set<number>, temps: boolean): Map<number, Way[]> => {
        const out = new Map<number, Way[]>([...goals].map(g => [g, []])), full = new Set<number>(), done = new Set<string>(), rank: Way[][] = [[{ pc: root, stack: [], now: new Map(), wants: new Map(), lost: new Map(), other: [], cost: 0 }]];
        // Only what some question on these ways asks is worth remembering, and only scripts that lead to one of the goals are worth going into.
        const asked = new Set<number>(), ask = (n?: Node): void => { if (!n) return; if (n.addr !== undefined) asked.add(n.addr), asked.add(n.addr + 1); ask(n.a), ask(n.b); }, leads = (c: number | null): boolean => c !== null && [...pansFrom(c)].some(g => goals.has(g));
        for (const seen = new Set([root]), todo = [root]; todo.length;) for (const i of V.walk(rom, [todo.pop()!], false).instructions.values()) {
            if (i.flow === 'branch') ask(question(i).node);
            for (const c of [callee(i), hookOf(i)?.script ?? null]) if (c !== null && !seen.has(c) && leads(c)) seen.add(c), todo.push(c);
        }
        const said = (m: Wish['set']): string => [...m].filter(([a]) => asked.has(a)).map(([a, b]) => `${a}:${b.mask}:${b.value}`).sort().join();
        for (let c = 0; c < rank.length && full.size < goals.size && done.size < 30000; c++) for (let k = 0; k < (rank[c]?.length ?? 0); k++) {
            const w = rank[c][k], key = `${w.pc} ${w.stack.join()} ${w.hook?.id ?? ''} ${said(w.now)}`, i = at(w.pc);
            if (done.has(key) || !i) continue;
            done.add(key);
            const there = out.get(w.pc);
            if (there && there.length < WAYS && !there.some(q => said(q.wants) === said(w.wants))) { there.push(w); if (there.length === WAYS) full.add(w.pc); }
            const f = factsOf(i);
            if ((f.k === 'write' || f.k === 'flag') && f.area !== 'local' && asked.has(f.addr!)) {
                w.now = new Map(w.now), w.lost = new Map(w.lost);
                for (const [addr, mask, v] of f.k === 'flag' ? [[f.addr!, f.mask!, f.value === null ? null : f.value ? f.mask! : 0]] as [number, number, number | null][] : Array.from({ length: f.width! }, (_, n) => [f.addr! + n, 0xFF, f.value === null ? null : f.value! >> 8 * n & 255] as [number, number, number | null])) {
                    const b = w.now.get(addr) ?? { mask: 0, value: 0 };
                    w.lost.set(addr, (w.lost.get(addr) ?? 0) | mask);
                    w.now.set(addr, v === null ? { mask: b.mask & ~mask, value: b.value & ~mask } : { mask: b.mask | mask, value: b.value & ~mask | v });
                }
            }
            const go = (pc: number | null, more: Partial<Way> = {}, cost = 0): void => { if (pc !== null) (rank[c + cost] ??= []).push({ ...w, pc, ...more, cost: c + cost }); };
            const hook = hookOf(i);
            // Between the room's start and the event the room lives on: what the way knew of its scratch memory is over.
            if (hook && leads(hook.script)) go(hook.script, { stack: [], hook, now: new Map([...w.now].filter(([a]) => a < TEMP)), lost: new Map() }, 3);
            if (i.flow === 'branch') {
                const { text, node, falls } = question(i), sure = known(w.now, node);
                for (const yes of sure === undefined ? [true, false] : [sure]) {
                    const pc = yes === falls ? i.next : i.target;
                    if (sure !== undefined) { go(pc); continue; }
                    const now = { set: new Map(w.now), other: [] }, wants = new Map(w.wants);
                    let mine = wish(now, node, yes, true);
                    for (const [addr, b] of now.set) {
                        const more = b.mask & ~(w.now.get(addr)?.mask ?? 0), was = wants.get(addr) ?? { mask: 0, value: 0 };
                        if (!more) continue;
                        if ((w.lost.get(addr) ?? 0) & more || (addr >= TEMP && !temps && !w.hook)) mine = false; else wants.set(addr, { mask: was.mask | more, value: was.value & ~more | b.value & more });
                    }
                    go(pc, { now: now.set, wants, other: mine ? w.other : [...w.other, `${yes ? '' : 'not '}${text}`] }, 1);
                }
            } else if (i.flow === 'call') { if (leads(callee(i)) && w.stack.length < 8) go(callee(i), { stack: [...w.stack, i.next] }); go(i.next); }
            else if (i.flow === 'start') { if (leads(callee(i))) go(callee(i), { stack: [] }); go(i.next); }
            else if (i.flow === 'end') { if (i.opcode === 0 && w.stack.length) go(w.stack.at(-1)!, { stack: w.stack.slice(0, -1) }); }
            else if (i.flow === 'jump') go(i.target);
            else if (i.flow !== 'reset') go(i.next);
        }
        return out;
    };
    const all: Cutscene[] = [];
    for (let room = 0; room < V.roomCount(rom); room++) {
        if (NO_SCENE.has(room)) continue;
        const r = V.roomScripts(rom, room), into = edges.filter(e => e.targetMap === room && e.changeMapAt).sort((a, b) => +(a.sourceMap === room) - +(b.sourceMap === room)), doors = [...new Set(into.map(e => e.changeMapAt))];
        const roots = [...r.enter ? [{ kind: 'enter' as const, script: r.enter, at: undefined }] : [], ...r.triggers.map(t => ({ kind: t.kind === 'step' ? 'step' as const : 'press' as const, script: t.script, at: [(t.x1 + t.x2 - 2 * r.originX) * 8, (t.y1 + t.y2 - 2 * r.originY) * 8] as [number, number] }))];
        const mine: Cutscene[] = [], met = new Set<number>();
        for (const root of roots) {
            if (met.has(root.script)) continue;
            met.add(root.script);
            const goals = pansFrom(root.script);
            if (!goals.size) continue;
            for (const [goal, [w, ...more]] of ways(root.script, goals, root.kind !== 'enter')) {
                if (!w) continue;
                const hook = w.hook && w.hook.script !== root.script ? w.hook : undefined;
                const p = { at: goal, ...pan(at(goal)!)! }, asksOf = (q: Way): Asks => [...q.wants].map(([a, b]) => [a, b.mask, b.value] as [number, number, number]).sort((a, b) => a[0] - b[0]), set = asksOf(w);
                mine.push({ id: '', room, kind: hook ? 'event' : root.kind, script: hook ? hook.script : root.script, doors, set, or: more.filter(q => q.hook?.script === w.hook?.script).map(asksOf), ...(root.at ? { at: root.at } : {}), ...(hook ? { hook: hook.id, mask: hook.mask } : {}), pans: [p], other: w.other, end: 0 });
            }
        }
        // One start and flags that do not contradict each other: one scene. The one with the most flags speaks for the others.
        const kept: Cutscene[] = [];
        for (const c of mine.sort((a, b) => b.set.length - a.set.length)) {
            const same = kept.find(k => k.script === c.script && k.kind === c.kind && c.set.every(([a, m, v]) => { const q = k.set.find(s => s[0] === a); return q && !((q[2] ^ v) & q[1] & m) && !(m & ~q[1]); }));
            if (same) { if (!same.pans.some(p => p.at === c.pans[0].at)) same.pans.push(c.pans[0]); } else kept.push(c);
        }
        // The same script behind several triggers of one kind, all going to the same place: one of them is enough.
        const once = kept.filter((c, i) => !kept.slice(0, i).some(k => k.kind === c.kind && k.kind !== 'enter' && k.pans.length === c.pans.length && k.pans.every(p => c.pans.some(q => q.at === p.at)) && (k.kind !== 'event' || k.script === c.script)));
        const n = new Map<string, number>();
        for (const c of once.sort((a, b) => a.pans[0].at - b.pans[0].at)) { n.set(c.kind, (n.get(c.kind) ?? 0) + 1); c.pans.sort((a, b) => a.at - b.at); c.pans = c.pans.filter((p, i) => !(c.pans[i + 1]?.x === null && c.pans[i + 1].at - p.at < CENTRE)); c.id = `${room.toString(16).padStart(2, '0')}-${c.kind}-${n.get(c.kind)}`; }
        all.push(...once);
    }
    return all;
}

/* ---- the states ---- */

const hex = (...b: number[]): string => Buffer.from(b).toString('hex'), word = (v: number): string => hex(v & 255, v >> 8 & 255);
const BOY = 0x4E89, SLOTS = 0x28FC, SLOT = 79, RUNNING = 0x2F28;
/** Starts a script as the game's own engine would: a free slot, its address at the end of the running ones. Returns the script's commands. */
export function startScript(wram: Uint8Array, address: number, owner = 0, mask = 0): string[] {
    const W = (a: number): number => wram[a] | wram[a + 1] << 8;
    let slot = -1;
    for (let i = 19; i >= 0 && slot < 0; i--) if (!W(SLOTS + SLOT * i + 3)) slot = SLOTS + SLOT * i;
    if (slot < 0) throw new Error('no free script slot');
    const end = W(0x86), entry = Buffer.alloc(SLOT);
    entry.writeUIntLE(address, 0, 3), entry[3] = 2, entry.writeUInt16LE(mask, 9), entry.writeUInt16LE(owner, 13);
    return [`poke ${slot.toString(16)} ${entry.toString('hex')}`, `poke ${(RUNNING + end).toString(16)} ${word(slot)}0000`, `poke 86 ${word(end + 2)}`];
}
/** The flags as the scene wants them, the bits beside them as they are. */
const flags = (wram: Uint8Array, set: Asks): string[] => set.map(([a, m, v]) => `poke ${a.toString(16)} ${hex(wram[a] & ~m | v & m)}`);
/** Whoever the event hangs on: his record holds the script's number at +$66 and what it waits for at +$68. */
const holder = (wram: Uint8Array, hook: number): number => { for (let a = 0x3DE5; a < 0x5400; a++) if ((wram[a + 0x66] | wram[a + 0x67] << 8) === hook && (wram[a + 0x68] | wram[a + 0x69] << 8) && (wram[a + 0x68] | wram[a + 0x69] << 8) < 0x800) return a; return 0; };

/** Of what an event script waits for it is told one thing: he died, before he was hit, before he was spoken to. */
const reason = (mask = 0): number => mask & 0x200 || mask & 0x100 || mask;
const ENTERED = [600, 90];       // frames until a room's own script is through; where that takes him out of the room again, soon after he came
/** One state for each scene, as `set` says it. */
async function states(list: Cutscene[]): Promise<Set<string>> {
    mkdirSync(STATES, { recursive: true });
    const start = join(ROOMS, '08.sav'), made = new Set<string>();
    const wram = readFileSync(join(await run({ name: 'cut-start', state: start, script: 'loadstate 0\nturbo on\nwait 60\ndump z\nquit\n', env: { SOE_MAPS3D: '0', SOE_GOD_MODE: '0' } }), 'dump/z.wram.bin'));
    await each(list, async c => {
        const env = { SOE_MAPS3D: '0', SOE_GOD_MODE: '0' }, keep = (dir: string): void => { copyFileSync(join(dir, 'saves/save1.sav'), stateFile(c.id)), made.add(c.id); };
        // One door can throw him out again at once: then the next.
        for (const entered of ENTERED) for (const door of c.doors.slice(0, 5)) {
            const enter = ['loadstate 0', 'turbo on', 'wait 60', ...flags(wram, c.set.filter(([a]) => a < TEMP)), ...startScript(wram, door)];
            if (c.kind === 'enter') { keep(await run({ name: `cut-${c.id}`, state: start, env, script: [...enter, 'wait 6', 'savestate 1', 'wait 5', 'quit', ''].join('\n') })); return; }
            const there = c.at ? [...putThere(c.at[0], c.at[1]), 'wait 60'] : [], before = [...enter, `wait ${entered}`, ...there];
            const now = readFileSync(join(await run({ name: `cut-${c.id}`, state: start, env, script: [...before, 'dump z', 'wait 2', 'quit', ''].join('\n') }), 'dump/z.wram.bin'));
            if (now[0xADB] !== c.room) continue;
            const owner = c.hook === undefined ? now[0xF42] | now[0xF43] << 8 : holder(now, c.hook);
            if (!owner) console.log(`${c.id}: nobody holds its script, the Boy stands in`);
            keep(await run({ name: `cut-${c.id}`, state: start, env, script: [...before, ...flags(now, c.set), ...startScript(now, c.script, owner || BOY, reason(c.mask)), 'wait 2', 'savestate 1', 'wait 5', 'quit', ''].join('\n') }));
            return;
        }
        console.log(`${c.id}: ${c.doors.length ? 'none of its doors leaves him there' : 'no door leads into the room'}`), process.exitCode = 1;
    });
    return made;
}

/* ---- what a record says about it ---- */

type Seen = { n: number; room: number; scroll?: [number, number]; to?: [number, number]; flat?: string };
/** The frames that belong to the scene: until two seconds after its script let go of the camera, or a second after it left for another room. Its length is remembered. */
export function ended<T extends Seen>(c: Cutscene, rows: T[]): T[] {
    const here = rows.filter(f => f.room === c.room), held = here.findLast(f => f.to && f.to[0] !== -1), first = here[0]?.n ?? 0, away = held ? rows.find(f => f.n > held.n && f.room !== c.room) : undefined;
    const end = Math.min(rows.at(-1)?.n ?? 0, held ? held.n + 120 : first + 300, away ? away.n : Infinity);
    return rows.filter(f => f.n <= end);
}
/** Most scenes are over after the first; where the camera is still held at its end, the second. Some hold it for good: a fight, a question. */
const TRIES = [1400, 4200];
/** How long each scene is and which moves of the camera come, without drawing anything. Whoever waits reads: B for four frames, every 40, as scenes.mts does. */
async function measure(list: Cutscene[]): Promise<void> {
    const found = new Map<string, Partial<Cutscene>>();
    await each(list.filter(c => existsSync(stateFile(c.id))), async c => {
        for (const frames of TRIES) {
            const track = join(HOME, `.length-${c.id}`), name = `length-${c.id}`;
            // Flags no player ever has together can stop the game, mostly long after the scene: what came until then counts.
            await run({ name, state: stateFile(c.id), timeout: 100000, script: `loadstate 0\nturbo on\n${'wait 35\npress b 4\n'.repeat(frames / 40)}quit\n`, env: { SOE_GOD_MODE: '0', SOE_MAPS3D_LOG: '0', SOE_MAPS3D_SCALE: '1', SOE_MAPS3D_TRACK: track, SOE_MAPS3D_FRAMES: '0-0' } }).catch(() => console.log(`${c.id}: the game stopped`));
            if (!existsSync(track)) return;
            const rows = readFileSync(track, 'utf8').split('\n').filter(l => l.endsWith('}')).map(l => JSON.parse(l) as Seen), mine = ended(c, rows), came = reached(c, mine), end = mine.at(-1)?.n ?? 0;
            rmSync(track), rmSync(join(ROOMS, '../runs', name), { recursive: true, force: true });
            found.set(c.id, { end, came, to: [...new Set(mine.filter(f => f.to && f.to[0] !== -1).map(f => f.to!.join()))].slice(0, 12) } as Partial<Cutscene>);
            if (came.length && end < frames - 1) break;
        }
    });
    const all = cutscenes();
    for (const c of all) Object.assign(c, found.get(c.id) ?? {}, found.has(c.id) ? { set: list.find(q => q.id === c.id)!.set } : {});
    writeFileSync(LIST, JSON.stringify(all, null, 1));
    for (const c of all.filter(q => found.has(q.id))) console.log(`${c.id.padEnd(12)} ${String(c.end).padStart(5)} frames, ${c.came!.length} of ${c.pans.length} moves`);
}
/** A state and the length of each; where no camera move comes, the other answers in turn. */
async function make(list: Cutscene[]): Promise<void> {
    for (let k = 0, left = list; left.length; k++) {
        const now = left.map(c => k ? { ...c, set: c.or[k - 1] } : c), made = await states(now);
        await measure(now.filter(c => made.has(c.id)));
        const after = new Map(cutscenes().map(c => [c.id, c]));
        left = left.filter(c => !after.get(c.id)?.came?.length && k < c.or.length);
    }
}
/** Which of its camera moves a record shows: the game's camera was sent there. */
export const reached = (c: Cutscene, rows: Seen[]): number[] => c.pans.filter(p => rows.some(f => f.room === c.room && f.to && f.to[0] !== -1 && (p.x === null || f.to[0] === p.x) && (p.y === null || f.to[1] === p.y))).map(p => p.at);

/* ---- the list ---- */

const x4 = (v: number): string => `$${v.toString(16).toUpperCase().padStart(4, '0')}`, x2 = (v: number): string => `$${v.toString(16).toUpperCase().padStart(2, '0')}`;
/** `$22F1 & $40` set, `$2356` = 3. */
export const asks = (set: Cutscene['set']): string => set.map(([a, m, v]) => m === 0xFF ? `${x4(a)} = ${v}` : [...Array(8).keys()].filter(b => m >> b & 1).map(b => `${v >> b & 1 ? '' : 'not '}${x4(a)}&${x2(1 << b)}`).join(', ')).join(', ');

/** What starts it, in words. */
export const starts = (c: Pick<Cutscene, 'kind' | 'at' | 'mask'>): string => c.kind === 'enter' ? 'he comes in' : c.kind === 'step' ? `he steps on ${c.at}` : c.kind === 'press' ? `B at ${c.at}` : `somebody there ${c.mask! & 0x200 ? 'dies' : c.mask! & 0x100 ? 'is hit' : 'is spoken to'}`;
/** The table of docs/3d/cutscenes.md: which scene, what it needs, and what the camera did in the record `from`. */
function table(from: string): string {
    const found = (c: Cutscene): string => {
        const file = join(HOME, from, c.id, 'report.txt');
        if (!c.came?.length) return 'did not start';
        if (!existsSync(file)) return 'flat';
        const said = readFileSync(file, 'utf8'), kinds = [...said.matchAll(/^ {3}(\w+) +camera/gm)].map(m => m[1]);
        return !/^\d\d room/m.test(said) ? 'flat' : kinds.length ? [...new Set(kinds)].join(', ') : 'clean';
    };
    return ['| Scene | Room | Starts when | Needs | Frames | Camera moves | The 3D camera |', '|---|---|---|---|---|---|---|',
        ...cutscenes().map(c => `| ${c.id} | \`0x${c.room.toString(16).toUpperCase().padStart(2, '0')}\` | ${starts(c)} | ${asks(c.set) || '–'} | ${c.came?.length ? c.end : '–'} | ${c.came?.length ?? 0} of ${c.pans.length} | ${found(c)} |`)].join('\n');
}

async function main(argv: string[]): Promise<void> {
    const names: string[] = [], opt: Record<string, string> = {};
    for (let i = 1; i < argv.length; i++) if (argv[i] === '--md') opt.md = '1'; else if (argv[i].startsWith('--')) opt[argv[i].slice(2)] = argv[++i]; else names.push(argv[i]);
    const chosen = (): Cutscene[] => cutscenes().filter(c => !names.length || names.includes(c.id) || names.includes(c.room.toString(16).padStart(2, '0')));
    if (argv[0] === 'find') {
        const said = (c: Cutscene): string => JSON.stringify([c.room, c.kind, c.script, c.pans]), was = new Map(cutscenes().map(c => [said(c), c])), list = find(opt.from ?? process.env.EVERSCRIPT ?? '');
        // What did not change keeps its saved state and its length; the name of a state is the scene's.
        const kept = list.flatMap(c => { const q = was.get(said(c)); if (!q?.came?.length) return []; c.end = q.end, c.came = q.came, c.set = q.set; return q.id === c.id || !existsSync(stateFile(q.id)) ? [] : [[c.id, readFileSync(stateFile(q.id))] as const]; });
        for (const c of list) if (!c.end) rmSync(stateFile(c.id), { force: true });
        for (const [id, state] of kept) writeFileSync(stateFile(id), state);
        mkdirSync(HOME, { recursive: true }), writeFileSync(LIST, JSON.stringify(list, null, 1));
        console.log(`${list.length} scenes in ${new Set(list.map(c => c.room)).size} rooms, ${list.reduce((n, c) => n + c.pans.length, 0)} camera moves: ${LIST}`);
    } else if (argv[0] === 'make') await make(names.length ? chosen() : chosen().filter(c => !c.came?.length));      // unnamed: only what is new or never came
    else if (argv[0] === 'list' && opt.md) console.log(table(names[0] ?? 'now'));
    else if (argv[0] === 'list') for (const c of cutscenes()) console.log(`${c.id.padEnd(12)} ${c.pans.length} moves  ${asks(c.set)}${c.other.length ? `  [also: ${c.other.join('; ').slice(0, 160)}]` : ''}`);
    else console.log(readFileSync(import.meta.filename, 'utf8').split('\n').filter(l => l.startsWith('//')).map(l => l.slice(3)).join('\n'));
}

if (process.argv[1] && resolve(process.argv[1]) === import.meta.filename) await main(process.argv.slice(2)).catch(e => { console.error((e as Error).message); process.exitCode = 1; });
