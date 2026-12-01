# Semantics of undefined behaviour in Tierra V6.02

Phase 0, step 3, 2026-11-29. This file records what the reference build
does at every place where V6.02 relies on undefined behaviour. The C23 code
(Phase 3) must implement exactly this, explicitly. A site may be changed
only by a recorded decision.

## Method and evidence

- **Reference build.** `build-fedora.sh` at commit `ff63165`:
  `gcc -std=gnu89 -DSHADOW`, `-g`, no optimization, GCC 16.2.1, x86-64.
- **Static.** The reference binary was disassembled (`gdb disassemble /s`)
  at every `-Wsequence-point` site.
- **Optimizer.** An `-O2` build from the same commit was compared with the
  reference on 13 cases:
  - R0 `si0` at 20 M instructions;
  - R1 `si1`, `si2`, `si3` and `si8` at 10 M;
  - R2 `DiskBank=0`, `SizDepSlice=1` and `MalMode` 0-4 and 6 at 10 M.

  All 13 are identical in every artifact: exit status, `run.out`,
  `tierra.log`, `soup_out`, soup and RNG state, and genebank.
- **UBSan.** A build with `-fsanitize=undefined -fno-sanitize=alignment`
  ran the same 13 cases. Its outputs are identical to the reference. Its
  reports are listed below. UBSan reports each site only once per run.
- Local evidence: `runs/phase0/step3/O2/` and `runs/phase0/step3/UBSan/`.

## 1. Unsequenced modifications (`-Wsequence-point`)

All six are undefined in every C standard, including C23: the object is
modified twice without sequencing. The reference build stores the
increment, reloads it, applies `%`, and stores again.

| Site | Code | Reference behaviour | C23 semantics |
| --- | --- | --- | --- |
| `instruct.c:1503` `push` | `sp = ++sp % STACK_SIZE` | `sp = (sp + 1) % STACK_SIZE` | same, written out |
| `instruct.c:1544` `stup` | `sp = ++sp % STACK_SIZE` | `sp = (sp + 1) % STACK_SIZE` | same, written out |
| `instruct.c:798` `ReadPGbfVal` | `buf[ri] = (++buf[ri]) % siz` | `buf[ri] = (buf[ri] + 1) % siz` | same, written out |
| `instruct.c:812` `WritePGbfVal` | `buf[ri] = (++buf[ri]) % max` | `buf[ri] = (buf[ri] + 1) % max` | same, written out |
| `instruct.c:813` `WritePGbfVal` | `buf[wi] = (++buf[wi]) % max` | `buf[wi] = (buf[wi] + 1) % max` | same, written out |
| `instruct.c:917` `togbf` | `B = (B)++ % 3` | Stores `(B + 1) & 3` first, then overwrites it with `old % 3`. The flag is **unchanged** for B = 0, 1, 2. B = 3 becomes 0. | `B = B % 3` |

- **`togbf` ("toggle bits flag") is a no-op in V6.02.** The intent was
  probably `B = (B + 1) % 3`. No opcode map in the repository uses
  `togbf`, so no reference case reaches it.
- **Keep or fix.** The C23 code keeps the observed behaviour. Fixing it to
  the intended meaning is a separate, recorded decision, and it would
  change behaviour only for an instruction set that maps `togbf`.
- The buffer sites are live for instruction sets 1, 2, 3 and 7 (`get`,
  `put`, `puticc`).

## 2. Signed integer arithmetic

V6.02 does register arithmetic in `int` (`I32s`). The reference build
behaves as two's-complement wrap-around, at `-O0` and at `-O2`.

**Sites reached in the reference cases** (UBSan):

| Site | Operation | Reached in |
| --- | --- | --- |
| `instruct.c:1373` `add` | `sval + sval2` overflows | `si1`, `si2`, `si3` |
| `decode.c:777` `pmovid` | `tval0 + tval2` overflows | `si3` |
| `decode.c:878` `pmovii` | `tval0 + tval2` overflows | `si3` |
| `decode.c:881` `pmovii` | `ad(tval0)` negates `INT_MIN` | `si1` |
| `decode.c:1145` `decjmp` | `ad(tval)` negates `INT_MIN` | `si1` |

No UB was reported for `si0`, `si8` or any R2 case.

**Semantics required of the C23 code:**

- **Register `+`, `-`, `inc`, `dec`, `shl` and negation wrap modulo
  2^32.**
  - Compute in `uint32_t` and convert back to `int32_t`.
  - The conversion of an out-of-range value is implementation-defined in
    C23. GCC and Clang document it as modulo 2^n. The build asserts this
    with `static_assert` on known values.
- **`-INT_MIN` is `INT_MIN`.**
- **`ad(A)` maps a value into `[0, SoupSize)` exactly as V6.02 does:**
  - for `A >= 0`: `A % SoupSize`;
  - for `A < 0`: `(SoupSize - ((-A) % SoupSize)) % SoupSize`, with `-A`
    wrapping and `%` truncating toward zero.
  - So for `A == INT_MIN` and `SoupSize == 60000`, `-A` is `INT_MIN`,
    `INT_MIN % 60000` is `-23648`, and the result is **23648**. A
    mathematically correct modulo would give 36352. The C23 code must
    give 23648.
