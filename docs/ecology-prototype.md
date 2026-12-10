# Ecology E: the prototype (step E7)

This note describes the prototype of ecology E as it stood when the user
accepted it on 2026-12-10. It records what the GUI shows, what the demo
runs measured, which of the new instructions evolution kept, and the bugs
the demos found. It is a description, not a test. The design is in
`docs/ecology-sketch.md`, the steps and decisions (ED1-ED40) in
`docs/ecology-plan.md`.

## The demo

`tools/e-demo` (`exp/README.md`) builds the demo: two of each demo creature
of `tools/egen.py` side by side in a soup of 1,000,000 from `tierra/si-E`:

- the librarian `art-lib`, which lays its NAND routine as an artifact;
- the borrower `art-borrow`, which calls artifacts;
- the donor `take-donor` and the taker `take-copy`;
- the tester `try-tester`;
- the tissue creature `thread-task`, with a second CPU;
- the colonial creature `col-role`, whose members pick NOT or NAND by
  role.

The genetic operators are on. `-k 3` makes a ring of three soups for
`tierra-multi`, one daughter in 100 emigrating, each soup a third of the
world's cycle later. The user watched the demo only as a multi-soup run in
the GUI (`tierra-gui --multi`).

The settings the user accepted (ED37 to ED40):

| setting | value | decision |
| --- | --- | --- |
| `WorldPeriod` | 50 M work units | ED37 |
| `WorldFactor` | 8 for each of the nine tasks | ED37 |
| `SizDepSlice`, `SlicePow` | 1, 0.9 | ED34, ED37 |
| `WorldMeritMax` | 64 | ED40 |
| `WorldInflow`, `WorldPoolMax`, `WorldTakeDiv` | 50, 1000, 100 | ED38, ED39 |
| `ArtDiscount` | 4 | ED38 |
| `MaxCellSize` | 2000 | ED39 |

## What the GUI shows

Section 6 of the plan lists the views: tasks, zoom, threads (CPUs per
cell), colonies, artifacts, transfers by `take` and trials by `try`. E7
added the following:

- The World tile's tooltip shows the full bonuses left in each task pool.
- The observer keeps two frame queues per client, so that a subscribed
  client still gets its replies at full speed.
- The GUI gathers live changes every 200 ms and rebuilds the genotype
  table at most once a second. Before, three soups of 1,000,000 froze it
  within 30 M instructions.

The single-soup recording `runs/e7-rec60` has screenshots of tasks,
colonies and zoom (`shot-*.png`).

## The demo runs

Each run is three soups. "M" and "G" count instructions per soup.

| run | settings | length | outcome |
| --- | --- | --- | --- |
| `e7-multi-2201` | ED34/ED35: `WorldPeriod` 200 M, factor 1, `SlicePow` 0.8 | 1.0 G | every E instruction and every task gone by 300 M; cells shrank from 130 to about 90 |
| `e7v/v0`-`v4` | headless probes, 600 M | 0.6 G | see ED37; v4 (factor 8, `SlicePow` 0.9, 50 M) the only stable variant |
| `e7-multi-v4` | ED37 | 2.3-3.2 G | tasks in ~70 % of cells, ORN and AND evolved, XOR lost; soup b bloated (genomes to 14,753) and collapsed to 523 cells; `take`, `try`, `lay` rare |
| `e7-multi-pool` | + pools (inflow 200), `ArtDiscount` 4 | 0.74-0.77 G | pools never ran dry; soup b bloated (genomes to 136,823) and stopped on lost memory (bug 1) |
| `e7-multi-pool2` | + inflow 50, `MaxCellSize` 2000 | 0.56-0.61 G | stopped on a division by 0 (bug 2) |
| `e7-multi-pool3` | the same, bugs fixed | 1.7-2.2 G | stable; tasks spread (one soup: XOR 78 k, ANDN 59 k, ORN 45 k credits); genomes at the cap (mean 1,100-1,900), 400-700 cells, 25-90 births per M |
| `e7-multi-merit64` | + `WorldMeritMax` 64 (accepted) | 3.1 G | stable; see below |

### The accepted run, `runs/e7-multi-merit64`

The three soups ran 3.13 to 3.16 G each and stopped cleanly. Migrants
moved both ways: 3,368 to 5,017 per soup.

**Population.** About 3,000 cells of 150 at the start. From 1.7 G on the
soups held 800 to 1,000 cells. Genomes stopped growing at a mean of about
700 to 830. Births ran at 120 to 180 per million instructions. In the
pool3 run without the merit cap: 400 to 700 cells, genomes at the cap,
25 to 90 births.

**Tasks** (credits over the run, per soup):

| task | a | b | c |
| --- | ---: | ---: | ---: |
| NOT | 361 k | 518 k | 532 k |
| NAND | 366 k | 524 k | 541 k |
| AND | 172 k | 184 k | 185 k |
| ORN | 271 k | 347 k | 352 k |
| ANDN | 14 k | 24 k | 19 k |
| XOR | 3.2 k | 53 | 7 |

OR, NOR and EQU stayed under 300.

**Pools at the end.**

- The pools of the common tasks were nearly empty: NOT and NAND at 4 to
  13 % in every soup, ORN at 4 to 6 % in two soups, AND at 33 % in one.
- A cell credited such a task got 34 to 46 % of the full bonus on
  average.
- ANDN, done by 60 to 130 cells a soup, still paid the full bonus.

**New instructions in the genomes**, as the share of banked genotypes (by
largest population) that hold each:

