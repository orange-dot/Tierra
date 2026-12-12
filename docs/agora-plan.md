# The agora, the tournament and RAM: plan

The track the user set after the ecology E prototype (ED31, ED32 of
`docs/ecology-plan.md`, accepted 2026-12-10, `docs/ecology-prototype.md`):

1. the **agora**, a shared store of code for all soups of a multi-soup
   run, with a quota per soup;
2. then a **tournament** of soups: the weakest is replaced by a copy of the
   best;
3. then **RAM**, a small fast memory tier that the cells of a soup share.

Section 6 is the progress log, section 5 the decisions (AD rows, dated).

## 1. Goal

In the E7 demo, code shared within a soup (artifacts) lost to code kept in
the own genome: artifacts were laid rarely and used less. The agora gives
shared code a wider market: the cells of every soup can call, take and try
it. Each soup's place in the agora is earned by how much the other soups use
its code (AD3).

The tournament then puts selection on whole soups. RAM makes shared code
cheaper to run than private code.

The plan describes mechanisms and their tests. As in E, a demo shows them,
and a pilot or an experiment comes later, with the user.

## 2. Rules

- **The old world does not change.** With the agora off (`AgoraSize` 0,
  the default), every gate passes as before:
  - G3: all builds, no warnings;
  - G1, GR, G5;
  - GS0/GSR;
  - `s1a-check`, `w-check`, `e-check`.
- **Determinism.**
  - The agora changes only at the epoch barrier.
  - Every soup computes the same new agora from the same data in the same
    order.
  - Random draws come only from each soup's own streams.
  - G7 (`tools/compare-multi`: five placements, fast clock) passes on
    every agora case.
- **One process per soup**, as now (`docs/multisoup.md`). There is no
  coordinator process, and no soup reads another's memory between
  barriers.
- **Decisions.** The user makes every decision. Each is recorded in
  section 5 with its date.

## 3. Design

### 3.1 The mirror (AD1)

- **The reserved block.** Each soup reserves the last `AgoraSize` slots of
  its own soup for a copy of the agora, the mirror. The allocator never
  hands them out: `MemInit` builds the free tree over the first
  `SoupSize - AgoraSize` slots.
- **Agora entries are artifact records.** Each entry of the mirror is an
  artifact record (ecology E, `docs/ecology-sketch.md` section 8) with two
  new fields: an agora flag and the soup it came from. Nothing else about
  it is new:
  - template searches find it;
  - `call` and jumps run it;
  - `take` copies from it and `try` tries it;
  - a use counts as for an artifact (`EcoUse`).
- **Nothing writes the mirror but the barrier.**
  - A write into it fails, as a write into another cell does.
  - A cosmic ray that would land in it is skipped: the draw is the same,
    the mutation is dropped.
  - The reaper never reaps an agora entry.
