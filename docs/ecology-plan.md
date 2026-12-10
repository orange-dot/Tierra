# Ecology E: plan and progress

Plan for extension E of world W: four mechanisms with which creatures can
use, keep, test and share code beyond their own genome. Agreed with the
user on 2026-12-08, after a discussion of proposals for new ways of
communication, action, design and architecture. The user chose four of
them: 1 (code as message), 2 (artifacts), 3 (trial) and 8 (colonies). The
user asked for a plan up to a first working prototype that can be watched
in `tierra-gui`.

This file is the reference for the work and the place where its progress
is kept. The exact semantics go into `docs/ecology-sketch.md` (step E0).
World W itself is `docs/world-plan.md` and `docs/world-sketch.md`. E builds
on world W and changes none of it.

## Contents

1. Why
2. Goal: the first working prototype
3. The mechanisms in short
4. Rules that hold throughout
5. Steps
6. What the prototype shows in the GUI
7. Measures
8. Parameters
9. Machine budget
10. Risks
11. Decisions
12. Relation to other work
13. Progress log

## 1. Why

World W changed what counts as success. A cell earns CPU time by
computing functions of its inputs, and the rewarded functions change over
time. But each lineage still has to find everything alone, by mutating
its own genome one copy at a time:

- nothing a lineage finds can pass to another lineage;
- nothing lasts in the soup longer than the cell that carries it;
- a variant is tested only by living with it;
- an individual is one cell with one processor.

Most of the work in a soup is copying. The ancestor spends about ten
instructions on each instruction it copies: 827 instructions for its first
daughter of 80.

The large steps in the history of life came from two sources: new ways of
storing and passing on information, and new units of individuality. These
are the major transitions of Maynard Smith and Szathmáry. E adds four
mechanisms of that kind to world W:

| no. | proposal | mechanism | in biology | in the self-improvement picture |
| --- | --- | --- | --- | --- |
| 1 | code as message | `take`: copy a template-marked piece of code from a neighbour, an artifact or dead code | horizontal gene transfer, transformation | adopt code that works elsewhere |
| 2 | artifacts | `lay`: leave code in the soup without a processor, callable by every cell | niche construction; a mound, a library | an archive of working routines inside the world |
| 3 | trial | `try`: run code in a sandbox and learn which tasks it computed | testing before committing | evaluate before adopting |
| 8 | colonies | threads (`split`, `join`) and colonies of cells (`divc`) | multicellularity, division of labour | a body that can search while it replicates |

Selection stays the judge. Rewards still come only from `out` in world W,
decided inside the simulator from the cell's own inputs.

## 2. Goal: the first working prototype

The prototype is done when all of the following hold:

1. All four mechanisms work in world W in a soup of 1,000,000, each with a
   sham for controls.
2. `tools/e-check` covers every mechanism and every rule of section 3 with
   hand-written creatures, and passes.
3. Two runs of an E case are identical, and a resumed run is identical to
   an uninterrupted one (gates GE0 and GER). Every old gate passes.
4. In `tierra-gui`, on a live 1M soup with hand-written creatures that use
   each mechanism, one can see tasks, threads, colonies, artifacts,
   transfers and trials. One can zoom in on single creatures and replay a
   recording.
5. A probe run from the plain ancestor in the E map shows whether
   evolution uses the new instructions. The result is described, not
   tested.

Not part of the prototype:

- any claim about adaptation;
- the pilot (W6);
- several soups (W4);
- the body sketch (`docs/body-sketch.md`, a separate track).

## 3. The mechanisms in short

The details, error cases and code locations belong to E0. This section
gives two kinds of rules:

- the rules the user decided (ED1-ED12);
- the defaults proposed for E0 (ED13-ED19).

### 3.1 Threads (proposal 8, part one)

- `split` and `join` are Ray's existing multi-CPU organisms: instruction
  set 8, ancestor `0082aaa`, covered by G1 (`R1-si8`) and GR (`RS-si8`).
- Each CPU of a cell executes a full slice, as in V6.02 (ED1). A cell with
  two threads does twice the work. `MaxCpuPerCell` is 4 (ED1).
- The threads of a cell share its world state: inputs, the input pointer,
  the `out` budget, the credited tasks and the merit.
- The slicer needs no change. E adds the instructions to the map, plus
  counters, the view and tests.

### 3.2 Colonies of cells (proposal 8, part two)

- `divc` divides like `divide`, but the daughter joins the mother's
  colony. She starts with a copy of the mother's registers, so the mother
  can give her a role (ED5).
- A colony has at most `ColonyMax` = 8 members (ED8). When the colony is
  full, `divc` acts as `divide` and the daughter founds a new colony
  (ED5). So one mutation from `divide` to `divc` gives a whole life cycle:
  grow to eight members, then reproduce.
- Every cell belongs to a colony; a cell alone is a colony of one (ED16).
  Without `divc` in the map, nothing changes.
- **Merit.** The colony's tasks are all the tasks credited to any member
  during the colony's life. Every member's slice uses the merit of that
  set: the product of the factors, capped at `WorldMeritMax` (ED6). So
  members that solve different tasks all gain from each other.
- **Fate.** The colony has one entry in the reaper queue, the founder's.
  - An error of any member moves the entry up.
  - `mal`, `divide` or `divc` of any member moves it down.
  - When the reaper takes the entry, every member dies (ED7).
