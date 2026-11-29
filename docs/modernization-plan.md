# Tierra modernization plan: C23 core and a new Linux GUI

Status: draft, 2026-11-29. Nothing below is implemented yet. The only
changes so far are the build-only additions on `fedora-build`
(`build-fedora.sh`, `compat/termio.h`, `.gitignore`, a README section).

This is an altered version of Tierra V6.02 (Copyright (c) 1990-2004
Thomas S. Ray). See [Licensing](#licensing) for how the changes are
documented and marked.

## Goals

- A core simulator in C23 that builds without warnings on current GCC and
  Clang (`-std=c23 -Wall -Wextra -Wpedantic -Werror`) on Linux.
- The same evolution as V6.02. For the same parameters, seed and
  instruction set, the modernized simulator produces bit-identical
  birth/death logs, genebank contents and statistics.
- A new observer GUI on GTK4 and libadwaita. It runs natively on Wayland,
  in a separate process, and does not perturb the run it observes.

## Non-goals

- Changes to the virtual machine, the instruction sets, the slicer, the
  reaper, the mutation model or the genebank file format.
- New simulation features.
- Windows, macOS or other non-Linux platforms.
- A compatible replacement for the Beagle protocol.

## Baseline (measured 2026-11-29)

| Component | Lines of C | Role |
| --- | ---: | --- |
| `tierra/` | 54,000 | simulator, `arg`, analysis tools, bundled XDR, network, audio, Windows library |
| `Bglcom/`, `Bglserv/`, `Bglclnt/`, `Bgl-GUI_X11/`, `Bgl-UI_stdio/` | 38,000 | Beagle protocol, server and clients |
| `clstrsrvr/` | 1,500 | cluster server for network Tierra |

- Build: autoconf 2.13, `rpcgen`, libtirpc. Builds on GCC 16 only with
  `-std=gnu89`, the tirpc flags and the `termio.h` shim (`build-fedora.sh`).
- The default build uses `-g` and no optimization (`DEBUG=yes` in
  `Makefile.in`), with `FRONTEND=bgl` and `NET` off.
- The `tierra` build gives 23 warnings. Six are `-Wsequence-point` in
  `instruct.c`, in instruction execution.
- About 1,000 functions use K&R definitions. About 683 lines are
  `#if`/`#ifdef` for old platforms (Mac, Amiga, DOS, Watcom, IBM3090,
  Windows).
- `tie_inc.c`, `arg_inc.c` and similar files are unity builds that
  `#include` other `.c` files.
- On Linux the `portable.h` types are `I8s` = `signed char`, `I16s` =
  `short`, and `I32s` = `int`. They keep their widths on LP64.
- The RNG is local (`trand.c`, from *Numerical Recipes*) and does not use
  libc `rand()`.
- Wall-clock time appears in recorded fields (`birthtime`, genotype
  `originC`, stdout dates), in the CPU-load sleep, and in the `NET` backlog
  timer. Phase 0 checks whether any of these affect evolution.
- Test inputs: soup configurations `si0`-`si3`, `si7`, `si8` and gene banks
  `gb0`-`gb3`, `gb7`, `gb8`, each with its own `opcode.map`. `gb0` has 21
  `.tie` genomes.

## Hosts (decided 2026-11-29)

| Host | Hardware | OS and tools | Role |
| --- | --- | --- | --- |
| H1 | i7-4600U (Haswell, 2C/4T), 8 GB, single channel | Fedora 44, GCC 16 | Reference host: all gates and reference artifacts |
| H2 | Core 7 240H (Raptor Lake, 6P+4E, 16 threads), 32 GB DDR5-5600, AVX2 without AVX-512 | Windows 11, with Tierra under **WSL2 Linux** (GCC); GUI through WSLg | Long runs, multiple soups (Phase 7), P/E core measurements |

- Code stays Linux-only. Windows is reached through WSL2.
- **References are per host.** Determinism is required on each host,
  between repeated runs. Bit-identity *between* hosts is not a gate.
- Every manifest and measurement records the host. On H2 it also records
  the core type (P or E).
- WSL2 has no hardware perf counters, so profiling stays on H1.
- Add `.gitattributes` with `eol=lf` for data files (`*.tie`, `si*`,
  `*.map`) before H2 clones the repository.
- H2 profile source: the `hostprobe-c23` snapshot of 2026-11-29 (local,
  not tracked).

## Decisions

These are proposed defaults. They need confirmation before Phase 1.

| ID | Decision | Default |
| --- | --- | --- |
| D1 | Beagle (protocol, server, X11 and stdio clients) | **Decided 2026-11-29: remove.** The new GUI replaces it. |
| D2 | Network Tierra and `clstrsrvr/` | **Decided 2026-11-29: remove.** Its idea comes back as multiple soups on one machine (Phase 7). |
| D3 | Audio (`tieaudsrv`, `tieaudcl`, `tie2pd`) | **Decided 2026-11-29: keep.** Modernize with the core, and extend to drive the Mamut Analog line of tonewheel91 over live ALSA MIDI (Phase 8). |
| D4 | Basic curses frontend (`FRONTEND=basic`) | **Decided 2026-11-29: remove.** The only text mode is headless: statistics go to stdout, and control goes through the observer interface (Phase 4). |
| D5 | Branch | **Decided 2026-11-29: work directly on `fedora-build`.** Every commit there passes G1. |
| D6 | Build system | **Decided 2026-11-29: Meson**, for the core and the GUI. |
| D7 | XDR | **Decided 2026-11-29: a local codec.** Drop `rpcgen` and libtirpc, and keep the `.gen` format byte-compatible. |
| D8 | Instruction sets | Keep all sets and opcode maps, which are runtime configuration. The network set, its opcode map, `gb-Net9`, `gb-Netcluster` and `si-Net` stay as reference data for Phase 7b. |
| D9 | Order | **Decided 2026-11-29:** Phase 3b (performance) comes before Phases 4 and 5 (observer and GUI). |
| D10 | Ploidy | **Decided 2026-11-29: `PLOIDY=1` only for the modernization.** The `#if PLOIDY > 1` branches go in Phase 1, and `si7` and `gb7` (diploid ancestors) stay as data. With `PLOIDY=2`, V6.02 does not compile (21 errors in the thread-analysis code alone, checked 2026-11-29), so the diploid variant never ran in V6.02 and has no reference to compare against. Diploidy comes back later as its own extension (Phase 9). |

Removed code stays in Git history and on the `v6.02-original` branch.

## Phase 0: reference capture and determinism

The reference is the current gnu89 build. Every later change is compared
with it.

0. **Fixed-length runs (done 2026-11-29).**
   - `tierra.c:167` stops the run on one of two conditions:
     - with `AliveGen = 1`, when `Generations` reaches `alive`;
     - with `AliveGen = 0`, when `InstExe.m` (millions of instructions)
       reaches `alive`.
   - `si0` uses `AliveGen = 0`. Its comment, which says `alive` counts
     generations, is wrong.
   - Two runs with seed 20261129 and `alive = 3` both exited with status
     0. Both stopped at `InstExe` = 3,000,007, as recorded in `soup_out`.
   - All reference runs use `AliveGen = 0` and `alive` = N. Each
     manifest records the final `InstExe`.
   **Determinism and clock influence (done 2026-11-29, items 1 and 2
   below, first pass).**
   - Setup: two runs of `si0`, seed 20261129, `alive = 20`, genebank and
     `tierra.log` on, both stopping at `InstExe` = 20,000,017. Results:
     - **Genebank.** All 237 genotypes, disassembled with `arg x` from
       every `.gen` and `.tmp`, are identical once the `clock:` field of
       the `Origin` line is masked. That covers origin instruction count,
       genome, daughter records and population maxima.
     - **`tierra.log`.** Identical except for the wall-clock `ti`
       lines and the `sp` (Speed) fields.
     - **`run.out`.** Identical once the clock and `Speed` are masked.
     - **`soup_out`.** Identical except for the date header,
       `TierraClock`, `Speed` and `tielogpos`. The last is the byte
       position in the log, which follows the variable-length clock and
       speed text.
     - **`core_out`.** This is a raw memory dump for resume. Soup, RNG
       state (`TrandArray`) and `cind` are byte-identical. In the
       fixed-layout prefix, the only differing fields are pointers (ASLR)
       and `birthtime`, and padding never differs. In the variable-length
       IO and thread-analysis blocks, every differing byte lies in an
       8-byte word that looks like a heap pointer in both files. That
       last result is a heuristic. `core_out` is therefore not a
       reference artifact.
   - **Clock reads in code.**
     - `birthtime`, `originC` and `TierraClock` are recorded and printed.
     - `birthtime` is read only by thread analysis (`ThrdAnaCollTst`,
       `thrdana.c`), behind `ThreadAnalysis`. Reference runs keep
       `ThreadAnalysis = 0`, because with it on, which data gets
       collected depends on wall-clock time.
     - `Speed` is wall-clock derived. It is printed, and creatures read it
       only through the `NET` TPing data (`getipp`). Phase 7b must give
       creatures a simulated speed instead.
     - CPU-load sleeping is off by default (`CpuLoadLimitPeriod = 0`) and
       affects only wall time.
   - **Mask list:** wall-clock timestamps and dates, `clock:`, `ti`,
     `Speed`/`sp`, `TierraClock`, `tielogpos`.
   - **Long R0 (2026-11-29).** `si0` with seed 20261129 ran for 150 M
     instructions, into the parasite-heavy phase, and stopped at
     150,000,007 in both runs. Every artifact is identical, including all
     548 genotypes.
   - **R1-R3 (2026-11-29).**
     - Pairs that are identical in every artifact: `si3`, `si8`,
       `DiskBank=0`, `SizDepSlice=1`, and `MalMode` 0-4 and 6, each run
       for 10 M instructions.
     - R3: all 33 non-network genomes are a fixed point under assemble,
       disassemble and assemble again, and `arg c` gives the same output
       every time. The six network ancestors need the `NET` instruction
       set.
   - **Known issues in V6.02 as shipped.** Each one behaves the same way
     in both runs:
     - `si1` fails while creating its genebank (exit 147). The error path
       prints a stack address as text, which is a real memory bug, fixed
       in Phase 3. The cause of the failure is that instruction set 1
       uses shadow registers (flag `H`), and `GetAMap` rejects that flag
       (error 621) unless the build defines `SHADOW`.
     - `si2`: ancestor `0093aaa` never reproduces, and the soup dies. It
       was written for 4 registers, while V6.02 has `NUMREG = 6`.
     - `si7` needs `PLOIDY=2`. With this build it segfaults after a
       genome-size warning, instead of rejecting the input. The crash is
       fixed in Phase 3. The configuration itself is out of scope by D10.
     - `MalMode = 5` (allocate near the top of the stack): the ancestor
       never puts an address there, so the soup dies. This mode works as
       designed and is not a bug.
     - Every `si1`-`si8` contains four parameters that V6.02 no longer
       knows (`OutPath`, `ApocalypseFreq`, `ApocFixFrac`, `ApocRanFrac`).
       They are reported and ignored.
   - **Repairs (done 2026-11-29, recorded in `CHANGES.md`).**
     - **The reference build defines `SHADOW`.**
       - Decided 2026-11-29: this is the only reference build.
       - It is bit-identical to the plain build on `si0` (20 M), `si3`,
         `si8` and every R2 case. All six artifacts match, two runs each.
       - `si1` runs with it: 287 cells and 183 genotypes at 10 M,
         identical across two runs.
     - **`si2` uses a new ancestor**, `gb2/0094aaa.tie`. It is a 6-register
       port of `0093aaa`, with one `push` added and the prologue `rollu`
       replaced by `pop`. Ray's file is unchanged.
       - Alone and without mutations, the new ancestor breeds true at size
         94.
       - `si2` with mutations reaches 279 cells and 164 genotypes at 10 M,
         identical across two runs.
     - **R1 is now `si1`, `si2`, `si3` and `si8`.** `si7` stays out by
       D10.
1. **Determinism.** Run `si0` twice with the same fixed seed. Compare
   `tierra.log`, every genebank file and the stdout statistics. Mask
   wall-clock fields, which are listed in a mask file and kept to a minimum.
   If anything else differs, find the cause before going further.
2. **Clock influence.** Confirm that `birthtime`, `originC` and
   `TierraClock` are only recorded, never read for a decision. If a clock
   value does influence a decision, the plan needs an explicit fixed-clock
   mode. That mode is then also added to the reference build as a
   documented, minimal patch.
3. **Undefined behaviour (done 2026-11-29, see `docs/semantics.md`).**
   - All six `-Wsequence-point` sites behave as written-out
     `x = (x + 1) % n`, except `togbf`. That one is a no-op in V6.02, and
     no opcode map uses it.
   - Signed arithmetic wraps. UBSan saw overflow only in `si1`, `si2` and
     `si3`, and none in `si0`, `si8` or R2.
   - An `-O2` build and a UBSan build are both identical to the reference
     on all 13 cases.
   - `ad(INT_MIN)` must give 23648 for `SoupSize` 60000, not 36352.

   Original task: for each of the six `-Wsequence-point` sites
   and for every signed register overflow path (`add`, `sub`, `inc`,
   `dec`, `shl`), record what GCC does now. The checks:
   - build the reference at `-O0` and at `-O2` and compare the outputs;
   - read the generated code at each site.

   Write the chosen semantics into `docs/semantics.md`. The C23 code must
   implement that semantics explicitly.
4. **Reference matrix.** Every case runs to a fixed generation count
   (`alive`):

   | Case | Config | Purpose |
   | --- | --- | --- |
   | R0 | `si0`, three seeds, genebank on | main evolution path, parasites |
   | R1 | `si1`, `si2`, `si3`, `si7`, `si8`, one seed each | the other instruction sets and ancestors |
   | R2 | `si0` with `DiskBank=0`, `SizDepSlice=1`, `MalMode` 0..6 | rarely used slicer and allocator branches |
   | R3 | `arg`: assemble every `.tie` in all gene banks, disassemble again | the assembler and the `.gen` format |

5. **Artifacts.** For each reference run, write `runs/ref/<case>/`
   containing:
   - a manifest with the commit, compiler version, flags, seed and a hash
     of the parameter file;
   - SHA-256 hashes of the masked outputs.

   Only manifests and hashes are tracked in Git. Raw outputs stay local.
6. **Gate script.** `tools/compare-ref` runs a case and prints a single
   verdict per case: `IDENTICAL` or the first differing record.

Exit criterion: R0-R3 are reproducible on two consecutive runs.

## Phase 1: scope cut (still gnu89, still identical)

Remove in small commits. Run the gate after each one.

1. The non-Linux branches of `#if`/`#ifdef` in all kept files, `msvcc/`,
   `tiewinlib.c` and `si0-mac*`.
2. The bundled XDR (`xdr.c`, `xdr_mem.c`, `xdr_array.c`, `xdr_float.c`),
   which is used only on Windows and with `MEM_CHECKER`.
3. Beagle (D1): `Bgl*/` and the `FRONTEND=bgl` paths in `tierra.c` and
   `frontend.c`. This removes the hard-coded Beagle password files.
4. Network Tierra (D2): `NET` code, `tiecomm*.c`, `netfunc.c`,
   `opnsock.c`, `tieudptnl*.c`, `log2ipmap.c`, `mesg.x`, `datpkt.x` and
   `clstrsrvr/`. This includes the `NET`-only instruction
   implementations, which Phase 7b recovers from history. `si-Net`,
   `gb-Net9` and `gb-Netcluster` stay as data (D8).
5. The curses frontend (D4): the `FRONTEND=basic` paths in `frontend.c`
   and `tierra.c`. Statistics output stays, and so do the `TIEAUDIO`
   sources (D3).
6. The `#if PLOIDY > 1` branches (D10).

Exit criterion: everything still builds with `build-fedora.sh` (reduced),
and R0-R3 are identical. Expect more than half of the code to be gone.

## Phase 2: build system and XDR codec (still gnu89)

1. **Meson.**
   - A static library `libtierra` with the simulator core, then the
     executables `tierra`, `arg` and the analysis tools.
   - The unity-build `*_inc.c` files become normal translation units.
     Each program links `libtierra`.
   - Options: `debug` (the default, which matches the reference flags) and
     `release` (`-O2`).
   - `-ffp-contract=off` stays explicit in every configuration (see
     [Risks](#risks)).
2. **XDR codec.**
   - `xdr_codec.c` and `xdr_codec.h` encode and decode, in big-endian with
     RFC 4506 padding, the structures that `genebank.x` and `tiexdrcom.x`
     describe today.
   - Removes `rpcgen`, the generated `*_xdr.c`/`*.h` files and libtirpc.
3. **Codec test.** Decode every `.gen` file in all gene banks and in the
   R0 output, encode it again and compare the bytes. A test-only build
   also compares against libtirpc for every structure.
4. Remove autoconf (`configure`, `configure.in`, `Makefile.in`,
   `config.*`) and `build-fedora.sh`. Update the README.

Exit criterion: a Meson build with no tirpc, rpcgen or shim. R0-R3 are
identical, and the codec test passes.

## Phase 3: C23 conversion

Work in batches: headers first, then leaf translation units, with
`instruct.c` last. Run the gate after each batch.

1. **Prototypes.**
   - Convert K&R definitions to prototypes, and `prototyp.h` to real
     declarations.
   - Turn on `-Wold-style-definition`, `-Wstrict-prototypes` and
     `-Wmissing-prototypes` and keep them on.
2. **Language level.** Switch to `-std=c23` once (1) is done. With `()`
   meaning `(void)` in C23, any remaining unprototyped calls become
   compile errors, which is the intent.
3. **Types.**
   - `I8s`…`I32u`, `N16u` and `N32u` become `<stdint.h>` types. Linux
     widths are unchanged, so the replacement is mechanical.
   - `static_assert` pins layouts that the file format or VM depends on.
     The current startup output reports `sizeof(Instruction)` = 1,
     `sizeof(TCell)` = 528 and `sizeof(MemFr)` = 16.
4. **C23 vocabulary, where it removes a real ambiguity:**
   - `bool`;
   - `nullptr`, which also fixes `(char)NULL` used as `'\0'`;
   - `enum` with a fixed underlying type for opcodes and modes;
   - `constexpr` for typed constants now written as `#define`;
   - `[[nodiscard]]` on allocation and I/O results;
   - `[[maybe_unused]]` in place of `-Wno-unused`;
   - `typeof` in the few macros that need it.

   No VLAs.
5. **Undefined behaviour.**
   - Implement the semantics from `docs/semantics.md`.
   - Do register arithmetic in `uint32_t` and convert back. In C23,
     signed types are two's complement, and GCC defines the out-of-range
     conversion as modulo.
   - Split the sequence-point expressions into ordered statements.
6. **Error paths found in Phase 0.**
   - Fix the `si1` genebank-creation error path, which prints a stack
     address as a string.
   - Make a genome whose track count or size does not match the build
     fail with a clear message instead of a crash (the `si7` case).
   - These change behaviour only on error paths, which no reference case
     takes, so G1 is not affected.
7. **libc hygiene.** Replace `sprintf`/`tsprintf` into fixed buffers with
   `snprintf`, replace unbounded `strcpy`/`strcat`, and fix `-Wformat`.
8. **Checks.**
   - GCC and Clang builds with `-Werror`.
   - An ASan+UBSan build runs a short R0.
   - Uninitialized reads (Valgrind or MSan under Clang) are checked
     separately (see [Risks](#risks)).
   - `-fanalyzer` is advisory.

Exit criterion: zero warnings on GCC 16 and on Clang. R0-R3 are
identical, and the sanitizer run is clean.

Globals (`globals.h`) are not restructured in this phase. Phase 4 adds
only what the observer needs.

## Phase 3b: performance

Applies after G3 and G4. Every optimization keeps G1, bit-identical
evolution.

### Evidence so far (2026-11-29)

All three profiles below come from one session with one seed, so the
numbers are indicative only:

- the build is `-O3` V6.02 from `fedora-build`, run with `si0` and seed
  20261129, with the Beagle ports moved;
- the profiles are 20-30 s each with `perf record -e cycles:u`;
- a second Tierra run was using the other core at the same time.

| Symbol | Share | Path |
| --- | ---: | --- |
| `FindHost` | 75-79 % | `TimeSlice` → `FetchDecode` → `WhoIs` (inlined) → `FindHost` |
| `__strcmp_avx2` | 5-6 % | called from `TimeSlice`. Exact sites to be confirmed with `perf annotate` |
| `ctemplate` | 5-6 % | template matching |
| `TimeSlice` + `FetchDecode` | 4-5 % | interpreter proper |

- **The cause.**
  - `tierra.c:578` calls `WhoIs(ce->c.c->ip)` for every executed
    instruction.
  - When the instruction pointer is outside the executing cell, which is
    the normal case for a parasite running its host's copy loop,
    `FindHost` walks every cell in the time queue.
  - The result (`is.hipofst`, `is.hipofsttype`) is read only by the
    thread-analysis code (`thrdana.c`). That code is off by default
    (`ThreadAnalysis = 0`), but this still has to be confirmed.
- **Throughput falls as parasites spread.** The genebank run
  `runs/2026-11-29-gb1` started at about 0.8 million instructions/s. At
  about 1,250 cells with an average size of 22 it ran at about 0.26
  million instructions/s.
- **Compiler optimization does not help.** `-O3` and the reference `-g`
  build run at about the same speed. The cost is in the algorithm.

### Measurement rules

- Baselines are reported as best and median of five runs. The host
  (i7-4600U, 2 cores / 4 threads, 2.1 GHz base, 32 KB L1d and 256 KB L2
  per core, 4 MB shared L3) is noisy.
- Runs are fixed-seed and fixed-length, by instruction count rather than
  wall time. The metric is million instructions per second over the whole
  run and over its last quarter, which is the parasite-heavy phase.
- Profiles use `perf record --call-graph fp`.
  `kernel.perf_event_paranoid=1` is set on the host since 2026-11-29.
- Counters: `cycles`, `instructions`, `branch-misses`, `L1-dcache-load-misses`
  and `LLC-load-misses`, all `:u`.
- Each optimization is a separate commit that records its own before/after
  numbers and a G1 verdict.

### Optimizations, in order

Each step is profiled again before the next one is chosen.

1. **Owner map.**
   - An array with one entry per soup slot, holding the index of the cell
     that owns the slot as adult or daughter memory, or a free marker. It
     is updated on `mal`, `divide`, death, reaping and memory release.
   - `FindHost` and `WhoIs` become a single lookup.
   - Cell memory never overlaps, so the result is the same as the linear
     scan's. This includes the "no host" case, which returns the current
     cell with type 0.
   - With `MinCellSize = 12` and a 60,000 slot soup, there are at most
     5,000 cells, so `int16_t` entries are enough: 120 KB, which fits in
     one core's L2. Soups larger than about 393,000 slots need `int32_t`
     entries.
   - The observer's soup map (Phase 4) is built from the same array.
   - A debug-build check walks the cells and verifies the map after every
     memory event. It is enabled during G1 runs.
2. **Skip work nobody reads.**
   - If `is.hipofst` and the other per-instruction `WhoIs` results are
     read only by thread analysis, compute them only when
     `ThreadAnalysis` is on.
   - The same applies to `AllocThrdAnaEvent` and its siblings, which show
     about 1 % in the profile with analysis off.
3. **No string compares at run time.**
   - Resolve the mnemonics from `opcode.map` into an `enum` once, at load
     time.
   - Replace every `strcmp` against mnemonic strings on execution paths
     (the `decode.c` `surf` and `getipp` branches, `FindPutCell`, and the
     sites behind the `TimeSlice` samples) with enum compares.
4. **Template search with AVX2.**
   - This step is done only if `ctemplate` or `adrfindtmp` are still
     significant after steps 1-3.
   - It searches the complement `nop0`/`nop1` pattern 32 slots at a time:
     `vpcmpeqb`, then `vpmovmskb`, then `tzcnt` forward or `lzcnt`
     backward (BMI1).
   - It must give exactly the scalar semantics: nearest match first,
     `SearchLimit` bound, wrap at the soup ends, `MinTemplSize`.
   - The scalar version stays as the reference and as the fallback.
     Dispatch uses `__builtin_cpu_supports("avx2")` at startup, so a
     non-AVX2 host runs the same results. A test compares both versions on
     random soups and on recorded soups.
5. **Genome hashing.**
   - Find how the genebank hashes genomes for lookup.
   - If the hash value never reaches an output file or the order of
     genotype naming, replace it with CRC32C (SSE4.2 `crc32`). The lab
     measured hardware CRC32C at about 16x a table version.
   - If the hash value is visible in any output, leave the hash as it is.
6. **Interpreter dispatch.**
   - Measure `branch-misses` per virtual instruction first.
   - Haswell predicts the indirect jump into each instruction handler well
     (Rohou, Swamy, Seznec, CGO 2015, measured on Haswell). The lab
     measured the cost of a mispredict on this host at about 23 cycles.
   - Only if the misses are significant, try switch dispatch with
     duplicated dispatch code. A computed-goto variant is a GNU
     extension, not ISO C23, and would be kept only behind a build option.
7. **Large pages.**
   - These matter only for soups that no longer fit in L2/L3.
   - For soups of several MB, back the soup and the owner map with 2 MB
     pages (`madvise(MADV_HUGEPAGE)`). On this host the lab measured DRAM
     latency at about 93 ns with 2 MB pages against up to 125 ns with
     4 KB pages.
   - Not applied at the default 60,000 slots.

### Rejected or deferred

- **Running several creatures in SIMD lanes.** It changes scheduling and
  the order of RNG draws, which changes evolution. It is not compatible
  with G1. If it is ever tried, it is a separate experimental engine.
- **RDRAND.** It is not deterministic.
- **TSX.** It is not present on this CPU (`rtm`/`hle` absent), and nothing
  needs it.
- **Vectorizing the instruction loop itself.** Each creature's
  instructions are serially dependent.

Exit criterion for each step: G1 identical, with a measured before/after
on the reference cases. A step with no measurable gain is reverted and
recorded as declined.

## Phase 4: observer interface

The simulator is the only authority over the run. The GUI observes it and
issues a few commands.

1. **Transport.**
   - A Unix-domain `SOCK_SEQPACKET` socket at
     `$XDG_RUNTIME_DIR/tierra/<pid>.sock`, enabled with a command-line
     flag.
   - The simulator polls it without blocking, between slicer rounds, in
     the existing single thread. It needs no locks.
2. **Wire format.**
   - A small versioned binary format: a header with magic, version,
     message type and length, then the payload, in little-endian.
   - Bulk data is sent as plain arrays.
   - No JSON for bulk data, and not XDR either. XDR stays only for the
     genebank file format.
3. **Messages, simulator to GUI.**
   - **Soup map:** a genotype id per instruction slot. At 60,000 slots
     and 4 bytes each, that is 240 KB per frame, sent on request at most
     10 times a second.
   - **Cell table:** address, size, genotype, age, CPU count.
   - **Genotype table:** name, size, population, memory share, origin
     instruction count, parent.
   - **Statistics sample:** the fields in the stdout report.
   - **Genome:** decoded instructions for a genotype, using the same
     decode path as `arg`.
4. **Commands, GUI to simulator:** pause, resume, step N instructions, and
   save soup through the existing save path. Later possibly inject a
   genome from a `.gen` file. Any command that changes the run is logged
   in `tierra.log`.
5. **Non-perturbation gate.** A run with an observer attached and
   requesting snapshots must be identical to the same run without one.
   The observer must not consume RNG values, change slice order or touch
   reaper state.
6. **Headless test client.** `tierra-observe --dump` prints messages for
   tests and for debugging without the GUI.

Shared memory with a seqlock is the fallback if socket snapshots are
measurably too slow. It is not built unless that is measured.

## Phase 5: GTK4 and libadwaita GUI

A separate executable in C23, built with Meson, using GTK 4.22 and
libadwaita 1.9 (installed versions). It starts with replay of finished
runs, then adds live mode.

1. **Soup map.**
   - The 60,000 slots as a grid, for example 300 x 200. Colour is by
     genotype or by size class.
   - The grid is drawn from a pixel buffer uploaded as a `GdkTexture`.
   - Hover shows the cell. Click selects its genotype.
2. **Population over time.** A size x time heatmap or stacked bands. Host
   (about 80) and parasite (about 45) cycles should be readable here.
3. **Genotype table.** A `GtkColumnView` with sorting by population,
   size, age and origin.
4. **Genome view.**
   - Disassembly of the selected genotype, side by side with its parent or
     the ancestor.
   - Highlighting of `nop` templates and their complement targets, and of
     the code a parasite lacks.
5. **Run controls.** A header bar with connect, pause, step, speed and the
   live statistics.
6. **Replay.**
   - The simulator can record snapshots and statistics to a file.
   - The GUI opens finished runs from that file, or from a genebank
     directory and `tierra.log`.
7. **Later:** a phylogeny view built from the parent links in the
   genebank.

The GUI has no genome editing at first. It follows the system light or
dark style and HiDPI through libadwaita.

## Phase 6: documentation and release

- `CHANGES.md` lists every change against V6.02, phase by phase. The
  license requires this.
- The README marks the project plainly as an altered version, keeps the
  credits from `Tierra.doc`, and links the original source and the
  `v6.02-original` branch.
- The `license.h` notice stays unaltered in every kept source file.
- Notify the principal author before publishing modified sources (see
  Licensing).
- Tag the first modernized release on `fedora-build` once all gates pass.

## Phase 7: multiple soups on one machine

This phase replaces network Tierra (D2). It keeps the idea of migration
between environments, but does not use the old network transport.
Decisions P7-1 to P7-4 were made on 2026-11-29.

### Structure

- **P7-1: one process per soup.**
  - The Tierra state is global, so a soup stays one single-threaded
    process. This avoids refactoring the globals into a per-soup struct.
  - The processes share one memory segment (`shm_open` plus `mmap`). It
    holds a bounded single-producer, single-consumer queue for each
    ordered pair of soups, the epoch barrier, and the per-soup state
    published at each boundary.
  - Each process is pinned with `sched_setaffinity` and has its own
    observer socket (Phase 4).
  - A small launcher creates the segment, starts N soups from one
    configuration file, assigns CPUs, and collects exit status.
- **Pinning is for throughput, not an environment variable.** Measured CPU
  speed or load is never visible to creatures, because it is not
  deterministic. Environments differ only through simulated per-soup
  parameters: instruction budget per epoch, soup size, mutation rates.
  - First measurement: two soups on the two physical cores (`cpu0` and
    `cpu2` on this host).
  - Second measurement: four soups on all four threads, to measure what
    hyperthreading gives this interpreter.

### Determinism

- **P7-3: epochs.**
  - Each soup executes its instruction budget for the epoch. The budget is
    a parameter, 10,000 instructions by default, and can differ per soup.
    Then the soup waits at the barrier.
  - A generation in the 2026-11-29 run is about 400,000 instructions, so
    a migrant is delayed by at most a few percent of a generation. After
    Phase 3b one epoch is about 2 ms of work, so barrier cost is
    negligible.
  - The default is checked by measuring how sensitive evolution is to the
    epoch length.
- **At each epoch boundary:**
  - migrants are inserted in a fixed order, first by source soup and then
    by sequence number;
  - the target soup's own RNG chooses where each migrant lands;
  - each immigrant enters the bottom of the reaper queue, as V6.02
    documents for immigration;
  - if memory is full, the reaper makes room, as it does for any
    allocation.
- **RNG seeds.** Each soup's RNG is seeded from the run seed and the soup
  index.
- **Gate G7.** A multi-soup run is identical across repeated runs and
  across different CPU placements, which shows that placement does not
  change the outcome.

### Migration models

- **P7-2: the environment-driven model (b) first, then Ray's network
  instruction set (a).**
- **7a, the island model.**
  - No new instructions. At `divide`, with a small per-soup probability,
    the daughter is sent to a neighbour soup instead of staying.
  - A topology parameter defines the neighbours: ring, full, or an
    explicit list.
  - This step proves out the processes, the queues, the epochs and G7.
- **7b, Ray's network instruction set.**
  - `getipp`, `surf`, `split`, `csync` and the related instructions, with
    6 registers and 64 opcodes, run on the local transport instead of UDP
    or TCP.
  - What a creature senses comes from the state published at the last
    epoch boundary: soup fullness, cell count, average size, and
    instruction budget (simulated speed). It is never measured host data.
  - The ancestors `gb-Net9/0960aad` (960 instructions, separate copy and
    ping threads) and `gb-Netcluster/1248aaa` already exist.
  - The instruction implementations are removed with the network code in
    Phase 1 and recovered from history (`v6.02-original`) here, ported to
    C23 against the new transport. D8 changes accordingly: the network
    instruction set, its opcode map, `gb-Net9`, `gb-Netcluster` and
    `si-Net` are kept as reference data.

### Genebank

- **P7-4: one genebank per soup, identity by content hash.**
  - Each soup keeps its own genebank directory and naming, unchanged from
    single-soup Tierra. Names such as `0045aaa` are only unique within a
    soup.
  - Identity across soups is a hash of the genome content.
  - An offline merge tool combines the per-soup genebanks into one table:
    hash, size, the name in each soup, and first appearance in each soup.
  - A shared genebank would need cross-process naming in the middle of an
    epoch, which would break determinism.

### Observer and GUI

- The GUI connects to every soup's observer socket.
- The launcher publishes the soup list.
- Views:
  - small multiples of the soup maps;
  - a migration flow matrix, from source to target, per epoch;
  - population plots of all soups on one time axis;
  - tracking of a genome across soups by its content hash.

## Phase 8: sound through the Mamut Analog line of tonewheel91 (sketch)

D3 keeps the Tierra audio path and extends it. This phase is only an
outline. The mapping is designed in detail later as its own extension.

- **What exists.**
  - With `TIEAUDIO`, `tieaudsrv.c` sends a text event `size N;pop M;`
    over TCP whenever the population of a size class changes (from
    `rambank.c`, on birth and on death).
  - `tieaudcl.c` turns these events into tones through OSS `/dev/dsp`:
    size class gives pitch within `lofreq`-`hifreq`, and population gives
    level.
  - `tie2pd.c` forwards the events to Pure Data.
- **Modernization.**
  - `tieaudsrv` is modernized with the core, under G1. Sending events must
    not change evolution.
  - The event stream also becomes an observer message type (Phase 4).
  - `tieaudcl` moves from OSS to ALSA. OSS is not available on a stock
    Fedora system.
- **New target.**
  - A bridge process reads the event stream (and later other observer
    data) and drives tonewheel91 live over ALSA MIDI. Only the Mamut Analog
    line is used.
  - The live Mamut Analog paths are `patchlab -m <port> --patch <name>`
    (notes, bend, pressure, mod wheel, CC16-20 macros) and the hosted
    controls of the MA3 renderer (CC107/108 effects, CC109-113 macros,
    CC116-119 modulation-bus knobs). The exact live entry point is chosen
    in the detailed design.
- **Mapping, to be designed broadly later.** Candidate sources:
  - the size distribution, with host, parasite and small-replicator bands;
  - births and deaths per interval;
  - the number of genotypes;
  - the extinction or rise of a dominant genotype;
  - parasite-host cycles.

  Candidate targets: the Mamut macros, the modulation-bus knobs, the
  effect sends, and note events.
- **Order.** Live ALSA MIDI comes first, by user decision. A recorded
  event log rendered through `render_midi -I mamutanalog` is the
  deterministic twin, added when evidence is needed.
- **Boundary.** tonewheel91 stays its own repository. The bridge speaks
  MIDI only and does not link tonewheel91 code.

## Phase 9: diploid soups (later extension)

D10 keeps the modernization haploid. This extension revives the `PLOIDY > 1`
model on top of the C23 core.

- **The model.** Every soup address holds `PLOIDY` instructions, one per
  track, so a genome exists in parallel copies. A CPU executes from one
  track (`ex`), reads from one (`so`) and writes to one (`de`).
  - Jumps can switch track (`JumpTrackProb`, `JmpSouTra`).
  - After an error, the CPU switches to the other track after a wait
    count (`wc`).
  - This gives redundancy against mutations.
- **The starting point.** The branches are recovered from history and
  ported to C23. The ancestors in `gb7` and the configuration in `si7`
  are the first test data.
- **The gate.**
  - V6.02 has no working diploid build, so G1 cannot apply.
  - Instead the gate is determinism: repeated runs are identical.
  - Behaviour tests check track execution, reading, writing, switching
    on error, and the genebank format with two tracks.
  - A second build configuration keeps the haploid gates untouched.

## Gates

| Gate | Applies after | Pass condition |
| --- | --- | --- |
| G0 determinism | Phase 0 | R0-R3 identical on two runs |
| G1 identical | every commit in Phases 1-3 | R0-R3 identical to the reference |
| G2 codec | Phase 2 | every `.gen` round-trips byte-exact, and matches libtirpc |
| G3 warnings | Phase 3 | zero warnings, GCC 16 and Clang, `-Werror` |
| G4 sanitizers | Phase 3 | ASan+UBSan clean on short R0, no uninitialized reads |
| G4b performance | each Phase 3b step | G1 identical, measured before/after recorded |
| G5 non-perturbation | Phase 4 | observed run identical to unobserved run |
| G7 multi-soup | Phase 7 | identical across repeated runs and across CPU placements |

## Risks

- **Uninitialized reads.**
  - The reference build runs at `-O0`, where an uninitialized stack value
    can be stable by accident. A fix that zero-initializes may change
    evolution.
  - If that happens, regenerate the reference with a documented, minimal
    patch to the reference build, and record it in `docs/semantics.md`.
- **Floating point.**
  - Mutation and reaping decisions use doubles from `tdrand()`.
  - GCC uses `-ffp-contract=fast` for GNU dialects and `off` for ISO
    modes, so moving from `gnu89` to `c23` could change rounding wherever
    FMA is available.
  - Keep `-ffp-contract=off` explicit, and do not enable `-march` features
    in reference comparisons.
- **Hidden time dependence.** If Phase 0 finds clock-driven behaviour, the
  plan needs a fixed-clock mode before any other change.
- **Globals.**
  - The simulator state is global. The observer must read it without
    side effects, which needs care in `bookeep.c` and the genebank code.
- **Unity builds.**
  - Files such as `tie_inc.c` `#include` other `.c` files, so static names
    and macro definitions leak across them. Splitting them into separate
    units can surface name clashes and dependencies on definition order.

## Licensing

Tierra is not open source. The license in `license.h` and `Tierra.doc`
permits free copying and distribution under these conditions:

- no profit from distributing the package or "by using the process that
  the code creates";
- the notice stays unaltered;
- the origin is not misrepresented, and the credits appear in the
  documentation;
- modified versions document their changes clearly, are plainly marked as
  altered, and the principal author is notified.

This plan meets these conditions through `CHANGES.md`, the README
marking, the unaltered `license.h` notices, and a notification to Thomas
S. Ray before the first modified sources are published.

### License of the fork

Decided 2026-11-29: the whole fork stays under the Tierra license as Ray
defined it. This includes new components such as the GUI, the MIDI bridge
and the multi-soup launcher. The repository declares no other license.
There are no commercial plans.
