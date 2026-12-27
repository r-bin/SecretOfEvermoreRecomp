// The scene recorder: plays a cutscene headless, writes down in every frame how high the camera and everybody in the picture are, and says where the 3D camera
// does what the game's own does not. What a good camera is: docs/renderer/camera.md. Needs `lab.mts build`. Everything lands in out/renderer/scenes/ (ignored: the game's art).
//
//   node tools/renderer/scenes.mts record [attract|newgame ...] [--out now] [--every 90]    # both scenes in half a minute, each stretch from a state of its own, four at a time
//        [--pictures none|stills|film]: none is quickest (default); stills: a sheet per room, 2D, 3D and skeleton side by side; film: film.html to play and step through, every 6th frame
//        [--frames 16600-17600]: only the stretches that hold these, a few seconds each      [--states]: make the states again (a minute or two; after the game's own code changed)
//   A frame's number is the replay's give or take twenty: after a state is loaded the game does not wait as often as in one long run.
//   node tools/renderer/scenes.mts look <scene> <frame,frame,...> [--out name]       # 2D, 3D and skeleton at these frames, ten seconds; <name>.png beside the scenes, and <name>-<frame>-heights.bin (passages.mts reads such)
//   node tools/renderer/scenes.mts report <name> [--against name]      # the findings of a record again, beside another one's
//   attract: power on, touch nothing. newgame: New Game, both names, until the player can walk in the laboratory.
//
//   SOE_MAPS3D_LOG=1: also run-<frame>.log, which says each time a room was measured why (cells painted, cells opened)
//   <name>/<scene>/track.jsonl   a line a frame (src/soe_maps3d_camera.h)     report.txt   the findings      NN-<room>.png   heights, size, the game's camera
//   NN-<room>-pictures-<k>.png   2D, 3D, skeleton: evenly spread, and where something was found
import { copyFileSync, existsSync, mkdirSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { readReplay } from '../compare/replay.mts';
import { REPO } from '../compare/paths.mts';
import { each, run, runDir } from './lab.mts';
import { png } from './shots.mts';
import { box, canvas, dot, text, type Rgb } from './rooms/draw.mts';
import type { Pic } from './rooms/room.mts';
import { cutscenes } from './cutscenes.mts';

const HOME = join(REPO, 'out/renderer/scenes'), STATES = join(HOME, 'states');
/**
 * `states`: a saved state each, no buttons after it, before a room is drawn: the camera's way through a room depends on where it came from. `cuts`: where another run takes over the
 * drawing. It starts from the state before it as well, and until then only the camera moves, which is quick.
 */
export const SCENES: Record<string, { replay?: string; states: number[]; cuts: number[]; end: number }> = {
    attract: { replay: '01-no-inputs-1-loop', states: [2600, 3400, 4010, 4770, 5440], cuts: [], end: 6190 },
    newgame: { replay: '02-new-game-to-flowers', states: [890, 3250, 5860, 7530, 10820], cuts: [1640, 4500, 9200, 12000, 13200, 14400, 15500, 16600], end: 17600 },
    // Every other scene of the game, started by itself (cutscenes.mts).
    ...Object.fromEntries(cutscenes().filter(c => c.end).map(c => [c.id, { states: [0], cuts: [], end: c.end }])),
};

/* ---- the track, pure: tests/rooms-3d.test.mts ---- */

export type Actor = { id: number; x: number; y: number; z: number; plane: number; floor: number; row: number; sx: number; sy: number; size: number; game: number; here: number };
export type Frame = { n: number; room: number; flat?: string; scroll: [number, number]; cam: [number, number]; level: number; want: number; rule: string; at: [number, number, number]; size: [number, number, number, number]; bright: number; jump?: [number, number, number]; to?: [number, number]; who: Actor[] };
export type Visit = { room: number; frames: Frame[] };
export type Finding = { n: number; to: number; kind: string; who: string; text: string; size: number };

export function parseTrack(text: string, from = 0): Frame[] {
    return text.split('\n').filter(l => l.endsWith('}')).map(l => {
        const r = JSON.parse(l);
        r.n += from;
        r.who = (r.who ?? []).map((a: number[]) => ({ id: a[0], x: a[1], y: a[2], z: a[3], plane: a[4], floor: a[5], row: a[6], sx: a[7], sy: a[8], size: a[9], game: a[10], here: a[11] }));
        return r as Frame;
    });
}

/** Each stay in a room that is drawn in 3D and is not dark. A few frames of the game's own picture (a load) end one. */
export function visits(rows: Frame[]): Visit[] {
    const out: Visit[] = [];
    let now: Visit | null = null;
    for (const r of rows) {
        if (r.flat || !(r.bright > 0)) { now = null; continue; }
        if (!now || now.room !== r.room || r.n !== now.frames.at(-1)!.n + 1) out.push(now = { room: r.room, frames: [] });
        now.frames.push(r);
    }
    return out.filter(v => v.frames.length >= 20);
}

/** The Boy as the one the camera is about: the game shows him. */
const boy = (f: Frame): Actor | undefined => f.who.find(a => a.id === 0x4E89 && a.game > 0);
const STEP = 15, NAMES: Record<number, string> = { 0x4E89: 'Boy', 0x4F37: 'Dog' };
export const nameOf = (id: number): string => NAMES[id] ?? id.toString(16).toUpperCase();

/** Findings that follow each other closely are one. */
function join1(list: Finding[], gap = STEP): Finding[] {
    const out: Finding[] = [];
    for (const f of list.sort((a, b) => a.kind.localeCompare(b.kind) || a.who.localeCompare(b.who) || a.n - b.n)) {
        const last = out.at(-1);
        if (last && last.kind === f.kind && last.who === f.who && f.n <= last.to + gap) { last.to = Math.max(last.to, f.to); if (Math.abs(f.size) > Math.abs(last.size)) last.size = f.size, last.text = f.text; } else out.push({ ...f });
    }
    return out.sort((a, b) => a.n - b.n);
}

/** How large the picture shows what the scene is about: him, or its middle. */
const middle = (f: Frame): number => { const b = f.rule === 'boy' ? f.who.find(a => a.id === 0x4E89) : undefined; return b && b.sx > 48 && b.sx < 208 && b.sy > 40 && b.sy < 200 ? b.size : f.size[3]; };
/** The game's camera is on a way of its own, and ours glides along (Glide in src/soe_maps3d_camera.c). */
const pans = (f: Frame): boolean => f.rule.startsWith('to ');
const SHORT = 4;

/**
 * The camera is the game's. Its height may change for these reasons only: the game's camera goes somewhere and ours glides to what fits there; the picture moves up or down (a house, a
 * cliff); or the Boy it is about climbs.
 * zoom: none of them, and yet it rises or sinks: the shape of the room did it. against: at his heels the picture climbs and the camera sinks, or the other way round.
 * sway: on one way it rises and sinks again. jerk: within four frames it takes up or loses more than half its speed, where the game's camera does not. whip: it rises or sinks faster than the picture moves.
 * large, small: the middle of the picture is not at its own size.
 */
export function cameraFindings(v: Visit): Finding[] {
    const f = v.frames, out: Finding[] = [], add = (i: number, j: number, kind: string, text: string, size: number): void => { out.push({ n: f[i].n, to: f[j].n, kind, who: 'camera', text, size }); };
    const floorOf = (i: number): number | null => { const b = boy(f[i]); return b ? b.floor : null; };
    const lit = Math.max(0, f.findIndex(r => r.bright >= 0.4));      // a dark picture is still being set up
    const speed = (i: number, j: number): number => Math.max(Math.abs(f[j].scroll[0] - f[i].scroll[0]), Math.abs(f[j].scroll[1] - f[i].scroll[1])) / (j - i);
    let from = lit;
    for (let i = lit + 1; i <= f.length; i++) if (i === f.length || f[i].rule !== f[i - 1].rule) {
        if (pans(f[i - 1])) {
            let top = f[from].level, low = top, back = 0, sank = 0;
            for (let k = from; k < i; k++) top = Math.max(top, f[k].level), low = Math.min(low, f[k].level), back = Math.max(back, top - f[k].level), sank = Math.max(sank, f[k].level - low);
            const sway = Math.min(back, sank);
            if (sway >= 8) add(from, i - 1, 'sway', `rises and sinks again by ${sway.toFixed(0)} px on its way from ${f[from].level.toFixed(0)} to ${f[i - 1].level.toFixed(0)}`, sway);
        }
        from = i;
    }
    for (let i = lit + STEP; i < f.length; i++) {
        const j = i - STEP, up = f[i].level - f[j].level, pan = f[j].scroll[1] - f[i].scroll[1], early = Math.max(lit, i - 75);
        // his climb of the last second or so may still be under way
        let climb = 0, moved = 0, way = false;
        for (let k = early; k < i; k += 5) { const a = floorOf(k), b = floorOf(i); if (a !== null && b !== null) climb = Math.max(climb, Math.abs(b - a)); }
        for (let k = early + 1; k <= i; k++) moved = Math.max(moved, Math.abs(f[k].scroll[1] - f[k - 1].scroll[1]));
        for (let k = j; k <= i; k++) way ||= pans(f[k]);
        if (!way && Math.abs(up) >= 2 && !moved && climb < 2) add(j, i, 'zoom', `${up > 0 ? 'rises' : 'sinks'} ${Math.abs(up).toFixed(0)} px in ${STEP} frames, the 2D camera ${f[i].scroll[0] === f[j].scroll[0] ? 'stands still' : 'only moves sideways'} (${f[i].rule} at ${f[i].at})`, up);
        else if (!way && Math.abs(up) >= 3 && Math.abs(pan) >= 3 && up * pan < 0 && climb < 2) add(j, i, 'against', `${up > 0 ? 'rises' : 'sinks'} ${Math.abs(up).toFixed(0)} px while the picture moves ${pan > 0 ? 'up' : 'down'} ${Math.abs(pan)}`, up);
        if (i + SHORT < f.length) {
            const a = (f[i].level - f[i - SHORT].level) / SHORT, b = (f[i + SHORT].level - f[i].level) / SHORT, s1 = speed(i - SHORT, i), s2 = speed(i, i + SHORT);
            let top = 0;
            const near = f.slice(Math.max(lit, i - 20), i + 21).map(r => r.level), seen = Math.max(...near) - Math.min(...near) >= 6;      // less is no two in a hundred
            for (let k = Math.max(lit + SHORT, i - 20); k <= Math.min(f.length - 1, i + 20); k++) top = Math.max(top, Math.abs(f[k].level - f[k - SHORT].level) / SHORT);
            if (seen && Math.abs(b - a) >= 0.6 && Math.abs(b - a) > top / 2 && Math.abs(b - a) > 1.5 * Math.abs(s2 - s1)) add(i - SHORT, i + SHORT, 'jerk', `its speed changes from ${a.toFixed(1)} to ${b.toFixed(1)} px a frame, the 2D camera's from ${s1.toFixed(1)} to ${s2.toFixed(1)}`, b - a);
            if (climb < 2 && Math.abs(b) >= 2 && Math.abs(b) > 1.5 * s2) add(i, i + SHORT, 'whip', `${b > 0 ? 'rises' : 'sinks'} ${Math.abs(b).toFixed(1)} px a frame, the 2D camera moves ${s2.toFixed(1)}`, b);
        }
        const mid = middle(f[i]);
        if (mid > 1.25) add(i, i, 'large', `the middle of the picture is drawn ${mid.toFixed(2)} times its size`, mid - 1);
        if (mid && mid < 0.86) add(i, i, 'small', `the middle of the picture is drawn at ${mid.toFixed(2)} of its size`, mid - 1);
    }
    // On the way something large may pass by.
    return join1(out).filter(x => (x.kind !== 'large' && x.kind !== 'small') || x.to - x.n >= (v.frames.some(r => r.n >= x.n && r.n <= x.to && pans(r)) ? 3 * STEP : STEP));
}

/** hidden: the game shows somebody, the 3D picture does not, for a quarter of a second or more: from behind a wall one comes a little later. step: the floor below them rises or falls at once although they walk on (they are drawn gliding there). floats: they stand far off the floor of everybody near them. */
export function actorFindings(v: Visit): Finding[] {
    const out: Finding[] = [], last = new Map<number, { a: Actor; n: number }>(), lost = new Map<number, number>();
    for (const f of v.frames) for (const a of f.who) {
        const who = nameOf(a.id), was = last.get(a.id);
        const onScreen = a.sx > 4 && a.sx < 252 && a.sy > 24 && a.sy < 232 && a.x - f.scroll[0] > 8 && a.x - f.scroll[0] < 248 && a.y - a.z - f.scroll[1] < 224;
        const gone = a.game >= 60 && a.here < a.game * 0.35 && onScreen, before = lost.get(a.id) ?? 0;
        lost.set(a.id, a.here < 0 ? (before ? before + 1 : 0) : gone ? before + 1 : 0);       // -1: a frame that was not drawn
        if (lost.get(a.id)! >= STEP && a.here >= 0) out.push({ n: f.n - STEP + 1, to: f.n, kind: 'hidden', who, text: `${a.game} dots in the game, ${a.here} here, at ${a.x},${a.y} on ${a.floor.toFixed(0)}`, size: a.game - a.here });
        if (was && was.n === f.n - 1 && a.game > 20) {
            const step = a.floor - was.a.floor, way = Math.abs(a.x - was.a.x) + Math.abs(a.y - was.a.y);
            if (Math.abs(step) > 5 && way <= 6 && !(a.z || was.a.z)) out.push({ n: f.n - 1, to: f.n, kind: 'step', who, text: `from ${was.a.floor.toFixed(0)} to ${a.floor.toFixed(0)} at ${a.x},${a.y} on plane ${a.plane}`, size: step });
        }
        last.set(a.id, { a, n: f.n });
    }
    return join1(out);
}

/** jump: walls or floors in a lit picture stand elsewhere from one frame to the next, although the game goes on painting the same there. */
export const shapeFindings = (v: Visit): Finding[] => join1(v.frames.filter(f => f.jump && f.jump[0] >= 8 && f.bright >= 0.4).map(f => ({ n: f.n - 1, to: f.n, kind: 'jump', who: 'room', text: `${f.jump![0]} nodes of the room stand elsewhere, the first at ${f.jump![1]},${f.jump![2]}`, size: f.jump![0] })));

export const findings = (v: Visit): Finding[] => [...cameraFindings(v), ...actorFindings(v), ...shapeFindings(v)].sort((a, b) => a.n - b.n);

/* ---- the chart: three plots under each other, one scale each ---- */

const INK: Rgb = [239, 239, 239], DIM: Rgb = [156, 156, 156], GRID: Rgb = [52, 52, 52], SURFACE: Rgb = [25, 25, 25], CAMERA: Rgb = [0x33, 0x8C, 0xED], PEOPLE: Rgb[] = [[0xE7, 0x66, 0x24], [0, 0xA8, 0x88], [0xD2, 0x8E, 5]], REST: Rgb = [120, 120, 120], FOUND: Rgb = [0xEB, 0x62, 0x63];
function line(p: Pic, x0: number, y0: number, x1: number, y1: number, c: Rgb): void {
    const n = Math.max(1, Math.ceil(Math.max(Math.abs(x1 - x0), Math.abs(y1 - y0))));
    for (let i = 0; i <= n; i++) box(p, Math.round(x0 + (x1 - x0) * i / n), Math.round(y0 + (y1 - y0) * i / n), 2, 2, c);
}

type Series = { name: string; colour: Rgb; points: ([number, number] | null)[] };
function plot(p: Pic, top: number, height: number, title: string, series: Series[], from: number, to: number, spans: Finding[], digits = 0, least = 8, rule?: number): void {
    const left = 70, right = p.width - 190, all = series.flatMap(s => s.points.filter(q => q !== null).map(q => q![1])).concat(rule === undefined ? [] : [rule]);
    let lo = Math.min(...all), hi = Math.max(...all);
    if (hi - lo < least) { const m = (hi + lo) / 2; lo = m - least / 2, hi = m + least / 2; }
    const pad = (hi - lo) * 0.08, X = (n: number): number => left + (n - from) / Math.max(1, to - from) * (right - left), Y = (v: number): number => top + 22 + (hi + pad - v) / (hi - lo + 2 * pad) * (height - 34);
    text(p, left, top + 4, title, INK);
    for (const s of spans) box(p, Math.round(X(s.n)), top + 22, Math.max(2, Math.round(X(s.to) - X(s.n))), height - 34, FOUND, 0.22);
    for (let k = 0; k <= 4; k++) { const v = lo + (hi - lo) * k / 4, y = Math.round(Y(v)); box(p, left, y, right - left, 1, GRID); text(p, 4, y - 5, v.toFixed(digits), DIM); }
    if (rule !== undefined) for (let x = left; x < right; x += 8) box(p, x, Math.round(Y(rule)), 4, 1, DIM);
    const taken: number[] = [];
    for (const s of [...series].reverse()) {
        let end: [number, number] | null = null;
        s.points.forEach((q, i) => { const was = i ? s.points[i - 1] : null; if (q && was) line(p, X(was[0]), Y(was[1]), X(q[0]), Y(q[1]), s.colour); if (q) end = q; });
        if (!end) continue;
        let y = Math.round(Y(end[1])) - 5;
        while (taken.some(t => Math.abs(t - y) < 14)) y += 14;
        taken.push(y);
        box(p, right + 8, y + 3, 10, 4, s.colour), text(p, right + 22, y, `${s.name} ${(end as [number, number])[1].toFixed(digits)}`, INK);
    }
}

export function chart(v: Visit, found: Finding[]): Pic {
    const f = v.frames, p = canvas(1180, 620, SURFACE), from = f[0].n, to = f.at(-1)!.n, count = new Map<number, number>();
    for (const r of f) for (const a of r.who) if (a.game > 0) count.set(a.id, (count.get(a.id) ?? 0) + 1);
    const people = [...count].sort((a, b) => (b[0] === 0x4E89 ? 1e9 : b[1]) - (a[0] === 0x4E89 ? 1e9 : a[1])).slice(0, 8).map(([id]) => id), of = (pick: (r: Frame) => number | null): Series['points'] => f.map(r => { const q = pick(r); return q === null ? null : [r.n, q]; });
    const cam = found.filter(x => x.who === 'camera');
    text(p, 70, 6, `ROOM ${v.room.toString(16).padStart(2, '0')}, FRAMES ${from}-${to}   RED: SOMETHING WAS FOUND`, INK);
    plot(p, 24, 260, 'HEIGHT IN THE ROOM, PIXELS: THE CAMERA AND EVERYBODY SEEN', [{ name: 'CAMERA', colour: CAMERA, points: of(r => r.level) }, ...people.map((id, k) => ({ name: nameOf(id), colour: PEOPLE[k] ?? REST, points: of(r => { const a = r.who.find(q => q.id === id && q.game > 0); return a ? a.floor + a.z : null; }) }))], from, to, found, 0, 24);
    plot(p, 290, 140, 'HOW LARGE THE MIDDLE OF THE PICTURE IS DRAWN (THE GAME: 1)', [{ name: '3D', colour: CAMERA, points: of(r => r.size[3] || null) }], from, to, cam, 2, 0.3, 1);
    plot(p, 436, 170, "THE GAME'S CAMERA, PIXELS", [{ name: 'ROW', colour: CAMERA, points: of(r => r.scroll[1]) }, { name: 'COLUMN', colour: PEOPLE[0], points: of(r => r.scroll[0]) }], from, to, [], 0, 24);
    for (let k = 0; k <= 8; k++) { const n = Math.round(from + (to - from) * k / 8); text(p, Math.round(70 + (p.width - 260) * k / 8) - 10, 606, String(n), DIM); }
    return p;
}
const pngOf = (p: Pic): Buffer => { const d = Buffer.from(p.data); for (let i = 0; i < d.length; i += 4) [d[i], d[i + 2]] = [d[i + 2], d[i]]; return png(d, p.width); };

/* ---- recording ---- */

const SHOWN = { SOE_GOD_MODE: '0', SOE_MAPS3D_SEED: '7', SOE_MAPS3D_LOG: process.env.SOE_MAPS3D_LOG ?? '0' }, LEAD = 1, ROWS = 3, DRAWN = 4;      // the state is there from the run's second frame on
const stateOf = (scene: string, cut: number): string => join(STATES, `${scene}-${cut}.sav`);

async function makeStates(scene: string): Promise<void> {
    const s = SCENES[scene];
    if (!s.replay) throw new Error(`${scene}: no saved state, run \`cutscenes.mts states ${scene}\``);
    const r = readReplay(join(REPO, 'tools/compare/replays', `${s.replay}.mmo`)), pads = join(STATES, `${scene}.pads`);
    mkdirSync(STATES, { recursive: true });
    writeFileSync(pads, Buffer.from(r.pads.buffer, r.pads.byteOffset, r.pads.byteLength));
    // The game has twelve slots: a run for every ten. Saving takes two frames.
    await each(Array.from({ length: Math.ceil(s.states.length / 10) }, (_, k) => s.states.slice(k * 10, k * 10 + 10)), async cuts => {
        const script = ['turbo on', ...cuts.flatMap((c, i) => [`wait ${c - (i ? cuts[i - 1] + 2 : 0)}`, `savestate ${i}`]), 'wait 5', 'quit', ''].join('\n');
        const dir = await run({ name: `states-${scene}-${cuts[0]}`, script, timeout: 300000, env: { SOE_COMPARE_PADS: pads, SOE_GOD_MODE: '0', SOE_MAPS3D: '0' } });
        cuts.forEach((c, i) => copyFileSync(join(dir, 'saves', `save${i}.sav`), stateOf(scene, c)));
        rmSync(dir, { recursive: true, force: true });
    });
}

type Part = { scene: string; state: number; from: number; to: number };
const parts = (scene: string): Part[] => {
    const s = SCENES[scene], cuts = [...s.states, ...s.cuts].sort((a, b) => a - b);
    return cuts.map((c, i) => ({ scene, state: s.states.findLast(q => q <= c)!, from: c, to: cuts[i + 1] ?? s.end }));
};

/** Somebody reads what the people say: B for four frames, every 40. A replay's stretches need no buttons. */
const waiting = (p: Part): string => SCENES[p.scene].replay ? `wait ${p.to - p.state + 2}` : `${'wait 35\npress b 4\n'.repeat(Math.floor((p.to - p.state + 2) / 40))}wait ${(p.to - p.state + 2) % 40}`;

/** A scene started by itself may have flags no player has together, and the game stops, mostly long after it: what came until then counts. */
async function play(p: Part, tag: string, env: Record<string, string>): Promise<string> {
    const track = join(HOME, `.track-${p.scene}-${p.from}-${tag}`), name = `scene-${p.scene}-${p.from}-${tag}`;
    const dir = await run({ name, state: stateOf(p.scene, p.state), script: `loadstate 0\nturbo on\n${waiting(p)}\nquit\n`, timeout: 200000, env: { ...SHOWN, SOE_MAPS3D_TRACK: track, ...env } }).catch(e => { if (SCENES[p.scene].replay || !existsSync(track)) throw e; console.log(`${p.scene}: ${(e as Error).message}`); return runDir(name); });
    if (existsSync(track)) copyFileSync(track, join(dir, 'track.jsonl')), rmSync(track);      // none where not a frame was drawn
    return dir;
}

type Shots = Map<number, Record<string, { w: number; data: Buffer }>>;
/** The pictures at these frames: the game's, ours, and our skeleton. */
async function shoot(scene: string, wanted: number[], views: string[], heights?: string): Promise<Shots> {
    const out: Shots = new Map(), jobs = parts(scene).flatMap(p => ['2d', ...views].map(view => ({ p, view, at: wanted.filter(n => n > p.from && n <= p.to) }))).filter(j => j.at.length);
    await each(jobs, async ({ p, view, at }) => {
        // A frame shown twice has our last picture for the game's: where the game's is wanted nothing is drawn.
        const near = at.map(n => n - p.state + LEAD), dir = await play({ ...p, to: Math.max(...at) + 2 }, view, { SOE_MAPS3D_FRAMES: view === '2d' ? '0-0' : near.map(n => `${n}-${n}`).join(','), SOE_MAPS3D_VIEW: view === '2d' ? 'game' : view, SOE_MAPS3D_SCALE: '2', SOE_MAPS3D_SHOT_KINDS: view === '2d' ? 'game' : 'window', SOE_MAPS3D_SHOT_FRAMES: near.join(',') });
        for (const f of readdirSync(join(dir, 'shot'))) {
            if (heights && view === 'game' && f.endsWith('-heights.bin')) copyFileSync(join(dir, 'shot', f), `${heights}-${parseInt(f) + p.state - LEAD}-heights.bin`);
            const m = f.match(/^(\d+)-(game|window)-(\d+)\.bgrx$/);
            if (!m) continue;
            const n = +m[1] + p.state - LEAD;
            out.set(n, { ...out.get(n), [m[2] === 'game' ? '2d' : view]: { w: +m[3], data: readFileSync(join(dir, 'shot', f)) } });
        }
        rmSync(dir, { recursive: true, force: true });
    });
    return out;
}

/** Any picture at 256 x 224, doubled where it is small and halved where it is large. */
function put(to: Pic, s: { w: number; data: Buffer } | undefined, x0: number, y0: number): void {
    if (!s) return;
    const z = s.w / 256;
    for (let y = 0; y < 448; y++) for (let x = 0; x < 512; x++) { const o = (Math.floor(y * z / 2) * s.w + Math.floor(x * z / 2)) * 4; dot(to, x0 + x, y0 + y, [s.data[o + 2], s.data[o + 1], s.data[o]]); }
}

/** Rows of 2D, 3D and skeleton, a title over each. */
function sheet(shots: Shots, at: number[], title: (n: number) => string): Pic {
    const p = canvas(3 * 518, at.length * 470, SURFACE);
    at.forEach((k, row) => { text(p, 4, row * 470 + 4, title(k), INK); ['2d', 'game', 'bones'].forEach((view, col) => put(p, shots.get(k)?.[view], col * 518, row * 470 + 20)); });
    return p;
}

const evenly = (v: Visit, every: number): number[] => { const n = Math.max(2, Math.min(8, Math.round(v.frames.length / every))); return Array.from({ length: n }, (_, k) => v.frames[Math.round((v.frames.length - 1) * (k + 0.5) / n)].n); };

function report(all: { v: Visit; found: Finding[] }[]): string {
    return all.map(({ v, found }, i) => {
        const l = v.frames.map(f => f.level), mid = v.frames.map(f => f.size[3]).filter(Boolean);
        return [`${String(i + 1).padStart(2, '0')} room ${v.room.toString(16).padStart(2, '0')}, frames ${v.frames[0].n}-${v.frames.at(-1)!.n}: camera at ${Math.min(...l).toFixed(0)} to ${Math.max(...l).toFixed(0)}, middle drawn ${Math.min(...mid).toFixed(2)} to ${Math.max(...mid).toFixed(2)}, ${found.length ? `${found.length} found` : 'nothing found'}`,
            ...found.map(f => `   ${f.kind.padEnd(8)} ${f.who.padEnd(6)} ${f.n}-${f.to}: ${f.text}`)].join('\n');
    }).join('\n') + '\n';
}

async function record(names: string[], opt: Record<string, string>): Promise<void> {
    const out = opt.out ?? 'now', every = +(opt.every ?? 90), kind = opt.pictures ?? 'none', [first, last] = opt.frames?.split('-').map(Number) ?? [0, Infinity];
    await each(names.filter(n => opt.states || SCENES[n].states.some(c => !existsSync(stateOf(n, c)))), makeStates);
    const dirs = new Map(names.map(n => [n, join(HOME, out, n)] as const)), rows = new Map<string, Frame[]>(names.map(n => [n, []]));
    for (const d of dirs.values()) rmSync(d, { recursive: true, force: true }), mkdirSync(d, { recursive: true });
    // The longest first: four run at a time, and the last one should not be a long one.
    await each(names.flatMap(parts).filter(p => p.to > first && p.from < last).sort((a, b) => b.to - b.from - (a.to - a.from)), async p => {
        const dir = await play(p, 'track', { SOE_MAPS3D_BARE: String(DRAWN), SOE_MAPS3D_SCALE: '1', SOE_MAPS3D_FRAMES: `${p.from - p.state + LEAD}-${p.to - p.state + LEAD}` }), text = readFileSync(join(dir, 'track.jsonl'), 'utf8');
        if (process.env.SOE_MAPS3D_LOG) copyFileSync(join(dir, 'run.log'), join(dirs.get(p.scene)!, `run-${p.from}.log`));
        rmSync(dir, { recursive: true, force: true });
        const got = parseTrack(text, p.state - LEAD).filter(f => f.n > p.from && f.n <= p.to), end = got.at(-1)?.n ?? p.from;
        if (end < p.to - 5 && SCENES[p.scene].replay) throw new Error(`${p.scene} ${p.from}-${p.to}: the run ended at ${end}, it took too long (did the computer sleep?). Again.`);
        rows.get(p.scene)!.push(...got);
    });
    for (const n of names) {
        const dir = dirs.get(n)!, track = rows.get(n)!.sort((a, b) => a.n - b.n), all = visits(track).map(v => ({ v, found: findings(v) })), said = report(all);
        writeFileSync(join(dir, 'track.jsonl'), track.map(({ who, ...f }) => JSON.stringify({ ...f, who: who.map(a => Object.values(a)) })).join('\n') + '\n');
        writeFileSync(join(dir, 'report.txt'), said);
        console.log(`${n}\n${said}${dir}`);
        const name = (i: number): string => `${String(i + 1).padStart(2, '0')}-${all[i].v.room.toString(16).padStart(2, '0')}`;
        all.forEach(({ v, found }, i) => writeFileSync(join(dir, `${name(i)}.png`), pngOf(chart(v, found))));
        if (kind === 'none') continue;
        if (kind === 'film') { await film(n, dir, all); continue; }
        const at = all.map(({ v, found }) => [...new Set([...evenly(v, every), ...found.slice(0, 6).map(f => Math.round((f.n + f.to) / 2))])].sort((a, b) => a - b));
        const shots = await shoot(n, at.flat(), ['game', 'bones']);
        all.forEach(({ v }, i) => {
            for (let part = 0; part * ROWS < at[i].length; part++) {        // more on one picture and nobody sees a hole any more
                const some = at[i].slice(part * ROWS, part * ROWS + ROWS), p = sheet(shots, some, k => { const f = v.frames.find(q => q.n === k)!; return `FRAME ${k}   2D AT ${f.scroll}   3D CAMERA AT HEIGHT ${f.level.toFixed(0)}, MIDDLE ${f.size[3].toFixed(2)}`; });
                writeFileSync(join(dir, `${name(i)}-pictures-${part + 1}.png`), pngOf(p));
            }
        });
    }
}

/** A page to play the scene on: the game, ours and the skeleton beside each other, below them the heights with a line at the frame one sees. */
async function film(scene: string, dir: string, all: { v: Visit; found: Finding[] }[]): Promise<void> {
    const at = all.flatMap(({ v }) => v.frames.filter(f => f.n % 6 === 0).map(f => f.n)), shots = await shoot(scene, at, ['game', 'bones']);
    mkdirSync(join(dir, 'film'), { recursive: true });
    const kept = at.filter(n => shots.has(n));
    for (const n of kept) { const p = canvas(3 * 518 - 6, 448, SURFACE); ['2d', 'game', 'bones'].forEach((view, c) => put(p, shots.get(n)![view], c * 518, 0)); writeFileSync(join(dir, 'film', `${n}.png`), pngOf(p)); }
    const info = all.map(({ v, found }, i) => ({ room: v.room.toString(16).padStart(2, '0'), from: v.frames[0].n, to: v.frames.at(-1)!.n, chart: `${String(i + 1).padStart(2, '0')}-${v.room.toString(16).padStart(2, '0')}.png`, found: found.map(f => ({ n: f.n, to: f.to, text: `${f.kind}, ${f.who}: ${f.text}` })) }));
    writeFileSync(join(dir, 'film.html'), `<!doctype html><meta charset="utf-8"><title>${scene}</title><style>body{background:#191919;color:#efefef;font:14px system-ui;margin:12px;max-width:1560px}img{width:100%;display:block;image-rendering:pixelated}#row{display:flex;gap:8px;align-items:center;margin:8px 0}input{flex:1}button,select{font:inherit}#chart{position:relative;max-width:1180px}#now{position:absolute;top:0;bottom:0;width:1px;background:#efefef}li{cursor:pointer}</style>
<div>The game, 3D, skeleton</div><img id="pic" alt=""><div id="row"><button id="go">Play</button><select id="visit" aria-label="Room"></select><input id="at" type="range" min="0" aria-label="Frame"><span id="say"></span></div><div id="chart"><img id="plot" alt="Heights"><div id="now"></div></div><ul id="found"></ul>
<script>const frames=${JSON.stringify(kept)},visits=${JSON.stringify(info)};const $=i=>document.getElementById(i);let k=0,timer=0,shown=-1;$('at').max=frames.length-1;visits.forEach((v,i)=>$('visit').add(new Option('room '+v.room+', '+v.from,i)));
function show(){const n=frames[k],i=visits.findIndex(v=>n>=v.from&&n<=v.to),v=visits[i];$('pic').src='film/'+n+'.png';$('at').value=k;$('say').textContent='frame '+n;if(i!==shown){shown=i;$('visit').value=i;$('plot').src=v.chart;$('found').replaceChildren(...v.found.map(f=>{const l=document.createElement('li');l.textContent=f.n+' to '+f.to+'  '+f.text;l.onclick=()=>jump(f.n);return l}))}$('now').style.left=(70+(n-v.from)/Math.max(1,v.to-v.from)*920)/1180*100+'%'}
function jump(n){k=Math.max(0,frames.findIndex(f=>f>=n));show()}$('at').oninput=e=>{k=+e.target.value;show()};$('visit').onchange=e=>jump(visits[e.target.value].from);$('go').onclick=()=>{if(timer){clearInterval(timer);timer=0}else timer=setInterval(()=>{k=(k+1)%frames.length;show()},100);$('go').textContent=timer?'Stop':'Play'};
addEventListener('keydown',e=>{const d={ArrowLeft:-1,ArrowRight:1}[e.key];if(d&&e.target.tagName!=='INPUT'){k=Math.max(0,Math.min(frames.length-1,k+d));show()}});show()</script>`);
    console.log(join(dir, 'film.html'));
}

async function main(argv: string[]): Promise<void> {
    const names: string[] = [], opt: Record<string, string> = {};
    for (let i = 1; i < argv.length; i++) if (argv[i] === '--states') opt.states = '1'; else if (argv[i].startsWith('--')) opt[argv[i].slice(2)] = argv[++i]; else names.push(argv[i]);
    if (argv[0] === 'record') {
        const bad = names.find(n => !SCENES[n]);
        if (bad) throw new Error(`${bad}: one of ${Object.keys(SCENES).join(', ')}`);
        await record(names.length ? names : Object.keys(SCENES), opt);
    } else if (argv[0] === 'look' && SCENES[names[0]] && names[1]) {
        const at = names[1].split(',').map(Number), out = opt.out ?? 'look', shots = await shoot(names[0], at, ['game', 'bones'], join(HOME, out));
        for (let k = 0; k * ROWS < at.length; k++) { const file = join(HOME, `${out}${k ? `-${k + 1}` : ''}.png`); writeFileSync(file, pngOf(sheet(shots, at.slice(k * ROWS, k * ROWS + ROWS), n => `FRAME ${n}`))); console.log(file); }
    } else if (argv[0] === 'report' && names[0]) {
        for (const from of [names[0], ...(opt.against ? [opt.against] : [])]) for (const scene of readdirSync(join(HOME, from)).filter(s => SCENES[s]))
            console.log(`${from}, ${scene}\n${report(visits(parseTrack(readFileSync(join(HOME, from, scene, 'track.jsonl'), 'utf8'))).map(v => ({ v, found: findings(v) })))}`);
    } else console.log(readFileSync(import.meta.filename, 'utf8').split('\n').filter(l => l.startsWith('//')).map(l => l.slice(3)).join('\n'));
}

if (process.argv[1] === import.meta.filename) await main(process.argv.slice(2)).catch(e => { console.error((e as Error).message); process.exitCode = 1; });
