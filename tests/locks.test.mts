// The locks on maps (tools/renderer/lock.mts, docs/3d/locks.md): one job a map, one fixer a job, any number who look, and never two winners
// No ROM, no program. Run: node tests/locks.test.mts
import assert from 'node:assert';
import { spawn } from 'node:child_process';
import { mkdtempSync, readdirSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { free, heed, lockOf, locks, roomOf, take } from '../tools/renderer/lock.mts';

let failed = 0;
const tmp = mkdtempSync(join(tmpdir(), 'soe-locks-')), HOUR = 3600_000;
let n = 0;
async function test(name: string, fn: (dir: string) => void | Promise<void>): Promise<void> {
    try { await fn(join(tmp, String(n++))); console.log(`ok   ${name}`); } catch (e) { failed++; console.error(`FAIL ${name}\n     ${(e as Error).message}`); }
}
const fixer = { job: 'cliffs', as: 'fixer', fix: true };

await test('a map is written in one way', () => {
    assert.deepEqual(['0x5C', '5c@120,80', 'b', '7e', '7f', 'cliffs', '05c'].map(roomOf), ['5c', '5c', '0b', '7e', null, null, null]);
});
await test('another job stays out, and is told who has the map', d => {
    take(d, ['5c'], { ...fixer, why: 'the rims' });
    const { taken, no } = take(d, ['5c'], { job: 'audit', as: 'x' });
    assert.equal(taken.length, 0); assert.match(no[0], /0x5c job cliffs \(the rims\): fixer repairs until/);
});
await test('in one job five look while one repairs, but a second fixer does not get in', d => {
    take(d, ['5c'], fixer);
    for (let i = 1; i <= 5; i++) assert.equal(take(d, ['5c'], { job: 'cliffs', as: `reviewer-${i}` }).taken.length, 1);
    assert.match(take(d, ['5c'], { ...fixer, as: 'other' }).no[0], /fixer already repairs 0x5c/);
    assert.equal(lockOf(d, '5c')!.holders.length, 6);
});
await test('several maps: all or none, or the first free one', d => {
    take(d, ['1d'], fixer);
    const me = { job: 'audit', as: 'x', fix: true };
    assert.equal(take(d, ['1d', '0a'], me).taken.length, 0); assert.equal(lockOf(d, '0a'), null);
    assert.deepEqual(take(d, ['1d', '0a', '1e'], me, true).taken.map(l => l.room), ['0a']); assert.equal(lockOf(d, '1e'), null);
});
await test('freeing gives back one\'s own part, --all the job\'s, never another job\'s', d => {
    take(d, ['5c', '1d'], fixer); take(d, ['5c'], { job: 'cliffs', as: 'reviewer' }); take(d, ['0a'], { job: 'audit', as: 'fixer' });
    assert.deepEqual(free(d, [], fixer), ['1d', '5c']); assert.deepEqual(locks(d).map(l => l.room), ['0a', '5c']);
    assert.deepEqual(free(d, ['0a', '5c'], fixer, true), ['5c']); assert.deepEqual(locks(d).map(l => l.room), ['0a']);
    assert.deepEqual(readdirSync(d), ['0a.lock']);
});
await test('a lock nobody renews runs out; the tools renew one\'s own', d => {
    const t = Date.now(), env = { SOE_JOB: 'cliffs', SOE_AS: 'fixer' };
    take(d, ['5c'], fixer, false, t);
    assert.deepEqual(heed(['5c@1,2'], d, env, t + HOUR), []); assert.ok(lockOf(d, '5c', t + 2.5 * HOUR)?.holders[0].fix);
    assert.equal(lockOf(d, '5c', t + 3.5 * HOUR), null);
    assert.equal(take(d, ['5c'], { job: 'audit', as: 'x' }, false, t + 3.5 * HOUR).taken[0].holders.length, 1);
});
await test('a tool warns at the map of another job and renews nothing there', d => {
    take(d, ['5c'], fixer); const before = lockOf(d, '5c'), say = console.error;
    console.error = () => {};
    try { assert.match(heed(['5c', '06'], d, {}).join(), /do not work on it/); } finally { console.error = say; }
    assert.deepEqual(lockOf(d, '5c'), before);
});
await test('twelve at the same moment: one wins', async d => {
    const lock = new URL('../tools/renderer/lock.mts', import.meta.url).pathname;
    const codes = await Promise.all(Array.from({ length: 12 }, (_, i) => new Promise<number | null>(done =>
        spawn(process.execPath, [lock, 'take', '5c', '--job', `job-${i}`, '--as', 'x', '--fix'], { env: { ...process.env, SOE_LOCKS: d }, stdio: 'ignore' }).on('close', done))));
    assert.equal(codes.filter(c => c === 0).length, 1); assert.equal(locks(d).length, 1);
});
rmSync(tmp, { recursive: true, force: true });
process.exit(failed ? 1 : 0);
