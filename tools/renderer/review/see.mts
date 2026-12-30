// Looks at the body of a room from anywhere: the game's camera, straight from above, or from any side. For every dot of the picture it says which triangle one sees there.
import type { Body } from './body.mts';

/** A picture: per dot the triangle one sees (-1: none) and how far away it is. */
export type Seen = { w: number; h: number; tri: Int32Array; far: Float32Array };
/** Where a corner lies in the picture, and how far away. */
export type Look = (x: number, y: number, z: number, out: Float32Array, i: number) => void;

/** The game's camera over a place of the map (M3dProject in src/soe_maps3d_raster.c). `level`: the floor that is seen at its own size. */
export const camera = (cx: number, cz: number, level: number, w: number, h: number, distance = 600): Look => (x, y, z, out, i) => {
    const toward = y + z - 2 * level - (cz - level), s = distance / Math.max(1, distance - toward);
    out[i] = w / 2 + s * (x - cx), out[i + 1] = h / 2 + s * (z - y - (cz - level)), out[i + 2] = distance - toward;
};
/** As the game draws it, the whole room: a point lies at row z - y. */
export const drawn: Look = (x, y, z, out, i) => { out[i] = x, out[i + 1] = z - y, out[i + 2] = 8192 - y - z; };
/** Straight from above, `step` map dots a dot. */
export const above = (step: number): Look => (x, y, z, out, i) => { out[i] = x / step, out[i + 1] = z / step, out[i + 2] = 8192 - y; };
/** From any side, without perspective: `turn` degrees to the east, `down` degrees from level. */
export function side(cx: number, cy: number, cz: number, turn: number, down: number, zoom: number, w: number, h: number): Look {
    const t = turn * Math.PI / 180, d = down * Math.PI / 180, ct = Math.cos(t), st = Math.sin(t), cd = Math.cos(d), sd = Math.sin(d);
    return (x, y, z, out, i) => {
        const dx = x - cx, dy = y - cy, dz = z - cz, across = dx * ct - dz * st, deep = dx * st + dz * ct;
        out[i] = w / 2 + across * zoom, out[i + 1] = h / 2 + (deep * sd - dy * cd) * zoom, out[i + 2] = 8192 - (deep * cd + dy * sd);
    };
}

export function see(b: Body, look: Look, w: number, h: number, only?: (texture: number, triangle: number) => boolean): Seen {
    const n = b.triangles * 3, p = new Float32Array(n * 3), v = b.at, tri = new Int32Array(w * h).fill(-1), far = new Float32Array(w * h).fill(1e9);
    for (let i = 0; i < n; i++) look(v[i * 6], v[i * 6 + 1], v[i * 6 + 2], p, i * 3);
    for (let t = 0; t < b.triangles; t++) {
        if (only && !only(b.meshOf[t], t)) continue;
        const a = t * 9, x0 = p[a], y0 = p[a + 1], x1 = p[a + 3], y1 = p[a + 4], x2 = p[a + 6], y2 = p[a + 7];
        const left = Math.max(0, Math.ceil(Math.min(x0, x1, x2) - 0.5)), right = Math.min(w - 1, Math.floor(Math.max(x0, x1, x2) - 0.5)), top = Math.max(0, Math.ceil(Math.min(y0, y1, y2) - 0.5)), bottom = Math.min(h - 1, Math.floor(Math.max(y0, y1, y2) - 0.5));
        if (left > right || top > bottom) continue;
        const area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
        if (Math.abs(area) < 1e-6) continue;
        const inv = 1 / area, tex = b.textures[b.meshOf[t]], c = t * 18, u0 = v[c + 3], v0 = v[c + 4], du1 = v[c + 9] - u0, dv1 = v[c + 10] - v0, du2 = v[c + 15] - u0, dv2 = v[c + 16] - v0, d0 = p[a + 2], dd1 = p[a + 5] - d0, dd2 = p[a + 8] - d0;
        for (let y = top; y <= bottom; y++) for (let x = left; x <= right; x++) {
            const fx = x + 0.5 - x0, fy = y + 0.5 - y0, k1 = (fx * (y2 - y0) - (x2 - x0) * fy) * inv, k2 = ((x1 - x0) * fy - fx * (y1 - y0)) * inv;
            if (k1 < -1e-4 || k2 < -1e-4 || k1 + k2 > 1.0001) continue;
            const d = d0 + k1 * dd1 + k2 * dd2, o = y * w + x;
            if (d >= far[o] - 0.02) continue;
            const u = Math.floor(u0 + k1 * du1 + k2 * du2 + 1e-3 - tex.x), r = Math.floor(v0 + k1 * dv1 + k2 * dv2 + 1e-3 - tex.y);
            if (u < 0 || r < 0 || u >= tex.w || r >= tex.h || !tex.dots[r * tex.w + u]) continue;
            far[o] = d, tri[o] = t;
        }
    }
    return { w, h, tri, far };
}

/** The point of its triangle a dot shows: x, y, z, u, v, and the shade the mesh gives it. */
export function pointAt(b: Body, look: Look, t: number, px: number, py: number): [number, number, number, number, number, number] {
    const p = new Float32Array(9), v = b.at, c = t * 18;
    for (let k = 0; k < 3; k++) look(v[c + k * 6], v[c + k * 6 + 1], v[c + k * 6 + 2], p, k * 3);
    const area = (p[3] - p[0]) * (p[7] - p[1]) - (p[6] - p[0]) * (p[4] - p[1]), fx = px + 0.5 - p[0], fy = py + 0.5 - p[1], k1 = (fx * (p[7] - p[1]) - (p[6] - p[0]) * fy) / area, k2 = ((p[3] - p[0]) * fy - fx * (p[4] - p[1])) / area;
    return [0, 1, 2, 3, 4, 5].map(k => v[c + k] + k1 * (v[c + 6 + k] - v[c + k]) + k2 * (v[c + 12 + k] - v[c + k])) as [number, number, number, number, number, number];
}

/** The colours of a picture as 0xAARRGGBB, without the room's lights; shaded: with the shade the mesh has of its own. */
export function paint(b: Body, look: Look, s: Seen, shaded = false): Uint32Array {
    const out = new Uint32Array(s.w * s.h);
    for (let i = 0; i < out.length; i++) {
        const t = s.tri[i];
        if (t < 0) continue;
        const [, , , u, v, light] = pointAt(b, look, t, i % s.w, Math.floor(i / s.w)), tex = b.textures[b.meshOf[t]];
        out[i] = tex.dots[Math.min(tex.h - 1, Math.max(0, Math.floor(v + 1e-3 - tex.y))) * tex.w + Math.min(tex.w - 1, Math.max(0, Math.floor(u + 1e-3 - tex.x)))];
        if (shaded && light < 1) { const c = out[i], k = Math.max(0, light); out[i] = (c & 0xFF000000 | (c >> 16 & 255) * k << 16 | (c >> 8 & 255) * k << 8 | (c & 255) * k) >>> 0; }
    }
    return out;
}
