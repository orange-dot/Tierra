# RAM: a sketch (step A7)

Step A7 of `docs/agora-plan.md`. ED32 and AD20 fix the idea:

- a small fast memory tier per soup;
- code there costs less per instruction;
- the cells' artifacts compete for its space.

This sketch adds the details for review.

## Contents

1. The block
2. Entering: `lay`
3. Leaving: least recently used
4. The cost
5. What does not change
6. Checkpoint, observer, GUI
7. Tests and gates
8. The demo and the experiment (A7b)
9. Open points

## 1. The block

- **`RamSize`** (soup variable, default 0: off): the slots of the
  block (AD20: 4,096).
- **Where:** just before the agora's block, or at the end of the soup
  without an agora: `[SoupSize - AgoraSize - RamSize, SoupSize -
  AgoraSize)`.
- **Kept out of the allocator's tree**, as the agora's block is
  (`memtree.c`). No cell is born in it.
- **No cell can write it.** It is neither free nor inside any cell, so
  `PrivWrite` treats it as another creature's memory, as for the agora's
  block. Cosmic rays draw in it but change nothing (`operator.c`, as for
  the agora).
- **It holds only artifacts.** Single soups and multi-soup runs alike;
  each soup has its own RAM.

## 2. Entering: `lay`

With `RamSize` set, `lay` makes the artifact as now (ED13, the record
at the bottom of the reaper queue). Then:

1. **A place.** The first free run in RAM, from its start, of the
   artifact's size (first fit).
2. **No place:** the least recently used artifact in RAM leaves
   (section 3), and step 1 is tried again. This repeats until the
   artifact fits or RAM is empty.
3. **The move.** The code is copied into RAM, and the daughter block is
   freed as `lay`'s sham frees it. The record's `mm`, the artifact map
   (`amap`) and the hash follow the new place.
4. **Larger than `RamSize`:** the artifact stays in the daughter block,
   outside RAM, as without RAM.

A RAM artifact is an artifact like any other:
- calls, jumps and `take`/`try` find it by its template;
- uses move it down the reaper queue (ED13, `ArtUseDown`);
- the reaper can kill it;
- it can be promoted to the agora (AD8).

## 3. Leaving: least recently used

- **Who leaves:** the RAM artifact with the oldest last use (`lastuse`,
  ED13, in work units); ties go to the lowest serial.
- **What happens to it (AD21):** it dies, by the same path as when
  the reaper kills an artifact (`EcoReapArtifact`). The alternative is
  that it moves back to ordinary memory (a new block from the
  allocator). That draws random numbers and may reap a cell to make
  room, and RAM would then only reorder artifacts, never remove them.
  Section 9 puts the choice to the user.
- **Counters:** `ramin` (artifacts that entered), `ramout` (left by LRU),
  `ramskip` (too large), and `ramexe` (instructions executed in RAM).
  All four are in `EXPR`.

## 4. The cost

- **`RamDiscount`** (soup variable, default 4 with `RamSize`; 0 and 1
  are off): an instruction executed in RAM costs only every
  `RamDiscount`-th, as ED38's `ArtDiscount` counts.
- In RAM, `RamDiscount` takes the place of `ArtDiscount`. Elsewhere
  `ArtDiscount` applies as before, the agora's block included (AD9).
- **The control:** `RamDiscount 1`, the same placement and evictions
  without the discount. The A7b comparison uses it.

## 5. What does not change

- **Without `RamSize`:** no block, no draw, no counter. G1, GR, G5,
  GS0/GSR, `s1a-check`, `w-check`, `e-check`, G7 and `agora-check` stay
  identical.
- Template search, the reaper queue, the agora's promotion and the
  tournament are unchanged. RAM is one more place where an artifact can
  live.

## 6. Checkpoint, observer, GUI

- **The checkpoint.** RAM's contents are part of the soup's memory, and
  its artifacts are ordinary records whose `mm` lies in RAM. Loading
  rebuilds which places are taken from the records, so no new section is
  needed. `RamSize` and `RamDiscount` go to `soup_out` when set.
- **The observer.** `EMAP` already lists the artifacts with their
  addresses. The `EXPR` counters add the four of section 3. The `HELLO`
  frame gives `RamSize` so that clients know the block.
- **The GUI.** The soup map frames the RAM block. A tooltip on a RAM
  artifact says "in RAM".

## 7. Tests and gates

`tools/ram-check` (new), single soups of 60,000 like `agora-check`:

