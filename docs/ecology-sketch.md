# Ecology E: design (step E0)

The design of extension E, the plan of `docs/ecology-plan.md`. It states
what the simulator does, exactly enough to implement and test. World W
(`docs/world-sketch.md`) is the base; E changes none of it. Values marked
*default* are parameters of the soup file. Points marked **(Qn)** were
open in the draft and were decided by the user on 2026-12-08; section 17
lists the answers.

## Contents

1. Mode and activation
2. Processor E: the opcode map
3. State: side tables and records
4. Threads: `split` and `join`
5. Slice cost with several CPUs
6. Colonies: `divc`
7. The reaper with colonies and artifacts
8. Artifacts: `lay`
9. Uses of an artifact
10. Messages: `take`
11. Trial: `try`
12. Shams
13. Checkpoint version 5
14. Observer, recording, GUI
15. Parameters and soup files
16. Tests, gates and the demo
17. Decisions of the review

## 1. Mode and activation

E is on (`EcoOn`) when the opcode map names `divc`, `lay`, `take` or
`try`, in the same way as world W is on when the map names `inp` or
`out`. `split` and `join` alone do not turn E on: they are V6.02
instructions, and the reference case `R1-si8` (map `gb8`) must stay as it
is.

`EcoInit` runs from `ExpInit` after `WorldInit` and sets:

| flag | on when |
| --- | --- |
| `EcoOn` | the map names `divc`, `lay`, `take` or `try` |
| `EcoColonies` | the map names `divc` without flag `N` |
| `EcoArtifacts` | the map names `lay` without flag `N` |

E requires world W: `EcoOn` without `WorldOn` stops the simulator at
start (error 624). E implies the experiment framework (work units,
experiment stream, experiment section), as world W does.

With `EcoOn` false nothing of this document runs: no state is kept, no
random number is drawn, no code path of V6.02 or of world W changes. Every
hook in existing code is behind `if (EcoOn)`, `if (EcoColonies)` or
`if (EcoArtifacts)`, and the existing code under the `else` is left as it
is. So G1, GR, G5, GS0/GSR and the GW cases do not change.

ED16 is implemented by the flags: every cell is a colony (of one, when
alone) only with `EcoColonies`; in the sham map, where `divc` acts as
`divide`, no colony code runs.

## 2. Processor E: the opcode map

`gb-E/opcode.map` is `gb-W/opcode.map` with six duplicate slots
replaced (ED18). `gb-E-sham/opcode.map` is the same map with flag `N` on
`divc`, `lay`, `take`, `try` and `out`.

| slot | in `gb-W` | in `gb-E` | relative, one bit flip away |
| --- | --- | --- | --- |
| 0x2f | `pushD` (dup of 0x0f) | `split` (regs `dd`, decode `dec1d1s`) | `nopX` 0x27 (bit 3) **(Q4)** |
| 0x36 | `call` (dup of 0x16) | `try` (decode `ptry`) | `call` 0x16 (bit 5) |
| 0x37 | `ret` (dup of 0x17) | `join` (decode `pnop`) | `nopX` 0x27 (bit 4), `ret` 0x17 (bit 5) **(Q4)** |
| 0x3a | `movii` (dup of 0x1a) | `take` (regs `ac`, decode `ptake`) | `movii` 0x1a (bit 5) |
| 0x3e | `mal` (dup of 0x1e) | `lay` (decode `pnop`) | `mal` 0x1e (bit 5) |
| 0x3f | `divide` (dup of 0x1f) | `divc` (regs `ac`, decode `dec2s`, no flag `C`) | `divide` 0x1f (bit 5) |

Slots 0x00-0x27 and the other duplicates stay as in `gb-W`, so the
ancestor `0120aaa`, which uses only slots below 0x28, means the same in
`gb-E`. Its 40 `nopX` are each one bit flip from `split` and `join`, as
from `inp`, `out` and `add`; `movii`, `call`, `mal` and `divide` are one
flip from their E relatives.

**Cost.** The cycle field of every new entry is 1. `take` and `try`
replace it at execution by their cost (sections 10, 11), which stays at
most 127 (`is.dib` is 8 bits and the checkpoint stores it as a signed
byte).

**New mnemonics.** `MnId` gains `MN_divc`, `MN_lay`, `MN_take` and
`MN_try`; `MnLookup` (`genio.c`) knows them; `idt[]` (`soup_in.h`) gets
their entries after the world W entries. `MN_split` and `MN_join` exist.

## 3. State: side tables and records

`struct cell` keeps its 528 bytes. E state lives in a side table indexed
by the cell slot `k = a * CelArSiz + i`, as world W's `WCell`:

```c
typedef struct
{   uint8_t  kind;        /* 0 none, 1 cell, 2 artifact */
    uint8_t  nmem;        /* founder: members, itself included */
    uint16_t uni;         /* founder: union of the colony's tasks */
    uint32_t colony;      /* cell: slot of its colony's founder, plus 1 */
    uint32_t serial;      /* founder: colony serial number; artifact: its
                             serial number (for display only) */
    uint32_t mem[16];     /* founder: member slots in order of joining,
                             mem[0] is the founder */
    /* artifact only */
    uint32_t uses;        /* uses so far (section 9) */
    uint64_t laid;        /* ExpWork when laid */
    uint64_t lastuse;     /* ExpWork of the last use, laid if none */
    int32_t  lsize;       /* genotype of the layer: size, */
    int8_t   llabel[4];   /* and label */
    uint32_t hash;        /* FNV-1a 32 of the artifact's code when laid */
} ECell;
```

- **Kinds.** `kind = 1` for every cell born while E is on. `kind = 2`
  marks a cell record that holds an artifact (section 8).
- **Where it is set.** `GetFreeCell` calls `EcoBirth(a, i)` after
  `WorldBirth`. `EcoBirth` writes `kind = 1` and makes the cell the
  founder of a new colony of one (`colony = k + 1`, `nmem = 1`,
  `mem[0] = k`, `uni = 0`, the next serial). `divc` then moves the
  daughter into the mother's colony (section 6). As in world W no death
  hook is needed for cells: a dead record is never read, and the next
  birth in its slot rewrites it. Artifact records are cleared when the
  artifact is reaped (section 8).
- **The colony** is identified by its founder's slot. The founder never
  outlives its colony and the colony never outlives its founder
  (section 7), so the key is stable for the colony's life. The serial
  number exists only so that observers can tell colonies apart over time.
- **The artifact map.** `amap`, one `int32_t` per soup slot: 0, or the
  slot of the artifact record plus 1. 4 MB at 1M. It is set at `lay` and
  cleared when the artifact is reaped, and rebuilt from the records after
  a checkpoint is read. It answers "which artifact, if any, holds address
  x" in one lookup (sections 9, 10, 11).
