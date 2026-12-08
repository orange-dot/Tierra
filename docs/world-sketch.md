# World W: design (step W0)

The design of world W, the plan of `docs/world-plan.md`. It states what
the simulator does, exactly enough to implement and test. Values marked
*default* are parameters of the soup file; the choices the user made in
the review of 2026-12-08 are listed in section 15.

## Contents

1. Mode and activation
2. Values: the width rule
3. Processor W: the opcode map
4. New instructions
5. Inputs
6. Tasks and the check in `out`
7. Reward
8. The changing world
9. Per-cell state and the checkpoint
10. Multi-soup
11. Observer, tools, GUI
12. The ancestor
13. Parameters
14. Tests and gates
15. Decisions of the review

## 1. Mode and activation

World W is on when the opcode map names `inp` or `out`, in the same way
as the S1 experiment is on when the map names `movix` or `rndD` (SI-Q9).
`ExpInit` sets `WorldOn` after the map is loaded. With `WorldOn` false
nothing of this document runs, no random number is drawn, and no state is
kept, so every existing configuration is unchanged (G1, G5, GS0/GSR).

World W implies the experiment framework: the work units of X3, the
experiment stream of X4, the experiment section of the checkpoint (X8).

## 2. Values: the width rule

The decoders of instruction set 0 apply a range rule: after `add`, `mal`
and some other instructions, a destination register whose value lies
outside `±SoupSize` is set to zero (`is.dran = SoupSize`,
`tierra/decode.c`). Random 32-bit inputs would be zeroed by the first
`add`.

So the world works with **`WorldBits`-bit values** (*default 18*):

- inputs lie in `[1, 2^WorldBits − 2]`;
- `nand` keeps only the low `WorldBits` bits of its result;
- `out` compares the low `WorldBits` bits of `cx`;
- the soup file must satisfy `2^(WorldBits+1) <= SoupSize`, so that the
  sum of two values also survives the range rule (checked at start-up,
  error otherwise). At 1M, 18 bits pass; 19 do not.

`tools/w-check` builds every task from `inp`, `nand` and the stack, and
checks the results (section 14).

## 3. Processor W: the opcode map

`gb-W/opcode.map` (and its sham twin `gb-W-sham/`), 64 entries:

| slots | content |
| --- | --- |
| 0x00-0x1f | instruction set 0, as in `gb0` |
| 0x20 | `movix` (regs `ab`) |
| 0x21 | `rndD` (reg `d`) |
| 0x22 | `nand` (regs `cab`): `cx = ~(ax & bx)`, low `WorldBits` bits |
| 0x23 | `add` (regs `cab`): `cx = ax + bx`, the V6.02 instruction |
| 0x24 | `shr` (reg `c`): `cx >>= 1`, the V6.02 instruction |
| 0x25 | `inp` (reg `b`): `bx =` the cell's next input |
| 0x26 | `out` (reg `c`): offer `cx` to the world (section 6) |
| 0x27 | `nopX`: does nothing; not a template nop |
| 0x28-0x3f | duplicates of set-0 slots 0x08-0x1f, as in the S1 maps |

Slots 0x00-0x21 and 0x28-0x3f are those of `gb-SI1-treat64`, so the S1
ancestor's code means the same in world W. `nopX` exists so that the
ancestor can carry filler that is not a template (section 12): a run of
`nop0` would match the complement of the ancestor's `nop1` templates.

The sham map differs only in flag `N` on `out` (section 7).

Examples of what the instructions can build (register use as in the
map above):

- NOT: `inp`, `pushB`, `popA`, `nand` (`cx = ~(x & x) = ~x`), `out`.
- NAND: `inp`, `pushB`, `popA`, `inp`, `nand`, `out`.
- AND: NAND, then `pushC`, `pushC`, `popA`, `popB`, `nand`, `out`.

`movBA` is `bx = ax` (as in `0080aab`), so `ax = bx` goes through the
stack. `tools/wgen.py` has a routine for each of the nine tasks; the
longest, EQU, takes 26 instructions.

## 4. New instructions

| name | decode | effect | flags | counters |
| --- | --- | --- | --- | --- |
| `nand` | `dec1d2s` | `*dreg = ~(sval & sval2) & WMASK` | as `add` | — |
| `inp` | one destination register, no range rule | `*dreg = in[next]`; `next = (next + 1) % 3` | E clear | `EXP_INP` |
| `out` | one source register | the check of section 6 | E clear | `EXP_OUT`, `EXP_TASK0+t` |
| `nopX` | none | nothing; clears E, S, Z like `nop` | | — |

