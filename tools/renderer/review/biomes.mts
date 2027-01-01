// What the reviewer holds a room to. A room's folder (docs/3d/rooms/<room>/room.json) names its biome and tags; a biome has rules, a tag adds some or takes some away. A rule either
// measures the room's bones (bones.mts) or is a question for whoever looks at the picture. In prose, with the owner's words behind them: docs/3d/biomes.md.
import { closedBy, grown, hit, type Bones, type Rect, type Thing } from './bones.mts';
import type { Finding } from './checks.mts';

/** `wall`: set into a wall or hung on it, as a door is: one piece with it is right. */
export type Placed = { what: string; at?: Rect[]; states?: string[]; wall?: true };
export type Page = {
    room: string; says: string; biome: string; tags: string[];
    /** Where its walls end, and the floors one walks on: heights above the room's zero. */
    walls: number[]; floors: number[]; widgets: Placed[]; decoration: Placed[];
    /** The program that builds its walls (tools/renderer/rooms/<mesh>.mts), and the room that is nearly the same: both have the same biome, tags, walls, floors and program. `unlike`: what differs all the same, and why. */
    mesh?: string; twin?: { of: string; by: 'mirrored' | 'as is'; unlike?: Partial<Record<'biome' | 'tags' | 'walls' | 'floors' | 'mesh', string>> };
    /** Where the mod takes a piece of the room for the wrong part, and rules this room is not held to. */
    parts?: { is: 'bone' | 'decoration' | 'widget' | 'roof'; at?: Rect[]; why: string }[]; except?: { rule: string; why: string }[];
};
/** `changes`: how many states its objects can be brought into, `looked`: in how many it was measured (objects.mts); without them nobody asked. */
export type More = { changes?: number; looked?: number };
export type Room = { bones: Bones; findings: Finding[]; page: Page; has: (tag: string) => boolean; more: More };
/** `ok`: null when nothing in the room can tell. `is`: what was measured, in words. `at`: where to look first. */
export type Verdict = { rule: string; ok: boolean | null; is: string; at?: Rect[]; why?: string };
/** `says`: how the room should be. `test`: measures it. Without one it is a question for the eye. */
export type Rule = { says: string; test?: (r: Room) => Omit<Verdict, 'rule'> };

const pc = (v: number): string => `${Math.round(v * 100)} %`, near = (list: [number, number][], to: number[], by: number): number => list.reduce((n, [v, s]) => n + (to.some(t => Math.abs(t - v) <= by) ? s : 0), 0);
const least = (share: number, limit: number, is: string): Omit<Verdict, 'rule'> => ({ ok: share >= limit, is: `${is} (at least ${pc(limit)})` });
const big = (list: Thing[]): Rect[] => list.sort((a, b) => b.area - a.area).slice(0, 5).map(t => t.at);
const NONE = { ok: null, is: 'nothing to measure' }, AREA = 24 * 256;        // square pixels of wall that say anything about a room
const SIDES = ['north', 'east', 'south', 'west'];

