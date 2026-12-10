# World W: plan and progress

Plan for a new world mode in which success is not only fast copying:
creatures earn CPU time by computing functions of inputs from the world,
the rewarded functions change over time, and several large soups run side
by side as niches. Agreed with the user on 2026-12-08 as a break from the
pre-registered S1 protocol (`exp/S1-SI1/`), which is paused.

This file is the reference for the work and the place where its progress
is kept. The design itself, with the exact semantics, is
`docs/world-sketch.md` (step W0).

## Contents

1. Why
2. Goal and main question
3. The world in short
4. Rules that hold throughout
5. Steps
6. Measures
7. Controls
8. Machine budget
9. Risks
10. Decisions
11. Progress log

## 1. Why

In the Tierra world there is one currency, CPU time, and one way to earn
it, copying fast. The best creature is a short fast copier or a parasite.
The world does not change, so variation does not pay. Phase 1 of S1-SI1
showed this: treat-64 kept `movix` (R 0.94 against 0.23 in sham-64), but
used it to change the copy in only 1.3 % of its executions, against 8.9 %
in sham-64. Selection kept the instruction and suppressed the variation.
In such a world self-modification has nothing to improve but copying
speed.

## 2. Goal and main question

Success in world W is what a lineage can compute, and how fast it adapts
when the world changes.

**Main question.** Does a lineage get better at adapting over successive
changes of the world? That is, does the time it needs to solve a newly
rewarded task shrink from one change to the next? This is our version of
Darwin-Godel self-improvement, with selection as the judge (section 6.1 of
`docs/self-improvement-sketch.md`).

Secondary questions:

- Which tasks are solved, and how hard is the hardest one reached?
- Do `movix` and `rndD` get used more around a change of the world?
- Do migrants carry solutions between the soups?

## 3. The world in short

Proposals D, A, B at scale F of the discussion of 2026-12-08.

| | what | detail |
| --- | --- | --- |
| D | processor W | a 64-entry map: the core of instruction set 0, `movix`, `rndD`, plus `nand`, `add`, `shr`, `inp`, `out` |
| A | tasks and reward | each cell gets three random 18-bit inputs at birth; `out` is checked against nine logic functions of them; each solved task multiplies the cell's time slice by its factor, up to 1024 |
| B | changing world | the rewarded set of tasks alternates between two sets every phase |
| F | scale | three soups of 1,000,000 instructions each, `tierra-multi`, a ring, with phases shifted between soups |

The ancestor replicates but solves no task. Everything must be found by
evolution.

## 4. Rules that hold throughout

- **The old world does not change.** World W is a mode that only an opcode
  map naming its instructions turns on, as the S1 maps do (SI-Q9). Every
  existing gate passes after every step: G1 17, GR 2, G5 64, G3 8 builds
  without warnings, GS0/GSR on the S1 cases, G7 where multi-soup code is
  touched.
- **One gate run at a time.** Check for running `compare-*`, `ref-run`
  and `tools/s1` before any gate.
- **Long runs** under `systemd-inhibit --what=sleep:idle`.
- **Determinism.** Every random draw of the world comes from the
  experiment stream (X4), per soup. Two runs with the same seed are
  identical; a resumed run is identical to an uninterrupted one.
- **The creature never sees an observer result.** Rewards are physics of
  the world, decided inside the simulator from the cell's own inputs and
  outputs. Observer data and assays never feed back.
- **Commits:** short imperative subjects, no trailers or tool footers; no
  push until the user asks (Tierra stays unpublished until Tom Ray is
  notified).
- **Docs** in English; `CHANGES.md` gets a section per step that changes
  code; `exp/README.md` gets every new tool.
- **Branch:** `self-improvement`, which holds the experiment
  infrastructure this work builds on.

## 5. Steps

Each step ends with its exit criterion met, the gates passed, a commit,
and a line in the progress log (section 11).

### W0. Design (`docs/world-sketch.md`)

- Exact semantics of the new instructions and of the opcode map.
- Inputs, tasks, the check in `out`, reward, anti-cheat rules.
- The schedule of phases and its shift between soups.
- Per-cell state, where it lives, the checkpoint format.
- Observer additions, tools, GUI.
- The ancestor.
- Parameters and their defaults.

**Exit:** the user approves the design.

### W1. A soup of 1,000,000 instructions

- `si` files for the S1 maps and, later, world W at `SoupSize = 1000000`,
  with the parameters that depend on soup size reviewed (genebank
  thresholds, `MinSoupSize`, reaper limits, `tierra-multi` epoch budget).
- Check that the simulator, checkpoint, observer (soup map frame), GUI
  (soup map, heatmap), `tools/evolve`, `tools/lineage` and `tools/assay`
  work at that size. Fix what does not.
- Record the speed in instructions per second at 1M and compare it with
  60k, as information (no decision depends on it: the size is fixed at
  1M).

**Exit:** a 1M soup runs 2 G instructions from `0080aab`, resumes
identically from its checkpoint, and is watched in the GUI; old gates
pass.

### W2. Processor W, tasks, reward