`WMASK = 2^WorldBits − 1`. `add` and `shr` are the existing V6.02
functions; only their map entries are new. `inp` and `out` do not change
any register other than `inp`'s destination. A flaw (`flaw()`) affects
them as it affects other register instructions: through the register
numbers decoded.

## 5. Inputs

Every cell has three inputs `in[0..2]` and a read position `next`.

- **When they are set.** When a cell comes to life with its own genome:
  at `divide` for the daughter, at inoculation, and at the arrival of an
  immigrant (section 10). A mother keeps her inputs for life.
- **How.** Three values drawn from the experiment stream (X4), each
  uniform in `[1, 2^WorldBits − 2]`, drawn again, all three, until they
  are **in general position**: the result of every task on every choice
  of operands (54 values) differs from every input and from the result of
  every other task. `next = 0`.
- **Why general position** (found by `tools/w-check` in W2). Two random
  values often have one's bits inside the other's: with 18 bits a pair
  does so with probability (3/4)^18 ≈ 0.6 %, with 14 bits 1.8 %. Then
  different tasks give the same value (`~x = ~(x & y)` when `x ⊆ y`), and
  a cell that does NOT is also credited NAND. With inputs in general
  position a value offered by `out` belongs to one task only, so a task
  is earned only by computing it. A draw is rejected a few times in a
  hundred at 18 bits.
- **Order of draws.** The stream is drawn at the events above in the
  order the simulator meets them, so the run stays deterministic and
  resumable (the stream state is in the checkpoint).

## 6. Tasks and the check in `out`

Nine tasks, bitwise on `WorldBits`-bit values, as in the literature on
digital evolution of logic functions:

| t | task | function | factor *default* |
| --- | --- | --- | --- |
| 0 | NOT | `~x` | 2 |
| 1 | NAND | `~(x & y)` | 2 |
| 2 | AND | `x & y` | 4 |
| 3 | ORN | `x \| ~y` | 4 |
| 4 | OR | `x \| y` | 8 |
| 5 | ANDN | `x & ~y` | 8 |
| 6 | NOR | `~(x \| y)` | 16 |
| 7 | XOR | `x ^ y` | 16 |
| 8 | EQU | `~(x ^ y)` | 32 |

`x` and `y` are any two different inputs of the cell, in either order;
NOT uses any one input. All results are masked with `WMASK`.

`out` with value `v = cx & WMASK`:

1. If the cell has used up its `WorldOutMax` checks (*default 16* per
   life), nothing happens.
2. If `v` equals one of the cell's inputs, nothing happens (echo rule).
3. For every task `t` and every operand choice, if `v` equals the result,
   task `t` is **done** by this cell. Each task is credited at most once
   per cell; `EXP_TASK0+t` counts the first credit.

Why these rules:

- **The output limit** bounds guessing. With 18 bits, 16 checks and 54
  candidate results, a cell that outputs random values gets any credit
  with probability about 16 × 54 / 2^18 ≈ 0.3 % per life.
- **The echo rule** stops a cell from earning a task whose result happens
  to equal an input.
- **Different inputs.** `x` and `y` must differ, because `f(x, x)` is
  trivial or equal to an input.
- **General position** of the inputs (section 5) makes every credited
  task one the cell computed.

## 7. Reward

The slicer gives each cell a slice of `size_slice` instructions
(`tierra/slicers.c`). In world W:

```
merit      = min(product of factor[t] over the tasks t the cell has
                 done and that the current phase rewards,
                 WorldMeritMax)
size_slice = size_slice * merit
```

Merit is **multiplicative**, as in the literature (user, 2026-12-08), and
capped at `WorldMeritMax` (*default* 1024). A cell with no rewarded task
has merit 1. The tasks of one phase could multiply to
2 × 2 × 16 × 4 × 8 × 16 = 32,768 (phase A); the cap stops one cell from
taking the whole soup's time, and means that past four or five tasks more
tasks add nothing. With `SliceSize` 25 and `SlicRanFrac` 2 a slice is at
most 51 instructions, so at most 52,224 with the cap. Merit is computed at every slice from the
cell's done tasks and the current phase, so a change of phase changes
every cell's reward at once, with no extra state.

