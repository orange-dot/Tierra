# The agora: design sketch

Step A1 of `docs/agora-plan.md`. It describes how the agora works before
it is built. The decisions are AD1 to AD11 of that plan. The review
is in section 12.

## Contents

1. Mode and activation
2. Parameters
3. The reserved block
4. Agora entries in each soup
5. Reach: the fallback search
6. Uses
7. The barrier
8. Promotion
9. The quota
10. Checkpoint, observer, GUI
11. Sham, tests, gates
12. Review (2026-12-10)

## 1. Mode and activation

- **Where it lives.** The agora exists only in a multi-soup run. It is
  configured on one line of `tierra-multi`'s `run.conf`, so that every soup
  gets the same parameters through the shared memory:

  ```
  agora size=65536 entries=128 promote=10 halflife=50
  ```

- **What it needs.** Every soup must run ecology E with artifacts (`lay`
  in its opcode map), because agora entries are artifact records (AD1). A
  soup without them, a soup with `SoupSize <= 2 * size`, or a run of one
  soup stops at start with a message.
- **Without the line,** nothing changes. `AgoraOn` is false and no code
  path of this sketch runs. G1, GR, G5, GS0/GSR, G7 and the checks stay
  as they are.
- **Determinism.**
  - The agora changes only at the epoch barrier.
  - Each soup holds its own copy of the agora table and computes the next
    one from the same published data, in soup order, with integer
    arithmetic only.
  - No random draw is made for the agora.
  - After every barrier each soup publishes a hash of its table. Every
    soup compares all of them and stops the run if they differ. This is a
    cheap self-check on top of G7.

## 2. Parameters

| parameter | default | meaning |
| --- | --- | --- |
| `size` (`AgoraSize`) | 65,536 (AD7) | slots reserved at the end of every soup |
| `entries` (`AgoraMaxEntries`) | 128 | most entries at once |
| `promote` (`AgoraPromote`) | 10 (AD8) | uses in its own soup before an artifact is promoted |
| `halflife` (`AgoraHalfLife`) | 50 epochs | use counts are halved every this many epochs |
| `floor` (`AgoraFloor`) | `size / (4 N)` | the least share of every soup (AD6) |
| `sham` | off | the sham of section 11 |

With `tools/e-demo` epochs of 1 M instructions, 50 epochs are one world
phase (`WorldPeriod` 50 M).

## 3. The reserved block

- **Where.** The block is the last `AgoraSize` slots of the soup,
  `[SoupSize - AgoraSize, SoupSize)`.
- **The allocator.** `MemInit` builds the free tree over the slots before
  the block only. `mal`, `divide` and immigrants (`Inject`) therefore
  never get block slots. Addresses still wrap at `SoupSize`, so the soup
  stays a ring, and cells next to the block find its code by the ordinary
  search.
- **Writes.** The block is not free and not inside any cell, so
  `PrivWrite` treats it as another creature's memory (`MemModeProt`). No
  cell can write it. A2 checks this with a case.
- **Mutations.**
  - A cosmic ray whose draw lands in the block is dropped: the draw is
    made, the slot does not change.
  - `mutate` and the operators work on genomes and do not reach it.
  - So the block changes only at the barrier.
- **The reaper.** Agora records are never in the reaper queue (4), so
  nothing reaps them.
- **The memory check.** The checkpoint check of E7 (every slot free or in
  a live record) counts the block's slots as the agora's. Unused slots of
  the block are 0, as `DeadMemInit` 0 leaves dead memory.

## 4. Agora entries in each soup

An agora entry is an artifact record (`kind = 2`, ecology sketch section
8) with new fields in `ECell`:

```c
    uint8_t  agora;       /* 1: this artifact is an agora entry */
    uint8_t  origin;      /* the soup that promoted it */
    uint8_t  promoted;    /* own artifact: already published */
    uint32_t aid;         /* agora entry number, the same in every soup */
```

