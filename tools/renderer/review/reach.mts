// Where somebody gets to in a room: from its doors and from where the state has the Boy, by the game's own collision, from plane to plane. The floor behind a wall that nobody
// closed, since nobody comes there, is no place to look at.
import { existsSync, readFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { closed } from '../passages.mts';
import { places, reachable } from '../survey.mts';
import { NODE, type Body } from './body.mts';

type Edge = { targetMap: number; tileX: number; tileY: number };
let edges: Edge[] | undefined;
/** Where the doors of the whole game put him in this room, in pixels: from everscript-vscode's door graph (EVERSCRIPT names the folder; `npm run door:graph` there makes it). */
function doors(room: number): [number, number][] {
    if (!edges) { const file = join(resolve(process.env.EVERSCRIPT ?? '../everscript-vscode'), 'out/door-graph.json'); edges = existsSync(file) ? (JSON.parse(readFileSync(file, 'utf8')) as { edges: Edge[] }).edges : []; }
    return edges.filter(e => e.targetMap === room && e.tileX > 0).map(e => [e.tileX * 8, e.tileY * 8]);
}

/** The nodes of the picture he gets to. Walking onto a tile puts him on its plane, unless it is open to both (docs/renderer/terraces.md). */
export function flood(m: Body['map'], from: [number, number][]): Uint8Array {
    const { w, h, words } = m, cw = w / 4, on = new Uint8Array(w * h), todo: [number, number][] = [], word = (i: number): number => words[(Math.floor(i / w) >> 2) * cw + (i % w >> 2)];
    const enter = (i: number, plane: number): void => {
        const v = word(i);
        if (closed(v, plane, (i % w & 3) * NODE + 2, (Math.floor(i / w) & 3) * NODE + 2)) return;
        const now = v & 0x40 ? plane : v >> 4 & 3;
        if (on[i] >> now & 1) return;
        on[i] |= 1 << now, todo.push([i, now]);
    };
    for (const [x, y] of from) {
        // A door puts him beside the floor now and then, and he walks in: the nearest open spots.
        let best = 1e9;
        const near: number[] = [], nx = Math.floor(x / NODE), ny = Math.floor(y / NODE);
        for (let j = -10; j <= 10; j++) for (let i = -10; i <= 10; i++) {
            const at = (ny + j) * w + nx + i, far = i * i + j * j;
            if (nx + i < 0 || nx + i >= w || ny + j < 0 || ny + j >= h || !m.walk[at] || far > best) continue;
            if (far < best) near.length = 0, best = far;
            near.push(at);
        }
        for (const at of near) for (let p = 0; p < 4; p++) enter(at, p);
    }
    for (let k = 0; k < todo.length; k++) { const [i, p] = todo[k], x = i % w; for (const o of [x ? i - 1 : -1, x + 1 < w ? i + 1 : -1, i - w, i + w]) if (o >= 0 && o < on.length) enter(o, p); }
    return on;
}

const kept = new WeakMap<Body, Uint8Array>();
export function gotTo(b: Body): Uint8Array {
    const old = kept.get(b);
    if (old) return old;
    const on = flood(b.map, [...doors(b.room), ...b.him[0] >= 0 ? [b.him] : []]), wide = (a: Uint8Array): number => a.reduce((n, v) => n + (v ? 1 : 0), 0), all = reachable(b.map);
    // No door known, or one that leads into a wall: then every large floor counts.
    const got = wide(on) >= wide(all) * 0.05 ? on : all;
    kept.set(b, got);
    return got;
}

/** Spots to look from: one in each square of `step` pixels, and those along the borders, as survey.mts takes them. */
export const standing = (b: Body, reached: Uint8Array, step: number): { x: number; y: number }[] => places({ ...b.map, walk: Uint8Array.from(reached, v => v ? 1 : 0) }, step);
