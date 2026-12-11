# The tournament: a sketch (step A6)

Step A6 of `docs/agora-plan.md` puts selection on whole soups. AD16 and
AD17 fixed the score, the replacement, the cadence and the size of the
comparison. This sketch adds the details for review.

## Contents

1. Mode and activation
2. The round
3. The score
4. Winner and loser
5. The reseed
6. The sham (the control)
7. Output
8. Determinism, tests, gates
9. The experiment
10. Open points

## 1. Mode and activation

- **The run.conf line.** `tournament every=N [top=K] [copies=C] [sham]`
  on a line of `tierra-multi`'s configuration:
  - `every` is the round, in epochs (AD17: 250);
  - `top` is the winner's genotypes sent (default 8);
  - `copies` is the cells of each (default 4).
- **What it needs.**
  - The agora (the share in the score comes from it) and at least 2
    soups. `tierra-multi` refuses the line otherwise.
  - World W in every soup (the score counts tasks).
- **The old world is unchanged.** Without the line nothing new runs: no
  extra counting, no extra shared memory traffic.

## 2. The round

At the barrier that ends epoch `e`, when `(e + 1)` is a multiple of
`every`, after the agora's update:

1. Each soup has already published, before the barrier:
   - its tasks credited since the last round (the sum of the nine task
     counters of `EXPR`, as a difference);
   - its once-counted uses of other soups' entries since the last round,
     by origin soup (section 3);
   - if it may be the winner, its top genotypes (section 5).
2. After the barrier every soup computes the same scores, winner and
   loser from the published values, in soup order.
3. The loser reseeds; the others go on.
4. The counters start again.

## 3. The score

`score(i) = T(i) * (1 + S(i))`

- `T(i)`: tasks credited in soup i during the round.
- `S(i)`: soup i's share of the agora uses in the round:
  - `S(i) = V(i) / sum over j of V(j)`, where `V(i)` counts the uses of
    soup i's entries by cells of the other soups;
  - 0 when no soup's entries were used.
- **Counting the uses.**
  - A use counts at most once per cell, entry and epoch (as AD14), and
    running on from one entry into the next is no use.
  - This counting is separate from the agora's own `u`, which stays as
    it is (AD16: the default agora). With `ArtUseOnce` on, the two
    counts agree.
- **Exact arithmetic.** In integers: `T(i) * (V + V(i))` compared over a
  common `V`, in 128 bits, so every soup gets the same order.

## 4. Winner and loser

- The winner has the highest score, the loser the lowest.
- **Ties:** the winner is the lowest index among the highest, the loser
  the highest index among the lowest.
- **No replacement:** if all scores are equal, nothing happens.
- One soup is replaced per round. With 3 soups and 9 rounds a run has at
  most 9 replacements.

## 5. The reseed

**The winner publishes** in a buffer of the shared memory, at most 64 KB:

- its `top` most numerous genotypes among the cells of the slicer queue,
  by population, ties by size and then label;
- each genotype's code is read from the memory of its first cell in
  queue order;
- a genotype that does not fit the buffer is left out.

Every soup that might win publishes. Only the winner's buffer is read.

**The loser:**

1. **Every cell dies**, by the reaper until `NumCells` is 0, then
   artifacts too. This is the whole-soup death path that exists already
   (`bookeep.c`): ecology E's records are cleared, and the agora
   entries' records are made again (`AgoraRestore`).
2. **The new cells come in** through the immigrant path (`immigrate`),
   `copies` of each published genotype, in order. Each goes to an
   address drawn from the loser's own stream.

**What the loser keeps:**

- its random streams, its index, its place in the ring, its world phase
  (`WorldOffset`);
- its agora: entries, shares and `u` belong to the agora, not to the
  cells;
- its genebank, which gains the winner's genotypes like any immigrants.

**What it loses:** every cell, colony and local artifact.

## 6. The sham (the control)

`tournament ... sham` does everything except the reseed:

- the counts, the scores, the winner and loser, and the output;
- the publications of genomes too, so the memory traffic is the same.

