// Is any room black in 3D that is none in 2D? One picture of each; dark ones are looked at in 2D too. After every change of the camera or of the whole picture.
//   node tools/renderer/dark.mts                          the usual ones, most of them tall: about a minute
//   node tools/renderer/dark.mts all | room[@x,y] ...     all of them: eight minutes on a busy machine; exit 1: one is black
import { readFileSync, readdirSync, rmSync } from 'node:fs';
import { basename, join } from 'node:path';
import { STATES, each, place, run, standScript } from './lab.mts';

const FRAME = 280, DARK = 14 /* of 255, the mean of the picture above the bars: darker than any lit room */, LEAST = 0.4 /* of what 2D shows */;
const USUAL = ['65@400,700', '08@234,238', '3b@300,600', '0a@200,900', '1b@700,1300', '25@330,430', '41@300,300', '59@60,290', '05', '0c', '17', '1e', '33', '3f', '4d', '69'];

async function light(at: string, env: Record<string, string> = {}): Promise<number> {
    const p = place(at), dir = await run({ name: `dark-${env.SOE_MAPS3D_DEPTH ?? '3d'}-${p.name}`, state: join(STATES, `${p.room}.sav`), frame: FRAME, script: standScript(p, FRAME, true, []), env });
    const shot = readdirSync(join(dir, 'shot')).find(f => f.startsWith(`${FRAME}-window-`));
    if (!shot) return -1;
    const px = readFileSync(join(dir, 'shot', shot)), end = Math.floor(px.length / 4 * 0.85);
    let sum = 0;
    rmSync(dir, { recursive: true, force: true });
    for (let i = 0; i < end; i += 7) sum += Math.max(px[i * 4], px[i * 4 + 1], px[i * 4 + 2]);
    return sum / Math.ceil(end / 7);
}

const asked = process.argv.slice(2), places = !asked.length ? USUAL : asked[0] !== 'all' ? asked : readdirSync(STATES).filter(f => /^[0-9a-f]{2}\.sav$/.test(f)).map(f => basename(f, '.sav')), black: string[] = [];
await each(places, async at => {
    const now = await light(at);
    if (now < 0) { console.log(`${at}: not drawn in 3D`); return; }
    if (now >= DARK) return;
    const flat = await light(at, { SOE_MAPS3D_DEPTH: '2d' });
    if (now < flat * LEAST) black.push(at), console.log(`${at}: black? ${now.toFixed(1)} of 255, in 2D ${flat.toFixed(1)}`);
});
console.log(`${places.length} rooms, ${black.length} darker than they should be`);
if (black.length) process.exitCode = 1;
