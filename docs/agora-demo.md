# The agora demo (step A5)

Step A5 of `docs/agora-plan.md`: the multi-soup GUI demo with the agora,
watched live on 2026-12-11, and its analysis.

## The run

- `tools/e-demo -k 3 -g size=65536 runs/a5-demo`: three soups a, b, c of
  the E7 demo (1,000,000 slots each, the same inoculum, a ring, 1
  daughter in 100 emigrating, epochs of 1 M instructions, WorldOffset
  0, 1/3 and 2/3 of the cycle), seed 20261209.
- The agora: 65,536 slots (AD7), `promote` 10, `halflife` 50, floor
  5,461 (size / 4N), 128 entries.
- Stopped from the GUI after 2,238 epochs: about 2.27 G instructions in
  each soup, 10.5 minutes of wall time.
- **Repeated headless** with `-r 2238000000 -i 2` (`runs/a5-rerun`): the
  same instructions, cells and migrants in every soup; the soups, the
  `AGOR` tables and the experiment counters are byte for byte the same.
  The only differences in `core_out` are the wall-clock stamps of the
  genotype records. The time series below come from this run's
  `agora.tsv` (353 samples).

## Which code reached the agora

Two entries, both from soup c; nothing was evicted, compacted or dropped.

| aid | size | entered at barrier | what it is |
| ---: | ---: | ---: | --- |
| 1 | 12 | 1 | the NAND library of `art-lib`, unchanged (`nopX 1000 inp pushB popA inp nand out ret`) |
| 2 | 160 | 83 | a stretch shaped like a whole creature: the start template 1111, NOT+NAND and NAND output code, the reproduction code (`mal call ... divc`) twice, and the end template 1110 |

- Entry 1 was promoted at the first barrier: in soup c the inoculum's
  borrowers used the librarian's artifact 10 times in the first epoch.
- No archived genotype of soup c holds entry 2's code. The longest
  common stretch is 72 instructions, with 0120aef (born at 51 M).
- Soups a and b promoted nothing. In the whole run their own artifacts
  were used 20 and 22 times (`artuse`) against 82 and 45 laid, so no
  artifact of theirs reached 10 uses. Soup c laid 175 and used them
  291 times.
- Every local artifact was reaped (`artreap` equals `lay` in all three
  soups). From about 290 M on, no soup held a local artifact at any
  sample, while 1-6 % of the cells carried `lay`. At the end the two
  agora entries were the only artifacts in the run.

## Who used it

Uses of each entry over the run (execution entering it, `try` at it;
`take` never took from an artifact, `takeart` 0):

| entry | soup a | soup b | soup c | all |
| ---: | ---: | ---: | ---: | ---: |
| 1 (library) | 67 | 84 | 16 | 167 |
| 2 (160) | 35 | 636 | 814 | 1,485 |

- In soups a and b the agora was used 5 and 33 times as often as their
  own artifacts (102 against 20, 720 against 22). In soup c, 830
  against 291.
- **In time the uses came in bursts:**
  - soup a: 66 uses by barrier 58, then a trickle of 36 over 1,500
    barriers, the last at 1,535;
  - soup b: 18 uses by barrier 249, then 528 between barriers 483 and
    496, 51 at 732, and 103 around 1,884;
  - soup c (the origin): 810 uses between barriers 212 and 226, then 20
    over the rest of the run.
- **Who used it** cannot be read from the data the run keeps:
  - No event records a use, and the genebank holds genotypes, not their
    calls.
  - A static scan of the genebanks found 325 to 392 genotypes a soup
    with a template whose complement is not in their own genome but is
    in an entry. Most are `adrf 0001` and `adrb 0000` with a damaged own
    start or end template. Entry 2 holds both 1111 and 1110, but an
    address found by `adr` is not a use.
  - Others are small parasites of 29 instructions (the tail of a copy
    loop with `jmpo 0111`), up to 178 cells, in all three soups. They
    find 1000 in a neighbouring host far more often than in the agora:
    soup b's 178-cell 0029aam lived while the library gained a handful
    of uses.
  - The static scan shows only possible users, not actual ones.
