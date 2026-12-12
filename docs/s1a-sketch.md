# S1a: a network as the variation operator (M4), the build sketch

This sketch turns section 10 (10.1-10.6) of `docs/self-improvement-sketch.md`
into a build. It records the decisions of 2026-12-12 and adds what the
section leaves open. Nothing here is built yet.

## 1. Decisions (2026-12-12, the user)

| ID | Question | Decision |
| --- | --- | --- |
| SA1 | The price of `nnx` | **Pilot first** (section 6). The pricing rule of X3 gives about 50 work units against 1 for `movii`. One mutation `nnx` to `movii` would then make copying about 50 times cheaper, and `nnx` would be lost in both arms. The pilot measures this before the price is fixed in `exp.toml`. |
| SA2 | Where `nnx` goes in the 64-entry map | **Slot 0x20, in place of `movix`.** `rndD` stays at 0x21, and the rest is the S1 map (SI-Q3). The sham map differs only in the flag `N` on `nnx`. |
| SA3 | The constants `s1`, `s2`, `T` (SI-Q7) | **Offline calibration** (section 5), recorded in `exp.toml` |
| SA4 | The experiment | **As S1:** the same 10 paired seeds, 700 M work units, the measures R, E1, E2 and U, and the type of each evolved operator from the exhaustive analysis. Phase 1 (seed 20261129) runs first, and the user then decides the other nine pairs. |
| SA5 | The constants, after the calibration (section 5 did not reach its target, see "As built") | **`NnxS1 = 5`, `NnxS2 = 5`, `NnxT = 4`** (2026-12-12): the median share of the ancestor's copies that a drifted network changes is 3.6 %. |
| SA6 | How `nnx` finds its weights, after the pilot | **As built, as physics** (2026-12-12): a cell may read as weights any 25 cells after a match, its own or a neighbour's code. The exhaustive analysis applies only to genomes whose weights lie inside them. |
| SA7 | The price of `nnx` | **Cost 1** (2026-12-12), as `movix` in S1: the comparison with the sham, which pays the same, stays clean, and the network can only produce a copy mask. This departs from the pricing rule of X3; `exp.toml` records it. |
| SA8 | The pre-registration, adapted to SA6 | **Measure N also from where `nnx` reads** (2026-12-12): simulator counters of where the weights an execution uses lie (own memory, daughter, another block, free memory). They are reported per configuration with the exhaustive analysis of the ends whose weights lie inside them. |

## 2. The instruction `nnx`

`nnx` is decoded like `movii`, with registers `ab`, and then reads a
template, like `adr`:

1. **Find the weights.** Search outward from `nnx` for the complement of
   the template that follows it, with the search `adr` uses (`ctemplate`,
   `SearchLimit`). The weight region is the 25 cells after the found
   template.
   - **Not found:** nothing is written, the flag `E` is set, and the IP
     skips the template. This is the same as when `adr` fails, and the
     sham does the same.
2. **Inputs.** The cells at `[bx-2]`, `[bx-1]`, `[bx]` and `[bx+1]`,
   encoded as the weights are (below).
3. **The network** (10.2): 4 inputs, `H = 4` hidden units, 1 output, 25
   weights in this order: `W1` row by row (16), `b1` (4), `W2` (4), `b2`
   (1).
   - `h_j = clamp(floor((W1_j . x + b1_j) / 2^s1), -32, 31)`
   - `o = floor((W2 . h + b2) / 2^s2)`
   - The arithmetic is integer only, in `int32`. The shifts are written
     as floor division, so they do not depend on how the compiler shifts
     negative values.
4. **The write.** If `|o| < T`, `[ax] = [bx]`. Otherwise
   `[ax] = [bx] XOR (o & mask)`, with the same mask as `movix` (the low
   `InstBitNum` bits). The write goes through `MovCopy`, as `movix` does,
   so `mov_daught`, copy mutation, flaws and protection are unchanged.
5. **The IP** skips the template, as after `adr`.

**Encoding.** A cell value `v` (6 bits) is the signed number
`w = ((v - 34) mod 64) - 32`. So `v = 0x02` (`not0`) is 0, and a region
of zero weights is 25 cells of `not0`: no `nop`, so no template (10.1).
The inputs use the same encoding.

**The sham.** It makes the same search and the same reads, has the same
cost, and computes the same `o`, but it writes `[ax] = [bx]`.

**Counters.** `nnx` reuses the S1 use counters, so the observer,
`tools/evolve` and the measure U work unchanged:
- `EXP_MOVIX` counts `nnx` executions;
- `EXP_MOVIXNZ` counts the executions with `|o| >= T` and `o & mask != 0`,
  that is, those that change the copy.

