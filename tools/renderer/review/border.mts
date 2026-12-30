// Does the wall stand where the way ends? The game's collision says where somebody has to stop, the body where the wall begins: between the two there is no strip of floor, and nobody walks into the
// wall's mesh (the owner's question, docs/3d/reviewing.md).
import { NODE, PART, type Body } from './body.mts';
import { patches, planOf, rims, type Finding, type Plan, type Rect } from './checks.mts';
import { above, drawn, see } from './see.mts';

export const SIDES = ['north', 'east', 'south', 'west'] as const;
const STEP = [[0, -1], [1, 0], [0, 1], [-1, 0]], FAR = 16, RISES = 12, FALLS = 10, OWN = new Set([0, 2, 7]);      // the back layer, huts and faces; sides that nobody painted are only seen where nothing else is
/** Per side and node of the plan: how many pixels of level ground lie between the end of the way and the wall; -1: the way does not end there, or at no wall. */
export type Gaps = { p: Plan; gap: Int16Array[]; inside: Uint8Array };

export function gapsOf(b: Body, reached: Uint8Array): Gaps {
    const p = planOf(b, reached), { w, h } = p, bone = (t: number): boolean => b.part[t] === PART.bone, bare = see(b, above(NODE), w, h, (_, t) => bone(t));
    const high = (s: typeof bare, i: number): number => s.tri[i] >= 0 ? 8192 - s.far[i] : NaN, gap = SIDES.map(() => new Int16Array(w * h).fill(-1)), inside = new Uint8Array(b.map.w * b.map.h);
    for (let i = 0; i < p.walk.length; i++) {
        if (!p.walk[i]) continue;
        const x = i % w, z = Math.floor(i / w), level = p.level[i], row = z * NODE - level;
        if (row < 8 || row >= b.h - 8 || x < 2 || x >= w - 2) continue;
        STEP.forEach(([dx, dz], d) => {
            if (p.walk[i + dz * w + dx]) return;
            for (let k = 1; k <= FAR; k++) {
                const o = (z + dz * k) * w + x + dx * k, to = row + dz * k * NODE;
                if (x + dx * k < 0 || x + dx * k >= w || to < 0 || to >= b.h || o >= p.walk.length || p.walk[o] || high(bare, o) < level - FALLS) return;
                if (high(bare, o) >= level + RISES) { gap[d][i] = (k - 1) * NODE; return; }
                if (p.tri[o] >= 0 && !bone(p.tri[o]) && p.top[o] > level + 8) return;      // a thing stands there
            }
        });
    }
    // What one sees at his feet: the back layer never hides him, so whoever stands before a raised piece of it is pasted onto the wall. The front layer does; below an arch his feet are on the floor.
    const s = see(b, drawn, b.w, b.h, (mesh, t) => OWN.has(mesh) && bone(t)), rim = rims(b);
    for (let i = 0; i < inside.length; i++) {
        const dot = (Math.floor(i / b.map.w) * NODE + 2) * b.w + i % b.map.w * NODE + 2, y = Math.floor(dot / b.w);
        if (reached[i] && !b.map.cover[i] && y >= 8 && y < b.h - 8 && s.tri[dot] >= 0 && (8192 - s.far[dot] - y - 0.5) / 2 > rim[i] + 8) inside[i] = 1;
    }
    return { p, gap, inside };
}

/** A strip counts from here on, per side. In the south one stops 8 pixels before what is painted there, everywhere in the game. */
const STRIP = [16, 16, 24, 16], WIDE = 32, FARTHEST = 48;
/** In the picture's rows, from nodes of the plan. */
function boxes(p: Plan, patch: number[]): { at: Rect; ground: Rect } {
    let x0 = 1e9, x1 = 0, z0 = 1e9, z1 = 0, r0 = 1e9, r1 = -1e9;
    for (const i of patch) { const x = i % p.w * NODE, z = Math.floor(i / p.w) * NODE, r = z - p.level[i]; x0 = Math.min(x0, x), x1 = Math.max(x1, x + NODE), z0 = Math.min(z0, z), z1 = Math.max(z1, z + NODE), r0 = Math.min(r0, r), r1 = Math.max(r1, r + NODE); }
    return { at: [x0, r0, x1 - x0, r1 - r0].map(Math.round) as Rect, ground: [x0, z0, x1 - x0, z1 - z0] };
}

export function borders(b: Body, reached: Uint8Array): Finding[] {
    const { p, gap, inside } = gapsOf(b, reached), { w, h } = p, out: Finding[] = [], many = (a: Uint8Array): number => a.reduce((n, v) => n + (v ? 1 : 0), 0);
    // Rooms only a script walks through have no collision at their houses: nobody gets there, so it says nothing.
    const staged = many(inside) > many(reached) * 0.1;
    for (const patch of patches(b.map.w, b.map.h, i => inside[i] === 1)) {
        const xs = patch.map(i => i % b.map.w * NODE), ys = patch.map(i => Math.floor(i / b.map.w) * NODE), x = Math.min(...xs), y = Math.min(...ys), at: Rect = [x, y, Math.max(...xs) - x + NODE, Math.max(...ys) - y + NODE], ground = at;
        if (patch.length < 16 || Math.min(at[2], at[3]) < 8) continue;
        out.push({ rule: 'border', at, ground, size: patch.length * NODE * NODE, from: 0, to: 0, severity: staged ? 'C' : patch.length >= 48 ? 'A' : 'B', stand: [at[0] + (at[2] >> 1), at[1] + (at[3] >> 1)], says: `one stands on the mesh of a wall: in ${patch.length} spots of the way what one sees at his feet is a wall, not the floor. The wall has to begin where the way ends` });
    }
    gap.forEach((g, d) => {
        // An edge is a line of nodes, and stairs in it where the wall runs aslant: nodes that touch at a corner belong together.
        const is = (i: number): boolean => g[i] >= STRIP[d] && g[i] <= FARTHEST, seen = new Set<number>();
        for (let s = 0; s < g.length; s++) {
            if (seen.has(s) || !is(s)) continue;
            const line = [s];
            seen.add(s);
            for (let k = 0; k < line.length; k++) for (let dz = -2; dz <= 2; dz++) for (let dx = -2; dx <= 2; dx++) { const o = line[k] + dz * w + dx; if (o >= 0 && o < g.length && !seen.has(o) && is(o)) seen.add(o), line.push(o); }
            const { at, ground } = boxes(p, line), long = Math.max(at[2], at[3]);
            if (long < WIDE || line.length * NODE < WIDE) continue;
            const far = line.map(i => g[i]).sort((a, c) => a - c)[line.length >> 1];
            out.push({ rule: 'border', at, ground, size: line.length * NODE * far, from: 0, to: far, severity: long >= 64 && far >= STRIP[d] ? 'B' : 'C', stand: [at[0] + (at[2] >> 1), at[1] + (at[3] >> 1)],
                says: `the way ends, and the ${SIDES[d]}ern wall begins only ${far} pixels further on, ${long} long: a strip of floor nobody gets to. Is it painted as floor, or does the wall stand too far away?` });
        }
    });
    return out;
}
