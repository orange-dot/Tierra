# S1-SI1: a heritable variation operator, measured

Pre-registration: [`exp.toml`](exp.toml). Tools: [`../README.md`](../README.md).
Artifacts: `runs/S1-SI1/<configuration>/<seed>/` (not tracked). Host H1.
Baseline: [S0-si0](../S0-si0/README.md).

**Status: done 2026-12-12, all ten seed pairs.**
- **Sources.** Every number below comes from
  `runs/S1-SI1/report/across.md` and
  `runs/S1-SI1/<configuration>/<seed>/report/report.md`, made by
  `tools/s1-report`. Those files name the directory each number comes
  from. Each run's `evolution/manifest` names its inputs.
- **Pre-registered result: no difference** in R, E1 or E2.
- **Descriptive measure U:** in every pair, treat-64 keeps the operator's
  mask at zero more often than the sham does.

## Runs

| seeds | configurations | `tools/s1`, all steps | commit |
|---|---|---|---|
| 20261129 (phase 1) | treat64, then sham64 | 2026-12-08 12:55 - 14:50 | `17737f4` |
| 20261130 - 20261202 (subset) | treat64, then sham64, per seed | 2026-12-12 12:29 - 18:54 | `a963f24` |
| 20261203 - 20261207 | treat64, then sham64, per seed | 2026-12-12 18:54 - 20:35 | `a963f24` |

- **How the nine pairs ran:** after phase 1 the user decided on
  2026-12-12 to run the other nine pairs. They ran one after the other
  (`build/s1-pairs.sh`), with the protocol of `exp.toml` unchanged and
  `-j 2` as in phase 1. All 18 runs ended with exit code 0.
- **Why `a963f24` can be compared with phase 1:** the code gained the
  world, the ecology and the agora between the two commits. Before the
  nine pairs, the evolution of phase 1 (treat64, seed 20261129) was run
  again with `a963f24`. `births.tsv`, `census.tsv`, `exp.tsv`,
  `genomes.tsv` and `samples.tsv` were byte-identical to phase 1. The
  gates GS0 and GSR check the same for both configurations at every step.
- **What the subset adds:** the subset seeds (20261129 - 20261202) also
  have the classifier (M1) and the step assays (M2).

## Primary tests

Treat64 minus sham64 over the 10 seed pairs. Two-sided exact sign test,
ties left out, Holm over the three tests, alpha 0.05.

| measure | treat64 higher | lower | p | Holm p | decision (`exp.toml`) |
|---|---:|---:|---:|---:|---|
| R, retention of movix | 7 | 3 | 0.344 | 1 | no difference from the neutral sham |
| E1, cost per daughter of the main-lineage ends | 5 | 5 | 1 | 1 | no difference |
| E2, share of the ends that beat the ancestor 0080aab | 6 | 4 | 0.754 | 1 | no difference |

Per run:

| seed | R treat / sham | E1 treat / sham | E2 treat / sham | U share nonzero treat / sham |
|---|---|---|---|---|
| 20261129 | 0.936 / 0.230 | 257 / 213 | 1.0 / 0.8 | 0.013 / 0.089 |
| 20261130 | 0.958 / 0.963 | 172 / 230 | 0.2 / 1.0 | 0.021 / 0.234 |
| 20261131 | 0.962 / 0.970 | 141 / 297.5 | 0.8 / 0.4 | 0.009 / 0.136 |
| 20261201 | 0.962 / 0.193 | 304 / 210 | 1.0 / 0.4 | 0.009 / 0.037 |
| 20261202 | 0.965 / 0.954 | 125.5 / 223 | 0.0 / 0.2 | 0.038 / 0.100 |
| 20261203 | 0.639 / 0.005 | 225.5 / 275 | 0.5 / 0.67 | 0.014 / 0.182 |
| 20261204 | 0.944 / 0.936 | 233.5 / 229 | 0.4 / 0.5 | 0.014 / 0.078 |
| 20261205 | 0.959 / 0.291 | 198.5 / 107.5 | 0.7 / 0.1 | 0.039 / 0.045 |
| 20261206 | 0.939 / 0.565 | 248 / 121 | 0.5 / 0.3 | 0.012 / 0.036 |
| 20261207 | 0.003 / 0.016 | 141 / 187.5 | 0.7 / 0.1 | 0.013 / 0.033 |
| median | 0.951 / 0.428 | 212 / 218 | 0.6 / 0.4 | 0.013 / 0.084 |