The sham counts the same, as in S1.

**The cost** is the map's cost column (X3): 1 in the pilot's `c1` maps,
and by the pricing rule (about 50) in the `c50` maps. The search itself
costs nothing, as for `adr`.

**Code.** A new translation unit, `tierra/s1nn.c`, is compiled in always
and active only if the map names `nnx` (SI-Q9). `MN_nnx` goes into the
sham table of `experiment.c`. The old maps do not name `nnx`, so G1, G5,
GS0 and GSR must stay identical.

## 3. The ancestor `0113aaa`

`0080aab` with three changes:

- `movix` in the copy loop becomes `nnx nop1 nop0 nop0 nop1`;
- before the end template, after `ret`, comes the weight marker
  `nop0 nop1 nop1 nop0`;
- after the marker come 25 cells of `not0` (zero weights).

Size: 80 + 4 + 4 + 25 = 113.
- **Why these templates:** the ancestor already uses twelve of the
  sixteen 4-bit templates. `1001` and its complement `0110` are among the
  four that are left.
- **What it copies:** the weights lie inside the measured genome (before
  the end template), so the copy loop copies them, through `nnx` itself.
  This is the self-reference of 10.4.
- **It is never executed:** `ret` comes before the region.
- **Checks:**
  - it breeds true alone, in both maps (L1);
  - `nnx` finds its own region, not the mother's, when it copies.

## 4. Tools and checks

- **`tools/nnx.py`:** the network in Python, as the reference for the
  checks and the analysis.
- **`tools/nnx-scan GENOME`:** the exhaustive analysis (10.5), with
  numpy, over all 2^24 inputs.
  - It gives the share of inputs whose copy changes, the masks it
    produces, and the type: identity, constant mask, or
    context-dependent.
  - It also gives the share of the genome's own copy contexts that
    change.
- **`tools/nnx-check`**, with these cases:

| case | checks |
| --- | --- |
| `true` | `0113aaa` breeds true alone in the treat and the sham map |
| `net` | hand-set weights: every write of a copy equals `tools/nnx.py` |
| `sham` | the same genome in the sham map: faithful copies, the same counters and work units |
| `cost` | maps with costs 1 and 50: the work units differ by exactly 49 per `nnx` |
| `notfound` | without the marker: nothing written, the IP past the template, and `E` set |
| `resume` | save and resume in the middle of a run equals the run straight through |
| `old` | the S1 maps run unchanged (also GS0 and GSR) |

- **Gates:** G3, G1, GR, G5, GS0 and GSR, s1a-check, w-check, e-check,
  G7, agora-check and ram-check, all unchanged, plus `nnx-check`.

## 5. Calibration of s1, s2 and T (SA3)

Mutation flips one bit of a cell, so a mutated weight cell is not small:
it moves by 2^k, with k from 0 to 5.

- **From the zero ancestor, a single mutation:**
  - in `W1` or `b1`, it changes nothing, because `W2 = 0`;
  - in `W2`, it changes nothing either, because `h = 0`;
  - only a mutation in `b2` acts, and it gives a constant mask.
- **So the network first drifts neutrally** in `W1` and `b1`, until a
  mutation in `W2` shows the drift.

**Calibration target.** Take random `W1` and `b1` (uniform over
`-32..31`), one non-zero `W2` entry `±2^k`, and `b2 = 0`. Choose `s1`,
`s2` and `T` so that the median share of changed copies is between 1
and 5 %, over the ancestor's own copy contexts and over uniform inputs.
Also record what a single mutation of `b2` does. `exp.toml` records the
values and this table.

## 6. The pilot (SA1)

The pilot runs evolution only, with no assays.
- **Grid:** cost 1, 2, 4 and 50, each in the treat and the sham map,
  each with 3 seeds (20261212, 20261213, 20261214), at 700 M work units.
  That is 24 runs of about 1.5-3 minutes each.
  - The seeds are not those of the experiment, so the experiment's seeds
    stay unseen.
- **What it measures, per run:**
  - the share of cells with `nnx` (as R), over time;
  - the share of `nnx` executions that change the copy (U);
  - the genome size, and the share of genomes whose weight region is
    still found.
- **The question:** at which price does `nnx` survive in the sham? The
  sham is neutral apart from its cost, so this shows the cost alone.
  - The user then fixes the price.
  - `exp.toml` records the pilot as done before pre-registration.

**Costs 2 and 4 stand in for "nnx on every 16th cell".**
- An ancestor that calls `nnx` on every k-th cell, at cost c, pays per
  copied cell about what one that calls it on every cell pays at cost
  `1 + (c - 1) / k`. With c = 50 and k = 16, that is about 4.