| case | checks |
| --- | --- |
| `lay` | the librarian's artifact lies in RAM; the daughter block is free; `ramin` 1 |
| `borrow` | borrowers find the RAM library and are credited NAND |
| `cost` | the same run with `RamDiscount` 4 and 1: the work units of the RAM instructions differ by the factor, nothing else in the setting differs |
| `evict` | `RamSize` of two libraries, three librarians of different codes: the least recently used leaves, and `ramout` counts it |
| `big` | an artifact larger than `RamSize` stays outside |
| `write` | a `take` aimed at RAM and cosmic rays change nothing there |
| `resume` | a checkpoint resumes to the same end as the uninterrupted run |
| `agora` | RAM and the agora together in two soups: both blocks are reserved, and the self-check passes |
| `off` | `RamSize 0`: identical to a run without the variable |

- **G7:** a `compare-multi` case `ram` (`eco` with `RamSize 4096`).
- **All earlier gates unchanged.**

## 8. The demo and the experiment (A7b)

- **The demo:** `tools/e-demo -x RamSize=4096` (3 soups, the agora),
  watched with the GUI, as in A5.
- **The experiment** (with the user's OK): `RamDiscount` 4 against 1,
  paired by seed, 8 seeds. The measures are:
  - the artifacts laid;
  - the uses per artifact;
  - the share of instructions executed in RAM;
  - the tasks;
  - the agora's entries.

## As built (A7, part 1)

- **The code** is in `tierra/ecology.c`:
  - the variables `RamSize` and `RamDiscount`, checked in `EcoInit`;
  - `ramfit` (first fit from the artifact records), `ramlru`,
    `ramplace` (called by `lay`);
  - `EcoRamIn`, `EcoRamReserved` and `EcoRamFind`;
  - the discount in `EcoArtFree`.
- **Elsewhere:**
  - `memtree.c` (the tree ends before RAM);
  - `operator.c` (cosmic rays);
  - `checkpoint.c` (the `RAMC` section, and `memcheck` accepts RAM's
    free slots);
  - `tsetup.c` (variables starting with R reach `EcoVar`).
- **Reach (AD22, decided during the build).**
  - RAM lies at the end of the soup, beyond the search limit of most
    cells: in the first test the borrowers did not reach it.
  - A search that finds nothing within its limit now looks in RAM
    (`EcoRamFind`, a scan of RAM for the complement wholly inside one
    artifact), then in the agora.
  - Both `ctemplate` and E's search (`take`, `try`) do so.
- **The counters** are in a section of their own, `RAMC`, written only
  with `RamSize`, and not in `EXPR` as section 3 said. New `EXPR`
  counters would have changed every earlier checkpoint and its gates.
- **An artifact that leaves RAM** dies by `EcoReapArtifact`, which also
  counts it in `artreap`. Its slots are not returned to the tree.
- **When the soup dies,** `EcoReset` fills RAM with `DeadMemInit`
  (nothing by default).
- **Part 2:** the observer's `HELLO` ends with RAM's first slot and size
  (`tools/tobs.py`: `rambase`, `ramsize`). The GUI frames RAM with a
  dashed line on the soup map and on the All soups maps. Its tooltip
  says "in RAM" for an artifact there and "RAM, free" for a free slot.
  Older clients read `HELLO` as before; the GUI and `tobs` take 0 and 0
  from an older simulator.
- **`tools/ram-check`:** the ten cases of section 7 (`refuse` added),
  with these changes:
  - `borrow`, `cost` and `resume` start the borrowers 20,000 slots from
    the librarians, so that they reach the library only in RAM;
  - `write` checks the last 64 slots with `take-wild` at address 0 and
    cosmic rays, as `agora-check`'s `block-write`;
  - `resume` compares a run resumed from 2 M to 4 M with a run of 4 M
    without a stop: the counters, RAM's counters and the soup.
- **What the tests showed about the ecology.** With RAM, the borrowers
  stay few: the librarians no longer spend soup on their artifacts. A
  borrower that calls the library in RAM is credited NAND once, as in its
  own soup. That borrowers stay few is a question for the demo, not for
  the checks.
- **`tools/compare-multi ram`** (G7) and `tools/e-demo -x RamSize=N`.

## 9. Open points

- **What happens to an artifact that leaves RAM:** decided, it dies
  (AD21, section 3).
- **Fit.** First fit can leave holes. Compacting RAM would move
  artifacts and their addresses, which jumps already made depend on.
  Without compaction an artifact may not fit, even though enough RAM is
  free in pieces; then the least recently used leave until it fits.