- **The effect on tasks is not measurable:** about 1,650 agora uses
  against about 1 million task credits a soup (NAND alone 317,000 to
  326,000 a soup, about equal in the three).

## How the shares moved

- Until barrier 36 the shares were equal, 21,845 each (U = 0).
- From the first use of c's entries by another soup, c held floor plus
  the whole proportional part: 54,614 slots; a and b held their floors,
  5,461. Soup c's entries filled 12, then 172 of its slots.
- c's decayed `u` peaked at 462 (barrier 484, soup b's burst). It fell
  to 0 by about barrier 1,700, rose to 51 with soup b's uses near 1,884,
  and halved back to 0 by barrier 2,203. While it was 0 the shares were
  equal again (21,845; also briefly near 1,152 and 1,303), as at the
  end.
- **The quota never bound.** Entries used 172 of 65,536 slots; no soup
  came near its share, so no promotion was refused and no entry left.

## Assessment

- **Mechanically the agora works over a full run.**
  - Promotion, the mirror and the fallback reach worked in a run of
    2,238 epochs.
  - The per-barrier self-check never failed.
  - Shares followed the uses.
  - The run repeats exactly.
- **Ecologically it is marginal in this setting.** The demo's artifact
  economy, which feeds the agora, is weak:
  - local artifacts are reaped soon after they are laid and are rarely
    used, so two pieces of code in 2,238 epochs reached `promote`;
  - the agora is then the only durable artifact store, used in bursts,
    by lineages the run cannot name;
  - it had no visible effect on tasks.
- A tournament (A6) on this would compare soups that differ in about one
  use of shared code per epoch.

Open questions for the next step:

- **Supply.** How fast do local artifacts die? Would counting uses with
  decay or a lower `promote` let more code in, or only noise?
- **Attribution.** An event for each agora use, with the user's
  genotype, would name the lineages behind the bursts.
- **Demand.** The demo creatures' borrowers are lost early. Code that
  depends on the agora needs a lineage that keeps calling it.

## The supply probe (step A5b)

Six headless runs of the demo setting, each 2,238 epochs from seed
20261209 (`runs/a5b-*`), with the ecology events read on a second
connection (none dropped). AD13 is `ArtUseDown`, AD14 `ArtUseOnce`.

| run | entries (origin) | local artifacts laid | used | 10+ uses | life, median / max (M work units) | agora uses a / b / c | users | top 3 users' share |
| --- | --- | ---: | ---: | ---: | --- | --- | ---: | ---: |
| `base` (A5 again) | 2 (c) | 302 | 84 | 2 | 7.5 / 26 | 102 / 720 / 830 | 112 | 0.43 |
| `p3`: `promote=3` | 5 (a, b, c) | 194 | 20 | 4 | 9.4 / 27 | 6,455 / 23 / 135 | 125 | 0.95 |
| `once`: `ArtUseOnce` | 0 | 202 | 76 | 0 | 12.0 / 25 | - | 0 | - |
| `once-d10`: + `ArtUseDown=10` | 1 (c) | 4,968 | 177 | 6 | 6.2 / 32 | 213 / 183 / 133 | 495 | 0.03 |
| `once-d50`: + `ArtUseDown=50` | 0 | 87 | 22 | 0 | 8.5 / 22 | - | 0 | - |
| `once-d10-p3`: + `promote=3` | 24 (c 20, a 3, b 1) | 1,407 | 1,257 | 3 | 11.4 / 52 | 226 / 217 / 229 | 590 | 0.03 |

- **The baseline repeats A5 exactly.** Reading the events does not
  change the run.
- **Every run is one evolutionary history.** A setting changes the run
  from the first epoch, so each row differs from the others by chance as
  well as by the setting: the number of `lay` instructions alone varies
  from 87 to 4,968 between the rows.
