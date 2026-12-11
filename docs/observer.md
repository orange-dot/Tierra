# Observer interface

The simulator is the only authority over a run. Clients, such as the
headless `tierra-observe` and later the GUI, observe it through a socket
and send a few commands. This document describes the protocol;
`tierra/observer_proto.h` is its reference in code. Phase 4 of
`docs/modernization-plan.md` sets the requirements.

## Starting

```
tierra si --observe                 # $XDG_RUNTIME_DIR/tierra/<pid>.sock
tierra si --observe=/path/to.sock   # an explicit path
tierra si --observe-paused[=PATH]   # the same, but start paused
```

`--observe-paused` stops the run before its first slice, at instruction 0,
until a client resumes or steps it. A client that only steps the run then
samples it at instruction counts that depend on the run alone, not on when
it connected or how fast it reads: each `CMD_STEP` starts from the pause
point of the one before. Without a client the run waits for ever.

The flag is taken out of the command line before anything else reads it,
so `tierra si --observe` does not open the menu, as `tierra si x` does.
The simulator writes nothing about the observer to its output; a client
finds the socket from the process id, or `tierra-observe` takes the only
socket in `$XDG_RUNTIME_DIR/tierra/`. The socket is removed at exit.

## How the simulator serves clients

- **One thread, no locks.** Between two slices, in the simulator's only
  thread, `ObsTick` checks an instruction counter. Every 100,000
  instructions it accepts new clients, reads their requests, builds the
  replies and sends what the sockets take without blocking. It blocks only
  while the run is paused.
- **Snapshots read the state and nothing else.** Building a reply calls no
  function with side effects: no RNG, no genebank access on disk, no
  allocator of the simulator. A genome that is only on disk is not
  available.
- **A client cannot slow the run down or change it.**
  - Each client has two frame queues of up to 8 frames each: one for
    the `EVENTS` and `SIZEPOP` streams, one for everything else (replies
    to requests, `BIRTHS`). When a queue is full, its oldest frame that
    has not started sending is dropped as a whole, and the next frame
    that starts sending states how many were dropped. (Until step E7
    there was one queue, and a stream of `EVENTS` frames, one at every
    poll, pushed out the replies to the requests of a client subscribed
    to them while the run went at full speed.) A
    client that counts its replies must count dropped frames as answered,
    or it waits for ever.
  - A client that closes its socket right after a command (`quit`) has
    that command done: once a reply cannot be sent, the simulator sends
    nothing more to that client but reads what it sent before it closed.
  - A frame that has started sending is completed, or abandoned with the
    client.
  - Command replies (`ACK`, `ERROR`) use a separate queue of up to 64,
    which is always sent first and never dropped. The simulator tries to
    send them after every request it handles, so the queue fills only when
    the client does not read. If it overflows, the client is disconnected
    and the run continues.
  - At most 8 clients; more are closed on connect.
  - The one exception: `BIRTHS` frames (`SUB_BIRTHS`) are never dropped.
    While a subscriber's frame queue is full, the simulator waits for it
    to read, so a subscriber that stops reading stops the run (but does
    not change it). A subscriber must keep reading.
- **Gate G5** (`tools/compare-observe`) runs every soup case with no
  client, with a client that reads as fast as it can, with one that
  asks and never reads, and started paused with a client that steps it
  1,000,000 instructions at a time (`tools/obs-sample -B`, which also
  takes every `BIRTHS` frame). All four must give the G1 reference
  outputs; for the stepping client, after the
  `observer:` lines its commands add to `tierra.log` are removed.

## Messages

Transport: a Unix-domain `SOCK_SEQPACKET` socket, one message per packet.
Every message has a 12-byte header:

| Offset | Size | Field |
| ---: | ---: | --- |
| 0 | 4 | magic `TOBS` |
| 4 | 2 | protocol version, 1 |
| 6 | 2 | message type |
| 8 | 4 | payload length, after the header |

All integers are little-endian. `f64` is an IEEE double, little-endian.
A label is 4 bytes: the three letters of a genotype label and a 0. A
string is a `u16` length and the bytes, no terminator.

### Client to simulator

