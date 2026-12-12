# Experiments

This directory holds the experiments of
[`docs/self-improvement-sketch.md`](../docs/self-improvement-sketch.md),
one directory per experiment ID. The tools below are milestone M0 of that
document: the experiment layout (X1), the competition assay (X5),
lineage reconstruction (X6) and the classifier levels L0-L2 (X7). They run
on the unchanged simulator. The only simulator change they need is the
paused start and the step notice of the observer (`--observe-paused`,
`STEP_DONE`, [`docs/observer.md`](../docs/observer.md)), which gate G5
checks.

## Layout (X1)

- **Tracked:** `exp/<id>/`
  - `exp.toml`: the pre-registration, written before the runs: question,
    configurations, seeds, budget, metric, comparison and decision rule.
    Changing any of them after seeing results starts a new ID.
  - the soup files and genebank inputs the experiment uses;
  - `README.md`: the result, written after the runs. Every number in it
    is copied from an artifact and names its run.
- **Untracked:** `runs/<id>/...`, the artifacts. Every run directory holds
  a `manifest`:
  - host, commit (with `+dirty` when tracked files had changes), the
    `tierra` and `arg` binaries and the hash of `tierra`;
  - the base soup file and its hash, the hash of the opcode map, the hash
    of the run's `si`;
  - the genotypes and their genome hashes, mode, budget, census interval,
    ratio, seed;
  - the exact command, exit status, InstExe at the start and the end,
    wall seconds;
  - the hash of every output file (`si`, `run.out`, `census.tsv`,
    `samples.tsv`).
- **Names:** new instruction sets use genebank directories `gb-SI<n>/` and
  soup files `si-SI<n>-<variant>`. Existing names are never reused.

## Building

The tools use the release build:

```
meson setup build/meson-release --buildtype=release -Doptimization=2
ninja -C build/meson-release
```

`-Dtieaudio` must stay `false` for any run whose speed matters
(`docs/modernization-plan.md`, Phase 3b). Python 3.11 or later, standard
library only.

## How a soup is run and counted

`tools/soup.py` runs every soup of the tools the same way:

- a fresh soup from a base soup file (default `tierra/si0`) with these
  variables replaced: `GenebankPath = gb/`, `GeneBnker = 1`,
  `TierraLog = 1`, `AliveGen = 0`, `alive` above the budget, `seed`,
  `NumCells`, and in fixed mode every `GenPer...` operator `= 0`;
- the cells next to each other from the middle of the soup (layout
  `cluster`, the default), two genotypes interleaved (Bresenham steps).
  Spaced far apart (`-l spread`), a parasite cannot reach its host's
  templates within `SearchLimit` and dies before the host's daughters
  come near;
- every inoculated genotype is renamed to label `aaa` (or `aab` for a
  second one of the same size). Tierra V6.02 keeps an injected
  genotype's label only below index 20 and gives others, such as
  `0029adp`, a new label in a fresh soup. The manifest records the
  original name, the genome hash and the name in the soup;
- the simulator is started with `--observe-paused` and stepped to every
  multiple of the census interval, then to the budget. At every pause the
  genotypes with a population are counted (`GENOTYPES` frame). The sample
  points depend on the run alone, so two runs of the same setup give the
  same files;
- every inoculated genotype names a side. A genotype that appears later
  belongs to the side of its parent if the parent was seen in an earlier
  or the same census, else to `other`. A genotype born and dead between
  two censuses is never seen, so its descendants count as `other`;
- `census.tsv`: per census, the cells of each side's lineage, of `other`,
  of each inoculated genotype itself, the memory of each side, all cells
  and genotypes. `samples.tsv`: every genotype at every census, with its
  origin, its parent and the side it was given.

## Competition assay (X5): `tools/assay`

```
tools/assay [-m fixed|evolving] [-r 1:1,1:9,9:1] [-s 1001-1020]
            [-b 50000000] [-i 1000000] [-j 2] GENEBANK-A:NAME GENEBANK-B:NAME OUTDIR
```