- **`ArtUseOnce` removes the loops.** With it, the three most active
  users made 3 % of the agora uses instead of 43 % and 95 %; uses came
  from about 500-600 genotypes.
- **`ArtUseDown` does not lengthen the typical life.** Most artifacts
  are never used, and only a use moves an artifact down. The longest
  life went from 26 to 52 M work units with `ArtUseDown=10` and
  `promote=3`.
- **With `ArtUseOnce`, `promote=10` lets almost nothing in.** No local
  artifact reached 10 counted uses in two of the three runs. With
  `promote=3` (and `ArtUseDown=10`) 24 entries came in, 20 of them from
  soup c, and 1,257 of 1,407 local artifacts were used at least once.
- **The agora's share of the activity is still small.** About 670 agora
  uses a run, about 0.1 per soup and epoch, against 255,000 to 281,000
  NAND credits per soup. The NAND counts differ between the runs by more
  than any setting could explain, so their differences are not
  attributed to the settings.

## Seeds (AD15)

The baseline and `ArtUseOnce` + `ArtUseDown=10` + `promote=3` (`odp`),
each from four seeds (`runs/a5b-base*`, `runs/a5b-once-d10-p3`,
`runs/a5b-odp-*`).

- Uses come from the entry tables (`agora-entries.tsv`), which are
  exact.
- The users come from the events. Two baseline runs dropped events in
  soup b (8,284 and 3,164), so their user counts are lower bounds.
- Under `ArtUseOnce` a use is counted at most once per cell and epoch,
  so the uses of the two settings are not on the same scale. The entries
  are.

| seed | base: entries | base: uses (by other soups) | base: top 3 share | odp: entries | odp: uses (by other soups) | odp: top 3 share |
| --- | ---: | --- | ---: | ---: | --- | ---: |
| 20261209 | 2 | 1,652 (822) | 0.43 | 24 | 672 (443) | 0.03 |
| 20261210 | 3 | 1,392 (1,120) | 0.27 | 2 | 16 (11) | 0.19 |
| 20261211 | 3 | 18,839 (18,279) | 0.06 | 2 | 8 (8) | 0.62 |
| 20261212 | 4 | 1,034 (902) | 0.76 | 7 | 518 (349) | 0.05 |

- **The seed matters more than the setting.** `odp` brought in 24, 2, 2
  and 7 entries; the baseline 2, 3, 3 and 4. `odp` does not reliably
  raise the supply.
- **Without `ArtUseOnce` a few genotypes often make most of the uses**
  (top 3 share up to 0.76).
- **One run shows a lasting dependence across soups:** baseline, seed
  20261211.
  - Entry 3 is 251 instructions from soup c, promoted at barrier 470.
    It holds NAND code and the reproduction code (`mal`, `call`,
    `divc`) three times.
  - From about 1,500 M instructions to the end, soup a used it 17,900
    times. The uses came from 3,419 genotypes of many sizes; the largest
    user made 342.
  - These genotypes carry `call 01010`. Its target, `10101`, is not in
    their own genomes but stands in entry 3 just before the reproduction
    code: soup a's creatures call part of their reproduction from the
    agora.
  - Soup c's decayed `u` rose to 2,270 and its share to 54,614 slots.
- In the other seven runs the agora stayed marginal: at most a few
  uses per soup and epoch.

The agora can carry code that another soup's population comes to depend
on, but it did so in one run of eight, under the default promotion. A
tournament (A6) that scores soups by the agora would need many seeds per
setting to see past this variance.

## The tournament (A6)

The setting of `docs/tournament-sketch.md` section 9 (AD17, AD18):
- the demo setting with the default agora and a round every 250 epochs,
  so 8 rounds in 2,238 epochs;
- each of the seeds 20261213 to 20261220 run with the tournament (`tn`)
  and with its `sham` (`runs/a6-{tn,sham}-SEED`, `build/a6-exp.sh`).