- **Laziness.** Only the founder is checked against `LazyTol`; the other
  members are never lazy (ED8). If the founder is reaped as lazy, the
  whole colony is reaped (ED7).

### 3.3 Artifacts (proposal 2)

- `lay` checks the daughter block as `divide` does: size, and 70 % filled
  by copying. It then turns the block into an artifact, code in the soup
  without a processor.
- An artifact is write-protected for every cell, including the one that
  laid it. Any cell can read it and execute it, for example by `call` to a
  template in it, the way parasites call a host.
- Artifacts are not cells:
  - they do not count as population;
  - they are not genotypes in the genebank;
  - they have no world inputs.
- **Lifetime (ED3).** An artifact enters the reaper queue at the bottom,
  like a newborn cell, and rises as others enter below it. Each use moves
  it down one place. A use is any of these (ED13):
  - a CPU starts to execute in it, coming from outside;
  - a `take` copies from it;
  - a `try` runs in it.

  The reaper takes artifacts as it takes cells. Their code stays in the
  soup as dead code.
- `lay` does not move the layer in the reaper queue, and it does not count
  as reproduction for laziness (ED13).
- **The layer's gain (ED29, step E4b).** While the layer lives, a task
  credited to any cell for an `out` executed in the artifact is credited
  to the layer too (royalty), and each use of the artifact also moves the
  layer's reaper entry one place down (shield). A layer that has died
  gains nothing, and neither does a later cell in its record.

### 3.4 Messages: `take` (proposal 1)

- `take` with a template searches outward, like `adro`, for the nearest
  complementary template outside the cell's own memory and its own
  daughter (ED14).
- Sources are living cells, artifacts and dead code in free memory (ED4).
- It copies `n = min(cx, TakeMax)` instructions that follow the template
  to `[ax]`, under the write rules of `movii` (ED9). It can write into the
  own genome, the daughter or free memory, so a living cell can take code
  into itself.
- Taken instructions do not count toward the 70 % copy rule of `divide`
  (ED9), so a daughter cannot be built mostly from foreign code.
- After the copy, `ax` is advanced by `n` and `cx = n`. The error flag is
  set if nothing was copied. The cost is `1 + n` work units (ED14).

### 3.5 Trial: `try` (proposal 3)

`try` with a template finds code as `call` does: in the own genome, in
another cell, in an artifact or in dead code. It runs that code in a
sandbox (ED15):

- on a copy of the CPU: registers, stack and flags;
- for at most `TryMax` = 64 steps, or until the code returns past its
  entry;
- only instructions on an explicit whitelist execute. Any other
  instruction fails with the error flag and has no effect, so nothing in
  the sandbox writes the soup, allocates, divides, lays, takes, splits,
  joins, or calls `try` again;
- `inp` reads the cell's inputs through a private copy of the input
  pointer;
- `out` checks its value against the nine tasks, without spending the
  `out` budget and without credit.

Afterwards the CPU is as it was before, except `cx`. `cx` holds a mask of
the nine tasks whose results appeared on a sandboxed `out`, whether or
not the task is rewarded now (ED10). So the cell learns what the code
computed, but not the reward schedule. The cost is `1 + steps` work
units.

### 3.6 Shams and the map

- Each mechanism has a sham, marked with the map flag `N` as `out` is in
  world W (ED17):
  - `take` writes nothing;
  - `try` returns 0;
  - `lay` discards the block;
  - `divc` acts as `divide`.

  The control for threads is `MaxCpuPerCell = 1`.
- Map `gb-E` is `gb-W` with six of its duplicate slots replaced by
  `split`, `join`, `divc`, `lay`, `take` and `try` (ED18). Where possible,
  each new instruction is one bit flip from its relative: `take`/`movii`,
  `try`/`call`, `lay`/`mal`, `divc`/`divide`. `gb-E-sham` is the same map
  with the shams.

## 4. Rules that hold throughout

- **The old world does not change.** E is a mode that only an opcode map
  naming its instructions turns on, as with world W. World W maps
  (`gb-W`, `gb-W-sham`) behave exactly as before, so `tools/w-check` and
  the GW cases of `tools/compare-exp` do not change.
- **Gates after every step:**
  - G3: 8 builds, GUI included, without warnings;
  - G1 17, GR 2, G5 64;
  - GS0/GSR on every `tools/compare-exp` case: S1, GW and the new GE
    cases;
  - `tools/s1a-check` and `tools/w-check`;
  - `tools/e-check` from E1 on;
  - G7 only if multi-soup code is touched, which is not planned.

  The chain used for W2 is `build/w2-chain.sh` (untracked).
- **One gate run at a time.** Before any gate, check for running
  `compare-*`, `ref-run`, `tools/s1`, `w-check`, `e-check` and long
  `tierra` runs.
- **Long runs** (more than about 30 minutes) run only with the user's OK,
  at night, under `systemd-inhibit --what=sleep:idle`.
- **Determinism.**
  - Every random draw of E comes from the experiment stream.
  - No wall-clock time, no host measurements, no pointer values in state.
  - All orders (colony members, artifacts, events) are by index.
  - Two runs with the same seed are identical, and a resumed run is
    identical to an uninterrupted one.
- **The creature never sees observer data.** The verdict of `try` is part
  of the world's physics, computed inside the simulator from the cell's
  own inputs. Observer data and assays never feed back.
- **Costs fit the cycle field.** An instruction's cost is `is.dib`, which
  is 8 bits, and the checkpoint stores it as a signed byte. Every cost
  must stay at most 127, or the field must be widened first. `TakeMax` 32
  and `TryMax` 64 fit.