export const RULES: Record<string, Rule> = {
    closed: { says: 'No gap: nowhere does one look through a wall or between two pieces of the room.', test: ({ findings }) => { const f = findings.filter(q => q.rule === 'hole' && q.severity !== 'C'); return { ok: !f.length, is: f.length ? `${f.length} holes` : 'no hole', at: f.map(q => q.at) }; } },
    round: { says: 'The room is closed all round: where the floor ends there is a wall, a drop, a door or a thing, in the south as well.', test: ({ bones }) => {
        const open = bones.round.map((s, n) => ({ n, share: closedBy(s), all: s.wall + s.drop + s.open })).filter(s => s.all >= 16), bad = open.filter(s => s.share < 0.6);
        return open.length ? { ok: !bad.length, is: open.map(s => `${SIDES[s.n]} ${pc(s.share)}`).join(', ') + ' of the floor’s border closed (at least 60 % each)' } : NONE;
    } },
    upright: { says: 'Walls stand at 90°, all of them. No wedge, no slope that leads from the floor up to the wall’s top.', test: ({ bones, has }) => {
        const limit = has('stairs') ? 0.8 : 0.9, walls = bones.upright + bones.leans, share = has('built outdoors') ? bones.upright / (walls || 1) : bones.upright;
        return bones.area < AREA ? NONE : least(share, limit, `${pc(share)} of ${has('built outdoors') ? 'the walls' : 'what climbs'} upright, ${pc(bones.leans)} leans, ${pc(bones.slopes)} slopes`);
    } },
    square: { says: 'Walls look north, east, south or west, and meet in corners of 90°.', test: ({ bones }) => bones.area * bones.upright < AREA ? NONE : least(bones.square, 0.9, `${pc(bones.square)} of the upright walls`) },
    height: { says: 'All walls end at one height, or at the few its page names.', test: ({ bones, page, has }) => {
        const share = near(bones.rims, page.walls, 6);
        return !page.walls.length || !bones.rims.length || bones.area * bones.upright < AREA ? NONE : least(share, has('cliffs') ? 0.6 : 0.85, `${pc(share)} end at ${page.walls.join(', ')}; measured ${bones.rims.slice(0, 4).map(([h, s]) => `${h} (${pc(s)})`).join(', ')}`);
    } },
    floors: { says: 'One walks on the floors its page names, and each of them is there.', test: ({ bones, page, has }) => {
        const share = near(bones.floors, page.floors, 4), none = page.floors.filter(f => near(bones.floors, [f], 4) < 0.004);
        return !page.floors.length || !bones.floors.length ? NONE : { ok: share >= (has('stairs') ? 0.75 : 0.93) && !none.length, is: `${pc(share)} at ${page.floors.join(', ')}${none.length ? `; nobody gets to a floor at ${none.join(', ')}` : ''}; measured ${bones.floors.slice(0, 5).map(([h, s]) => `${h} (${pc(s)})`).join(', ')}` };
    } },
    relief: { says: 'The room is not flat: where the picture shows a cliff, a wall or a house, something rises.', test: ({ bones }) => ({ ok: bones.relief >= 24 && bones.area >= AREA, is: `the highest large wall ends ${Math.round(bones.relief)} above the lowest floor, ${Math.round(bones.area / 256)} tiles of wall and slope` }) },
    flat: { says: 'It is flat on purpose.', test: ({ bones }) => ({ ok: bones.area * (bones.upright + bones.leans) < AREA * 4, is: `${Math.round(bones.area * (bones.upright + bones.leans) / 256)} tiles of wall` }) },
    inclines: { says: 'Nature has mostly slopes: a bank, a thicket and a heap rise softly.', test: ({ bones }) => bones.area < AREA ? NONE : least(1 - bones.upright, 0.5, `${pc(1 - bones.upright)} of what climbs lies aslant`) },
    cliffs: { says: 'A cliff is a cliff: mostly upright, flat on top, equally high all along; it may lean, it is no ramp.', test: ({ bones }) => { const walls = bones.upright + bones.leans; return bones.area * walls < AREA ? { ok: false, is: 'no cliff in it' } : least(bones.upright / walls, 0.5, `${pc(bones.upright / walls)} of the steep faces are upright`); } },
    even: { says: 'A rock face is even: no crumpled paper, no saw teeth, no comb at the rim.', test: ({ findings }) => { const f = findings.filter(q => q.rule === 'crooked' && q.severity !== 'C'); return { ok: f.length < 3, is: `${f.length} crumpled places`, at: f.slice(0, 5).map(q => q.at) }; } },
    canopy: { says: 'Leaves hang above people’s heads, on a layer of their own that moves on its own; below them the ground goes on.', test: ({ bones, findings }) => {
        const f = findings.filter(q => q.rule === 'canopy' && q.severity !== 'C'), is = `${pc(bones.roof)} of the picture lies below leaves`;
        return f.length ? { ok: false, is: `${is}; in ${f.length} places they lie on the way beneath`, at: f.slice(0, 5).map(q => q.at) } : least(bones.roof, 0.05, is);
    } },
    carried: { says: 'Whoever walks is carried: on top of a bridge or a rock and below it, each on his own level, and nowhere does the floor jump.', test: ({ findings }) => {
        const f = findings.filter(q => (q.rule === 'tunnel' || q.rule === 'way') && q.severity !== 'C'); return { ok: !f.length, is: f.length ? `${f.length} places where it does not` : 'nobody falls', at: f.slice(0, 5).map(q => q.at) };
    } },
    objects: { says: 'What a script or a hand changes, a gourd, a door, a bridge, a wall that breaks, leaves the room whole: in every state, at once and for whoever comes back.', test: ({ findings, more }) => {
        const f = findings.filter(q => q.rule === 'object' && q.severity !== 'C');
        return more.changes === undefined ? { ok: null, is: 'not looked at' } : !more.changes ? NONE : { ok: !f.length, is: `${f.length} faults in ${more.looked} of ${more.changes} states`, at: f.slice(0, 5).map(q => q.at) };
    } },
    apart: { says: 'A widget is a body of its own: it touches the wall at most, it is not one piece with it.', test: ({ bones, page }) => {
        const doors = page.widgets.flatMap(w => w.wall ? w.at ?? [] : []), all = bones.widgets.reduce((n, t) => n + t.area, 0), stuck = bones.widgets.filter(t => t.area >= 200 && grown(t) && !doors.some(d => hit(d, t.at))), share = stuck.reduce((n, t) => n + t.area, 0) / (all || 1);
        return all < 1000 ? NONE : { ok: share <= 0.25, is: `${stuck.length} of ${bones.widgets.length} widgets, ${pc(share)} of their surface, are one piece with a wall (at most 25 %)`, at: share <= 0.25 ? [] : big(stuck) };
    } },
    stands: { says: 'A widget stands on ground nobody can walk on: it is as large as its red tiles, and its foot is on the floor.', test: ({ bones }) => {
        const low = bones.widgets.filter(t => t.area >= 400 && t.top - t.foot >= 12), all = low.reduce((n, t) => n + t.area, 0), off = low.filter(t => t.on < 0.2), share = off.reduce((n, t) => n + t.area, 0) / (all || 1);
        return all < 1000 ? NONE : { ok: share <= 0.4, is: `${off.length} of ${low.length} widgets stand mostly on open floor (${pc(share)} of their surface, at most 40 %)`, at: share <= 0.4 ? [] : big(off) };
    } },
    there: { says: 'Every widget its page names is there, as a body of its own.', test: ({ bones, page }) => {
        const placed = page.widgets.flatMap(w => (w.at ?? []).map(at => ({ what: w.what, at, wall: w.wall }))), of = (at: Rect) => placed.find(n => n.at.join() === at.join());
        const gone = bones.missed.filter(m => !(of(m.at)?.wall && m.is === 'part of the wall')), says = gone.map(m => `${of(m.at)?.what ?? 'widget'} at ${m.at.slice(0, 2).join(',')}: ${m.is}`);
        return placed.length ? { ok: !gone.length, is: gone.length ? `${says.slice(0, 4).join('; ')}${says.length > 4 ? `; and ${says.length - 4} more` : ''}` : `all ${placed.length} found`, at: gone.map(m => m.at) } : NONE;
    } },
    bare: { says: 'Without decoration and widgets the room is still whole: plain floor and plain walls, nothing torn.' },
    doors: { says: 'A door, an arch and a hidden way are openings one looks into, and the floor goes through them on one level.' },
    thing: { says: 'Every gourd, pot, chest, pillar and torch looks like its kind in every other room.' },
    houses: { says: 'A house is a cuboid with a roof: front, back and both sides, in one line with its neighbours. Who stands behind it is hidden by it.' },
    hedges: { says: 'A hedge is a full cube, rather higher than drawn: nobody may think one can step over it.' },
    trees: { says: 'A tree is one thing, trunk and crown together, with a foot on the ground. A wood ends in leaves, never in a straight line.' },
    water: { says: 'Water is one even level below its bank, and a wall beside it goes on below the surface.' },
    lava: { says: 'Lava and its crust are one level. Pools are small pits, nearly full, with upright edges.' },
    sand: { says: 'Sand is open and rises in low dunes. Stones lie on it, nothing floats.' },
    endless: { says: 'The ground has no end: no border, no jump and no flat strip where it starts over.' },
    platforms: { says: 'A platform has a rim, a side and something that carries it. Below it lies nothing but the depth.' },
    stairs: { says: 'A flight of stairs is one even slope that meets both its floors, with a side and a banister.' },
    storeys: { says: 'Who falls from an upper floor falls: the room below goes on under its edge, and light falls down, not up.' },
    pit: { says: 'A pit is a hole with upright walls, closed all round, in a floor that stays level up to its rim.' },
    pipes: { says: 'A pipe is round, a half pipe a thin round shell with a riveted strip on each side. Every end is joined to something.' },
    columns: { says: 'A column is round, whole from foot to capital, and free of the wall behind it.' },
    machines: { says: 'A machine is a body off the wall. A screen or a lamp is a light while it is on.' },
    windows: { says: 'Light falls through a window in the shape of its panes, and all windows of a wall throw it on one level.' },
    beam: { says: 'A lifting beam is light that stands free, no part of the wall behind it.' },
    bridge: { says: 'A bridge has a floor, an underside and posts or arches, and one looks through below it.' },
    parallax: { says: 'What is far away stands behind the room and moves slower: sky, clouds, the town below.' },
    several: { says: 'Each room of the map is whole by itself. The collision says which places are one room: where nobody can walk from one to the other, no wall and no lid joins them, only the level black ground of the map lies between.' },
    boss: { says: 'The creature stands out from the room in several depths, and the ground one fights on is clear.' },
    dark: { says: 'It is as dark as in 2D and no darker: one still sees where a wall stands.' },
};