The tasks come from the three soups' `core_out`; the entries and the
uses by other soups from `agora-entries.tsv`. The uses there are the
agora's own count, not the tournament's once-counted one. Every run's
three `tournament.tsv` files were equal.

| seed | tn: tasks | tn: entries | tn: uses by other soups | sham: tasks | sham: entries | sham: uses by other soups |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 20261213 | 3,428,794 | 3 | 3,422 | 4,323,890 | 69 | 1,517,119 |
| 20261214 | 3,071,633 | 5 | 2,299 | 3,142,670 | 3 | 5,273 |
| 20261215 | 4,151,467 | 26 | 1,236,078 | 2,046,724 | 0 | 0 |
| 20261216 | 5,935,080 | 16 | 6,141 | 4,502,573 | 4 | 15,378 |
| 20261217 | 3,364,823 | 4 | 43,122 | 3,169,890 | 5 | 51,002 |
| 20261218 | 3,756,787 | 4 | 7,535 | 4,585,481 | 1 | 3 |
| 20261219 | 3,303,551 | 6 | 384,396 | 2,486,275 | 2 | 26 |
| 20261220 | 2,482,218 | 27 | 546 | 2,329,810 | 5 | 587 |

**Paired by seed (two-sided sign test over 8 pairs):**

| measure | tn higher | sham higher | p | median, tn / sham |
| --- | ---: | ---: | ---: | --- |
| tasks | 5 | 3 | 0.73 | 3.40 M / 3.16 M |
| entries | 6 | 2 | 0.29 | 5.5 / 3.5 |
| uses by other soups | 3 | 5 | 0.73 | 6,838 / 2,930 |

- **No measure differs between the conditions** at this size. As
  section 9 said, only a large effect could have shown.
- **The agora term decides most rounds.** In 39 of the 64 replacements
  the winner did not have the most tasks of the round. The uses by other
  soups are usually concentrated on one soup's entries, so that soup's
  factor is near 2, while the tasks of the three soups differ by much
  less.
- **The same soup often wins every round.** The winner of the 8 rounds
  was one soup 8, 8, 7, 7 and 7 times in five of the runs.
- **A lasting dependence across soups appeared in 2 of 8 tournament runs
  and 1 of 8 sham runs.** A lasting dependence here means more than
  100,000 uses of one entry by other soups.
  - In tn 20261215, entry 1 of soup c entered at barrier 350: 103
    instructions, used 565,000 times by a and 652,000 times by b. Soup c
    won rounds 2 to 8.
  - In tn 20261219, two entries were used by every soup about 80,000 to
    126,000 times each: entry 3, 109 instructions from soup a, and entry
    2, 139 instructions from soup c. Soup c won all 8 rounds.
  - In sham 20261213, 69 entries, and one of them was used 1.5 M times
    by other soups.
- **A lock-in.** Once one soup's entry is used by the others, that soup
  wins, and the losers are reseeded with its genotypes. Those genotypes
  use the same entry, so the reseed adds to the winner's uses. In
  20261215 soup c's once-counted uses by other soups were 80,000 to
  181,000 in every round from round 2 on.

The tournament spreads a dependence once one has formed. In 8 pairs it
did not make dependences form more often, and it did not change the
tasks.

## RAM (A7): the demo

`tools/e-demo -k 3 -g size=65536 -x RamSize=4096` (seed 20261209):
- watched with the GUI for 5,358 epochs (`runs/a7-demo`);
- repeated headless for 2,238 epochs (`runs/a7-rerun`) to compare with
  the A5 baseline of the same seed and length (`runs/a5b-base`).

The headless run equals the demo up to its end, as in A5: the same 32
entries, and entry 5 used exactly 177,705 times by soup a in both. From
epoch 2,238 to 5,358 the demo added only about 50 lays and no entry.

