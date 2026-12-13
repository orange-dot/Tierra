# S1a-SI1: a network variation operator (nnx), measured

Pre-registration: [`exp.toml`](exp.toml). Tools: [`../README.md`](../README.md).
Artifacts: `runs/S1a-SI1/<configuration>/<seed>/` (not tracked). Host H1.
Design: [`docs/s1a-sketch.md`](../../docs/s1a-sketch.md). Comparison:
[S1-SI1](../S1-SI1/README.md).

**Status: phase 1 done 2026-12-13 (seed 20261129). The other nine pairs
await the user's decision.**
- **Sources.** Every number below comes from
  `runs/S1a-SI1/report/across.md`, `runs/S1a-SI1/report/networks.md` and
  `runs/S1a-SI1/<configuration>/20261129/report/`. `tools/s1-report` and
  `tools/nnx-ends` made those files. Each run's `evolution/manifest`
  names its inputs.
- **One pair decides nothing.** The decision rules of `exp.toml` apply
  only to the full set of ten pairs.

## Runs

| seed | configurations | `tools/s1`, all steps | commit |
|---|---|---|---|
| 20261129 (phase 1) | treat64, then sham64 | 2026-12-13 07:40 - 10:24 | `60b7130` |

Both runs ended with exit code 0 (`build/s1a-phase1.sh`), with `-j 2` as
in S1-SI1.

## Phase 1

| measure | sham64 | treat64 |
|---|---:|---:|
| R (share of cells with nnx, end) | 0.4389 | 0.0692 |
| E1 (cost per daughter, median of the ends) | 210.5 | 161.5 |
| E2 (share of ends that gain against 0113aaa) | 0.7 | 0 |
| U (share of nnx executions with a nonzero mask, whole run) | 0.4969 | 0.02814 |
| nnx executions, whole run | 9.778e+07 | 3.066e+07 |
| main-lineage ends that carry nnx | 7 of 10 | 1 of 10 |
| sizes of the main-lineage ends | 16 - 36 | 13 - 20 |

- **Treat64 drops nnx.**
  - From about 200 M on, a minority of cells carries nnx (6 to 15 %,
    with one wave up to 71 % near 420 M).
  - Nine of the ten ends are genomes of 13 to 20 cells without nnx.
  - The population is about twice that of sham64 (about 1,800 cells
    against 900).
  - The lower E1 comes from the small genomes, not from the operator.
- **Sham64 keeps nnx.** There `nnx` is a plain copy at cost 1, and the
  share of cells with it stays between 40 and 97 % in the second half.

### Measure N, the networks

| configuration | ends with weights inside | cells with weights inside (last 100 censuses) | weights found in own / daughter / other block / free | executions without weights |
|---|---:|---:|---|---:|
| sham64 | 0 of 10 | 0.006 | 0.453 / 0.000 / 0.519 / 0.027 | 0.016 |
| treat64 | 0 of 10 | 0.049 | 0.156 / 0.001 / 0.810 / 0.033 | 0.045 |

- No end has its weights inside it, so the exhaustive analysis has no
  network to analyse.
- In treat64, four fifths of the executions that found weights read them
  in another block.

### Reading (descriptive, not a test)

In this pair the masks nnx gives look like a load: selection removes the
operator instead of using it. Whether this holds over ten pairs is what
the remaining runs would show.
