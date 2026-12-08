# S0-si0: plain Tierra, measured

Pre-registration: [`exp.toml`](exp.toml). Tools: [`../README.md`](../README.md).
Artifacts: `runs/S0-si0/<seed>/` (not tracked). Host H1.

**Status: done 2026-12-08, all five seeds.** Every number below is from
`runs/S0-si0/report/across.md` and `runs/S0-si0/<seed>/report/report.md`
(`tools/s0-report`), which name the directory each number comes from.

## Runs

| seed | evolution and assays (`tools/s0`) | lineage and classifier, final |
|---|---|---|
| 20261129 | 2026-12-07 22:17 - 23:52, commit `39125a3` | 2026-12-08, `8c17e19` |
| 20261130 | 2026-12-08 00:04 - 01:12, `7c58145` | 2026-12-08, `8c17e19` |
| 20261131 | 01:12 - 02:24 | 2026-12-08, `8c17e19` |
| 20261201 | 02:24 - 03:37 | 2026-12-08, `8c17e19` |
| 20261202 | 03:37 - 04:54 | 2026-12-08, `8c17e19` |

Lineage and classification were made again with the fixed tools (see
Corrections); the assay pairs come from `lineage/lineages.tsv`, which is
byte-identical before and after for all five seeds, so no assay was
repeated. Outputs from before are kept as `*.pre-8c17e19/` (and
`lineage.pre-96398b1/` for 20261129).

## Replication check

The fresh run of seed 20261129 reproduces `runs/2026-11-29-gb1`, made
with the gnu89 binary: all 1243 genotypes both genebanks hold with origin
below 700 M have the same genome hash, parent and origin. **IDENTICAL.**

## Measures: median (range) over the five runs

| measure | value |
|---|---|
| M1 genotypes; steps with a saved parent | 1167 (1047-1247); 640 (558-717) |
| M1 steps by class | degradation 310 (222-411), optimization 82 (46-103), neutral 99 (87-115), same 78 (61-249), innovation 24 (21-37), exploitation 8 (7-11) |
| M1 behaviour | self 484 (418-631), none 437 (291-551), dependent 143 (85-303), self-variant 63 (36-78) |
| M2 main-lineage child-vs-parent pairs | 11 (7-17), of which not assayable 4 (1-7) |
| M2 beneficial, assayable | raw 3 (1-7), Holm 2 (1-7) |
| M2 deleterious, assayable | raw 1 (0-2), Holm 0 (0-2) |
| M2 no difference, assayable | raw 4 (3-5), Holm 5 (3-6) |
| M2 under the original rule | beneficial 3 (1-7), deleterious 1 (0-2), no difference 8 (5-10) |
| M3 cost per daughter | ancestor 809; main-lineage ends 226 (209-292) |
| M4 invades when rare | 2 (2-7) |
| M4 frequency dependent | 0 (0-2); only seed 20261202 has any (2) |
| M5 genebank alone | parent not found 46.6 % (39.3-49.9), chains with a gap 99.3 % (99.0-99.6), reaching the ancestor 8 (4-12) |
| M5 genebank + census | parent not found 0.7 % (0.6-1.0), chains with a gap 79.7 % (61.5-98.1), reaching the ancestor 237 (23-442) |
| M6 end beats ancestor at 1:1 | 7 of 10 (4-9); ancestor beats end 2 (0-6) |

Per run:

| seed | M2 beneficial / deleterious / no diff / not assayable | M4 invade, freq. dep. | M6 end / ancestor gains (1:1) | M3 end cost |
|---|---|---|---|---|
| 20261129 | 7 / 0 / 3 / 7 | 7, 0 | 4 / 6 | 219 |
| 20261130 | 1 / 1 / 4 / 1 | 2, 0 | 9 / 0 | 292 |
| 20261131 | 3 / 0 / 4 / 5 | 2, 0 | 5 / 5 | 226 |
| 20261201 | 2 / 1 / 4 / 4 | 2, 0 | 9 / 0 | 251 |
| 20261202 | 3 / 2 / 5 / 1 | 3, 2 | 7 / 2 | 209 |

(M2 raw, assayable pairs.)

## Findings

1. **Plain Tierra improves, but on the main lineages most steps do not
   change fitness.** Over the five runs, the 40 assayable main-lineage
   steps include 16 beneficial and 4 deleterious ones (raw; Holm leaves 14
   and 2); 20 show no difference. Cost per daughter falls from 809 to
   about 226 instructions. Seed 20261129, the only one looked at first,
   is the most favourable run (7 beneficial, 0 deleterious); the other
   four have 1-3 beneficial steps each.