The rerun dropped events (a 23,115, b 12,279, c 31,792), so the tables
built from events are lower bounds. The numbers below come from the
checkpoints.

| soup | lays: RAM / A5 | local artifact uses: RAM / A5 | instructions in RAM | left RAM by LRU | NAND: RAM / A5 | all tasks: RAM / A5 | work units: RAM / A5 |
| --- | --- | --- | ---: | ---: | --- | --- | --- |
| a | 6,208 / 82 | 140,150 / 20 | 9.7 M | 5,731 | 424,756 / 317,511 | 1.18 M / 1.46 M | 1.91 G / 2.28 G |
| b | 6,622 / 45 | 64,112 / 22 | 21.9 M | 6,184 | 489,275 / 325,767 | 1.31 M / 1.50 M | 1.95 G / 2.27 G |
| c | 1,425 / 175 | 1,422 / 291 | 12.9 M | 918 | 459,896 / 319,867 | 1.26 M / 1.47 M | 2.20 G / 2.27 G |

The agora:

| | RAM | A5 |
| --- | ---: | ---: |
| entries | 32 (a 11, b 12, c 9) | 2 (from c) |
| uses by other soups | 683,159 | 822 |
| uses in the origin soup | 460,223 | 830 |

- **Laying became worth it.**
  - Each soup laid 8 to 147 times as often, and local artifacts were
    used up to 7,000 times as often.
  - A RAM artifact is reachable from the whole soup through the fallback
    search (AD22), not only from its neighbours.
  - RAM was full most of the time: 92 % of soup a's and b's artifacts
    left it by LRU.
- **The agora filled.** 32 entries, the first ones from barrier 27, the
  last by barrier 990. Three entries carry most uses:
  - entry 5, 372 instructions from soup b, entered at barrier 87, used
    177,705 times by soup a;
  - entries 16 and 17, adjacent, 146 instructions from soup c and 341
    from b, entered at barriers 222 and 235. Each soup used them almost
    equally often (a 92,973 and 93,027): a run from one into the other,
    the loop of probe p3.
- **The discount that matters is the agora's, not RAM's.**
  - Instructions in RAM were 0.4 to 1 % of all, saving 7 to 16 M of work
    units a soup.
  - The soups did 46 to 336 M more instructions than work units. Almost
    all of that is code run in the agora, where `ArtDiscount` 4 applies
    (AD9).
- **More NAND, fewer tasks.** NAND rose by 34 to 50 %, while all tasks
  together fell by 12 to 19 %.
- **The activity faded.** The uses of the agora reached 90 % of their
  final count by barrier 1,600 to 1,680, and almost stopped by 2,238.
  Afterwards the population moved to larger cells: about 1,100 to 1,400
  instructions at epoch 5,358, against about 500 at 2,238.
- **One seed.** RAM changes the run from its first `lay`, so this is one
  history against another. Step A7b (AD23) compares `RamDiscount` 4 and
  1 over 8 seeds, with the A6 sham runs of the same seeds as the runs
  without RAM.

## RAM (A7b): the experiment

AD23: `RamSize` 4096 with `RamDiscount` 4 (`runs/a7b-d4-<seed>`) and
with `RamDiscount` 1, the discount off (`runs/a7b-d1-<seed>`).
- Seeds 20261213 to 20261220, 2,238 epochs, the default agora; 16 runs,
  all exit 0 (`build/a7b-exp.txt`).
- The runs without RAM are the A6 sham runs of the same seeds
  (`runs/a6-sham-<seed>`). A sham run equals the same run without the
  tournament; `agora-check tourney-sham` checks this.
- Sums over the three soups, from the checkpoints. Sign tests over the
  8 seeds, two-sided. The full table is in `build/a7b-analysis.txt`.