- **Commits:**
  - short imperative subjects, with no trailers and no tool footers;
  - no push;
  - a step's code and docs go in one commit, and a second commit logs its
    hash in section 13.
- **Docs** are in English:
  - `CHANGES.md` gets a section for each step that changes code;
  - `exp/README.md` gets every new tool;
  - `docs/observer.md` and `docs/gui.md` get every protocol and view
    change.
- **Decisions** the user has not made are put to the user with
  AskUserQuestion before they are implemented. The answers go into
  section 11 with the date.
- **Language:** talk with the user in Serbian; everything written into
  the repository is in English.
- **Branch:** `self-improvement`.
- **Do not touch:**
  - `private/` and `ref/`;
  - existing `si*` files, `gb*` directories and opcode maps (new ones are
    fine);
  - `docs/modernization-plan.md` and `docs/body-sketch.md`.

  Never run `make clean` in the gnu89 tree.

## 5. Steps

Each step ends when:

- its exit criterion is met;
- the gates pass;
- it is committed;
- it has a line in the progress log.

From E1 on, each mechanism becomes visible in the GUI in the step that
adds it.

### E0. Design (`docs/ecology-sketch.md`)

- The exact semantics of `split`/`join` in world W, `divc`, `lay`, `take`,
  `try` and their shams: decoding, registers, flags, errors and costs.
- **State:**
  - the colony of each cell, the colony table and the artifact table;
  - where they live: side tables, as in world W, by cell slot;
  - the hooks at birth, at death, at the reaping of a colony and at the
    reaping of an artifact.
- **How an artifact is represented.** The proposal is a cell record that:
  - is in the reaper queue but not in the slicer queue;
  - never runs a CPU;
  - is marked in the side table and left out of `NumCells`, the genebank
    and the population statistics.

  The alternative is an object of its own with a place in the reaper
  queue. The choice must account for:
  - `GetFreeCell`, the single birth point, which draws world inputs;
  - `ReapCell`;
  - `hostmap.c` and `WhoIs`, which know only cells in the slicer queue and
    report artifact memory as free;
  - `PrivWrite`, which already protects allocated memory outside the cell;
  - `MemDealloc`, the checkpoint and the observer.
- **Reaper rules for colonies:**
  - redirecting `UpRprIf` and `DownReperIf` to the colony entry;
  - reaping a colony while one of its members is executing (the `ex` rule
    of `reaper()`);
  - the lazy check;
  - disturbances;
  - the `MalReapTol` path.
- **The sandbox:**
  - the whitelist;
  - how the entry and the return are recognized;
  - saving and restoring `is` and the CPU;
  - which bookkeeping hooks are skipped (thread analysis, genebank
    watches);
  - which counters count.
- Events and counters; observer requests and frames (section 6); the
  recording.
- The design of the GUI (section 6).
- The map layout of `gb-E` and `gb-E-sham`.
- **Checkpoint version 5:**
  - colony ids in the world section;
  - a colony section and an artifact section;
  - the larger counter section;
  - versions 1-4 still read.
- Parameters and defaults (section 8); soup files `si-E`, `si-E-sham` and
  `si-E-demo`.
- The case list of `tools/e-check` and the new `tools/compare-exp` cases.
- The demo creatures (step E7).
- Open points, put to the user with AskUserQuestion.

**Exit:** the user approves the sketch.

### E1. Base and the world view

- **`tierra/ecology.c`**, wired as `tierra/world.c` is:
  - the mode, taken from the map;
  - the side tables and hooks;
  - counters, and the soup variables `ColonyMax`, `TakeMax` and `TryMax`;
  - checkpoint version 5.

  `divc`, `lay`, `take` and `try` start as stubs that fail with the error
  flag until their own step. `split` and `join` are V6.02 instructions
  and work from the start.
- **Maps and soup files:** maps `gb-E` and `gb-E-sham`; soup files `si-E`
  and `si-E-sham` at 1M, with `MaxCpuPerCell = 4`, the world W parameters
  of `si-W` and the ancestor `0120aaa`.
- **Observer:**
  - `REQ_WORLD` and `REQ_EMAP` with the world W data: the phase, the
    rewarded set, counts per task and each cell's task mask;
  - `SUB_EVENTS` with its frame format;
  - the recorder (`tierra-observe --record`) keeps the new frames.
- **GUI.** This is the GUI part of W5 (decision D15 of the world plan):
  - zoom and pan of the soup map;
  - colouring by tasks;
  - the phase and the rewarded set in the statistics row;
  - a task strip under the population heatmap;
  - tasks on hover.
- **Tools:**
  - `tools/e-check` with its first cases: the ancestor breeds true in
    `gb-E` and in `gb-E-sham`;
  - `tools/compare-exp` cases `E-anc` and `E-sham-anc`;
  - `tools/tobs.py` reads the new frames.

**Exit:**

- `0120aaa` breeds true in both E maps;
- a 1M world W soup is watched in the GUI with tasks and zoom
  (screenshots);
- all gates pass, GE0 and GER included.

### E2. Threads

- `split` and `join` work in `gb-E`, each with a counter. `REQ_EMAP`
  gives the CPUs of each cell and their instruction pointers.
- **GUI:** the number of CPUs on hover and as a tile; the instruction
  pointers as dots when zoomed in.