2. **Every self-replicating main-lineage end beats the ancestor.** Of 30
   ends that breed true alone, 29 win 20:0 against 0080aaa and 1 shows no
   difference. Of the 7 dependent ends, 5 win.
3. **In two runs out of five the most populous genotypes are sterile.**
   In 20261129 and 20261131, the 12-13 instruction genotypes with the
   largest populations do not replicate alone, next to three contemporary
   hosts or next to the ancestor. All 11 main-lineage ends of this kind
   in these two runs lose 0:20 to the ancestor (two sterile ends in other
   runs show no difference), and these two runs hold 12 of the 18
   not-assayable pairs.
   Choosing main lineages by MaxPop, as pre-registered, picks them. That
   other genotypes keep producing them is a hypothesis, not tested.
   **Addendum 2026-12-08: the birth events refute it** (below).
4. **The classifier agrees with the assay where cost decides.** On
   assayable main-lineage steps, `optimization` steps win in 12 of 15 and
   `neutral` steps show no difference in 15 of 16. `degradation` is mixed
   (3 wins, 2 losses, 1 no difference): a higher cost per daughter alone
   can still win the soup. (Before the correction below, the classifier
   compared about a third of the steps with the wrong genotype, and this
   finding looked the other way.)
5. **The genebank alone does not give a lineage, and the census only
   partly.** With the genebank alone, nearly half the parent names cannot
   be resolved and 99 % of chains break. The census every 1 M
   instructions resolves almost every parent link, but 61-98 % of chains
   still break somewhere, mostly in the second half of a run. A full tree
   needs the birth events from the observer.

## Corrections made during the experiment

- **Not-assayable rule** (`9870a2d`, 2026-12-07, approved by the user
  after 6 of the 27 assays of seed 20261129): a pair none of whose runs
  reproduces is left out of M2, M4, M6; M2 is also given under the
  original rule.
- **`96398b1`**: in the census lineage, a parent with the child's own
  name closed the chain on itself. Pairs unchanged.
- **`8c17e19`**: Tierra gives the label of an unsaved genotype to a later
  genotype. `tools/classify` and the genebank-only lineage took a parent
  by its name alone and so, for 25-35 % of the steps, compared a child
  with a later genotype that was not its parent; the L2 host search tried
  that genotype first. Both now take a parent only if it arose before the
  child. M1 and the genebank-only M5 changed; the census lineage, the
  pairs and every assay did not. The phase-1 report (`7c58145`) gave M1
  and finding 2 from the uncorrected classifier.

## Baseline for later experiments

S1 and on compare against, per run of si0 with 700 M instructions and the
assay protocol SI-Q2: beneficial main-lineage steps 3 (1-7) and
deleterious 1 (0-2) of 7 (6-10) assayable ones; main-lineage end cost
226 (209-292) against the ancestor's 809; 7 (4-9) of 10 main-lineage ends
beating the ancestor. Main lineages chosen by MaxPop include sterile
genotypes in some runs; an experiment that chooses them otherwise (for
example only among genotypes that breed true) needs its own ID.

## Addendum 2026-12-08: birth events (after the experiment)

Exploratory, not part of the pre-registration; the measures above stand.
With the observer's birth events (`77133e6`, `ad1ad64`), seed 20261129
was run again for 700 M instructions (`runs/births-check/20261129`,
`tools/evolve`). Census, census samples and all 1247 genebank records are
identical to the S0 run, so the events describe the same run.

- **The parent tree is complete.** Through the births, every one of the
  1247 saved genotypes has a known chain back to 0080aaa (depth 93-102,
  about 55 unsaved ancestors each); with the genebank alone 5 do, with the
  census 286 (`tools/lineage --births`, `runs/births-check/20261129-lineage`).
- **The 12-13 instruction genotypes are not sterile in their soup.**
  69-82 % of the cells of 0012aab, 0012abz, 0012aak, 0012aaf, 0012aay and
  0013aaa came from mothers of the same genotype dividing; the rest mostly
  from other 12-13 instruction genotypes (`producers.tsv`). So they
  replicate, and finding 3's hypothesis is wrong.
- **They depend on hosts the classifier did not try.** Next to 0029aae or
  0030aaa, two self-replicators of the same run that arose later than
  0012aab, 0012aab persists and in some seeds gains (4 seeds, 20 M, 1:1
  and 1:9: 2-4 of 8 runs won; `runs/births-check/explore-*`). L2 tries
  only hosts that arose before the genotype, by MaxPop, and the ancestor;
  the hosts of a genotype are those alive with it. A classifier for later
  experiments should take its hosts from the genotypes alive at the same
  time (census or births), which changes the protocol and needs a new
  experiment ID.