- **`mo(A, B)`** follows the same rule with `B` in place of `SoupSize`.

## Implementation (Phase 3, step 5, 2026-11-30)

- **Section 1.** The six sites are written out as ordered statements with
  the reference results: `sp = (sp + 1) % STACK_SIZE` (twice),
  `buf[i] = (buf[i] + 1) % n` (three times), and `B = B % 3` in `togbf`,
  with a comment that keeps the no-op visible.
- **Section 2.** `tierra.h` has `tadd32`, `tmul32`, `tneg32` and `tshl32`,
  which compute in `uint32_t` and convert back. Two `static_assert`s
  check that the conversion to `int32_t` is modulo 2^32.
  - `ad()` and `mo()` negate with `tneg32`. Every argument of both is an
    `int32_t` (checked at compile time over every call site), so the
    macros keep their form.
  - `add`, `mul`, `shl`, `offset` (`offAACD`, `offBBCD`: `a + b * c`,
    added 2026-12-01 after UBSan reported it under Ray's network
    ancestor) and the `2 * sval` of `idiv` on division by zero use them,
    and so do the negated second value of `sub` (`decode.c`, the same
    day, same ancestor: `-INT32_MIN`) and the `2s` and `2s + 1` that
    `split` gives its two threads. `sub`, `inc` and `dec` are `add` with a decoded second
    value.
  - Every register read that adds `flaw()` (154 in `decode.c`, 16 in
    `instruct.c`) and the address sums of `pmovid` and `pmovii` use
    `tadd32`. `flaw()` touches no register, so the order of the two
    operands does not matter.
  - `mul` was not reported by UBSan in the reference cases; it wraps like
    the rest, as the reference build's `imul` does.
  - Not changed: soup addresses that are already in `[0, SoupSize)`
    (template search, `*f += flaw()`), `shr` (an arithmetic shift is
    implementation-defined, not undefined) and `int8_t` sums that cannot
    overflow.
- `tests/test_admo.c` (`meson test`) checks `ad`, `mo` and the four
  helpers, including `ad(INT32_MIN) == 23648`.

## 3. Reads outside the soup (Phase 3, 2026-11-30)

Found by AddressSanitizer in Phase 3. It reported nothing else in R0-a and
R1 `si1`-`si3` (recovery mode, every report collected).

- **Site.** `ctemplate` (`instruct.c`), the template search of `adr`,
  `call`, `jmp` and the other template instructions. Its NOP probes test
  `soup[f]` and `soup[b]` (four reads) before the search wraps with `ad()`.
  The start can lie outside the soup: `pputicc` (`puticc`, instruction sets
  1, 2 and 3) starts at `mm.p + mm.s` and `mm.p - 1`, so a cell at the top
  or at the bottom of the soup starts a few slots outside it.
- **What V6.02 read.** Heap bytes around the soup. An instrumented
  reference build logged every such start in all 16 soup cases: 45 in R1
  `si1` and 1220 in R1 `si3`, none elsewhere, at offsets `60000`-`60002`
  and `-1` to `-5`. Every byte read was 0. Behind the soup that is padding
  in the same heap chunk; in front of it, the high bytes of the malloc
  chunk header. (At `-6` the header would give `0xEA`; no case reaches it.)
- **C23 semantics (D14).** A probe of a slot outside `[0, SoupSize)` reads
  instruction 0 (`tsoup_probe`). This reproduces every observed V6.02 run
  and no longer depends on the heap.
- **Intended semantics, for the D14 batch.** The start should wrap with
  `ad()`, as every later step of the search does. That changes evolution in
  R1 `si1` and `si3` and needs the regenerated reference.

## 4. The wall clock (`ttime`, 2026-12-01)

- **V6.02.** `ttime` puts `gettimeofday()` seconds into a register. It is
  in every opcode map, and Ray's network ancestor `0960aad` descends into
  creatures that execute it, for instance as the elapsed time of two
  `ttime`. Such a creature depends on the speed and the load of the host.
- **Found** analysing a three-soup run of `0960aad`: two runs of the same
  setup parted after 55-115 million instructions, also in a single soup.
  With the clock pinned to a constant (any value) two runs stayed
  identical, and a clock that advanced one second per call parted from
  the pinned one at 69.4 million instructions, in one slice of one cell:
  five soup bytes held `1` and `36` instead of `0`.
- **C23 semantics (D15).** `ttime` returns the soup's own clock,
  `InstExe.m`: millions of instructions executed, about seconds on the
  machines V6.02 ran on, and the same in every run.
- Other wall-clock reads stay as V6.02 had them, because no creature can
  see them: the `Speed` statistic, the genebank's `clock` field, the
  cells' `birthtime` (read only by thread analysis) and the CPU load
  limit.

## 5. Not covered here

- **Uninitialized reads.** UBSan does not detect them. They are checked in
  Phase 3 (gate G4), with Valgrind or MSan.
- **UB on error paths.** The `si1` failure in a plain build (no `SHADOW`)
  prints a stack address as a string. That path is fixed in Phase 3. It
  is not reached by the reference build.
- **Instruction set 7 (diploid) and the network set.** Neither runs in
  the reference build (D10, D2).
