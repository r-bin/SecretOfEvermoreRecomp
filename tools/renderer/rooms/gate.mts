// The gate: may this room go to a reviewer, and then to the owner? One call, one sheet, one line a check (docs/3d/done.md).
// It runs the tools there are (review.mts, tour.mts twice, lab.mts flat) as the owner plays: widescreen, dramatic light, lamps. Needs a frozen lab and the room's state, as they do.
//
//   SOE_LAB=<name> node tools/renderer/rooms/gate.mts <room ...>     # out/renderer/gate/<room>.png: each place twice, the game's 2D picture on the left, ours on the right
//        [--places 6]: so many                    [--quick]: the sheet alone, without the measures: for somebody who wants to look
import { spawn } from 'node:child_process';
import { existsSync, mkdirSync, readFileSync, statSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { REPO } from '../../compare/paths.mts';
import type { Finding } from '../review/checks.mts';
import { png, unpng } from '../shots.mts';

/** These cost the player something: he falls, is hidden, cannot see the way, or a thing of the game is missing. One A of them stops the room. All others only say where to look. */
export const PLAYED = new Set(['hole', 'way', 'border', 'tunnel', 'object', 'canopy', 'gone', 'covered']);
export function verdict(findings: Pick<Finding, 'rule' | 'severity' | 'at' | 'stand' | 'says'>[], flat: number | null): { go: boolean; lines: string[] } {
    const stop = findings.filter(f => f.severity === 'A' && PLAYED.has(f.rule)), look = findings.filter(f => f.severity === 'A' && !PLAYED.has(f.rule)), dark = flat === null || flat >= 1;
    const say = (f: typeof findings[number]): string => `${f.rule} at ${f.at.join(',')}${f.stand ? `, seen from ${f.stand.join(',')}` : ''}: ${f.says}`;
    return { go: !stop.length && !dark, lines: [...stop.map(f => `STOP  ${say(f)}`), ...(dark ? [`STOP  flat: ${flat === null ? 'not measured' : `${flat} % differ from the game with the depth off`}`] : []), ...look.map(f => `look  ${say(f)}`)] };
}

type Sheet = { width: number; data: Buffer };
/** Two sheets of `n` places, `cols` in a row, as one: the pairs of a place beside each other, `across` pairs in a row. */
export function pairs(left: Sheet, right: Sheet, n: number, cols = 3, across = 2): Sheet {
    const in_ = Math.min(cols, n), w = left.width / in_, rows = Math.ceil(n / cols), h = left.data.length / 4 / left.width / rows, width = w * 2 * across, data = Buffer.alloc(width * h * Math.ceil(n / across) * 4, 90);
    if (right.width !== left.width || right.data.length !== left.data.length) throw new Error('the two sheets differ in size');
    for (let i = 0; i < n; i++) for (const [s, from] of [left, right].entries()) for (let y = 0; y < h; y++) {
        const at = ((Math.floor(i / cols) * h + y) * left.width + i % cols * w) * 4;
        from.data.copy(data, ((Math.floor(i / across) * h + y) * width + (i % across * 2 + s) * w) * 4, at, at + w * 4);
    }
    return { width, data };
}

const PLAY = { SOE_WIDESCREEN: '1', SNESRECOMP_WS_EXTRA: '43', SOE_HUD: '1', SOE_MAPS3D_LIGHT: 'dramatic', SOE_MAPS3D_LAMPS: 'on' };
function tool(name: string, args: string[], env: Record<string, string> = {}): Promise<string> {
    const clean = Object.fromEntries(Object.entries(process.env).filter(([k]) => !(k in PLAY)));
    return new Promise((done, fail) => {
        const p = spawn(process.execPath, [join(REPO, 'tools/renderer', name), ...args], { env: { ...clean, ...env }, stdio: ['ignore', 'pipe', 'pipe'] });
        let out = '';
        p.stdout.on('data', d => out += d), p.stderr.on('data', d => out += d);
        p.on('error', fail), p.on('close', () => done(out));
    });
}

async function main(args: string[]): Promise<void> {
    const quick = args.includes('--quick'), k = args.indexOf('--places'), places = k < 0 ? '6' : args[k + 1], rooms = args.filter((a, i) => !a.startsWith('--') && i !== k + 1 || k < 0 && !a.startsWith('--')).map(r => r.toLowerCase().replace(/^0x/, ''));
    if (!rooms.length || rooms.some(r => !/^[0-7][0-9a-f]$/.test(r))) throw new Error('gate.mts <room ...> [--places 6] [--quick]');
    const LAB = join(REPO, 'out/renderer/lab'), OUT = join(REPO, 'out/renderer/gate'), REVIEW = process.env.SOE_REVIEW_OUT ?? join(REPO, 'out/renderer/review');
    mkdirSync(OUT, { recursive: true });
    for (const room of rooms) {
        const name = `gate-${process.env.SOE_LAB ?? 'lab'}-${room}`, began = Date.now(), measured = join(REVIEW, `${room}.json`), fresh = (): boolean => existsSync(measured) && statSync(measured).mtimeMs >= began;
        const ours = await tool('tour.mts', [room, '--places', places, '--out', name], PLAY), sheet = join(LAB, name, `${room}.png`);
        if (!existsSync(sheet) || statSync(sheet).mtimeMs < began) { console.log(`0x${room}: no picture. ${ours.trim().split('\n').at(-1)}`), process.exitCode = 1; continue; }
        /* The flat picture has no light of ours: it is the game's own. */
        const measures = quick ? null : tool('review.mts', [room]);
        await tool('tour.mts', [room, '--like', name, '--out', `${name}-2d`], { SOE_WIDESCREEN: '1', SNESRECOMP_WS_EXTRA: '43', SOE_HUD: '1', SOE_MAPS3D_DEPTH: '2d', SOE_MAPS3D_LIGHT: 'off' });
        const at = [...readFileSync(join(LAB, name, `${room}.txt`), 'utf8').matchAll(/^\d+\. (\d+,\d+)$/gm)].map(m => m[1]), both = pairs(unpng(readFileSync(join(LAB, `${name}-2d`, `${room}.png`))), unpng(readFileSync(sheet)), at.length);
        writeFileSync(join(OUT, `${room}.png`), png(both.data, both.width));
        console.log(`0x${room}: ${join(OUT, `${room}.png`)}\n  pairs, 2D left and ours right, two in a row: ${at.map((p, i) => `${i + 1}. ${p}`).join('  ')}`);
        if (!measures) continue;
        const [said, flat] = await Promise.all([measures, tool('lab.mts', ['flat', room])]);
        if (!fresh()) { console.log(`  no measures: ${said.trim().split('\n').at(-1)}`), process.exitCode = 1; continue; }
        const v = verdict((JSON.parse(readFileSync(measured, 'utf8')) as { findings: Finding[] }).findings, flat.match(/([\d.]+) %/) ? +flat.match(/([\d.]+) %/)![1] : null);
        console.log(`${v.lines.slice(0, 14).map(l => `  ${l}`).join('\n')}${v.lines.length ? '\n' : ''}  ${v.go ? 'GO: now look at the sheet' : 'NOT YET: repair what stops it first'} (${Math.round((Date.now() - began) / 1000)} s)`);
        if (!v.go) process.exitCode = 1;
    }
}
if (process.argv[1] && resolve(process.argv[1]) === import.meta.filename) await main(process.argv.slice(2)).catch(e => { console.error((e as Error).message); process.exitCode = 1; });