**The cell keeps its done tasks for life**, through all its daughters.
A daughter starts with none and must do them itself, so the reward
selects genomes that compute and not lucky mothers.

**Sham (`out` with flag `N`):** the check runs, the tasks are recorded as
done and the counters count, exactly as in the world map, but merit stays
1. This is the W-sham control of the plan: the same work and the same
measures, no reward.

## 8. The changing world

Two task sets alternate. Each set of B differs from the one of A by one
negation, the kind of modular change that favours modular solutions:

| set | tasks |
| --- | --- |
| always | NOT, NAND, NOR |
| A | AND, OR, XOR |
| B | ANDN, ORN, EQU |

Phase `k` of a soup is

```
k = floor((ExpWork + WorldOffset) / WorldPeriod)
```

and the soup rewards *always* plus A when `k` is even, *always* plus B
when it is odd. `ExpWork` is the soup's work units (X3), saved in the
checkpoint, so the phase is deterministic and survives a resume.
*Defaults:* `WorldPeriod` 2,000,000,000 (about 100 generations of a 1M
soup), `WorldOffset` 0. With `WorldPeriod = 0` the world is static and
rewards *always* plus A: the W-static control.

## 9. Per-cell state and the checkpoint

`struct cell` is written raw into `core_out` and its size is fixed
(`static_assert(sizeof(TCell) == 528)`, `tierra/tierra.h`). The world
state therefore lives in a **side table** with the same shape as the cell
arrays, indexed by `CellInd` (array, element):

```c
typedef struct
{   uint32_t in[3];   /* inputs */
    uint8_t  next;    /* next input for inp */
    uint8_t  outs;    /* out checks used */
    uint16_t done;    /* bit t: task t done */
    uint8_t  used;    /* the record belongs to a live cell */
} WCell;
```

- **Where it is set** (as built in W2). Cells never move between array
  slots, and an array is freed only when it is empty, so the table is a
  flat array indexed by `a * CelArSiz + i` that grows on demand. Every
  cell, at inoculation, immigration or division, gets its slot from
  `GetFreeCell`, which calls `WorldBirth` for it: one place covers every
  birth. No death hook is needed: a dead cell's record is never read, and
  the next cell in its slot rewrites it. `inp` and `out` stop the
  simulator if the current cell has no record.
- **Checkpoint version 4.** A world section **before** the experiment
  section, so that the experiment section stays the last 136 bytes, where
  the tools look for it: tag `WRLD`, `u32` count of records, then one
  record of 26 bytes per live cell, in slot order (`u32` array, element,
  `in[0..2]`, then `u8` `next`, `outs`, then `u32` `done`). The reader
  refuses a record for a slot without a live cell. The world parameters
  are in `soup_out`. Versions 1-3 are still read (no world section).
- **Experiment section.** The counter list grows (`EXP_INP`, `EXP_OUT`,
  `EXP_TASK0`-`EXP_TASK8`, 14 counters); the section starts with its
  count of values, and a version 3 file, with three counters, reads with
  the others at 0.

## 10. Multi-soup

- Each soup has its own experiment stream (`MsSeed` before `ExpSeed`, as
  now), so its own inputs.
- **Offset per soup.** `tierra-multi` passes `WorldOffset` to soup `i` as
  `i × 2 × WorldPeriod / n` for `n` soups (*default*), or the value of a
  `worldoffset=N` on the soup's line. With three soups the phases are a
  third of a cycle apart: when one soup switches to B, another already
  rewards B, so its migrants may carry B solutions.
- **Immigrants** get fresh inputs and no done tasks on arrival
  (`WorldBirth`): they must compute in their new soup.
- **Epoch budget** for 1M soups: *default* 1,000,000 instructions per
  epoch (about two rounds of the slicer queue), migration 1 in 200
  daughters, ring. Set in the run configuration, tuned in the pilot.

## 11. Observer, tools, GUI

- **`REQ_WORLD`** (next free request) → frame `WORLD`: `WorldOn`, phase
  `k`, period, offset, bits; per task the number of live cells that have
  it done; the counters. **`REQ_WMAP`** → frame `WMAP`: per live cell its
  start address and `done` mask, for the soup map.
- **`tools/soup.py`, `tools/evolve`:** `tasks.tsv` per census (phase, per
  task done count, cells); the counters go to `exp.tsv` as now.
