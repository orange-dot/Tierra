# Tierra modernization plan: C23 core and a new Linux GUI

Status: draft, 2026-11-29.

- **Done: the Phase 0 measurements** (steps 0-3 below). They cover
  determinism, the clock audit, the R0-R3 pair runs and the semantics of
  undefined behaviour. The build-only repairs are recorded in
  `CHANGES.md`.
- **Phase 0 is complete**, including the automation of steps 4-7:
  - the case file;
  - the H1 reference;
  - the gates `tools/compare-ref` (G0, G1) and `tools/compare-resume`
    (GR).

  The resume check found two checkpoint defects in V6.02, K1 and K2
  (step 7). Until they exist, the reference can only be reproduced by
  hand from local runs, and a clean checkout cannot check itself.
- **Phase 1 is complete** (2026-11-29). Steps 1-6 removed the other
  platforms, the bundled XDR, Beagle, network Tierra, the curses frontend
  and the diploid branches. Every commit passed G1, and the resume gate
  gives the V6.02 results (K1, K2). The details are in `CHANGES.md`.
- **Phase 2a is done** (2026-11-29): a Meson build of the unchanged
  sources, next to autoconf. The snapshot is identical, and the gates
  pass with the Meson binaries.
- **Phase 2b is done** (2026-11-29): Meson compiles the parts of the
  unity builds as separate units, one set per compilation context.
- **Phase 2c is done** (2026-11-30): a local XDR codec replaces libtirpc
  and rpcgen, and autoconf is gone. G1 and G2 pass, so the exit criterion
  of Phase 2 is met.
- **Phase 3 is done** (2026-11-30): C23, no warnings on GCC and Clang,
  sanitizers clean, and a portable checkpoint with which GR passes.