| seed | tasks: none / d1 / d4 | NAND: none / d1 / d4 | lays: none / d1 / d4 | entries: none / d1 / d4 | uses by other soups: none / d1 / d4 |
| --- | --- | --- | --- | --- | --- |
| 20261213 | 4.32 M / 2.32 M / 2.80 M | 1.45 M / 0.72 M / 0.74 M | 26,117 / 2,853 / 328 | 69 / 2 / 0 | 1,517,119 / 1,980 / 0 |
| 20261214 | 3.14 M / 1.90 M / 1.92 M | 1.20 M / 0.64 M / 0.60 M | 381 / 7,696 / 199 | 3 / 10 / 2 | 5,273 / 27,390 / 1,054 |
| 20261215 | 2.05 M / 2.78 M / 2.61 M | 0.68 M / 0.88 M / 0.73 M | 139 / 136 / 168 | 0 / 1 / 4 | 0 / 73 / 13,888 |
| 20261216 | 4.50 M / 2.73 M / 2.27 M | 1.00 M / 0.74 M / 0.71 M | 196 / 20,303 / 11,442 | 4 / 5 / 62 | 15,378 / 1,960 / 7,696 |
| 20261217 | 3.17 M / 2.43 M / 2.88 M | 0.82 M / 0.79 M / 0.76 M | 148 / 1,791 / 3,519 | 5 / 27 / 2 | 51,002 / 762,472 / 47 |
| 20261218 | 4.59 M / 2.53 M / 2.19 M | 1.14 M / 0.74 M / 0.64 M | 168 / 4,986 / 12,750 | 1 / 14 / 10 | 3 / 25,656 / 14,875 |
| 20261219 | 2.49 M / 2.80 M / 3.17 M | 0.89 M / 1.13 M / 1.05 M | 1,196 / 120 / 256 | 2 / 2 / 5 | 26 / 73,383 / 18,876 |
| 20261220 | 2.33 M / 2.75 M / 3.42 M | 0.71 M / 0.66 M / 0.82 M | 1,715 / 178 / 916 | 5 / 6 / 3 | 587 / 12,210 / 140 |

| comparison | tasks | NAND | lays | entries | uses by other soups |
| --- | --- | --- | --- | --- | --- |
| d4 against none (higher : lower, p) | 3 : 5, 0.73 | 3 : 5, 0.73 | 4 : 4, 1 | 4 : 4, 1 | 3 : 5, 0.73 |
| d1 against none | 3 : 5, 0.73 | 2 : 6, 0.29 | 4 : 4, 1 | 6 : 1, 0.13 | 6 : 2, 0.29 |
| d4 against d1 | 5 : 3, 0.73 | 2 : 6, 0.29 | 5 : 3, 0.73 | 3 : 5, 0.73 | 2 : 6, 0.29 |

- **No paired effect.** Neither RAM nor its discount moved tasks, NAND,
  lays, entries or the uses between soups consistently. The only
  consistent difference is that RAM code runs in RAM at all (8 : 0,
  p = 0.008, in both conditions).
- **The demo seed was not typical.** In seed 20261209 RAM raised lays
  47-fold and the uses between soups 830-fold (the demo above). Over
  these 8 seeds, the medians of lays are 288 without RAM, 2,322 with d1
  and 622 with d4; in 3 of the 8 seeds RAM lowered them. Seed 20261213
  shows the reverse of the demo: without RAM its agora had 69 entries
  and 1.5 M uses between soups, with RAM 2 and 0 entries.
- **Seed against setting, again.** As in A5b and A6, the seed changes
  the outcome far more than the setting. Between seeds, tasks differ by
  a factor of 2.2 in each condition. Within a seed, a setting changes
  the history from its first difference, so only the paired signs
  count, and they do not agree.
- **What RAM does, mechanically.** The mechanism works in every run.
  Every artifact laid entered RAM, none was too large, and RAM code ran
  in every run, a median of 2.5 M instructions with d4 and 0.8 M with
  d1. Its share of all instructions stayed below 1 %, so the discount
  saves little work. Wider reach (AD22) gives laying a chance; whether
  a population takes it depends on the history.
