# S0-si0: plain Tierra, measured

Pre-registration: [`exp.toml`](exp.toml). Tools: [`../README.md`](../README.md).
Artifacts: `runs/S0-si0/<seed>/` (not tracked).

## Phase 1: seed 20261129 (2026-12-07)

Run with `tools/s0 20261129` at commit `39125a3` (lineage regenerated with
`96398b1`, see below) on H1. Evolution and replication check
22:17-22:19, classification until 22:59, the 27 assays until 23:52.
Every number below is from `runs/S0-si0/20261129/report/report.md`
(`tools/s0-report`), which names the directory each one comes from.

### Replication check

The fresh run reproduces `runs/2026-11-29-gb1`, made with the gnu89
binary: all 1243 genotypes both genebanks hold with origin below 700 M
have the same genome hash, parent and origin; no `.gen` genotype is
missing from either run. **IDENTICAL.**

### Measures

| measure | value |
|---|---|
| M1 genotypes; steps with a saved parent | 1247; 988 |
| M1 steps by class | degradation 380, innovation 176, same 172, optimization 129, neutral 104, exploitation 27 |
| M1 behaviour | self 631, none 437, dependent 143, self-variant 36 |
| M2 main-lineage steps (child vs parent, 1:1) | 17 pairs: 7 beneficial, 0 deleterious, 3 no difference, 7 not assayable |
| M2 under the original rule | 7 beneficial, 0 deleterious, 10 no difference |
| M2 after Holm | unchanged (every beneficial step has p = 1.9e-06, 20:0) |
| M3 cost per daughter | ancestor 809; main-lineage ends median 219 |
| M4 | 7 steps invade when rare, 0 frequency dependent |
| M5 genebank alone | parent not found 20.7 %, chains with a gap 95.3 %, 5 reach the ancestor |
| M5 genebank + census | parent not found 0.6 %, chains with a gap 77.1 %, 286 reach the ancestor |
| M6 main-lineage ends vs 0080aaa | 4 ends gain 20:0 at every ratio; 6 lose 0:20 at every ratio |

### Findings

1. **Every assayable step on the main lineages is beneficial or neutral.**
   No step was deleterious. The 7 beneficial steps win 20:0 at all three
   ratios, so they also invade when rare.
2. **The classifier's class does not predict competition.** Three steps
   the classifier calls `degradation` (0037aad, 0032abj; and 0012abz,
   not assayable) include two that win 20:0 against their parents. The
   class compares a genotype alone with its parent alone; the assay is
   the judge.
3. **The most populous genotypes are sterile in every context tried.**
   The 12-13 instruction genotypes (MaxPop up to 770) do not replicate
   alone, next to three contemporary hosts or next to the ancestor: at
   9:1 against 0080aaa, 9 cells drop to 0 within 2 M instructions. Six of
   the ten main lineages, chosen by MaxPop as pre-registered, end in such
   a genotype, and 7 of 17 main-lineage steps are between two of them, so
   not assayable. Their abundance in the evolved soup must come from
   other genotypes producing them; this is a hypothesis, not tested.
4. **The census does not fill the lineage of the second half.** Every
   main lineage is known back to 0031aac (origin 187 M), whose parent was
   never alive at a census. Labels of unsaved genotypes are reused
   (0031aac names several genotypes in the run). A full tree needs birth
   events from the observer, not samples every 1 M instructions.

### Notes on the run

- `lineage/` was made before `96398b1` (a parent with the child's own
  name closed a chain on itself). It was regenerated with the fixed tool;
  `lineages.tsv`, and so the choice of pairs, is identical. The original
  is kept in `lineage.pre-96398b1/`; only the M5 census figures changed
  (74.2 % to 77.1 % chains with a gap).
- The not-assayable rule was added after 6 of the 27 assays had finished
  (`exp.toml`, decided 2026-12-07); M2 is given under both rules.

### Open for the user

Whether to run the other four seeds unchanged (about 1.5 h each on H1,
measured), or to change the selection of main lineages first, which per
the pre-registration starts a new experiment ID.