- `nand` (new), `add` and `shr` (existing V6.02 instructions, placed in
  the map with register assignments), `inp`, `out` (new), each with a sham
  where it matters (`out` without reward).
- Per-cell world state in a side table, initialised at birth, inoculation
  and immigration; cleared at death.
- The task check in `out` and the reward in the slicer.
- Checkpoint version 4 with a world section; version 1-3 files still read.
- Counters: executions of `inp` and `out`, tasks credited per task.
- `tools/w-check`: unit cases for every task, the anti-cheat rules and the
  reward, on hand-written creatures.
- New gates GW0 (two runs identical) and GWR (resume identical), on a
  world case and its sham.

**Exit:** `tools/w-check` passes; GW0, GWR and all old gates pass.

### W3. The ancestor

- `0120aaa` (working name): `0080aab` with a block of filler that is not
  executed, between the copy procedure and the end template, as raw
  material for evolution (design, section 8).
- Breeds true alone in the world map and in its sham.
- A probe run (one soup, 1M, 20 G instructions): does any task appear?
  If none appears, the fallback of decision D6 applies.

**Exit:** the ancestor breeds true; the probe run is recorded with what it
showed.

### W4. The changing world across soups

- The phase schedule (period `WorldPeriod`, two task sets) in the
  simulator, from the soup's own work units, so that it is deterministic
  and survives a resume.
- `WorldOffset` per soup, set by `tierra-multi` from the soup index or per
  `soup` line.
- G7 with a world case: identical across CPU placements and the fast
  clock.

**Exit:** three 1M soups run a world case under `tierra-multi`,
identically twice; G7 passes on it.

### W5. Tools and view

- Observer request `REQ_WORLD`: current phase, per-task counts of cells
  that have the task credited, counters; a per-cell task mask for the soup
  map.
- `tools/evolve` and `tools/soup.py` write `tasks.tsv` per census; a
  multi-soup driver `tools/w` in the manner of `tools/s1`.
- `tools/w-report`: the measures of section 6, per soup and across soups,
  with plots in the report directory.
- GUI: colour the soup map by credited tasks; a task strip under the
  population heatmap; the world phase in the statistics row. These GUI
  items move to step E1 of `docs/ecology-plan.md` (D15).

**Exit:** a short multi-soup run produces `tasks.tsv`, a report and a GUI
view with tasks.

### W6. Pilot

- Three conditions (section 7), each three soups of 1M, about 90 G
  instructions per soup (about 3 h per condition), run one after another.
- Report: the measures of section 6, what worked, what did not.
- Decision with the user: tune and repeat, or pre-register a real
  experiment (new exp ID, seeds, budget, tests) as for S1.

**Exit:** pilot report and the user's decision.

## 6. Measures

| measure | definition | shows |
| --- | --- | --- |
| task share | per soup, per task, the share of cells that have it credited, at every census | what the lineage computes |
| hardest task | the most complex task that at least 10 % of cells hold for at least one phase | complexity reached |
| adaptation time | after a phase change, the instructions until 50 % of cells hold at least one task of the new set that the old set did not reward | how fast the soup adapts |
| trend of adaptation time | slope of adaptation time over successive changes (sign test on consecutive pairs, or a rank correlation) | **the main measure**: does the lineage get better at changing itself |
| use around a change | `movix` with a non-zero mask and `rndD` per census interval, aligned on phase changes | is variation used when it pays |
| migrant carriage | tasks held by immigrants on arrival, against the receiving soup's share | do soups act as an archive |
| assay | descendant against ancestor, and late against early, in the world with tasks, at 1:1 (`tools/assay`) | is the lineage better, and in which phase |

Every definition here is provisional until the pilot; a pre-registered
experiment fixes them.

## 7. Controls

| condition | rewards | changes | purpose |
| --- | --- | --- | --- |
| W | on | two sets alternate | the world |
| W-static | on | one set, never changes | what the change adds |
| W-sham | off (`out` sham: checked and counted, never rewarded) | — | what the reward adds |

All three use the same map layout and the same ancestor.

## 8. Machine budget

i7-4600U, 4 threads, 8 GiB (about 2 GiB free), 130 GB free on `/data`.
The S1 runs did 700 M instructions in 79-107 s, 7-9 M instructions per
second on one thread with a 60k soup. With three soups on three threads,
one thread stays free for the GUI, assays and the system.

**Measured in W1** (treat-64, `0080aab`, 1M, 2 G instructions, with
census, samples, births and genomes every 1 M): 1,473 s, so 1.36 M
instructions per second on average (3.2 M/s early, 1.1 M/s late, with
26,000 cells and 12,000 genotypes). Generation 176 at 2 G, so about
11 M instructions per generation with creatures of 12-40 instructions.
The run directory took 1.1 GB, most of it `samples.tsv` (15.6 M rows);
`tools/lineage` needed 85 s and 1 GB of memory.