Every request starts with a `u32` request id, which the reply carries.

| Type | Name | Payload after the id | Reply |
| --- | --- | --- | --- |
| `0x01` | `REQ_SOUPMAP` | | frame `SOUPMAP` |
| `0x02` | `REQ_CELLS` | | frame `CELLS` |
| `0x03` | `REQ_GENOTYPES` | | frame `GENOTYPES`, or `ERROR` 3 without the genebank |
| `0x04` | `REQ_STATS` | | frame `STATS` |
| `0x05` | `REQ_GENOME` | `u32` size, label | frame `GENOME`, or `ERROR` 2 |
| `0x06` | `SUB_SIZEPOP` | | `ACK`; then a `SIZEPOP` frame at every poll in which a population changed |
| `0x07` | `REQ_VAR` | string: a soup_in variable name | `VALUE`, or `ERROR` 4 |
| `0x08` | `REQ_MIGRATION` | | frame `MIGRATION` |
| `0x09` | `SUB_BIRTHS` | | `ACK`, or `ERROR` 3 without the genebank; then a `BIRTHS` frame at every poll with an event |
| `0x0a` | `REQ_EXP` | | frame `EXP` |
| `0x0b` | `REQ_WORLD` | | frame `WORLD` |
| `0x0c` | `REQ_EMAP` | | frame `EMAP` |
| `0x0d` | `SUB_EVENTS` | | `ACK`; then an `EVENTS` frame at every poll with an ecology event |
| `0x0e` | `REQ_ARTIFACT` | `u32` slot | frame `ARTIFACT`, or `ERROR` 2 when the slot holds no artifact |
| `0x0f` | `REQ_SOUP` | `u32` address, `u32` n | frame `SOUP` |
| `0x10` | `CMD_PAUSE` | | `ACK` |
| `0x11` | `CMD_RESUME` | | `ACK` |
| `0x12` | `CMD_STEP` | `u64` instructions | `ACK` |
| `0x13` | `CMD_SAVE` | | `ACK`, after `WriteSoup(0)` |
| `0x14` | `CMD_SET` | string: `Name = value` | `ACK`, or `ERROR` 4 |
| `0x15` | `CMD_QUIT` | | `ACK`; then the run ends: the simulator saves and exits as at the end of any run |
| `0x16` | `REQ_AGORA` | | frame `AGORA` |

Commands are written to `tierra.log` when it is on (`observer: pause at
M,I`, `observer: set GenPerBkgMut = 16 at M,I`). `CMD_SET` goes through
the same code as the menu's "alter variable" (`AlterVar`, `frontend.c`):
only variables that may change while running are accepted, and turning
the genebank or thread analysis on or off opens or closes them. Setting a
variable changes the run from then on. `CMD_STEP` runs at least the given number of instructions and
pauses at the next slice boundary; the simulator does not stop inside a
slice. When it pauses, the client that asked for the step gets
`STEP_DONE` with the step's request id. A pause, resume, quit or newer step
cancels the notice. While running, requests are read only every 100,000
instructions, so a client that wants a snapshot at the pause point waits
for `STEP_DONE` before it asks. While paused, the simulator answers
requests and nothing else.

### Simulator to client

| Type | Name | Payload |
| --- | --- | --- |
| `0x80` | `HELLO` | `u32` pid, `u32` soup size, `u32` state (0 running, 1 paused), `u64` InstExe, `u32` InstNum, then InstNum strings: the mnemonic of each opcode, from the simulator's opcode map; then `u32` RAM's first slot and `u32` its size, 0 and 0 without RAM (step A7, `docs/ram-sketch.md`) |
| `0x81` | `FRAME_BEGIN` | `u32` frame id, `u32` request id, `u32` kind, `u64` InstExe at the snapshot, `u32` frames dropped before this one, `u32` frame payload length |
| `0x82` | `FRAME_CHUNK` | `u32` frame id, `u32` offset, then up to 16 KB of the frame payload |
| `0x83` | `FRAME_END` | `u32` frame id |
| `0x90` | `ACK` | `u32` request id, `u32` state, `u64` InstExe |
| `0x91` | `ERROR` | `u32` request id, `u32` code (1 malformed, 2 no genome, 3 no genebank, 4 no such variable), string |
| `0x92` | `VALUE` | `u32` request id, string name, string value |
| `0x93` | `STEP_DONE` | `u32` request id of the `CMD_STEP`, `u64` InstExe at the pause |