- **`tools/e-check` cases:**
  - a two-thread copier, after `0082aaa`;
  - a creature whose second thread computes tasks and then joins;
  - the limit of 4: a fifth `split` fails;
  - the work of one slice per CPU;
  - shared inputs and a shared `out` budget.

**Exit:** the cases pass, and all gates pass with a `compare-exp` case
that has threads.

### E3. Colonies

- **Mechanics:**
  - `divc` and the colony table;
  - merit from the union of the colony's tasks;
  - the single reaper entry and the death of the whole colony;
  - the lazy check of the founder only;
  - the copy of registers;
  - the free daughter of a full colony;
  - the sham;
  - a checkpoint section;
  - events: a member joins, a colony dies.
- **GUI:**
  - colouring by colony;
  - members outlined and linked to the founder;
  - tiles for the number of colonies and their mean size;
  - colony, members and union of tasks on hover.
- **`tools/e-check` cases:**
  - a colony grows to 8, and the ninth daughter is free;
  - members that solve different tasks raise every member's slice;
  - reaping the entry kills every member;
  - members are not lazy, and a lazy founder takes the colony with it;
  - the role register arrives;
  - the sham.

**Exit:** the cases pass, and all gates pass with a colony case in
`compare-exp`.

### E4. Artifacts

- **Mechanics:**
  - `lay` and the artifact table;
  - the reaper entry and the uses;
  - reaping, after which the code stays as dead code;
  - write protection;
  - the sham;
  - a checkpoint section;
  - events: laid, reaped;
  - `REQ_ARTIFACT` for an artifact's code.
- **GUI:**
  - artifacts drawn apart from cells: an outline or hatching in the
    layer's colour, brighter when recently used;
  - layer, size, uses and age on hover;
  - an artifact's code in the genome view.
- **`tools/e-check` cases:**
  - a librarian lays an artifact with a task routine;
  - a borrower calls it and is credited the task, because credit goes to
    the executing cell;
  - no cell can write an artifact, its layer included;
  - an unused artifact rises and is reaped, while a used one stays;
  - its code remains after reaping.

**Exit:** the cases pass, and all gates pass with an artifact case in
`compare-exp`.

### E4b. The layer's gain (ED29)

- **Mechanics:** a per-cell identity, so that an artifact names its layer
  exactly; royalty in `out`; shield in the uses; counts of royalties and
  shields per artifact, in the checkpoint and the `ARTIFACT` frame.
- **`tools/e-check` cases:** librarians are credited NAND, which they
  never compute, while borrowers use their artifacts; every use of an
  artifact whose layer lives shields it; and librarians hold out where
  in E4 they died out.

**Exit:** the cases pass, and all gates pass.

### E5. Messages: `take`

- **Mechanics:** `take` and its sham; the source classes; events with the
  source, the destination, the length and a hash of the code.
- **GUI:** an arc from source to destination for each transfer, coloured
  by the source class (cell, artifact, dead code), fading in about two
  seconds.
- **`tools/e-check` cases:**
  - a taker puts a neighbour's routine into its daughter, and the daughter
    is credited the task;
  - taking from an artifact counts as a use;
  - taking from dead code;
  - never taking from itself;
  - the limit `TakeMax`;
  - a write into another cell is refused;
  - the 70 % rule is unaffected;
  - the sham.

**Exit:** the cases pass, and all gates pass with a `take` case in
`compare-exp`.

### E6. Trial: `try`

- **Mechanics:** the sandbox and its sham; counters for tries and for
  tries with a non-zero mask; events.
- **GUI:** a short flash at the trying cell, green when the mask is not
  zero; tiles for tries and their hit rate.
- **`tools/e-check` cases:**
  - the mask of each of the nine task routines;
  - the echo rule gives 0;
  - every blocked instruction fails and leaves the soup unchanged (hash
    before and after);
  - the `out` budget and the input pointer are unchanged;
  - the step limit and the cost;
  - a nested `try` fails;
  - a tester that takes a routine only after `try` returned a non-zero
    mask;
  - the sham.

**Exit:** the cases pass, and all gates pass with a `try` case in
`compare-exp`.

### E7. Demo and prototype

- **`tools/egen.py`**, built on the routines of `tools/wgen.py`, makes the
  demo creatures:
  - a tissue creature (threads);
  - a colonial creature whose members pick their tasks by the role
    register;
  - a librarian, a borrower, a taker and a tester.
- **`si-E-demo`:** 1M, a short `WorldPeriod` of 200 M so that phases
  change within a session, a cost for genome size (ED30, ED34: `SizDepSlice = 1`,
  `SlicePow = 0.8`), and the demo creatures placed near
  each other.
- A live demo in the GUI for the user, plus a recording
  (`tierra-observe --record`) and screenshots.
- With the user's OK, overnight: a probe of 20 G instructions from
  `0120aaa` in `gb-E` at 1M, with the counters of section 7 at every
  census.
- **`docs/ecology-prototype.md`:** what the GUI shows, the counters of the
  probe, and which new instructions evolution kept. Description only.

**Exit:** the user has watched the demo and accepts the prototype.

### After the prototype

These steps are not planned in detail here:

- W4: world phases shifted across soups;
- W6: the pilot, with E conditions next to W, W-static and W-sham;
- a new track (ED31, ED32): the agora, a shared soup of artifacts with a
  quota per soup, then a tournament of soups, then a fast shared memory
  tier ("RAM"); it starts by checking that multi-soup runs are
  deterministic; its plan is `docs/agora-plan.md`;