What this means for the pilot (W6), at today's speed and output: 90 G
per soup would take about 18 h and about 50 GB per soup, and lineage
would not fit in memory. The user decided on 2026-12-08 not to change
anything for speed now. W5 must still cut the output at 1M (a sparser
census or samples of the most common genotypes only), and W6 must fix
the budget per soup from the speed of the world W runs.

## 9. Risks

| risk | effect | answer |
| --- | --- | --- |
| no task evolves from an ancestor that solves none | the pilot shows nothing | probe in W3; fallback D6 (ancestor does NOT) |
| reward too strong | one task takes over and the soup stops varying | multiplicative merit capped at `WorldMeritMax` 1024; tune in the pilot |
| reward too weak | tasks cost more than they pay and vanish | factors 2-32 grow with difficulty; tune in the pilot |
| cheating paths not foreseen | tasks credited without computing | anti-cheat rules in W0; `tools/w-check` cases; look at the genomes of the first solvers |
| a phase is too short to adapt | adaptation time is censored | `WorldPeriod` of 2 G by default; report censored changes apart |
| state outside `struct cell` misses a birth or death path | wrong inputs, broken determinism | one function for each event; GW0, GWR, G7 catch differences |
| 1M breaks a fixed-size buffer somewhere | crash or a wrong view | W1 looks for it before any world code |
| the GUI soup map at 1M is slow | a sluggish view | fetch rate already settable; downsample if needed (W1: works as is) |
| output and memory of the tools at 1M | disk full, lineage out of memory | W1 measured 1.1 GB and 1 GB RAM per 2 G; W5 cuts samples and census at 1M |
| an assay of 50 M in a 1M soup does not fill the soup | the assay measures a race of growth, not competition for space | W5/W6 set the assay budget and soup size for world W |

## 10. Decisions

| id | decision | by | date |
| --- | --- | --- | --- |
| D1 | world W = proposals D + A + B at scale F | user | 2026-12-08 |
| D2 | soup size 1,000,000 per soup, no speed measurement beforehand | user | 2026-12-08 |
| D3 | reward is more CPU time (slice multiplier), not energy | default, open to change | 2026-12-08 |
| D4 | tasks are logic functions of the inputs only, no social tasks | default, open to change | 2026-12-08 |
| D5 | the change is periodic and phase-shifted between soups, not random | default, open to change | 2026-12-08 |
| D6 | the ancestor solves no task; if the W3 probe shows none in 20 G, it gets NOT | default, open to change | 2026-12-08 |
| D7 | world W is a separate mode; the Tierra world and every old gate stay as they are | default, open to change | 2026-12-08 |
| D8 | S1-SI1 (nine pairs left) is paused during this work | user | 2026-12-08 |
| D9 | merit is multiplicative (factors 2, 2, 4, 4, 8, 8, 16, 16, 32), capped at 1024 | user | 2026-12-08 |
| D10 | a task counts for the cell's whole life; daughters start with none | user | 2026-12-08 |
| D11 | task sets: always NOT, NAND, NOR; A = AND, OR, XOR; B = ANDN, ORN, EQU | user | 2026-12-08 |
| D12 | phase period 2 G work units at 1M | user | 2026-12-08 |
| D13 | `WorldBits` 18, `WorldOutMax` 16 | user | 2026-12-08 |
| D14 | ancestor = `0080aab` + 40 `nopX`, 120 instructions | user | 2026-12-08 |
| D15 | extension E (`docs/ecology-plan.md`) comes first: the GUI part of W5 (task colours, phase, task strip) is done in its step E1; W3's probe runs overnight without new code; W4 and W6 follow the E prototype, and W6 gets E conditions | user | 2026-12-08 |
| D16 | `tierra-multi` sets a soup's `WorldOffset` with the soup option `offset=N`, in place of the `si` value (AD4 of `docs/agora-plan.md`) | user | 2026-12-10 |

## 11. Progress log

| step | state | date | commit | note |
| --- | --- | --- | --- | --- |
| plan | written | 2026-12-08 | | this file |
| W0 | done | 2026-12-08 | | `docs/world-sketch.md`; review questions closed (D9-D14) |
| W1 | done | 2026-12-08 | 7185758 | 1M soup files for S1; GS0/GSR `treat64-1M` IDENTICAL; 2 G run, lineage, assay and GUI work at 1M; speed and output in section 8 |
| W2 | done | 2026-12-08 | a07ba5c | processor W, tasks, reward, checkpoint v4; inputs in general position (found by `w-check`); G3 8, G1 17, GR 2, G5 64, GS0/GSR 16 of 16 incl. GW0/GWR on `W-anc`, `W-xor`, `W-sham-xor`; `s1a-check` and `w-check` pass |
| W3 | not started | | | the probe can run on any night (D15) |
| W4 | done | 2026-12-10 | 884b4b6 | as step A0 of `docs/agora-plan.md`: `tierra-multi` `offset=N` (D16); G7 on `compare-multi` case `eco` (world W and ecology E), 12 of 12 `IDENTICAL` |
| W5 | not started | | | GUI part moved to step E1 of `docs/ecology-plan.md` (D15) |
| W6 | not started | | | after the E prototype, with E conditions (D15) |
