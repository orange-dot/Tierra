# Self-improvement in Tierra: standalone design sketch

Status: **design sketch, 2026-11-29.** Nothing in this document is
implemented, and no experiment in it has run. Decisions that are already
made are marked **Decided**. Everything else is a proposal with a default.

This document is self-contained. An agent that elaborates or implements it
should not need any other document to understand the goal, the system, the
constraints or the next step. It names files in this repository and in
`workspace/research/neuro-simbolic` as places to look. Where this document
and the code disagree, the code is the fact, and this document is fixed.

## Contents

1. [Goal](#1-goal)
2. [Rules for the agent](#2-rules-for-the-agent)
3. [Tierra in brief](#3-tierra-in-brief)
4. [This fork: state, build, gates](#4-this-fork-state-build-gates)
5. [neuro-simbolic in brief](#5-neuro-simbolic-in-brief)
6. [Concepts](#6-concepts)
7. [Shared infrastructure (X1-X8)](#7-shared-infrastructure-x1-x8)
8. [S0: measure plain Tierra](#8-s0-measure-plain-tierra)
9. [S1: a heritable variation operator](#9-s1-a-heritable-variation-operator)
10. [S1a: a neural network as the operator](#10-s1a-a-neural-network-as-the-operator),
    including S1a′, a tiny transformer (10.7-10.12)
11. [S1c: self-assessment with internal senses](#11-s1c-self-assessment-with-internal-senses)
12. [S1b: plasticity](#12-s1b-plasticity)
13. [S2: an archive of stepping stones](#13-s2-an-archive-of-stepping-stones)
14. [Later: a network for behaviour](#14-later-a-network-for-behaviour)
15. [Order, dependencies, milestones](#15-order-dependencies-milestones)
16. [Risks](#16-risks)
17. [Open questions](#17-open-questions)
18. [Glossary](#18-glossary)
19. [References](#19-references)

---

## 1. Goal

**Question.** Can Tierra show self-improvement in the Darwin-Godel sense,
with one condition relaxed: the creature does not have to *prove* that a
change is an improvement? Selection decides whether a change survives. A
creature *may* also judge its own changes, if its judgement is itself an
evolved trait that selection grades.

**What would count as a result.**

- A measured answer for plain Tierra (S0): how much improvement it already
  produces, of which kind, and how fast.
- A measured comparison between plain Tierra and Tierra with a heritable
  variation operator (S1, S1a), against a control that differs only in
  function.
- A measured answer to whether evolved self-assessment is accurate (S1c):
  the correlation between what creatures decided and what an independent
  assay says.
- Negative results count. "The operator is lost to drift" and
  "self-assessment does not become accurate" are results, if the
  measurement behind them holds.

**What is out of scope.** Claims about intelligence. External fitness
functions, except where a section names one as a variant with its own
control. Changes to the existing instruction sets, the existing reference
cases or the modernization plan.

---

## 2. Rules for the agent

These rules apply to all work under this document.

- **Repository.** `workspace/research/Tierra` in the lab at
  `/data/work-base` (`~/work-base` is a symlink to it). Default branch
  `fedora-build`. `origin` = the public fork `orange-dot/Tierra`,
  `upstream` = `bioerrorlog/Tierra`.
- **Never break the existing evolution.** Every existing reference case
  must stay identical (gate G1, section 4). Experiment code lives in new
  instruction sets, new opcode maps, new `si` files and new tools. It must
  not change the behaviour of any existing set or file.
- **Determinism.** Every new mechanism is deterministic. It uses no
  wall-clock time, no host measurements, no thread timing and no
  uninitialized memory. Randomness comes only from a seeded stream (X4).
- **Evidence.** One run = one binary = one manifest. A claim names the
  runs and the manifest that support it. Numbers are copied from artifacts,
  never retyped from memory. A negative or null result is recorded with
  the same care as a positive one.
- **Pre-registration.** Before an experiment runs, its configuration file
  records the metric, the number of seeds, the budget and the comparison.
  Changing any of them after seeing results starts a new experiment ID.
- **Long runs.** Wrap every run longer than a few minutes in
  `systemd-inhibit --what=sleep:idle --why="<id>" <command>` from the
  start. Closing the laptop lid still suspends the host.
- **Hosts.** H1 (i7-4600U, 2 cores / 4 threads, 8 GB) is the reference host.
  H2 (Core 7 240H, 16 threads, 32 GB, WSL2) is for long and parallel runs.
  Results are compared only within one host. Every manifest records the
  host.
- **Writing.** Technical documents and code comments in this repository are
  in English. Keep a plain, factual tone: no superlatives, no claims beyond
  the evidence.
- **Commits.** Short, imperative, capitalized subjects (for example
  `Add competition assay tool`). No `Co-Authored-By:` trailers and no tool
  footers. The commit author is whatever the repository's `user.name` /
  `user.email` say. Commit only what the task needs, and push only when
  the user asks.
- **Do not touch.** `private/` (local, unversioned material), the files in
  `ref/`, existing `si*` files, existing `gb*/` directories, existing
  opcode maps, and `docs/modernization-plan.md`. Other documents may be
  referenced, not edited, unless the user asks.
- **Build caution.** In the gnu89 tree, do not run `make clean` in
  `tierra/`. It deletes tracked generated files.
- **Ask the user** before deciding anything listed in section 17, before
  changing licensing, and before publishing anything.

---

## 3. Tierra in brief

Tierra (Thomas S. Ray, 1990-2004, this fork is V6.02) is a virtual
computer whose memory is a ring of instruction cells, the **soup**.
Self-replicating machine-code programs, the **creatures** or **cells**,
live in the soup. They compete for memory and CPU time. Nothing assigns
fitness. A creature that copies itself faster or more reliably, or that
uses other creatures, leaves more copies. Mutation provides variation.

### 3.1 Soup, cells, CPUs

- The soup is an array of `SoupSize` instruction cells (`si0`: 60,000).
  A cell value is an opcode: `typedef unsigned char Inst` in
  `tierra/tierra.h`. Only the low `InstBitNum` bits are meaningful:
  5 bits for a 32-instruction set, 6 bits for a 64-instruction set.
- A creature owns a contiguous block of the soup, its genome.
- Each creature has a virtual CPU (`Cpu` in `tierra/tierra.h`):
  - registers `re[]` (`NUMREG` = 6 are allocated; instruction set 0
    names only `ax`, `bx`, `cx`, `dx`);
  - the instruction pointer `ip`;
  - a stack of `STACK_SIZE` = 10 entries;
  - flags, including the error flag `E`.

  A cell may have several CPUs (threads, `MaxCpuPerCell` = 16), but
  instruction set 0 does not use threads.
- Registers are 32-bit signed (`I32s`). Some instructions reduce results
  modulo a range (`DoMods` in `tierra/instruct.c`). Undefined behaviour in
  the C code is pinned by `docs/semantics.md`. Any model of the machine
  must follow that file, not the C standard.

### 3.2 Addressing by templates

There are no absolute jump targets. A **template** is a run of `nop0` and
`nop1` cells. An instruction such as `jmpo` or `adrb` that is followed by a
template searches for the nearest **complementary** template (`nop0` ↔
`nop1`), outward, backward or forward, within `SearchLimit` × the average
creature size (`si0`: 5). Inserting or deleting a `nop` therefore changes
which code a jump reaches. This is the main reason why two genomes that
differ in one cell can behave very differently.

### 3.3 Instruction set 0 (`gb0/opcode.map`, used by `si0`)

32 instructions. Each one costs one unit of CPU time. The opcode is in hex.

| Op | Name | Effect |
| --- | --- | --- |
| 00 | `nop0` | no operation; template bit 0 |
| 01 | `nop1` | no operation; template bit 1 |
| 02 | `not0` | flip the low bit of `cx` |
| 03 | `shl` | shift `cx` left by one |
| 04 | `zero` | `cx = 0` |
| 05 | `ifz` | execute the next instruction only if `cx == 0`, else skip it |
| 06 | `subCAB` | `cx = ax - bx` |
| 07 | `subAAC` | `ax = ax - cx` |
| 08 | `incA` | `ax += 1` |
| 09 | `incB` | `bx += 1` |
| 0a | `decC` | `cx -= 1` |
| 0b | `incC` | `cx += 1` |
| 0c-0f | `pushA`..`pushD` | push a register |
| 10-13 | `popA`..`popD` | pop into a register |
| 14 | `jmpo` | jump to the nearest complementary template, searching outward |
| 15 | `jmpb` | the same, searching backward |
| 16 | `call` | push `ip`, then jump as `jmpo` |
| 17 | `ret` | pop `ip` |
| 18 | `movDC` | `dx = cx` |
| 19 | `movBA` | `bx = ax` |
| 1a | `movii` | `[ax] = [bx]`: copy one cell. Copy mutation and the daughter fill count apply here |
| 1b | `adro` | find the complementary template outward; the address goes to `ax` |
| 1c | `adrb` | the same, backward |
| 1d | `adrf` | the same, forward |
| 1e | `mal` | allocate `cx` cells for a daughter; the address goes to `ax` |
| 1f | `divide` | make the daughter an independent creature |

Instruction set 0 has **no instruction that writes a register value into
the soup**. A creature in `si0` can copy cells (`movii`) but cannot compute
a new opcode and store it. Other sets in this repository can: `gb1`,
`gb2` and `gb3` have `movid` (register to soup) and `movdi` (soup to
register); `gb1` also has `get` and `puticc` for communication between
cells; `gb8` is a 64-instruction set that fills its slots partly with
duplicates such as a second `not0` and `ifz`. The full network set in
`tierra/opcode.map` (64 instructions) contains `ttime`. In V6.02 it read
the wall clock; since D15 of the modernization plan (2026-12-01) it
returns `InstExe.m`, so it is deterministic (`docs/semantics.md`,
section 4).

### 3.4 Allocation, division, protection

- `mal` allocates a block for the daughter. `MalMode` chooses where:
  0 first fit, 1 better fit (the `si0` default), 2 random preference,
  3 near the mother, 4 near the address in `bx`, 5 near the top of the
  stack, 6 at a suggested address. If no free block is found within
  `MalTol` × the average size, the reaper frees memory.
- `divide` succeeds only if the daughter is at least `MinCellSize` (12)
  cells, and at least `MovPropThrDiv` (0.7) of the daughter was filled by
  copy instructions (`mov_daught`). Otherwise the error flag is set.
- Memory protection is set per class of memory, with bits 1 = execute,
  2 = write, 4 = read. In `si0`:
  - `MemModeFree = 0`: free memory is unprotected;
  - `MemModeMine = 0`: a creature may read, write and execute its own
    memory, so **self-modification is allowed**;
  - `MemModeProt = 2`: other creatures' memory is write-protected, but can
    be read and executed. This is what makes parasites possible: they run
    a host's copy loop.

### 3.5 Time: the slicer

The slicer gives each living cell a time slice in turn, a round-robin
queue. In `si0` the slice is `SliceSize` = 25 instructions with a random
component (`SliceStyle = 2`, `SlicRanFrac = 2`). `SizDepSlice = 1` makes
the slice depend on genome size. The code is in `tierra/slicers.c` and
`tierra/queues.c`. Total executed instructions are counted in `InstExe`, in
millions (`.m`) and units (`.i`). A run stops when `InstExe.m` reaches
`alive`, if `AliveGen = 0`.

### 3.6 Death: the reaper

- A new cell enters the **bottom** of the reaper queue (`EntBotReaper` in
  `tierra/queues.c`).
- A cell moves **up** past the cell above it when its error count
  (`d.flags`) is greater or equal (`UpRprIf`). It moves **down** past the
  cell below it when its error count is lower or equal (`DownReperIf`).
- When memory is needed, the reaper kills from the top part of the queue
  (`ReapRndProp` = 0.3 is the top proportion it picks from; `MalReapTol = 1`
  reaps the oldest creature within `MalTol`).
- `LazyTol` (10) limits how long a cell may live without reproducing.
  `DropDead` (5) stops the run if nothing reproduced in the last 5 million
  instructions.

### 3.7 Variation

Every genetic operator is set as "one event per N generations", and 0
switches it off (`if (GenPer...)` in `tierra/bookeep.c`). `si0`:

| Parameter | `si0` | Meaning |
| --- | --- | --- |
| `GenPerBkgMut` | 32 | background mutation ("cosmic ray") at random soup cells |
| `GenPerFlaw` | 32 | flaws: occasional off-by-one results of instructions (`flaw()`) |
| `GenPerMovMut` | 0 (off) | copy mutation inside `movii` |
| `GenPerDivMut`, `GenPerCroInsSamSiz`, `GenPerInsIns`, `GenPerDelIns`, `GenPerCroIns`, `GenPerDelSeg`, `GenPerInsSeg`, `GenPerCroSeg` | 32 each | operators applied at `divide`: insertion, deletion, crossover of instructions and segments |
| `MutBitProp` | 0.2 | proportion of mutations that are bit flips; the rest are random replacements |

### 3.8 Genebank and names

- With `DiskBank = 1`, genotypes are archived under `GenebankPath`. A
  genotype is saved when it reaches `SavMinNum` (10) individuals and
  `SavThrPop` (2 %) of the population or `SavThrMem` (2 %) of memory.
- **Names** are the genome size in four digits plus three letters in order
  of first appearance: `0080aaa`, `0080aab`, ... One file per size class:
  `gb/0080.gen`, plus `.tmp` files during the run.
- Each index entry (`struct indx_t` in `tierra/genebank.h`) records:
  - the name, and the parent's name and size (`pgen`, `psize`);
  - a content hash;
  - the origin, as a wall-clock time `originC` and an instruction count
    `originI`;
  - the maximum population and memory share.

  The parent fields make **lineage reconstruction** possible, with gaps
  where a parent was never saved.
- The `.tie` text of a genotype records `1st_daughter` and `2nd_daughter`:
  the instructions spent to make each daughter, `mov_daught`, and
  `breed_true`. These are cheap measures of replication cost.
- Tool `tierra/arg`: `arg c 0080.gen 0080aaa.tie` assembles, and
  `arg x 0080.gen aaa` disassembles to `.tie` text.

### 3.9 Soup configuration files (`si*`)

A plain text file of `Name = value` lines, then a list of inoculations.
`si0` ends with:

```text
center
0080aaa
```

The list may contain placement words (`center`, `space N`) and genotype
names. `NumCells` counts the creatures and gaps in the list. `si1` uses
`space 30000` then `0095aaa`. `GenebankPath` and `IMapFile` (the opcode
map, which is read from the genebank directory) select the instruction set.
`seed` sets the RNG, and 0 means time-based, which is never allowed here.

### 3.10 The ancestor `0080aaa` (instruction set 0)

Written by Ray. 80 cells, of which 4 are template markers at each end. It
finds its own start and end through templates, computes its size,
allocates a daughter, copies itself cell by cell, divides, and loops. From
`tierra/gb0/0080aaa.tie`, with comments shortened:

```text
 0- 3  nop1 x4                 beginning marker
 4- 8  zero not0 shl shl movDC cx = 4; dx = 4
 9-13  adrb nop0 x4            ax = address of the beginning marker
14-15  subAAC movBA            ax -= cx; bx = start of mother
16-20  adrf nop0 nop0 nop0 nop1  ax = address of the end marker
21-22  incA subCAB             ax += 1 (include the end dummy); cx = size
23-26  nop1 nop1 nop0 nop1     reproduction loop template
27     mal                     allocate cx cells; ax = daughter
28-32  call nop0 nop0 nop1 nop1  call the copy procedure
33     divide
34-38  jmpo nop0 nop0 nop1 nop0  back to the reproduction loop
39     ifz                     dummy, separates templates
40-43  nop1 nop1 nop0 nop0     copy procedure template
44-46  pushA pushB pushC
47-50  nop1 nop0 nop1 nop0     copy loop template
51     movii                   [ax] = [bx]
52-53  decC ifz                cx -= 1; if cx == 0 then
54-58  jmpo nop0 nop1 nop0 nop0    leave the copy procedure
59-60  incA incB
61-65  jmpo nop0 nop1 nop0 nop1  back to the copy loop
66     ifz                     dummy
67-70  nop1 nop0 nop1 nop1     copy procedure exit template
71-74  popC popB popA ret
75-78  nop1 nop1 nop1 nop0     end template
79     ifz                     dummy, separates creatures
```

Recorded cost: 827 instructions for the first daughter, 809 for the
second, `mov_daught` 80, `breed_true` 1.

### 3.11 What Ray observed

In runs from this ancestor, evolution found, among other things:

- shorter genomes;
- more efficient copy loops;
- parasites, which have no copy loop of their own and use a host's;
- creatures that resist parasites, and hyper-parasites;
- groups that replicate only together.

Selection in Tierra has no external objective. Every improvement is
relative to the current ecology.

---

## 4. This fork: state, build, gates

### 4.1 State (updated 2026-12-07)

- Public fork `orange-dot/Tierra`, branch `fedora-build`.
- **Phases 0-8 of the modernization plan are done** (Phase 7 with models
  7a and 7b), and the first release is tagged locally (`c23-r1`), not yet
  published. The C23 core, the observer (Phase 4), the GTK GUI and
  multi-soup runs exist. Phase 9 (diploid) has not started.
- **M0 of this document is done** (2026-12-07): `exp/README.md` describes
  the tools.
- The modernization plan is in `docs/modernization-plan.md`. It is a
  separate track with its own rules, and its goal is bit-identical
  evolution in C23. This document is **outside** that plan. The plan
  excludes new simulation features, and everything here is one.
- **Decided (plan D12):** the first release is the single-soup C23 core,
  an `arg` compatible with V6.02 archives, and the observer and GUI. The
  experiments that need simulator changes (S1 and later) are built on the
  C23 core after that release. S0 can start now.

### 4.2 Build and reference

- Builds are Meson (`README.md`): `build/meson-debug` for the gates,
  `build/meson-release` (`-O2`, `-Dtieaudio=false`) for experiments. Both
  give the G1 reference results. The gnu89 build and `build-fedora.sh` no
  longer exist. `SHADOW` stays the only reference configuration.
- Phase 0 tools:

  | Tool | Role |
  | --- | --- |
  | `tools/ref-setup` | prepare inputs |
  | `tools/ref-run` | run one case |
  | `tools/ref-hash` | hash a run's artifacts |
  | `tools/ref-capture` | build a host reference |
  | `tools/compare-ref` | gates G0 and G1 |
  | `tools/compare-resume` | gate GR |

- `ref/cases.tsv` lists 17 cases and is authoritative. `ref/mask` lists the
  fields that legitimately vary between runs: wall-clock fields, the
  `TierraClock`, log positions. The host references are in
  `ref/H1/<case>/`.
- A full `tools/compare-ref --all` pass takes about 7 minutes on H1.

### 4.3 Gates of the plan that this work must respect

| Gate | Meaning |
| --- | --- |
| G0 | every case is identical on two runs from a clean checkout |
| G1 | every case is identical to the host reference (`tools/compare-ref --all`) |
| GR | a resumed run is identical to an uninterrupted run with a checkpoint at the same point |
| G7 | multi-soup runs are identical across repeats and across CPU placements (Phase 7) |

### 4.4 Parts of the plan that this work uses

- **Phase 3 (C23 conversion)**, the base for all simulator changes here.
- **Phase 4 (observer)**: a non-blocking Unix socket that streams soup
  maps, cell tables and genotype tables, with gate G5. G5 requires that an
  observer never perturbs the run. Lineage events and decision logs (X6)
  can later travel this way.
- **Phase 7 (multiple soups)**:
  - one process per soup, joined by shared memory;
  - epochs of a fixed instruction budget (10,000 by default) with a barrier;
  - migrants inserted in a fixed order;
  - 7a is the island model, which S2 uses.
- **D8**: instruction sets and opcode maps are runtime configuration, so a
  new map does not change existing behaviour.

### 4.5 Runs that already exist

`runs/` is untracked. `runs/2026-11-29-gb1` is a genebank run of `si0`
with seed 20261129. Its `gb/` has 70 size classes. Inputs for S0 start
there.

### 4.6 Licensing

- Tierra is under Ray's own license (`tierra/license.h`, `Tierra.doc`):
  - no profit from distributing it, or from using the process the code
    creates;
  - notices stay unaltered and credits appear in the documentation;
  - changes are documented and marked;
  - the principal author is notified.
- **Decided:** the whole fork, including new components, stays under that
  license. Changes are recorded in `CHANGES.md`.
- **neuro-simbolic** (section 5) is AGPL-3.0 and is the user's own work:
  its history has a single author. **Stated by the user (2026-11-29):**
  the user can relicense parts of it to fit Tierra's license.
  - **Rule:** no neuro-simbolic code is copied into this repository until
    the user has recorded that relicensing for the parts concerned.
  - Until then, the two projects meet only through data, as separate
    programs.
  - Ideas and algorithms may be reimplemented at any time.

---

## 5. neuro-simbolic in brief

The repository is `workspace/research/neuro-simbolic` (public
`orange-dot/neuro-simbolic`, `main` @ `96c119e`).

### 5.1 What it is

A research framework for self-improvement in which a change is accepted
only with a machine-checkable proof. Its parts are Go (1.25, module
`github.com/neurosymbolic/validator`) plus a Lean 4 project in
`validation/` (toolchain `leanprover/lean4:stable`).

| Package | Role |
| --- | --- |
| `internal/egraph` | E-graph with equality saturation over JSON expressions. Rules are `{Name, LHS, RHS, Bidirectional}` patterns; `Saturate`, `ExtractBest`, `CompareExpressions` |
| `internal/rewrite` | term rewriting |
| `internal/synthesis` | a CEGIS loop (counterexample-guided synthesis) |
| `internal/ir` | the spec language and Lean code generation. A spec has `state`, `inv`, `goal`, `step` and `metric`. Expression operators: `var`, `nat`, `add`, `sub`, `mul`, `div`, `mod`, `if`, comparisons, boolean operators, temporal and bounded quantifiers. State types: `Nat`, `List Nat`, pairs, `Bool` |
| `internal/lean` | Lean 4 runner |
| `internal/evolution` | evolutionary search: a MAP-Elites style archive of niches, mutation (including an adaptive rate), crossover, selection (tournament plus novelty, 70/30), lineage |
| `internal/verify` | anti-hack checks against reward hacking, and certificates |
| `internal/genome` | evolvable loop parameters |
| `experiment/c` | a C port of the core (about 5,400 lines: `egraph.c`, `rewrite.c`, `ir.c`, `verify.c` and others; JSON through the bundled cJSON), checked against shared JSON test vectors |

- **Smoke:** `bash scripts/smoke.sh`, which runs `go test` over the core
  packages and excludes `internal/integration` and `internal/llm`.
- **Proofs:** `cd validation && lake build`.

### 5.2 The anti-hack rules (`internal/verify/antihack.go`)

1. No proof, no fitness.
2. A high empirical score with a much lower formal success rate (ratio
   above 1.5, empirical score at least 0.87) signals gaming.
3. A minimum proof difficulty; mostly trivial proofs are flagged.
4. A new capability must be shown, compared with the parents.
5. A minimum novelty score.

These rules exist because neuro-simbolic has an external objective that
can be gamed. Tierra has none. What carries over is the idea behind rule
2: **when an empirical signal and an independent check disagree, the
disagreement is the signal.** S1c uses exactly that.

### 5.3 What this work needs from neuro-simbolic, and what is missing

| Need | Available | Missing |
| --- | --- | --- |
| canonical forms of straight-line code | E-graph and rules over JSON expressions | a 32-bit signed, wrapping integer type and bit operators (`xor`, `shl`, low-bit flip). The IR is `Nat`-based today, and Lean has `BitVec` for this |
| a machine model for proofs | Lean project and code generation | a model of instruction set 0: registers, stack, `ip`, templates, `mal`, `divide`, protection |
| a classifier pipeline | Go tooling and the test-vector pattern | an adapter that reads Tierra data (X7) |

---

## 6. Concepts

### 6.1 Three positions

| | Godel machine (Schmidhuber 2003) | Darwin Godel Machine (Zhang, Hu, Lu, Lange, Clune 2025) | this work |
| --- | --- | --- | --- |
| who makes the change | the system itself | the agent rewrites its own code | the creature's own code, heritably |
| who accepts the change | a proof that utility increases | an empirical benchmark | selection; the creature's evolved judgement may also act (S1c) |
| what keeps stepping stones | nothing | an archive of all agents, with parents sampled from it | S2 |

The Godel machine changes itself only after it proves the change is
useful. That is safe and almost never applicable. The Darwin Godel Machine
replaces the proof with an empirical test on coding benchmarks and keeps an
archive, so it can improve through steps that were not better at the time.
Its authors also report objective hacking.

This work drops the last external judge. Selection decides.

### 6.2 What keeps "self" in self-improvement

Without any self-evaluation, what is left is ordinary Tierra: blind
variation and differential reproduction. To be more than that, the
**mechanism that produces variation must be part of the genome and must be
inherited.** Selection then acts on how well a lineage varies, and not only
on how well it replicates. This is evolution of evolvability.

Today the simulator imposes variation (section 3.7), and the creature
cannot influence it. In instruction set 0, a creature cannot even write a
computed opcode (section 3.3). S1 gives it a cheap way to vary its
offspring, and makes that way heritable.

### 6.3 Two kinds of judgement

| | the creature's self-assessment | the observer's measurement |
| --- | --- | --- |
| what it is | an evolved trait, part of the genome or of its network | competition assays (X5) and semantic classification (X7) |
| what it does | **acts**: keeps or reverts a change, drives learning | **measures**: never feeds back into the run |
| is it truth | no, it is the creature's opinion | yes, it is the reference |
| who grades it | selection | nobody; it is the yardstick |

Self-assessment is accepted as a **mechanism**, not as a **claim of
truth**. The observer stays. It is the yardstick for how accurate
self-assessment is.

A creature never sees an observer result (SI-Q6). If it could, the
observer would become an external fitness function.

### 6.4 Selection says less than it seems

Selection reports "this reproduced better, here, now". It does not say why.
It also says nothing absolute, because fitness is relative to the current
ecology and often depends on frequency: a parasite is not a better
replicator, it exploits others better. So the observer measures two
things:

- whether a change helps, against a fixed opponent and in fixed conditions
  (assay);
- what kind of change it is (classification):
  - **optimization**: the same behaviour at lower cost;
  - **innovation**: a new behaviour;
  - **exploitation**: the change depends on other creatures;
  - **neutral**: equivalent behaviour at equal cost;
  - **degradation**: worse at the same behaviour.

### 6.5 Hacking the physics

With no external objective, the only thing selection can "hack" is the
simulator itself. Any undefined behaviour, any loophole in the semantics,
and any instruction priced below its real cost becomes an "improvement".
Consequences:

- `docs/semantics.md` and the explicit C23 semantics are preconditions;
- every new instruction has a defined cost (X3);
- every new mechanism has a written semantics before it runs;
- parasitism is a legitimate strategy, not a violation.

### 6.6 Lamarck, Baldwin, neuromodulation

- **Lamarckian inheritance** means that traits acquired during a lifetime
  are inherited. In Tierra it is the default: a mother copies her own
  memory, so if she changed it while alive, the daughter inherits the
  change.
- **The Baldwin effect** means that lifetime learning guides evolution
  without being inherited, because creatures that *can* learn are
  selected. Hinton and Nowlan (1987) showed it in a small simulation.
  In Tierra, Baldwinian inheritance needs a protected original copy,
  which costs memory. Which mode wins is then an evolved trait.
- **Neuromodulation** is a signal that changes how a network behaves or
  learns, instead of carrying the data itself. An OU master's thesis
  (Esther Lo, *Neuromodulation in Artificial Systems*, 2012, chaired by
  Ray) reviews it in artificial neural networks. Its conclusions:
  - neuromodulation can improve robustness and evolvability;
  - it can destabilize a network's basic function;
  - its extra components can make training or evolution harder.

  S1b uses such a signal as the learning signal.

---

## 7. Shared infrastructure (X1-X8)

Built once and used by several experiments. X1, X5, X6 and X7 work on the
existing reference build and are needed for S0. X2, X3, X4 and X8 change
the simulator and need the C23 core.

### X1. Experiment layout and manifests

- **Tracked:** `exp/<id>/`, one directory per experiment ID (for example
  `exp/S0-gb1/`). It holds:
  - `exp.toml`, the pre-registration: question, configurations, seeds,
    budget, metric, comparison, and the decision rule for the result;
  - the `si` files and genebank inputs it uses;
  - `README.md`, the result summary, written after the runs.
- **Untracked:** `runs/<id>/<config>/<seed>/` holds the artifacts and a
  `manifest`. The manifest records:
  - host, commit, build command and flags, binary hash;
  - `si` hash, opcode map hash, seed, budget;
  - the exact command line, exit status, start and end `InstExe`;
  - the hash of every output file.
- **Naming:** new instruction sets use genebank directories `gb-SI<n>/`
  and soup files `si-SI<n>-<variant>`. Existing names are never reused.

### X2. Extended opcode maps and the sham control

- **The problem.** Adding even one instruction to the 32-instruction set 0
  makes the map 33 entries. `InstBitNum` becomes 6, so:
  - background bit flips act on 6 bits;
  - random replacements draw from a larger alphabet;
  - many cell values change meaning.

  A treatment that adds instructions would differ from plain set 0 in its
  mutation landscape, not only in function.
- **The rule.** Every experiment that adds instructions uses a
  **64-entry map** with a fixed layout:
  - slots 00-1f are instruction set 0, unchanged;
  - slots 20-3f hold the new instructions, and the rest are filled with
    duplicates of set 0 instructions, following `gb8`'s precedent.
- **Controls.** Each such experiment has three configurations:
  - **base-32**: plain `si0` with `gb0/opcode.map`, which S0 measured;
  - **sham-64**: the 64-entry map. Each new instruction is replaced by a
    **sham** with the same cost and the same draws from the experiment
    stream (X4), but no function. For example, a sham `movix` behaves
    exactly like `movii`;
  - **treat-64**: the 64-entry map with the real instructions.

  The treatment effect is treat-64 against sham-64. The difference between
  sham-64 and base-32 measures the effect of the encoding alone.
- **The fill.** Which duplicates fill the free slots is fixed once (SI-Q3)
  and reused by every experiment, so results stay comparable.
- **Implemented (M2, 2026-12-08).** A sham is the map flag `N` on the
  instruction's entry. The genome and its `.tie` text stay the same in
  sham-64 and treat-64; only the map differs. S1-A maps:
  `tierra/gb-SI1-sham64/`, `tierra/gb-SI1-treat64/` (`exp/README.md`).

### X3. Instruction cost

- Tierra charges one slice unit per instruction. New instructions that do
  more work (a network evaluation, a sense read) must cost more, or they
  are free computation.
- **Work units.** Each instruction has a cost `c >= 1` in work units, taken
  from the opcode map, with 1 as the default. The slicer decrements the
  slice by `c`. A run's budget and stop condition (`alive`) are counted in
  work units. `InstExe` keeps counting executed instructions, and a new
  counter counts work units. For all existing maps `c = 1`, so the two
  counters are equal and G1 is unaffected.
- **Pricing rule.** An instruction's cost is proportional to its number of
  elementary operations (memory reads and writes, multiply-accumulates).
  The constant is fixed per experiment in `exp.toml`.
- **Implemented (M2).** `ExpWork` in `tierra/experiment.c`. Census
  intervals and observer steps still count instructions.

### X4. The experiment RNG stream

New mechanisms never draw from the simulator's RNG (`tierra/trand.c`). If
they did, a treatment would shift the RNG sequence of every later mutation
and placement, and confound its own effect. They use a separate stream,
seeded from the run seed and a fixed experiment constant, with a
documented generator (for example SplitMix64). The draws per instruction
are fixed and documented. Sham instructions make the same draws.
**Implemented (M2):** SplitMix64, seeded with the run seed XOR
`0x5449455252415831` (`tierra/experiment.c`). `rndD` makes one draw,
`movix` none.

### X5. Competition assay

- **Purpose.** The operational definition of improvement.
- **Setup.** A fresh soup with the experiment's `si` settings, inoculated
  with genotypes A and B. By default it holds one cell of each, at
  `space`-separated positions. Variants use initial ratios 1:1, 1:9 and
  9:1, to detect frequency dependence.
- **Two modes:**
  - **fixed**: every genetic operator off (`GenPer...` = 0). This measures
    the genotypes themselves;
  - **evolving**: operators as in the experiment. This measures lineages:
    the share held by all descendants of A against all descendants of B.
- **Output:** the population and memory share of each side over time, and
  the final share after a budget (default 50 M work units, or extinction).
- **Repetition.** N seeds (default 20). The report gives win counts, the
  median and interquartile range of the final share, and a two-sided sign
  test across seeds. A difference counts only if the pre-registered
  decision rule says so.
- **Census source.** A periodic count of cells by genotype, from the
  observer: the run starts paused (`--observe-paused`) and is stepped to
  every million instructions, so the sample points depend on the run
  alone (decided 2026-12-07). `tierra.log` does not record single births,
  only genotypes saved and lost, so it cannot be the source. Descendants
  are attributed through the parent of each genotype; one born and dead
  between two censuses is not seen (`exp/README.md`).
- **Tool:** `tools/assay`, which writes into `runs/<id>/assay/`.

### X6. Lineage reconstruction and event logs

- **From the genebank:** `pgen`, `psize`, `originI` give a parent tree of
  saved genotypes. A child whose parent was never saved attaches to its
  nearest saved ancestor. The tool reports the share of such gaps.
- **Later, from the observer:** birth events with parent identity give the
  full tree.
- **Experiment decision log** (S1c, S1b): one record per self-assessment
  decision: work-unit time, cell, birth genotype, position, old and new
  value, sensed value or values, decision. It goes to a file per run or to
  the observer. It must not change the run, by the same rule as gate G5.
- **Tool:** `tools/lineage`.

### X7. Semantic classifier

Levels, from cheap to expensive. Each level is useful alone.

- **L0, syntactic.** Alignment and diff of two genomes, using the existing
  `tierra/genalign` and `tierra/diffscan`.
- **L1, solo behaviour.** Run the genotype alone in a fresh soup with all
  operators off. Record:
  - whether it divides;
  - whether daughters breed true;
  - work units per daughter (compare `1st_daughter` / `2nd_daughter` in
    the `.tie`);
  - errors per cycle.
- **L2, dependence.** Run it alone and together with its host or ancestor.
  Replicating only when another genotype is present means exploitation.
- **L3, block canonicalization.**
  - Split the genome into the template skeleton (templates and the control
    instructions that use them) and straight-line blocks between them.
  - Express each block as a transfer function on `ax..dx` and the stack.
  - Canonicalize the blocks with equality saturation, and compare
    genotypes by skeleton plus canonical blocks.
  - This needs the 32-bit wrapping integer type and bit operators
    (section 5.3).
- **L4, proof.** A Lean model of instruction set 0 and a proof that
  `0080aaa` replicates: it copies `[start, end)` into the block that `mal`
  returned, under stated assumptions (allocation succeeds, no mutation, no
  other writer). Proofs for selected descendants follow the same pattern.
- **Classes** (section 6.4):

  | Class | Rule |
  | --- | --- |
  | optimization | same L1/L3 behaviour class, fewer work units per daughter |
  | innovation | new behaviour class |
  | exploitation | per L2 |
  | neutral | equivalent at equal cost |
  | degradation | same class, higher cost or lower breed-true rate |

- **Where it lives.** L0-L2 are C or shell tools in this repository. L3
  and L4 start in neuro-simbolic as a separate program, reading a JSON
  export defined here (`tools/export-genome`: genotype, instruction set,
  cells, templates, blocks). They move into this repository only after
  relicensing (section 4.6).

### X8. Cell-state additions and checkpoints

Any new per-cell state must be part of the checkpoint, so GR still holds
for experiment configurations. This covers sense counters (S1c), work-unit
counters (X3) and the RNG stream state (X4).

Experiment gates:

| Gate | Pass condition |
| --- | --- |
| GS0 | every experiment configuration is identical on two runs |
| GS1 | with experiment code compiled in, G1 still holds for every existing case |
| GSR | resume is identical for experiment configurations |

**Implemented (M2):** the experiment section at the end of the checkpoint
(`tierra/checkpoint.c`, version 2), and `tools/compare-exp` for GS0 and
GSR. GSR found K3: `soup_out` rounds four running sums, so the checkpoint
now saves them in full precision (`CHANGES.md`).

---

## 8. S0: measure plain Tierra

**Question.** How much improvement does plain Tierra produce, of which
kind, and how fast?

**Simulator changes:** none. The work runs on the reference build.

**Steps.**

1. **Lineage.** Run `tools/lineage` on `runs/2026-11-29-gb1`. Report the
   gap share and the main lineages, those with the largest maximum
   population.
2. **Classification.** Run L0-L2 on every saved genotype. Count genotypes
   per class.
3. **Assays.** Fixed-mode assays (X5) of each main-lineage genotype
   against its saved parent and against `0080aaa`.
4. **Trajectory.** Plot the improvement over origin time (`originI`).
5. **Repeat.** Steps 1-4 on fresh `si0` runs with seeds 20261129,
   20261130, 20261131, which are the R0 reference seeds, plus more seeds
   pre-registered in `exp/S0-*/exp.toml`.

**Measures.**

- the number of steps per class;
- the share of steps that win their assay against the parent;
- work units per daughter along lineages;
- how frequency-dependent the outcomes are.

**Exit criterion.** `exp/S0-*/README.md` reports the measures, names the
runs, and gives the baseline numbers that later experiments compare
against.

**Expected difficulty.** Low for L0-L2 and the assays. L3 and L4 are not
required for S0 to finish. They can join when available.

---

## 9. S1: a heritable variation operator

**Question.** If creatures get a cheap, heritable way to vary their
offspring, do they keep it, and does it raise the rate of beneficial
change?

**Configuration:** a new 64-entry map (X2), costs (X3), the experiment
stream (X4).

### 9.1 Proposed instructions (S1-A)

| Name | Effect | Cost | Sham |
| --- | --- | --- | --- |
| `movix` | `[ax] = [bx] XOR (dx & mask)`, where `mask` keeps the low `InstBitNum` bits. It counts toward `mov_daught` and follows the same copy-mutation and protection rules as `movii` | 1 | behaves as `movii`, ignores `dx` |
| `rndD` | `dx = next value of the experiment stream (X4)` | 1 | draws the same value, then sets `dx = 0` |

Two primitive, local instructions are enough for three capacities:

- **directed variation:** a chosen XOR mask;
- **self-chosen stochastic variation:** a mask computed from `rndD`;
- **a heritable variation rate:** the code that decides when `dx` is
  non-zero.

The rate can evolve, because it is code. This is the Tierra form of the
self-adaptive mutation rates known from evolution strategies.

**Alternative S1-B, deferred:** `rwr k`, which applies rule `k` from a
small fixed table of local rewrites (for example swapping two adjacent
cells, or duplicating a cell) to the region at `ax`. It is more powerful
and harder to price. It is tried only if S1-A gives a clear answer.

**Design rule.** The operator stays local and primitive. If one
instruction runs a whole optimization ("optimize my daughter"), the
improvement comes from us, not from the creature. Where to apply a change,
and which change, is decided by the creature's code and inherited with it.

### 9.2 Ancestor

- A hand-written variant of `0080aaa` for the 64-entry map:
  - `movii` in the copy loop becomes `movix`;
  - `dx` is 0 during the copy, so the first copies are faithful.

  `0080aaa` sets `dx = 4` early (`movDC`), so the variant must clear `dx`
  before the copy loop, and the change in size is accepted. The variant
  must breed true, which is checked with L1.
- The sham-64 configuration uses the same genome. In the sham, `movix`
  is `movii`.

### 9.3 Measures

- **Retention.** The share of the population whose copy loop still uses
  `movix`, over time. Is the operator lost to drift?
- **Use.** The share of copies with a non-zero `dx`, sampled through
  observer or soup snapshots.
- **Evolvability.** In evolving-mode assays (X5), lineages from treat-64
  against sham-64. In fixed-mode assays, the share of parent-to-child
  steps that win against the parent, per configuration.
- **Classification.** The class counts from X7, per configuration.

**Exit criterion.** A pre-registered comparison of treat-64 and sham-64 on
retention and evolvability, with the result recorded.

---

## 10. S1a: a neural network as the operator

**Question.** Can a small network inside the genome, used as the
variation operator, evolve into something better than the plain XOR
operator, and can we state exactly what it learned?

### 10.1 Placement and encoding

- **Weights are soup cells in the creature's own genome.** Consequences:
  - weights compete with code for memory: a larger network means a larger
    genome, slower copying, and an earlier place in the reaper's reach;
  - background mutation hits weights exactly as it hits code;
  - the creature copies its weights with everything else, so the network
    is heritable by construction.
- **Not an external organ.** Weights held outside the soup by the
  simulator would be free capacity that never has to be copied. That
  breaks Tierra's rule that the organism is what is in the soup.
- **The weight region** is located by a template, like any other address.
  It lies after the creature's end template, so it is never executed in
  normal flow.
- **Encoding.** A cell value `v` (6 bits in the 64-entry map) is read as
  the signed weight `w = ((v - z) mod 64) - 32`. The offset `z` is chosen
  so that weight 0 corresponds to an opcode that is **not** `nop0` or
  `nop1`. A region of zero weights must not look like a template, or
  template searches would find it. Mutation can still create
  template-like runs. That is accepted as physics.

### 10.2 Architecture (default)

- **Input:** 4 values, the opcodes at `[bx-2]`, `[bx-1]`, `[bx]` and
  `[bx+1]`, each mapped to signed `-32..31`.
- **Hidden layer:** `H = 4` units, `h = clamp((W1 · x + b1) >> s1, -32, 31)`.
- **Output:** one unit, `o = (W2 · h + b2) >> s2`.
- **Effect:** if `|o| < T`, the copy is faithful (`[ax] = [bx]`); otherwise
  `[ax] = [bx] XOR (o & mask)`. With all-zero weights the network is the
  identity, so a faithful ancestor is simply a zero region.
- **Size:** `W1` 16 + `b1` 4 + `W2` 4 + `b2` 1 = **25 cells**.
- **Arithmetic:** integers only, in `int32` with saturation. The shifts
  `s1`, `s2` and the threshold `T` are constants of the experiment. There
  is no floating point. G0 and G7 must hold across hosts and compilers, and
  floating-point contraction and compiler flags change results.

### 10.3 Instruction

| Name | Effect | Cost | Sham |
| --- | --- | --- | --- |
| `nnx` | locate the weight region by the template that follows, evaluate the network on the cells around `[bx]`, and write `[ax]` as defined above. Counts toward `mov_daught` | 1 + one unit per multiply-accumulate (24 here) + one per weight read | same cost and draws, but writes `[ax] = [bx]` |

### 10.4 Self-reference

The copy loop that uses `nnx` also copies the weight region. The network
therefore transforms the weights of the daughter's network. The operator
acts on itself, which is the meta-level that the Darwin Godel Machine has
and plain Tierra lacks.

### 10.5 Ancestor and analysis

- **Ancestor:** the S1 ancestor with `movix` replaced by `nnx` plus a
  template, and a 25-cell zero region after the end template. It must
  breed true (L1).
- **Exhaustive analysis.** With 4 inputs of 6 bits, the input space is
  2^24 (about 16.8 million) points, which is feasible offline. Every
  evolved network is stated exactly as a function from input to XOR mask.
  It can then be compared with S1's XOR operator and classified: identity,
  constant mask, or context-dependent.

### 10.6 Measures and risk

- **Measures:** as in S1, against sham-64 and against S1-A. In addition:
  the size of the weight region over time, and the type of each evolved
  operator from the exhaustive analysis.
- **Risk: second-order selection is weak.** Selection rewards good
  daughters directly, but rewards a good operator only through its
  lineage, so progress can be slow. Nothing guarantees that a whole network
  self-adapts the way a single mutation rate does. The sham control and the
  assays decide.

### 10.7 S1a′: a tiny transformer as the operator

> **Body variant.** `docs/body-sketch.md`, section 18.1 (BX4), puts the
> same transformer in an executable body instead of the genome. There the
> genome stays near 100 cells, the weights cost maintenance instead of
> copying, and a fresh body is already a faithful zero model. Sections
> 10.7-10.12 below describe the genome-resident version, which BX4 uses as
> a comparison.

**Question.** Does attention, as an inductive bias, make a better
variation operator than the S1a MLP, at a comparable cost in memory and
CPU time?

**Why a transformer, and why not a language model.**

- **Scale.** A language model does not fit. The smallest common
  open models are still far larger than the whole soup:

  | | parameters or cells |
  | ---: | ---: |
  | ancestor `0080aaa` | 80 |
  | whole `si0` soup | 60,000 |
  | `stories260K`, the smallest model in `llama2.c` | about 260,000 |
  | the smallest TinyStories models | about 1,000,000 |

- **Pretraining.** Pretrained weights would also import human knowledge
  into the genome, so the improvement would come from us (section 9.1,
  design rule).
- **What remains is the algorithm.** It is small: transformer inference in
  C fits in a few hundred lines (`llama2.c`, `run.c`). S1a′ uses it as a
  **sequence model over opcodes**, trained only by evolution, and later
  (optionally) by S1b plasticity.
- **Templates are attention.** A template search finds a complementary
  pattern nearby and uses what is next to it. That is content-based
  attention. It has the same shape as the **induction heads** found in
  trained transformers: find an earlier occurrence, copy what follows it.
  A creature with attention gets a mechanism of the same kind as the
  physics of its world.

### 10.8 Placement, encoding, context

- **Placement and protection** as in S1a (10.1). The weights are soup
  cells after the end template, located by a template, copied with the
  genome, and hit by the same mutations.
- **Encoding.** By default the same signed 6-bit encoding as S1a, so the
  two are comparable. A ternary variant decodes each cell to {−1, 0, +1}
  through a fixed 64-entry table, in the spirit of BitNet b1.58. It is more
  robust to bit flips, but uses less of each cell (SI-Q12).
- **Vocabulary:** `V = InstNum` = 64 tokens (the 64-entry map of X2).
- **Context:** 8 tokens, the mother's cells `[bx-3]` .. `[bx+4]`. The
  query position is `[bx]`, the cell being copied.

### 10.9 Architecture (default)

One layer, model width `d = 4`. Integers only, `int32` with saturation,
fixed shifts after every product.

| Part | Shape | Weights |
| --- | --- | ---: |
| token embedding, tied with the output layer | 64 × 4 | 256 |
| positional embedding | 8 × 4 | 32 |
| `Wq`, `Wk`, `Wv`, `Wo` | 4 × (4 × 4) | 64 |
| MLP, 4 → 16 → 4, with biases | 64 + 16 + 64 + 4 | 148 |
| **total** | | **500** |

- **Attention: hard attention by default.** The query at `[bx]` attends to
  the single context position with the highest integer score `q · k`. Ties
  go to the position nearest `[bx]`, then to the lower address. This is
  exact, cheap, and closest to a template search. A softmax variant uses a
  fixed lookup table for `2^(x >> s)` and integer normalization (SI-Q10).
- **Output and sampling.** The output vector is multiplied with the tied
  embedding to give 64 integer logits. Then:
  - `α · onehot([bx])` is added, an **identity path**;
  - integer noise `n_i` from the experiment stream (X4) is added, scaled by
    a constant `τ`;
  - the result is `argmax_i(logit_i + α·[i = [bx]] + n_i)`. This is
    Gumbel-max sampling done in integers, and it is deterministic given the
    stream.
- **Zero weights are faithful.** With `α > max |n_i|`, a genome whose
  weights are all zero always writes `[bx]`. So a faithful ancestor is
  just a zero region. Weight 0 must decode from an opcode that is not
  `nop0` or `nop1` (10.1).
- **Cheaper output, as a variant.** The output layer can be replaced by a
  4 → 6 projection whose result is an XOR mask on `[bx]`, exactly as in
  S1a. This saves most of the output layer's 256 MACs, but loses the
  "write what the model expects" reading.

### 10.10 Instruction and cost

| Name | Effect | Cost | Sham |
| --- | --- | --- | --- |
| `tfx` | locate the weight region by the template that follows, run the model on the context around `[bx]`, and write the result to `[ax]`. Counts toward `mov_daught` and follows the protection rules of `movii` | 1 + one unit per MAC + one per weight read | same cost and the same stream draws, but writes `[ax] = [bx]` |

- **Cost per call**, without a cache, is about:

  | Step | MACs |
  | --- | ---: |
  | `K`, `V` for 8 positions | 256 |
  | `Q` for one position | 16 |
  | scores | 32 |
  | `Wo` | 16 |
  | MLP | 128 |
  | output logits | 256 |
  | **total** | **about 700** |

  With the XOR-mask variant the total is about 450.
- **No cache.** A sliding key/value cache would save work. It would also
  add hidden per-cell state, which must then go into every checkpoint
  (X8). The default is a stateless instruction.
- **The cost is the central problem.** Calling `tfx` for every cell of a
  580-cell genome would cost about 400,000 work units per daughter. The
  ancestor `0080aaa` needs 827. A creature like that cannot compete.
- **The usage rate is heritable.** The copy loop uses `movii` for most
  cells and calls `tfx` only where its code decides. How often to consult
  the model is then code, inherited and evolving, like the `dx` rule in
  S1. The ancestor calls `tfx` once every 16 cells, using a counter on the
  stack (SI-Q11).

### 10.11 Ancestor and analysis

- **Ancestor:**
  - the S1 copy loop, with a call to `tfx` every 16th cell;
  - a 500-cell zero weight region after the end template;
  - a genome of about 600 cells, because of the size of the weight region.

  It must breed true (L1). The soup may need to grow (`SoupSize`) so that a
  useful number of such creatures fits. This is recorded in `exp.toml`.
- **Self-reference.** As in 10.4, the copy loop also copies the weight
  region, so the model writes the weights of its daughter's model. Here the
  meta-level is sharper than in S1a: the model predicts code, and its own
  weights are code-like cells in the same stream.
- **Analysis.**
  - **Exhaustive evaluation is out of reach:** 8 tokens of 6 bits are 2^48
    inputs.
  - **Instead, use the methods of mechanistic interpretability, applied to
    an exact integer model:**
    - the attention pattern over every context window that actually occurs
      in the run (which position wins at each step);
    - ablation of single weights and of whole parts (attention, MLP,
      identity path);
    - a test for induction-like behaviour: does attention go to a position
      whose neighbour matches the query's neighbour?
  - Each evolved model is classified: identity, constant bias, positional
    rule, or content-dependent rule.

### 10.12 Measures and risks

- **Comparisons:** S1a′ against S1a (MLP), S1-A (XOR) and sham-64, in
  evolving-mode assays, with the same budgets.
- **Additional measures:**
  - the evolved `tfx` usage rate;
  - the weight-region size over time;
  - the share of models with content-dependent attention.
- **Risk: size.** A genome 7 times larger than the ancestor replicates
  more slowly. The operator must pay for itself through its lineage, and
  second-order selection is weak (10.6).
- **Risk: collapse.** Mutation can wipe out the region. If the region is
  lost or truncated, selection decides whether the lineage still pays for
  copying it.
- **Order.** S1a′ runs only after S1a has a result, so that the
  comparison with the MLP is meaningful.

---

## 11. S1c: self-assessment with internal senses

**Question.** If a creature can judge its own changes and act on that
judgement, does evolution make the judgement accurate?

### 11.1 Instructions

Proposed additions to the 64-entry map:

| Name | Effect | Cost |
| --- | --- | --- |
| `sense` | `dx = reading k`, where `k = cx & 7` (table below) | 1 |
| `movid` | `[ax] = dx & mask`: write a register value into the soup, under the normal protection rules. For self-modification: `MemModeMine = 0` permits it | 1 |
| `ifneg` | execute the next instruction only if `cx < 0` | 1 |

Each of them has a sham: `sense` writes 0, `movid` writes nothing,
`ifneg` always skips.

**Internal senses.** These are deterministic, simulated readings of the
cell's own state, and part of the checkpoint (X8):

| `k` | Reading |
| --- | --- |
| 0 | work units since the cell's last successful `divide`, or since birth |
| 1 | number of successful `divide` calls |
| 2 | number of failed `mal` calls |
| 3 | error count (`d.flags`, which drives the reaper) |
| 4 | rank in the reaper queue, counted from the bottom |
| 5 | age in work units |
| 6, 7 | reserved |

They depend on nothing outside the cell. They are simulated quantities,
never host data.

### 11.2 The Darwin Godel Machine inside one cell

The ancestor implements this protocol in its own code. It is not built
into the simulator.

1. Pick a position `p` in its own genome, with `rndD`.
2. Save the old value `[p]` on the stack: an archive of size one.
3. Write a new value at `p` with `movid`.
4. Run one reproduction cycle.
5. Read `sense 0`, the work units this cycle took, and compare it with the
   previous cycle (`subCAB`, `ifneg`).
6. Keep the change, or restore the old value.

- **Cost.** One cell on the stack, plus a few instructions per cycle. The
  backup is cheap because it stores a single cell. A whole-genome backup
  is not needed.
- **Inheritance.** Kept changes are inherited, because the daughter copies
  the modified genome. This is Lamarckian by default.
- **Bookkeeping.** A cell's genotype label is its birth genotype. A daughter
  gets its genotype from its content at `divide`, as Tierra already does,
  so self-modified genomes appear as new genotypes in their daughters.

### 11.3 Measures

- **Accuracy.** Every decision goes to the decision log (X6). For a sample
  of kept and reverted changes, a fixed-mode assay compares the
  unmodified genotype with the modified one. Accuracy is the agreement
  between keep or revert and assay win or loss, as a correlation per
  lineage and over time.
- **Self-deception.** Selection rewards reproduction, not accuracy, so a
  biased judge can evolve. The bias limits itself only partly: a broken
  judge keeps bad changes, and its lineage loses. A judge that is wrong in
  ways that do not cost reproduction can persist. The accuracy measure is
  what detects it.
- **Comparison.** S1c against sham-64 and against S1-A, in evolving-mode
  assays.

### 11.4 What the creature never sees

Assay results, classifications and other observer outputs stay outside the
run.

---

## 12. S1b: plasticity

**Question.** If the S1a network can change during a lifetime, guided by
a learning signal that evolves, does plasticity beat a network that only
evolves?

### 12.1 Instruction

| Name | Effect | Cost |
| --- | --- | --- |
| `nnl` | apply a local three-factor update to the weight region located by the template that follows: `Δw = sign(m) · ((pre · post) >> s3)`, saturated, where `m = dx` is the modulatory signal and `pre` / `post` are the activations of the last `nnx` evaluation | 1 + one per weight updated |

Its sham has the same cost, and changes no weight.

### 12.2 How it works

- **The learning signal.** The creature computes `m` in its own code,
  normally from the S1c senses. How it computes `m` is inherited and
  evolves, so selection grades the grader. In the Darwin Godel Machine the
  evaluator is fixed. Here it evolves.
- **Lamarck by default.** Updates write into the genome, and daughters copy
  the genome. To pass on only the original weights, a lineage must evolve
  a protected copy and the code to restore it, which costs memory.
  Lamarckian or Baldwinian inheritance is then an evolved outcome, not a
  setting.
- **Inputs.** The S1c senses. Without them, the learning signal would have
  nothing to read.

### 12.3 Measures

- which inheritance mode lineages settle on;
- plasticity against S1a and against sham-64 in evolving-mode assays;
- stability: the share of lineages whose network collapses, per the
  thesis warning in section 6.6.

---

## 13. S2: an archive of stepping stones

**Question.** Does keeping old genotypes available raise long-run
improvement and diversity, as the Darwin Godel Machine archive does for
agents?

Tierra loses extinct genotypes, except for what the genebank saved. Two
forms of archive:

- **Reinoculation, single soup.**
  - Every `R` work units (default 50 M), one genotype is taken from the
    run's own genebank and inserted as one cell. It is placed by the
    experiment stream (X4), and the reaper makes room as usual.
  - **Choice:** uniform over saved genotypes by default. A weighted variant
    follows the Darwin Godel Machine: weight by past success (maximum
    population share), divided by one plus the number of saved children.
  - Both are deterministic functions of the run seed and the genebank
    content, so GS0 holds.
- **Islands, Phase 7a.** Several soups with rare migration keep diverse
  populations apart. This needs Phase 7 and gate G7.

**Measures:**

- the number of live genotypes and size classes;
- Shannon diversity;
- new behaviour classes per unit time (X7);
- how many reinoculated genotypes found lineages;
- long-run assay trajectories, against the same configuration without an
  archive.

---

## 14. Later: a network for behaviour

A network that drives behaviour needs inputs from outside the genome.
Behaviour here means decisions such as where to allocate, when to divide,
or whether to run another creature's code. Without such inputs the network
is an expensive function of constants, and selection removes it.

Senses come in two steps:

1. **Internal senses** (S1c) come first. They read only the creature's own
   state.
2. **Senses for the environment** come after a separate decision.
   Candidates:
   - the per-soup state published at each Phase 7 epoch boundary (soup
     fullness, cell count, average size);
   - a local signalling organ;
   - the existing `get` / `puticc` communication of instruction set `gb1`.

---

## 15. Order, dependencies, milestones

| Step | Needs | Exit criterion |
| --- | --- | --- |
| M0 tools: X1, X5, X6, X7 L0-L2 | reference build | tools run on `runs/2026-11-29-gb1`; usage documented in `exp/README.md` |
| M1 S0 | M0 | `exp/S0-*/README.md` with baseline numbers |
| M2 infrastructure: X2, X3, X4, X8, and the S1-A instructions with their shams (SI-Q1) | C23 core (plan Phase 3), after the first release (D12) | GS0, GS1, GSR pass; sham-64 runs |
| M3 S1 | M2 | pre-registered treat-64 vs sham-64 result |
| M4 S1a | M3 | result, plus the exhaustive analysis of evolved operators |
| M4a S1a′ | M4 | result against S1a, S1-A and sham-64, plus the interpretability analysis (10.11) |
| M5 S1c | M2 (needs `rndD`) | accuracy result |
| M6 S1b | M4, M5 | result on inheritance mode and on plasticity vs S1a |
| M7 S2 reinoculation | M2 | result against no archive |
| M8 S2 islands | plan Phase 7, G7 | result |
| M9 X7 L3 | neuro-simbolic integer IR (section 5.3) | block canonicalization on S0 genotypes |
| M10 X7 L4 | Lean model of instruction set 0 | proof that `0080aaa` replicates |

M9 and M10 run in parallel with everything else and feed the classifier
when they are ready.

---

## 16. Risks

- **Weak effects at affordable budgets.** Second-order selection (S1, S1a)
  may need far more work units than H1 can run. Measure the throughput
  first, and move long runs to H2.
- **Encoding confounds.** The move from 32 to 64 entries changes the
  mutation landscape. This is covered by sham-64, but only if the fill
  (SI-Q3) stays fixed for every experiment.
- **Mispriced instructions.** An instruction that is too cheap is
  exploited, and one that is too expensive is never used. Pricing is part
  of the pre-registration. A sensitivity run at half and at double cost is
  recommended.
- **Hidden channels.** Any new state that a creature can read and that is
  not simulated (time, host load, observer data) breaks determinism, or
  turns the observer into fitness. Review every new reading against
  section 2.
- **Template interference** from weight regions (section 10.1).
- **Assay artifacts.** Fixed-mode assays ignore frequency dependence unless
  ratios vary (X5). Parasites need a host in any assay.
- **Perturbation by logging.** Decision logs must not change the run. Check
  this with a run with logging and a run without.
- **Overclaiming.** "Improvement" means an assay win under the stated
  protocol, and nothing more.

---

## 17. Open questions

Each question has a proposed default. The user decides.

| ID | Question | Proposed default |
| --- | --- | --- |
| SI-Q1 | How strong the S1 operator may be | S1-A (`movix`, `rndD`); S1-B only after S1-A. **Decided 2026-12-08:** S1-A; `movix`, `rndD` and their shams are built in M2, and M3 adds only the ancestor and the pre-registered experiment |
| SI-Q2 | Assay protocol: soup size, budget, seeds, ratios, census source, decision threshold | 60,000 cells, 50 M work units, 20 seeds, ratios 1:1/1:9/9:1, sign test at 0.05 pre-registered per experiment, census from the birth and death log until the observer exists. **Decided 2026-12-07:** this default, with the census from the observer every 1 M instructions |
| SI-Q3 | Layout of the 64-entry map: which slots hold new instructions, and what fills the rest | 00-1f set 0; new instructions from 20 upward; the remaining slots filled with a fixed, documented set of set 0 duplicates in the style of `gb8`. **Decided 2026-12-08:** 00-1f set 0; 20-27 duplicates of set 0 slots 02-09 (`not0 shl zero ifz subCAB subAAC incA incB`); 28-3f duplicates of set 0 slots 08-1f (`incA` .. `divide`), as in `gb8`. No `nop` duplicates, so templates stay two values. An experiment puts its instructions at 20 upward, in place of the duplicates there (S1-A: 20 `movix`, 21 `rndD`) |
| SI-Q4 | What the S1b learning signal may read | only the S1c internal senses |
| SI-Q5 | Which internal senses exist, and what each costs | readings 0-5 of section 11.1, at cost 1 each |
| SI-Q6 | Whether a creature may ever see an observer result | no |
| SI-Q7 | Network size and constants (S1a) | `H = 4`, 4 inputs, `s1`, `s2` and `T` chosen so that random small weights change at most a few percent of copies; recorded in `exp.toml`. **Decided 2026-12-12:** calibrated offline, `docs/s1a-sketch.md` (SA3) |
| SI-Q8 | Which neuro-simbolic parts get relicensed, and when | none until X7 L3 needs them; then `experiment/c` `egraph.c` and `rewrite.c` (with cJSON, MIT) as a tool in this repository |
| SI-Q9 | Where experiment code lives in the C23 tree | a separate translation unit per mechanism, compiled in always, inactive unless the opcode map names it, so GS1 can be checked |
| SI-Q10 | Attention form in S1a′ | hard attention; the lookup-table softmax only as a later variant |
| SI-Q11 | How often the S1a′ ancestor calls `tfx` | once every 16 cells; the rate is heritable code |
| SI-Q12 | Weight encoding in S1a′ | the signed 6-bit encoding of S1a; ternary as a variant |

---

## 18. Glossary

| Term | Meaning |
| --- | --- |
| soup | the ring of instruction cells that is Tierra's memory |
| cell, creature | a self-replicating program that owns a block of the soup |
| genotype | a distinct genome, named by size plus three letters |
| template | a run of `nop0`/`nop1` used for addressing by complement |
| slicer | the round-robin scheduler that gives cells CPU time |
| reaper | the queue that decides which cells die when memory is needed |
| `mov_daught` | the number of daughter cells filled by copy instructions; `divide` needs at least 70 % |
| work unit | the cost unit of X3; equal to one instruction for existing sets |
| assay | a head-to-head run of two genotypes in a fresh soup (X5) |
| sham | an instruction with the same cost, encoding and draws as a new one, but no function (X2) |
| base-32, sham-64, treat-64 | the three configurations of an experiment that adds instructions (X2) |
| evolvability | how readily a lineage produces beneficial variation |
| Lamarckian / Baldwinian | inheritance of acquired changes / learning that guides evolution without being inherited |
| neuromodulation | a signal that changes how a network behaves or learns |
| hard attention | attention that selects the single highest-scoring position instead of a weighted average |
| induction head | an attention circuit that finds an earlier occurrence of the current pattern and copies what followed it |
| identity path | the term `α · onehot([bx])` in S1a′, which makes a zero-weight model a faithful copier |
| G0, G1, GR, G7 | gates of the modernization plan (section 4.3) |
| GS0, GS1, GSR | gates of this work (X8) |

---

## 19. References

- Thomas S. Ray, *An approach to the synthesis of life*, Artificial Life II
  (1991). The Tierra system.
- Thomas S. Ray, Tierra V6.02 documentation (`Tierra.doc` in this
  repository) and source (`v6.02-original` branch).
- Jurgen Schmidhuber, *Godel Machines: Self-Referential Universal Problem
  Solvers Making Provably Optimal Self-Improvements* (2003).
- Jenny Zhang, Shengran Hu, Cong Lu, Robert Lange, Jeff Clune, *Darwin
  Godel Machine: Open-Ended Evolution of Self-Improving Agents* (2025).
- Richard E. Lenski et al., the long-term evolution experiment with
  *E. coli* and its competition assays of relative fitness.
- Geoffrey E. Hinton, Steven J. Nowlan, *How learning can guide
  evolution*, Complex Systems 1 (1987). The Baldwin effect in simulation.
- Esther Lo, *Neuromodulation in Artificial Systems*, M.S. thesis,
  University of Oklahoma (2012), committee chair Thomas S. Ray.
- Larry Yaeger, *Polyworld* (1994). Creatures with evolved neural network
  brains; there, the brain is built from the genome, not stored in the
  same memory as the code.
- Self-adaptation of mutation rates in evolution strategies (Rechenberg,
  Schwefel).
- Andrej Karpathy, `llama2.c` (2023): transformer inference in one C file,
  with models from 260K parameters.
- Ronen Eldan, Yuanzhi Li, *TinyStories: How Small Can Language Models Be
  and Still Speak Coherent English?* (2023).
- Shuming Ma et al., *The Era of 1-bit LLMs: All Large Language Models are
  in 1.58 Bits* (2024). BitNet b1.58, ternary weights.
- Catherine Olsson et al., *In-context Learning and Induction Heads*
  (2022).
- Bernardino Romera-Paredes et al., *Mathematical discoveries from program
  search with large language models* (FunSearch, 2023), and DeepMind's
  AlphaEvolve (2025): language models used as the variation operator of an
  evolutionary search, from outside. S1a′ puts a tiny model inside the
  creature instead.
- `workspace/research/neuro-simbolic`: `README.md`, `CLAUDE.md`,
  `internal/egraph`, `internal/verify/antihack.go`, `internal/ir/types.go`,
  `experiment/c`.
- In this repository: `docs/modernization-plan.md`, `docs/semantics.md`,
  `ref/cases.tsv`, `tierra/tierra.h`, `tierra/instruct.c`,
  `tierra/queues.c`, `tierra/genebank.h`, `tierra/si0`,
  `tierra/gb0/opcode.map`, `tierra/gb0/0080aaa.tie`.
