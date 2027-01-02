// Which cells of a room are canopy, asked of the tile book (docs/3d/tiles/, `is: canopy`) and of nobody else: what one drawing is, it is in every room that has it.
import type { Decoder } from '../decoder.mts';
import { graphicOf } from '../scene.mts';
import { entries } from '../tiles/book.mts';
import { namer } from '../tiles/facts.mts';

/** Per cell, row by row: bit 0, the front layer's graphic is canopy; bit 1, the back layer's. `room`: as the decoder's applyObjectStates gives it. */
export function canopyOf(d: Decoder, room: { header: { widthTiles: number; heightTiles: number }; layer1VramWords: number[][]; layer2VramWords: number[][] }, folder?: string): Uint8Array {
    const book = entries(folder), name = namer(d), { widthTiles: w, heightTiles: h } = room.header, out = new Uint8Array(w * h);
    const is = (word: number): boolean => book.get(name(graphicOf(room, word)))?.is === 'canopy';
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) out[y * w + x] = +is(room.layer1VramWords[y][x]) | +is(room.layer2VramWords[y][x]) << 1;
    // The inside of a thick limb is a cell of one dark colour, which is anything elsewhere: on the front layer, in the same colours and between pieces of canopy it belongs to them.
    const word = (i: number): number => i < 0 || i >= w * h ? -1 : room.layer1VramWords[i / w | 0][i % w], plain = (i: number): boolean => word(i) >= 0 && !!(word(i) & 0x2000) && book.get(name(graphicOf(room, word(i))))?.thing === 'common/plain-colour';
    for (let more = true; more;) { more = false; for (let i = 0; i < w * h; i++) if (!(out[i] & 1) && plain(i) && [i - w, i + w, i % w ? i - 1 : -1, i % w < w - 1 ? i + 1 : -1].some(k => word(k) >= 0 && out[k] & 1 && !((word(k) ^ word(i)) & 0x1C00))) out[i] |= 1, more = true; }
    return out;
}
