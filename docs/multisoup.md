# Multiple soups on one machine

Phase 7 of `docs/modernization-plan.md`: several soups run side by side
and exchange creatures, deterministically. This replaces network Tierra,
which Phase 1 removed. Model 7a, the island model, and model 7b, Ray's
network instruction set with his network ancestor, both run on this
transport.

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
soup d offset=5000000  # soup 3: WorldOffset 5,000,000 in place of si's
```

`offset=N` sets the soup's `WorldOffset`, the phase shift of world W in
work units (`docs/world-sketch.md`), in place of the value in its `si`
file; it reaches the soup through the shared memory, and a soup without
world W ignores it. `tools/e-demo -k` writes it for every soup.

`agora size=N [entries=N] [promote=N] [halflife=N] [floor=N] [sham]` on
a line of its own gives the run an agora (`docs/agora-sketch.md`): the
last N slots of every soup hold the code the soups share, and every soup
checks at each barrier that its agora equals the others'. `agora-seed
NAME` (up to 8 lines) enters a genotype of each soup's genebank at the
start. Steps A2 and A3 of `docs/agora-plan.md` built the block, the
mirror, the seeds, promotion and the quota; step A4 the observer's
`AGORA` frame (`docs/observer.md`), the strip under the maps in
`tierra-gui --multi` (`docs/gui.md`) and `tools/e-demo -k N -g
'size=65536'`, which writes the line.

`tournament every=N [top=K] [copies=C] [sham]` (step A6,
`docs/tournament-sketch.md`) needs the agora and two soups or more, and
every soup needs world W.
- Every N epochs each soup is scored: its tasks credited in the round
  times (1 + its share of the other soups' uses of its agora entries).
- The soup with the lowest score dies and is reseeded with C cells of
  each of the K most numerous genotypes of the highest (defaults 8 and
  4). `sham` does all but the reseed.
- Each soup writes `tournament.tsv`, one line per round.
- `tools/e-demo -T 'every=250'` writes the line.

Also `observe` on a line of its own (every soup gets an observer socket)
and `netdivide` (model 7b, below). `tierra-multi` writes `soups.list` next
to the configuration: index, directory and observer socket of each soup,
which `tierra-gui --multi` opens.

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
- **A soup does not stop on its own** in a multi-soup run: `DropDead` and
  `MinSpeed` would end the process and leave the others waiting at the
  barrier. An empty or sterile soup keeps running its epochs and can be
  recolonized.
- **Stopping.** An observer `quit` to any soup ends every soup at the end
  of the same epoch: each publishes the request before the barrier and
  all read the same slot after it. Each soup saves as at the end of a run.
  SIGTERM, SIGINT or SIGHUP to `tierra-multi` terminates every soup (no
  save), rather than leaving them running.

## Model 7b: the network instructions

The instructions of V6.02's network version, in `tierra/multisoup.c`,
with the network replaced by the soups of the run. They are in the
instruction table for any opcode map that names them (`gb-Net9`); without
`--soup` they only set the error flag.

- **Nodes.** Soup I is node I + 1. The node map of a soup is the soup
  itself, then the soups it is linked to, in index order (V6.02's map also
  held the local node). `StrictIP` is 1, as V6.02's default: an address
  must be a node of the map.
- **`getip`** puts the node of the cell's next map entry into a register;
  each cell walks the map from the local node, as `ReadIPMap` did.
- **`getipp`, `getippf`** write a 64-byte record into the soup at the
  address in a register, in V6.02's layout (tag, node, port, ranID,
  length, then the 11 fields of `TPingData`), little-endian on every host.
  The data are what that soup published at the last barrier: its
  fecundity and age averages, its instruction budget as the speed, its
  cell count, its soup size, and the epoch as its clock.
- **`surf`, `surff`** (`migrate`) send the whole cell to the node in a
  register, through the mailboxes; it leaves this soup (`REAP_MIGRATE`).
  As in V6.02 the last cells and a cell that never reproduced do not
  move, and the local node is no move. A full mailbox sets the error flag,
  as missing bandwidth did.
- **`tpings`, `tpingr`.** A ping to another soup is answered after the
  next barrier: the reply waits for the cell, with signal `TPINGREPTAG`
  (1), and `tpingr` writes it into the soup like `getipp`.
- **Determinism.** What one soup publishes is written into one of two
  slots by epoch parity and read from the other, so no soup can change
  what another senses within an epoch.
- **`divide` with an address** (`netdivide`, in the configuration or per
  soup): as in V6.02's network version, the daughter of a `divide` whose
  address register holds another node is shipped there through the
  mailboxes and leaves this soup; address 0 or this soup's node keeps it;
  an address that is no node makes `divide` fail. It is off by default,
  because ordinary ancestors call `divide` with whatever their register
  holds: with it off nothing changes and no random number is drawn.
- **Not ported:** subnets (`EmigSubNetChk`); the cluster server map.

**Ray's ancestor `gb-Net9/0960aad` reproduces and ships its daughters.**
It allocates three times its size for the daughter (room for its ping
data) and needs `si-Net`'s parameters: `MovPropThrDiv = .3`,
`MaxCpuPerCell = 256`, `MaxMalMult = 3`. `tools/net-setup DIR` builds such
a soup (from `si0`, with those parameters, a 100,000-slot soup and the
`gb-Net9` genebank). Two such soups with `netdivide`, 1,000 epochs: about
45 cells each and some 420 daughters shipped each way, identical across
CPU placements and of the wall clock.

## Gate G7

```
tools/compare-multi [-n SOUPS] [-e EPOCHS] [-m MIGRATE] [-T ring|full] CASE
```

runs SOUPS copies of a reference case five times: pinned to CPUs, again,
pinned in reverse order, unpinned, and unpinned under a wall clock that
runs one second per call (`tools/fastclock.c`), and compares every soup of
every run with the first run (`tools/ref-hash`). CASE `net` runs Ray's
network ancestor with `netdivide`; it needs a long run, because its
descendants take tens of millions of instructions to evolve the habits
that would show a wall clock:

```
tools/compare-multi -n 3 -e 8000 net      # about 90 million each soup
```

CASE `eco` runs world W and ecology E (step A0 of `docs/agora-plan.md`):
the E7 demo settings of `tools/e-demo -k` in soups of 100,000, with
`WorldBits` 14 and `WorldPeriod` 5 M. The soups' `si` files say
`WorldOffset` 0; the phase shifts come as `offset=N` on the soup lines,
and each soup's `soup_out` must show its own. Run with more migration, so
that threads, colonies, artifacts, `take`, `try` and migrants all occur:

```
tools/compare-multi -n 3 -e 3000 -m 5 eco # about 47 million each soup
```

CASE `agora` is `eco` with an agora of 8,192 slots and `promote=2`,
seeded with the library of `tools/egen.py` (`docs/agora-sketch.md`);
run it the same way.

The fast clock run exists because of D15: until 2026-12-01 `ttime` read
the wall clock, and runs of the network ancestor parted after 55-115
million instructions with the load of the machine (`docs/semantics.md`,
section 4). The four placements did not show it, since they ran at the
same speed.

## Genebanks across soups

Each soup keeps its own genebank and names (P7-4); `0045aaa` is only
unique within a soup. `tools/merge-genebanks GB-DIR...` reads them all
with `arg` (on copies) and prints one table: each distinct genome by a
hash of its opcodes, its size, and its name and first appearance in each
soup.

## In the GUI

`tierra-gui --multi DIR/soups.list`, or New run with more than one soup or
the network ancestor, shows every soup: their maps side by side, cells of
all soups on one time axis, and a matrix of the migrants from soup to soup
in the last interval (`docs/gui.md`).

## Not yet
- Resuming a multi-soup run from its checkpoints: the mailboxes and the
  epoch count are not saved.
