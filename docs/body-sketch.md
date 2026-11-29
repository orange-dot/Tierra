# Executable bodies in Tierra: standalone design sketch

Status: **design sketch, 2026-11-29.** Nothing in this document is
implemented. Decisions marked **Decided** were made by the user on
2026-11-29. Everything else is a proposal with a default.

This document is self-contained. An agent that elaborates or implements it
needs nothing else to understand the goal, the system, the constraints or
the next step. **Two agents on two systems work on it in parallel.** The
rules for that are in [section 3](#3-two-agents-two-systems).

## Contents

1. [Goal](#1-goal)
2. [Decisions](#2-decisions)
3. [Two agents, two systems](#3-two-agents-two-systems)
4. [Rules for the agent](#4-rules-for-the-agent)
5. [Tierra in brief](#5-tierra-in-brief)
6. [This fork: state, build, gates](#6-this-fork-state-build-gates)
7. [The body model](#7-the-body-model)
8. [Body instructions](#8-body-instructions)
9. [Execution in a body](#9-execution-in-a-body)
10. [Costs: building, maintenance, the pool](#10-costs-building-maintenance-the-pool)
11. [Starvation](#11-starvation)
12. [Development: own writes, `grow`, provisioning](#12-development-own-writes-grow-provisioning)
13. [Quasi-sexual reproduction: several mothers](#13-quasi-sexual-reproduction-several-mothers)
14. [Somatic mutation](#14-somatic-mutation)
15. [Identity, lineage, bookkeeping](#15-identity-lineage-bookkeeping)
16. [Determinism and checkpoints](#16-determinism-and-checkpoints)
17. [Observation and measures](#17-observation-and-measures)
18. [Experiments](#18-experiments)
19. [Order and milestones](#19-order-and-milestones)
20. [Risks](#20-risks)
21. [Open questions](#21-open-questions)
22. [Later: disk](#22-later-disk)
23. [Glossary](#23-glossary)
24. [References](#24-references)
25. [Work log](#25-work-log)

---

## 1. Goal

In Tierra (Thomas S. Ray, V6.02), a creature is only its genome: one block
of the soup that the creature copies into its daughter. Everything the
creature has must be copied on every replication. Large internal structures
(a neural network, a memory, machinery) therefore make replication slow,
and they cannot be learned during a lifetime without also being inherited.

Biology separates two things:

- the **germline** (the genome, inherited);
- the **soma** (the body, built during development, used during life, lost
  at death).

This document gives every creature a **body**: a second memory, outside the
soup, that is

- **executable**: code can run in the body;
- **persistent for the lifetime**: it lives while the creature lives and is
  freed at death;
- **not copied by replication**: a daughter starts with an empty body
  unless it is provisioned;
- **built** by the creature's own code, by a seeded `grow`, and by donations
  from one or more mothers;
- **paid for**: building, maintenance and a limited pool make it a second
  resource next to soup space.

**What would count as a result:**

- evolution discovers bodies at all;
- bodies change what evolves, compared with a control that has the same
  instruction encoding but no working body;
- division of labour between genome and body emerges, for example the
  genome as a stored recipe and the body as executing machinery, the way
  DNA and the ribosome divide the work;
- provisioning and several-mother reproduction are used, and what that does
  to lineages.

Negative results count, if the measurement behind them holds.

**Out of scope for the first version:** disk (section 22), changes to the
existing instruction sets, existing reference cases or the modernization
plan.

---

## 2. Decisions

| ID | Decision | Date |
| --- | --- | --- |
| BD-1 | The body is **executable**. | 2026-11-29 |
| BD-2 | First version uses **CPU and RAM only**. Disk is an option for later (section 22). | 2026-11-29 |
| BD-3 | **Visibility as in the soup**: other creatures may read and execute a body, but only its owner may write it (the analogue of `MemModeProt = 2`). | 2026-11-29 |
| BD-4 | **Separate instructions** address the body. It is not mapped into the soup's address range. | 2026-11-29 |
| BD-5 | **All three costs**: a building cost per written cell, a maintenance cost per slice in proportion to body size, and a limited pool. | 2026-11-29 |
| BD-6 | **Somatic mutation** has its own parameter (`GenPerSomMut`). By default it has the same per-cell rate as the soup, and 0 is the control. | 2026-11-29 |
| BD-7 | Development in the first version: the creature's **own writes**, **`grow` from a seed**, **maternal provisioning**, and **quasi-sexual reproduction with two or more mothers**, which is to be designed (section 13). | 2026-11-29 |
| BD-8 | **A full pool means starvation**: existing bodies shrink in proportion to their size until the request fits. Nobody is killed by the pool. | 2026-11-29 |
| BD-9 | **The pool is 16 MiB** in the first version (16,777,216 cells) on H1. It is a parameter. | 2026-11-29 |
| BD-10 | **Coordination: local commits only.** This file is committed in the local repository and not pushed. The user carries it between systems. | 2026-11-29 |
| BD-11 | **At most 3 donors** per open embryo, so at most 4 mothers. The first writers fix the donor list; further writers get the error flag. | 2026-11-29 |
| BD-12 | **Donor writes count toward `mov_daught`**, so several mothers can jointly complete a daughter. | 2026-11-29 |
| BD-13 | **A closed embryo receives body only from its mother.** `eopen` opens both the genome and the pending body to donors. | 2026-11-29 |
| BD-14 | **Maintenance: 1 work unit per 256 body cells per slice.** | 2026-11-29 |
| BD-15 | **`BodyChunk` = 256 cells, `BodyMaxLen` = 1,048,576 cells.** | 2026-11-29 |
| BD-16 | **Starvation shrinks pending bodies too**, after living bodies, in cell id order. | 2026-11-29 |
| BD-17 | **A phenotype snapshot is recorded at every slice** of every cell, plus birth and death (section 15). | 2026-11-29 |
| BD-18 | **`BodyFill` is the opcode of `ifz`.** | 2026-11-29 |
| BD-19 | **Simulator-imposed crossover at `divide` stays on** in body experiments, as in `si0`. | 2026-11-29 |
| BD-20 | **BX4 includes the key/value cache** (`tfxc`, section 18.1.5). | 2026-11-29 |
| BD-21 | **BX4 includes lifetime learning** (`tfl`, and the `sense` instruction it needs, section 18.1.8). | 2026-11-29 |
| BD-22 | **Learning step and cadence.** The shifts `s_l` are chosen so that one `tfl` update changes a weight by at most ±1, and the ancestor calls `tfl` after every successful `divide`. | 2026-11-29 |

---

## 3. Two agents, two systems

- **This file is the single source of truth.** Notes made elsewhere do not
  count until they are in this file.
- **Only the user decides.**
  - An agent proposes, by adding an open question (section 21) or a work
    log entry (section 25).
  - A decision enters section 2 only when the user has made it, and it
    carries the date.
- **No number clashes.** Each agent appends new IDs with a host suffix:
  - `BD-Q12-H1` or `BD-Q12-B` for open questions;
  - `BX5-H1` for new experiments.

  `H1` is the reference host. The other agent picks a short host tag and
  records it in its first work log entry. Existing IDs are never renumbered.
- **Sections change only by addition or by explicit replacement.** A
  replaced paragraph keeps a one-line note, `Replaced <date>, <host>:
  <reason>`, so the user can merge two copies.
- **Results are never merged across hosts.** Determinism holds per host,
  and bit-identity between hosts is not required. Each result names its
  host.
- **Code written on one system** is described in the work log by its
  commit hash and branch, so the user can bring it across.

---

## 4. Rules for the agent

- **Repository:** `workspace/research/Tierra` in the lab at
  `/data/work-base` on H1 (`~/work-base` is a symlink). On another system,
  the location is whatever the user set up. Branch `fedora-build`.
- **Never break the existing evolution.** Every existing reference case must
  stay identical (gate G1, section 6). Body code lives in new opcode maps,
  new soup files and new translation units. It must not change any existing
  instruction set or file.
- **Determinism.** Every new mechanism is deterministic:
  - no wall-clock time;
  - no host measurements;
  - no thread timing;
  - no uninitialized memory;
  - no pointer values in state. Bodies are addressed by offsets and indices
    (section 16).
- **Randomness** comes only from the experiment stream (section 16), never
  from the simulator RNG.
- **Evidence:**
  - one run = one binary = one manifest;
  - claims name runs;
  - numbers are copied from artifacts;
  - null results are recorded.
- **Pre-registration:** the metric, seeds, budget and comparison are written
  before an experiment runs.
- **Long runs:** wrap them in
  `systemd-inhibit --what=sleep:idle --why="<id>" <command>` from the start.
- **Writing:** technical documents and comments in English, plain and
  factual.
- **Commits:**
  - short, imperative, capitalized subjects;
  - no `Co-Authored-By:` trailers and no tool footers;
  - commit only what the task needs, and **do not push** (BD-10).
- **Do not touch:**
  - `private/`;
  - `ref/`;
  - existing `si*` files, `gb*/` directories and opcode maps;
  - `docs/modernization-plan.md`.
- **Build caution:** in the gnu89 tree, do not run `make clean` in `tierra/`.
  It deletes tracked generated files.
- **Ask the user** before deciding anything in section 21.

---

## 5. Tierra in brief

### 5.1 Soup, cells, CPUs

- **The soup** is a ring of `SoupSize` instruction cells (`si0`: 60,000).
  A cell is an opcode, `typedef unsigned char Inst` (`tierra/tierra.h`). Only
  the low `InstBitNum` bits matter: 5 for a 32-instruction set, 6 for a 64.
- **A creature** (cell) owns a contiguous block, its genome.
- **Its CPU** (`Cpu` in `tierra/tierra.h`) has:
  - registers `re[]` (instruction set 0 names `ax`, `bx`, `cx`, `dx`);
  - the instruction pointer `ip`;
  - a stack of 10 entries;
  - flags, including the error flag `E`.
- **Registers** are 32-bit signed. Some results are reduced modulo a range
  (`DoMods` in `tierra/instruct.c`). Undefined behaviour in the C code is
  pinned by `docs/semantics.md`.

### 5.2 Templates

A template is a run of `nop0`/`nop1`. A jump or address instruction followed
by a template searches for the nearest **complementary** template, outward,
backward or forward. The search is limited to `SearchLimit` × the average
creature size (`si0`: 5). One inserted `nop` can redirect a jump.

### 5.3 Instruction set 0 (`gb0/opcode.map`, used by `si0`)

32 instructions, cost 1 each. Opcodes in hex.

| Op | Name | Effect |
| --- | --- | --- |
| 00, 01 | `nop0`, `nop1` | no operation; template bits |
| 02 | `not0` | flip the low bit of `cx` |
| 03 | `shl` | `cx <<= 1` |
| 04 | `zero` | `cx = 0` |
| 05 | `ifz` | execute the next instruction only if `cx == 0` |
| 06 | `subCAB` | `cx = ax - bx` |
| 07 | `subAAC` | `ax = ax - cx` |
| 08, 09 | `incA`, `incB` | increment |
| 0a, 0b | `decC`, `incC` | decrement, increment `cx` |
| 0c-0f | `pushA`..`pushD` | push |
| 10-13 | `popA`..`popD` | pop |
| 14, 15 | `jmpo`, `jmpb` | jump to a complementary template, outward or backward |
| 16, 17 | `call`, `ret` | call by template, return |
| 18 | `movDC` | `dx = cx` |
| 19 | `movBA` | `bx = ax` |
| 1a | `movii` | `[ax] = [bx]`, copy one cell |
| 1b-1d | `adro`, `adrb`, `adrf` | template address into `ax` |
| 1e | `mal` | allocate `cx` cells for a daughter; address in `ax` |
| 1f | `divide` | make the daughter independent |

Set 0 has no instruction that writes a register value into the soup. Other
sets in the repository (`gb1`-`gb3`) have `movid`/`movdi`, and `get`/`puticc`
for messages between cells.

### 5.4 Allocation, division, protection

- **`mal`.** `MalMode` places the block: 0 first fit, 1 better fit (`si0`),
  2 random, 3 near the mother, 4 near `bx`, 5 near the top of the stack,
  6 at a suggested address. If no space is found, the reaper frees memory.
- **`divide`.** It needs a daughter of at least `MinCellSize` (12) cells, at
  least 70 % filled by copy instructions (`MovPropThrDiv`, counted in
  `mov_daught`).
- **Protection.** Set per class of memory, with bits 1 = execute, 2 = write,
  4 = read. In `si0`:
  - free memory is unprotected (`MemModeFree = 0`);
  - a creature's own memory is fully open to it (`MemModeMine = 0`), so
    self-modification is allowed;
  - others' memory is write-protected (`MemModeProt = 2`), but readable and
    executable. This is what makes parasites possible.
- **The daughter block** is writable by its mother until `divide`.

### 5.5 Slicer and reaper

- **Slicer.** A round-robin scheduler gives each cell a slice of
  instructions (`si0`: `SliceSize` 25 with a random part; `tierra/slicers.c`,
  `tierra/queues.c`). `InstExe` counts executed instructions.
- **Reaper queue.** New cells enter at the bottom. A cell moves up past its
  neighbour when its error count is at least the neighbour's, and down when
  it is at most the neighbour's (`UpRprIf` / `DownReperIf`).
- **Reaping.** When soup memory is needed, the reaper kills from the top
  part of the queue (`ReapRndProp` = 0.3).
- **Laziness.** `LazyTol` limits life without reproduction.

### 5.6 Variation

Each operator is set as "one event per N generations", and 0 switches it off
(`if (GenPer...)` in `tierra/bookeep.c`). `si0` has:

- background mutation `GenPerBkgMut` = 32;
- flaws `GenPerFlaw` = 32;
- copy mutation `GenPerMovMut` = 0 (off);
- divide-time operators, 32 each: insertion, deletion, and crossover of
  instructions and segments (`GenPerCroIns`, `GenPerCroSeg`, ...).

**Crossover is already quasi-sexual.** At `divide`, the simulator may
recombine the daughter with a **mate** of similar size (`MateSizeEp`). The
simulator imposes it, and the creatures do not choose it.

`MutBitProp` (0.2) is the share of mutations that are bit flips.

### 5.7 Genebank, names, tools

- **Saving.** Genotypes are saved under `GenebankPath` when they reach
  `SavMinNum` (10) individuals and 2 % of the population or of memory.
- **Names** are the size plus three letters: `0080aaa`.
- **Index entries** (`struct indx_t`, `tierra/genebank.h`) record the
  parent's name and size (`pgen`, `psize`), a hash, and the origin
  instruction count.
- **`arg`:** `arg c 0080.gen 0080aaa.tie` assembles, and `arg x 0080.gen aaa`
  disassembles.

### 5.8 Soup files and the ancestor

- **`si*` files:** `Name = value` lines, then inoculations (`center`,
  `space N`, genotype names). `IMapFile` selects the opcode map from the
  genebank directory. `seed = 0` (time-based) is never allowed here.
- **The ancestor `0080aaa`** (80 cells, `tierra/gb0/0080aaa.tie`) works in
  this order:
  1. it finds its start and end by templates (`adrb`, `adrf`);
  2. it computes its size (`subCAB`);
  3. it allocates (`mal`);
  4. it calls a copy loop (`movii`, `decC`, `ifz`, `incA`, `incB`);
  5. it divides, and loops back.

  It costs 827 instructions for its first daughter. Early on it sets `dx = 4`
  (`movDC`).

---

## 6. This fork: state, build, gates

- **Repository:**
  - public fork `orange-dot/Tierra`, branch `fedora-build`;
  - the modernization plan in `docs/modernization-plan.md` has a goal of
    bit-identical C23. Its Phase 0 is complete, and Phase 1 (the scope cut)
    has started.
  - That plan excludes new simulation features. **This document is outside
    it**, and its simulator work builds on the C23 core after the plan's
    first release (plan decision D12).
- **Reference build:** `./build-fedora.sh` (gnu89, `-DSHADOW`, `-g`, no
  optimization, GCC 16).
- **Gates of the plan:**

  | Gate | Meaning |
  | --- | --- |
  | G0 | every case in `ref/cases.tsv` (17 cases) is identical on two runs |
  | G1 | `tools/compare-ref --all` is identical to the host reference |
  | GR | a resumed run is identical to an uninterrupted run (`tools/compare-resume`) |

- **Hosts:**
  - H1: i7-4600U, 2 cores / 4 threads, 8 GB, Fedora 44, GCC 16. The
    reference host.
  - H2: Core 7 240H, 32 GB, WSL2.

  References are per host.
- **Licensing:** Tierra is under Ray's license.
  - No profit, notices unaltered, changes documented and marked, author
    notified.
  - The whole fork, including new components, stays under that license.
  - Changes are recorded in `CHANGES.md`.
- **Related document on H1, optional context:**
  `docs/self-improvement-sketch.md` (committed locally, not pushed). It
  covers:
  - heritable variation operators;
  - neural and tiny-transformer operators in the genome;
  - self-assessment;
  - assays.

  Section 18 (BX4) connects to it. This document does not depend on it.

### 6.1 Shared mechanisms this document assumes

Both sketches use these mechanisms. They are defined here so that this file
stands alone.

- **64-entry opcode map.**
  - Slots 00-1f are instruction set 0, unchanged.
  - The body instructions take slots from 20 upward.
  - The remaining slots are filled with a fixed, documented set of set 0
    duplicates, in the style of `gb8`, which already fills a 64-entry set
    with duplicates.
- **Why 64 entries.** Adding even one instruction to set 0 makes
  `InstBitNum` 6, which changes the mutation landscape. A fixed 64-entry
  layout keeps treatment and control comparable.
- **Control (sham) configuration.** The same map and the same ancestor, with
  `BodyPoolSize = 0`. Every body instruction then fails with the error flag,
  at the same cost. The treatment effect is the treatment against this
  control.
- **Work units.**
  - Each instruction has a cost in work units. Existing instructions cost 1.
  - The slicer decrements the slice by the cost, and budgets and stop
    conditions count work units.
  - For all existing maps, work units equal instructions, so G1 is
    unaffected.
- **Experiment stream.** A separate deterministic RNG, seeded from the run
  seed and a fixed constant, with a documented generator (default
  SplitMix64). New mechanisms never draw from the simulator RNG
  (`tierra/trand.c`), so that they do not shift its sequence.
- **Competition assay.** Two genotypes in a fresh soup:
  - **mode:** fixed (all genetic operators off) or evolving;
  - **repetition:** N seeds, 20 by default;
  - **ratios:** 1:1, 1:9 and 9:1;
  - **reported:** the final share, win counts, and a sign test across seeds.

  It is the operational definition of "better". The observer runs it
  outside the run, and its results never feed back into a run.

---

## 7. The body model

- **Every living cell has a body**, possibly of length 0.
- **Logically, a body is a contiguous array of `len` cells**, offsets
  `0 .. len-1`. Each cell is an `Inst`, the same type as a soup cell, so a
  body can hold code or data.
- **Physically, bodies live in one pool** of `BodyPoolSize` cells (BD-9:
  16,777,216).
  - The pool is divided into **chunks** of `BodyChunk` cells (default 256,
    65,536 chunks).
  - A body is an ordered list of chunk indices. A deterministic allocator
    always takes the **lowest free chunk index**.
  - A body can therefore grow and shrink without moving.
- **New cells** are filled with `BodyFill`. The default is the opcode of
  `ifz`, which is not a template bit, so fresh space never looks like a
  template.
- **Limit:** `BodyMaxLen` per body (default 1,048,576 cells).
- **At death,** a body's chunks return to the free list, in index order.
- **The embryo body.** Between `mal` and `divide`, the daughter block in the
  soup is an **embryo**. It has a pending body that donors can fill (section
  12.3). At `divide` the pending body becomes the daughter's body. If the
  embryo is never divided, the pending body is freed when the mother dies
  or allocates a new embryo.

---

## 8. Body instructions

BD-4: separate instructions, in slots 20 and up of the 64-entry map.

### 8.1 Selection and visibility

- **Each CPU has a selected body `sel`.** By default it is its own cell's
  body. Reads and execution use `sel`.
- **Writes always go to the cell's own body,** except donations (12.3).
- **BD-3:** any cell may read or execute any body. Only the owner writes.

### 8.2 The set

| Name | Effect | Cost (work units) |
| --- | --- | --- |
| `bself` | `sel = own body` | 1 |
| `bsel` | `sel` = the body of the cell that owns soup address `ax` (or of the embryo there). Error if the address is free | 1 |
| `blen` | `cx = length of sel` | 1 |
| `bmal` | own body length `+= cx` (new cells = `BodyFill`). May trigger starvation (section 11) | 1 + 1 per new chunk |
| `bfree` | own body length `-= cx`, from the end | 1 |
| `brd` | `cx = sel[dx]`. Error if `dx` is out of range | 1 |
| `bwd` | own body `[dx] = cx & mask`: write a register value | 1 + `BodyBuildCost` |
| `bwi` | own body `[dx] = soup[bx]`: copy a soup cell into the body | 1 + `BodyBuildCost` |
| `biw` | `soup[ax] = sel[dx]`: copy a body cell into the soup, under the soup's protection rules. Counts toward `mov_daught` when the target is the cell's embryo | 1 |
| `bcall` | push the return point, then execute `sel` from offset `dx` | 1 |
| `bjmp` | execute `sel` from offset `dx`, no push | 1 |
| `grow` | own body `[dx .. dx+cx) =` the seeded generator from `bx` (12.2) | 1 + `BodyBuildCost` per cell |
| `bgive` | move the last `cx` cells of the own body to the pending body of the embryo at soup address `ax` (12.3) | 1 + `BodyGiveCost` per cell |
| `eopen` | open the own embryo for genome writes by other cells (section 13) | 1 |
| `eclose` | close it again | 1 |

- **Count:** 15 instructions. BX4 adds four more: `tfx`, `tfxc`, `tfl` and
  `sense` (section 18.1). All 19 fit in the 32 free slots.
- **Defaults:** `BodyBuildCost` = 1 and `BodyGiveCost` = 1.
- **`mask`** keeps the low `InstBitNum` bits.

### 8.3 Errors

- **Every body instruction sets the error flag `E` on failure:**
  - out-of-range offset;
  - selected body gone (its owner died);
  - a write that is not permitted;
  - a request beyond `BodyMaxLen`;
  - pool size 0.
- **Errors count toward the reaper queue**, as all errors do.
- **If the selected body's owner dies,** `sel` reverts to the own body, and
  the instruction that found it gone sets `E`.

---

## 9. Execution in a body

- **The execution point** of a CPU is `(space, offset)`. `space` is either
  the soup or a specific body (a cell id). In the C code, this is the
  existing `ip` plus a new field `xb` (the executing body's cell id, or −1
  for the soup).
- **Fetch** reads from the executing space. Executing another cell's body
  is allowed (BD-3). Writes made by that code follow the executing cell's
  rights, never the body owner's.
- **Instructions that use soup addresses** (`movii`, `mal`, `divide`, `adr*`
  results) still act on the soup when they execute in a body. Code in a body
  can therefore copy the genome and build a daughter. The genome can be a
  stored recipe that body machinery reads.
- **Templates.** `jmpo`, `jmpb`, `call`, `adr*` executed in a body search
  **only within that body**, with the same limit in cells as in the soup.
  A search never crosses between soup and body.
- **The stack.** A stack entry gets a second field, the space tag
  (`struct { Reg v; I32s xb; }`), in experiment builds only. `bcall` and
  `call` push both fields, and `ret` restores both. This changes the `Cpu`
  structure, so it belongs to the experiment translation unit and to the
  checkpoint (section 16).
- **Running off the end** of a body sets `E` and acts as `ret`. With an empty
  stack, execution resumes at the start of the own genome.
- **Cost.** Execution in a body costs the same per instruction as in the
  soup. The body is not a faster or cheaper processor.

---

## 10. Costs: building, maintenance, the pool

BD-5: all three.

- **Building.** Each cell written into a body costs `BodyBuildCost` extra
  work units: `bwd`, `bwi`, `grow`, and cells received in a donation, which
  the giver pays as `BodyGiveCost`.
- **Maintenance.**
  - At the start of each of its slices, a cell's slice is reduced by
    `floor(len / BodyMaintCells) × BodyMaintCost` work units.
  - Default: 1 work unit per 256 body cells per slice. A 500-cell body
    costs 1, and a 16,384-cell body costs 64.
  - If the maintenance is at least the slice, the cell executes nothing
    in that slice. With `LazyTol`, a body too large to maintain leads to
    death, which caps body size without a hard limit.
- **The pool.** The 16 MiB limit (BD-9) is shared by all bodies and pending
  bodies of a soup. When the pool is full, starvation follows (section 11).
- **Accounting.** Every work unit charged for building and maintenance is
  counted per cell and per genotype, for analysis.

---

## 11. Starvation

BD-8: a full pool shrinks bodies. It never kills.

- **Trigger.** A request for `r` cells (`bmal`, `grow` beyond the current
  length, or a donation into a pending body) finds fewer than `r` free cells.
- **Shrink rule.** Let `L` be the sum of all body lengths, including pending
  bodies and the requester's. Each body `i` loses
  `ceil(len_i × r_missing / L)` cells from its **tail**:
  - bodies are processed in ascending cell id order, pending bodies after
    living ones;
  - this repeats until enough cells are free.

  All arithmetic is integer, and the order is fixed, so the result is
  deterministic.
- **Effects:**
  - **Code in a truncated tail is gone.** A CPU executing there runs off
    the end (section 9).
  - **Offsets held in registers may now be out of range.** The next access
    sets `E`.
  - **Truncation is recorded as a starvation event** (section 17).
- **Interpretation.** The longest bodies lose the most. A lineage that keeps
  its essential body code at the **front** of the body is more robust,
  which is a selectable property.

---

## 12. Development: own writes, `grow`, provisioning

BD-7. The three mechanisms combine freely.

### 12.1 Own writes

The genome's code builds the body with `bmal`, `bwd`, `bwi` and `grow`.
Copying part of the genome into the body (`bwi` in a loop) and executing it
(`bcall`) is the simplest form of expression: the stored code becomes
running machinery.

### 12.2 `grow` from a seed

- **Effect.** `grow` fills own-body cells `[dx, dx+cx)` with values from a
  dedicated generator. The generator is seeded by `bx` and the absolute
  offset, `value(o) = SplitMix64(bx ⊕ o) & mask`.
- **It is a pure function** of the seed and the offset. It does not use the
  experiment stream, so the same seed always grows the same body, and a
  genome can carry a body in one register value.
- **Purpose:** compact genomes for large bodies, for example random initial
  weights that lifetime learning then shapes.
- **Mutation.** A mutation of the seed in the genome changes the whole grown
  region, which is an unstructured macro-mutation. That is one reason to
  combine `grow` with own writes.

### 12.3 Maternal provisioning

- **`bgive`** moves the last `cx` cells of the giver's body into the pending
  body of the embryo at soup address `ax`.
- **Moving, not copying.** The giver loses them, and pays `BodyGiveCost` per
  cell. Chunks move without copying when they are whole. Partial chunks are
  copied, with the same cost.
- **Order.** Donations append to the pending body in execution order, which
  is deterministic.
- **This is the only way a body is inherited.** Without `bgive`, every
  daughter starts with an empty body (a Weismann barrier). With it,
  acquired body content can pass on: Lamarckian inheritance, as a costly,
  evolvable option.
- **Who may give** to which embryo is decided by section 13.

---

## 13. Quasi-sexual reproduction: several mothers

**BD-7 asks for a design.** This section gives one. Its parameters were
decided as BD-11 to BD-13, and simulator crossover stays on (BD-19).

### 13.1 What already exists

- **Simulator-imposed crossover** at `divide` with a mate of similar size
  (section 5.6). The creatures do not choose it.
- **Genome theft.** A mother's copy loop can read any genome (soup protection
  allows reading), so a mother can already copy segments of another
  creature's genome into its own embryo.

Neither gives the other creature any say or any cost.

### 13.2 The proposal: open embryos and donor limits

- **Opening.** A mother executes `eopen`. From then until `eclose` or
  `divide`, **other cells may write into the embryo block** in the soup with
  their normal copy instructions (`movii`, `biw`) and give it body with
  `bgive`. Writes by others count toward `mov_daught`, so several mothers
  can jointly fill a daughter enough to divide.
- **Donors.** A cell that writes genome cells or gives body to an embryo it
  does not own is a **donor**.
  - Each embryo accepts at most `MaxDonors` donors (default 3, so at most
    4 mothers in total).
  - The first donor writes fix the donor list. Writes from a further cell
    set its error flag.
- **Closed embryos** accept nothing from others, as in Tierra today. Body
  donations to a closed embryo come only from the mother.
- **Who divides.** Only the mother executes `divide`. A donor gives and gets
  nothing directly. It gains only if the daughter carries its genome
  segments or helps its kin.
- **Costs.** Donors pay for their own writes and gifts. The mother pays for
  `eopen`, and risks parasitic or harmful writes into her embryo.
- **Ecology to expect:**
  - cooperation among kin;
  - genome parasites that "inseminate" open embryos with their own code;
  - mothers that evolve to open only near kin or only briefly;
  - donors that give body but not genome.

### 13.3 Bookkeeping

- **Per embryo genome cell:** the writer's cell id and birth genotype. Per
  embryo body segment: the donor.
- **Multiple parents.** At `divide`, the daughter's lineage record lists all
  contributing parents with their share of genome cells and body cells. The
  genebank's single-parent fields (`pgen`, `psize`) keep the mother. The full
  parent list goes to the event log, so the phylogeny becomes a directed
  acyclic graph.

---

## 14. Somatic mutation

BD-6.

- **Parameter.** `GenPerSomMut` uses the same normalization as
  `GenPerBkgMut`. By default the probability per body cell equals the
  soup's probability per soup cell. 0 switches it off.
- **Draws** come from the experiment stream (section 16), never from the
  simulator RNG.
- **Kind.** `MutBitProp` applies, as in the soup.
- **What it can produce:**
  - executable body code that mutates can break its owner;
  - it can also become **runaway body code**, for example a loop that keeps
    calling `bmal` until maintenance starves the owner. This is a kind of
    cancer, and an expected phenomenon to measure, not a defect.
- **Inheritance.** Somatic mutations are inherited only through provisioning.

---

## 15. Identity, lineage, bookkeeping

- **Genotype = genome only.** Naming, the genebank and assays use the genome,
  exactly as today.
- **Phenotype record (BD-17).**
  - A body record is written at birth, at **every slice** of the cell, and
    at death. It is for analysis only and is not part of the genotype.
  - **Record format:** fixed-width little-endian binary, with no text and no
    per-record header:

    | Field | Type |
    | --- | --- |
    | work-unit time | `u64` |
    | cell id | `u32` |
    | birth genotype index | `u32` |
    | body length | `u32` |
    | flags (birth, slice, death, starved, gave, received) | `u32` |
    | body hash | `u64` |

    Each record is 32 bytes.
  - **Cost of hashing.** Each cell keeps a dirty flag, which every body
    write and every truncation sets. The hash is recomputed (FNV-1a 64 over
    the body cells) only when the flag is set, and otherwise copied from the
    cell's last record. A record every slice then costs a fixed-size write
    plus hashing proportional to how much bodies actually change.
  - **Volume.** About 1.25 million records per 50 M work units at a slice of
    about 40, which is about 40 MB per run. Logging must not change the run
    (section 17).
- **Lineage:**
  - the mother through the genebank;
  - all parents through the event log (13.3).
- **Self-modification.** A daughter gets its genotype from its genome
  content at `divide`, as Tierra does now. Changes a mother made to her
  genome during life therefore show up as new genotypes in her daughters.

---

## 16. Determinism and checkpoints

- **No pointers in state.** Bodies, chunks, pending bodies and selections are
  integer indices. The Phase 0 work found that a V6.02 checkpoint
  (`core_out`) cannot serve as a reference because it contains ASLR-dependent
  pointers. The body state must not repeat that.
- **Fixed orders:**
  - the chunk allocator takes the lowest free index;
  - starvation processes bodies in cell id order;
  - donations apply in execution order;
  - deaths free chunks in index order.
- **The experiment stream.** One stream per soup, SplitMix64 seeded from the
  run seed and a constant. It serves somatic mutation and any future draws.
  Draws per event are fixed and documented. `grow` uses its own pure
  function (12.2), not the stream.
- **Checkpoint additions:**
  - the pool contents;
  - the chunk table and free list;
  - per-cell body lists and lengths;
  - pending bodies;
  - CPU `xb` and `sel`;
  - the widened stack;
  - the open/closed state of embryos and their donor lists;
  - the stream state;
  - work-unit and cost counters.

  All of it is dumped raw, as fixed-width little-endian integers.
- **Gates for body configurations:**

  | Gate | Pass condition |
  | --- | --- |
  | GB0 | two runs are identical |
  | GB1 | with body code compiled in, G1 still holds for every existing case |
  | GBR | resume is identical |

- **Memory on H1.** A 16 MiB pool plus metadata is a few tens of MiB.
  Checkpoints of that size are fine on H1 (8 GB).

---

## 17. Observation and measures

These are recorded by the simulator into an experiment event file per run,
or later through the observer socket. They must not change the run, and a
run with logging must be identical to a run without it.

- **Body census:** the length distribution, pool occupancy, chunks in use,
  and the starvation rate.
- **Execution share:** the fraction of executed instructions in soup and in
  bodies, split into own body and others' bodies.
- **Cross-body execution:** who executes whose body. This is a new channel
  for parasitism, and it is measured as a matrix by genotype.
- **Provisioning:** `bgive` events, cells given, and the giver-to-embryo
  relationship (kin or not).
- **Several mothers:** open embryos, donor counts, the share of daughter
  genome written by donors, and the multi-parent lineage DAG.
- **Somatic events:** somatic mutations, and runaway-body cases. The
  candidate definition is that the body grows while divides stop.
- **Division of labour:** genotypes whose copy loop executes in the body
  rather than in the genome.

---

## 18. Experiments

Each experiment has a pre-registered `exp/<id>/exp.toml`. Each has the
control configuration of section 6.1 (`BodyPoolSize = 0`, same map, same
ancestor) unless stated.

| ID | Question | Ancestor | Main measures |
| --- | --- | --- | --- |
| BX0 | Does the body machinery hold the gates, and does an ancestor that ignores bodies behave the same in treatment and control until mutation first produces a body instruction? | `0080aaa` ported to the 64-entry map, unchanged | GB0, GB1, GBR; the time to the first executed body instruction |
| BX1 | Does evolution discover bodies on its own? | as BX0 | body census and execution share over time, against the control |
| BX2 | Does a "recipe and machinery" design compete, and what does evolution do with it? | hand-written: at birth it copies its copy loop into its body (`bwi`) and replicates by executing it from the body (`bcall`), reading the genome as data | competition assays against the BX0 ancestor; whether descendants keep, shrink or abandon the body machinery |
| BX3 | Are provisioning and several-mother reproduction used, and what do they do to lineages? | BX2 plus `bgive` to its own embryo, and a variant that opens its embryo for a short window | provisioning and donor measures; the lineage DAG; assays against BX2 |
| BX4 | Does moving large internal structures into the body solve the size problem of neural or transformer operators? | a small genome whose body holds a tiny transformer used as its variation operator (section 18.1) | genome size against body size; replication cost; model borrowing; comparison with genome-resident weights where available (section 18.1.9) |
| BX5 | What does somatic mutation do? | BX2 | the same as BX2 with `GenPerSomMut` 0 against the default; runaway-body cases |

### 18.1 BX4 in detail: a tiny transformer in the body

This subsection is complete on its own. It does not need the
self-improvement sketch.

#### 18.1.1 Idea

- **A variation operator.** The creature copies most of its genome
  faithfully with `movii`. At some cells, chosen by its own heritable code,
  it asks a tiny transformer what to write instead.
- **A sequence model over opcodes.** The transformer is not a language
  model. It is trained only by evolution, with no pretraining and no
  imported knowledge.
- **Templates are attention.** A Tierra template search finds a
  complementary pattern nearby and uses what is next to it. That is
  content-based attention. It has the same shape as the **induction heads**
  of trained transformers, which find an earlier occurrence and copy what
  follows it.
- **Why the body.** If the weights sit in the genome, the genome grows to
  about 600 cells, and every replication copies them. In the body, the
  genome stays near the size of `0080aaa`, and the weights cost maintenance
  instead of copying:

  | | weights in the genome | weights in the body |
  | --- | --- | --- |
  | genome size | about 600 cells | about 100 cells |
  | cost of the weights | copied at every replication | maintenance: 500 cells / 256 = 1 work unit per slice (BD-14) |
  | inheritance | always, because the genome is copied | not by default (Weismann); Lamarckian only through `bgive` |
  | key/value cache | not allowed (hidden state) | possible as body cells (18.1.5) |

#### 18.1.2 Architecture

One layer, model width `d = 4`. Integers only, `int32` with saturation and
fixed shifts after each product.

| Part | Shape | Weights |
| --- | --- | ---: |
| token embedding, tied with the output layer | 64 × 4 | 256 |
| positional embedding | 8 × 4 | 32 |
| `Wq`, `Wk`, `Wv`, `Wo` | 4 × (4 × 4) | 64 |
| MLP 4 → 16 → 4, with biases | 64 + 16 + 64 + 4 | 148 |
| **total** | | **500 body cells** |

- **Vocabulary:** 64 opcodes (the 64-entry map of section 6.1).
- **Context:** the 8 soup cells `[bx-3]` .. `[bx+4]`, the mother's cells
  around the cell being copied. The query position is `[bx]`.
- **Attention: hard attention.** The query attends to the single context
  position with the highest integer score `q · k`. Ties go to the position
  nearest `[bx]`, then to the lower address. This is exact, cheap, and
  closest to a template search. A lookup-table softmax is a later variant.
- **Output and sampling.**
  - The output vector times the tied embedding gives 64 integer logits.
  - An **identity path** `α · onehot([bx])` is added, plus integer noise
    `n_i` from the experiment stream scaled by `τ`.
  - The written opcode is `argmax_i(logit_i + α·[i = [bx]] + n_i)`. This is
    Gumbel-max sampling done in integers, and it is deterministic given the
    stream.
  - With `α > max |n_i|`, an all-zero model always writes `[bx]`.

#### 18.1.3 Weight encoding and the free zero model

- **Decoding.** A body cell `v` (6 bits) decodes to the signed weight
  `w = ((v − z) mod 64) − 32`.
- **The offset.** `z = 37`, chosen so that the opcode of `ifz` (05), which
  is `BodyFill` (BD-18), decodes to `w = 0`.
- **Consequence.** A freshly allocated body region is already an all-zero
  model, and therefore a faithful copier. The ancestor gets a working
  model from `bmal` alone, with no build writes. Exploration starts only
  when somatic mutation, `grow` or the creature's own writes change cells.

#### 18.1.4 Instruction

| Name | Effect | Cost (work units) |
| --- | --- | --- |
| `tfx` | run the model whose 500 weights start at offset `dx` of the **selected body** `sel`, on the context around soup `[bx]`, and write the result to soup `[ax]`. Counts toward `mov_daught`; follows the protection rules of `movii` | 1 + one per MAC + one per weight read |

- **Cost per call:**

  | Step | MACs |
  | --- | ---: |
  | `K`, `V` for 8 positions | 256 |
  | `Q` | 16 |
  | scores | 32 |
  | `Wo` | 16 |
  | MLP | 128 |
  | output logits | 256 |
  | **total** | **about 700** |

  Add 500 weight reads.
- **Control configuration** (`BodyPoolSize = 0`). `tfx` behaves as `movii`
  (`[ax] = [bx]`), at the same cost and with the same stream draws. If it
  set the error flag and wrote nothing instead, the control ancestor would
  leave unwritten cells in its daughter, and the comparison would measure
  that, not the model.
- **Borrowing a model.** Because bodies are readable by everyone (BD-3), a
  creature can `bsel` a neighbour's body and run `tfx` with the
  neighbour's weights. It gets a model without paying its maintenance. This
  is parasitism of models, a new interaction to measure.

#### 18.1.5 The model block and the key/value cache (BD-20)

**The model block.** The weights, the cache and the learning trace live in
one contiguous body region that starts at offset `dx`. Every model
instruction takes the same `dx`.

| Offset in the block | Content | Cells |
| ---: | --- | ---: |
| 0 | weights (18.1.2) | 500 |
| 500 | cache header: window start (soup address) and weight generation, each a packed `int32` | 12 |
| 512 | cache: `K` and `V` for 8 positions, 64 `int32` values | 384 |
| 896 | learning trace (18.1.8): 33 `int32` values | 198 |
| **total** | | **1,094** |

- **Packing.** An `int32` is stored in 6 consecutive cells, 6 bits each,
  least significant first (36 bits; the top 4 must be 0, or the value is
  invalid). The cache is therefore exact, not quantized.
- **Maintenance.** A full block costs `floor(1,094 / 256)` = 4 work units
  per slice (BD-14).
- **Two instructions:**
  - `tfx` uses only the weights and recomputes `K` and `V` on every call;
  - `tfxc` uses the cache as well.
- **Weight generation.** Each body keeps a counter `wgen` (part of the
  checkpoint). Every write to the body increments it, including somatic
  mutation, starvation truncation and `tfl` updates. **Writes that `tfxc`
  makes to its own cache region do not.**
- **When the cache is valid,** that is, the header's window start is the
  current window minus one and the header's weight generation equals
  `wgen`, `tfxc` computes `K` and `V` only for the new position, shifts the
  cache, and rewrites it.
- **Otherwise** it recomputes all 8 positions and rewrites the cache and
  header.
- **Results match.** When the cache is valid, `tfxc` gives exactly the same
  result as `tfx`. Its effect on evolution comes only from cost, and from
  damage to the cache.
- **Damage.** A cache cell hit by somatic mutation, or a header that decodes
  as invalid, forces a full recompute, because the mutation changed `wgen`.
  A block truncated by starvation sets the error flag. The instruction then
  falls back to `tfx` behaviour, so the daughter cell is still written.
- **Cost of `tfxc`.** On a valid cache, about 1 + 260 MACs + 500 weight
  reads + 400 cache reads and writes. That is roughly 2-3 times cheaper
  than `tfx` when calls fall on consecutive cells. Cache writes count as
  body writes (`BodyBuildCost`).
- **Calls must be consecutive.** With the ancestor's rate of one call every
  16 cells (18.1.6), the window never slides by exactly one between calls,
  so the cache never pays. Lineages gain from it only if they evolve runs
  of consecutive calls. That is part of what BX4-c measures.

#### 18.1.6 Usage rate is heritable

- **The problem.** Calling `tfx` for every cell of a 100-cell genome costs
  about 120,000 work units per daughter, against 827 for `0080aaa`.
- **The solution.** The copy loop uses `movii` for most cells and calls
  `tfx` only where its code decides. The ancestor calls it **once every 16
  cells**, using a counter on the stack. That is about 7,500 extra work
  units per daughter. How often to consult the model is code, and it
  evolves.

#### 18.1.7 Ancestor

- **Genome:** `0080aaa` ported to the 64-entry map, plus:
  - at birth, `bmal 500`, which gives a zero model (18.1.3);
  - in the copy loop, `tfx` with `dx = 0` every 16th cell, and `movii`
    otherwise.

  `0080aaa` sets `dx = 4` early (`movDC`), so the ancestor must set
  `dx = 0` before calling `tfx`.
- **It must breed true** in a solo run.
- **Variants:**
  - **BX4-g:** `grow` the weight region from a seed instead of leaving it
    zero. This starts exploration immediately, at the risk of an unfaithful
    copier.
  - **BX4-p:** `bgive` the weight region to the embryo before `divide`. The
    daughter inherits the trained model, which is Lamarckian, at a cost of
    500 cells given.

#### 18.1.8 Lifetime learning (BD-21)

**Trace.** Every `tfx` or `tfxc` call writes its intermediate values into
the block's trace region:

- the attended input vector (4);
- `v` (4) and `o` (4);
- the MLP hidden layer (16);
- the MLP output (4);
- the index of the written token (1).

That is 33 `int32` values, packed as in 18.1.5. Trace writes count as body
writes, but do not change `wgen`.

**Learning instruction.**

| Name | Effect | Cost (work units) |
| --- | --- | --- |
| `tfl` | apply a three-factor update to the model block at `dx`, using its trace and the modulatory signal `m = cx` | 1 + 1 per weight updated + `BodyBuildCost` per weight written |

- **Rule (BD-22).** For each learned layer `y = W x`:
  `ΔW_ij = sign(m) · ((x_j · y_i) >> s_l)`, saturated to the weight range
  −32..31, then encoded back into the cell.
  - `m = 0` updates nothing and costs only 1.
  - `s_l` is a fixed shift per layer, recorded in `exp.toml`, chosen so
    that one update changes a weight by at most ±1 (BD-22).
- **Learned layers:** `Wv`, `Wo`, and the MLP weights. That is 16 + 16 + 64
  + 64 = 160 weights, so a full update costs 1 + 160 + 160 = 321 work units.
  The embeddings, the positional table, `Wq` and `Wk` change only by
  evolution: mutation, own writes, `grow`. The learned path is "what to
  write", and the evolved path is "where to look".
- **Invalid trace.** A trace that decodes as invalid (somatic mutation,
  truncation) sets the error flag and updates nothing.
- **`wgen`.** Every weight that `tfl` writes increments `wgen`, so the cache
  is invalidated correctly.

**The signal needs a sense.** For `m` to mean anything, the creature must
be able to observe its own success. BD-21 therefore includes one sense
instruction:

| Name | Effect | Cost |
| --- | --- | --- |
| `sense` | `cx` = reading `k = cx & 7` of the creature's own state | 1 |

| `k` | Reading |
| --- | --- |
| 0 | work units since its last successful `divide`, or since birth |
| 1 | number of successful `divide` calls |
| 2 | number of failed `mal` calls |
| 3 | error count (`d.flags`) |
| 4 | rank in the reaper queue, from the bottom |
| 5 | age in work units |
| 6 | own body length |
| 7 | reserved, reads 0 |

These readings are deterministic, simulated quantities, never host data.
They are part of the checkpoint.

**The ancestor for learning** (BX4-l) does this after each successful
`divide`:

1. read `sense 0`, its cycle time;
2. compute `m = previous cycle time − current cycle time`, which is
   positive when it got faster;
3. call `tfl`;
4. store the current cycle time on the stack for the next cycle.

How `m` is computed is genome code, inherited and evolving, so selection
grades the learning signal.

**Inheritance.**

- **Baldwin by default.** Learned weights stay in the body and die with it.
- **Lamarck through `bgive`.** Weights pass on only if the creature gives
  its model block to the embryo. BX4-lp is the variant whose ancestor does
  this. Which way lineages go is a measured outcome.
- **The control** for learning is BX4 with `tfl` as a sham: the same cost,
  no update.

#### 18.1.9 Comparisons and measures

- **Comparisons**, in evolving-mode competition assays (section 6.1), with
  the same budgets:
  - BX4 against the control configuration;
  - BX4 against a plain XOR operator: `[ax] = [bx] XOR (dx & mask)`, with
    `dx` from the experiment stream at the same call rate. This asks
    whether the model beats unstructured variation;
  - BX4 against genome-resident weights, if `docs/self-improvement-sketch.md`
    (S1a′) is implemented on the same host.
- **Configurations of BX4:**

  | ID | Model instruction | Learning | Provisioning |
  | --- | --- | --- | --- |
  | BX4 | `tfx` | none | none |
  | BX4-c | `tfxc` | none | none |
  | BX4-l | `tfx` | `tfl` after every `divide` | none (Baldwin) |
  | BX4-lp | `tfx` | `tfl` | `bgive` of the model block (Lamarck) |
  | BX4-cl | `tfxc` | `tfl` | none |

  Each one is compared with its sham: the same genome, with the new part
  replaced by an instruction of equal cost and no effect.
- **Measures:**
  - the evolved `tfx` call rate;
  - genome and body size over time;
  - the share of `tfx` calls that use a borrowed model;
  - use of BX4-p provisioning.
- **Model analysis.** Exhaustive evaluation is out of reach (8 × 6 bits =
  2^48 inputs). The methods of mechanistic interpretability apply to the
  exact integer model:
  - attention patterns over every context window that occurs in the run;
  - ablation of single weights and of whole parts;
  - a test for induction-like attention: does attention go to a position
    whose neighbour matches the query's neighbour?

  Each model is classified as identity, constant bias, positional rule, or
  content-dependent rule.
- **Risks:**
  - second-order selection is weak, because the operator is rewarded only
    through its lineage;
  - models collapse under somatic mutation and starvation (section 11);
  - borrowing can make a model's effect depend on its neighbours.

---

## 19. Order and milestones

| Step | Needs | Exit criterion |
| --- | --- | --- |
| MB0 | the C23 core (the modernization plan's Phase 3) and the first release | work units, the experiment stream, the 64-entry map and the control configuration exist; G1 holds |
| MB1 | MB0 | pool, chunk allocator, body instructions (section 8), execution in bodies (section 9), costs (section 10), starvation (section 11), checkpoint (section 16); GB0, GB1, GBR pass; unit tests for every instruction and error path |
| MB2 | MB1 | BX0 and BX1 recorded |
| MB3 | MB1, a hand-written BX2 ancestor that breeds true | BX2 recorded |
| MB4 | MB3, sections 12.3 and 13 | BX3 recorded |
| MB5 | MB3 | BX5 recorded |
| MB6 | MB3 | BX4 recorded |

Work that can start before the C23 core:

- this design;
- hand-written ancestors, as `.tie` sketches;
- the event-file format;
- the assay tool, on the reference build.

---

## 20. Risks

- **Bodies as a free-lunch loophole.** If any body operation is mispriced,
  evolution will exploit it. The costs are part of pre-registration, and a
  sensitivity run at half and at double cost is recommended.
- **Cross-body execution makes analysis hard.** The behaviour of a genotype
  then depends on other creatures' bodies. Solo-run classification needs a
  "with and without neighbours" pair.
- **Starvation cascades.** Proportional shrinking under constant pressure
  can cut everyone's body code every round. Measure the starvation rate.
  If it is chronic, the pool or the maintenance cost is wrong for the soup
  size.
- **Embryo state complexity.** Open embryos, donor lists and pending bodies
  add state. It must be in the checkpoint. A mother's death with an open
  embryo must have one defined outcome (section 7).
- **Identity drift.** Most behaviour may move into bodies while genotypes
  look unchanged. Phenotype records (section 15) and execution share
  (section 17) are there to catch it.
- **Overclaiming.** "Division of labour" or "development" are claims about
  measured execution share and assay results, not about appearance.

---

## 21. Open questions

Each question has a proposed default. The user decides. New questions from
either agent take the next number with a host suffix (section 3).

BD-Q1 to BD-Q9 were decided on 2026-11-29 as BD-11 to BD-19 (section 2).
New questions go here.

BD-Q10-H1 (cache) and BD-Q11-H1 (learning) were decided as BD-20 and
BD-21, and BD-Q12-H1 (learning step and cadence) as BD-22. No question is
open.

| ID | Question | Proposed default |
| --- | --- | --- |

---

## 22. Later: disk

**Decided (BD-2):** not in the first version.

- **The option:** a soup-level persistent store, in RAM first and backed by
  `mmap` later. It would hold artifacts that outlive their makers (the
  extended phenotype, culture).
- **Determinism** survives disk backing if access is synchronous, because
  paging changes speed, not content.
- **The decision** is deferred until the body results exist.

---

## 23. Glossary

| Term | Meaning |
| --- | --- |
| soup | the ring of instruction cells, Tierra's memory |
| cell, creature | a self-replicating program owning a block of the soup |
| genome | the creature's soup block; the only inherited part |
| body, soma | the creature's second memory, in the pool, executable, not copied by replication |
| pool | the shared memory from which bodies are allocated |
| chunk | the allocation unit of the pool |
| embryo | a daughter block between `mal` and `divide` |
| pending body | the body an embryo collects before `divide` |
| provisioning | moving body cells from a giver into an embryo's pending body |
| open embryo | an embryo whose mother allowed other cells to write it |
| donor | a cell other than the mother that writes into an embryo or gives it body |
| starvation | proportional shrinking of bodies when the pool is full |
| somatic mutation | mutation of body cells |
| work unit | the cost unit; one per instruction for existing sets |
| control configuration | same map and ancestor, `BodyPoolSize = 0` |
| G0, G1, GR | gates of the modernization plan |
| GB0, GB1, GBR | gates of this work |

---

## 24. References

- Thomas S. Ray, *An approach to the synthesis of life*, Artificial Life II
  (1991). Tierra.
- August Weismann, the germ-plasm theory (1892): the separation of germline
  and soma.
- Richard Dawkins, *The Extended Phenotype* (1982).
- Kenneth O. Stanley, *Compositional pattern producing networks* (2007), and
  HyperNEAT (2009): compact indirect encodings that develop into large
  structures.
- In this repository: `tierra/tierra.h` (`Cpu`, `Inst`), `tierra/instruct.c`
  (`movii`, `mal`, `divide`, `puticc`, `get`), `tierra/queues.c` (reaper),
  `tierra/bookeep.c` (mutation rates), `tierra/genebank.h`, `tierra/si0`,
  `tierra/gb0/opcode.map`, `tierra/gb0/0080aaa.tie`, `tierra/gb8/opcode.map`,
  `docs/semantics.md`, `docs/modernization-plan.md`.

---

## 25. Work log

Each agent adds dated entries with its host tag. Code is referred to by
commit hash and branch.

- **2026-11-29, H1.**
  - Document created.
  - Decisions BD-1 to BD-10 recorded from the user's answers.
  - Section 13 (several mothers) proposed. It is not decided; see BD-Q1 to
    BD-Q3.
- **2026-11-29, H1.**
  - BD-Q1 to BD-Q9 decided by the user, recorded as BD-11 to BD-19.
  - BD-17 (a snapshot every slice) differs from the proposed default.
    Section 15 now specifies a 32-byte binary record and dirty-flag hashing,
    so that the volume and the cost stay bounded.
- **2026-11-29, H1.**
  - Section 18.1 added: the tiny transformer (500 weights) moved from the
    genome to the body.
  - The weight offset `z = 37` makes `BodyFill` (`ifz`) decode to zero, so
    a fresh body is a faithful zero model.
  - The control `tfx` acts as `movii`.
  - Model borrowing through `bsel` is a new interaction to measure.
  - New open questions BD-Q10-H1 (cache) and BD-Q11-H1 (learning).
- **2026-11-29, H1.**
  - The user decided both: BD-20 (cache) and BD-21 (learning).
  - The model block layout is fixed at 1,094 cells:
    - `int32` values packed in 6 cells each;
    - a weight generation counter `wgen` validates the cache;
    - `tfl` learns `Wv`, `Wo` and the MLP; the attention keys and queries
      evolve only.
  - The `sense` instruction was added, because learning needs a signal.
  - Configurations BX4, BX4-c, BX4-l, BX4-lp and BX4-cl, each with a sham.
  - New open question BD-Q12-H1.
- **2026-11-29, H1.** BD-Q12-H1 decided as proposed, recorded as BD-22.