- **Like an artifact:**
  - `mm` = its place in the block;
  - `amap` marks its slots;
  - one CPU that never runs;
  - `RanID` 0, no draw;
  - no genebank, no `NumCells`, no world inputs.
- **Unlike an artifact:**
  - it is not in the reaper queue;
  - it has no layer, so no royalty and no shield (AD3: royalties stay in
    the soup);
  - it counts in `AgoraNum`, not `ArtNum`.
- **Records.** The records are taken with `EcoArtRecord` (the capacity
  check counts `NumCells + ArtNum + AgoraNum`). They are freed with
  `InitCellQuiet` when the entry leaves.
- **ArtDiscount.** Since `amap` marks agora slots, `ArtDiscount` applies
  to code run in the agora as to any artifact (`EcoArtFree`). The agora is
  therefore as cheap to run as a soup's own artifacts (AD9).

## 5. Reach: the fallback search (AD5)

**The problem.** A template is found only within `Search_limit` =
`SearchLimit` × `AverageSize` slots, about 3,500 at size 700 in a soup of
1M. A block at the end of the soup would reach only the cells near it.

**AD5: search the block when the local search fails.**

- **`ctemplate`** (`call`, `jmp`, `jmpb`, `adr`, `adrb`, `adrf` with a
  template): with `AgoraOn`, when the outward, forward or backward search
  finds no complement within its limit, it searches the agora entries.
  - The entries are searched in `aid` order.
  - A match must start and end inside one entry.
  - The first match wins. Its address after the template is the result,
    with the usual `flaw()`, and the direction found is forward.
  - Gaps of the block are never matched.
- **E's `search`** (`take` and `try` sources and targets) does the same
  after its local search fails.
- **What it changes.**
  - Local code always wins.
  - The fallback runs only where V6.02 would fail and set the error flag.
  - The distance searched, which some instructions return, is the full
    limit, as for a failure.
  - The fallback adds no time cost: V6.02 charges none for the distance.
- **What it does not change.** With the agora off, `ctemplate` and
  `search` are as now.

## 6. Uses

- **Counting.** A use of an agora entry is counted as for an artifact
  (ecology sketch section 9):
  - a CPU entering it;
  - `take` from it;
  - `try` on it.
- **Where the count goes.** Instead of moving a reaper entry, a use adds 1
  to `epochuse[aid]` of this soup and counts `EXP_AGORAUSE`.
- **Agora entries of this soup's own origin.** Uses still count: they are
  published, but the quota ignores them (9).

## 7. The barrier

The agora's work is added to `boundary()` in `multisoup.c`, around the
existing barrier. There is still only one barrier per epoch.

**Before the barrier**, the soup writes its agora slot `agpub[me][p]` in
the shared memory (epoch parity `p`, as the mailboxes):

- the `epochuse` of every entry, then zeroes it;
- its promotions of the epoch (section 8):
  - per promotion: u32 size, u32 FNV-1a hash, then the code;
  - at most 64 KB per epoch; promotions that do not fit wait for the next
    epoch.

**After the barrier**, every soup does the same steps, reading the slots
of soups 0 to N - 1 in order:

1. **Uses.** For each entry and each soup s other than the entry's
   origin, `u[aid] += uses from s`. Every `AgoraHalfLife` epochs, each
   `u` is halved (shift right by one).
2. **Shares** (section 9), from the `u` of each soup's entries.
3. **Over share.** A soup over its share loses its entries with the least
   `u`, the oldest (`aid`) first on ties, until it fits.
4. **Promotions,** in soup order, then in the order published:
   - a promotion whose code equals an entry's (hash, then the full code;
     AD8) is dropped;
   - one larger than its soup's share is dropped;
   - otherwise the soup's entries with the least `u` leave until the
     promotion fits the share and a free entry exists;
   - it gets the next `aid` and `u = 0`;
   - its place is the first gap of the block that fits (first fit, from
     the start). If no gap fits, the block is compacted (section 7.1).