The defaults are the protocol of SI-Q2, decided by the user on
2026-12-07: soup `si0` (60,000 cells), 50 million instructions, 20 seeds,
ratios 1:1, 1:9 and 9:1, a two-sided sign test at 0.05, census from the
observer every million instructions.

- **Fixed** mode (default) turns every genetic operator off: the genotypes
  compete. **Evolving** mode keeps the operators of the base file: the
  lineages compete.
- On even seeds the inoculation order is reversed, so neither side always
  gets the first slice.
- `run.out` holds wall-clock fields, so its hash differs between two runs
  of the same setup; `census.tsv` and `samples.tsv` do not.
- **Measure:** the share of A's lineage in the cells of both lineages at
  the last census, against A's initial share `a/(a+b)`. Above is a win for
  A, below a win for B, equal or both extinct a tie.
- **Output:** `OUTDIR/assay.txt` (parameters), `results.tsv` (one line per
  run), `report.txt` (per ratio: wins, ties, median and interquartile
  range of the final share, the sign test over the runs without ties),
  and `OUTDIR/<a>-<b>/<seed>/` per run.
- A and B must differ in name and in genome. A genotype against itself
  needs a renamed copy, which the tool does not make.

## Lineage (X6): `tools/lineage`

```
tools/lineage [-k 10] [--samples FILE] [--births FILE] GENEBANK-DIR OUTDIR
```

Reads every saved genotype (`*.gen` and `*.tmp`) and follows the parent
names. A genotype whose parent was never saved starts a gap. Labels of
unsaved genotypes are reused, so a parent is only a genotype that arose
before its child. `--samples` (census samples) continues chains through
genotypes that were never saved but were alive at a census;
`--births` (birth events of `tools/evolve`) follows the exact parent of
every genotype, saved or not, and writes `producers.tsv`: for each saved
genotype, the parents its cells came from, by division and mutation. Writes
`genotypes.tsv` (header fields, depth, root of the known chain, gap,
clade: saved descendants and their largest population), `lineages.tsv`
(the chains of the K most populous genotypes) and `summary.txt`.

The clade columns are a proxy of the clade-metaproductivity measure of
the Huxley-Godel Machine (Wang et al., ICLR 2026): a genotype is credited
with what its descendants reached, not only with its own population.

## Classifier L0-L2 (X7): `tools/classify`

```
tools/classify [-k K | -n NAMES] [-b 10000000] [-s 1001] [-j 2] GENEBANK-DIR OUTDIR
```

- **L0:** edit distance to the parent's genome (substitutions,
  insertions, deletions).
- **L1:** one cell alone, operators off. Behaviour `self` (breeds true),
  `self-variant` (replicates, not true) or neither.
- **L2:** a genotype that does not replicate alone runs next to a host.
  Tried in order until one works: the parent if it breeds true alone, the
  three most populous classified genotypes that breed true alone and arose
  earlier, the ancestor. Behaviour `dependent` if it then replicates
  itself, else `none`.
- **Class against the parent:** `degradation`, `exploitation`,
  `innovation`, `optimization`, `neutral`, `same` (cost not recorded),
  by the rules in the tool's header. The cost per daughter comes from the
  genebank record (second daughter, else first), measured in the run that
  saved the genotype.
- L3 (canonical blocks) and L4 (proof) are not part of M0.

## Evolution runs: `tools/evolve`

```
tools/evolve [-s SEED] [-b 700000000] [-i 1000000] [-S tierra/si0]
             [-g tierra/gb0] [-A NAME] [-B] [-G] OUTDIR
```