No end was not assayable in either configuration.

## Secondary measures

**U, the use of the operator** (movix executions per run, the share of
those whose mask is not zero, and so change the copy):

- **Both configurations execute movix about equally often.** The median
  is 81 M executions in treat64 and 77 M in sham64.
- **Treat64 changes the copy less often.** The median share of
  executions with a nonzero mask is 1.3 % in treat64 (0.9 - 3.9 %),
  against 8.4 % in sham64 (3.3 - 23 %). Treat64 is lower in all 10
  pairs.
  - Had this been a test, the sign test would give p = 0.002.
  - It was not pre-registered as a test, and part of it is expected by
    construction. In the sham a nonzero mask does nothing, so selection
    cannot see it. In treat64 it changes the offspring, and most changes
    are harmful.
- **rndD stays rare in both configurations:** median 0.8 % of cells in
  treat64 against 0.5 % in sham64, with no consistent direction.

**M1 and M2 on the five subset seeds** (main-lineage steps):

| | treat64 | sham64 | S0-si0 baseline, per run |
|---|---|---|---|
| assayable steps, sum | 72 | 74 | 7 (6 - 10) |
| beneficial steps (raw) | 25 | 27 | 3 (1 - 7) |
| deleterious steps (raw) | 8 | 6 | 1 (0 - 2) |
| not assayable steps | 27 | 18 | - |

The step assays show no difference between the configurations either.
M1 (the classifier's labels per run) is in `across.md`.

## Findings

1. **The operator does not raise improvement.** E1 and E2 split 5 : 5
   and 6 : 4. Main-lineage ends are no cheaper in treat64, and they do
   not beat the ancestor more often. The step assays on the subset agree.
2. **Retention: no difference under the pre-registered test.**
   - Treat64 keeps movix in 9 of 10 runs: in 8 runs in at least 93 % of
     cells, and in seed 20261203 in 64 %. It loses movix in seed 20261207.
   - The neutral sham keeps movix in more than 93 % of cells in 4 runs,
     and in 0.5 - 57 % in the other 6.
   - When the sham keeps movix, the pair differs only in the third
     decimal and goes either way. So the sign test cannot separate the
     two pictures. A test of the spread (did a run keep the operator at
     all) was not pre-registered, and would need a new experiment ID.
3. **Selection sees the operator in treat64 (descriptive).** Treat64
   executes movix as often as the sham, but its share of nonzero masks
   is lower in every pair (finding U above). The masks that would vary
   the offspring are mostly selected out. Populations keep the operator
   as a plain copy, and use its variation rarely.
4. **Seed against configuration.** Within a configuration, R ranges from
   0.003 to 0.97 and E1 from 108 to 304. The differences between seeds
   are as large as any difference between the configurations, as in
   S0-si0 and the agora experiments (`docs/agora-demo.md`).

## What this does not show

- **Only one way of varying offspring was tested:** an XOR-masked copy,
  cheap and heritable, in a 64-instruction map of 700 M instructions. A
  longer run, a world with tasks to adapt to, or an operator whose
  variation is not mostly harmful could behave otherwise. Each of these
  needs its own experiment ID.
- **The assays measure improvement only against the ancestor and between
  parent and child, at 1:1** (the S0 protocol). They do not measure
  rates of adaptation to a changing environment.