- **Counts.** `NumCells` counts cells only, as now. `ArtNum` counts
  artifact records. `ReapLen`, the number of entries in the reaper queue,
  is kept with E on: cells that are not colony members other than the
  founder, plus artifacts.

`ColonyMax` may not exceed 16, the size of `mem`.

## 4. Threads: `split` and `join`

Unchanged V6.02 instructions (ED1, ED2):

- `split` (`dec1d1s`, regs `dd`): a new CPU, a copy of the current one,
  starts at the next instruction; the current CPU gets `dx = 2s` and the
  new one `dx = 2s + 1`, where `s` was `dx`. With `MaxCpuPerCell` CPUs
  already, `split` fails with the error flag.
- `join` (`pnop`): a CPU other than CPU 0 ends; CPU 0 waits at `join`
  (does not advance) until it is the only CPU.
- Each CPU of a cell executes one instruction per step of the slice, so
  a cell with `n` CPUs does `n` times the work of a cell with one
  (V6.02, ED1). `ExpWork` counts every CPU's work.
- The CPUs of a cell share the cell's world state: the inputs, the input
  pointer, the `out` budget, the credited tasks and the merit. Nothing
  new is needed: world state belongs to the cell.
- `d.repinst`, the count behind the lazy check, grows with every CPU's
  instructions (V6.02). A cell whose extra threads do not help it
  reproduce becomes lazy sooner.
- **Counters:** `EXP_SPLIT` (successful splits), `EXP_JOIN` (CPUs ended
  by `join`).

`csync`, `halt`, `getregs` and the other multi-CPU instructions of set 8
are not in `gb-E`.

## 5. Slice cost with several CPUs