/** Where a room's page says that widgets stand. */
export const placedAt = (p: Page): Rect[] => p.widgets.flatMap(w => w.at ?? []);

/** `built`: people made it, so a wall that is not upright is a fault (checks.mts). */
export type Biome = { says: string; built: boolean; rules: string[] };
/** Asked of every place somebody walks in. */
const THINGS = ['carried', 'objects', 'apart', 'stands', 'there', 'thing'];
export const BIOMES: Record<string, Biome> = {
    indoor: { says: 'A room somebody built: a hollow cuboid cut into stone, open at the top.', built: true, rules: ['closed', 'round', 'upright', 'square', 'height', 'floors', ...THINGS, 'doors', 'bare'] },
    cave: { says: 'A hollow in the rock: closed all round like a room, but round and uneven.', built: false, rules: ['closed', 'round', 'height', 'floors', 'even', ...THINGS, 'doors', 'bare'] },
    volcano: { says: 'Rock, crust and lava.', built: false, rules: ['closed', 'cliffs', 'height', 'floors', 'even', ...THINGS, 'lava', 'doors', 'bare'] },
    jungle: { says: 'Flat earth between thickets below a roof of leaves.', built: false, rules: ['closed', 'inclines', 'floors', 'even', ...THINGS, 'trees', 'bare'] },
    forest: { says: 'Paths between trees and undergrowth, often beside rock or water.', built: false, rules: ['closed', 'relief', 'inclines', 'floors', 'even', ...THINGS, 'trees', 'bare'] },
    swamp: { says: 'Dark water, islets and planks.', built: false, rules: ['closed', 'inclines', 'floors', 'even', ...THINGS, 'water', 'bare'] },
    desert: { says: 'Sand and rock under the open sky.', built: false, rules: ['closed', 'relief', 'floors', 'even', ...THINGS, 'sand', 'bare'] },
    coast: { says: 'A shore below a cliff.', built: false, rules: ['closed', 'relief', 'floors', 'even', ...THINGS, 'water', 'bare'] },
    town: { says: 'Buildings, streets and courts under the open sky: full cuboids on level ground.', built: true, rules: ['closed', 'relief', 'upright', 'square', 'floors', ...THINGS, 'houses', 'doors', 'bare'] },
    garden: { says: 'A lawn with hedges and bushes somebody keeps.', built: true, rules: ['closed', 'relief', 'upright', 'height', 'floors', 'hedges', ...THINGS, 'trees', 'bare'] },
    scaffold: { says: 'Platforms, bridges and stairs high above the ground.', built: true, rules: ['closed', 'relief', 'floors', 'platforms', ...THINGS.filter(r => r !== 'stands'), 'bare'] },
    picture: { says: 'A picture for a scene, no room.', built: false, rules: ['closed'] },
    test: { says: 'The makers’ own test.', built: false, rules: ['closed', 'flat'] },
};