- The pilot uses this instead of a second ancestor. An ancestor whose
  rate is heritable code needs a second counter in the copy loop, and
  would grow by about 40 to 130 cells.
- If the pilot shows that only a low per-cell cost keeps `nnx`, that
  ancestor is built for the experiment, with the user's OK.

## 7. Then

- **The experiment:** `exp/S1a-SI1/exp.toml`, written after the pilot
  and approved before any run. It follows SA4, with phase 1 first.
- **Commits:** a sketch commit, then a build commit with the checks and
  gates passed, then the pilot, then the pre-registration.

## As built (M4, the build)

- **`tierra/s1nn.c`:** `nnx`, its sham, and the soup variables `NnxS1`,
  `NnxS2` and `NnxT` (default 5, 5, 4).
  - The variables are written to `soup_out` when the map names `nnx`, so
    a resumed run keeps them.
  - `nnx` is in the opcode tables (`soup_in.h`, `tierra.h`, `genio.c`)
    and in the sham table of `experiment.c`.
- **The S1a files:**
  - the maps `tierra/gb-SI1a-{treat,sham}64/opcode.map`, which are the S1
    maps with `nnx` at 0x20;
  - the ancestor `0113aaa.tie`;
  - `tierra/si-SI1a-{treat,sham}64`, the S1 soup files with this genebank
    and the three constants.
- **`tools/nnx.py`:** the reference network, the maps (with a cost
  argument) and the ancestor.
  - A weight whose cell only a duplicate slot holds is written as a
    `data` line.
  - `arg` and `tierra` then warn that the genetic size differs from the
    header. The cells are right, but the genebank hashes such a test
    genome over fewer cells. The ancestor has no `data` line.
- **`tools/nnx-check`:** all 10 cases pass. They are `true` (treat and
  sham), `net` (random weights, and weights that read only `[bx]`),
  `sham` (both genomes), `cost` (1 and 50), `notfound` and `resume`.
  - `net` and `sham` run at 4, 4, 1, which change many copies.
  - A copy still in progress at the end of a run differs from its
    mother in many cells. So `true` and `sham` count as changed only the
    copies that differ in 1 to 10 cells.
- **`tools/nnx-scan`:**
  - It checks a genome over all 2^24 inputs in about 20 s.
  - Its numpy network equals `tools/nnx.py` on 15,000 random cases.
  - On the `net` genomes it gives the same changed cells as the run
    (106 and 86 of 110).

**The calibration** (`tools/nnx-scan -C`, 200 drifted networks, seed
20261212). The target of section 5, a median between 1 and 5 % on
uniform inputs and on the ancestor's contexts, cannot be reached:

- **The shares are bimodal.** After the neutral drift, 40 to 60 % of
  the networks change no copy, and the rest change 10 to 60 %.
- **4, 4, 1, the default of the sketch, is strong.** The median share on
  the ancestor's contexts is 77 %. Any single mutation of `b2` changes
  every copy, because floor division takes any negative sum to at most
  -1.
- **Candidates near the target on the ancestor's contexts:**

| s1, s2, T | ancestor: median | no change | 90th percentile | uniform: median | one `b2` mutation |
| --- | ---: | ---: | ---: | ---: | --- |
| 5, 4, 8 | 2.7 % | 47 % | 41 % | 17 % | no effect |
| 5, 5, 4 | 3.6 % | 43 % | 44 % | 21 % | no effect |
| 6, 4, 4 | 4.1 % | 41 % | 44 % | 26 % | no effect |
| 4, 4, 1 | 77 % | 0 % | 96 % | 96 % | changes every copy |

- **The choice:** the user chose 5, 5, 4 (SA5). With `T = 4` the masks
  1-3 and 61-63 cannot occur. With `T = 8` (5, 4, 8) the masks 1-7
  could not occur either.


## The pilot (SA1), 2026-12-12

`build/m4-pilot.sh`, `runs/S1a-pilot/`.
- Evolution only, 700 M work units, census every 1 M, no birth events.
- All 24 runs ended with exit code 0.
- Each cell of the table gives the three seeds 20261212 / 20261213 /
  20261214, over the last 100 censuses, from `samples.tsv`,
  `genomes.tsv` and `exp.tsv`.