One run of a soup file with its own inoculation list, set up as
`tools/ref-setup` does it, counted at every census like the soups above
(no sides: every genotype is `other`). `samples.tsv` then holds every
genotype alive at every census with its parent, which `tools/lineage
--samples` uses to continue chains through genotypes that were never
saved. `births.tsv` (unless `-B`) holds every birth and genotype change
from the observer's `BIRTHS` frames, counted per census interval by kind,
parent and child genotype (size, label, origin); `tools/lineage
--births` builds the full tree from it. Runs of S0-si0 were made before
it existed and have no `births.tsv`. `genomes.tsv` (unless `-G`) holds
the genome of every genotype (size, label, origin) the first time a
census sees it, saved or not. `exp.tsv` holds the experiment's work units
and use counters at every census (observer `REQ_EXP`; zeros without an
experiment). `-A NAME` inoculates NAME alone, from the middle of the soup,
instead of the soup file's list.

## Experiment S0: `tools/s0`

```
tools/s0 [-j 2] SEED
```

Runs every step of `exp/S0-si0/exp.toml` for one pre-registered seed in
`runs/S0-si0/<SEED>/`: evolution, the replication check against
`runs/2026-11-29-gb1` (seed 20261129 only), lineage with and without the
census, classification of every saved genotype, and the assays of the
main lineages. Each step leaves `<step>.done`; the tool resumes after an
interruption, the assays pair by pair.

```
tools/s0-report RUNDIR...
```

Measures M1-M6 of `exp.toml` into `RUNDIR/report/` (`report.md`, TSV
tables, `trajectory.svg`), with the not-assayable rule and Holm; with
several run directories also `runs/S0-si0/report/across.md` (median and
range over the runs). It runs on a partial run too and lists the pending
assays.

## Experiment configurations (X2-X4, X8)

An experiment that adds instructions runs in a 64-entry map (SI-Q3):
slots 00-1f are set 0, 20-27 duplicate set 0 slots 02-09, and 28-3f
duplicate 08-1f. Its instructions take the slots from 20 upward. Each
configuration is one genebank directory with its `opcode.map`, and a soup
file:

| Configuration | Genebank | Soup file |
| --- | --- | --- |
| base-32 | `tierra/gb0` | `tierra/si0` |
| S1-A sham-64 | `tierra/gb-SI1-sham64` | `tierra/si-SI1-sham64` |
| S1-A treat-64 | `tierra/gb-SI1-treat64` | `tierra/si-SI1-treat64` |

The sham map marks each experiment instruction with the flag `N`, so a
genome and its `.tie` text are the same in both maps. `tools/evolve -S
tierra/si-SI1-sham64 -g tierra/gb-SI1-sham64` and the assay run in a
configuration as in base-32. With an experiment instruction in the map,
`alive` and the assay budgets count work units (X3). For S1-A, with cost 1
everywhere, these are the same as instructions. Census intervals and
observer steps count instructions.

```
tools/s1a-check [-s SEED] [-b 2000000] OUTDIR
```

Functional check of `movix`, `rndD` and their shams. Three variants of
`0080aaa` (`tools/s1a.py`) run alone without mutations in both maps, and
the copies in the soup of `core_out` are counted. It exits with status 0
when every expectation holds.

```
tools/compare-exp [-g GS0|GSR|both] [CASE...]
```

Gates GS0 (two runs identical) and GSR (stop and resume identical) for
sham-64 and treat-64, with `0080aaa` and with `rndD0`, and for treat-64
with `0080aaa` in a soup of 1,000,000 (`treat64-1M`, soup file
`tierra/si-SI1-treat64-1M`), in `runs/compare-exp/`. The cases `W-anc`,
`W-xor` and `W-sham-xor` are gates GW0 and GWR of world W
(`docs/world-sketch.md`); for them the world section of `core_out` is
compared too. The E cases are gates GE0 and GER of ecology E;
`E-pool` runs librarians, borrowers and colonial creatures with task
pools and `ArtDiscount` 4 (ED38), and its pools section of `core_out` is
compared with the others. GS1 is `tools/compare-ref --all` with the
experiment code compiled in.

## Experiment S1: `tools/s1`

```
tools/s1 [-j 2] CONFIGURATION SEED
tools/s1-report
```

