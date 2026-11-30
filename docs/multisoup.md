# Multiple soups on one machine

Phase 7 of `docs/modernization-plan.md`: several soups run side by side
and exchange creatures, deterministically. This replaces network Tierra,
which Phase 1 removed. Model 7a, the island model, is done; model 7b, Ray's
network instruction set on this transport, is not yet.

## Running

```
tierra-multi [-t TIERRA] run.conf
```

`run.conf`, one statement a line:

```
seed 20261130          # run seed; each soup mixes in its index
epochs 1000            # the run lasts this many epochs
budget 10000           # default instructions per epoch
migrate 50             # default: 1 in 50 daughters emigrates (0: never)
topology ring          # ring, full, or list (with "link A B" lines)
soup a cpu=0           # soup 0, in directory a/, pinned to CPU 0
soup b cpu=2 migrate=0 # soup 1: receives, never sends
soup c budget=20000 observe
```

Each soup directory is set up as for a single `tierra`: an `si` file and
its genebank directory. Its output goes to `run.out` there, and its
genebank, `soup_out`, `core_out` and `tierra.log` are written there as
usual. `observe` adds `--observe=DIR/observe.sock`, so `tierra-gui` and
`tierra-observe` can watch that soup. At the end, `tierra-multi` prints
each soup's status, epochs, instructions, cells and migrants.

## How it works

- **One process per soup** (P7-1). `tierra-multi` creates a POSIX shared
  memory segment (`tierra/multisoup.h`), starts one `tierra` per soup with
  `--soup=I --shm=NAME`, and waits for all of them. If one ends early, it
  stops the others, which would otherwise wait for ever, and fails.
- **Epochs** (P7-3). In each epoch a soup runs its instruction budget, to
  the end of the slice that reaches it, then waits at a barrier shared by
  all soups. An empty soup ends its epoch at once and can be recolonized.
  The run lasts the configured number of epochs; `alive` in `si` is not
  used.
- **Migration** (7a). When a daughter becomes independent (`divide`, mode
  2), with probability 1 in `migrate` it emigrates to a linked soup chosen
  with the soup's own RNG: its memory goes into a mailbox and the cell is
  reaped, as V6.02 did with an ejected daughter (`EjectRate`). After the
  barrier, each soup inserts the epoch's immigrants in a fixed order,
  first by source soup and then in the order they were sent, at a place
  its own RNG chooses. If the soup is full, the reaper makes room, as for
  an inoculation. Immigrants enter the bottom of the reaper queue.
- **Determinism.** Seeds come from the run seed and the soup index. Each
  soup's RNG draws only inside the soup, the mailboxes are double-buffered
  by epoch parity, and the insertion order is fixed, so neither timing nor
  CPU placement can change a result. Pinning (`cpu=N`) is for throughput
  only; nothing a creature can sense depends on the host.
- **Mailboxes** hold 64 KB of migrants per pair of soups and epoch. A
  migrant that does not fit is lost, and counted.
- **Without `--soup`**, `tierra` runs exactly as before: G1 holds.

## Gate G7

```
tools/compare-multi [-n SOUPS] [-e EPOCHS] [-m MIGRATE] [-T ring|full] CASE
```

runs SOUPS copies of a reference case four times, pinned to CPUs, again,
pinned in reverse order, and unpinned, and compares every soup of every
run with the first run (`tools/ref-hash`).

## Genebanks across soups

Each soup keeps its own genebank and names (P7-4); `0045aaa` is only
unique within a soup. `tools/merge-genebanks GB-DIR...` reads them all
with `arg` (on copies) and prints one table: each distinct genome by a
hash of its opcodes, its size, and its name and first appearance in each
soup.

## Not yet

- Model 7b: the network instructions (`getipp`, `surf`, `split`, `csync`,
  ...) on this transport, sensing the state published at the last
  barrier.
- Multi-soup views in `tierra-gui` (small multiples, a migration matrix,
  common time axis). Each soup can already be watched on its own.
- Resuming a multi-soup run from its checkpoints: the mailboxes and the
  epoch count are not saved.