| configuration | cells whose genome holds `nnx` | `nnx` executions per instruction | cells with own weights (template complement and 25 cells inside the genome) | mean size at the end | executions that change the copy |
| --- | --- | --- | --- | --- | --- |
| treat, cost 1 | 0.19 / 0.94 / 0.95 | 0.049 / 0.128 / 0.115 | 0.04 / 0.06 / 0.05 | 38 / 53 / 39 | 0.102 / 0.026 / 0.029 |
| sham, cost 1 | 0.33 / 0.95 / 0.89 | 0.074 / 0.117 / 0.142 | 0.01 / 0.03 / 0.02 | 23 / 30 / 26 | 0.690 / 0.536 / 0.547 |
| treat, cost 2 | 0.41 / 0.87 / 0.95 | 0.098 / 0.101 / 0.125 | 0.01 / 0.76 / 0.89 | 28 / 71 / 53 | 0.058 / 0.031 / 0.027 |
| sham, cost 2 | 0.96 / 0.75 / 0.10 | 0.126 / 0.125 / 0.042 | 0.09 / 0.02 / 0.01 | 32 / 26 / 24 | 0.809 / 0.648 / 0.435 |
| treat, cost 4 | 0.01 / 0.15 / 0.37 | 0.000 / 0.058 / 0.069 | 0.00 / 0.01 / 0.36 | 32 / 24 / 60 | 0.059 / 0.055 / 0.014 |
| sham, cost 4 | 0.00 / 0.23 / 0.10 | 0.000 / 0.000 / 0.032 | 0.00 / 0.00 / 0.08 | 23 / 33 / 23 | 0.041 / 0.330 / 0.177 |
| treat, cost 50 | 0.03 / 0.17 / 0.14 | 0.000 / 0.035 / 0.023 | 0.01 / 0.05 / 0.02 | 53 / 55 / 43 | 0.085 / 0.094 / 0.044 |
| sham, cost 50 | 0.67 / 0.14 / 0.17 | 0.072 / 0.022 / 0.034 | 0.04 / 0.00 / 0.07 | 53 / 20 / 42 | 0.153 / 0.105 / 0.246 |

- **Price.**
  - At costs 1 and 2, `nnx` stays in use in both arms in most runs: 0.04
    to 0.14 executions per instruction, about the rate of a copy loop.
  - At cost 4 it falls out of use in 3 of 6 runs.
  - At cost 50 it stays in use at a low rate (0.02 to 0.07) in 4 of 6
    runs. The reason is that `nnx` (0x20) is several bit flips away from
    `movii`, so no single mutation reverts it.
  - Costs 2 and 4 stood in for a lower calling rate. They show that a
    per-cell cost of about 4 is already near the edge.
- **Selection sees the network, as in S1.**
  - In treat, 1.4 to 10 % of executions change the copy.
  - In the sham, where a change does nothing, 4 to 81 % would have
    changed it.
- **The weight region does not survive as designed.** In most runs the
  cells shrink to 20-70 instructions, and the 25-cell region and its
  marker are lost. A typical case is treat, cost 1, seed 20261213. Its
  most common genotypes (50 cells) copy with `nnx nop0 nop0`, a 2-cell
  template. Its complement `nop1 nop1` occurs in the cell's own end
  template and in every neighbour.
  - So `nnx` reads as weights the 25 cells after some `nop1 nop1`, often
    across the end of the cell, in a neighbour's code.
  - Only treat at cost 2, seeds 20261213 and 20261214, keeps weights
    inside the genome. There the template is `nop1 nop1`, and the
    weights are the cell's own code after `nop0 nop0`.
  - The section 10.1 premise, that weights are the cell's own heritable
    cells, then holds only by chance. The exhaustive analysis of a
    genome does not describe the network it uses.

## As built (SA8, the sources of the weights)

- **Counters.** `nnx` and its sham count where the first weight lies
  when the search finds one:
  - `EXP_NNXOWN`: the executing cell's own memory;
  - `EXP_NNXDAU`: its daughter;
  - `EXP_NNXCELL`: another allocated block;
  - `EXP_NNXFREE`: free memory (`IsFree`).
- **Where the counters go:**
  - after the old ones in `ExpCount`;
  - into checkpoint version 7, which still reads versions 5 and 6 with
    the new counters at 0;
  - into the observer's `EXP` frame, and through it `tools/tobs.py`
    (`nnxown`, `nnxdau`, `nnxcell`, `nnxfree`);
  - into `exp.tsv`, through `tools/evolve -N`. `tools/s1` passes `-N`
    when `exp.toml` has `counters = "nnx"`.
- **`tools/nnx-ends`** reports the shares over the last 100 censuses.
- **`tools/nnx-check source`:**
  - The ancestor alone finds its weights in its own memory at every
    execution.
  - Next to `0113aad`, which has no marker, part of the executions find
    them in the other cell.
- **A first look:** in a 20 M treat run of the ancestor, 50 % of the
  executions already used weights in another cell.