- **The checkpoint and the memory check.** The checkpoint check of step E7
  (every slot free or a live record's) counts the reserved block as the
  agora's.

### 3.2 The barrier

At the end of each epoch every soup writes to its slot in the shared
segment:

- **promotions:** the code of each own artifact whose uses since it was
  laid reached `AgoraPromote` (AD2), once per artifact, in order of laying;
- **uses:** per agora entry, the uses by this soup during the epoch.

After the barrier every soup reads all slots in soup order and computes
the same result:

- the use counts of the entries, decayed (3.3);
- each soup's share;
- the entries that leave;
- the entries that enter;
- the layout of the mirror (first fit from the start of the block, in
  entry order).

It then rewrites its mirror and the records. A CPU whose instruction
pointer lies in a block that changed goes on executing what is there now,
as in any Tierra soup where code changes under a running cell.

### 3.3 Quota earned by uses (AD3)

Each soup's share of the agora grows with the uses of its entries by the
**other** soups (uses within the publishing soup do not count). A
candidate form, to be fixed at A3 with the user:

- `share(i) = AgoraMinShare + (AgoraSize - N * AgoraMinShare) * u(i) / sum u`;
- `u(i)` is the uses of soup i's entries by other soups, halved every
  `AgoraHalfLife` epochs;
- with no uses yet, the shares are equal.

A promotion that does not fit soup i's share pushes out i's own entries
with the fewest decayed uses, until it fits. If it is larger than the
share, it is dropped.

When the shares move, a soup over its share loses its least-used entries
at the next barrier.

**Royalties do not cross soups.** The gain of the layer (ED29) and the
shield stay within the soup. Across soups the reward is the place in the
agora (and, later, the tournament's score).

### 3.4 What a soup sees

- The observer's `EMAP` and `ARTIFACT` frames mark agora entries and their
  origin soup.
- A new `AGORA` frame lists the entries:
  - origin soup;
  - size;
  - uses per soup;
  - the epoch each was published.
- The GUI's multi-soup view shows the agora as a strip under the maps,
  each entry in the colour of its origin soup, brighter when used.

## 4. Steps

### A0. Determinism with world W and ecology E

This is the exit of W4 (`docs/world-plan.md`) and the first step ED31
asks for.

- Add an `eco` case to `tools/compare-multi`: three soups of the E7 demo
  settings (world W, ecology E, pools, phases shifted per soup), in soups
  of 100,000 so that the case is short. Enough epochs that colonies,
  artifacts, `take` and `try` all occur.
- G7 on it: five placements and the fast clock, every soup identical.
- `WorldOffset` per soup is set by `tierra-multi` with the soup option
  `offset=N` (AD4); the `eco` case sets the offsets only that way.

**Exit:** G7 passes on `eco`; W4 is logged in `docs/world-plan.md`.

### A1. Design note

- `docs/agora-sketch.md`, covering:
  - the mirror and its protection;
  - the barrier protocol and the shared segment's new layout;
  - promotion;
  - the quota (the form of 3.3, decided here);
  - the records, the checkpoint, the observer frame and the GUI;
  - the shams.
- A review with the user. The open questions are put to the user here.

**Exit:** the user accepts the sketch.

### A2. The mirror

- `AgoraSize` reserves the block. An agora seeded from the genebank
  (`tierra-multi` line `agora-seed NAME`), so that the mirror can be
  tested before promotion exists.
- Barrier copy, records, protection against writes, cosmic rays and the
  reaper, and the memory check.
- `tools/agora-check` (in the manner of `e-check`):
  - the mirrors of all soups are identical at every barrier;
  - a borrower calls a seeded NAND routine and is credited;
  - writes into the mirror fail;
  - cosmic rays leave it unchanged;
  - nothing is reaped from it.

**Exit:** `agora-check` A2 cases; G7 on an agora case; the old gates.

### A3. Promotion and the quota

- Promotion by use (`AgoraPromote`, AD2).
- Use accounting across soups, the quota by uses (AD3, form from A1), and
  removal.
- Cases:
  - an artifact used `AgoraPromote` times appears in every mirror at the
    next barrier;
  - uses by other soups move the shares;
  - a soup over its share loses its least-used entry;
  - a promotion larger than the share is dropped;
  - the sham.

**Exit:** `agora-check` A3 cases, G7, the old gates.

### A4. Observer, GUI and demo tooling

- The `AGORA` frame and the `EMAP`/`ARTIFACT` marks.
- The GUI strip.
- `tools/e-demo -k N` with the agora.
- A recording.

**Exit:** a short multi-soup run shows the agora live and in a recording.

### A5. Demo

- A multi-soup GUI demo for the user, analysed as in E7:
  - which code reached the agora;
  - who used it;
  - how the shares moved.
- Long runs only with the user's OK.

**Exit:** the user has watched the demo and decides what follows.

The analysis is `docs/agora-demo.md`: the agora worked over 2,238 epochs
but stayed marginal (two entries, about 1,650 uses, no effect on tasks),
because the demo's local artifacts are reaped soon and rarely used.

### A5b. Supply probe (AD12)

- **Attribution.**
  - An `EVENTS` kind 7 for each use of an agora entry: the entry, its
    origin, the user's genotype, its slot.
  - `tools/e-demo -r` subscribes to the events and tallies them with
    the laid and reaped artifacts (ages, uses) into `events.tsv`.
  - The old world unchanged: events are gathered only for a subscribed
    client.
- **Baseline.**
  - The A5 run again (seed 20261209, 2,238 epochs, about 10 minutes),
    with the events.
  - It tells who used the agora, and how long local artifacts live and
    how often they are used before they are reaped.
- **Lower `promote`.** The same run with `promote=3`.
- **Longer artifact life.**
  - The mechanism changes ecology E: it is decided with the user, after
    the baseline.
  - It is opt-in, with the old world unchanged.
- Short headless runs only, each repeated from its seed.

**Exit:** the user decides whether A6 runs, and with which supply
settings.

### A6. Tournament

Decided at this step with the user:

- the score of a soup (for example tasks credited, births, the agora share
  or a mix);
- the cadence;
- how the loser takes the winner's state at a barrier (the winner saves,
  the loser reloads the winner's checkpoint with its own index and
  streams);
- how determinism and G7 cover it.

It gets its own sketch and cases.

### A7. RAM (ED32)

A small fast memory tier per soup: code there costs less per instruction,
and cells compete for its space. It is not private memory of a cell (the
body sketch stays a separate track).

Designed after A6, with the user. It may reuse the discount of
`ArtDiscount` and the reserved-block mechanism of A2.

## 5. Decisions

| # | decision | by | date |
| --- | --- | --- | --- |
| AD1 | a soup sees the agora as a mirror: a reserved block at the end of its own soup, rewritten only at the epoch barrier, its entries artifact records marked as the agora's; cells cannot write it; no change to addressing | user | 2026-12-10 |
| AD2 | code enters the agora by promotion: an artifact used `AgoraPromote` times in its own soup is copied to the agora at the next barrier; no new instruction | user | 2026-12-10 |
| AD3 | each soup's share of the agora is earned by the uses of its entries by the other soups (the form is fixed at A1); a soup over its share loses its least-used entries | user | 2026-12-10 |
| AD4 | `tierra-multi` sets a soup's `WorldOffset` with the soup option `offset=N` (through the shared memory, in place of the `si` value); `tools/e-demo -k` and the `eco` case of `compare-multi` use it | user | 2026-12-10 |
| AD5 | reach: when a template search (`ctemplate`; E's `search` for `take` and `try`) finds nothing within its limit, it searches the agora entries; local code always wins | user | 2026-12-10 |
| AD6 | the quota: `share(i) = floor + (AgoraSize - N * floor) * u(i) / U`, `u` the uses by other soups halved every `AgoraHalfLife` epochs, `floor = AgoraSize / (4 N)`; equal shares while `U = 0` | user | 2026-12-10 |
| AD7 | `AgoraSize` 65,536 slots of a 1M soup | user | 2026-12-10 |
| AD8 | every use of an artifact in its own soup (the layer's too) counts toward `AgoraPromote` (10); code equal to an agora entry is not promoted again | user | 2026-12-10 |
| AD9 | `ArtDiscount` applies to code run in the agora, as to any artifact | user | 2026-12-10 |
| AD10 | the sham: the block reserved and the barrier computing as usual, but nothing written to the mirror | user | 2026-12-10 |
| AD11 | the origin soup holds the copy too (its own uses count only toward promotion); `agora-seed` stays as a test tool; `docs/agora-sketch.md` accepted | user | 2026-12-10 |
| AD12 | after the A5 demo (the agora marginal, `docs/agora-demo.md`): a supply probe before A6 — attribution of agora uses, a lower `promote`, longer local artifact life (A5b) | user | 2026-12-11 |
| AD13 | longer local artifact life by use: `ArtUseDown` N, the places a use moves an artifact down the reaper queue (1, ED13, by default); probed with 10 and 50 | user | 2026-12-11 |
| AD14 | a use counts at most once per cell, artifact (or agora entry) and epoch, and running on from one artifact (entry) into the next is no use: `ArtUseOnce` 1, off by default, multi-soup runs only (the epoch is the window); it applies to promotion and to the shares | user | 2026-12-11 |
| AD15 | after the A5b probes: repeat the baseline and `ArtUseOnce` + `ArtUseDown=10` + `promote=3` with 3 new seeds each (6 runs of 2,238 epochs, about 75 minutes) before A6 | user | 2026-12-11 |
| AD16 | after the seeds (one run of eight with a lasting dependence across soups, `docs/agora-demo.md`): A6 with the default agora (`promote` 10), with enough seeds per condition to see past the variance; `ArtUseOnce` stays available for a loop-free score | user | 2026-12-11 |
| AD17 | the tournament (A6): a soup's score in a round is the tasks credited in it times (1 + its share of the uses of agora entries by other soups, counted once per cell, entry and epoch); the loser is reseeded from the winner's most numerous genotypes through the shared memory, keeping its own streams and its place in the agora; a round every 250 epochs; 8 seeds x 2 conditions (the tournament and a control), about 3.2 hours, with the user's OK | user | 2026-12-11 |
| AD18 | `docs/tournament-sketch.md` accepted as written (`top` 8, `copies` 4, the `sham` control); the experiment of 16 runs approved | user | 2026-12-11 |
| AD19 | after the A6 experiment (no paired effect; the agora term decides most rounds; lock-in, `docs/agora-demo.md`): step A7, RAM (ED32), next | user | 2026-12-11 |
| AD20 | RAM (A7): a reserved block of 4,096 slots per soup; `lay` puts the artifact in RAM when it fits, and when it does not, the least recently used artifact in RAM gives way; an instruction in RAM costs every `RamDiscount`-th (4), in place of `ArtDiscount` there; no new instruction; single soups too | user | 2026-12-11 |
| AD21 | `docs/ram-sketch.md` accepted; an artifact that leaves RAM dies, as when the reaper kills it; the A7b experiment needs its own OK | user | 2026-12-11 |
| AD22 | reach for RAM, as AD5 for the agora: a template search (`ctemplate`; E's search for `take` and `try`) that finds nothing within its limit searches RAM's artifacts, then the agora; local code always wins | user | 2026-12-11 |
| AD23 | the A7b experiment approved: `RamDiscount` 4 against 1 with `RamSize` 4096 and the default agora, seeds 20261213 to 20261220, 2,238 epochs (16 runs); the A6 sham runs of the same seeds serve as the run without RAM | user | 2026-12-12 |

## 6. Progress

| step | state | date | commit | notes |
| --- | --- | --- | --- | --- |
| A0 | done | 2026-12-10 | 884b4b6 | `tierra-multi` `offset=N` (AD4); `compare-multi` case `eco`: G7 12 of 12 `IDENTICAL` (3 soups, 3,000 epochs, `-m 5`); G7 R0-a 8 of 8; G3 8, G1 17, GR 2, G5 64, GS0/GSR 32 of 32; `s1a-check`, `w-check`, `e-check` pass |
| A1 | done | 2026-12-10 | 8b16e2f | `docs/agora-sketch.md` accepted; AD5-AD11 |
| A2 | done | 2026-12-10 | e879c3a | `tierra/agora.c`; block, mirror, seeds, fallback search (AD5), self-check, `AGOR`; `agora-check` 9 of 9; G7 `agora` 12 of 12, R0-a 8, `eco` 12; G3 8, G1 17, GR 2, G5 64, GS0/GSR 32 of 32; `s1a-check`, `w-check`, `e-check` pass |
| A3 | done | 2026-12-10 | 3f8967d | promotion (`EcoPromote`) and the quota (`AgoraUpdate`); `agora-check` 15 of 15; G7 `agora` (promote 2) 12 of 12 with 3 promotions; R0-a 8, `eco` 12; G3 8, G1 17, GR 2, G5 64, GS0/GSR 32 of 32; `s1a-check`, `w-check`, `e-check` pass |
| A4 | done | 2026-12-11 | d1ead75 | `AGORA` frame, `EMAP`/`ARTIFACT` marks, `tobs.py`, `tierra-observe -w agora`; GUI strip (All soups and Soup pages) and soup-map marks; `e-demo -k N -g ARGS` with `agora.tsv`; `agora-check` 16 of 16; live 3-soup demo and a recording (2 entries promoted by epoch 600); G7 `agora` 12, R0-a 8, `eco` 12; G3 8, G1 17, GR 2, G5 64, GS0/GSR 32 of 32; `s1a-check`, `w-check`, `e-check` pass |
| A5 | done | 2026-12-11 | | demo `runs/a5-demo` watched; headless repeat `runs/a5-rerun` identical; analysis `docs/agora-demo.md`; AD12 |
| A5b | done | 2026-12-11 | daec2ef, ae859f0 | events (kind 7), `ArtUseDown`, `ArtUseOnce`; probes and 4 seeds of 2 settings in `docs/agora-demo.md`; one run (base, seed 20261211) shows soup a depending on c's entry for reproduction; AD13-AD15 |
| A6 | done | 2026-12-11 | 3456f4d | the tournament; 8 seeds x (tn, sham) in `docs/agora-demo.md`: no paired difference (sign test); the agora term decides most rounds; lock-in once a dependence forms |
| A7 | done | 2026-12-12 | 4d45f2f, 6862766, ff5aac4 | RAM (AD20-AD22), `ram-check` 10, G7 `ram`; observer `HELLO` and GUI frame; demo (`docs/agora-demo.md`); A7b experiment (AD23): no paired effect of RAM or its discount over 8 seeds, the seed dominates |