5. **The mirror.** Each soup writes the code of the new entries into its
   block, zeroes the slots of entries that left, and takes or frees their
   records.
6. **The check.** It publishes the table's hash. Then, at the next
   barrier, it compares the hashes (section 1).

**A CPU in the block.** A CPU whose instruction pointer is in an entry
that leaves or moves runs what is there now. This is as in any Tierra soup
where code changes under a running cell, and it is not an error.

### 7.1 Compaction

When a promotion that fits the share finds no gap, all entries are moved
to the start of the block in `aid` order, and the gap at the end is used.
Compaction is rare with first fit. It moves code under running CPUs, as
above.

## 8. Promotion (AD2, AD8)

- **Which artifacts.** An own artifact (not an agora entry) whose `uses`,
  every use in its own soup including the layer's, reached
  `AgoraPromote`, and which is not yet `promoted`.
- **Order.** At the barrier the soup scans its artifact records in the
  order of their serial (laying), and publishes each one's code with its
  hash.
- **The flag.** `promoted = 1` is set when the code is published, whether
  the agora takes it or drops it. An artifact is offered once.
- **The original stays** an artifact of its soup: reaped, used and
  royalties as before. The agora holds a copy.
- **Duplicates (AD8).** Code equal to an entry already in the agora, or to
  a promotion of the same barrier earlier in soup order, is dropped.

## 9. The quota (AD3, AD6)

```
share(i) = floor + (AgoraSize - N * floor) * u(i) / U
```

- `u(i)` is the sum of `u` over soup i's entries: their uses by the other
  soups, decayed.
- `U` is the sum of `u(i)` over all soups.
- With `U = 0` every share is `AgoraSize / N`.
- The arithmetic is in 64-bit integers, rounding down. The rest of the
  rounding goes to no one.
- `floor` defaults to `AgoraSize / (4 N)`: a soup whose code no one uses
  still keeps a quarter of an equal share.

**What the quota does.**

- A soup's place grows only through code that other soups run.
- Uses within the origin soup count toward promotion (8), not toward the
  share.
- Decay keeps the market current: an entry no longer used loses `u`, and
  then its place.

### 9.1 As built (A3)

- **The publication.** Each soup has a slot per epoch parity in the
  shared memory (`MsAgPub`):
  - its uses of every entry, in table order, for at most 1,024 entries
    (`entries` may not be larger);
  - its promotions, at most 64 KB an epoch. An artifact that would never
    fit is marked promoted and skipped.
- **Decay.** The `u` of every entry is halved at every barrier whose
  number is a multiple of `AgoraHalfLife`.
- **Seeds** have origin 0. Their uses by the other soups count toward
  soup 0's share.
- **No room.** If a promotion still does not fit its share after the
  soup's own entries have left, or the table is full of other soups'
  entries, it is dropped as "no room".
- **Counters.** `AGOR` counts, over the run:
  - the promotions entered;
  - those dropped as duplicates, as too big and for no room;
  - the entries that left;
  - the compactions.
- **What `agora-check` showed.**
  - The soup that promotes keeps running its own artifacts, which its
    local search finds first.
  - The soups without such code run the agora's: borrowers alone in a
    soup were credited NAND 982 times in 2 M through an entry that a
    librarian's soup promoted.
  - In an agora of 96 slots, the soup whose entries the other used took
    84 slots (floor 12 plus all the rest), and the other kept its floor.

## 10. Checkpoint, observer, GUI

- **Checkpoint.**
  - A soup writes its agora table in a section `AGOR` of `core_out`, at
    the end of a run, for analysis:
    - the parameters;
    - the epoch;
    - the counters of section 9.1;
    - per entry: `aid`, origin, place, size, hash, `u`, the barrier it
      entered at, and this soup's uses of it over the run.
  - The mirror records are not written as artifact records.
  - A multi-soup run cannot be resumed (`docs/multisoup.md`), so reading
    a checkpoint with `AGOR` is refused with a message.