`TimeSlice` executes one instruction per CPU per step and then subtracts
`is.dib` from the slice, the cost of the last instruction executed in the
step (CPU 0's). With every cost 1, as in V6.02 and world W, this is one
unit per step. With the variable costs of `take` and `try` (up to 33 and
65), a CPU other than CPU 0 could take and try at the price of one unit.

**(Q1)** With `EcoOn`, the slice is reduced by the **largest cost
executed in the step** by any CPU of the cell. The CPUs run in lockstep:
a step lasts as long as its slowest instruction. With one CPU this is the
old rule. `ExpWork`, `d.inst` and `d.repinst` still add each
instruction's own cost. The largest cost is a local of `TimeSlice`; no
checkpoint is written inside a step that a resumed run continues from
(runs stop between slices), so it is not saved.

Without E, `TimeSlice` is unchanged.

## 6. Colonies: `divc`

`divc` (`dec2s`, regs `ac`, no flag `C`; ED5) runs `divide` with mode 2
(split cells) and eject address 0 (it never ships a daughter, nor
emigrates one; a daughter that joins makes no `EjectRate` draw, a free
one makes it as with `divide`). All checks
of `divide` apply unchanged: daughter size, `MinGenMemSiz`, and the 70 %
copy rule. If they fail, `divc` fails as `divide` does. If they pass:

1. **The daughter is born** through the code of `divide` (`GetFreeCell`,
   which draws her world inputs, then `DivideBookeep`, genebank, birth
   event). The daughter's CPU gets a copy of the mother's registers
   (`ax`..`dx`, and `ex`, `fx`), because the entry has no flag `C`. Her
   instruction pointer starts at her first instruction, as with `divide`.
2. **If the mother's colony has fewer than `ColonyMax` members**, the
   daughter joins it:
   - she enters the slicer queue, but **not** the reaper queue;
   - `colony` of her record is the founder's; she is appended to the
     founder's `mem`, `nmem` grows;
   - `EXP_DIVCJOIN` counts, and the event "joined" (section 14) is sent.
3. **If the colony is full**, the daughter founds a new colony of one:
   she enters both queues, exactly as the daughter of `divide`.
   `EXP_DIVCFULL` counts.
4. **The colony's entry moves down** as for `divide` (ED7, section 7).
5. `EXP_DIVC` counts every successful `divc`.

`divide` by a member works as always: the daughter is a free cell and a
colony of one. A member's daughter never joins through `divide`.

**Each member is a cell** with its own genome, CPUs, world inputs (drawn
at her birth, in general position), input pointer, `out` budget and
credited tasks **(Q7)**.

**Merit (ED6).** The colony's union `uni` is the set of tasks credited to
any member while the colony exists: `out` credits the tasks to the member
(`WorldCheck`, unchanged) and `EcoCredit` adds them to the founder's
`uni`. With `EcoColonies`, `WorldMerit` of any member is the product of
the factors over `uni & rewarded`, capped at `WorldMeritMax`. A colony of
one has `uni` equal to the cell's own credited tasks, so its merit is the
world W merit. In the sham map (`out` with flag `N`) merit stays 1, as in
world W.

**Laziness (ED8).** Only the founder is lazy-checked. In `SlicerQueue`
and `RanSlicerQueue` the lazy loop does not reap a cell that is a member
but not the founder; such a cell ends the loop as a non-lazy cell would.
**(Q2)** The founder's counter `d.repinst` is reset not only by its own
division but by the division of any member (`divide`, `divc`, and `divc`
acting as `divide`): the colony reproduces through any member. A
member's own `d.repinst` is reset by its own divisions as always, but
never checked. `lay` resets nothing (ED13).

**Reaping a member alone.** It does not happen in `gb-E`: members are not
in the reaper queue, are never lazy, and `halt`, ejection and migration
are not in use. If a member's last CPU halts in another map, the whole
colony is reaped.

**Counters:** `EXP_DIVC`, `EXP_DIVCJOIN`, `EXP_DIVCFULL`, `EXP_COLDEATH`
(colonies of two or more that died), `EXP_COLDEAD` (the cells that died
in them, founders included).

**As built (E3).** `ReapCell` of any cell of a colony of two or more
calls `EcoReapColony`, which reaps the whole colony; so every path that
reaps a cell (`reaper()`, the lazy check, a disturbance, `halt`) takes
the colony. A joining daughter's colony of one, made by `EcoBirth`, is
undone, its serial too, so serials count colonies that kept a cell of
their own.

## 7. The reaper with colonies and artifacts

With E on, the reaper queue holds one entry per colony (its founder) and
one per artifact. Every place where V6.02 moves, picks or reaps an entry
has an E version, used only with `EcoOn`:

- **The entry of a cell.** `EcoEntry(cp)` is the founder of `cp`'s colony
  (`cp` itself for a colony of one and for an artifact).
- **Errors (ED7).** In `SystemWork`, a member's error adds 1 to the
  member's `d.flags` and calls `UpRprIf` on the colony's entry. The
  **error count of an entry** is the sum of `d.flags` over the colony's
  members (the cell's own `d.flags` for a colony of one); an artifact's
  is 0 **(Q6)**. `UpRprIf` and `DownReperIf` compare entries by this
  count, the moved entry's and its neighbour's.
- **Moving down (ED7).** `mal`, `divide` and `divc` of any member call
  `DownReperIf` on the colony's entry.
- **The size of the queue.** Where `reaper()` uses `NumCells` to bound or
  size a walk of the queue (`ReapRndProp * NumCells`, the `i > NumCells`
  guard of the `MalReapTol` walk), the E version uses `ReapLen`. The
  guard `NumCells <= NumCellsMin` (nothing is reaped) stays on cells.
- **`MalReapTol`.** An entry qualifies when any memory of the entry lies
  within `MalLimit` of the suggested address: the `mm` or `md` of any
  member of a colony, the `mm` of an artifact.
- **The executing cell (`ex`).** V6.02 does not reap the cell that is
  executing: if the chosen entry is `ce`, it takes the next entry (or the
  previous one at the top). With E the test is whether `ce` belongs to
  the chosen entry's colony. If the queue has one entry only, it is
  reaped anyway, as V6.02 does.
- **Reaping a colony (ED7).** When `reaper()`, a disturbance or the lazy
  check reaps a colony's entry, every member dies. `EcoReapColony`
  reaps the members with `ReapCell` in the order of `mem`, except that
  the founder comes last, and `ce`, if it is a member, after all others:
  then the V6.02 handling of reaping `ce` (stop the slice, step the
  slicer back) happens once, at the end, with the queues already free of
  the other members. Each `ReapCell` frees the member's memory (and its
  unfinished daughter), takes it out of the slicer queue and does the
  genebank's death bookkeeping. The event "colony died" carries the
  serial, the size, `uni` and the cause.
- **Disturbances** (`ReapCheck`) reap `t` entries with `reaper(0, ...)`,
  colonies and artifacts included. `t` is still computed from
  `NumCells`. Off in every E soup file (`DistFreq < 0`).
- **An artifact's place.** An artifact has 0 errors. A cell with errors
  rises past it; a cell moves down past it only with 0 errors (V6.02
  rules with the counts above).
- **The death of the soup.** When the last cell dies, V6.02 resets the
  memory and every record (`ReapBookeep`). E clears its side table,
  `amap`, `ArtNum` and `ReapLen` with it; remaining artifacts vanish.

## 8. Artifacts: `lay`

`lay` (`pnop`, no registers) turns the mother's daughter block into an
artifact:

1. **Checks**, those of `divide`: the daughter block exists, `md.s >=
   MinCellSize`, the copied extent `MovOffMax - MovOffMin + 1 >=
   MinGenMemSiz` and `>= md.s * MovPropThrDiv`, and `mov_daught >= md.s *
   MovPropThrDiv` (70 %, ED13). `lay` also fails if a daughter cell
   record already exists for the block (`divide` modes 0 and 1, which no
   E map has). Failure: error flag, nothing changes.
2. **The record.** `EcoArtRecord` takes a free cell record as
   `GetFreeCell` does, but: it counts `ArtNum` instead of `NumCells`
   (the capacity check uses `NumCells + ArtNum`), it does not call
   `WorldBirth` or `EcoBirth` (no world inputs, no draws), and it sets up
   the record with `InitCellQuiet`, which is `InitCell` without the draw
   of `d.RanID` from the simulator's generator (`RanID = 0`). The record
   gets `ld = 1`, `mm` = the daughter block, `md` empty, one CPU that
   never runs, `kind = 2`, the layer's genotype, `laid = lastuse =
   ExpWork`, `uses = 0` and the hash.
3. **Queues.** The artifact enters the reaper queue at the bottom
   (`EntBotReaper`), like a newborn cell (ED3), and **not** the slicer
   queue. It is therefore not in the owner map (`hostmap.c`): `WhoIs`
   and `HostMapFind` report its memory as free, as for any record outside
   the slicer queue. `amap` marks it.
4. **The layer.** Its `md` is cleared (`md.s = md.p = 0`,
   `HostMapSync`), and `mov_daught`, `MovOffMin`, `MovOffMax` are reset,
   as after a division. Its place in the reaper queue, `d.repinst` (the
   lazy count), `fecundity` and the genebank do not change (ED13).
5. **Counters and event:** `EXP_LAY`; the event "laid" (section 14).

**What an artifact is not.** It does not count in `NumCells`, the
population statistics, `AverageSize`, `RepInst` or the genebank; it is
not a genotype and has no world inputs (ED3). Loops over cell records
that compute these skip records with `kind = 2`: `CalcAverages`,
`MkGBFromSoup`, `VerifyGB` (`rambank.c`), the genome rebuild after a
load (`tsetup.c`) and the genebank reset (`frontend.c`).
`CellsGarbageCollect` counts an artifact record as in use, so the cell
array that holds it is kept.

**Write protection.** The artifact's memory is allocated in the memory
tree but belongs to no cell, so `PrivWrite` takes it as another
creature's memory (`MemModeProt`, write bit set in every E soup file): no
cell can write it, the layer included. Every write path of the simulator
goes through `PrivWrite` (`movii`, `movix`, `take`; `WRITEPROT` is always
defined). Mutations (cosmic rays, `mutate`) can hit it, as any soup slot.

**Execution and reading.** Any CPU can execute in it (no `EXECPROT`) and
any instruction can read it (no `READPROT`). Credit for a task goes to
the cell whose CPU executes the `out`, wherever the code lies.

**Reaping.** When the reaper takes an artifact, `EcoReapArtifact`:
`MemDealloc` and `InitDeadMem(DeadMemInit)` as for a cell (every E soup
file has `DeadMemInit = 0`, so the code stays as dead code); out of the
reaper queue; `amap` cleared; `InitCellQuiet`; `ArtNum` down; the event
"reaped" with the uses and the age. No genebank bookkeeping, no
`DeathNum`. `EXP_ARTREAP` counts.

## 9. Uses of an artifact

A use (ED13) moves the artifact down the reaper queue by one place
(`DownReaper`, unconditional) and sets `lastuse = ExpWork`. Uses are:

- **Entering.** After every instruction a CPU executes (in
  `SystemWork`, with `EcoArtifacts`), if `amap` at the new instruction
  pointer names an artifact and `amap` at the old one (`is.oip`) does
  not name the same artifact, that artifact is used. This covers calls,
  jumps, returns into it and running into it from adjacent memory.
- **`take`** whose source template lies in an artifact.
- **`try`** whose target lies in an artifact. Steps inside the sandbox are
  not further uses.

`EXP_ARTUSE` counts uses. Uses send no event; the artifact's `uses` and
`lastuse` are in the `EMAP` frame.

**As built (E4).**

- `lay` makes the checks of `divide` (with `PLOIDY` in the threshold, as
  `divide` has it); `DivSameSiz` and `DivSameGen` do not apply. The sham
  frees the block with `MemDealloc` and `InitDeadMem`, so its code stays
  as dead code too.
- The record (`artrecord` in `ecology.c`, the sketch's `EcoArtRecord`)
  keeps `d.gen` at `---` and `d.gi` at -1: the layer's genotype is only in
  the ecology record (`lsize`, `llabel`), so the genebank and
  `MutBookeep` never take the artifact for a genotype. A world W record
  left in the slot by a former cell is marked unused, so the `WRLD`
  section skips the artifact. `InitCell` skips the `RanID` draw while
  `EcoQuiet` is set.
- A use is counted only when the CPU that ran the instruction is still
  the cell's active CPU (`join` can change it).
- When the whole soup dies (the last cell is reaped), V6.02 clears every
  record: artifacts left go with them, without the "reaped" event.
- The checkpoint check also counts the artifact records against
  `ArtNum` and the map, and checks that each artifact's memory is marked
  for it in `amap` and that it has code and no daughter block.
- What `tools/e-check` showed besides the cases: a borrower whose `call`
  finds the template 1000 in dead code that a later block partly covered
  runs whatever follows; now and then that is the dead prologue of a
  librarian, and the borrower lays a block of what it copied (68 of 549
  artifacts read in `art-write`, 60 of them not the library). And a
  librarian's call of its own copy procedure can find the template in
  dead code right before an artifact, which is then used (10 of 748
  reaped artifacts in a soup of librarians alone). Both are the design
  at work, not exceptions to it.

**The layer's gain (ED29, step E4b).** The E4 demo showed `lay` as a
pure cost: librarians died out, borrowers rode free, and the library
moved into hosts' own genomes. ED29 amends ED13:

- **Royalty.** In `out`, when the instruction (`is.oip`) lies in an
  artifact whose layer lives and the cell is credited tasks, the layer's
  world record gets the same tasks (`done`), and so does its colony's
  union (`EcoCredit`). The task counters (`EXP_TASK0`...) count first
  credits of `WorldCheck` only, so royalties are not in them; each
  artifact counts its royalties (tasks, one per bit).
- **Shield.** Each use (above) also calls `DownReaper` on the layer's
  reaper entry (`EcoEntry`: the founder in a colony) while the layer
  lives, and counts a shield.
- **The living layer.** `EcoBirth` gives every cell record an identity
  (`id`, from a counter that only grows); `lay` keeps the layer's slot
  and identity in the artifact. The layer lives while that slot holds a
  live cell record of kind 1 with that identity.

## 10. Messages: `take`

`take` (`ptake`, regs `ac`; ED4, ED9, ED14) copies code that follows a
template elsewhere in the soup to `[ax]`.

**Decode (`ptake`).** As `decadr`: the template is the run of `nop0` and
`nop1` after `take` (size `s`); the search starts at `ip + s + 1`
forward and `ip - 1` backward, with limit `Search_limit`, outward; the
registers of the map field (`ax` destination, `cx` count) are read with
`flaw()` as in `decadr`. The IP advances past the template (`s + 1`).

**Execution.**

1. No template (`s = 0`): error flag, cost 1.
2. **Search.** Outward, as `ctemplate` with mode `o` (forward preferred
   when both directions match at the same distance, with the `flaw()` on
   the found address), except that a candidate whose first instruction
   lies in the cell's own memory `mm` or its daughter `md` does not match
   (ED14). Not found: error flag, cost 1. The source `src` is the address
   after the found template.
3. **Source class**, from the template's first instruction: an artifact
   (`amap`), a living cell (`HostMapFind` type 1 or 2), else dead code
   (free memory).
4. **Copy.** `n0 = min(cx, TakeMax)`; if `cx <= 0`, `n0 = 0`. The
   instructions `src`, `src + 1`, ... are copied to `ax`, `ax + 1`, ...
   (addresses wrapped with `ad`) one by one under the rules of `movii`:
   the destination must be writable for the cell (`PrivWrite`) and
   different from the source. The copy **stops at the first refused
   slot**; `n` is the number copied. Copy mutation applies to each copied
   instruction as for `movii` (off in every E soup file). The genebank
   sees a change of a living genome as for `movii` (`MutBookeep`), and
   the thread-analysis and watch hooks of `MovCopy` run.
5. **The 70 % rule (ED9).** Copies into the own daughter extend
   `MovOffMin` and `MovOffMax`, so the daughter's genome includes taken
   code, but do **not** add to `mov_daught`, the count of the 70 % rule.
   A daughter can be divided only if at least 70 % of her size was
   copied by `movii`/`movix`.
6. **Result.** `ax += n`, `cx = n`; error flag if `n = 0`, flags clear
   otherwise. Cost `1 + n` (at most 33 with `TakeMax` 32).
7. A source in an artifact is a use (section 9).
8. **Counters and event:** `EXP_TAKE` (executions that found a source),
   `EXP_TAKEN` (instructions copied), `EXP_TAKECELL`, `EXP_TAKEART`,
   `EXP_TAKEDEAD` (by source class); the event "transfer" with source,
   destination, `n`, class and the FNV-1a 32 hash of the copied code.

`take` can write into the own genome, the own daughter and free memory;
never into another cell or an artifact (`PrivWrite`).

**As built (E5).**

- `ptake` draws each register's `flaw()` once, before `mo()`; the
  address found gets its `flaw()` once, before `ad()`. Both macros
  evaluate their argument more than once, and a second draw there gave a
  register outside the CPU (`re[-1]`) and heap corruption in the first
  `E-take` runs.
- The event "transfer" is sent for every `take` that found a source,
  also when nothing was copied (`n = 0`, the first slot refused), so the
  GUI and `tools/e-check` see refused takes.
- Step 5 extends `MovOffMin` and `MovOffMax` only once `movii` has
  written into the daughter (`mov_daught` > 0); before that they may
  hold the last daughter's extent. A daughter must be begun by `movii`.
- Each written slot gets the copy mutation, the thread-analysis and
  watch hooks and the genebank bookkeeping of `MovCopy`, as step 4 says;
  a write into the own daughter is left to `divide`, as for `movii`.
- `thread-cost`, in `gb-E-sham`: cells whose second CPU takes 32 for
  ever (`thread-take`, cost 33 a step) against cells whose second CPU
  loops at cost 1 (`thread-idle`), in one soup for 1 M work units. With
  `TakeMax` 32 the takers died out (0 against 267); with `TakeMax` 1
  (cost 2) they held 65 against 223.
- `gb-E` is unchanged: `take` sits at slot 0x3a since E1.

## 11. Trial: `try`

`try` (`ptry`; ED10, ED15) runs code in a sandbox and returns in `cx`
the mask of the tasks whose results the code offered with `out`.

**Decode (`ptry`).** As `ptcall` for `call`: the template follows `try`;
the search is outward from the template, with limit `Search_limit`, and
may find the template in the own genome, another cell, an artifact or
dead code. The IP advances past the template.

**Execution.**

1. No template, or no complement found: error flag, cost 1, `cx`
   unchanged.
2. **Entry.** The address after the found template. If it lies in an
   artifact, that is a use (section 9).
3. **The sandbox.** The CPU (registers, stack and stack pointer, flags,
   the call bookkeeping fields) and the decode state `is` are saved. The
   CPU's IP is set to the entry. Then, for at most `TryMax` steps:
   - fetch and decode the instruction at the IP (the decode function of
     its map entry; decoders read only);
   - if its execute function is on the whitelist, execute it, then
     advance the IP by `is.iip` as `IncrementIp` does;
   - otherwise set the error flag of the sandbox CPU, do not execute it,
     and advance the IP by `is.iip` as decoded.
4. **The whitelist** (by execute function, so every map entry with that
   function): `nop` (`nop0`, `nop1`, `nopX`), `not0`, `shl`, `shr`,
   `movdd` (`zero`, `movDC`, `movBA`), `skip` (`ifz`), `math`
   (`subCAB`, `subAAC`, `incA`, `incB`, `decC`, `incC`), `add`, `nand`,
   `push`, `pop` (including `ret`), `adr` (`jmpo`, `jmpb`, `adro`,
   `adrb`, `adrf`), `tcall` (`call`), and the sandbox versions of `inp`
   and `out`. Everything else, in particular `movii`, `movix`, `take`,
   `mal`, `divide`, `divc`, `lay`, `split`, `join`, `rndD` and `try`
   itself, is blocked. Nothing in the sandbox writes the soup,
   allocates, divides, lays, takes, splits, joins, draws from the
   experiment stream or tries again.
5. **The end.** The sandbox keeps a call depth, 0 at the entry: `call`
   adds 1; `ret` at depth 0 ends the trial **without executing**, `ret`
   at a greater depth executes and subtracts 1. The trial also ends after
   `TryMax` steps. A step is one fetched instruction, blocked or not;
   the ending `ret` is not a step.
6. **Inputs and `out`.** The sandbox `inp` reads the cell's inputs
   through a private copy of the input pointer, starting where the
   cell's pointer stands. The sandbox `out` applies the echo rule and the
   check of `WorldCheck` to the value, without the `out` budget, without
   credit and without counters, and adds every task whose result it
   matches to the mask: all nine tasks, rewarded now or not (ED10), done
   before or not.
7. **No side effects.** Inside the sandbox `flaw()` returns 0 and draws
   nothing (flag `EcoInTry`), the genebank's template watch
   (`GenExTemp`) and the thread-analysis hooks do not run, `SystemWork`
   does not run (no `InstExe`, no cosmic ray, no `ExpWork` per step), and
   `d.flags`, `d.inst` and the reaper queue do not change.
8. **Afterwards** the CPU and `is` are restored exactly, except `cx =`
   the mask; the error flag is clear (a trial that ran is not an error,
   whatever the sandbox did). Cost `1 + steps` (at most 65 with `TryMax`
   64), charged to the slice, `ExpWork`, `d.inst` and `d.repinst` like
   any cost.
9. **Counters and event:** `EXP_TRY` (trials that ran), `EXP_TRYHIT`
   (with a non-zero mask), `EXP_TRYSTEP` (steps); the event "trial" with
   the cell, the entry, the steps and the mask.

A trial in the cell's own genome is allowed: a cell can test its own
routine.

**As built (E6).**

- The whitelist is by execute function as the map binds it (`idt[]` in
  `soup_in.h`): `nop`, `not0`, `shl`, `shr`, `movdd`, `skip` (`ifz`),
  `add` (the math group `subCAB` ... `incC` is `add` there), `nand`,
  `push`, `pop`, `adr`, `tcall`; `inp` and `out` (or `outsham`) go to the
  sandbox versions.
- `flaw()` is silenced by setting `RateFlaw` to 0 for the trial, and the
  template watch by `WatchTem` 0; both are restored. `BitBucket` is
  restored too. Nothing in older code tests a new flag.
- Depth: `call` adds 1 only when it found its template (a failed call
  pushes nothing); `ret` at a greater depth subtracts 1.
- The trial event's fifth field is the trying cell's address (was 0),
  for the GUI.
- A `1000` also shows where code is being written: the last `nop1`
  copied followed by the zeros of free memory, and the end template
  `1110` of a cell followed by free memory. A trial that finds one runs
  what follows and usually gives 0 (about 2 % of the trials in
  `try-mask`); a `take` with the same template finds it as dead code.
- `try-blocked` showed a cell that tries code with every blocked
  instruction, a nested `try`, `inp` and `out` for ever: the soup and the
  experiment stream at 0.2 M and at 0.6 M work units identical, no
  counter of a blocked instruction moved, input pointer, `out` budget
  and tasks at 0. The RNG does move (the slicer draws).

## 12. Shams

Each mechanism has a sham, marked with flag `N` in `gb-E-sham` (ED17).
As in X2, the sham has the same opcode, mnemonic, decode, search, cost and
draws; it lacks only the function.

| instruction | sham (flag `N`) |
| --- | --- |
| `divc` | acts as `divide`: the daughter is always free. `EXP_DIVC` counts; `EXP_DIVCJOIN` and `EXP_DIVCFULL` stay 0 (no colonies, `EcoColonies` is off) |
| `lay` | the checks of `lay`; on success the daughter block is freed (`MemDealloc`, `InitDeadMem`) and the layer's `md` and copy counts are reset, as `lay` does. No record, no artifact. `EXP_LAY` counts |
| `take` | the decode, search, class and the count `n` of the copy, slot by slot under the same write rule, but nothing is written; `ax += n`, `cx = n`, cost `1 + n`; the same counters and the event, marked sham **(Q5)** |
| `try` | the whole trial, with its cost and counters (`EXP_TRYHIT` counts the mask the trial found), then `cx = 0` |
| `out` | as in world W: checked and counted, never rewarded |

The control for threads is `MaxCpuPerCell = 1` (ED17): `split` then
always fails.

## 13. Checkpoint version 5

With `EcoOn` the checkpoint gets an ecology section between the world
section and the experiment section, so that the experiment section stays
last:

```
"ECOL"
u32  length of the rest of the section, in bytes
u32  colony serial counter
u32  artifact serial counter
u32  n, then n records, one per record with kind != 0 whose cell is
     live (ld != 0), in slot order:
       u32 array, u32 element, u8 kind
       kind 1: u32 colony (founder slot + 1); if the cell is a founder:
               u8 nmem, u16 uni, u32 serial, then nmem x u32 member slot
       kind 2: u32 serial, u32 uses, u64 laid, u64 lastuse,
               i32 layer size, 4 bytes layer label, u32 hash
then the tail (step E4b, ED29):
u32  the last cell identity given
     per record, in the same order:
       kind 1: u32 identity
       kind 2: u32 layer slot, u32 layer identity, u32 royalties,
               u32 shields
```

The reader takes a section without the tail (written before E4b) as
cells without identity and artifacts without a layer, and refuses a
section whose length is not that of its records, with or without the
tail.

- The artifact records themselves (`ld`, `mm`, reaper links) are in the
  cells section, like every record. The reader rebuilds `amap`,
  `ArtNum` and `ReapLen` from the ecology section.
- The reader refuses a record for a slot without a live record, a member
  whose founder is not a founder, and an `ECOL` section whose presence
  does not match the map (as for `EXPR`). After the queues are restored
  (added in E3) it also refuses a founder that lists a cell outside its
  colony, a member in the reaper queue, and a reaper queue that does not
  hold exactly one entry per colony.
- The length after the tag lets tools find the section without parsing
  it: `tools/compare-exp` and `tools/e-check` step back from `EXPR` to an
  `ECOL` whose length ends where `EXPR` begins. (Added in E1.)
- The experiment section grows by the counters of sections 4-11 (18 new,
  32 in all); it starts with its count, so version 3 and 4 files read
  with the new counters at 0. The experiment section is now 280 bytes;
  `tools/compare-exp`, `tools/w-check` and `tools/e-check` search the last
  512 bytes for it.
- E parameters (`ColonyMax`, `TakeMax`, `TryMax`) go into `soup_out` after
  the world parameters, only with `EcoOn`.
- Versions 1-4 still read (no ecology section).
- Version 6 (step E5, K4 in `tierra/checkpoint.c`) adds `AgeSum` at the
  end of the sums section, before the world section; gate GSR found it
  missing with `E-take`.

## 14. Observer, recording, GUI

All of it is opt-in: existing requests and frames do not change, so G5
and existing clients see nothing new.

**Requests and frames.**

| request | code | frame | kind |
| --- | --- | --- | --- |
| `REQ_WORLD` | `0x0b` | `WORLD` | 10 |
| `REQ_EMAP` | `0x0c` | `EMAP` | 11 |
| `SUB_EVENTS` | `0x0d` | `EVENTS` (unasked, request id 0) | 12 |
| `REQ_ARTIFACT` | `0x0e` (`u32` artifact slot) | `ARTIFACT`, or `ERROR` 2 | 13 |
| `REQ_SOUP` | `0x0f` (`u32` address, `u32` n) | `SOUP` | 14 |

Without world W, `WORLD` and `EMAP` say so in their first field and carry
no records; without E, the E parts are empty.

- **`WORLD`:** `u32` world on, `u32` E flags (bit 0 on, 1 colonies,
  2 artifacts), `u64` phase, `u64` period, `u64` offset, `u32` bits,
  `u32` rewarded mask, `u32` cells, 9 `u32` live cells with each task
  done, `u32` colonies of two or more, `u32` their members, `u32`
  artifacts, `u32` artifact memory, 4 `u32` cells with 1, 2, 3 and 4 or
  more CPUs. (This replaces `REQ_WORLD` and `REQ_WMAP` of the world
  sketch, section 11, which were not built.)
- **`EMAP`:** the per-cell data for the soup map. `u32` n cells, then in
  slicer-queue order: `u32` slot, `u32` address, `u32` size, `u32`
  daughter address, `u32` daughter size, `u16` done mask, `u16` merit
  mask (`uni` for colonies, else `done`), `u32` colony serial, `u32`
  founder slot, `u16` CPUs `c`, `u16` 0, then `c` x `u32` instruction
  pointer. Then `u32` m artifacts, in reaper-queue order: `u32` slot,
  `u32` address, `u32` size, `u32` serial, `u32` uses, `u64` laid, `u64`
  last use, `u32` layer size, 4 bytes layer label. About 50 bytes per
  cell; at 1M with 8,000 cells, 400 KB.
- **`EVENTS`:** `u32` events dropped since the last frame, `u32` n, then
  n records of 32 bytes: `u32` kind, `u64` ExpWork, then five `u32`:

  | kind | event | fields |
  | --- | --- | --- |
  | 1 | member joined | colony serial, founder slot, member slot, address, size |
  | 2 | colony died | colony serial, size, union mask, cause (the `REAP_` code of `tierra.h`: 1 lazy, 2 disturbance, 3 halt, 5 soup full, ...), founder address |
  | 3 | artifact laid | artifact serial, slot, address, size, layer slot |
  | 4 | artifact reaped | artifact serial, slot, address, uses, age in M work units |
  | 5 | transfer | source address, destination address, `n` and class (`n | class << 8 | sham << 15`), hash, taker slot |
  | 6 | trial | cell slot, entry address, steps, mask (bit 15: sham), cell address (E6) |

  At most 4,096 events are kept per poll; the rest are dropped and
  counted (the GUI only draws them). Events are gathered only while a
  client is subscribed, so a run without observer does no work for them.
- **`ARTIFACT`:** the artifact record as in `EMAP`, then its code, one
  byte per instruction, for the genome view. As built (E4): between the
  record and the code, `u32` the hash of the code when laid and `u32` n
  (E4b adds royalties, shields and the living layer's slot plus 1 before
  n);
  `EMAP` ends with `u64` the work units now, so that a client can show
  ages (`docs/observer.md`).
- **`SOUP`** (Q9, added in E1): `u32` address (taken modulo the soup
  size), `u32` n (at most the soup size), then the opcodes of the n slots
  from the address, wrapping, one byte each. It works with or without
  world W. The GUI asks for the slots in view when the map is zoomed in
  far enough to draw them; `tierra-observe -w soup` asks for the whole
  soup each round, so that a recording can be zoomed in too.

**Recording.** `tierra-observe --record` keeps every frame it receives,
so it keeps these too; `--replay` serves them. `tools/tobs.py` reads
`WORLD`, `EMAP`, `EVENTS` and `ARTIFACT`.

**GUI** (`gui/`), by step:

| step | what | how |
| --- | --- | --- |
| E1 | zoom and pan | mouse wheel zooms the soup map around the pointer, until a slot is 32 px (about 64x at 1M), dragging pans, a double click resets; when a slot is 8 px or more, each instruction is drawn inside its slot with its opcode's colour (`SOUP`, Q9) and its mnemonic is shown on hover |
| E1 | tasks | a colouring mode "tasks": each cell by its highest credited task (own `done`, or the colony's union), grey for none; the phase and the rewarded set in the statistics row; a strip of task shares under the population heatmap with the phase changes marked; tasks on hover |
| E2 | threads | CPUs on hover; a tile "CPUs per cell" (with E on the tiles go in two rows); when a slot is 4 px or more, each instruction pointer as a dot |
| E3 | colonies | a colouring mode "By colony" (colonies of two or more in a colour from the serial, other cells grey); at zoom 4x and more the colony under the pointer outlined, with a line from each member to its founder, and from a slot of 4 px every colony cell outlined (lines for every colony would cover the map: members lie anywhere in the soup); a tile for colonies and their mean size; colony, size, founder and union on hover |
| E4 | artifacts | artifacts hatched in the layer's genotype colour, brighter the more recent the last use; layer, size, uses and age on hover; a click shows the code in the genome view (`REQ_ARTIFACT`) |
| E5 | transfers | an arc from source to destination per transfer, coloured by class (cell, artifact, dead code), fading in 2 s |
| E6 | trials | a flash at the trying cell, green for a non-zero mask; tiles for tries and hit rate |

`EMAP` is fetched at the map's refresh rate (settable); overlays are
drawn only for the visible part of the zoomed map, and at most the
events of one frame per refresh.

## 15. Parameters and soup files

| variable | default | range | meaning |
| --- | --- | --- | --- |
| `ColonyMax` | 8 | 1..16 | members per colony, founder included (ED8) |
| `TakeMax` | 32 | 1..126 | instructions per `take` |
| `TryMax` | 64 | 1..126 | steps per `try` |
| `MaxCpuPerCell` | 4 in `si-E` | existing | threads per cell |
| `ArtDiscount` | 0 | 0 or more | ED38: an instruction in an artifact costs only every `ArtDiscount`-th; 0 and 1 are off |
| `WorldInflow` | 0 | 0 or more | ED38, world W: full bonuses a task pool gains per million work units; 0 is off |
| `WorldPoolMax` | 1000 | 1..1000000 | ED38: full bonuses a pool holds |
| `WorldTakeDiv` | 100 | 1 or more | ED38: a credit takes 1/`WorldTakeDiv` of the pool, at most one full bonus |
| `MaxCellSize` | 0 | 0 or more | ED39: `mal` refuses a daughter larger, `SharedGenOps` an operator that makes one; 0 is off |
| `ArtUseDown` | 1 | 0 or more | AD13 (`docs/agora-plan.md`): places a use moves an artifact down the reaper queue (ED13's one) |
| `RamSize` | 0 | 0 or more | A7 (`docs/ram-sketch.md`): slots of RAM, the block before the agora's; `lay` moves artifacts there, the least recently used leave and die |
| `RamDiscount` | 4 | 0 or more | A7: an instruction in RAM costs only every `RamDiscount`-th; 0 and 1 are off |
| `ArtUseOnce` | 0 | 0 or 1 | AD14, multi-soup runs only: a use counts once per cell, artifact (or agora entry) and epoch, and running on from one artifact into the next is no use; a repeated use does nothing (no move, no count, no shield, no event) |

Read only with `EcoOn` (the pool variables with `WorldOn`), checked at
start (error 624 or 623 out of range). The ED38 variables are written to
`soup_out` only when on.

**As built (E7, ED38).** Task pools: `world.c` keeps nine pools in
thousandths of a full bonus, full at start, refilled from `ExpWork` (the
inflow up to work w is `WorldInflow` w / 1000, so the steps do not
matter) up to `WorldPoolMax`. When `WorldCheck` credits a task rewarded in
the current phase (and when a royalty credits the layer), the record
takes a = min(1000, pool / `WorldTakeDiv`) and keeps it for its life; an
unrewarded task gets 0. The merit, in thousandths, is the product over
the rewarded tasks of 1 + (F - 1) a / 1000, with the largest gain among a
colony's members who did the task (`EcoTaskGains`), capped by
`WorldMeritMax`; `WorldSlice` multiplies by it, `WorldMerit` rounds it
down. The checkpoint holds a `WPOL` section after `WRLD` only with pools:
u32 length, u64 work refilled to, nine u64 pools, u32 n and per live cell
u32 array, u32 element and nine u16 gains; a checkpoint with pools is
refused with `WorldInflow` 0 and one without with `WorldInflow` on. The
artifact discount: `FetchDecode` sets the cost `is.dib` to 0 for an
instruction inside an artifact unless `InstExe.i` is a multiple of
`ArtDiscount`, so a free instruction adds no work units and no slice,
and a loop in an artifact still ends; `try` keeps its own cost.

**Fixed in E7 (since E3).** When one colony was the whole reaper queue
(`EcoReapLen` 1, every cell a member, no artifact), `reaper` called from
the `mal` of a member reaped that colony, the executing cell with it;
`mal` then gave the new block to the dead record, and the block was lost
when the record was reused. A soup of the E7 demo lost 273,646 slots
this way and stopped when a cosmic ray hit them (`WhichCell`). With
ecology E the reaper now reaps nothing when the only entry holds the
executing cell, as V6.02 does for a single cell; an immigrant (multi-soup)
then finds no room. `CheckpointRead` now checks that every slot is in
exactly one free block or block of a live record.

**Soup files** (in `tierra/`):

- `si-E`: `si-W` with `GenebankPath = gb-E/`, `MaxCpuPerCell = 4` and
  the three E variables; 1M, ancestor `0120aaa` (copied into `gb-E/`).
- `si-E-sham`: the same with `gb-E-sham/`.
- No `si-E-demo`: the E7 demo is built by `tools/e-demo` from `si-E`
  (`docs/ecology-prototype.md`).

## 16. Tests, gates and the demo

**`tools/e-check`**, in the manner of `tools/w-check`: a fresh soup of
60,000 with `WorldBits` 14 and every genetic operator off, genomes from
`tools/egen.py` (built on the routines of `tools/wgen.py`), counters from
the experiment section, state from the ecology section and the soup. Each
case checks counters and state, not only survival.

| step | case | checks |
| --- | --- | --- |
| E1 | `breed`, `breed-sham` | `0120aaa` breeds true in `gb-E` and `gb-E-sham`; no E counter moves |
| E2 | `thread-copy` | a two-thread copier after `0082aaa` breeds true; `EXP_SPLIT`, `EXP_JOIN` count |
| E2 | `thread-task` | a creature whose second thread computes XOR and joins: XOR credited once |
| E2 | `thread-max` | a fifth CPU: `split` fails, `EXP_SPLIT` stops at 3 per cycle (with `MaxCpuPerCell` 16 for contrast) |
| E2 | `thread-work` | two CPUs do twice the work units per slice of one |
| E2 | `thread-share` | both threads `inp` from one input pointer and spend one `out` budget |
| E3 | `colony-grow` | a colony grows to 8; the ninth daughter is free (`EXP_DIVCFULL`) |
| E3 | `colony-union` | members solving NOT and NAND: a colony's union, which `WorldMerit` multiplies for every member, is the union of the members' credited tasks |
| E3 | `colony-reap` | colonies die whole; a resumed run accepts the checkpoint, whose reader refuses a member in the reaper queue, a member without its founder and a queue that does not hold one entry per colony |
| E3 | `colony-lazy` | idle members are never reaped as lazy (their colony lives to the end); a lazy founder takes its member with it (one colony death of two cells, in a soup without soup-full reaping) |
| E3 | `colony-role` | the daughter starts with the mother's registers: `dx` picks NOT or NAND, and colonies hold both |
| E3 | `colony-sham` | in `gb-E-sham` `divc` acts as `divide` |
| E4 | `art-call` | a librarian lays a routine; a borrower calls it and is credited the task |
| E4 | `art-write` | no cell can write an artifact, the layer included |
| E4 | `art-life` | an unused artifact rises and is reaped, a used one stays; its code remains |
| E4 | `art-count` | artifacts are not in `NumCells`, the genebank or the owner map |
| E4 | `art-sham` | `lay` in the sham frees the block |
| E5 | `take-copy` | a taker puts a neighbour's routine into its daughter; the daughter is credited (built as `take-daughter` was planned) |
| E5 | `take-art`, `take-dead` | taking from an artifact is a use; taking from dead code (with `take-copy`, the three source classes) |
| E5 | `take-self` | never from the own cell or daughter |
| E5 | `take-max`, `take-wild` | `TakeMax`; a write into another cell stops the copy (planned as `take-limit` and `take-refused`) |
| E5 | `take-70` | a daughter built mostly by `take` cannot divide; a control that takes less divides |
| E5 | `take-sham` | the sham writes nothing, registers as the real one |
| E5 | `thread-cost` | a second-thread `take` shortens the slice by its cost (section 5); moved from E2, where no instruction costs more than 1 |
| E6 | `try-mask` | the mask of each of the nine routines; the echo rule gives 0 |
| E6 | `try-blocked` | every blocked instruction fails; soup, experiment stream, `out` budget and input pointer unchanged; a nested `try` fails (the RNG moves: the slicer draws) |
| E6 | `try-limit` | `TryMax` steps and the cost `1 + steps` |
| E6 | `try-tester` | a tester takes a routine only after `try` returned a non-zero mask |
| E6 | `try-sham` | `cx = 0`, same cost |
| E6 | `try-art` | a trial whose entry lies in an artifact is a use (built for the `matrix` row below) |
| E6 | `matrix` | every E creature in one soup, every E counter moves (built as a smoke test; `take` inside a colony, threads in colonies and `lay` by a member are not engineered one by one) |

**`tools/compare-exp` cases** (gates GE0 and GER, as GW0 and GWR):

| case | map | genome |
| --- | --- | --- |
| `E-anc` | `gb-E`, `si-E` | `0120aaa` (E1) |
| `E-sham-anc` | `gb-E-sham`, `si-E-sham` | `0120aaa` (E1) |
| `E-thread` | `gb-E` | the thread-task creature (E2) |
| `E-colony` | `gb-E` | the colonial creature `col-role` of `tools/egen.py` (E3) |
| `E-art` | `gb-E` | `art-lib` and `art-borrow` of `tools/egen.py` side by side (E4) |
| `E-take` | `gb-E` | `take-donor` and `take-copy` of `tools/egen.py` side by side (E5) |
| `E-try` | `gb-E` | `take-donor` and `try-tester` of `tools/egen.py` side by side (E6) |

GE0 compares two runs (soup, RNG, world, ecology and experiment
sections); GER compares an uninterrupted run with one stopped halfway and
resumed. The ecology section is compared with the experiment section.

**All old gates** after every step: G3 (8 builds, GUI included, no
warnings, `CCACHE_DISABLE=1`), G1 17, GR 2, G5 64, GS0/GSR on every case,
`tools/s1a-check`, `tools/w-check`, and `tools/e-check` from E1 on. The
chain is copied from `build/w2-chain.sh` to `build/e<N>-chain.sh`.

**Demo creatures (E7, `tools/egen.py`):**

- **tissue:** a copier whose second thread runs the XOR routine and joins
  before `divide`;
- **colonial:** a creature that uses `divc`; each member picks one of
  three task routines by its `dx` (the role register set before `divc`),
  so a colony of eight covers NOT, NAND and XOR;
- **librarian:** copies its EQU routine into a daughter block and `lay`s
  it once per life, then reproduces normally;
- **borrower:** a copier that `call`s the EQU template, found in the
  librarian's artifact;
- **taker:** `take`s the EQU routine into its daughter before `divide`;
- **tester:** `try`s the template, and `take`s only if the mask is not
  zero.

`si-E-demo` places them near each other with `WorldPeriod` 200 M.

## 17. Decisions of the review

Q1-Q8 taken by the user on 2026-12-08, Q9 on 2026-12-09
(`docs/ecology-plan.md`, section 11, ED13-ED28).

1. **Q1, slice cost with several CPUs** (ED20): with E on, the slice is
   reduced by the largest cost executed in the step (section 5).
2. **Q2, colony laziness** (ED21): the division of any member resets the
   founder's lazy count (section 6).
3. **Q3, artifact representation** (ED22): a cell record in the reaper
   queue and not in the slicer queue, outside `NumCells`, the genebank
   and the statistics, without world inputs and without a draw for
   `RanID` (section 8).
4. **Q4, map slots** (ED23): `split` at 0x2f and `join` at 0x37, one bit
   flip from `nopX` (section 2).
5. **Q5, the sham of `take`** (ED24): everything as `take` except the
   writes: same search, `n`, registers, cost and counters (section 12).
6. **Q6, a colony's errors** (ED25): the entry's error count is the sum
   over the members (section 7).
7. **Q7, members' inputs** (ED26): each member has its own world inputs,
   `out` budget and credited tasks (section 6).
8. **Q8, the defaults ED13-ED19** (ED27): confirmed as worked out in this
   sketch.
9. **Q9, opcodes on the zoomed map** (ED28, asked in E1 on 2026-12-09):
   a new opt-in request `REQ_SOUP` (`0x0f`) returns the opcodes of a
   stretch of the soup (frame `SOUP`, kind 14), for the slots in view
   (section 14).