export type Tag = { says: string; adds?: string[]; drops?: string[] };
export const TAGS: Record<string, Tag> = {
    hall: { says: 'one large room rather than many small ones' },
    maze: { says: 'many ways between blocks of the same height' },
    several: { says: 'several rooms on one map', adds: ['several'] },
    garden: { says: 'a garden before the house' },
    hut: { says: 'a round straw hut, from outside or inside', drops: ['square'] },
    'cut-away': { says: 'the southern wall is cut away on purpose, to look inside', drops: ['height', 'round'] },
    stairs: { says: 'floors joined by stairs or ramps', adds: ['stairs'] },
    storeys: { says: 'two floors or more, one above or beside the other', adds: ['storeys', 'floors'] },
    tower: { says: 'far higher than wide' },
    cliffs: { says: 'rock faces', adds: ['cliffs', 'height', 'relief'], drops: ['inclines'] },
    cave: { says: 'a cave in it, or caves only' },
    pit: { says: 'holes, a shaft or a chasm', adds: ['pit'] },
    canopy: { says: 'leaves or crowns overhead', adds: ['canopy'] },
    parallax: { says: 'something far away that moves slower', adds: ['parallax'] },
    endless: { says: 'the map starts over at its borders', adds: ['endless'], drops: ['relief'] },
    water: { says: 'a river, a lake, a basin, the sea', adds: ['water'] },
    lava: { says: 'lava', adds: ['lava'] },
    bridge: { says: 'a bridge or planks one walks on', adds: ['bridge'] },
    pipes: { says: 'pipes one walks in or beside', adds: ['pipes'] },
    columns: { says: 'pillars or columns', adds: ['columns'] },
    machines: { says: 'machines, consoles, screens', adds: ['machines'] },
    windows: { says: 'windows that throw light', adds: ['windows'] },
    beam: { says: 'a lifting beam', adds: ['beam'] },
    ring: { says: 'a launch ring' },
    bones: { says: 'bones, ribs and skulls' },
    giant: { says: 'a creature as large as a house, alive or dead' },
    ship: { says: 'a ship' },
    camp: { says: 'tents and seats' },
    boss: { says: 'the place of one great fight', adds: ['boss'] },
    scene: { says: 'seen in a scene only: one place to stand, one view' },
    dark: { says: 'nearly black in 2D too', adds: ['dark'] },
    night: { says: 'by night: no sun' },
    flat: { says: 'flat on purpose', adds: ['flat'], drops: ['upright', 'square', 'height', 'round', 'relief', 'inclines', 'even', 'doors'] },
};

/** The rules a room is held to, in the order in which one should ask them. */
export function rulesOf(p: Page): string[] {
    const tags = p.tags.map(t => TAGS[t]).filter(Boolean), drops = new Set(tags.flatMap(t => t.drops ?? [])), wanted = new Set([...BIOMES[p.biome]?.rules ?? [], ...tags.flatMap(t => t.adds ?? [])]);
    return Object.keys(RULES).filter(r => wanted.has(r) && !drops.has(r));
}
/** Every rule of the room that can be measured. What its page excuses is right, and says why. */
export function judge(bones: Bones, findings: Finding[], page: Page, more: More = {}): Verdict[] {
    const has = (t: string): boolean => page.tags.includes(t) || (t === 'built outdoors' && page.biome !== 'indoor');
    return rulesOf(page).flatMap(rule => {
        const test = RULES[rule].test, sorry = page.except?.find(e => e.rule === rule);
        if (!test) return [];
        const v = test({ bones, findings, page, has, more });
        return [{ rule, ...v, ...sorry && v.ok === false ? { ok: true, why: sorry.why } : {} }];
    });
}
/** What only an eye can tell. */
export const questions = (p: Page): string[] => rulesOf(p).filter(r => !RULES[r].test);