- **Observer.**
  - A new `AGORA` frame lists the parameters and per entry: `aid`,
    origin, place, size, epoch published, `u`, and this soup's uses in
    the last epoch.
  - `EMAP` and `ARTIFACT` mark agora records with their origin.
  - `tools/tobs.py` decodes them.
- **GUI** (step A4). In the multi-soup view, a strip under the maps shows
  the block: each entry in its origin soup's colour, brighter when used,
  and the soups' shares.
- **As built (A4).**
  - `REQ_AGORA` (`0x16`) answers with frame `AGORA` (kind 15). Beyond the
    list above it carries the counters, the barrier of the last update,
    the block's address, per soup the decayed `u`, the share and the
    slots used, and per entry the hash, this soup's uses in the run and
    its record's slot (`docs/observer.md`).
  - The agora records are in neither queue, so `EMAP` lists them after
    its artifacts and work units: `k` records with aid and origin.
    `ARTIFACT` appends the aid (0 for an ordinary artifact) and the
    origin after the code.
  - The GUI draws "brighter when used" from the decayed `u` (uses by the
    other soups, which earn the shares); a white tick marks the entries
    used in the current epoch, since an epoch is too short to watch.
    The strip is on the All soups page and, with one soup's uses, on the
    Soup page, where a recording (`tierra-observe -w ... agora`) shows
    it too.
  - `tools/e-demo -k N -g ARGS` adds `agora ARGS`; with `-r` it writes
    `agora.tsv` (per sample and soup) and `agora-entries.tsv` (per
    entry seen) for the analysis of step A5.

## 11. Sham, tests, gates

- **Sham** (`agora ... sham`). The block is reserved and the barrier
  publishes and computes as usual, but no entry is written to the mirror:
  the block stays empty.
  - The memory cost, the reserved slots and the promotions are the same.
  - No shared code reaches any cell.
  - The comparison with the true agora shows what sharing code across
    soups does.
- **`tools/agora-check`** (A2, A3), in the manner of `e-check`:
  - **identical mirrors:** every soup's block and table equal at every
    barrier (from the self-check and from the final `core_out`);
  - **the reserved block:** no cell born in it; writes into it fail; a
    cosmic ray drawn into it changes nothing;
  - **reach:** a borrower far from the block calls a seeded NAND routine
    through the fallback and is credited; with the agora off the same
    call fails;
  - **promotion:** an artifact used `promote` times appears in every
    mirror at the next barrier; the same code from another soup is
    dropped;
  - **quota:** uses by other soups move the shares; a soup over its share
    loses its least-used entry; a promotion larger than its share is
    dropped;
  - **sham:** the block stays empty and the fallback finds nothing.
- **Seeding** (for tests; promotion does not need it). A `run.conf` line
  `agora-seed NAME` names a genotype of each soup's genebank. It enters
  the agora as an entry of origin 0 when the soup starts, before the
  first epoch. As built (A2): a name, not a `.tie` file, so that every
  soup reads its own genebank with `GetAGen`, as an inoculation does.
  Up to 8 lines.
- **Gates.**
  - G7 gets an `agora` case of `compare-multi`: the `eco` case with the
    agora line (8,192 slots of 100,000, `promote=2`) and the library of
    `tools/egen.py` as its seed.
  - The old gates must stay identical: G3, G1, GR, G5, GS0/GSR, G7 R0-a
    and `eco`, `s1a-check`, `w-check`, `e-check`.

## 12. Review (2026-12-10)

The user accepted the sketch on 2026-12-10 and answered its questions:

- **Q1, AD9.** `ArtDiscount` applies to code run in the agora, as to any
  artifact (section 4).
- **Q2, AD10.** The sham is the empty block (section 11).
- **Q3, AD11.** The origin soup holds the copy too, and its own uses do
  not count in the quota.
- **Q4, AD11.** `agora-seed` stays after A2 as a test tool. It takes a
  genotype name (section 11).