`HELLO` is sent once, on connect. A frame is a `FRAME_BEGIN`, its chunks in
order and a `FRAME_END`. InstExe counts instructions: millions times
1,000,000 plus the rest.

### Frame payloads

**`SOUPMAP` (kind 1).** `u32` n, then n genotypes (`u32` size, label): the
dictionary of this frame. Then `u32` soup size and one `u32` per slot: 0
for free memory, otherwise 1 plus the index of the genotype in the
dictionary, with bit 31 set for daughter memory (marked with the mother's
genotype). At 60,000 slots a frame is about 240 KB. Ids are local to the
frame; a client keeps colors by size and label.

**`CELLS` (kind 2).** `u32` n, then per cell in slicer-queue order, 40
bytes: `u32` address, `u32` size, `u32` daughter address, `u32` daughter
size, `u32` genotype size, label, `u32` CPUs, `u32` instructions executed,
`u32` birth time, `u32` fecundity.

**`GENOTYPES` (kind 3).** `u32` n, then per genotype with a population in
the soup, 36 bytes: `u32` size, label, `u32` population, `u32` memory
(population times size), `u32` origin InstExe millions, `u32` origin
InstExe rest, `u32` parent size, parent label, `u32` largest population.

**`STATS` (kind 4)**, 116 bytes, the fields of the simulator's report:

| Offset | Field |
| ---: | --- |
| 0 | `u64` InstExe |
| 8 | `f64` Generations |
| 16 | `u32` NumCells, NumGenotypes, NumSizes, Speed, RateMut, RateMovMut, RateFlaw, AgeAvg, AverageSize |
| 52 | `f64` AvgPop, FecundityAvg, RepInstEff |
| 76 | `u32` births, deaths, MaxPop, MaxGenPop size |
| 92 | MaxGenPop label |
| 96 | `u32` MaxMemry, MaxGenMem size |
| 104 | MaxGenMem label |
| 108 | `u32` NumGenDG, GeneBnker |

The averages are those of the last report the simulator printed.

**`SIZEPOP` (kind 6)**, sent unasked (request id 0) to subscribed
clients: `u32` n, then n pairs of `u32` size and `u32` population, for
the size classes whose population changed since the last poll. These are
the events the audio server (`-Dtieaudio=true`) sends one by one at every
birth and death, gathered per poll; they need the genebank on. A client
that counts its replies ignores frames with request id 0.

**`EXP` (kind 9)**: the experiment state (`tierra/experiment.c`). `u32`
active (1 when the opcode map names an experiment instruction), `u32` n,
then n `u64`: the work units executed, then the use counters: `movix`
executions, those with `dx & mask != 0`, and `rndD` executions; world W's
`inp` and `out` executions and the first credits of each of the nine
tasks; ecology E's 18 counters (`split`, `join`, `divc` and its joins and
full colonies, colony deaths and their members, `lay`, artifacts reaped
and used, `take` with its instructions and source classes, `try` with its
hits and steps; the names and order are `EXP_NAMES` in `tools/tobs.py`).
In a sham map the shams count the same, so the second counter is the
number of copies a working `movix` would have changed. All zero without
an experiment. A client reads n values and ignores any it does not know.

**`BIRTHS` (kind 8)**, sent unasked (request id 0) to subscribed
clients, never dropped: every birth and genotype change since the last
poll, counted. `u32` events lost for want of memory in the simulator
(0 unless allocation failed), `u32` n, then n records of 48 bytes:

| Offset | Field |
| ---: | --- |
| 0 | `u32` kind: 1 a mother divided, 2 a living cell's genome changed (mutation), 3 a cell was injected |
| 4 | `u32` parent size, label |
| 12 | `u64` parent origin InstExe |
| 20 | `u32` child size, label |
| 28 | `u64` child origin InstExe |
| 36 | `u32` count |
| 40 | `u64` InstExe of the first such event in the poll |