The control of the experiment is the same run with `sham`. It differs
only in the replacements.

## 7. Output

Each soup writes `tournament.tsv` in its directory, one line per round:

- the round, the epoch;
- the winner, the loser (`-` when all scores are equal);
- the cells sent (the winner's genotypes published times `copies`);
- the sum of V;
- per soup T and V. The score follows from them (section 3).

All soups compute the same line, so the files must be equal; the tests
compare them.

## 8. Determinism, tests, gates

- **Determinism.** Every input comes from the published counters; the
  reseed uses only the loser's stream; no wall clock.
- **`tools/agora-check`, new cases:**
  - `tourney-equal`: the soups' `tournament.tsv` files are equal;
  - `tourney-reseed`: after a round, the loser holds only the winner's
    genotypes, in `top` x `copies` cells;
  - `tourney-sham`: the same scores and order as without `sham`, and no
    soup lost its cells;
  - `tourney-refuse`: the line without the agora is refused.
- **`tools/compare-multi`, case `tournament`:** the `agora` case plus a
  tournament every 500 epochs. Every build gives the same result (G7).
- **All earlier gates unchanged.**

## 9. The experiment

- **Settings.** `tools/e-demo -k 3 -g size=65536 -T 'every=250'` (and
  with `sham`), 2,238 epochs, seeds 20261213 to 20261220.
  - 16 runs, about 12 minutes each, about 3.2 hours (AD17).
  - Run one after the other under `systemd-inhibit`.
- **Measures** (per run, with the control as the comparison):
  - the tasks credited in the whole run;
  - the agora uses by other soups;
  - the entries;
  - the number of replacements;
  - whether a lasting dependence across soups (as in seed 20261211)
    appears more often.
- **The test.** A paired comparison by seed: a sign test over the 8
  pairs for the tasks and for the agora uses. With 8 pairs, only a large
  effect can show; this is a pilot, as in E.

## As built (A6)

- **The code.**
  - `tierra/multisoup.c`: `tnpublish`, `tnround_end`, `insert_box`
    (shared with the immigrants);
  - `tierra/ecology.c`: the tournament's use set (`tnset`), apart from
    AD14's;
  - `tierra/tierra-multi.c`: the `tournament` line;
  - `tierra/multisoup.h`: `MsTourney`, `MsTnPub` and the `top` boxes;
    the magic is now `TSM5`.
- **The top genotypes** are those of the live cells of the cell table
  (artifacts and agora records left out); the code of each is that of its
  first cell in the table. A genotype is a size and a label.
- **Order at the barrier:** the agora's update, `EcoEpoch`, the round
  (and the reseed), then the epoch's immigrants. An immigrant that
  reaches the loser in the round's epoch lives on among the winner's
  cells.
- **The dead cells** end with code `tourn` (`REAP_TOURNAMENT`) in the
  thread analysis.
- **A fix in the whole-soup death path** (`bookeep.c`):
  - after the clear, the agora's records are made again and the first
    took the cell where the slicer and the reaper queues start;
  - the first new cell then joined a queue that held an agora record,
    and the slicer ran it ("a live cell without world state");
  - the queues now start at the first free cell, where `GetFreeCell`
    puts the next cell;
  - without the agora that cell is free and nothing changes.
- **The tests.**
  - `tools/agora-check`: the cases `tourney-equal`, `tourney-reseed`,
    `tourney-sham`, `tourney-refuse`.
    - `tourney-sham` checks more than the sketch asked: the sham run's
      counters, cells and agora equal those of the same run without the
      tournament.
    - `tourney-reseed` checks the cells, genotypes and sizes of the
      loser from its `soup_out`.
  - `tools/compare-multi tournament` (G7).
- **`tools/e-demo -T`** adds the line.

## 10. Open points

- `top` 8 and `copies` 4: 32 cells start the loser again. The E7 demo
  started a soup with 14.
- The winner may itself have lived on the agora's code. The loser then
  gets cells that depend on the same entries, which it keeps.