- Phases 3b-9 have not started.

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
| D11 | Legacy checkpoints | **Decided 2026-11-29: no.** The C23 build does not resume from a V6.02 `core_out`. `core_out` is a raw memory dump with pointers and struct padding. The C23 build gets its own checkpoint format, and GR compares behaviour, not files. `.gen` archives stay compatible either way (D7). |
| D13 | Resume (GR) | **Decided 2026-11-29: strict.** A resumed C23 run is identical to the uninterrupted run in every compared artifact. The C23 checkpoint always holds `lo` and the genotype statistics in full precision. This fixes V6.02 defects K1 and K2 (Phase 0, step 7). |
| D12 | First release | **Decided 2026-11-29:** the single-soup C23 core, an `arg` compatible with V6.02 archives, and the observer and GUI. The release passes G0-G5 and GR. Phases 7-9 follow their own gates and do not delay it. |
| D14 | V6.02 behaviour that is accidental | **Decided 2026-11-30:** in Phase 3 the C23 code keeps such behaviour, written out explicitly, so that G1 stays. The intended behaviour comes later in **one** batch with **one** regeneration of the reference, from a minimally patched V6.02 tree (see [Risks](#risks)). The batch so far: `togbf` is a no-op, `Broad2Get` reaches only the current cell, and the NOP probes of `ctemplate` read slots outside the soup as instruction 0 (`docs/semantics.md`). |
| D15 | Wall clock in `ttime` | **Decided 2026-12-01:** `ttime` returns the soup's clock, millions of instructions executed, not wall-clock seconds. V6.02's value made every run of the network ancestor depend on the host's speed and load (`docs/semantics.md`, section 4). |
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
     - **Genebank.** All 236 genotypes, disassembled with `arg x` from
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
4. **Reference matrix (done 2026-11-29).** The authoritative list of
   cases is one machine-readable file, `ref/cases.tsv`, which
   `tools/compare-ref` reads. This section describes it. If the two
   differ, the file is right.
   - `tools/ref-setup CASE DIR` builds a case directory from a row. It
     writes the effective soup file, assembles the ancestors with `arg`
     and checks every input hash. On the 14 cases that already had runs,
     it reproduces their soup files and `gen.vir` files byte for byte.
   - R3 inputs are listed in `ref/r3-inputs.sha256`: 34 `.tie` files and
     5 opcode maps.
   - **One row per case:**
     - the case id, the soup file and the seed;
     - the instruction limit: `alive` in millions of instructions, with
       `AliveGen = 0`. It is not a generation count;
     - the expected end;
     - SHA-256 of the soup file, of each ancestor (the `.tie` and the
       assembled `.gen`) and of the `opcode.map`.
   - **The expected end** is one of two values:
     - `limit`, with the recorded final `InstExe`, including the
       overshoot. For example, 20 M ends at 20,000,017;
     - `extinct`, with the exit status and the last million reported
       before the soup died. `MalMode=5` dies after the 8 M report,
       with exit status 250.

   | Case | Config | Limit | Purpose |
   | --- | --- | ---: | --- |
   | R0 | `si0`, seeds 20261129, 20261130 and 20261131, genebank on | 20 M | the main evolution path, parasites |
   | R0-long | `si0`, seed 20261129 | 150 M | the parasite-heavy phase. Run at phase exits, not on every commit |
   | R1 | `si1`, `si2`, `si3`, `si8`, one seed each | 10 M | the other instruction sets and ancestors. `si1`-`si3` reach the signed-overflow sites in `docs/semantics.md` |
   | R2 | `si0` with `DiskBank=0`, `SizDepSlice=1`, `MalMode` 0, 2-4 and 6 | 10 M | rarely used slicer and allocator branches. `MalMode=1` is the `si0` default, which R0 covers |
   | R2x | `si0` with `MalMode=5` | until extinct | an expected extinction |
   | R3 | `arg`: assemble every non-network `.tie`, disassemble, assemble again | none | the assembler and the `.gen` format |

   - `si7` is not a case (D10). Neither is `gb7` in R3: the haploid
     `arg` reads its two-track genomes as one genome of double size.
   - The six network ancestors are not in R3 (D2, D8).
   - The final `InstExe` of the three R0 seeds is 20,000,017,
     20,000,024 and 20,000,024. The two new seeds evolve normally, with
     about 470 cells, 210 genotypes and size-45 parasites at 20 M.
5. **Artifacts (done 2026-11-29 for H1).** These are tracked in Git, per host:
   `ref/<host>/<case>/manifest` and `ref/<host>/<case>/expected.sha256`.
   - The manifest records:
     - the host, and on H2 also the core type;
     - the commit, the compiler version and the flags;
     - the seed and the input hashes from the case file;
     - the final `InstExe` or the extinction point.
   - `expected.sha256` holds the SHA-256 of each masked output: the exit
     status, `run.out`, `tierra.log`, `soup_out`, the soup and RNG bytes
     from `core_out`, and the disassembled genebank.
   - The mask rules are a single tracked file, `ref/mask`. Capture and
     comparison both use it.
   - Raw outputs stay local under `runs/`, which is not tracked.
   - **Tools.**
     - `tools/ref-run` runs one case in a new directory.
     - `tools/ref-hash` masks and hashes its outputs. It also writes
       `genebank.sha256`, one line per genotype, so a comparison can name
       the first differing genotype.
     - `tools/ref-capture` builds the committed tree with
       `build-fedora.sh`, runs every case twice, requires both runs to be
       identical and to end as the case file says, and writes the
       reference.
   - **H1 result (commit `823d3c0`).**
     - All 17 cases were captured, each with two identical runs. Together
       they hold 3,088 genotypes, and `ref/H1/` takes 404 KB.
     - The first capture took the RNG bytes from the wrong offset when
       `DiskOut = 1`, because `core_out` then holds `lo` before the PInst
       block. `tools/ref-hash` was fixed, and `R1-si3` and `R1-si8` were
       captured again. Only their core hash changed.
     - **Cross-check.** The earlier Phase 0 runs were made with other
       binaries of the same source, some of them without `SHADOW`.
       Hashed with the same tools, they are identical to the new
       reference in every artifact, for all 16 soup cases.
6. **Gate script (done 2026-11-29).** `tools/compare-ref` takes a
   `tierra` and an `arg` binary and one or more cases, or `--all`.
   - It runs each case from the case file in a fresh directory and checks
     the input hashes first.
   - It masks the outputs and compares them with the expected hashes of
     the host.
   - It prints one verdict per case: `IDENTICAL`, or the first differing
     artifact and record.
     - Artifacts are checked in a fixed order: rc, `run.out`,
       `tierra.log`, `soup_out`, core, genebank.
     - In the genebank it names the first genotype that is missing,
       extra or changed.
     - For text outputs it gives the line, and for the core the soup slot
       or the RNG byte. Those details need the local raw reference that
       `tools/ref-capture` leaves in `runs/ref/`.
   - The exit status is 0 only when every case is identical.
   - Regenerating the reference is a separate tool, `tools/ref-capture`.
     It is used only when a recorded decision regenerates the reference.
   - **Result.** Two consecutive runs of `tools/compare-ref --all` with
     the in-tree reference build give `IDENTICAL` for all 17 cases, in
     about 7 minutes each. That build is a different binary from the one
     the reference was captured with.
   - **Negative checks.** A run with a different seed is reported at the
     `seed` line of `run.out`. A run with `SliceSize = 26` lets the
     `MalMode=5` soup survive, and is reported as exit status 0 instead
     of 250. An unknown case is reported as having no reference.
7. **Save and resume (done 2026-11-29).** V6.02 writes `core_out` and
   `soup_out` every `SaveFreq` million instructions and can resume from
   them (`new_soup = 0`).
   - **The gate.** `tools/compare-resume` runs each case of
     `ref/resume.tsv` twice, both times with `SaveFreq` set to the
     checkpoint point:
     - **A** runs to the limit without interruption;
     - **B** stops at the checkpoint point and resumes from `gb/soup_out`
       and `gb/core_out` to the limit.
   - **Compared:** exit status, `tierra.log`, `soup_out`, the soup and RNG
     state from `core_out`, and the genebank, all masked by `ref/mask`.
     - `run.out` is not compared, because B's holds only the second part.
     - Raw `core_out` bytes are not compared, because they contain
       pointers.
   - **A also writes the checkpoint.** Saving leaves `.tmp` files of the
     genotypes alive at that moment. An uninterrupted run without a
     checkpoint does not have them, so it would not be a fair comparison.
     Saving itself does not change evolution. With a checkpoint at 5 M,
     `si8` is identical to its reference in `tierra.log`, the soup and the
     RNG state.
   - **Cases:** `RS-si0` (R0-a, checkpoint at 10 M) and `RS-si8` (R1-si8,
     checkpoint at 5 M). `si8` has `DiskOut = 1`, `si0` has `DiskOut = 0`.
   - **V6.02 result: both cases differ.** These are two defects of the
     checkpoint, recorded in `ref/resume.tsv`.
     - **K1, `lo` is saved only with `DiskOut = 1`** (`tsetup.c:4138`
       and `4219`). `lo.time`, the instruction count of the last birth or
       death, is also used for `TimePop` with `DiskOut = 0`
       (`bookeep.c:400`). After a resume it starts at 0, so `TimePop`,
       `AvgPop` and `RateMut` differ:
       - in `RS-si0`, `rm` is 18540 instead of 18551 at 11 M
         (`tierra.log` line 96);
       - from 12 M on, the soup evolves differently, and the run ends at
         20,000,032 instead of 20,000,017.

       A test build that always saves and reads `lo` resumes `si0`
       identically in the soup, the RNG state, `tierra.log` and
       `soup_out`.
     - **K2, genotype statistics lose precision.** The `.gen` index
       stores `MaxPropPop` and `MaxPropInst` as `short` x 10000
       (`genio.c`). A resumed run reloads the truncated values, so records
       of genotypes that existed at the checkpoint end up to 0.0001 lower.
       The set of genotypes and the genomes are identical. This affects
       `RS-si8` in V6.02, and `RS-si0` too once K1 is fixed.
   - **Decided 2026-11-29 (D13):** GR is strict for the C23 build. A
     resumed run must be identical to the uninterrupted one in every
     compared artifact, the genotype statistics included.
     - The C23 checkpoint (D11) always holds `lo`, and holds the genotype
       statistics in full precision.
     - The `.gen` format stays unchanged (D7).
     - Neither fix touches an uninterrupted run, so G1 is not affected.

Exit criterion:
- From a clean checkout on H1, two consecutive runs of
  `tools/compare-ref --all` give `IDENTICAL` for every case.
- `tools/compare-resume --all` reproduces the V6.02 results recorded in
  `ref/resume.tsv`.

## Phase 1: scope cut (still gnu89, still identical)

Remove in small commits. Run the gate after each one.

1. The non-Linux branches of `#if`/`#ifdef` in all kept files, `msvcc/`,
   `tiewinlib.c` and `si0-mac*`.
   - **Done 2026-11-29**, in two commits, each through the gate. The
     details are in `CHANGES.md`.
   - **The branches were removed with `unifdef`,** only in the 44 files
     that the Linux build compiles.
     - Files that no build compiles cannot be checked this way. The ones
       that go in steps 2 and 4 are left as they are.
     - The audio client and `tie2pd.c` are cleaned when D3 modernizes
       them.
   - **Check: `tools/cpp-snapshot`.**
     - It preprocesses every translation unit with its program's flags
       (57 units in 9 programs).
     - The snapshots before and after are identical.
     - The check catches a real change: one changed `#define` alters 24
       units.
   - **The same check applies to steps 2, 4, 5 and 6.** The reference
     build compiles neither the bundled XDR nor `NET`, the curses paths
     (`FRONTEND=bgl`) or `PLOIDY > 1`.
   - **Step 3 changes the preprocessed output by design.** Beagle is
     compiled in today. For that step, the gate alone is the check.
2. The bundled XDR (`xdr.c`, `xdr_mem.c`, `xdr_array.c`, `xdr_float.c`),
   which is used only on Windows and with `MEM_CHECKER`.
   - **Done 2026-11-29.** The snapshot is identical, and the gate is
     identical.
   - A `MEM_CHECKER` build now uses libtirpc.
   - The `#ifdef _WIN32` includes of `xdr.h` in the rpcgen outputs stay
     until Phase 2c. Regenerating those files with Fedora's rpcgen
     changes them (see `build-fedora.sh`).
     - **Superseded by step 3,** whose commit replaced the tracked rpcgen
       outputs with Fedora's output after all (recorded in Phase 2a; see
       `CHANGES.md`, step 3). The `.x` sources keep the includes.
3. Beagle (D1): `Bgl*/` and the `FRONTEND=bgl` paths in `tierra.c` and
   `frontend.c`. This removes the hard-coded Beagle password files.
   - **Done 2026-11-29.** The details are in `CHANGES.md`.
   - **The check, in two parts.**
     - **Behaviour.** A `FRONTEND=stdio` build of the unchanged source
       matched the reference in every artifact except `run.out`.
       - There, the stdio frontend's "Press any key to continue" prompt
         after each warning showed up. V6.02 compiled that prompt only
         without `BGL`.
       - The prompt also waits for a key, which stalls a headless run.
         So it was removed (`FEError`), and the output matches the
         reference again.
     - **Source.** The stdio build's snapshot was identical before and
       after the `BGL` branches were removed. The final snapshot differs
       only by the removed prompt.
   - `tierra/etc/` (Beagle passwords) is gone, and `tools/ref-setup` no
     longer copies it.
   - **Found on the way: out-of-tree builds regenerate the rpcgen
     outputs.**
     - `git archive` gives every file the same time stamp, so `make`
       regenerates them with Fedora's rpcgen. The reference build
       (`build/ref-*`) therefore uses regenerated rpcgen outputs, while
       the in-tree build uses the tracked ones.
     - The two sets differ only in a comment and an `#ifndef _WIN32`
       guard, so the preprocessed output is the same, and both builds
       pass the gate.
     - **Recorded afterwards (Phase 2a):** the step's commit `bef07d7`
       also replaced the tracked set with the regenerated one, so since
       then the two sets are byte-identical. The `NET`, `USE_PORT` and
       `HAVE_TDT_FST_LST_OFSTTYP` conditionals went with it. None of them
       changes the build. The details are in `CHANGES.md`, step 3.
     - Phase 2c removes rpcgen altogether.
4. Network Tierra (D2): `NET` code, `tiecomm*.c`, `netfunc.c`,
   `opnsock.c`, `tieudptnl*.c`, `log2ipmap.c`, `mesg.x`, `datpkt.x` and
   `clstrsrvr/`. This includes the `NET`-only instruction
   implementations, which Phase 7b recovers from history. `si-Net`,
   `gb-Net9` and `gb-Netcluster` stay as data (D8).
   - **Done 2026-11-29.** The details are in `CHANGES.md`. The last tree
     with the network code is `bef07d7`.
   - **Check.** The snapshot is identical (48 units in 8 programs), and
     so is the gate. The resume gate gives the V6.02 results, K1 and K2.
   - **Found on the way: the network type tests are true in the
     reference build.**
     - `NETTYPE`, `TCP`, `UDP` and `UDPASM` are values. `tiecomm.h`
       defined the last three, and only `NET=yes` set `NETTYPE`.
     - The reference build defines none of them, so `#if NETTYPE ==
       UDPASM` reads `0 == 0` and is true. Treating them as undefined in
       `unifdef` would have been wrong.
     - They were left out of `unifdef`. Every use sat inside a `NET`
       block and went with it.
   - **The `CLSTR*` switches in `thrdana.c` are not the cluster server.**
     `CLSTRAVGLNK`, `CLSTRANADBG` and `CLSTRPYTHDIST` belong to the
     clustering in the thread analysis, and stay.
   - `clstrsrvr/si-Net` was the server's own configuration, not soup
     data, and went with `clstrsrvr/`. `tierra/si-Net` stays.
5. The curses frontend (D4): the `FRONTEND=basic` paths in `frontend.c`
   and `tierra.c`. Statistics output stays, and so do the `TIEAUDIO`
   sources (D3).
   - **Done 2026-11-29.** The details are in `CHANGES.md`. The last tree
     with the curses frontend is `7a80722`.
   - **Check.** The snapshot is identical (48 units in 8 programs), and
     so is the gate. The resume gate gives the V6.02 results, K1 and K2.
   - **The switches are values.** `unifdef` got `FRONTEND=0`, `STDIO=0`,
     `BASIC=1`, `INTERFACE=0` and `BASICC`..`BASICV` = 7..13, never `-U`.
     `configur.h` was not passed through it, because the programs other
     than `tierra` rely on its `#ifndef FRONTEND` and `#ifndef INTERFACE`
     defaults.
   - **Found on the way: `unifdef` 2.12 skips continued conditions.** It
     leaves an `#if` that goes on over a `\` line as it is, without a
     warning, and it stops on an `#else` or `#endif` whose comment runs
     over several lines. The 25 such conditions and 26 such comments
     that name a frontend switch, all in `frontend.c` and `portable.c`,
     were joined into one line first. All of them were then removed.
     No `PLOIDY` condition is written this way, so step 6 does not meet
     it.
   - **Runtime uses stay until Phase 3.** `FEMenu`, `ttools.c` and
     `tsetup.c` test `FRONTEND` and `INTERFACE` in C, not in `#if`.
     Folding them would change the preprocessed output.
6. The `#if PLOIDY > 1` branches (D10).
   - **Done 2026-11-29.** The details are in `CHANGES.md`. The last tree
     with the diploid branches is `dca9de7`.
   - **Check.** The snapshot is identical (48 units in 8 programs), and
     so is the gate. The resume gate gives the V6.02 results, K1 and K2.
   - **`PLOIDY` is a value.** `unifdef` got `-DPLOIDY=1`, never `-U`. It
     removed all 101 conditions in 18 files. None needed joining or
     simplifying by hand, and no block was emptied.
   - **A guard in `tierra.h` stops every build with `PLOIDY` other than
     1.** Without it, `PLOIDY=2` would compile the haploid code with the
     track loops and array sizes set to 2, and give wrong results without
     an error. The guard keeps the snapshot, because a false group
     preprocesses to nothing.
   - **Found on the way: no kept `PLOIDY` use touches the RNG.** Both
     `tcrand() % PLOIDY` calls (`mutate` in `operator.c`, and the track
     switch in `instruct.c`) sat in diploid branches. The haploid
     `mutate` passes track 0 and draws nothing. The kept uses (factors,
     loops that run once, array sizes and the version line) wait for
     Phase 3, which can fold them without changing the random number
     stream.

Exit criterion: everything still builds with `build-fedora.sh` (reduced),
and R0-R3 are identical. Expect more than half of the code to be gone.

## Phase 2: build system and XDR codec (still gnu89)

This phase is three changes, each verified on its own. That keeps a build
regression apart from a format regression.

### 2a. Meson around the existing sources

- Meson builds the current unity sources (`tie_inc.c`, `arg_inc.c` and
  the analysis tools' `*_inc.c`) unchanged. It still uses rpcgen and
  libtirpc. The `<termio.h>` shim is already gone (end of Phase 1).
- Options: `debug` (the default, which matches the reference flags) and
  `release` (`-O2`).
- `-ffp-contract=off` stays explicit in every configuration (see
  [Risks](#risks)).
- Gate: G1 is identical with the Meson binaries. Autoconf stays as a
  fallback until 2c passes.
- **Done 2026-11-29**, in two commits: first the snapshot tool, then the
  Meson build. The details are in `CHANGES.md` ("Reference tooling" and
  "Build system (Phase 2)").
  - **Decisions taken by the user (2026-11-29):**
    1. **rpcgen runs in the build directory.** `custom_target`s generate
       `genebank.h`, `genebank_xdr.c`, `tiexdrcom.h` and
       `tiexdrcom_xdr.c`, with `-DHAVE_TDT_FST_LST_OFSTTYP`. Meson never
       writes into `tierra/`. The tracked rpcgen outputs stay for autoconf
       until 2c (D7).
    2. **`-U_FILE_OFFSET_BITS` in 2a.** Meson always adds
       `-D_FILE_OFFSET_BITS=64`, which changes 114 lines of the
       preprocessed `tie_inc.c`. The `-U` after it, in the project
       arguments, restores the identity. Phase 3 removes it as its own
       gated change.
    3. **No `PLOIDY` option.** `meson.build` always passes `-DPLOIDY=1`.
       Phase 9 brings its own configuration.
    4. **Layout.** `project()` in the root `meson.build`, the targets in
       `tierra/meson.build`, the GUI in its own subdir later (Phase 5),
       build directories under `build/`.
  - **The snapshot tool first.** `tools/cpp-snapshot` took each program's
    flags from its `gcc -M` line, which missed `-DANSI` on `diffscan.c`
    and `reseq.c`. It now reads every object's own command, from
    `make -n -B` or from Meson's `compile_commands.json` (`--meson`), and
    writes 33 units, one per object, instead of 48.
  - **Check: the snapshot.** The Meson debug build and the autoconf build
    preprocess to the same bytes in all 33 units. Beyond that, the
    `.text`, `.data` and `.rodata` sections of every object are
    identical, so `-ffp-contract=off` changes nothing at `-O0`.
  - **Gate.** With the Meson debug binaries, G1 is `IDENTICAL` in all 17
    cases, and GR gives the V6.02 results (K1, K2).
    For information, the release build (`-O2`) is also `IDENTICAL` in
    all 17 G1 cases. So if `-O0` hides an uninitialized read (Risks),
    `-O2` on H1 does not expose it in these cases.
  - **Surprises:**
    - **rpcgen writes the input path into the `#include`.** Given
      `../../tierra/genebank.x`, the generated `.c` would include the
      tracked header by that path, and the generated headers would go
      unused. So the `custom_target` runs rpcgen in `tierra/` on the bare
      name and writes to the build directory, as `Makefile.in` does.
      rpcgen also refuses to replace an existing output, so the command
      removes it first.
    - **The generated rpcgen files are byte-identical to the tracked
      ones,** because the tracked ones are Fedora rpcgen output since
      `bef07d7` (step 3 above). That commit replaced the V6.02 files:
      the `#ifndef _WIN32` guards and the `#ifdef NET` fields went, and
      rpcgen's comment came in. This was not recorded at the time; it is
      now, under step 3 above and in `CHANGES.md`. The preprocessed output
      is the same either way.
    - **`--as-needed` drops three libraries:** `libcrypt` from `tierra`,
      `libXmu` from `threadtree` and `libtirpc` from `diffscan` and
      `reseq`. Each program still defines the same symbols.
    - **`CC=gcc` does not avoid ccache on H1.** `gcc` in `PATH` is
      `/usr/lib64/ccache/gcc`, for autoconf too. `CC=gcc` only keeps
      Meson from adding its own `ccache` in front, so
      `compile_commands.json` shows the plain command. The Meson
      builds of the evidence ran with `CCACHE_DISABLE=1`.
    - **Release `-O2` has 52 warnings instead of 23.** The new ones are
      `-Wstringop-truncation` 18, `-Wstringop-overflow=` 5 and
      `-Wmaybe-uninitialized` 6. All six `-Wmaybe-uninitialized` concern
      `mtis` (a `CellInd`), in `SystemWork` (`tierra.c:540`),
      `bookeep.c:892` and `instruct.c:2098`. These are candidates for the
      uninitialized reads in [Risks](#risks); Phase 3 (G4) looks at them.
  - **Open for 2c:** a `tieaudio` option. 2a builds only the default
    configuration, with `TIEAUDIO` off. Before 2c removes autoconf, Meson
    must build `tieaudcl` and `tie2pd` and add `-DTIEAUDIO` (D3).

### 2b. Separate translation units

- The `*_inc.c` files become normal translation units.
- **The compilation contexts stay apart.** Shared sources compile
  differently under `-DTIERRA` (the simulator), `-DARGTIE` (`arg`) and
  the analysis tools' settings.
  - Each context gets its own object set or static library.
  - No shared source is compiled once under merged macros.
- Name clashes and order dependencies that the unity builds hid are fixed
  here (see [Risks](#risks)).
- Gate: G1 is identical, and the `arg` output is identical on R3.
- **Done 2026-11-29**, in two commits: `tools/func-hash`, then the split
  in `tierra/meson.build`. The details are in `CHANGES.md`.
  - **All six `*_inc.c` files are the same:** `genio.c`, `portable.c`,
    `thrdana.c` and `queues.c`, under six program macros. Each program
    now compiles the four itself, so there are 24 objects, one set per
    context, linked in the place of the unity object.
  - **Decision taken by the user (2026-11-29):** the `*_inc.c` files
    stay, for autoconf only, until 2c removes autoconf. Autoconf names
    every object after its source in one directory, so it cannot build
    one `genio.o` per context.
  - **No name clash and no order dependency.** An inventory before the
    change compiled each part alone in each context: same symbols as the
    unity object, the same preprocessed text per file, and the same code
    per function (`tools/func-hash`). So no source changed, and the risk
    in [Risks](#risks) ("Unity builds") did not occur.
  - **Check.** `tools/func-hash` is identical for every program, Meson
    against autoconf (1318 functions). G1 is
    `IDENTICAL` in all 17 cases, R3 (`arg`) included, and GR gives the
    V6.02 results (K1, K2).
  - **`tools/func-hash` replaces the snapshot as the main check** for
    changes that alter the preprocessed units but not the code. It hashes
    every function with its relocations resolved to what they refer to,
    so that layout does not matter.

### 2c. Local XDR codec

- `xdr_codec.c` and `xdr_codec.h` encode and decode the structures that
  `genebank.x` and `tiexdrcom.x` describe today. The encoding is
  big-endian, with RFC 4506 padding.
- This removes `rpcgen`, the generated `*_xdr.c` and `*.h` files, and
  libtirpc.
- **Codec gate (G2).**
  - Decode every `.gen` file in all gene banks and in the R0 output,
    encode it again and compare the bytes.
  - The old `arg` (libtirpc) and the new `arg` each read the archives
    that the other wrote.
  - From identical input, both write identical bytes.
  - A test-only build also compares each structure against libtirpc.
- Then remove autoconf (`configure`, `configure.in`, `Makefile.in`,
  `config.*`) and `build-fedora.sh`, and update the README.

Exit criterion: a Meson build with no tirpc, rpcgen or shim. G1 and G2
pass.

- **Done 2026-11-30**, in two commits: the codec, then the removal of
  autoconf. The details are in `CHANGES.md`.
  - **The codec keeps the callers unchanged.** It has the names of
    libtirpc and rpcgen (`XDR`, `xdrmem_create`, `xdr_head_t`, ...), the
    structures are rpcgen's field for field, and even `XDR` keeps
    libtirpc's layout, because every caller has one on its stack. With
    full prototypes, as rpcgen gave them.
    - So `tools/func-hash` shows exactly the codec's own functions as
      changed, plus `txdr_destroy` and `txdr_getpos` (libtirpc's
      `xdr_destroy` and `xdr_getpos` are macros). Every other function, and
      every data section, is identical. Nothing that the rpc headers
      declared went missing.
  - **G2, in three tools:**
    - `tools/xdr-check`: the codec and libtirpc (with the rpcgen output of
      `6204613`) give the same bytes on random values of every item and
      structure, including too small buffers and decoding of random
      bytes. Every archive of the local runs (1224, and 1471 with the
      gate runs) round-trips byte for byte, with the same decoded memory
      in both.
    - `tools/arg-compare`: the old and the new `arg` write identical
      archives from every gene bank and read every archive identically, in
      nine modes.
    - G1 is `IDENTICAL` in all 17 cases, so the simulator writes the same
      genebanks; GR gives K1 and K2.
  - **Surprise: no archive has thread analysis data.** `ThreadAnalysis =
    1` crashes V6.02 (segmentation fault in `AllocThrdAnaEvent`), with the
    old and the new binary, at a point that depends on the memory layout.
    So that part of the format is checked with a synthetic archive
    (`xdr-check synth`). The crash is for G4 in Phase 3.
  - **The `.x` files are gone too.** The format is documented in
    `xdr_codec.h`, and `tools/xdr-check` takes the old implementation from
    Git.
  - **`-Dtieaudio=true`** replaces `TIEAUDIO=yes` (D3, open since 2a). Its
    build is identical, function for function, to autoconf with
    `TIEAUDIO=yes`.
  - **Left for later:** `-U_FILE_OFFSET_BITS` (Phase 3, its own gated
    change; done 2026-11-30), and the other-platform files in `tierra/` that no build uses
    (`*.mak`, `*.prj`, `*.bat`, `TieScrnSvr.cpp`; Phase 6).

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
     address as a string. **Done 2026-11-30 (step 6a, `CHANGES.md`).**
   - Make a genome whose track count or size does not match the build
     fail with a clear message instead of a crash (the `si7` case).
   - These change behaviour only on error paths, which no reference case
     takes, so G1 is not affected.
   - **Checkpoint defects K1 and K2 (D13).**
     - The C23 checkpoint format (D11) always saves `lo`.
     - It saves the genotype statistics in full precision.
     - From here on GR must pass. Uninterrupted runs do not change, so
       G1 is not affected.
     - **Done 2026-11-30 (step 6b).** Decided by the user that day: a new
       portable format now, not a patch of the raw V6.02 dump.
       `tierra/checkpoint.c` writes every field explicitly, little-endian,
       with pointers as offsets or indices. GR gives `IDENTICAL` for both
       cases. The details are in `CHANGES.md`.
7. **libc hygiene.** Replace `sprintf`/`tsprintf` into fixed buffers with
   `snprintf`, replace unbounded `strcpy`/`strcat`, and fix `-Wformat`.
8. **Checks.**
   - GCC and Clang builds with `-Werror`.
   - An ASan+UBSan build runs a short R0 and the R1 cases `si1`, `si2`
     and `si3`. Only those three reach the signed-overflow sites in
     `docs/semantics.md`. After step 5 they must be clean.
   - A unit test checks `ad` and `mo` directly. It includes
     `ad(INT_MIN) == 23648` for a 60,000-slot soup.
   - Uninitialized reads (Valgrind or MSan under Clang) are checked
     separately (see [Risks](#risks)).
   - `-fanalyzer` is advisory.

Exit criterion: zero warnings on GCC 16 and on Clang. R0-R3 are
identical, and the sanitizer run is clean.

- **Done 2026-11-30**, in 13 commits, each through G1. The details are in
  `CHANGES.md`, "C23 conversion (Phase 3)". The exit criterion is met:
  - **G3.** No warning with `-Dwerror=true` on GCC 16 and Clang 22, debug
    and release, with and without `-Dtieaudio=true`.
  - **G1.** `IDENTICAL` for all 17 cases with the GCC build, and with a
    plain Clang build too.
  - **G4.** ASan+UBSan (Clang) and MSan run R0-a, R1 `si1`-`si3` and R3
    without a report and `IDENTICAL`. `tests/test_admo.c` checks `ad`,
    `mo` and the register arithmetic, with `ad(INT32_MIN) == 23648`.
  - **GR passes** since the C23 checkpoint (step 6b): `IDENTICAL` for both
    cases.
  - **How the steps were checked.** Steps that should not change code were
    checked with `tools/func-hash` (every function identical) before G1:
    the prototypes, `P_()`, the `stdint.h` types, most of step 4. Under C23
    the only code difference was glibc's `__isoc23_sscanf`.
  - **Surprises:**
    - `P_()` gave prototypes all along: `portable.h` defines `ANSI` for
      GCC. The `#define const` next to it never applied either.
    - Three accidental V6.02 behaviours, kept by D14 and listed there:
      `togbf`, `Broad2Get`, and template probes that read the heap just
      outside the soup (always 0 in the reference).
    - Bugs found by the sanitizers and the warnings: off-by-one `%Ns`
      widths, an index grown with the encoded entry size, pointers
      compared in their low 32 bits (`TNULL`), a non-re-entrant `FEExit`,
      `porterrmsg` printing stack contents, tools exiting 0 after a fatal
      error, and more (`CHANGES.md`). None changes a reference result.
    - Thread analysis (`ThreadAnalysis = 1`) crashed in
      `AllocThrdAnaEvent`, as in V6.02 (found in Phase 2c). Fixed during
      Phase 3b: eleven sites indexed an array in the same expression that
      grows it (`CHANGES.md`).
  - **Left open:** the `-fanalyzer` findings marked "possibly real" in
    `CHANGES.md`; `[[nodiscard]]` and error handling for the I/O wrappers;
    the D14 batch.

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
  - **Who reads the result** (`is.hipofst`, `is.hipofsttype`), from
    reading the code on 2026-11-29:
    - thread analysis (`thrdana.c`);
    - `GetCurGene` (`tierra.c:1244`), which runs on every instruction
      and sets `curgene`.
  - **`GetCurGene` uses only the same-cell case** (`hipofsttype == 0`).
    `WhoIs` already answers that case from the current cell without
    calling `FindHost` (`bookeep.c:1145`). Only the foreign-cell case is
    expensive.
  - `curgene` is read only by thread analysis (`thrdana.c:693`).
  - **This is not enough to skip the lookup.** The readings above come
    from code alone and have not been tested. Optimization steps 1 and 3
    test them.
  - Instructions (`instruct.c:1494`, `1811`, `2562`) and the mutation
    bookkeeping in `rambank.c` also call `WhoIs`. Those calls need the
    full answer whatever the analysis settings.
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

1. **Cheap variants first.**
   - Profile again with the genebank on and with gene definition files
     loaded (`genelkup` not null). That is the path where `GetCurGene`
     does real work.
   - Try a per-CPU last-host cache. Before `FindHost`, check whether the
     target lies in the cell found last time. The cache is invalidated on
     every memory event, and the debug check from step 2 verifies it.
   - Profile again. Build the owner map only if `FindHost` still
     dominates.
2. **Owner map.**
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
3. **Skip work nobody reads.**
   - Two conditions must hold:
     - every reader of the `WhoIs` result at `tierra.c:578` is shown to
       need only the same-cell answer when `ThreadAnalysis` is off. The
       readers are `GetCurGene` and `thrdana.c`;
     - G1 passes with the genebank on.
   - Only then compute the foreign-cell part lazily. It is not dropped
     just because thread analysis is off.
   - The same applies to `AllocThrdAnaEvent` and its siblings, which show
     about 1 % in the profile with analysis off.
4. **No string compares at run time.**
   - Resolve the mnemonics from `opcode.map` into an `enum` once, at load
     time.
   - Replace every `strcmp` against mnemonic strings on execution paths
     (the `decode.c` `surf` and `getipp` branches, `FindPutCell`, and the
     sites behind the `TimeSlice` samples) with enum compares.
5. **Template search with AVX2.**
   - This step is done only if `ctemplate` or `adrfindtmp` are still
     significant after steps 1-4.
   - It searches the complement `nop0`/`nop1` pattern 32 slots at a time:
     `vpcmpeqb`, then `vpmovmskb`, then `tzcnt` forward or `lzcnt`
     backward (BMI1).
   - It must give exactly the scalar semantics: nearest match first,
     `SearchLimit` bound, wrap at the soup ends, `MinTemplSize`.
   - The scalar version stays as the reference and as the fallback.
     Dispatch uses `__builtin_cpu_supports("avx2")` at startup, so a
     non-AVX2 host runs the same results. A test compares both versions on
     random soups and on recorded soups.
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
- **CRC32C for the genome hash.** The hash is part of the file format:
  - `genio.c:676` copies it into the archive index;
  - `genebank_xdr.c:78` serializes it.

  It stays unchanged.
- **Vectorizing the instruction loop itself.** Each creature's
  instructions are serially dependent.

Exit criterion for each step: G1 identical, with a measured before/after
on the reference cases. A step with no measurable gain is reverted and
recorded as declined.

### Done (2026-11-30)

R0-long, release build, median of five runs (`tools/bench`; the steps,
numbers and checks are in `CHANGES.md`, Performance):

| | Cycles per instruction | MIPS (CPU time) |
| --- | ---: | ---: |
| Baseline (`5033f83`) | 3003 | 0.93 |
| After Phase 3b (`0b913e2`) | 289 | 10.77 |

That is 11.6 times the baseline. Every step kept G1 and GR identical.

- **Done:** step 1 (last-host cache, then replaced by the owner map of
  step 2), step 2, step 3 for the thread analysis calls, step 4, and,
  found by measuring, two steps not in the list: no division in the
  interpreter loop (6a), and no signal masking without the audio server
  (6b, the largest single gain after the owner map: 2.0 times).
- **Declined, with measurements:** the lazy foreign-cell lookup of step 3
  (its result is saved in the checkpoint), the AVX2 template search of
  step 5 (searches are short and almost every slot is a nop; a word
  comparison gave nothing either), the dispatch of step 6 (8 % of the
  branch misses), and large pages (step 7, not at the default size).
- **Measurement rules, changed.** The primary measure is now user-space
  cycles per Tierra instruction (`perf stat`), which does not depend on
  the clock frequency; at 10 MIPS a run of R0-long takes 15 s, and the
  1 s clock lines of `run.out` no longer separate steps of a few percent.
  The counters of the rules above are reported per Tierra instruction.
  Builds that are compared must have the same options: the first numbers
  of this phase came from a build with `-Dtieaudio=true` and were redone
  (`CHANGES.md`).
- **Found and fixed on the way:** the V6.02 crash with thread analysis or
  gene definition files (an array indexed in the expression that grows
  it), and a wrong condition from step 4 in the thread analysis event
  filter, which no gate could see. `tools/fixtime.c` makes runs with
  thread analysis comparable byte for byte.
- **Where the time goes now** (R0-long): `ctemplate` about 25 %,
  `FetchDecode` and `TimeSlice` together about 25 %, then the decoders,
  `WhoIs` and `HostMapFind`. A Tierra instruction costs about 660 x86
  instructions: the interpreter does much bookkeeping per instruction
  (the `is` record, `Deconstruct`, `GenExExe`), which is the place to
  look next, not the algorithm.
- **Open:** `-Dtieaudio=true` still checks the clock and masks signals
  after every instruction; Phase 8 deals with it.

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
4. **Flow control.** The simulator never blocks on a client. A slow or
   stalled client cannot change the run.
   - Every snapshot carries a frame ID and the `InstExe` at which it was
     taken.
   - A soup map is 240 KB at the default size. It is sent in bounded
     chunks, for example 16 KB, and each chunk carries the frame ID and
     its offset.
   - Each client has a bounded send queue.
     - When the queue is full, whole pending snapshot frames are
       dropped, oldest first. The next frame states how many were
       dropped.
     - A frame that has started sending is either completed or abandoned
       as a whole.
   - **Command acknowledgements and error replies are never dropped.**
     - They use a separate small queue, which is always sent first.
     - If that queue overflows, the client is disconnected and the run
       continues.
   - The frame format is also the replay recording format (Phase 5).
5. **Commands, GUI to simulator:** pause, resume, step N instructions, and
   save soup through the existing save path. Later possibly inject a
   genome from a `.gen` file. Any command that changes the run is logged
   in `tierra.log`.
6. **Non-perturbation gate (G5).** The same case runs three times:
   - with no client;
   - with a client that requests snapshots at the maximum rate and reads
     them;
   - with a client that connects, requests snapshots and never reads.

   All three must finish with identical evolutionary outputs, meaning the
   G1 artifacts. The observer must not consume RNG values, change slice
   order or touch reaper state.
7. **Headless test client.**
   - `tierra-observe --dump` prints messages for tests and for debugging
     without the GUI.
   - `tierra-observe --record FILE` writes the received frames to a file.

Shared memory with a seqlock is the fallback if socket snapshots are
measurably too slow. It is not built unless that is measured.

### Done (2026-11-30)

- `tierra si --observe[=PATH]`, `tierra/observer.c`,
  `tierra/observer_proto.h`, the client `tierra-observe`, and the protocol
  in `docs/observer.md`. Items 1-7 as written above, with these choices:
  - the simulator polls every 100,000 instructions, between slices, and
    `step N` stops at the first slice boundary after N instructions;
  - the soup map's genotype ids are indexes into a dictionary sent in
    the same frame, so they work for any soup size; a client keys its
    colors by size and label;
  - genomes are sent as opcodes, and `HELLO` carries the mnemonic table
    from the simulator's opcode map, which is what `arg` decodes with.
- Gate G5 (`tools/compare-observe --all`): all 16 soup cases identical to
  G1 with no client, a reading client and a stalled client; also under
  ASan+UBSan for two cases. With the observer off, the speed is unchanged.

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
   - The GUI opens frame recordings from Phase 4
     (`tierra-observe --record`), so GUI work starts from real recorded
     runs.
   - It also opens finished runs from a genebank directory and
     `tierra.log`.
7. **Later:** a phylogeny view built from the parent links in the
   genebank.

The GUI has no genome editing at first. It follows the system light or
dark style and HiDPI through libadwaita.

### Done (2026-11-30)

`tierra-gui` (`gui/`, `docs/gui.md`), items 1-6:

- Soup map, population heatmap, genotype table, genome view against the
  parent, run controls and replay of recordings, as written above.
- **Finished runs** are read with `arg` itself: the GUI runs `arg x` on
  copies of the genebank archives and reads `tierra.log`. A genebank holds
  no soup and no population history, so for it the soup map is replaced
  by a note, and the bottom view shows genotypes by origin time and size.
- **Speed** in the header is shown (MIPS, live), not set: the simulator
  has no throttle the observer could drive.
- **Testing:** `--screenshot FILE` renders the window into a PNG, so the
  GUI is checked headless under `GDK_BACKEND=broadway`, also under
  ASan+UBSan.
- Item 7, the phylogeny view, is not done. G5 still holds after the
  observer changes the GUI needed (`CHANGES.md`, GUI).

## Phase 6: documentation and release

- `CHANGES.md` lists every change against V6.02, phase by phase. The
  license requires this.
- The README marks the project plainly as an altered version, keeps the
  credits from `Tierra.doc`, and links the original source and the
  `v6.02-original` branch.
- The `license.h` notice stays unaltered in every kept source file.
- Notify the principal author before publishing modified sources (see
  Licensing).
- **First release (D12).**
  - It contains the single-soup C23 core, an `arg` compatible with V6.02
    archives, the observer interface and the GTK GUI.
  - It is tagged on `fedora-build` when G0-G5 and GR pass.
  - Phases 7, 8 and 9 are later extensions. They follow their own gates,
    such as G7, and do not delay the release.

### Done (2026-11-30)

- `CHANGES.md` covers every phase; the README marks the branch as
  altered, with the credits, the license and the links; the V6.02 notices
  are unchanged, and the new source files refer to the license.
- The DOS and Windows files left from Phase 2c are removed.
- The release gates G0-G5 and GR pass from a clean checkout (`CHANGES.md`,
  Documentation and release), with one intended G2 difference: the
  diploid `gb7` ancestor, which `arg` refuses under `PLOIDY=1`.
- The release is tagged locally. **Not done, and not for the code to do:**
  notifying Thomas S. Ray before the modified sources are published, and
  publishing (pushing the branch and the tag).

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

### Done (2026-11-30): model 7a

- `tierra-multi`, `tierra/multisoup.c`, gate G7 (`tools/compare-multi`) and
  the genebank merge (`tools/merge-genebanks`), as above;
  `docs/multisoup.md` describes them. G7 holds for 2 soups (ring) and 4
  soups (full) across pinned, reversed and unpinned placements.
- Choices the plan left open: an epoch ends at the slice boundary after
  the budget; an empty soup ends its epoch at once; a migrant that does
  not fit its 64 KB mailbox is lost and counted; immigrants are placed
  with the widest tolerance `MemAlloc` accepts.
- Measured: two soups on the two cores give 1.68 times one soup's
  throughput; all four threads give 1.77 times.
- Still open: model 7b, the GUI views, and resuming a multi-soup run.

### Model 7b (2026-11-30)

- The network instructions run on the transport, deterministically
  (`docs/multisoup.md`, `CHANGES.md`). Not ported: `divide` with an
  address, subnets, the cluster server map.
- Ray's `0960aad` reproduces with `si-Net`'s parameters
  (`tools/net-setup`) and ships its daughters with `divide` to an address
  (`netdivide`), deterministically (2026-12-01).
- The GUI shows every soup: maps side by side, one time axis, the
  migration matrix. Still open: tracking a genome across soups by its
  content hash in the GUI (`tools/merge-genebanks` does it offline).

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

### Done (2026-11-30): the modernization part

- The audio server is part of the C23 core under G1: the audio build is
  identical to the reference apart from its own parameters in `soup_out`,
  and no longer slower (its signal handler only sets a flag).
- The size-population events are an observer frame (`SUB_SIZEPOP`,
  `SIZEPOP`).
- `tieaudcl` uses ALSA.
- **The bridge, a first proposal** (2026-11-30, at the user's request):
  `tierra-midi` reads the observer and sends to an ALSA MIDI port, with
  patchlab's CC16-20 macros by default and the MA3 renderer's CC109-113 as
  a profile. The mapping (`docs/sound.md`) waits for the user's verdict by
  ear; the deterministic twin through `render_midi` is not built.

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
| G0 determinism | Phase 0 | every case in `ref/cases.tsv` identical on two runs, from a clean checkout |
| GR resume | Phase 0: V6.02 results recorded. Phases 1-2: the same results. From the C23 checkpoint (Phase 3) on: pass | `tools/compare-resume --all`: the resumed run is identical to the uninterrupted run with a checkpoint at the same point, in exit status, `tierra.log`, `soup_out`, soup and RNG state, and genebank (D13) |
| G1 identical | every commit in Phases 1-3 | `tools/compare-ref --all` reports `IDENTICAL` against the host's reference |
| G2 codec | Phase 2c | every `.gen` round-trips byte-exact. Old and new `arg` read each other's archives and write identical bytes from identical input |
| G3 warnings | Phase 3 | zero warnings, GCC 16 and Clang, `-Werror` |
| G4 sanitizers | Phase 3 | ASan+UBSan clean on short R0 and on R1 `si1`-`si3`. The `ad`/`mo` unit test passes, including `ad(INT_MIN) == 23648`. No uninitialized reads |
| G4b performance | each Phase 3b step | G1 identical, measured before/after recorded |
| G5 non-perturbation | Phase 4 | three runs identical: no client, reading client, stalled client |
| G7 multi-soup | Phase 7 | identical across repeated runs and across CPU placements |

The first release needs G0-G5 and GR (D12). G7 belongs to Phase 7.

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