- then, with the user, a pre-registered experiment.

## 6. What the prototype shows in the GUI

| what | how | step |
| --- | --- | --- |
| tasks | soup map coloured by credited tasks (own, or the colony's union); a task strip under the heatmap; the phase and the rewarded set in the statistics row | E1 |
| zoom | the mouse wheel zooms the soup map and dragging pans it; at high zoom single instructions are visible | E1 |
| threads | the number of CPUs on hover and as a tile; instruction pointers as dots when zoomed in | E2 |
| colonies | colouring by colony; members outlined and linked to the founder; colony tiles | E3 |
| artifacts | drawn apart from cells, brighter when recently used; details on hover; code in the genome view | E4 |
| transfers | fading arcs from source to destination, coloured by the source class | E5 |
| trials | short flashes at the trying cell; tries and their hit rate as tiles | E6 |

All of it comes from the observer (`REQ_WORLD`, `REQ_EMAP`, `SUB_EVENTS`,
`REQ_ARTIFACT`, `REQ_SOUP`), so recordings replay it. The new requests are opt-in, so
existing clients and G5 see no change.

## 7. Measures

These are descriptive only. They are taken at every census in the probe
of E7, and per soup in the demo:

- CPUs per cell (a histogram);
- colonies: count, sizes, the union of tasks;
- artifacts: count, memory, uses, age when reaped;
- transfers:
  - count by source class, and lengths;
  - whether the taken code later appears in a genotype that is credited a
    task;
- trials: count, and the share with a non-zero mask;
- tasks per cell and per colony;
- the share of executed instructions that run in artifacts or in other
  cells.

None of these is a test. A pilot defines the measures and tests once the
prototype stands.

## 8. Parameters

| name | default | meaning |
| --- | --- | --- |
| `MaxCpuPerCell` | 4 | threads per cell (an existing variable; `si-W` has 16) |
| `ColonyMax` | 8 | members per colony |
| `TakeMax` | 32 | instructions per `take` |
| `TryMax` | 64 | steps per `try`; at most 126 while `is.dib` is 8 bits |
| `WorldPeriod` | 2 G in `si-E`, 200 M in `si-E-demo` | work units per world phase |
| other world W parameters | as in `si-W` | `WorldBits` 18, `WorldOutMax` 16, `WorldMeritMax` 1024, factors 2-32 |

## 9. Machine budget

- **Speed** at 1M with census was 1.36 M instructions per second on
  average in W1: 3.2 M/s early, 1.1 M/s late. A 200 M world phase of the
  demo is therefore about 2-3 minutes of real time.
- **The probe** of 20 G takes about 4-5 hours on one thread, so it runs
  overnight. With the output settings of W1 it would write about 11 GB.
  E7 sets a sparser census and no samples.
- **The GUI at 1M with overlays:** overlays are drawn only for the visible
  part of the zoomed map, and events are capped per poll.

## 10. Risks

| risk | effect | answer |
| --- | --- | --- |
| the sandbox misses a side effect | a `try` changes the soup or the cell, or breaks determinism | a whitelist, not a blacklist; `e-check` compares soup and state before and after; GE0/GER |
| a colony is reaped while one of its members executes | a crash, or a dangling current cell | an explicit rule in E0; cases; debug builds with `-Dhostcheck=true` |
| artifacts are not cells but sit in cell machinery | wrong counts, genebank entries, owner-map answers | representation decided in E0; cases for counts and the owner map |
| costs above 127 | wrong slices and checkpoints | the cost rule of section 4; `TakeMax` and `TryMax` within it |
| `take` becomes cheap copying | lineages build daughters from foreign code | taken code does not count toward the 70 % rule; `TakeMax` |
| threads multiply work | lineages rich in threads take over without doing anything new | `MaxCpuPerCell` 4; watched in the probe |
| union merit makes any colony win | colonies of clones that do nothing new take over | merit comes only from distinct tasks; cap 1024; at most 8 members; watched in the probe |
| interactions: a `try` of artifact code, `take` inside a colony, threads in colonies | untested paths | an interaction matrix in `e-check` |
| the GUI is slow at 1M with overlays | a sluggish view | draw only the visible region; cap events; the map fetch rate is settable |
| evolution ignores the new instructions | the probe shows little | the prototype still stands on the hand-written demo; the probe is a description; the pilot asks the question properly |
| the observer protocol grows | old clients break | new requests only; G5 64 must stay identical |
| checkpoint version 5 | old checkpoints become unreadable | versions 1-4 still read; GR and GS0/GSR on the old cases |

## 11. Decisions

| id | decision | by | date |
| --- | --- | --- | --- |
| ED1 | threads: every CPU runs a full slice (V6.02); `MaxCpuPerCell` 4 | user | 2026-12-08 |
| ED2 | proposal 8 in the first prototype: threads and colonies of cells | user | 2026-12-08 |
| ED3 | artifacts live in the reaper queue like cells; each use moves them down | user | 2026-12-08 |
| ED4 | `take` sources: living cells, artifacts, dead code in free memory | user | 2026-12-08 |
| ED5 | `divc`: the daughter joins the mother's colony with a copy of her registers; in a full colony `divc` acts as `divide` | user | 2026-12-08 |
| ED6 | colony merit: the union of tasks credited to any member during the colony's life | user | 2026-12-08 |
| ED7 | colony fate: one reaper entry; any member's error moves it up, `mal` and divisions move it down; reaping it kills all members | user | 2026-12-08 |
| ED8 | at most 8 members; only the founder is checked for laziness | user | 2026-12-08 |
| ED9 | `take` writes where `movii` may; taken code does not count toward the 70 % rule | user | 2026-12-08 |
| ED10 | `try` returns the mask of all nine tasks whose results appeared, rewarded or not | user | 2026-12-08 |
| ED11 | the demo runs at 1M; the GUI gets zoom and pan | user | 2026-12-08 |
| ED12 | E first. The GUI part of W5 is done in E1; W3's probe runs overnight without new code; W4 and W6 come after the prototype, and W6 gets E conditions | user | 2026-12-08 |
| ED13 | artifact uses: a CPU entering it, a `take` from it, a `try` in it, one place down each; `lay` is neutral for the layer's reaper place and laziness | user (confirmed in E0) | 2026-12-08 |
| ED14 | `take`: outward search that skips the own cell and daughter; `n = min(cx, TakeMax)`; `ax += n`, `cx = n`; error if `n = 0`; cost `1 + n` | user (confirmed in E0) | 2026-12-08 |
| ED15 | `try`: ends on return past its entry or after `TryMax` steps; whitelist; private input pointer; nested `try` fails; cost `1 + steps` | user (confirmed in E0) | 2026-12-08 |
| ED16 | every cell is a colony, of one if alone; colony code runs only when the map names `divc` | user (confirmed in E0) | 2026-12-08 |
| ED17 | shams with map flag `N`; the control for threads is `MaxCpuPerCell = 1` | user (confirmed in E0) | 2026-12-08 |
| ED18 | `gb-E` = `gb-W` with six duplicate slots replaced, each new instruction one bit flip from its relative where possible | user (confirmed in E0) | 2026-12-08 |
| ED19 | the prototype makes no claims; the probe is a description | user (confirmed in E0) | 2026-12-08 |
| ED20 | with E on, the slice is reduced by the largest cost executed in a step by any CPU of the cell (lockstep); one CPU: as before | user | 2026-12-08 |
| ED21 | the division of any member (`divide`, `divc`) resets the founder's lazy count | user | 2026-12-08 |
| ED22 | an artifact is a cell record in the reaper queue and not in the slicer queue; outside `NumCells`, genebank and statistics; no world inputs, no `RanID` draw | user | 2026-12-08 |
| ED23 | `split` at slot 0x2f, `join` at 0x37, both one bit flip from `nopX` | user | 2026-12-08 |
| ED24 | the sham of `take` does everything `take` does except the writes: search, `n`, registers, cost, counters | user | 2026-12-08 |
| ED25 | a colony entry's error count in the reaper queue is the sum of its members' errors; an artifact's is 0 | user | 2026-12-08 |
| ED26 | each colony member has its own world inputs, `out` budget and credited tasks | user | 2026-12-08 |
| ED27 | ED13-ED19 confirmed as worked out in `docs/ecology-sketch.md` | user | 2026-12-08 |
| ED28 | opcodes on the zoomed soup map come from a new opt-in observer request `REQ_SOUP` (`0x0f`, frame `SOUP`, kind 14) for the slots in view | user | 2026-12-09 |
| ED29 | the layer gains from its artifacts (after the E4 demo, where librarians paid for `lay` and died out while borrowers rode free): a task credited to a cell for an `out` executed in an artifact is credited to the artifact's living layer too (royalty), and every use of an artifact also moves the layer's reaper entry one place down (shield); amends ED13; built as step E4b | user | 2026-12-09 |
| ED30 | the E7 demo runs in a changing world (a short `WorldPeriod`) and with a cost for genome size, so that a routine carried in the own genome is no longer free (in every E4/E4b demo private strategies won: the routine inlined, threads, XOR); the form of the size cost is chosen at E7 (candidates: V6.02 `SizDepSlice = 1` with `SlicePow` below 1, or a merit penalty) | user | 2026-12-09 |
| ED31 | after the prototype, a new track (not part of E): a shared soup, the agora, that holds artifacts for every soup of a multi-soup run, with a quota per soup; then a tournament of soups (the weakest replaced by a copy of the best); the determinism of multi-soup runs is checked first | user | 2026-12-09 |
| ED32 | "RAM" in that track is a small fast memory tier shared by the cells (code there costs less per instruction; cells compete for its space), not private memory of a cell (the body sketch stays a separate track) | user | 2026-12-09 |
| ED33 | with an experiment active, `SaveFreq` counts millions of work units, as `alive` does (X3): the periodic save is taken at the end of the slice in which `ExpWork` crosses a multiple of `SaveFreq` million, where a run stopped by `alive` stops. Found by gate GSR with `E-try`: the stopped leg saved at 10 M work units (9.94 M instructions), the uninterrupted one at 10 M instructions, and the extra save left a `.tmp` genebank file for a size that died out later. The old world (no experiment) does not change | user | 2026-12-09 |
| ED34 | the size cost of ED30 is V6.02's `SizDepSlice = 1` with `SlicePow = 0.8` in `si-E-demo`: a cell twice as large gets about 1.74 times the slice, not twice; a parameter only, no new code | user | 2026-12-09 |
| ED35 | `si-E-demo` sets `WorldFactor` to 1 for every task. Trial runs of 450 M (seed 20261209): with the factors of `si-E` the tissue creature (the only one with XOR) filled the soup within 10 M and the library, `take` and `try` died out by 60 M; with NAND 16 colonies and borrowers lasted the whole run and XOR gave way to ANDN after the phase change, but artifacts, `take` and `try` died out by 100 M; with every factor 1 all creatures lived side by side for about 150 M with every E counter moving, then `take-donor` took over | user | 2026-12-09 |
| ED36 | after the multi-soup demo of E7 (3 soups, 1,038 M each: by 300 M evolution had dropped every E instruction and every task, cells shrank from 130 to about 90, and the shifted phases made no visible difference), the ecology of the demo is to be improved with parameters only: stronger rewards (`WorldFactor` 4 to 8), a milder size cost (`SlicePow` 0.9, revising ED34), a faster world (`WorldPeriod` 50 M) and different rewards per soup, tried headless with a probe of the multi-soup run (`tools/e-demo -k N -r BUDGET`); the user watches only the multi-soup GUI demo of the variant chosen. Frequency-dependent rewards and cheaper artifacts were not chosen | user | 2026-12-09 |
| ED37 | the E7 demo uses `WorldFactor` 8 for every task, `SlicePow` 0.9 and `WorldPeriod` 50 M (revising ED34 and ED35). Headless probes, 3 soups of 600 M each (`runs/e7v`): the old settings lost every task and E instruction by 300 M; `WorldFactor` 4 with `SlicePow` 0.9 kept tasks, gave colonies that faded by 300 to 400 M and a wave of `take`/`try` between 200 and 400 M; rewards of 16 for one task per soup made genomes swell to thousands and two of three soups collapse; these settings kept ~70 % of cells doing tasks and ~200 colonies a soup for the whole run, with threads spreading, but `take`, `try` and `lay` rare | user | 2026-12-09 |
| ED38 | after the v4 demo (soups ran 2.3 to 3.1 G; tasks and colonies lived on, but one soup collapsed under genomes of thousands of instructions and `take`, `try` and `lay` stayed rare) two mechanisms, both off by default: (B5) tasks as a resource, an Avida-style pool per task that refills with `WorldInflow` full bonuses per million work units up to `WorldPoolMax`; a cell first credited with a task rewarded in the current phase takes a = min(1, R / `WorldTakeDiv`), and its factor for the task is 1 + (F - 1) a for its life; an unrewarded task takes nothing and gives 1; a colony counts each task with the largest factor among its members; demo defaults 200, 1000, 100. (B6) an instruction executed inside an artifact costs its work units and slice only on every `ArtDiscount`-th executed instruction of the soup (by `InstExe`), otherwise nothing; demo default 4 | user | 2026-12-10 |
| ED39 | after the first demo with pools (3 soups, ~740 M each): cells were credited NOT and NAND about 180 times per million work units, under the inflow of 200, so the pools stayed nearly full and had almost no effect; the demo inflow becomes 50. Soup b collapsed again from genome bloat (genomes of 136,823; a giant's `mal` reaps dozens of small cells): a new parameter `MaxCellSize`, off by default, makes `mal` refuse a daughter larger; the demo uses 2000 (about ten times the size then). The same soup then stopped on a bug from E3 (a colony that is the whole reaper queue reaped with the cell in whose `mal` the reaper ran; fixed without a decision, as V6.02 behaves for a single cell). The second demo stopped after ~600 M on a V6.02 division by 0 in `DeletionInst`, frequent once `MaxCellSize` made the `mal` of growing operators fail; operators that would pass `MaxCellSize` are refused and the operators guard an empty daughter | user | 2026-12-10 |
| ED40 | the third demo (3 soups, 1.7 to 2.2 G, no crash): tasks spread (one soup: XOR 78 k, ANDN 59 k, ORN 45 k credits, threads in 81 % of genotypes; another: `try` in 57 %), but genomes grew to the cap (mean 1,100 to 1,900), 400 to 700 cells were left and births fell to 25 to 90 per million; artifacts died out (`lay` 7 to 49). Merit, a product of factors 8 up to `WorldMeritMax` 1024, gave a giant slices of over 600,000; the demo caps merit at 64 (`WorldMeritMax`, existing), so that a larger genome with more tasks pays less | user | 2026-12-10 |

## 12. Relation to other work

- **World W** (`docs/world-plan.md`). W0-W2 are done. Decision D15 there
  records ED12: the GUI part of W5 moves into E1, W3's probe can run on
  any night, and W4 and W6 follow the E prototype.
- **S1-SI1** stays paused (D8 of the world plan).
- **The body sketch** (`docs/body-sketch.md`, branch `fedora-build`) is a
  separate track and is not touched. Bodies are private memory outside
  the soup that dies with its owner. Artifacts are public code in the
  soup that outlives the cell that laid it.

## 13. Progress log

| step | state | date | commit | note |
| --- | --- | --- | --- | --- |
| plan | written | 2026-12-08 | | this file; ED1-ED12 decided by the user |
| E0 | done | 2026-12-08 | 0669f94 | `docs/ecology-sketch.md` approved by the user; Q1-Q8 answered (ED20-ED27) |
| E1 | done | 2026-12-09 | 44225a0 | `ecology.c`, checkpoint v5, `gb-E`/`gb-E-sham`, `si-E`/`si-E-sham`, `REQ_WORLD`/`REQ_EMAP`/`SUB_EVENTS`/`REQ_SOUP` (ED28), GUI zoom and tasks; G3 8/8, G1 17, GR 2, G5 64, GS0/GSR 20/20 (GE0/GER), s1a-check, w-check, e-check 4/4 pass |
| E2 | done | 2026-12-09 | 9a0f40b | `split`/`join` counters, largest-cost step (ED20), `tools/egen.py`, GUI CPU tile and IP dots; e-check 10/10 (thread-max 3.002 splits per cycle at 4 CPUs, thread-work share 0.510); `thread-cost` moved to E5; G3 8/8, G1 17, GR 2, G5 64, GS0/GSR 22/22 (`E-thread` included), s1a-check, w-check pass |
| E3 | done | 2026-12-09 | 6986aa3 | `divc`, one reaper entry per colony (`EcoReapColony`), founder-only laziness, union merit, checkpoint queue check, GUI by colony and Colonies tile; e-check 16/16 (colony-grow largest 8, colony-reap 325 deaths / 1424 cells and resume, colony-role 59 of 66 colonies with both roles, colony-union 0 mismatches, colony-lazy 1 death of 2 cells, colony-sham 0); G3 8/8, G1 17, GR 2, G5 64, GS0/GSR 24/24 (`E-colony` included), s1a-check, w-check pass |
| E4 | done | 2026-12-09 | 4e7e5f4 | `lay` (record outside `NumCells`, no draws), artifact reaper entries and uses, reaping with the code kept, sham, checkpoint map rebuild and check, events laid/reaped, `REQ_ARTIFACT` (with the hash when laid), `EMAP` work units, GUI hatching, hover and code view; e-check 21/21 (art-call 86 lays, 1164 uses, NAND only; art-count 449 artifacts seen, none in the owner map; art-life median life 638k with >= 10 uses vs 452k unused, 592 of 592 reaped codes kept, resume with 278 artifacts; art-write 549 read, 0 changed; art-sham 0 artifacts); G3 8/8, G1 17, GR 2, G5 64, GS0/GSR 26/26 (`E-art` included), s1a-check, w-check pass |
| E4b | done | 2026-12-09 | 43625c3 | ED29: royalty and shield for the living layer, cell identities, ecology checkpoint tail, `ARTIFACT` with royalties, shields and layer; G3 8/8, G1 17, GR 2, G5 64, GS0/GSR 26/26, s1a-check, w-check, e-check 22/22 pass. Demo (1M, seed 20261209, 1,308 M): librarians held out longer than in E4 (lineage 65 genotypes, top 1,194, vs 20 and 554) and a librarian lineage that put the routine in its own genome and turned `lay` into `divide` won; no library copy or used artifact at the end |
| E5 | done | 2026-12-09 | 9e09c3c | `take` and sham (source classes cell, artifact, dead code; artifact use; ED9 70 % rule), transfer events, GUI arcs, checkpoint v6 with `AgeSum` (K4, found by GSR with `E-take`); `flaw()` drawn once outside `mo()`/`ad()` (a double draw gave `re[-1]`); e-check 31/31 (take-copy 1,199 takes, fed daughters credited NAND, takers and donors never; take-art 136 from artifacts, all uses; take-wild 1,063 refused in another cell; take-70 2 cells at most vs 23 for the control; take-self 0 of 999; thread-cost takers 0 vs 267 idlers at `TakeMax` 32, 65 vs 223 at 1); valgrind clean on `E-take`; G3 8/8, G1 17, GR 2, G5 64, GS0/GSR 28/28 (`E-take` included), s1a-check, w-check pass |
| E6 | done | 2026-12-09 | c9f2817 | `try` and sham (sandbox on the cell's CPU, whitelist by execute function, private input, `out` against all nine tasks via `WorldMatch`, `RateFlaw`/`WatchTem` off for the trial), trial events (cell address as fifth field), GUI rings and Trials tile; `SaveFreq` in work units with an experiment (ED33, found by GSR with `E-try`); e-check 39/39 (try-mask 3,154 of 3,217 trials exact, the rest a `1000` in code being written; try-blocked 13 steps a trial, soup and stream unchanged; try-limit work beyond `TryMax + 2` 9; try-tester 192 takes, 0 after a mask 0; try-sham 646 trials all sham, no takes, same steps; try-art 729 trials in artifacts; matrix every E counter moved); G3 8/8, G1 17, GR 2, G5 64, GS0/GSR 30/30 (`E-try` included), s1a-check, w-check pass |
| E7 | done | 2026-12-10 | c26590f | demo and prototype: `tools/e-demo` (multi-soup ring, headless probe), observer frame queues per class, GUI live coalescing; ED33-ED40: `SaveFreq` in work units, demo settings (`WorldFactor` 8, `SlicePow` 0.9, `WorldPeriod` 50 M, `WorldMeritMax` 64), task pools (`WorldInflow` 50, checkpoint `WPOL`), `ArtDiscount` 4, `MaxCellSize` 2000; fixes: colony self-reaping in `mal` (lost memory, checkpoint memory check) and division by 0 in the birth operators (V6.02); `docs/ecology-prototype.md`; accepted run `runs/e7-multi-merit64` (3 soups x 3.1 G, ~900 cells, genomes ~750, AND/ORN/ANDN kept, `lay` in 66-78 % of genotypes); e-check 44/44, G3 8/8, G1 17, GR 2, G5 64, GS0/GSR 32/32, s1a-check, w-check pass; the 20 G probe not run (optional) |