`tools/s1` runs every step of `exp/S1-SI1/exp.toml` for one configuration
(`sham64`, `treat64`) and seed in `runs/S1-SI1/<config>/<seed>/`: the
evolution from the ancestor `0080aab`, lineage with census and births,
classification (subset seeds), and the assays in the run's own map: the
main-lineage ends against the ancestor, and on the subset seeds the
main-lineage steps. It resumes like `tools/s0`. `tools/s1-report` writes
each run's `report/` and `runs/S1-SI1/report/across.md` with the three
primary tests (R, E1, E2) over the seed pairs done so far; it marks a
partial result.
The result, over all ten pairs, is in `exp/S1-SI1/README.md`.

## S1a: `tools/nnx-check`, `tools/nnx-scan`

The S1a operator `nnx` (`docs/s1a-sketch.md`) is a network of 25
weights in the genome, used for the copy.
- **`tools/nnx-check OUTDIR`:** its functional check. The ancestor
  `0113aaa` breeds true, and hand-set weights give the copies
  `tools/nnx.py` predicts. Also checked: the sham, the cost, a missing
  weight marker, and a resume. `-c` picks cases.
- **`tools/nnx-scan GENOME.tie ...`:** the exhaustive analysis of each
  genome's network over all 2^24 inputs, which gives its type.
- **`tools/nnx-scan -C`:** the calibration of `NnxS1`, `NnxS2` and
  `NnxT`.
- **`tools/nnx-ends`:** measure N of `exp/S1a-SI1/exp.toml`, the
  networks of the main-lineage ends. It writes each run's
  `report/networks.tsv` and `runs/S1a-SI1/report/networks.md`.
  `tools/s1` and `tools/s1-report` with `-c exp/S1a-SI1/exp.toml` run the
  other steps and measures.
- **The genomes and maps** come from `tools/nnx.py`.

## World W: `tools/w-check`

```
tools/w-check OUTDIR
```

The functional check of world W (`docs/world-sketch.md`, section 14):
the nine task routines of `tools/wgen.py`, the echo rule, the output
limit, the reward, the phases and the sham, and the width rule, each in a
fresh soup of 60,000 without genetic operators. It prints one line per
case and exits with status 0 when all pass.

## Ecology E: `tools/e-check`

```
tools/e-check OUTDIR
```

The functional check of ecology E (`docs/ecology-sketch.md`, section 16),
in fresh soups of 60,000 without genetic operators from `tierra/si-E` or
`si-E-sham`. It reads the experiment counters, the world and ecology
sections of `core_out` at the end. Cases are added step by step: E1 has
`breed-E`, `breed-sham` (the ancestor breeds true, no E counter moves,
colonies of one only in `gb-E`), `need-world` and `params` (refused at
start); E2 the thread cases `thread-copy`, `thread-task`, `thread-max-4`,
`thread-max-16`, `thread-share` and `thread-work`, with genomes from
`tools/egen.py`; E3 the colony cases `colony-grow`, `colony-reap` (which
resumes the run from its checkpoint), `colony-role`, `colony-union`,
`colony-lazy` and `colony-sham`; E4 the artifact cases `art-call`,
`art-count`, `art-life` (which resumes a run with artifacts from its
checkpoint), `art-write` and `art-sham`, which run under the observer and
look at the artifacts every 2,000 instructions (`EMAP`, `SOUPMAP`,
`ARTIFACT` and the events); E4b `art-royalty` (the layer's gain,
ED29); E5 the `take` cases `take-copy`, `take-art`, `take-dead`,
`take-max`, `take-wild`, `take-70`, `take-self`, `take-sham` and
`thread-cost`; E6 the `try` cases `try-mask`, `try-blocked`, `try-limit`,
`try-tester`, `try-sham`, `try-art` and `matrix`; E7 the task pool and
artifact discount cases (ED38) `pool-dry`, `pool-ckpt` (which resumes the
run with pools from its checkpoint and checks that the checkpoint is
refused with `WorldInflow` 0) and `art-discount`, then `colony-alone` (a
soup that one colony fills: the cell whose `mal` asks for memory is not
reaped with its colony, and the checkpoint has no lost memory) and
`cell-max` and `cell-max-ops` (`MaxCellSize`, ED39, and the genetic
operators on a daughter left empty). `-c PREFIX,...` runs only the cases
whose names start with a prefix. It prints one line per case and exits
with status 0 when all pass.