A genotype is its size, label and origin: Tierra gives the label of a
genotype that was not saved to a later genotype, so size and label alone
can name two genotypes in one run. The parent of a division is the
mother's genotype, of a mutation the cell's genotype before it, of an
injection the parent in the injected genotype's record (`0666god` for an
ancestor). An origin is `0xFFFFFFFFFFFFFFFF` when that genotype is not in
memory (injections: always for the parent). The event at a genotype's
origin is the one that created it, so these frames give the full parent
tree of a run, saved genotypes or not. Events happen only where the
simulator divides, mutates or injects (`bookeep.c`, `diskbank.c`) and are
counted there only while a client is subscribed; counting reads the
genebank in memory and changes nothing. A run's inoculation, before any
client connects, and events after the last poll of a run that ends by
itself are not sent; a client that steps the run to its end and quits
gets every event of the run after it subscribed.

**`WORLD` (kind 10)**, world W and ecology E (`docs/world-sketch.md`,
`docs/ecology-sketch.md`, section 14): `u32` world on (0: nothing
follows), `u32` E flags (bit 0 E on, 1 colonies, 2 artifacts, 3 task
pools), then

| Offset | Field |
| ---: | --- |
| 8 | `u64` phase, period, offset (in work units) |
| 32 | `u32` WorldBits, rewarded task mask, live cells |
| 44 | 9 `u32`: live cells credited with each task, NOT ... EQU |
| 80 | `u32` colonies of two or more, their members, artifacts, artifact memory |
| 96 | 4 `u32`: cells with 1, 2, 3, 4 or more CPUs |

112 bytes; with task pools (flag bit 3, `WorldInflow` not 0; ED38) 9
`u32` more at 112, each pool's level in thousandths of a full bonus, 148
bytes. The task counts are over the cells of the slicer queue.