| instruction | a | b | c |
| --- | ---: | ---: | ---: |
| `divc` | 95 % | 94 % | 96 % |
| `lay` | 66 % | 78 % | 77 % |
| `split` | 24 % | 2 % | 1 % |
| `take` | 8 % | 2 % | 6 % |
| `try` | 2 % | 6 % | 3 % |

`inp`, `out` and `nand` are in 99 to 100 %.

**Counters** (per soup, over the run):

| counter | per soup |
| --- | --- |
| `lay` | 1,222 to 1,880 |
| artifact uses | 87 to 611 |
| `take` | 5,354 to 12,917 |
| instructions taken | 32 k to 60 k |
| `try` | 3,705 to 6,643 |
| `try` with a task | 875 to 4,210 |
| `split` | 158 k in soup a, 2.8 k and 16 k in the others |
| colonies formed (`divcjoin`) | 39 k to 61 k |
| colony deaths | 13 k to 20 k |

## What evolution kept

- **`inp`, `out`, NOT and NAND** in every run with a factor of 8.
- **`divc`** in 92 to 99 % of the genotypes of every run with pools. In
  the accepted run, colonies formed (39 k to 61 k joins a soup over the
  run), but at the end no colony of two or more lived in any soup.
- **AND, ORN and, at a small scale, ANDN.** They lasted once the pools made
  a common task pay less.
- **`lay` as an instruction.** It was carried by most genotypes only once
  merit was capped (`WorldMeritMax` 64), and by every banked genotype after
  1.5 G (6 to 13 copies a genome). Laying itself stayed rare: 1,222 to
  1,880 artifacts a soup over the run, against roughly 450,000 births. At
  the end 1 to 19 artifacts lived, none of them used.
- **`take` and `try`.** They stayed alive but rare. A wave of `take`/`try`
  appeared between 200 and 400 M in the v1 probe. In pool3 one soup
  carried `try` in 57 % of its genotypes.
- **Threads.** They spread in some soups and runs (81 % of the genotypes of
  one pool3 soup), not in others.
- **XOR.** It appeared in several runs and was lost again in all but one
  soup.

## Dynamics of the accepted run

The three soups went through the same three eras at about the same time.

| era | cells | genome | births per M | what the genomes held |
| --- | ---: | ---: | ---: | --- |
| 0 to 0.5 G | 1,800 to 2,900 | 180 to 350 | 115 to 370 | 3 to 5 `out`; threads in soup a (52 to 66 % of genotypes) |
| 0.5 to 1.5 G | 1,200 to 1,900 | 320 to 530 | 100 to 240 | `lay` spread (b, c by 0.75 G, a by 1 G); `take` in 28 to 57 % of soup a's genotypes and 10 to 21 % of soup c's |
| 1.5 to 3.1 G | 760 to 990 | 670 to 910 | 120 to 150 | every genotype `lay` and `divc`; `take` and `split` nearly gone; 11 to 17 `out` a genome; `try` back in 20 to 23 % of soup b's genotypes after 2.75 G |

**The sweep at 1.5 G.**

- One genotype, 636 instructions with 10 `out` and 5 `lay`, appeared in
  soup b at 1,393 M. The same code reached soup c at 1,404 M and soup a at
  1,471 M by migration.
- Its descendants took over all three soups. Genomes jumped from about
  450 to 700, cells fell from about 1,500 to 950, and genotypes halved.
- Work per instruction copied (`RepInstEf`) fell from 8 to 21 to 7.2 in
  every soup, and generations per 100 M doubled in soup a.
- After the sweep genomes kept growing slowly, to 800 to 910, by adding
  more copies of the task code: `out` and `nand` per genome rose from 11
  to 17.

**The world phases.** In all three soups births ran 8 to 10 % higher and
cells 4 to 8 % higher in phase B (ANDN, ORN, EQU) than in phase A (AND,
OR, XOR). ORN was the more common task. Genome size did not follow the
phases.

**Turnover.**

- The most common genotype changed 653 to 780 times a soup, among 173 to
  239 distinct genotypes. After the first 0.5 G it held a median of 4 to
  6 % of the cells.
- 21 genotypes with 10 or more cells had the same code in all three soups.
- The soups went through 359 to 468 generations.

**The end state.**

- 48 to 66 % of the live cells had not yet been credited a task.
- Of the rest, most did NOT, NAND, AND and ORN, or these and ANDN.

## Bugs the demos found

1. **Lost memory with one colony (since E3).** When one colony was the
   whole reaper queue, the reaper run from a member's `mal` reaped that
   colony and the executing cell with it. `mal` then gave the new block to
   the dead cell, and the block was lost for good. Run `e7-multi-pool`
   lost 273,646 slots and stopped at the first cosmic ray into them.
   - **Fix:** with ecology E the reaper reaps nothing when the only entry
     holds the executing cell.
   - **New check:** `CheckpointRead` refuses lost memory.
   - **Test:** e-check `colony-alone`.
   - Commit 6bf2f12.
2. **Division by zero in the birth operators (V6.02).** When the `mal` of a
   size-changing operator failed, the daughter was left empty and
   `DeletionInst` divided by 0. `MaxCellSize` made this frequent.
   - **Fix:** the operators return on a daughter or mate under 2, and an
     operator that would pass `MaxCellSize` is refused.
   - **Test:** e-check `cell-max-ops`.
   - Commit d311da8.

## Not done

The overnight probe of 20 G from `0120aaa` (plan, E7) was not run. It
remains optional, with the user's OK. The demo uses `tools/e-demo`
instead of a soup file `si-E-demo`.