- **`tools/w`:** a driver for a multi-soup world run (configuration,
  soups, evolution, lineage, assays), in the manner of `tools/s1`.
- **`tools/w-report`:** the measures of `docs/world-plan.md`, section 6,
  with a plot of task shares and phase changes per soup.
- **`tools/w-check`:** unit cases (section 14).
- **GUI:** colour the soup map by `done` mask (a colour per highest task,
  grey for none); a strip of task shares under the population heatmap,
  with phase changes marked; the phase in the statistics row.

## 12. The ancestor

*Working name* `0120aaa`, in `gb-W/` and `gb-W-sham/`:

- the code of `0080aab` (self-replication with `movix` in the copy loop,
  `dx = 0`);
- a block of 40 `nopX` between the copy procedure and the end template:
  never executed, copied with the genome, raw material that mutation can
  turn into `inp`, `nand`, `out` and the rest;
- solves no task and holds no `inp` or `out` (decision D6).

The end template stays the last part of the genome, so the size the
ancestor computes includes the filler. W3 checks that it breeds true
alone in both maps (`tools/s1a-check` in the manner of S1).

**Fallback (D6).** If the W3 probe (one 1M soup, 20 G instructions)
shows no credited task, the ancestor gets the NOT routine of `tools/wgen.py`
(once per reproduction cycle), and the probe is repeated.

## 13. Parameters

Soup-file variables (read only with `WorldOn`):

| variable | default | meaning |
| --- | --- | --- |
| `WorldBits` | 18 | width of world values |
| `WorldOutMax` | 16 | `out` checks per cell life |
| `WorldPeriod` | 2000000000 | work units per phase; 0 = static |
| `WorldOffset` | 0 | phase offset in work units (set per soup by `tierra-multi`) |
| `WorldMeritMax` | 1024 | cap on merit |
| `WorldFactor` | `2 2 4 4 8 8 16 16 32` | merit factor per task, in the order of section 6 |
| `SoupSize` | 1000000 | (existing) |

The soup files `si-W`, `si-W-sham`, `si-W-static` hold them, with the
genebank paths of `gb-W` and `gb-W-sham`. With world W on, `soup_out`
holds every value after `SoupSize`, so a resumed run keeps them; without
it `soup_out` is unchanged.

## 14. Tests and gates

`tools/w-check` (as built in W2) runs the genomes of `tools/wgen.py` in
a soup of 60,000 with `WorldBits` 14 and every genetic operator off, and
reads the counters and the copies from `core_out`:

- each of the nine task routines breeds true and is credited its task and
  no other;
- the sham records and counts the same;
- the echo rule; the output limit (with `WorldOutMax` 2 a NOT after two
  echoes is never credited, with 3 it is);
- the reward, the phases and the sham, by competition from one cell each
  over 20 M: in phase A XOR takes the soup from EQU and from the
  ancestor, in phase B EQU takes it from XOR, and in the sham XOR does
  not take it from the ancestor;
- a `WorldBits` too wide for `SoupSize` stops the simulator at start.

The routines are checked first against a register model in Python (the
check that found that `movBA` is `bx = ax`).

Gates:

| gate | pass condition |
| --- | --- |
| G1, GR, G5, G3 | as before: world code changes nothing in old configurations |
| GS0, GSR | as before, on the four S1 cases |
| GW0 | a world case and its sham are identical on two runs (soup, RNG, experiment and world sections): `tools/compare-exp -g GS0 W-anc W-xor W-sham-xor` |
| GWR | a world case stopped halfway and resumed is identical to an uninterrupted run: `tools/compare-exp -g GSR` on the same cases |
| G7 | multi-soup determinism, with a world case added |

## 15. Decisions of the review

All taken by the user on 2026-12-08 (`docs/world-plan.md`, D9-D14).

1. **Merit:** multiplicative, factors 2, 2, 4, 4, 8, 8, 16, 16, 32
   (section 7).
2. **Cap:** `WorldMeritMax` 1024.
3. **Credit:** for the cell's whole life; daughters start with none.
4. **Task sets:** *always* NOT, NAND, NOR; A = AND, OR, XOR; B = ANDN,
   ORN, EQU (section 8).
5. **Period:** `WorldPeriod` 2 G work units per phase at 1M.
6. **Width and limits:** `WorldBits` 18, `WorldOutMax` 16.
7. **Filler:** 40 `nopX`, ancestor of 120 instructions (section 12).
