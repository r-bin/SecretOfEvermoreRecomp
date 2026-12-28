# One map, one job

Several agents work on the 3D rooms at the same time, some of them from other programs. Two that search and repair the same map unawares pay for the same work twice and overwrite each other. So a map is taken before
anybody works on it, and the taking belongs to a **job**, not to an agent: whoever knows the job's name may join.

```sh
node tools/renderer/lock.mts                                                          # who has what
node tools/renderer/lock.mts take 5c --job cliffs --as fixer --fix --why "the rims"   # exit 1 and the holder's name when another job has it
node tools/renderer/lock.mts free 5c --job cliffs --as fixer                          # done; without a room: everything of mine; --all: the whole job's
export SOE_JOB=cliffs SOE_AS=fixer                                                    # stands for --job and --as, and lets the tools renew the lock
```

**Working on a map** is judging it, looking for its faults, describing it or repairing it. One look at it to see what a shared rule does there is not, and needs no lock.

| Situation | Do |
|---|---|
| Repair a map | `take` it with `--fix`. One map has one fixer |
| Five reviewers at one map | One job name for all, given to each by whoever starts them; each joins with a name of its own (`reviewer-1` ...). Without `--fix` any number get in |
| Review and repair at the same time | The same: one job, one with `--fix`, the others without. Reviewers look at a frozen program of their own (`SOE_LAB=<name>`, `lab.mts freeze`), so the map does not change under them |
| Work down a list, worst first | `take 1d 0a 1e --first`: the first one that is free. Take the next when this one is done, not the whole list beforehand |
| One cause in many maps, such as the pipes | Take them in one call: all or none, so that two jobs never hold half each |
| The map is another job's | Take another one. Do not wait for it, do not free it, do not borrow the job's name. What you happened to see there goes to [bugs.md](bugs.md) |
| A shared rule of yours changes another job's map | Look at it, as at every map the rule touches; leave its own faults alone |
| Done, or stopping for a break | Write down what you found, commit, then `free` |

A lock runs out two hours after it was last renewed (`--hours`, up to 12), so an agent that died blocks nobody for long. `lab.mts look`, `lab.mts empty`, `tour.mts` and `review.mts` renew it when `SOE_JOB` and
`SOE_AS` are set, and print a line when the map they are pointed at is another job's. They go on all the same: a lock is an agreement, not a wall.

**What it does not do.** It keeps apart who works on what, not who writes which file: two fixers at two maps still change the same `src/soe_maps3d_rough.inc`. Each works in a worktree of its own, commits by path
and rebases before the push. The locks are files in `out/locks/` of the main checkout, `5c.lock` and so on: never in git, the same for all its worktrees, unknown to another clone or computer.
Two at the same moment: one gets it (`tests/locks.test.mts`).