## Ecology E demo: `tools/e-demo`

```
tools/e-demo [-s SEED] [-n COPIES] [-m] [-r BUDGET] OUTDIR
cd OUTDIR && tierra si --observe        # then: tierra-gui --connect
```

The demo soup of step E7 (`docs/ecology-plan.md`): `COPIES` (default 2)
of each demo creature of `tools/egen.py` side by side (the librarian
`art-lib`, the borrower `art-borrow`, `take-donor`, the taker `take-copy`,
the tester `try-tester`, the tissue creature `thread-task` and the
colonial creature `col-role`) in a soup of 1,000,000 from `tierra/si-E`
(`-m`: `si-E-sham`) with the genetic operators on, a changing world
(`WorldPeriod` 50 M work units), a cost for genome size
(`SizDepSlice` 1, `SlicePow` 0.9; ED30) and `WorldFactor` 8 for every
task (ED37), task pools (`WorldInflow` 50, `WorldPoolMax` 1000,
`WorldTakeDiv` 100), the artifact discount (`ArtDiscount` 4) and no
daughter larger than 2000 (`MaxCellSize`) and merit capped at 64
(`WorldMeritMax`; ED38 to ED40). `-x KEY=VALUE`
overrides a setting (`-x WorldInflow=0`, `-x ArtDiscount=0` and
`-x MaxCellSize=0` turn the last three off). Without `-r` it only
prepares `OUTDIR` for a live run; with `-r BUDGET` it runs the soup
headless for `BUDGET` instructions and writes `census.tsv` (with a lineage
per creature), `samples.tsv`, `genomes.tsv` and `exp.tsv` with every
counter of world W and ecology E every 10 M.

`-k N` makes a multi-soup run of N soups for `tierra-multi` instead
(`tierra-multi OUTDIR/run.conf`, then `tierra-gui --multi
OUTDIR/soups.list`): a ring, 1 daughter in 100 emigrating, soup j with
`WorldOffset` j/N of the world's cycle. `-y SOUP:KEY=VALUE` overrides a
setting of one soup. With `-k` and `-r BUDGET` the soups run headless and
every `-i` seconds (default 5) each is sampled through its observer into
`probe.tsv`: cells, mean size, the share of cells whose genome holds
`inp`, `out`, `take`, `try`, `lay`, `split` or `divc`, colonies,
artifacts, CPUs, the cells credited with each task, the experiment
counters and the level of each task pool in full bonuses. The sampling
points depend on timing.

## Tool modules

| Module | Role |
| --- | --- |
| `tools/tobs.py` | observer client: step, `STEP_DONE`, genotypes, stats, genome, quit; world W and ecology E frames (`world`, `emap`, `events`, `soup`, `soupmap`, `artifact`) |
| `tools/gbank.py` | read a genebank directory through `arg x` on copies |
| `tools/soup.py` | build a genebank of chosen genotypes, run a soup, count it |
| `tools/expkit.py` | soup files, hashes, manifests |
| `tools/s1a.py` | test variants for S1-A and the first value of the experiment stream |
| `tools/wgen.py` | world W genomes: the ancestor `0120aaa` and the task routines of `tools/w-check` |
| `tools/egen.py` | ecology E test genomes for `tools/e-check` and `tools/compare-exp` |
| `tools/expstat.py` | sign test, Holm, the reproduction rule and assay results, for the reports |
| `tools/obs-sample` | sample any observed run; used by gate G5 |