**`EMAP` (kind 11)**, the cells for the soup map of a world W run: `u32`
world on (0: nothing follows), `u32` n, then per cell in slicer-queue
order 36 bytes and its instruction pointers: `u32` slot (array times
`CelArSiz` plus element), `u32` address, `u32` size, `u32` daughter
address, `u32` daughter size, `u16` tasks done, `u16` tasks that count
(the colony's union with colonies on, else those done), `u32` colony
serial (0 without colonies), `u32` founder slot (the own slot without
colonies), `u16` CPUs c, `u16` 0, then c `u32` instruction pointers. Then
`u32` m artifacts in reaper-queue order, 44 bytes each: `u32` slot,
address, size, serial, uses, `u64` work units when laid, `u64` at the last
use, `u32` layer size, layer label. Then (from step E4) `u64` the work
units now, for the artifacts' ages; a client that reads older frames
takes the field as absent when the frame ends before it. Then (from step
A4, only with an agora, `docs/agora-sketch.md`) `u32` k records of the
agora's entries in this soup, which are in neither queue: 52 bytes each,
the 44 of an artifact (layer size 0, no label, laid and last use 0) and
`u32` the entry's aid and `u32` its origin soup. A sham agora has no
records. About 40 bytes a cell.

**`ARTIFACT` (kind 13)**, the answer to `REQ_ARTIFACT` (ecology E with
artifacts): the artifact record as in `EMAP` (44 bytes), `u32` the FNV-1a
32 hash of its code when it was laid, `u32` royalties (tasks credited to
its layer for an `out` in it), `u32` shields (uses that moved its layer
down the reaper queue), `u32` the layer's slot plus 1 while the layer
lives, else 0 (these three from step E4b), `u32` n, then its n opcodes,
one byte each, then (from step A4) `u32` the aid of the agora entry the
record holds (0: an ordinary artifact) and `u32` its origin soup. The
hash shows whether the code has changed since (only a mutation can
change it: no cell can write an artifact).

**`EVENTS` (kind 12)**, sent unasked (request id 0) to subscribed
clients: `u32` events dropped since the last frame, `u32` n, then n
records of 32 bytes: `u32` kind, `u64` work units, five `u32` fields
(`docs/ecology-sketch.md`, section 14, gives the kinds 1-6 and their
fields). At most 4,096 events are kept per poll. Events are gathered
only while a client is subscribed. Kinds 1 (a daughter joined her
mother's colony) and 2 (a colony of two or more died; its cause is the
`REAP_` code of `tierra.h`) come from step E3, kinds 3 (an artifact was
laid) and 4 (an artifact was reaped; its age in whole millions of work
units) from step E4; kind 5 (a transfer: source address, destination
address, `n | class << 8 | sham << 15` with class 0 a living cell, 1 an
artifact, 2 dead code, the FNV-1a 32 hash of the copied code, the
taker's slot) from step E5, sent for every `take` that found a source,
also when nothing was copied; kind 6 (a trial: the cell's slot, the
entry address, the steps, the mask with bit 15 for the sham, the cell's
address) from step E6; kind 7 (a use of an agora entry: its aid, its
origin soup, the user's genome size, the user's label in the low three
bytes with the kind of use in the top byte (0 entered, 1 taken, 2
tried), the user's slot) from step A5b of `docs/agora-plan.md`. Artifacts dropped when the whole soup dies (the
last cell is reaped) send no event.

**`SOUP` (kind 14)**: `u32` address (the request's, modulo the soup
size), `u32` n (the request's, at most the soup size), then the opcodes
of the n slots from the address, wrapping, one byte each. Any run.

**`AGORA` (kind 15)**, multi-soup runs (step A4,
`docs/agora-sketch.md`): `u32` on (0: no agora, nothing follows), then
16 `u32`: the parameters size, entries, promote, halflife, floor and sham
(1 for a sham agora); the number of soups, this soup, the barrier of the
last update (0 before the first) and the block's first address; and the
counters of `AGOR` (promotions, duplicates dropped, too big, refused for
want of room, evictions, compactions). Then per soup 16 bytes: `u64` the
decayed uses of its entries by the other soups, `u32` its share in slots
and `u32` the slots its entries fill (the shares of the last update;
before the first, size divided equally). Then `u32` n entries in aid
order, 48 bytes each: `u32` aid, origin soup, place (from the block's
first address), size, the FNV-1a 32 hash of the code, the barrier it
entered at, `u64` its decayed uses by the soups other than its origin,
`u32` this soup's uses of it in the current epoch, `u64` in the run, and
`u32` its record's slot plus 1 (0 without one: the sham). The entries,
parameters and shares are the same in every soup at a barrier; the uses
are this soup's.

**`MIGRATION` (kind 7)**, multi-soup runs: `u32` number of soups (0
outside a multi-soup run), `u32` this soup, `u32` epoch, then per soup
`u64` migrants mailed to it and `u64` migrants inserted from it, since
the start.

**`GENOME` (kind 5).** `u32` size, label, `u32` n, then n opcodes, one
byte each. The mnemonics come from `HELLO`, the same table `arg` decodes
with.

## Recording

`tierra-observe --record FILE` writes every packet it receives, unchanged
and back to back. Each packet carries its own length, so the file can be
read packet by packet, and it is the replay format of `tierra-gui`
(`docs/gui.md`). While recording it also asks, once, for the genome of
every genotype and parent it sees, at most 32 with each genotype table,
so that a replay can show them; genomes no longer in memory are answered
with `ERROR` 2.

## `tierra-observe`

```
tierra-observe [-s SOCKET | -p PID] --dump [-w LIST] [-n ROUNDS] [-i MS]
tierra-observe [-s SOCKET | -p PID] --record FILE [-w LIST] [-n ROUNDS]
tierra-observe [-s SOCKET | -p PID] --stall
tierra-observe [-s SOCKET | -p PID] --cmd pause|resume|save|step N
tierra-observe [-s SOCKET | -p PID] --genome SIZE LABEL
```

`-w` takes any of `soupmap`, `cells`, `genotypes`, `stats` (default:
these four), `world`, `emap`, `agora`, `soup` (the whole soup each
round), `sizepop` and `events` (subscriptions).
`--dump` and `--record` request the next round when the previous one has
arrived.
