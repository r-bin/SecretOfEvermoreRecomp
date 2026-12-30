// Bringing map objects into a state in the running game: the commands of a lab script. Apart from objects.mts, which runs the lab, because the lab uses it too.

/** The commands that bring objects into a state, as a script of the room would ($90:A36D): the state wanted, a tick at once, and the engine's word that something is on its way. The game walks
 *  there state by state, one a frame. Object n has byte n of each list. */
export function toggle(states: Record<number, number>): string[] {
    const hex = (v: number): string => v.toString(16).padStart(2, '0'), runs: number[][] = [];
    for (const n of Object.keys(states).map(Number).sort((a, b) => a - b)) { const last = runs.at(-1); if (last && last.at(-1) === n - 1) last.push(n); else runs.push([n]); }      // neighbours in one command
    return runs.length ? [...runs.flatMap(l => [`poke ${(0x107E + l[0]).toString(16)} ${l.map(n => hex(states[n])).join('')}`, `poke ${(0x111E + l[0]).toString(16)} ${l.map(() => '00').join('')}`]), 'poke fb0 0100'] : [];
}
/** `12=1,13=2`: object 12 in state 1, object 13 in state 2. */
export function statesOf(text: string): Record<number, number> {
    const out: Record<number, number> = {};
    for (const part of text.split(',').filter(Boolean)) { const m = /^(\d+)(?:=(\d+))?$/.exec(part.trim()); if (!m) throw new Error(`${part}: <object>=<state>, as 12=1`); out[+m[1]] = +(m[2] ?? 1); }
    return out;
}
