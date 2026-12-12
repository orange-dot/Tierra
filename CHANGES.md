# Changes against Tierra V6.02

This repository is an **altered version** of the Tierra Simulator V6.02,
Copyright (c) 1990-2004 Thomas S. Ray. It is not the original software. The
original source is at <http://tomray.me/tierra/source/> and on the
`v6.02-original` branch. The Linux patches by bioerrorlog are on `main`.
Credits are listed in `Tierra.doc` and `tierra/license.h`.

The Tierra license requires every change to be documented. Simulator source
files (`*.c`, `*.h`) are unchanged unless an entry below says otherwise.
Phase 1 entries change them (see "Scope cut").

## Build (fedora-build branch)

Since Phase 2c the build is Meson only (see "Build system (Phase 2)"
below). The entries in this section describe `build-fedora.sh` and the
autoconf build, which were the build until then.

- `build-fedora.sh` builds V6.02 with GCC 16 and current glibc:
  `-std=gnu89`, libtirpc for XDR, and configure cache values for `bool_t`
  and `enum_t`. Until Phase 1, step 3, it also built the Beagle Explorer
  X11 client. Until the end of Phase 1 it also added `compat/termio.h`, a
  shim for the removed `<termio.h>`.
- Out-of-tree builds, for extra compiler flags:
  `EXTRA_CFLAGS=... ./build-fedora.sh DIR`. The script still passes
  `PLOIDY` to `make`, but a value other than 1 now stops at the guard in
  `tierra.h`, because the diploid code is gone (D10, Phase 1, step 6).
- **The reference build defines `SHADOW`.** `configur.h` leaves it
  commented out, but instruction set 1 (`si1`, `gb1`) needs shadow
  registers. For `si0`, `si3`, `si8` and the allocator and slicer variants,
  results are bit-identical with and without `SHADOW`. This was checked on
  2026-11-29 by two runs per case, comparing logs, genebanks, `soup_out`, and
  the soup and RNG state.
- `.gitignore` covers build outputs and the quick-start genebank files.

## Reference tooling (Phase 0)

- `ref/cases.tsv` lists the reference cases, with seeds, limits, expected
  ends and SHA-256 of every input. `ref/r3-inputs.sha256` lists the
  inputs of the assembler round trip.
- `tools/ref-setup` builds a case directory from that file and checks the
  input hashes. It does not change any simulator file.
- `ref/mask` holds the mask rules for wall-clock fields. `tools/ref-run`,
  `tools/ref-hash` and `tools/ref-capture` run, hash and record the
  reference. `ref/H1/` holds the reference of host H1: a manifest and
  hashes per case.
- `tools/cpp-snapshot` preprocesses every translation unit of a
  configured tree with its program's flags. Two identical snapshots show
  that a change removed only code that no build compiles.
- **`tools/cpp-snapshot` takes its flags from the object rules** (Phase
  2a, first commit). It used the `gcc -M` line of each program, which
  lacks `-DANSI` for `diffscan.c` and `reseq.c` and adds a program macro
  to the XDR objects (see "End of Phase 1" below).
  - It now reads the compile command of every object from `make -n -B`
    (`gcc ... -c ... X.c -o X.o`) and writes one snapshot per object:
    `OUT/<program>/<source>.i`, and `OUT/common/<source>.i` for the
    objects linked into more than one program (the three XDR objects). So
    there are 33 units instead of 48.
  - `--meson BUILDDIR` reads the commands from Meson's
    `compile_commands.json` instead, drops the flags that are not for the
    preprocessor (`-MD`, `-MQ`, `-MF`, `-o`, `-c`,
    `-fdiagnostics-color=*`, `-Winvalid-pch`), and writes the same
    layout, with a static library's objects under `common/`.
  - **Checks**, on the autoconf build at `e46c439`:
    - 28 of the 30 program units are identical to the old tool's
      output. Each of the three `common/` XDR units is identical to all
      six copies the old tool made under the program macros.
    - `diffscan.c` and `reseq.c` differ, as expected: they now take the
      `#ifdef ANSI` side (prototypes instead of K&R declarations).
    - Two out-of-tree builds that differ only in `STACK_SIZE` (10 and
      11, `configur.h`) give 16 differing units, all in `tierra/`.
- **`tools/func-hash`** (Phase 2b) hashes the code of every function in a
  set of object files, independent of layout. It is for changes that alter
  the preprocessed units but should not alter the code, such as splitting
  the unity builds.
  - Each function's disassembly (`objdump -dr`) is hashed with addresses
    dropped, and with each relocation replaced by what it refers to: the
    function and offset for `.text`, the bytes (up to the NUL) for
    `.rodata`, and the object symbol and offset for `.data` and `.bss`.
    Meant for `-O0` objects.
  - **Checks:**
    - For all eight programs, the autoconf objects and the Meson debug
      objects of Phase 2a give the same output (1318 functions).
    - Each `*_inc.c` object and the four objects of its parts
      (`genio.c`, `portable.c`, `thrdana.c`, `queues.c`) compiled
      separately with the same flags give the same output, in all six
      contexts (717 functions).
    - One changed character in a string literal of `queues.c` changes
      exactly one hash, that of `EntBotSlicer`.
- **`tools/xdr-check`** and `tools/xdr-check.c` (Phase 2c, gate G2)
  compare the local XDR codec with libtirpc and the rpcgen output of the
  last tree that used them (commit `6204613` by default, taken from Git).
  The test program is compiled once against each and must print the same
  bytes:
  - `vectors`: random values of every item and structure, encoded into a
    full buffer and into one that is too small, and random bytes decoded,
    also too few; counted arrays decoded in place and into a null pointer,
    and with a count that overflows. The output has the status, position
    and bytes of every call and the memory of every decoded structure.
  - `walk FILE.gen`: decodes an archive item by item (header, index,
    genome, GenBits, thread analysis data) and encodes every item again at
    its offset. Every byte must be covered and come back.
  - `synth`: the libtirpc build writes an archive with random thread
    analysis data in each genotype, because no run writes such data (see
    "2c" below). Both builds then walk it.
  - **Checks:** four deliberate errors in a copy of the codec (word order
    of `double`, `I8s` zero-extended, an array of 0 elements allocated,
    the decode bound off by one) and an `I32s` decoded off by one are all
    caught. A missing overflow check in the counted arrays is not
    observable here: `calloc` of the overflowing size fails either way.
- **`tools/fixtime.c`** (Phase 3b): an `LD_PRELOAD` shim that makes
  `time` and `gettimeofday` return a constant, so that two runs with
  thread analysis on can be compared byte for byte (their genebanks hold
  wall-clock times that `tools/ref-hash` does not mask).
- **`tools/bench [-t TIERRA] [-n RUNS] CASE...`** (Phase 3b) sets a case up
  once and runs a copy of it several times, one at a time, under
  `perf stat`. It reports, with the best and the median: user-space CPU
  cycles per Tierra instruction (`cyc`, independent of the clock
  frequency), million instructions per second of the process's CPU time
  (`cpu`), and million instructions per second over the whole run and its
  last quarter from the 1 s clock lines of `run.out`. Per Tierra
  instruction it also gives the medians of x86 instructions, branch misses,
  L1 data load misses and last-level cache load misses (the counters of
  the plan's measurement rules). Default: the release build
  (`build/meson-release`).
- **`tools/arg-compare OLD NEW [FILE.gen...]`** (Phase 2c, gate G2) runs two
  `arg` binaries side by side. Both create the archive of every genome size
  of every gene bank (`arg c`), which must be byte-identical, and both read
  it and every given archive with `t`, `tv`, `x`, `xv`, `xa`, `xad`, `xadl`,
  `xadlu` and `xadlus`: exit status, output and every extracted file must
  be identical.
- `tools/compare-ref` is the gate. It runs cases with a given binary and
  reports `IDENTICAL` or the first difference.
- `tools/compare-resume` and `ref/resume.tsv` are the resume gate (GR).
  They compare a stopped and resumed run with an uninterrupted one. V6.02
  fails both cases, through two checkpoint defects (K1 and K2 in
  `docs/modernization-plan.md`, Phase 0, step 7). The simulator is not
  changed here; the fixes belong to the C23 checkpoint (D13).
- `.gitattributes` keeps LF line endings for genomes, opcode maps, soup
  files and the reference files, so that their hashes hold on Windows
  checkouts too.

## Scope cut (Phase 1)

Every step below leaves evolution unchanged: `tools/compare-ref --all`
reports `IDENTICAL` for all reference cases after each commit.

- **Step 1, other platforms.**
  - Removed `msvcc/` (Visual C++ 6 project files), `tierra/tiewinlib.c`
    (Windows library) and the Mac soup files `tierra/si0-mac` and
    `tierra/si0-mac-net`.
  - Removed the preprocessor branches for other platforms from the 44
    source and header files that the Linux build compiles:
    - Windows: `_WIN32`, `__WIN32__`, `__GUI__`, `__CONSOLE__`,
      `__FLAT__`;
    - Mac: `__MWERKS__`, `THINK_C`;
    - Amiga: `AMIGA`, `amiga`;
    - VMS: `DECVAX`, `__vax__`;
    - DOS: `__TURBOC__`, `DJGPP`, `__WATCOMC__`, `MSDOS`;
    - IBM 3090: `IBM3090`;
    - other Unix systems: `__TRS6000__`, `__SOLARIS2__`, `__sgi`,
      `__mips__`, `__sparc__`, `__m68k__`, `LUNA`.

    Branches on `unix` and `__linux__` are now unconditional.
  - **Method.**
    - The branches were removed mechanically with `unifdef` 2.12.
    - By hand: an empty `#ifndef _WIN32` block in `tsetup.c`, and nine
      mixed conditions. In those, the platform part was dropped, as in
      `defined(MEM_CHECKER)||defined(_WIN32)`, which became
      `MEM_CHECKER`.
  - **Untouched files.**
    - `license.h` and the rpcgen outputs (`genebank.h`,
      `genebank_xdr.c`, `tiexdrcom.h`, `tiexdrcom_xdr.c`).
    - The files that the Linux build does not compile:
      - the network code and the bundled XDR, which go in steps 2 and 4;
      - the audio client and Pure Data bridge (`tieaudcl.c`,
        `tie2pd.c`), which are modernized with D3.
  - **Check.** `tools/cpp-snapshot` preprocesses every translation unit
    with each program's own flags: 57 units in 9 programs. The output
    before and after is identical.

- **Step 2, the bundled XDR.**
  - Removed `xdr.c`, `xdr_mem.c`, `xdr_array.c`, `xdr_float.c` and
    `xdr.h`, Sun's XDR routines, which V6.02 shipped for Windows.
  - Removed the `#ifdef MEM_CHECKER` blocks that included them in the six
    `*_inc.c` files. A `MEM_CHECKER` build now takes XDR from libtirpc,
    like every other build.
  - **Left in place:**
    - the `#ifdef _WIN32` includes of `xdr.h` in the rpcgen outputs and
      their `.x` sources, which are replaced in Phase 2c. (Step 3 replaced
      the rpcgen outputs, which lost these includes there; see below. The
      `.x` sources still have them.)
    - the include in Beagle, which goes in step 3.
  - **Check.** The `tools/cpp-snapshot` output is identical before and
    after.

- **Step 3, Beagle (D1).**
  - Removed the Beagle Explorer: `Bglcom/`, `Bglserv/`, `Bglclnt/`,
    `Bgl-GUI_X11/`, `Bgl-UI_stdio/` and `tierra/tbglpasswd.c`.
  - Removed `tierra/etc/`, which held the Beagle password files
    (`passwd`, `req_app`).
  - The default frontend is now `FRONTEND=stdio` (`Makefile.in`). V6.02
    built `FRONTEND=bgl`, which is the stdio frontend plus the Beagle
    server (`-DBGL -DBGL_SERV`). The Beagle blocks of `Makefile.in` are
    gone.
  - Removed the `BGL`, `BGL_SERV` and `BGL_CLNT` branches from 16 source
    files with `unifdef`. Mixed conditions lost their Beagle part, as in
    `defined(NET)||defined(BGL)`, which became `defined(NET)`.
  - `build-fedora.sh` no longer builds the client. The README says where
    the client is now.
  - **Warnings no longer wait for a key (`frontend.c`, `FEError`).**
    - V6.02 built `FRONTEND=bgl`. In that build, a non-fatal warning was
      printed and the run went on.
    - The plain stdio frontend also printed "Press any key to continue"
      and then waited for a key. That stops a headless run at every
      warning (D4).
    - That block is removed, so warnings behave as in the reference
      build. The fatal-exit message is unchanged.
  - **Checks.**
    - **Behaviour.** A build of the unchanged source with
      `FRONTEND=stdio` was compared with the reference. Exit status,
      `tierra.log`, `soup_out`, soup and RNG state, and genebank were
      identical in all cases. So the Beagle server does not affect
      evolution.
      - Five cases differed in `run.out`, and only by the "Press any key
        to continue" lines, one to four per case.
    - **Source.** For that stdio build, the `tools/cpp-snapshot` output
      is identical before and after the `BGL` branches were removed. It
      covers 48 units in 8 programs. The final snapshot differs only by
      the removed prompt in `frontend.c`.
    - The final build passes the gate.
  - **The tracked rpcgen outputs were replaced** (recorded afterwards, in
    Phase 2a). This commit also replaced `genebank.h`, `genebank_xdr.c`,
    `tiexdrcom.h` and `tiexdrcom_xdr.c` with the output of Fedora's
    rpcgen for the unchanged `.x` files, with `-DHAVE_TDT_FST_LST_OFSTTYP`
    and without `-DNET`. It was not recorded at the time.
    - **Gone:** the `#ifndef _WIN32` guards and the `_WIN32` include of
      `xdr.h`; the `#ifdef NET` fields of `indx_t` and their XDR code; the
      `#ifdef USE_PORT` field `taev_port` of `ThrdAnaEvent` and its XDR
      code; the `#ifdef HAVE_TDT_FST_LST_OFSTTYP` lines, whose content
      stays, so the files now assume that macro; `_WIN32` in a
      `defined(__STDC__) || ...` condition; the execute bits.
    - **Added:** rpcgen's "do not edit" comment, `register int32_t *buf;`
      in each XDR routine and an unused `int i;` in `xdr_Metabolism`.
    - **Effect: none on the build.** Every build defines
      `HAVE_TDT_FST_LST_OFSTTYP` and no `_WIN32`. `USE_PORT` came only
      with `NET=yes`, which was off by default (and is gone since step
      4). The snapshots
      of this step were identical, and the gate passed.
    - Since then, the tracked files are byte-identical to what Fedora's
      rpcgen generates, which is what Meson does (Phase 2a). Phase 2c
      removes them.

- **Step 4, network Tierra (D2).**
  - The last tree with the network code is `bef07d7`. Phase 7b recovers
    it from there.
  - **Removed files:**
    - in `tierra/`: `tiecomm.c`, `tiecomm.h`, `tiecommtcp.c`,
      `tiecommudpasm.c`, `netfunc.c`, `tieudptnl.c`, `tieudptnlc.c`,
      `opnsock.c`, `opnsock.h` and `log2ipmap.c`;
    - the network XDR messages `mesg.x` and `datpkt.x`, with their rpcgen
      outputs `mesg.h`, `mesg_xdr.c`, `datpkt.h` and `datpkt_xdr.c`;
    - `clstrsrvr/`, the cluster server, with its makefiles. Its `si-Net`
      is a four-line server configuration (port, request time,
      bandwidth), not the soup file `tierra/si-Net`, which stays.
  - **Removed branches.** `unifdef` treated `NET`, `CLSTRSRVR`,
    `USE_PORT`, `NETMON`, `MSGCHKSUM`, `PKTCHKSUM` and `LOG2IPMAP` as
    undefined, in 19 of the source and header files that the build
    compiles. No build defined any of them: `NET` was off, and
    `Makefile.in` set `USE_PORT` only with `NET=yes`.
    - This removes the `NET`-only instructions: `surf` and `surff`
      (`migrate`), `tpings`, `tpingr`, `getip`, `getipp` and `getippf`.
      It also removes the `USE_PORT` decoding of `divide`, and the IP map,
      ping and emigration code in the core.
    - The opcode maps still name these instructions. A non-network build
      of V6.02 did not have them either.
  - **By hand,** in the `#if` line and in its `#else` and `#endif`
    comments:
    - `defined(TIERRA)||defined(CLSTRSRVR)` became `TIERRA`, in 15
      conditions. Three of them were then empty and were removed;
    - `defined(NET)||defined(TIEAUDIO)` became `TIEAUDIO`, in four
      conditions. The audio paths stay (D3). A fifth, in `tsetup.c`, was
      already empty in V6.02 and was removed;
    - `CLSTRSRVR` was dropped from 13 longer lists, in `queues.c`,
      `globals.h`, `portable.c`, `prototyp.h` and `tierra.h`. `queues.c`
      changed only here;
    - the network branches left two more blocks empty, one in
      `thrdana.c` and one in `tierra.h`. Both were removed;
    - the commented-out `#define NET` line in `configur.h` was removed.
  - **Not treated as network switches:**
    - `NETTYPE`, `TCP`, `UDP` and `UDPASM`. These are values: `tiecomm.h`
      defined the last three, and `Makefile.in` set `NETTYPE` with
      `NET=yes`. The reference build defines none of them, so a test such
      as `#if NETTYPE == UDPASM` reads `0 == 0` and is true. They were not
      passed to `unifdef`. All their uses sat inside `NET` blocks and went
      with them.
    - `CLSTRAVGLNK`, `CLSTRANADBG` and `CLSTRPYTHDIST`. These belong to
      the clustering in the thread analysis (`thrdana.c`), not to the
      cluster server, and stay.
    - `MON` and `MONKIM`, the monitor hooks. `tierra.h` compiles the
      `MonSock` type under `#ifndef MON` today, so removing them would
      change the build. `MonSock` has no users left.
  - **Build.** `Makefile.in` no longer has the `NET` and `NETTYPE`
    settings, the network sources and XDR files, the `-DNET -DUSE_PORT`
    rpcgen flags, the programs `log2ipmap`, `tieudptnl` and `tieudptnlc`,
    or their rules. `.gitattributes` no longer names `clstrsrvr/`.
  - **Left in place:**
    - the network data (D8): `si-Net`, `gb-Net9/`, `gb-Netcluster/`,
      `opcode-Net3.map`, `MapFile-Net` and `NetgbTom`, and also
      `use_port_opcode.map`;
    - the `#ifdef NET` block of `genebank.x` and the tracked rpcgen
      outputs (D7), which Phase 2c replaces;
    - `configure.in` and the tracked `configure`. They still substitute
      `LOG2IPMAPLDLIBS`, `TIEUDPTNLLDLIBS` and `TIEUDPTNLCLDLIBS`, which
      nothing uses now, like `TBGLPASSWDLDLIBS` after step 3;
    - Ray's description of network Tierra in `tierra/README` and
      `Tierra.doc`.
  - **Checks.**
    - **Source.** The `tools/cpp-snapshot` output is identical before and
      after, with 48 units in 8 programs.
    - **Gate.** `tools/compare-ref --all` reports `IDENTICAL` for all 17
      cases.
    - **Resume.** `tools/compare-resume --all` gives the recorded V6.02
      results: K1 for `RS-si0`, K2 for `RS-si8`.

- **Step 5, curses frontend (D4).**
  - The last tree with the curses frontend is `7a80722`.
  - **Removed branches.** The `FRONTEND=basic` paths went from 14 of the
    source and header files that the build compiles: `frontend.c`,
    `portable.c`, `ttools.c`, `micromon.c`, `instruct.c`, `prototyp.h`,
    `rambank.c`, `tierra.c`, `tsetup.c`, `globals.h`, `bookeep.c`,
    `diskbank.c`, `soup_in.h` and `tierra.h`.
    - This removes the curses screen layer of `portable.c` (`tinitscr`,
      `tclear`, `tmove`, `tmvgetch` and the other `t*` wrappers, with the
      Win32 console emulation of curses), the screen paths of the
      frontend, the basic-mode display of the micro debugger, the
      `query_spec_d` histogram screen in `ttools.c`, and the
      `#include <curses.h>` in `tierra.h`.
    - `decode.c` had no frontend branch left to remove.
  - **Method.** `unifdef` 2.12 was given values, not `-U`, because the
    switches are values:
    ```sh
    unifdef -m -DFRONTEND=0 -DSTDIO=0 -DBASIC=1 -DINTERFACE=0 \
        -DBASICC=7 -DBASICB=8 -DBASICW=9 -DBASICD=10 -DBASICM=11 \
        -DBASICA=12 -DBASICV=13 FILES
    ```
    The numbers are those of `configur.h`. With `OPSYS = UNIX = 0`,
    `INTERFACE` is 0 in every build, so every `INTERFACE == BASICx` test
    is false. `OPSYS` and its values were not passed.
    - **`unifdef` needed help with continued lines.** It does not
      evaluate an `#if` that goes on over a `\` line. It also stops on an
      `#else` or `#endif` whose comment runs over several lines. In
      `frontend.c` (24 conditions, 25 comments) and `portable.c` (one of
      each), such lines that name a frontend switch were joined into one
      line first. Every one of them was then removed by `unifdef`, so none
      of the joined lines is left. Directives that name no frontend switch
      were not touched.
    - No mixed condition was left to simplify by hand.
    - **Empty blocks.** The step emptied eight blocks, which were removed:
      two `#ifdef SIGBLOCK` in `frontend.c` (`FEStartup`, `FEPrintf`) and
      six `#ifdef TIERRA` in `CheckCells` in `instruct.c`. The empty
      `#ifdef TIERRA` block in `tierra.h` was already empty before this
      step and stays.
    - The result removes lines only.
  - **Runtime uses stay.** Some kept code tests the switches in C, not in
    `#if`. Folding them would change the preprocessed output, so they stay
    until Phase 3 (C23), with every `#define` of `configur.h` that they
    need:
    - `frontend.c`, `FEMenu`: `(FRONTEND == STDIO)||(!HistoInEffect())`
      and the term `((OPSYS == AMIGADOS) && (FRONTEND == BASIC))`;
    - `ttools.c`: `(FRONTEND==STDIO)?...` with
      `(INTERFACE == BASICB) || (INTERFACE == BASICM) || (INTERFACE ==
      BASICW)`;
    - `tsetup.c`: the same `OPSYS`/`FRONTEND` term as `FEMenu`.

    The two uses in `CheckCells` in `instruct.c` sat inside
    `#if FRONTEND == BASIC` and went with their blocks. `TC_Menu`,
    `KEYHIT()` and `KeyHit()` serve the stdio frontend too and stay.
  - **Build.** `Makefile.in` no longer has the `FRONTEND=stdio` setting or
    the `ifeq ($(FRONTEND),basic)` blocks, including
    `TIELDLIBS+=@TIELDLIBS_BASIC@`. `TIECFLAGS+=-DFRONTEND=0` stays as one
    unconditional line, so the flags of `tierra` do not change. The other
    programs keep the `configur.h` default.
  - **Left in place:**
    - `configur.h`, unchanged. Running `unifdef` on it would drop the
      `#ifndef FRONTEND` and `#ifndef INTERFACE` defaults that the
      programs other than `tierra` use, and it has no basic-only branch;
    - `configure.in` and the tracked `configure`, until Phase 2a (Meson).
      They still check for `termcap` and `curses` and substitute
      `TIELDLIBS_BASIC`, which nothing uses now;
    - `compat/termio.h`. No file in `tierra/` includes `<termio.h>` since
      step 3, and no `Makefile_*.d` names it, but `build-fedora.sh`
      still passes `-I compat` and `README.md` still describes the shim.
  - **Checks.**
    - **Source.** The `tools/cpp-snapshot` output is identical before and
      after, with 48 units in 8 programs.
    - **Gate.** `tools/compare-ref --all` reports `IDENTICAL` for all 17
      cases.
    - **Resume.** `tools/compare-resume --all` gives the recorded V6.02
      results: K1 for `RS-si0`, K2 for `RS-si8`.

- **Step 6, diploid branches (D10).**
  - The last tree with the diploid branches is `dca9de7`. Phase 9
    recovers them from there.
  - **Removed branches.** The `PLOIDY > 1` paths went from 18 of the
    source and header files that the build compiles: `decode.c`,
    `instruct.c`, `rambank.c`, `genio.c`, `thrdana.c`, `genalign.c`,
    `memalloc.c`, `micromon.c`, `bookeep.c`, `arg.c`, `operator.c`,
    `tierra.c`, `tierra.h`, `slicers.c`, `diskbank.c`, `prototyp.h`,
    `soup_in.h` and `tsetup.c`. This removes 101 conditions: 56
    `#if PLOIDY == 1`, 43 `#if PLOIDY > 1` (five written `PLOIDY>1`), and
    one each of `#if PLOIDY > 2` and `#if PLOIDY == 2`.
    - This removes the track model: the array types
      `Instruction[PLOIDY]`, `GenBits[PLOIDY]` and
      `MemGenThrdDat[PLOIDY]` in `tierra.h`, the track registers `ex`,
      `so`, `de` and `wc` of `Cpu`, track indexing in the soup, the
      switch to another track after an error (`tierra.c`), the track
      jumps in `instruct.c` and `decode.c`, and the per-track loops of
      the genebank, allocator and thread-analysis code.
    - In `tierra.h` the haploid typedefs `typedef Inst Instruction;`,
      `typedef I8s GenBits;` and `typedef MemGenThrdDatEl MemGenThrdDat;`
      stay, unchanged.
  - **Method.** `unifdef` 2.12 was given the value, not `-U`, because
    `PLOIDY` is a value (`Makefile.in` passes `-DPLOIDY=1`):
    ```sh
    unifdef -m -DPLOIDY=1 FILES
    ```
    It ran on the 41 files that the build compiles, without `configur.h`,
    `license.h`, the rpcgen outputs and `tieaudsrv.c`. It changed the 18
    files above and no other.
    - No `PLOIDY` condition mixes in another symbol or runs over a `\`
      line, and no `#else` or `#endif` comment that names `PLOIDY` runs
      over several lines, so no line was joined and no condition was
      simplified by hand. No directive that names `PLOIDY` is left.
    - Two `#if PLOIDY > 1` lines carried a trailing comment (`genio.c`,
      "diploid conditions are out of date"; `tierra.c`, "if there is an
      error, switch tracks & repeat instruction"). They went with their
      blocks.
    - **Empty blocks.** The step emptied none. The empty `#if TIERRA`
      block in `genio.c` and `#ifdef TIERRA` block in `tierra.h` were
      already empty before this step and stay.
    - By hand, only a blank line that `unifdef` left at the end of
      `instruct.c` was trimmed. The result removes lines only.
  - **Runtime uses stay until Phase 3.** Some kept code uses `PLOIDY` in
    C, not in `#if`. Folding them would change the preprocessed output, so
    they stay:
    - factors: `bookeep.c` (`RateMovMut = ... * AverageSize * PLOIDY`),
      `instruct.c` and `operator.c` (`Thresh = ... * MovPropThrDiv *
      PLOIDY`), `stralign.c` (two `*PLOIDY` in an index), and `thrdana.c`
      (two `*(PLOIDY)` in size sums);
    - loops over the tracks, which run once: `genalign.c` (1),
      `genio.c` (2), `slicers.c` (2) and `thrdana.c` (8);
    - array sizes: `codthdtstyarr[PLOIDY][NSTRTISTYP]` in `genio.c`, and
      the matching parameter `(*codthdtstyarr)[PLOIDY][NSTRTISTYP]` in
      `prototyp.h` and `thrdana.c`;
    - values: `cp->d.ploidy = (I8s) PLOIDY` and `cp->c.n = PLOIDY` in
      `tsetup.c`, and the version line `PLOIDY=%d` in `frontend.c` (two
      places).

    None of the kept uses calls the random number generator. The two
    `tcrand() % PLOIDY` calls, in `mutate` in `operator.c` and in the
    track switch in `instruct.c`, both sat in `PLOIDY > 1` branches and
    went with them. The haploid branch of `mutate` calls
    `mut_site(soup + i, 0)` and stays as it is.
  - **The guard.** `tierra.h` now stops a build with a `PLOIDY` other
    than 1, right after `#include "portable.h"`:
    ```c
    /* Only the haploid code is left (D10). The diploid branches were
       removed in Phase 1, step 6; the last tree with them is dca9de7. */
    #if PLOIDY != 1
    #error "PLOIDY must be 1: the diploid code was removed (D10)"
    #endif /* PLOIDY != 1 */
    ```
    - Without it, a `PLOIDY=2` build would compile the haploid code with
      the runtime loops and array sizes set to 2, and would be wrong
      without an error. A build without `-DPLOIDY` stops too, because an
      undefined `PLOIDY` reads as 0 in `#if`.
    - Every program that uses `PLOIDY` includes `tierra.h`: `tierra`,
      `arg`, `genalign`, `probe`, `soupupdtrc` and `threadtree`.
      `diffscan` and `reseq` do not include it and do not use `PLOIDY`.
    - The guard was added after `unifdef`, which would have removed it.
      It does not change the snapshot: with `PLOIDY=1` the condition is
      false, and `gcc -E -P` prints nothing for a false group.
    - The guard was checked with an out-of-tree build of the commit,
      `PLOIDY=2 ./build-fedora.sh DIR`. It stops at the `#error` already
      when `make` generates the dependencies (`gcc -M`), in the first unit
      that includes `tierra.h`. That is `tierra.c` or `arg.c`, because
      `make -j` runs the dependency jobs in parallel and their order
      varies. No other error is reported:
      ```
      In file included from arg.c:9:
      tierra.h:20:2: error: #error "PLOIDY must be 1: the diploid code was removed (D10)"
      ```
  - **Build.** The comments on `PLOIDY` in `build-fedora.sh` and above, under
    "Build", now say that only `PLOIDY=1` builds. The code of the script
    is unchanged.
  - **Left in place:**
    - `Makefile.in`, with `PLOIDY=1` and `-DPLOIDY=$(PLOIDY)` in
      `OSFLAGS`, so the flags of every program are unchanged. Phase 2a
      (Meson) decides whether the option goes;
    - the code of the `PLOIDY` option in `build-fedora.sh`
      (`ploidy=${PLOIDY:-1}`, `make ... PLOIDY="$ploidy"`);
    - `si7` and `gb7`, the diploid ancestors, as data (D8, D10);
    - the comments "only works if PLOIDY == 1" in `arg.c` (three), which
      are plain comments, not conditions;
    - `configure.in` and the tracked `configure`, until Phase 2a.
  - **Checks.**
    - **Source.** The `tools/cpp-snapshot` output is identical before and
      after, with 48 units in 8 programs, guard included.
    - **Gate.** `tools/compare-ref --all` reports `IDENTICAL` for all 17
      cases.
    - **Resume.** `tools/compare-resume --all` gives the recorded V6.02
      results: K1 for `RS-si0`, K2 for `RS-si8`.

- **End of Phase 1, build clean-up.**
  - **Removed `compat/termio.h`,** the `<termio.h>` shim. Since step 3 no
    file in `tierra/` includes `<termio.h>`, and no `Makefile_*.d` names
    it. `build-fedora.sh` no longer passes `-I compat`, and `README.md` no
    longer describes the shim.
    - Without the shim, `configure` no longer finds `termio.h` and drops
      `-DHAVE_TERMIO_H=1` from the flags. No source tests
      `HAVE_TERMIO_H`, so the preprocessed output does not change.
  - **`ncurses-devel` is no longer needed.** It is gone from the package
    lists in `build-fedora.sh` and `README.md` (Fedora section).
    - `configure` still checks for `termcap` and `curses`, and defines
      `HAVE_LIBTERMCAP` and `HAVE_LIBCURSES` when it finds them. No source
      tests them, no source includes `<curses.h>`, and no program links
      `TIELDLIBS_BASIC` since step 5.
    - A build with both checks forced to fail
      (`ac_cv_lib_curses_main=no ac_cv_lib_termcap_main=no`) builds every
      program, and its snapshot is identical.
  - **`libXt-devel` and `libXaw-devel` stay.** They are not left over from
    Beagle: `threadtree`, the X11 thread-tree viewer, includes the Xt and
    Xaw headers and links `libXaw`, `libXt`, `libXmu` and `libX11`.
    `build-fedora.sh` and `README.md` now say so.
  - **Left in place:**
    - the Ubuntu instructions at the top of `README.md`, which describe
      the `main` branch and still name `libncurses-dev`;
    - the `termcap`, `curses` and `termio.h` checks in `configure.in` and
      the tracked `configure`, until Phase 2a (Meson);
    - the reference manifests under `ref/H1/`. They record the compiler
      command of the reference capture, `-I<root>/compat` included, and
      stay as recorded.
  - **Checks.**
    - **Source.** The `tools/cpp-snapshot` output is identical before and
      after, with 48 units in 8 programs.
    - **Gate.** `tools/compare-ref --all` reports `IDENTICAL` for all 17
      cases.
    - **Resume.** `tools/compare-resume --all` gives the recorded V6.02
      results: K1 for `RS-si0`, K2 for `RS-si8`.
  - **Found on the way: `tools/cpp-snapshot` does not use the flags of
    every object.**
    - It takes each program's flags from the `gcc -M` line that writes
      `Makefile_<program>.d`. For most sources these are the flags of the
      object as well.
    - `diffscan.c` and `reseq.c` are the exception. Their objects are
      compiled with `-DDIFFSCAN -DANSI` and `-DRESEQ -DANSI`, while their
      `-M` lines have neither. So the Phase 1 snapshots did not show the
      `#ifdef ANSI` side of these two files, and the gate does not run
      either program.
    - The XDR objects (`genebank_xdr.c`, `port_xdr.c`, `tiexdrcom_xdr.c`)
      are compiled once without a program macro, but snapshotted under
      each program's macros. They test no program macro, so this does not
      matter.
    - **Checked afterwards.** `diffscan.c` and `reseq.c`, preprocessed
      with the flags of their objects, are identical at `fcf6e8a` (before
      the first source change of Phase 1) and after this clean-up. So no
      Phase 1 step changed them.
    - Phase 2a needs the object flags anyway, to compare the Meson build
      with this one. The tool is fixed there.

## Build system (Phase 2)

- **2a, Meson.** Meson builds the current sources unchanged, next to
  autoconf. No `.c`, `.h` or `.x` file changed.
  - **Files:** `meson.build` (the project, its flags and the configure
    checks) and `tierra/meson.build` (rpcgen, the XDR library and the
    eight programs). `CC=gcc meson setup build/meson-debug`, then
    `ninja -C build/meson-debug`. The programs are in
    `build/meson-debug/tierra/`.
  - **Decisions** (user, 2026-11-29):
    - **rpcgen runs in the build directory.** `custom_target`s generate
      `genebank.h`, `genebank_xdr.c`, `tiexdrcom.h` and `tiexdrcom_xdr.c`
      from the `.x` files, with `-DHAVE_TDT_FST_LST_OFSTTYP` as
      `RPCGENFLAGS` in `Makefile.in`. Meson never writes into `tierra/`.
      The tracked rpcgen outputs stay for autoconf until 2c (D7).
    - **`-U_FILE_OFFSET_BITS`, temporary.** Meson always adds
      `-D_FILE_OFFSET_BITS=64`, which changes 114 lines of the
      preprocessed `tie_inc.c` (`off_t`, `fpos_t`, `fopen` -> `fopen64`,
      ...). `-U_FILE_OFFSET_BITS` comes after it in every command and
      restores the autoconf preprocessing. Phase 3 removes it as its own
      gated change.
    - **No `PLOIDY` option.** `-DPLOIDY=1` is always passed, because the
      guard in `tierra.h` needs the macro. `Makefile.in` keeps its
      `PLOIDY=1` until 2c. Phase 9 brings its own configuration.
    - **Layout.** `project()` in the root `meson.build`, `subdir('tierra')`
      for the targets. The GUI gets its own subdir (Phase 5). Build
      directories go under `build/`.
  - **Configurations.** Debug is the default: `buildtype=debug`, so
    `-O0 -g`. `-O0` is GCC's default, so the code is that of the autoconf
    `-g` build. Release is `--buildtype=release -Doptimization=2`, so
    `-O2`, not Meson's `-O3`.
  - **Flags that differ from autoconf:**
    - Meson's own: `-I` for the target's private directory, `-Itierra`
      (the build directory) and `-I../../tierra` (the source directory,
      `-I.` in `Makefile.in`), `-fdiagnostics-color=always`,
      `-D_FILE_OFFSET_BITS=64`, `-Winvalid-pch`, `-O0`. `-Wall` comes from
      `warning_level=1`, as in `COMCFLAGS`;
    - **`-ffp-contract=off`**, new in every configuration (plan, Risks).
      At `-O0` it changes nothing (see the checks);
    - **`-U_FILE_OFFSET_BITS`**, see above;
    - **`-I/usr/include/bsd` is gone.** The directory does not exist on
      H1;
    - **Only the configure macros that a source tests.** `cc.has_header()`
      checks `crypt.h`, `dirent.h`, `fcntl.h`, `limits.h`, `stdarg.h`,
      `sys/file.h`, `sys/time.h`, `sys/wait.h` and `unistd.h`, defines
      `HAVE_<NAME>_H=1` for each, and stops the setup if one is missing.
      `TIME_WITH_SYS_TIME=1` is a constant. The `HAVE_LIB*`,
      `HAVE_SGTTY_H`, `HAVE_SYS_IOCTL_H` and `STDC_HEADERS` macros that
      `configure` also defines are tested by no compiled source (counted
      again at `e46c439`), so they are not defined;
    - `-ltirpc` is not on the compile line, as it was through `CC` in
      `build-fedora.sh`. The libtirpc, Xaw, Xt, X11 and Xmu flags come
      from `dependency()`. `xaw7`, `xt` and `xmu` add
      `-I/usr/include/uuid` to `threadtree`;
    - the XDR library has `pic: false`, so it gets no `-fPIC` and keeps
      GCC's default (PIE), as in the autoconf build.
  - **Linking.** The three XDR objects are one static library, `tiexdr`,
    compiled once without a program macro and linked into every program
    except `diffscan` and `reseq`. Every program defines the same symbols
    as its autoconf counterpart. Meson links with `-Wl,--as-needed
    -Wl,--no-undefined`, so the binaries no longer need:
    - `libcrypt` in `tierra` (nothing calls `crypt()` any more);
    - `libXmu` in `threadtree`;
    - `libtirpc` in `diffscan` and `reseq`, which use no XDR.
  - **rpcgen and the header search.**
    - Fedora's rpcgen writes `#include "<input path>.h"` into the `.c`
      file, so it must be given the bare `.x` name. The `custom_target`
      runs it in `tierra/` and writes to an absolute path in the build
      directory, as the rule in `Makefile.in` does. It also removes the
      old output first, because rpcgen refuses to replace a file.
    - The generated files are byte-identical to the tracked ones. **The
      tracked ones are already Fedora rpcgen output:** commit `bef07d7`
      (Phase 1, step 3) replaced the V6.02 files with it. That removed
      the `#ifndef _WIN32` guards, the `#ifdef NET` fields of
      `genebank.h` (rpcgen runs without `-DNET`) and the execute bits,
      and it added rpcgen's header comment and `register int32_t *buf;`
      lines. See the step 3 entry above (recorded afterwards, with the
      `USE_PORT` and `HAVE_TDT_FST_LST_OFSTTYP` changes).
    - `tierra.h` includes `"genebank.h"`, and GCC searches the including
      file's directory first. So all units in `tierra/` read the tracked
      `genebank.h` and `tiexdrcom.h` (26 units, from `ninja -t deps`),
      and only the generated `genebank_xdr.c` and `tiexdrcom_xdr.c` read
      the generated headers next to them.
  - **Checks:**
    - **Source.** `tools/cpp-snapshot --meson build/meson-debug` is
      identical to `tools/cpp-snapshot` of the autoconf build: 33 units,
      `diff -rq` prints nothing.
    - **Objects.** The `.text`, `.data` and `.rodata` sections of all 33
      objects are byte-identical between the two debug builds.
    - **Warnings.** 23, the same warnings at the same lines as the
      autoconf build: `-Wpointer-sign` 8, `-Wsequence-point` 6,
      `-Wformat-overflow=` 4, `-Wpointer-to-int-cast` 2,
      `-Wint-in-bool-context`, `-Wmisleading-indentation` and
      `-Wtautological-compare` 1 each. No new kind.
    - **Gate.** With the Meson debug binaries (`-t
      build/meson-debug/tierra/tierra -a build/meson-debug/tierra/arg`,
      checked with `ps` during the run), `tools/compare-ref --all`
      reports `IDENTICAL` for all 17 cases.
    - **Resume.** `tools/compare-resume --all` with the same binaries
      gives the recorded V6.02 results: K1 for `RS-si0`, K2 for `RS-si8`,
      exit status 1.
    - **Release, for information.** With the `-O2` binaries of
      `build/meson-release`, `tools/compare-ref --all` also reports
      `IDENTICAL` for all 17 cases. That build has 52 warnings, among
      them 6 `-Wmaybe-uninitialized` (see the plan, Phase 2a).
    - **Autoconf.** `./build-fedora.sh` still builds, and the tracked
      rpcgen outputs are unchanged. Its sources and build files are those
      of `fb4803c`, whose binaries passed both gates, so the gates were
      not run again for it.
  - **Left in place:** autoconf (`configure.in`, `configure`,
    `Makefile.in`) and `build-fedora.sh`, as the fallback until 2c; the
    tracked rpcgen outputs in `tierra/`. A `tieaudio` option is still
    missing; Meson needs one before 2c removes autoconf (D3).
- **2b, separate translation units.** In the Meson build, every program
  now compiles `genio.c`, `portable.c`, `thrdana.c` and `queues.c` itself,
  as four separate units, in the place of its `*_inc.c` unity file. No
  `.c` or `.h` file changed.
  - **The unity files.** All six `*_inc.c` files (`tie`, `arg`,
    `genalign`, `threadtree`, `probe`, `soupupdtrc`) are the same:
    `license.h` (comments only) and those four `.c` files. The six
    compilation contexts (`-DTIERRA`, `-DARGTIE`, `-DGENALIGN`,
    `-DTHREADTREE`, `-DPROBE`, `-DSOUPUPDTRC`) stay apart: each program
    has its own four objects, 24 in all, and no shared source is compiled
    once under merged macros. They are program sources, not a static
    library, so that the link keeps every object, as it did with the one
    unity object; the link order is unchanged.
  - **Decision (user, 2026-11-29): the `*_inc.c` files stay for autoconf
    until 2c.** Autoconf keeps every object in `tierra/` under the name of
    its source, so it cannot build `genio.o` once per context; that is
    why the unity files exist. `Makefile.in` therefore still builds them,
    unchanged, and Meson no longer uses them.
  - **Nothing to fix.** The plan expected name clashes and order
    dependencies that the unity builds hid. There are none. Each of the
    four files, compiled alone with the flags of each context (24
    compiles):
    - compiles with no error, no implicit declaration and no new warning;
    - gives, together with the other three, the same global, static and
      undefined symbols as the unity object, and no global is defined
      twice;
    - preprocesses its own lines, and the seven local headers, to the same
      text as inside the unity unit (`gcc -E`, per file in the line
      markers). The only includes after the first lines
      (`tieaudsrv.h`, `<sys/utsname.h>`) depend on `TIEAUDIO` and `POSIX`,
      which no build defines;
    - gives the same `tools/func-hash` output as the unity object (717
      functions over the six contexts).
  - **Checks**, with the Meson debug build against the autoconf build:
    - **Code.** `tools/func-hash` of each program's objects is identical
      for all eight programs (1318 functions).
    - **Source.** `tools/cpp-snapshot --meson` now gives 51 units: the 27
      units outside the unity files are identical, and each `*_inc.c`
      unit is replaced by its four parts.
    - **Warnings.** 23, the same as before.
    - **Gate.** With the Meson debug binaries, `tools/compare-ref --all`
      reports `IDENTICAL` for all 17 cases, R3 (`arg`) included.
    - **Resume.** `tools/compare-resume --all` gives the recorded V6.02
      results: K1 for `RS-si0`, K2 for `RS-si8`, exit status 1.
    - **Autoconf** is unchanged: no file that it builds changed.
- **2c, local XDR codec** (D7). `tierra/xdr_codec.c` and
  `tierra/xdr_codec.h` replace libtirpc and rpcgen. The `.gen` format and
  the thread analysis files are byte-compatible.
  - **Removed:** `genebank.x` and `tiexdrcom.x`, their rpcgen outputs
    (`genebank.h`, `tiexdrcom.h`, `genebank_xdr.c`, `tiexdrcom_xdr.c`),
    and `port_xdr.c` and `port_xdr.h`. The format is now documented in
    `xdr_codec.h`. `tools/xdr-check` takes the old implementation from Git
    (`6204613`) as its reference.
  - **The callers are unchanged.** The codec provides what the `txdr_*`
    wrappers in `portable.c` used, with the same names: the `XDR` type,
    `XDR_ENCODE` and `XDR_DECODE`, `xdrmem_create`, `xdr_getpos`,
    `xdr_destroy`, the item functions of `port_xdr.c` and the structure
    functions of rpcgen. The structures are rpcgen's, field for field, so
    their memory layout is unchanged.
    - `XDR` keeps the field layout of libtirpc's `XDR`. Every caller keeps
      one on its stack, so with another size every caller's frame, and its
      code, would have changed.
    - The declarations are full prototypes, as rpcgen gave them. (The
      first version of this entry said that `P_()` would have made them
      unprototyped. That was wrong: `portable.h` defines `ANSI` for every
      GCC, so `P_()` gives prototypes; see Phase 3, step 1b.)
    - Only memory streams and only `XDR_ENCODE` and `XDR_DECODE` exist;
      nothing else was used. The behaviour at the end of a buffer is
      libtirpc's: a call that does not fit returns `FALSE`, and the items
      before it are already done.
  - **Source changes:**
    - `tierra.h` includes `xdr_codec.h` instead of `<rpc/xdr.h>`,
      `tiexdrcom.h` and `genebank.h`. `prototyp.h` no longer includes
      `port_xdr.h`.
    - `txdr_free` (`portable.c`, `prototyp.h`) is gone. Nothing called it,
      and it needed `xdr_free` and `xdrproc_t`.
    - `xdr_I16s`, `xdr_I16u` and `xdr_N16u` are gone. Only the `USE_PORT`
      field `taev_port` used them, and it went in Phase 1, step 3.
  - **Build:** Meson compiles `xdr_codec.c` once, as the static library
    `xdrcodec`, without rpcgen and libtirpc. `Makefile.in` builds it
    instead of the three XDR objects and no longer has the rpcgen rules,
    so autoconf still builds in this commit (it goes in the next).
  - **Checks:**
    - **Code.** `tools/func-hash` of the 2c Meson build against the 2b
      Meson build (`6204613`), for all eight programs: every function is
      identical except the codec's own and `txdr_destroy` and
      `txdr_getpos`. Those two call functions now; in libtirpc,
      `xdr_destroy` and `xdr_getpos` are macros that call through the
      stream's operations table. So no declaration was lost with the rpc
      headers (`gethostbyname`, for one, came only through them; its
      wrapper is not compiled).
    - **Data.** `.data`, `.rodata` and `.bss` of all 48 objects outside
      the codec are byte-identical.
    - **Warnings.** 23, the same as before. The autoconf build with the
      codec also has 23.
    - **Codec.** `tools/xdr-check`: the vectors are identical (76429
      lines), and all 1225 archives (1224 from local runs, of Phase 0
      and the reference, and the synthetic one) round-trip byte for byte,
      with the same output in both builds. An earlier pass over all 1471
      archives, the gate runs included, gave the same.
    - **Archives.** `tools/arg-compare` of the 2b `arg` and the 2c `arg`:
      the 32 archives that `arg c` writes from all gene banks (one per
      genome size) are byte-identical, and the nine read modes give the
      same output and files on them and on the 1224 run archives.
    - **Gate.** With the Meson debug binaries, `tools/compare-ref --all`
      reports `IDENTICAL` for all 17 cases. The simulator writes its
      genebanks with the codec there, and R3 assembles and disassembles
      with it.
    - **Resume.** `tools/compare-resume --all` gives the recorded V6.02
      results: K1 for `RS-si0`, K2 for `RS-si8`, exit status 1.
  - **Found on the way: thread analysis crashes in V6.02.** With
    `ThreadAnalysis = 1` (case R0-a, 4 million instructions), the
    simulator stops with a segmentation fault in `AllocThrdAnaEvent`
    (`thrdana.c`), with the 2b binary and with the 2c binary. The output
    up to the crash is identical, but the 2c binary crashes later: the
    point depends on the memory layout (the 2b binary also loads
    libtirpc), which suggests memory corruption. So no run writes thread
    analysis data into a genebank, and `tools/xdr-check` covers that part
    of the format with a synthetic archive. This is for Phase 3 (G4,
    sanitizers); nothing here changes it.
- **2c, autoconf removed.** After the codec, the next commit removes the
  autoconf build, which no longer had anything to fall back on.
  - **Removed:** `tierra/configure`, `configure.in`, `Makefile.in`,
    `config.guess`, `config.sub` and `install-sh`; `build-fedora.sh`; and
    the six unity files `tie_inc.c`, `arg_inc.c`, `genalign_inc.c`,
    `threadtree_inc.c`, `probe_inc.c` and `soupupdtrc_inc.c`, which only
    autoconf compiled since 2b. `.gitignore` covers only `build/` and the
    quick-start gene bank files.
  - **`-Dtieaudio=true`** (`meson_options.txt`) replaces `TIEAUDIO=yes` of
    `Makefile.in` (D3): `-DTIEAUDIO` for every unit, and the two audio
    clients `tieaudcl` (`-DTIEAUDCL`) and `tie2pd` (`-DTIE2PD`), each one
    file, linked with `-lm` and without the XDR codec. The default stays
    off.
    - **Check.** `tools/func-hash` of a `-Dtieaudio=true` build against an
      autoconf build of the codec commit with `TIEAUDIO=yes`: all ten
      programs are identical (`tierra` with the audio server has 583
      functions).
  - **Tools.**
    - `tools/compare-ref`, `compare-resume`, `ref-run`, `ref-setup` and
      `ref-hash` now default to `build/meson-debug/tierra/tierra` and
      `arg`.
    - `tools/ref-capture` builds the committed tree with Meson (debug) into
      `build/ref-<commit>`, from sources in `build/ref-<commit>-src`. New
      manifests record `build = meson`, the compile command of `tierra.c`
      as `cc`, and `buildtype` instead of `debug`. The manifests under
      `ref/H1/` stay as recorded.
    - `tools/cpp-snapshot` reads only Meson build directories; `--meson`
      is still accepted.
  - **README:** the Fedora section describes the Meson build. It no longer
    needs `make`, `libtirpc-devel` or `rpcgen`.
  - **Checks.** No compiled source changed: `tools/func-hash` of the build
    of this commit is identical to that of the codec commit for all eight
    programs, so the gates of the codec commit hold. `tools/compare-ref
    R3 R0-a` with the new defaults reports `IDENTICAL`.

## C23 conversion (Phase 3)

Every step keeps evolution unchanged: `tools/compare-ref --all` reports
`IDENTICAL` for all reference cases, and `tools/compare-resume --all`
gives the recorded V6.02 results until the checkpoint step.

- **Step 1a, K&R definitions to prototypes.** All 664 old-style function
  definitions in the compiled sources (GCC's `-Wold-style-definition`
  count over every build context, `-Dtieaudio=true` included) are now
  prototype definitions. No declaration and no function body changed.
  - **Method.** A script took the location of every warning, read the
    identifier list and the parameter declarations up to the body, and
    wrote the parameters in the order of the identifier list, each with
    its own declaration (`int` where none was given, `(void)` for an empty
    list). A comment after a declaration stays after that parameter; a
    comment after the header stays on the header line.
  - **By hand:** `FEVidInit` (`frontend.c`) and `TieSignal` (`portable.c`)
    had `#if` branches for other platforms between header and body; the
    Linux branch is kept. The function-pointer parameters of `stralign`
    and its helpers (`stralign.c`) are wrapped to fit 80 columns.
  - **Checks.**
    - **Code.** `tools/func-hash` of every program is identical to the
      build before (1448 functions in the eight programs).
    - **Data.** `.data`, `.rodata` and `.bss` of all 49 objects are
      identical.
    - **Warnings.** 23, the same. `-Wold-style-definition` reports none.
- **Step 1b, `P_()` removed.** The 706 declarations written as
  `name P_((parameters))` are now plain prototypes, `name (parameters)`,
  and the four definitions of `P_` are gone (`portable.h`, `stralign.h`,
  `diffscan.c`, `reseq.c`).
  - **They were prototypes already.** `P_(A)` was `A` when `ANSI` was
    defined, and `()` otherwise. `portable.h` defines `ANSI` for every
    GCC (`__GNUC__`, which Clang defines too), and only `tieaudsrv.c`,
    which compiles to nothing without `TIEAUDIO`, did not include it. So
    in every unit the declarations were prototypes. This is a textual
    change.
  - **`#define const` is gone too.** `portable.h` defined `const` away in
    the same non-`ANSI` branch, so it never applied either.
  - **Checks.** `tools/func-hash` of all eight programs and the data
    sections of all 49 objects are identical to the build before. 23
    warnings, the same. With `-Dtieaudio=true`, `-Wmissing-prototypes`,
    `-Wstrict-prototypes`, `-Wold-style-definition` and
    `-Wold-style-declaration` report nothing.
- **Step 2, `-std=c23`.** `meson.build` sets `c_std=c23` instead of
  `gnu89`. No source changed.
  - **`-D_DEFAULT_SOURCE`.** In an ISO mode GCC defines `__STRICT_ANSI__`,
    and glibc then hides its POSIX and BSD declarations (`u_int`,
    `caddr_t`, `fileno`, `sigaction`, the socket calls, ...), which gnu89
    gave by default. `_DEFAULT_SOURCE` asks for exactly that default set,
    so the declarations are those of the gnu89 build. A narrower set
    (`_POSIX_C_SOURCE`) is possible later.
  - **The step 1 warnings stay on:** `-Wold-style-definition`,
    `-Wold-style-declaration` and `-Wmissing-prototypes`, next to the
    `-Wstrict-prototypes` that V6.02 already had.
  - **No keyword clash.** No identifier in the sources is one of the new
    C23 keywords (`bool`, `true`, `false`, `nullptr`, `typeof`,
    `static_assert`, ...).
  - **The one difference in the code: `sscanf` is `__isoc23_sscanf`.**
    glibc maps `sscanf` to it in C23 mode. It differs from
    `__isoc99_sscanf` only in binary input: the `%b` conversion and the
    `0b` prefix for `%i`. No format string in the sources has `%i` or
    `%b`, so every call reads the same as before.
  - **Checks.**
    - **Code.** `tools/func-hash` of all eight programs is identical to
      the gnu89 build once `__isoc23_sscanf` is counted as
      `__isoc99_sscanf`. Without that, 15 functions of `tierra` (and
      `GetAMap` and `ReadGenDef` in every analysis tool) differ, all in
      their calls to `sscanf`.
    - **Data.** The data sections of all 49 objects are identical.
    - **Warnings.** 23, the same.
    - **Gate.** `tools/compare-ref --all`: `IDENTICAL` for all 17 cases.
      `tools/compare-resume --all`: K1 and K2, as recorded. Step 1a had
      its own G1 run, also 17 `IDENTICAL`; step 1b changed no code.
    - An existing build directory keeps its `c_std`; `build/meson-debug`
      needs `meson setup --wipe` once.
- **Step 3, `<stdint.h>` types.** V6.02's own integer types are gone:
  `I8s`, `I8u`, `I16s`, `I16u`, `I32s`, `I32u`, `N16u` and `N32u` are now
  `int8_t`, `uint8_t`, `int16_t`, `uint16_t`, `int32_t` and `uint32_t`
  everywhere (3172 replacements in `tierra/` and `tools/xdr-check.c`,
  word for word, so `xdr_I32s` and the other codec names stay).
  `portable.h` includes `<stdint.h>` instead of the typedefs. On glibc
  the new types are the same C types (`int8_t` is `signed char`, ...).
  - `N16u` and `N32u` marked values in network byte order. They are
    `uint16_t` and `uint32_t` now; `xdrwrd` and the comments in
    `xdr_codec.h` still say where the bytes are in network order.
  - **`static_assert` pins the layouts** that the formats depend on:
    `sizeof(Instruction) == 1` and `sizeof(xdrwrd) == 4` (the genebank),
    `sizeof(TCell) == 528` and `sizeof(MemFr) == 16` (`core_out`, and
    the sizes that the startup output reports).
  - `tools/xdr-check` compiles the reference tree with `-std=gnu89` and
    this tree with `-std=c23 -D_DEFAULT_SOURCE`; its test program
    includes `<stdint.h>`.
  - **Checks.** `tools/func-hash` of all eight programs and the data
    sections of all 49 objects are identical to step 2; 23 warnings.
    `tools/xdr-check` passes.
    - **Gate.** `tools/compare-ref --all`: `IDENTICAL` for all 17 cases.
- **Step 5, undefined behaviour.** The semantics of `docs/semantics.md`
  are now written out in the code (its "Implementation" section lists the
  details). This changes code in `decode.c`, `instruct.c` and `tierra.h`,
  and not the behaviour.
  - **Unsequenced modifications.** The six `-Wsequence-point` sites
    (`push`, `stup`, `ReadPGbfVal`, `WritePGbfVal` twice, `togbf`) are
    ordered statements with the reference results. `togbf` stays a no-op
    for B = 0, 1, 2, with a comment.
  - **Register arithmetic wraps modulo 2^32.** `tadd32`, `tmul32`,
    `tneg32` and `tshl32` in `tierra.h` compute in `uint32_t`;
    `static_assert` checks that the conversion back is modulo 2^32.
    `add`, `mul`, `shl`, the division-by-zero result of `idiv`, every
    register value plus `flaw()` (170 sites), the address sums of `pmovid`
    and `pmovii`, and the negation in `ad()` and `mo()` use them.
  - **`tests/test_admo.c`** (new, `meson test`): `ad`, `mo` and the four
    helpers, with `ad(INT32_MIN) == 23648` for a 60,000-slot soup.
  - **Checks.**
    - **Code.** Only `tierra` changes: 73 functions, the helpers
      included. The analysis tools and `arg` are identical
      (`tools/func-hash`).
    - **Warnings.** The six `-Wsequence-point` warnings are gone: 17
      left.
    - **Gate.** `tools/compare-ref --all`: `IDENTICAL` for all 17 cases.
    - **UBSan.** A build with `-fsanitize=undefined
      -fno-sanitize=alignment -fno-sanitize-recover=undefined` runs R0-a
      and R1 `si1`, `si2` and `si3` (the cases that reach the sites of
      `docs/semantics.md`) through `tools/compare-ref`: `IDENTICAL` in all
      four, so no report and no change. `test_admo` passes in that build
      too.
- **Step 6a, error paths found in Phase 0.** They change behaviour only
  after an error, and no reference case takes them.
  - **`porterrmsg` printed stack contents** (`portable.c`). In the
    simulator it copied a message into its buffer only when none was
    given, so `FEError` printed an uninitialized stack buffer and the
    real message was lost. It now copies the message (`snprintf`). The
    `si1` failure of a build without `SHADOW` now prints `Tierra GetAMap()
    flags argument 'H' not recognized` (exit 147, as before).
  - **A fatal error in a tool exited with status 0.** In `arg` and the
    analysis tools, `porterrmsg` exited with `errno`, which is 0 after
    most errors. It now exits with 1 when `errno` is 0.
  - **A genome with more tracks than the build (the `si7` case).**
    `GetAscGen` (`genio.c`) read every track into one genome, so `arg`
    turned the diploid ancestor `0085aaa` of `gb7` into a haploid genome
    of size 170; the simulator then found no genome of size 85 and
    crashed. `GetAscGen` now counts the `track` lines and stops with
    `GetAscGen(): 0085aaa.tie has 2 tracks, but this build has PLOIDY =
    1` (new error 615).
  - **The crash itself** was in `WriteSoup` (`tsetup.c`): the error exit
    at startup saved the soup and called `ftell` on `oufr` and `tfp_log`,
    which were not open yet. Both are now checked first. Given the old
    size-170 archive, the simulator now stops with "injection failure"
    and exit status 136 instead of a segmentation fault.
  - **Checks.** Both `si7` situations and the `si1` path were run by hand.
    `tools/compare-ref --all`: `IDENTICAL` for all 17 cases.
- **Step 6b, the C23 checkpoint (D11, D13).** `core_out` has a new,
  portable format, written and read by the new `tierra/checkpoint.c`.
  This fixes the checkpoint defects K1 and K2 of V6.02: a resumed run is
  now identical to an uninterrupted one.
  - **Format.** Every field is written on its own, little-endian, without
    struct padding. Pointers become offsets into the soup or indices into
    the arrays they point into, and the buffers they point to (CPUs, sync
    groups, signal, IO and put/get buffers) follow with their contents.
    The header (`TIERRACK`, version 1, 48 bytes) records the build sizes
    that the rest depends on (`SoupSize`, cell arrays, `MaxFreeBlocks`,
    registers, stack, `PLOIDY`), which are checked on reading. The comment
    at the top of `checkpoint.c` lists the sections.
  - **K1: `lo` is always saved,** not only with `DiskOut = 1`.
  - **K2: the genotype statistics in full precision.** The `.gen` index
    keeps `MaxPropPop` and `MaxPropInst` as `short` x 10000 (D7 keeps that
    format). The checkpoint also holds them as doubles, for every
    genotype in the RAM bank, and `ReadGeneBank` gives them back to the
    genotypes it loads (`CheckpointStats`).
  - **The decode state `is`:** its scalar fields are saved. Its pointers
    refer to the last executed instruction and are set again by the next
    decode; V6.02 saved them as stale addresses, here they are null.
  - **A V6.02 `core_out` is refused** with "not a C23 checkpoint" (D11).
    `soup_out` and the genebank files keep their formats.
  - `SavDynMem` and `ReadDynMem` (`tsetup.c`) now only call
    `CheckpointWrite` and `CheckpointRead`. `tools/ref-hash` finds the soup
    and the RNG state in both formats: the bytes it hashes are the same,
    so the recorded reference stays valid.
  - **Checks.**
    - **Resume.** `tools/compare-resume --all`: `IDENTICAL` for `RS-si0`
      and `RS-si8`, where V6.02 gave K1 and K2. GR passes from here on.
    - **Gate.** `tools/compare-ref --all`: `IDENTICAL` for all 17 cases,
      with the final build of this step (and before the two fixes below).
    - The uninterrupted run of `RS-si8` (`SavRenewMem = 1`) also reloads
      its own checkpoint at the save point, and R0-long writes one at
      100 M.
    - **Refusal.** Resuming `RS-si0` with a V6.02 `core_out` stops with
      `Tierra checkpoint gb/core_out: not a C23 checkpoint (a V6.02
      core_out cannot be resumed, D11)`, exit status 121, and leaves the
      file unchanged.
  - **Two exit-path fixes found with that test:**
    - The refusal led, through `TierraExit` and `FreeGB`, to a second
      error that saves the soup. That save would have overwritten the
      refused `core_out` with an empty state. `CheckpointWrite` now writes
      nothing while no state is loaded.
    - **`FEExit` was not re-entrant** (`frontend.c`). An error during the
      exit itself called it again, and it closed `sgfile` a second time
      (a double free in glibc, so `abort`). It now exits at once with the
      status of the first error.
- **`-U_FILE_OFFSET_BITS` removed** (decided in Phase 2a as a temporary
  flag, to go in Phase 3 as its own gated change). Meson's
  `-D_FILE_OFFSET_BITS=64` now applies: `off_t` and `fpos_t` are 64 bits,
  and `fopen`, `stat` and `fcntl` are their `*64` variants. On x86-64
  the structures are the same; only files over 2 GiB behave differently.
  - **Checks.** `tools/func-hash`: only the calls in `tfopen`, `tstat`,
    `tfcntl`, the checkpoint and the tools' `main` functions change.
    `tools/compare-ref --all`: `IDENTICAL` for all 17 cases.
    `tools/compare-resume --all`: `IDENTICAL` for both.
- **Steps 4 and 8a, no warnings on GCC and Clang.** Eight configurations
  build with `-Dwerror=true` and no warning: GCC 16 and Clang 22, debug and
  release (`-O2`), each with and without `-Dtieaudio=true`. `werror` stays
  off by default, so that a newer compiler does not break a build.
  - **`-Wno-unused` is gone** (step 4). Variables that were only assigned
    are removed, keeping every call with side effects (`(void)tlrand()`
    in `GetSoup` still draws its number). Names that are used only under
    some macros (`threadtree.c`, two static functions in `genio.c`,
    `tmevaldifms`) or whose assignments are the only statement of an `if`
    are marked `[[maybe_unused]]`.
  - `-Wold-style-declaration` is passed only where the compiler has it
    (GCC).
  - **Two V6.02 oddities, kept as they behave:**
    - `Broad2Get` (`instruct.c`) looped over the slicer queue with
      `while (tce != tce)`, always false, so the "broadcast" reaches only
      the current cell. It is now a single `Write2Get(ce, value)` with a
      comment; a real broadcast would be a recorded decision.
    - `ttools.c` computed a size as `cpb * (tmd == 'm') ? mm.s : md.s`,
      which groups as `(cpb * (tmd == 'm')) ? ...`. It is written as the
      equivalent `(cpb != 0 && tmd == 'm') ? ...`, with a comment. Only the
      soup display uses it.
  - **Real defects fixed on the way** (none on a path that a reference
    case takes):
    - `tieaudcl.c` read `fptr` uninitialized when the connection failed
      early, and then left the socket open.
    - `probe.c` copied an input line with `strlen(data) - 1`, which
      underflows on an empty line, into a fixed buffer. It now copies up
      to the newline, bounded. Its file-name and command buffers are
      written with `snprintf`, and a name that does not fit stops the
      tool (`probe_fit`).
    - `tgethostname` (`portable.c`) copied `$HOSTNAME` with an unbounded
      `strcpy`; it is `snprintf` with the given length now.
  - **The rest changes no behaviour:** `int8_t *` and `char *` casts where
    `Fbuf` is passed as text, `socklen_t` for `taccept`, `fputs` for the
    usage text of `arg`, `0` instead of `(int)NULL` in `diffscan.c`, the
    three-letter label copies of `genio.c` as `copy_label3` (written-out
    `strncpy`), `memcpy` for a copy of known length in `micromon.c`, and
    initial values for variables that GCC or Clang could not see set
    (`mtis`, `read_head`).
  - **Checks.** `tools/func-hash` shows changes only in the functions
    named above. `tools/compare-ref --all`: `IDENTICAL` for all 17
    cases. `tools/compare-resume --all`: `IDENTICAL` for both.
- **Step 8b, sanitizers (G4).** ASan and UBSan run with Clang (GCC's
  `libasan` is not installed on H1; Clang's compiler-rt is).
  - **Found: off-by-one `%Ns` widths** (`tsetup.c`). `GetAVar` read
    `GenebankPath`, `IMapFile` and `PhotonWord` with `%Ns` where N was the
    size of the buffer, so a value of N characters wrote its NUL one byte
    past the end. `GetSoup` read the inoculation lines with `%30[^\n]`
    into 30-byte slots. The widths are now N - 1 and 29. The values in the
    soup files are short, so nothing read changes.
  - **Found: template probes outside the soup** (`ctemplate`,
    `instruct.c`). The search could start a few slots before or after the
    soup, and its first NOP probes read the heap there. In every reference
    case those bytes were 0 (an instrumented build logged all 1265 such
    starts, in R1 `si1` and `si3`). By decision D14 (2026-11-30) a probe
    outside the soup now reads instruction 0 (`tsoup_probe`), which
    reproduces V6.02 without the heap. `docs/semantics.md`, section 3,
    has the details and the intended fix, which waits for the D14 batch.
  - **D14 (new in the plan):** behaviour of V6.02 that is accidental stays
    as it behaves in Phase 3, written out; the intended behaviour comes in
    one batch with one regeneration of the reference. So far: `togbf`,
    `Broad2Get`, the probes above.
  - **Checks.**
    - **G4.** A Clang build with `-fsanitize=address,undefined
      -fno-sanitize-recover=all` runs R0-a, R1 `si1`, `si2`, `si3` and R3
      through `tools/compare-ref`: `IDENTICAL` in all five, so no report,
      and the same behaviour as the GCC reference. A recovery-mode run
      before the fix found exactly the four probe sites, and nothing else.
    - `tools/compare-ref --all`: `IDENTICAL` for all 17 cases.
      `tools/compare-resume --all`: `IDENTICAL` for both.
- **Step 7, libc hygiene.** Every write of formatted text or a copied string
  is bounded now, and the formats are checked by the compiler.
  - **`tsnprintf(buf, size, fmt, ...)`** (`portable.c`) replaces
    `tsprintf`, which is gone. It has `[[gnu::format(printf, 3, 4)]]`, so
    GCC and Clang check every format against its arguments. **`tstrcpy(dst,
    src, size)`** replaces `strcpy`. All 515 `tsprintf`, 23 `sprintf`, 141
    `strcpy` and the one `strcat` are converted; what does not fit is cut
    off, where V6.02 wrote past the buffer.
  - **The sizes cannot be wrong silently.** A script converted the calls
    whose destination is an array, with `TARRAYSIZE(a)` (`portable.h`),
    which is `sizeof(a)` and does not compile when `a` is a pointer. That
    caught 13 destinations that are pointers; each got its real size: the
    allocation just before (gene names and comments, `arg`'s file names,
    a display line), the size of the callers' arrays as a named constant
    (`HOSTBUFSIZ`, `VSH1SIZ`-`VSH3SIZ` in `micromon.c`, `GENNAMSIZ` in
    `tierra.c`), the fixed 48-character pattern of `WritEcoB`, or a new
    size parameter (`GetSmpFilNam`, `CtrBufStr`).
  - **`-Wformat` found** `time_t` and `sizeof` values printed with `%d`.
    They are cast to `int`, which prints what V6.02 printed (the low 32
    bits).
- **Step 8c, uninitialized reads (MSan).** MemorySanitizer (Clang) found
  that `add_gen` (`genio.c`) grew the index of an archive with the encoded
  entry size (`pec_indx_t`, 136 bytes) instead of `sizeof(indx_t)` (112
  bytes). `threcalloc` zeroed only from 136 x `n_alloc` on, so part of the
  new entries stayed uninitialized, and they were written into the unused
  slots of the `.gen` index. The genotypes are not affected (the unused
  slots are not read). The index now grows by `sizeof(indx_t)`, and the
  unused slots are zeros.
  - Only the raw bytes of `.gen` files with grown indexes change, in their
    unused slots. G1 hashes the genotypes, not the raw files.
  - **Pointers compared in their low 32 bits.** The MSan build then ran
    differently: `VerifyGB` found genebank counts that did not match, at
    startup. The cause was `TNULL` (`tierra.h`), which tests whether a
    genebank slot holds a null pointer or one of the small markers 1-4,
    and compared only the low 32 bits of the pointer: a real pointer whose
    low 32 bits are 0-4 counted as null. glibc never hands out such
    addresses on H1; the MSan allocator does. `TNULL` and four comparisons
    of the same kind in `rambank.c` and `micromon.c` now compare the whole
    pointer (`uintptr_t`).
- **Checks for steps 7 and 8c**, run one after the other:
  - `tools/compare-ref --all`: `IDENTICAL` for all 17 cases;
    `tools/compare-resume --all`: `IDENTICAL` for both.
  - **G4.** The ASan+UBSan build: `IDENTICAL` for R0-a, R1 `si1`-`si3` and
    R3.
  - **MSan** (Clang, `-fsanitize=memory`, origins tracked): no report in
    R0-a and R1 `si1`-`si3`, and `IDENTICAL` through `tools/compare-ref`
    for those and R3.
  - **Clang.** A plain Clang 22 debug build gives `IDENTICAL` for all 17
    cases too, so the reference does not depend on GCC (evaluation order,
    for one).
  - All eight warning configurations still build with `-Dwerror=true`.
  - **`-fanalyzer` (advisory, GCC 16):** 8 findings, none on a reference
    path that the sanitizers flagged. Probably false: a null `nc` in
    `divide` (`GetFreeCell` does not return null), a null `tp` in
    `trecalloc` (`tcalloc` stops on failure), uninitialized `victim->l` in
    `deletenode` (`memtree.c`). Possibly real, left for later:
    `coldevidxend` in the thread analysis (`thrdana.c:3152`, set by the
    callee only on some paths) and two small leaks in `genalign`.
- **Step 4, C23 vocabulary, the rest.** The plan asks for it "where it
  removes a real ambiguity". Applied:
  - `[[nodiscard]]` on the four allocators (`tcalloc`, `thcalloc`,
    `trecalloc`, `threcalloc`); no call discards their result.
  - `-Wvla` in the project flags. No VLA exists, and none can come back.
  - Already in earlier steps: `[[maybe_unused]]` instead of `-Wno-unused`,
    `static_assert`, `typeof` (`TARRAYSIZE`), and `bool`, `nullptr` and
    `[[noreturn]]` in the new code (`checkpoint.c`).
  - **Not applied, on purpose:**
    - `bool` and enums with a fixed type for the existing flags, opcodes
      and modes. They are fields of structures whose layout is pinned
      (`static_assert`) and written field by field by the checkpoint; the
      opcode numbers come from the opcode maps at run time, so an enum
      would not describe them. No call site is ambiguous today.
    - `nullptr` for `(char)NULL`: that misuse no longer exists (Phase 1
      removed the last cases).
    - `[[nodiscard]]` on the I/O wrappers (`tfread`, `tfwrite`, ...):
      V6.02 ignores their results in many places; checking them is error
      handling, not vocabulary, and is left for a later change.
    - `constexpr` for the `#define` constants: none of them is ambiguous.
  - **Checks.** `tools/func-hash`: every program identical to the build
    before. All warning configurations build with `-Dwerror=true`.

- **Thread analysis and gene definition files no longer crash** (found
  during Phase 3b). V6.02 crashed with `ThreadAnalysis = 1`
  (`AllocThrdAnaEvent`, recorded in Phase 2c) and as soon as a genebank
  held a gene definition file (`<size>.gdf`, in `AddGenDef`). No reference
  case uses either.
  - **Cause:** eleven sites wrote `array[AddDynArrEl(&array, ...)]`, in
    `AddGenDef` (`genio.c`) and ten places in `thrdana.c`. `AddDynArrEl`
    allocates or grows the array and returns the index, but C leaves open
    whether the array pointer is read before or after the call. Read
    before, it is null or already freed. UBSan: "member access within
    null pointer of type 'GenDef'" (`genio.c`). The point of the crash
    depended on the build, as recorded in Phase 2c.
  - **Fix:** each site takes the index into a local variable first and
    indexes the array after.
  - **Checks:** the baseline release build (`5033f83`) and the V6.02
    Meson build crash on both cases; with the fix, R1-si1 with a gene
    definition file and R1-si1 with `ThreadAnalysis = 1` run 3 million
    instructions under ASan+UBSan without a report, and thread analysis
    writes its data. `tools/compare-ref --all` `IDENTICAL` for all 17,
    `tools/compare-resume --all` `IDENTICAL` for both, zero warnings
    with GCC and Clang.

## Performance (Phase 3b)

Every step keeps evolution unchanged (G1), and records its measurement:
`tools/bench -n 5 R0-long`, each step built from its own commit as a
release build (`-O2`, `-Dtieaudio=false`, GCC) on H1, median of five runs.
`cyc` is user-space CPU cycles per Tierra instruction, `cpu` million
instructions per second of CPU time.

| Step | Commit | cyc | cpu | Speed-up |
|---|---|---:|---:|---:|
| Baseline | `5033f83` | 3003 | 0.927 | 1.0 |
| 1. Last-host cache | `9ba9a2a` | 1147 | 2.108 | 2.3 |
| 2. Owner map | `b21ccec` | 654 | 3.123 | 3.4 |
| 4. Mnemonics as numbers | `f5553a6` | 509 | 3.652 | 3.9 |
| 5. `ctemplate` without division | `3b4376f` | 433 | 4.012 | 4.3 |
| 6a. No division in the interpreter loop | `eb72e5f` | 377 | 4.409 | 4.8 |
| 6b. No signal masking without the audio server | `1adeed4` | 347 | 8.642 | 9.3 |
| 3. Thread analysis calls only when it is on | `5914f91` | 301 | 10.251 | 11.1 |
| 5c. `ctemplate` on local copies | see below | 289 | 10.768 | 11.6 |

The cycle counts of five runs of the same build lie within about 2 %; the
1 s clock lines vary up to 15 % on H1 and no longer separate steps of a
few percent.

**Measurement correction.** The first numbers recorded here for the
baseline and steps 1, 2 and 4 (0.534, 0.772, 0.876 and 0.925 MIPS) came
from a release build directory that had been set up with
`-Dtieaudio=true`. That build checks the clock after every instruction
(`tietime`, with two `sigprocmask` calls around `time`, `SIGBLOCK`) and
runs several times slower, which hid most of each step's gain. The table
replaces them. The profiles were always taken with a build without the
audio server and stand as recorded. The per-instruction clock check of
`-Dtieaudio=true` is left for Phase 8.

- **Baseline** (after Phase 3, commit `5033f83`). `perf record --call-graph fp`:
  `FindHost` 77 %, `ctemplate` 6 %, `strcmp` 5 %, `FetchDecode` 2 %,
  `TimeSlice` 2 %, as in the Phase 0 profile.
- **Step 1, a last-host cache** (`bookeep.c`). `WhoIs` asks `FindHost` for
  the owner of an address outside the current cell, and `FindHost` walks
  the slicer queue. Cell memory never overlaps, so the owner is unique,
  and the last answer stays right until ownership changes.
  - `HostMapChanged` starts a new generation at every such change:
    `MemAlloc`, `MemDealloc`, entering and leaving the slicer queue, the
    daughter memory of `mal`, inoculation, the three `divide` paths and
    their cleanup, `InitCell`, `CheckCells`, `FreeDynMem` and loading a
    checkpoint. A cached answer is used only in its own generation and
    only while the address is still in that cell's memory.
  - **`-Dhostcheck=true`** compares every cached answer with the full scan
    and stops on a difference.
  - **Checks.** With `-Dhostcheck=true`: `tools/compare-ref --all`
    `IDENTICAL` for all 17 cases, `tools/compare-resume --all` `IDENTICAL`
    for both, so the cache never disagreed with the scan. With the normal
    debug build: `IDENTICAL` for all 17.
  - **Measured: 1147 cycles per instruction** (from 3003), 2.3 times the
    baseline. The profile after it: `FindHost` 43 %,
    `ctemplate` 16 %, `strcmp` 12 %, `FetchDecode` 6 %, `TimeSlice` 4 %,
    `AllocThrdAnaEvent` 3 %. The cache misses often enough that `FindHost`
    still leads, so step 2 (the owner map) follows.
- **Step 2, the owner map** (new `tierra/hostmap.c`), in place of the cache
  of step 1. `hmap[slot]` holds the cell that owns each soup slot, with
  adult or daughter memory, or "free", and `WhoIs` looks the owner up
  instead of walking the slicer queue.
  - Only cells in the slicer queue own slots, because `FindHost` sees only
    those, and a region is marked only up to `SoupSize`, because
    `FindHost` does not wrap. The answer for a free slot is `ce` with type
    0, as from `FindHost`. An address outside the soup still goes to
    `FindHost`.
  - **Kept up to date per cell:** `HostMapSync` takes back a cell's old
    marks and sets its current ones. It is called where `mm` or `md`
    changes (`mal`, the `divide` paths, inoculation), `HostMapQueue` where
    a cell enters or leaves the slicer queue and at the end of
    `InitCell`, and `HostMapRebuild` after the cells are loaded from a
    checkpoint. The map is 4 bytes per slot (240 KB for 60,000 slots).
  - **Checks.** With `-Dhostcheck=true`, which now compares every lookup
    with the full scan: `tools/compare-ref --all` `IDENTICAL` for all 17,
    `tools/compare-resume --all` `IDENTICAL` for both. With the normal
    debug build: `IDENTICAL` for all 17.
  - **Measured: 654 cycles per instruction** (from 1147), 3.4 times the
    baseline. The profile after it: `ctemplate` 27 %, `strcmp` 22 %, `FetchDecode`
    9 %, `TimeSlice` 8 %, `AllocThrdAnaEvent` 4 %, `WhoIs` 3 %,
    `HostMapFind` 1 %. `FindHost` no longer shows.
- **Step 3, skip work nobody reads** (done after step 6b, `tierra.c`).
  - **Thread analysis calls.** `TimeSlice` called `AllocThrdAnaEvent` and
    `ThrdAnaDatColl` after every instruction (4 % and 3 % of the profile).
    Both do nothing unless `GeneBnker` and `ThreadAnalysis` are on:
    `ThrdAnaCollTst` returns 0 without side effects then, and
    `ChkInclEvntList`, which `AllocThrdAnaEvent` asks first, has none.
    `TimeSlice` now calls them only when both are on, tested per
    instruction because the menu can change either at run time.
  - **The lazy foreign-cell lookup is declined.** `FetchDecode` stores
    the `WhoIs` answer for the instruction pointer in `is.hipofst` and
    `is.hipofsttype`, and the checkpoint saves both (`checkpoint.c`).
    Computed later, after ownership may have changed, they would differ.
    With the owner map, `WhoIs` and `HostMapFind` take 6-8 % together.
  - **The profile with the genebank on and a gene definition file**, which
    step 1 asked for (R1-si1, 100 million instructions, with a
    `0095.gdf` for the ancestor): the same as without it. `GetCurGene`
    is inlined in `FetchDecode`, and `WhoIs` goes from 4.3 % to 5.9 %.
    That run first crashed in V6.02's `AddGenDef` (see "Thread analysis
    and gene definition files no longer crash").
  - **Checks:** `tools/compare-ref --all` `IDENTICAL` for all 17,
    `tools/compare-resume --all` `IDENTICAL` for both, zero warnings with
    GCC and Clang. With `ThreadAnalysis = 1` and the clock fixed
    (`tools/fixtime.c`), R1-si1 gives a genebank byte-identical to that of
    `b21ccec` with the dynamic array fix.
  - **Measured: 301 cycles per instruction** (from 347) and 10.251 MIPS
    of CPU time, 11.1 times the baseline. Per Tierra instruction: 697 x86
    instructions, 1.89 branch misses, 1.80 L1 data load misses.
- **Step 5, the template search, measured before the AVX2 version.** The
  plan's AVX2 search scans 32 slots at a time for the next nop. Counters
  in an instrumented build (R0-long, 150 million instructions) showed
  that this is not where the time goes:
  - 21.2 million searches (one per 7 instructions), 14 positions each on
    average; 97 % end within 32 positions;
  - 310 million template comparisons, more than the 300 million
    positions: almost every slot a search passes is a nop, so a
    comparison runs at nearly every position, in both directions.
  - **Declined: the template as one 8-byte word.** Comparing a position
    with one load and a mask instead of a byte loop (exact, all checks
    passed) gave 300.0 cycles per instruction against 301.3, within the
    noise: most comparisons fail at their first byte anyway. Reverted.
  - **The AVX2 scan is not built:** the scan it speeds up is short, and
    the cost is per position, not per slot skipped.
  - **Step 5c, local copies** (`instruct.c`). `ctemplate` worked directly
    on `*f`, `*b`, `*slim` and `*mode`. A store through them may alias
    `SoupSize`, `Nop0`, `Nop1` or `soup` (`*mode` is `int8_t`, which may
    alias anything), so the compiler reloaded those at every position.
    The search now works on local copies and writes them back at the
    end, before `GenExTemp`. The only caller, `adrfindtmp`, passes fields
    of `is`, which nothing called in between (`flaw`, the inline probes)
    reads or writes, so the result is the same.
    - **Checks:** `tools/compare-ref --all` `IDENTICAL` for all 17,
      `tools/compare-resume --all` `IDENTICAL` for both, ASan+UBSan
      `IDENTICAL` for R0-a, R1-si1..3 and R3, the thread analysis run
      byte-identical, zero warnings with GCC and Clang.
    - **Measured: 289 cycles per instruction** (from 301; the five runs
      lie within 0.4 %), 10.768 MIPS of CPU time, 11.6 times the
      baseline; 660 x86 instructions per Tierra instruction (from 697).
- **Step 6, interpreter dispatch: declined.** The plan asks for the
  branch misses first. `perf record -e branch-misses:u` on R0-long:
  1.8 misses per Tierra instruction, 36 % of them in `ctemplate`, 11 % in
  `dec1d1s`, 6 % in `decjmp`, 6 % in `HostMapFind`, 4 % in `flaw`, and
  only 8 % in `TimeSlice` and `FetchDecode`, where the two indirect calls
  of the dispatch are: about 0.14 misses, some 3 cycles per instruction.
  Not significant, so the dispatch stays as it is.
- **Step 7, large pages: not applied**, as the plan says, at the default
  60,000-slot soup: the soup and the owner map (300 KB together) fit in
  the 4 MB L3, and last-level cache misses are 0.01 per instruction.
- **Step 4, mnemonics as numbers.** 47 run-time comparisons of an
  instruction's mnemonic with a string (`strcmp` against "call", "divide",
  "surf", ...) in `TimeSlice` (`tierra.c`), the decoders (`decode.c`),
  `instruct.c` and the thread analysis (`thrdana.c`, which compares on
  every instruction even with thread analysis off) become integer
  comparisons.
  - `enum MnId` (`tierra.h`) names the 20 mnemonics that are compared,
    and `GetAMap` sets the new `InstDef.mnid` from the mnemonic text
    (`MnLookup`, `genio.c`) on both of its paths; every other mnemonic is
    `MN_OTHER`. `InstDef` is not in the checkpoint or any data file.
  - The tools (`genio.c`, `arg.c`, `threadtree.c`) keep their few
    comparisons, which are not on the instruction path.
  - **Correction (found later in Phase 3b).** The script that rewrote
    `!(x != MN_y)` as `x == MN_y` also matched across parentheses at one
    site, the event filter of `AllocThrdAnaEvent` (`thrdana.c`): V6.02's
    `!((surf || surff) && !oi32a)` became `((!surf || surff) && !oi32a)`.
    The two differ only for `surf` and `surff`, or when `is.oi32a` is not
    0, and only with thread analysis on, so no gate could see it. A second
    conversion of the step's input with a correct rewrite, compared with
    the committed files, found no other site. The condition is restored.
    - **Check:** R1-si1 with `ThreadAnalysis = 1` and a gene definition
      file, 5 million instructions, with the clock fixed by
      `tools/fixtime.c`: the genebank of the current build is
      byte-identical to that of `b21ccec` (before step 4) with only the
      dynamic array fix applied. With the faulty condition it is also
      identical, since that run has no `surf` or `surff` with
      `is.oi32a` set.
  - **Checks:** `tools/compare-ref --all` `IDENTICAL` for all 17,
    `tools/compare-resume --all` `IDENTICAL` for both, zero warnings with
    GCC and Clang, `admo` test passes.
  - **Measured: 509 cycles per instruction** (from 654), 3.9 times the
    baseline. The profile after it: `ctemplate`
    35 %, `FetchDecode` 11 %, `TimeSlice` 11 %, `WhoIs` 4 %, `dec1d1s` 3 %,
    `decjmp` 3 %, `AllocThrdAnaEvent` 3 %. `strcmp` no longer shows.
- **Step 5, `ctemplate` without division** (`instruct.c`). The template
  search wrapped every address step with `ad()`, a `%` by the run-time
  `SoupSize`, and the template comparison did two more per instruction
  compared. No vector code was needed.
  - `ad_inc` and `ad_dec` step an address that is inside the soup without
    a division and fall back to `ad()` anywhere else, so each returns
    exactly `ad(x + 1)` or `ad(x - 1)`. `tmatch` compares the template
    with direct indexes when neither range wraps, and with `ad()` as
    before when one does.
  - The read-protection path (`READPROT`, off in `configur.h`) keeps the
    old loop.
  - **Checks:** `tools/compare-ref --all` `IDENTICAL` for all 17,
    `tools/compare-resume --all` `IDENTICAL` for both, ASan+UBSan (Clang)
    `IDENTICAL` for R0-a, R1-si1..3 and R3 with no report, zero warnings
    with GCC and Clang.
  - **Measured: 433 cycles per instruction** (from 509), 4.3 times the
    baseline. The profile after it: `ctemplate` 22 %, `TimeSlice` 14 %,
    `FetchDecode` 14 %, `WhoIs` 5 %, `dec1d1s` 4 %, `decjmp` 4 %,
    `AllocThrdAnaEvent` 3 %.
- **Step 6a, no division in the interpreter loop** (`tierra.h`,
  `tierra.c`). `perf annotate` put the hot spots of `TimeSlice` and
  `FetchDecode` on two divisions: `ad()` in `IncrementIp` (39 % of
  `TimeSlice`) and `soup[ip] % InstNum` (32 % of `FetchDecode`).
  - `ad(A)` returns an address already in `[0, SoupSize)` as it is,
    which is what the division gives there, and divides only otherwise.
    It stays a macro, so the value and the type are those of the old
    expression for every argument type. All 96 uses were checked: no
    argument has side effects, so evaluating it once more changes
    nothing.
  - `FetchDecode` takes `% InstNum` only for an opcode outside
    `[0, InstNum)`.
  - This is not the dispatch step of the plan (step 6 proper), which
    starts from the `branch-misses` count.
  - **Checks:** `tools/compare-ref --all` `IDENTICAL` for all 17,
    `tools/compare-resume --all` `IDENTICAL` for both, ASan+UBSan
    `IDENTICAL` for R0-a, R1-si1..3 and R3 with no report, zero warnings
    with GCC and Clang.
  - **Measured: 377 cycles per instruction** (from 433), 4.8 times the
    baseline in CPU time.
- **Step 6b, no signal masking without the audio server**
  (`portable.c`). From step 6a on, `cyc` and `cpu` disagreed: 15 % of the
  process time was system time. `strace -c` on R0-a counted 4.27 million
  `rt_sigprocmask` calls in 20 million instructions, 98.6 % of the system
  time. `strace -k` showed where they came from: `TSigBlock` and
  `TSigRelease` around `tfree`, mostly the `tfree(NULL)` that
  `CellMutBookeep` does after every `movii`, and around `tcalloc` in
  `divide`.
  - `SIGBLOCK` (`configur.h`) blocks SIGIO and SIGINT around about 100
    heap, stdio, clock and file calls, so that a handler cannot run in
    the middle of one. Only the audio server needs that: `TieSigIO`
    calls `AcceptClient` with `TIEAUDIO` and does nothing without it,
    and `T_sig_int` only sets `TC_Menu`.
  - Without `TIEAUDIO`, `TSigBlock` and `TSigRelease` leave the mask
    alone. With `-Dtieaudio=true` they block as before.
  - **Checks:** `strace -c` on R0-a: no `rt_sigprocmask`, system time
    from 7.9 s to about 0.06 s. `tools/compare-ref --all` `IDENTICAL` for
    all 17, `tools/compare-resume --all` `IDENTICAL` for both, ASan+UBSan
    `IDENTICAL` for R0-a, R1-si1..3 and R3, zero warnings with GCC and
    Clang. The audio build (`-Dtieaudio=true`) on R0-a and R1-si1: every
    output identical to the reference except `soup_out`, which lists its
    three audio parameters (`AudioPopThresh`, `AudioPort`,
    `AudConnProcFreq`), as it always did.
  - **Measured: 347 cycles per instruction** (from 377) and **8.642
    MIPS of CPU time** (from 4.409), 9.3 times the baseline.

## Observer interface (Phase 4)

The simulator can be watched and paused from another process, without
changing the run. Protocol and use: `docs/observer.md`.

- **`tierra si --observe[=PATH]`** opens a Unix-domain `SOCK_SEQPACKET`
  socket, by default `$XDG_RUNTIME_DIR/tierra/<pid>.sock`
  (`tierra/observer.c`). The flag is taken out of the command line first
  (`ObsArgs`), so the rest of it means what it meant before.
- **Serving, in the simulator's only thread.** `life` calls `ObsTick`
  before every slice. It returns at once without `--observe`; with it, it
  touches the socket every 100,000 instructions, or at every slice while
  paused. Reading the state for a snapshot calls nothing with side
  effects: no RNG, no genebank on disk, no allocator of the simulator.
- **Wire format** (`tierra/observer_proto.h`): a 12-byte header (`TOBS`,
  version, type, length), little-endian fields written one by one, bulk
  data as plain arrays. Snapshots: the soup map (a genotype per slot,
  through a dictionary in the same frame, daughter memory marked), the
  cell table, the genotype table, the report statistics and a genotype's
  genome as opcodes, decoded with the mnemonic table that `HELLO`
  carries. Each frame carries its id and the `InstExe` of the snapshot,
  and is sent in chunks of 16 KB.
- **Flow control.** Per client, a queue of 4 frames: when full, the oldest
  frame not yet started is dropped whole, and the next frame states how
  many were dropped. Command replies have their own queue of 64, sent
  first and never dropped; if it overflows, the client is disconnected.
  Sends never block.
- **Commands:** pause, resume, step N instructions (to the next slice
  boundary after N), and save through `WriteSoup(0)`, the menu's save.
  Each is written to `tierra.log`.
- **`tierra-observe`** (`tierra/tierra-observe.c`): the headless client,
  with `--dump`, `--record FILE` (the packets unchanged, the replay format
  for Phase 5), `--stall`, `--cmd` and `--genome`.
- **`tools/compare-observe`**, gate G5: every soup case with no client,
  with a client that reads as fast as the simulator answers, and with one
  that asks every 10 ms and never reads, each compared with the G1
  reference. `tools/ref-run -e ARG` passes the extra argument.
- **Checks.**
  - G5: `IDENTICAL` for all 16 soup cases in all three runs; the reading
    client received 260 to 4,960 frames per case.
  - G5 under ASan+UBSan (R0-a, R1-si1): `IDENTICAL`, no report.
  - Dropping: 50 requests and 2 s without reading gave 4 frames, the
    first stating 46 dropped.
  - By hand on R0-long: the four frames of a round share their `InstExe`;
    two snapshots while paused are the same; `step 1000000` stopped after
    1,000,044 instructions; the genome of `0078aag` decodes; the commands
    are in `tierra.log`.
  - `tools/compare-ref --all` `IDENTICAL` for all 17,
    `tools/compare-resume --all` `IDENTICAL` for both, zero warnings with
    GCC and Clang, and `tools/bench` R0-long unchanged (288.9 cycles per
    instruction) with the observer built in and off.
- **Not built:** shared memory with a seqlock, the plan's fallback, which
  waits for a measurement showing that socket snapshots are too slow.

## GUI (Phase 5)

`tierra-gui`, a GTK 4 and libadwaita program in C23 (`gui/`), watches a
run live, replays a recording, or opens the genebank of a finished run.
It only observes. Use: `docs/gui.md`.

- **Build:** Meson option `gui` (a feature, `auto` by default): built when
  GTK 4.14+ and libadwaita 1.5+ are found. On H1 it builds with GTK 4.22.5
  and libadwaita 1.9.4, with no warning under GCC and Clang, also with
  `-Dwerror=true`.
- **Data** (`gui/model.c`): observer frames from a socket (rounds at most
  10 times a second) or from a recording, which is mapped and assembled
  frame by frame only when shown; or, for a genebank directory, `arg x`
  run on copies of the archives in a temporary directory, plus the last
  report of `tierra.log`.
- **Views** (`gui/views.c`, `gui/main.c`): the soup map as a texture
  scaled without smoothing (colour by genotype or size, daughter memory
  darker, hover for the cell, click to select); population by size over
  time as a heatmap; the genotype table (`GtkColumnView`, sortable); the
  genome next to its parent, with templates, their complement targets and
  the lines without counterpart (an LCS) marked; pause, step and the
  speed; a timeline for recordings.
- **`--screenshot FILE`** renders the window into a PNG and quits, so the
  GUI can be tested headless with `GDK_BACKEND=broadway`.
- **Observer changes found by the GUI:**
  - `tierra-observe --record` also asks for the genome of every genotype
    and parent it sees, at most 32 with each genotype table, so that
    replays show genomes.
  - The simulator now tries to send a reply after every request it
    handles. Before, a client asking for some hundred genomes at once got
    more than 64 error replies queued in one poll and was disconnected,
    though it was reading.
  - `tierra-observe` waits for the socket except with `--stall`, and no
    longer counts a request the socket did not take.
- **Checks.** Headless screenshots (Broadway) of each mode on R0-long and
  R1-si1, looked at: replay (148 million instructions, 107 rounds, 1,178
  genomes recorded), a selected genotype against its parent, live
  (running at 9.7 MIPS with the GUI asking 10 times a second), and a
  genebank directory. The same three modes under ASan+UBSan: no report.
  `tools/compare-ref --all` `IDENTICAL` for all 17,
  `tools/compare-resume --all` `IDENTICAL` for both, and
  `tools/compare-observe --all` (G5) `IDENTICAL` for all 16 soup cases in
  all three runs, also under ASan+UBSan for R0-a and R1-si1.
- **Not done:** the phylogeny view (plan item 7, "later"), and a soup map
  for a finished run, which would need the soup from its checkpoint.

## Documentation and release (Phase 6)

- **README** rewritten for this branch: it says first that this is an
  altered version of V6.02, gives the credits from `Tierra.doc`, a summary
  of the license, links to the original source and the `v6.02-original`
  branch, what the branch changes, and how to build and run it, the
  observer and the GUI included. The upstream repository's build badge is
  gone: it reported a build this branch no longer has.
- **License notices.** Every source file of V6.02 keeps its notice as it
  was. The new source files of the fork (`gui/`, `tierra/observer_proto.h`,
  `tierra/tierra-observe.c`, `tests/test_admo.c`, `tools/fixtime.c`,
  `tools/xdr-check.c`) now say that they are distributed under the terms
  of the Tierra license in `tierra/license.h`, as the whole fork is; the
  other new files include `license.h` already. They claim no copyright of
  Ray's.
- **The MS-DOS and Windows files that no build used are removed**, left
  for this phase in Phase 2c: the Borland projects and makefiles
  (`arg.mak`, `arg.prj`, `tierra.mak`, `tierra.prj`), the DOS scripts
  (`clr*.bat`, `cclr*.bat`, whose Unix versions `clr*` and `cclr*` stay,
  and `djgpp.bat`), and the Windows screen saver `TieScrnSvr.cpp`. They
  remain on `v6.02-original`.
- **First release (D12): the release gates**, run from a clean clone of
  `4a6cbc3` with new build directories (`build/release-chain.sh`,
  `build/release-gates2.sh`, local):
  - G3: GCC and Clang, debug and release, `-Dwerror=true`: no warning.
  - G0 and G1: `tools/compare-ref --all` twice, `IDENTICAL` for all 17
    cases both times.
  - GR: `tools/compare-resume --all`, `IDENTICAL` for both cases.
  - G2: `tools/xdr-check` on the 229 archives of the gate runs: the
    vectors identical and every archive round-trips. `tools/arg-compare`
    of the Phase 2b `arg` (libtirpc) and the release `arg`: 52 identical,
    and one intended difference: the old `arg` writes an archive from the
    diploid `gb7/0085aaa.tie`, which the release `arg` refuses with error
    615 since Phase 3 (step 5, above), because with `PLOIDY=1` that
    archive is broken.
  - G4: the `admo` test passes; ASan+UBSan and MSan (Clang) `IDENTICAL`
    without a report for R0-a, R1 `si1`-`si3` and R3.
  - G5: `tools/compare-observe --all`, `IDENTICAL` for all 16 soup cases
    in all three runs.
  - The first attempt stopped after G3: the script passed the sanitizer
    flags to Meson joined by a comma, and both sanitizer builds failed to
    configure. The second script built them as the earlier phases did.

## Multiple soups (Phase 7, model 7a)

Several soups run side by side on one machine and exchange creatures,
deterministically; this replaces network Tierra. Use: `docs/multisoup.md`.

- **`tierra-multi CONFIG`** (`tierra/tierra-multi.c`) creates a POSIX
  shared memory segment (`tierra/multisoup.h`), starts one `tierra` per
  soup in its own directory with `--soup=I --shm=NAME`, optionally pinned
  to a CPU and with an observer socket, waits for all, and reports each
  soup's status and migrants. A soup that ends early stops the run.
- **In the simulator** (`tierra/multisoup.c`), all inactive without
  `--soup`, so a single soup runs exactly as before:
  - the seed comes from the run seed and the soup index (`GetSoup`);
  - the run is a number of epochs, each the soup's instruction budget,
    ended at the next slice boundary, then a process-shared barrier
    (`life`);
  - island migration: at `divide`, mode 2, with probability 1 in
    `migrate` the daughter's memory goes to a linked soup's mailbox and
    the cell is reaped with the new reason `REAP_MIGRATE`, next to V6.02's
    `EjectRate`;
  - after the barrier, the immigrants are inserted by source soup and
    sending order, where the soup's RNG chooses (`Inject`, the widest
    tolerance `MemAlloc` accepts), the reaper making room if needed.
- **`tools/compare-multi`**, gate G7: SOUPS copies of a reference case run
  pinned, again, pinned in reverse and unpinned; every soup must be
  identical to the first run (`tools/ref-hash`). **`tools/merge-genebanks`**
  (P7-4) combines the soups' genebanks into one table by a hash of each
  genome's opcodes.
- **Found on the way:** `MemAlloc` refuses a tolerance of `SoupSize`
  (error 905), so immigrants use `SoupSize - 1`; and `tierra-multi`
  resolves a relative `-t` path before the soups change directory.
- **Checks.**
  - G7 on R0-a, 1,000 epochs of 10,000 instructions: 2 soups in a ring
    (CPUs 0 and 2), 6 of 6 `IDENTICAL`, with 127 and 140 migrants; 4 soups
    fully linked on all four threads, 12 of 12 `IDENTICAL`, 639 migrants
    sent and 639 received.
  - Two soups under ASan+UBSan, 50 epochs: no report, migrants matching
    in both directions.
  - Single soup: `tools/compare-ref --all` `IDENTICAL` for all 17,
    `tools/compare-resume --all` `IDENTICAL` for both. No warnings with
    GCC and Clang, also with `-Dwerror=true`.
  - `tools/merge-genebanks` on the four G7 soups: 755 distinct genomes,
    the ancestor in all four, 22 more in two to four soups.
  - **Throughput** (release build, 50 million instructions per soup, wall
    time with start-up): one soup 10.6 MIPS; two soups on the two
    physical cores 17.8 MIPS together (8.9 each); four soups on all four
    threads 18.8 MIPS together. Hyperthreading adds about 6 % for this
    interpreter.
- **Not done:** model 7b (the network instruction set), the multi-soup
  views of the GUI, and resuming a multi-soup run.

## Sound, modernized (Phase 8, first part)

The audio path of V6.02 (D3) is modernized; the mapping to tonewheel91 is
not designed yet (plan, Phase 8).

- **The audio server no longer slows the simulator.** The SIGIO handler
  `TieSigIO` called `AcceptClient` inside the handler, which is why every
  allocation, stdio and clock call masked signals, and `TimeSlice` checked
  the clock after every instruction. Now the handler only sets
  `TieAudPending`, and `life` accepts a new audio client before a slice,
  on that flag or every `AudConnProcFreq` seconds (`time`). No handler
  needs masked signals any more, so `TSigBlock` and `TSigRelease` leave
  the mask alone in every build. A release build with `-Dtieaudio=true`
  runs R0-long at 296 cycles per instruction (10.46 MIPS of CPU time),
  against 289 without the audio server; before, it was several times
  slower.
- **The event stream is an observer message.** `rambank.c` reports every
  population change of a size class to the observer as it does to the
  audio server (`ObsSizePop`). A client that subscribes (`SUB_SIZEPOP`)
  gets one `SIZEPOP` frame per poll with the sizes that changed and their
  populations (`docs/observer.md`); `tierra-observe -w sizepop` prints
  them. Without a subscriber the call returns at once.
- **`tieaudcl` plays through ALSA** instead of OSS `/dev/dsp`, which a stock
  Fedora system does not have: the same 8-bit mono samples, periods and
  buffer length, written with `snd_pcm_writei` and recovering from
  underruns. `TIEAUDCL_DEVICE` chooses the ALSA device (default
  `default`).
- **Checks.** `tools/compare-ref --all` `IDENTICAL` for all 17,
  `tools/compare-resume --all` `IDENTICAL` for both, `tools/compare-observe
  --all` (G5) `IDENTICAL` for all 16 soup cases in all three runs; the
  audio build on R0-a and R1-si1 identical except its three audio
  parameters in `soup_out`, as before. `tieaudcl` connected to the audio
  build's server on R1-si1, played into the ALSA `null` device until the
  run ended, and closed cleanly. `tierra-observe -w stats,sizepop` on
  R1-si1 received one `SIZEPOP` frame per poll. No warnings with GCC and
  Clang, also with `-Dwerror=true`.

## Sound: the MIDI bridge (Phase 8, first proposal)

- **`tierra-midi`** (`tierra/tierra-midi.c`, built when ALSA is found)
  reads a simulator through the observer (`SIZEPOP` and `STATS`) and plays
  it on an ALSA sequencer port: the host size as one held note (12
  semitones per doubling, C3 at 80), the rest as pitch bend, activity as
  channel pressure, the parasite share as mod wheel, and parasite share,
  diversity, fullness, activity and takeovers on the five Mamut macros
  (CC16-20 for patchlab, CC109-113 with `--profile ma3`). `--dry-run`
  prints the events. A first proposal at the user's request, to be judged
  by ear; `docs/sound.md` has the table.
- **Checks:** a dry run on R0-long; a run through the ALSA sequencer to
  `Midi Through`, read back with `aseqdump` (222 events in 4 s); `SIGTERM`
  with the simulator paused releases the note and sends CC123 at once (no
  `SA_RESTART`). No warnings with GCC and Clang, also with
  `-Dwerror=true`. Not listened to yet.

## Multiple soups: the network instructions (Phase 7, model 7b)

- **Ray's network instructions on the multi-soup transport**
  (`tierra/multisoup.c`, `docs/multisoup.md`): `getip`, `getipp`,
  `getippf`, `surf`, `surff`, `tpings` and `tpingr`, back in the
  instruction table (`soup_in.h`) for opcode maps that name them. Soup I
  is node I + 1, and its node map is itself plus the soups it is linked
  to. `getipp` and ping replies write V6.02's 64-byte record
  (`TPingData`) into the soup, little-endian, from the state each soup
  publishes at the barrier; `surf` sends the whole cell through the
  mailboxes; a ping is answered after the next barrier with signal
  `TPINGREPTAG`. The published state is kept in two slots by epoch parity,
  so no soup changes what another senses within an epoch. Per-cell map
  cursors and pings are in a table of `multisoup.c`, reset in `InitCell`,
  so the cell layout and the checkpoint are unchanged. Without `--soup`
  the instructions only set the error flag.
- **Fixes found with it:**
  - in a multi-soup run a soup no longer stops on `DropDead` or
    `MinSpeed`, which ended its process and left the others waiting;
  - `tierra-multi` no longer calls `pthread_barrier_destroy`, which waits
    for ever once a soup has ended inside the barrier.
- **Checks:** `tools/compare-ref --all` `IDENTICAL` for all 17 (the new
  table entries change nothing for the maps in use),
  `tools/compare-resume --all` `IDENTICAL` for both, G7 on R0-a with two
  soups 6 of 6 `IDENTICAL` with the same migrants as before. Two soups of
  Ray's `gb-Net9/0960aad`, 600 epochs, pinned, again and reversed: every
  soup identical (the ping threads write `getipp` records into the soup,
  so the hashes cover the sensing path). No warnings with GCC and Clang,
  also with `-Dwerror=true`.
- **Open:** that ancestor does not reproduce here, alone or in two soups
  (one cell after 6 million instructions). It was written for a real
  network and ships its daughter with `divide` to an address, which is
  not ported; where it waits is not traced yet.

## Controlling the simulator from the GUI

At the user's request, `tierra-gui` starts and steers runs, not only
watches them (`docs/gui.md`, `docs/observer.md`).

- **New run** (+, or `tierra-gui --new CASE [--seed N]`): sets one of the
  reference setups up with `tools/ref-setup` in `runs/live/<time>`, makes
  it run until stopped with the chosen seed, starts `tierra` with the
  observer and connects. Closing the window stops a simulator it started.
- **Stop** (save and exit), **Save**, and **Parameters**: the mutation,
  slicing, reaper and genebank variables, read from the simulator, and
  any other `Name = value`.
- **Observer:** `REQ_VAR` (reply `VALUE`), `CMD_SET`, `CMD_QUIT`, error 4.
  `CMD_SET` goes through `AlterVar`, the core of the menu's "alter
  variable" split out of `GoAlter` (`frontend.c`), so the menu and the
  observer cannot differ; it is logged in `tierra.log`. `CMD_QUIT` ends
  `life`, and `main` saves and exits as at the end of any run.
  `tierra-observe` has `--set`, `--get` and `--cmd quit`.
- **Checks:** under ASan+UBSan, `--get`, `--set`, an unknown variable
  (error 4) and `--cmd quit` (exit status 0, soup saved, both commands in
  `tierra.log`); headless (`--new R0-a --seed 4242 --show-params
  --screenshot`): the run made with that seed, the Parameters dialog
  filled from the simulator, the simulator stopped with the window.
  `tools/compare-ref --all` `IDENTICAL` for all 17,
  `tools/compare-resume --all` `IDENTICAL` for both,
  `tools/compare-observe --all` `IDENTICAL` for all 48 runs. No warnings
  with GCC and Clang, also with `-Dwerror=true`.

## `ttime` reads the soup's clock (D15)

- **Runs of Ray's network ancestor could not be repeated.** Found
  analysing a three-soup run: two runs of the same setup parted after
  55-115 million instructions, also in a single plain soup; the island
  model with R0-a stayed identical. The cause is `ttime`, which put the
  wall clock in seconds into a register: descendants of `0960aad` use it,
  for instance as the time between two calls, and that depends on the
  speed and the load of the machine. With the clock pinned to any
  constant two runs stayed identical; a clock that ran faster parted from
  them at 69.4 million instructions, in one slice of one cell.
- **`ttime` now returns `InstExe.m`**, millions of instructions executed:
  about seconds on the machines of V6.02, and the same in every run
  (`docs/semantics.md`, section 4). Other wall-clock reads (the `Speed`
  statistic, genebank clock fields, `birthtime`, the CPU load limit) no
  creature can sense, and they stay.
- **Gate G7 runs a fifth time under a wall clock of one second per call**
  (`tools/fastclock.c`), and has a case `net` for the network ancestor:
  `tools/compare-multi -n 3 -e 8000 net`, about 90 million instructions in
  each soup. The four placements could not show the bug: they ran at the
  same speed.
- **Three more signed overflows** that only the network ancestor reaches,
  reported by UBSan: `offset` (`a + b * c`), the negated operand of `sub`
  (`-INT32_MIN`) and the `2s`, `2s + 1` of `split`; they wrap now, as the
  other register arithmetic does.
- **Checks:** G1 17 of 17, GR 2 of 2, G5 48 of 48, G7 R0-a 8 of 8 and G7
  net 12 of 12 `IDENTICAL`; a pinned against a fast clock, 300 of 300
  reports the same; ASan and UBSan (recovering) on the network ancestor
  for 300 million instructions: no report. No warnings with GCC and
  Clang, also with `-Dwerror=true`.

## The GUI on a wide screen, and its bugs

- **Wide layout** (from 1,800 px, measured on a 2560×1080 screen): the
  soup, the genotype table and the genome view side by side instead of
  tabs. Narrower windows keep a toggle; the side takes up to 40 %.
- **The soup map fills its space**: the grid takes the shape of the area
  instead of a fixed 3:2, with a draggable divider to the heatmap.
- **Statistics tiles** in place of the line of text, with sparklines for
  cells, genotypes and mean size (from the recording too).
- **All soups**: the maps in a grid that fills the page, each labelled
  with its colour, genotypes and speed; a taller chart and matrix.
- **Bugs.** B1: the table kept jumping to the top at each refresh. B2: a
  genome the simulator no longer holds stayed "waiting". B3: the
  population axis read "0M" in the first million instructions. B4: the
  soup map was fetched 10 times a second; a menu now sets 10, 3 (the
  default) or 1. B5: the soups of a multi-soup run were asked at
  different times, so their labels showed different epochs; now every
  soup is asked at once and the next round waits for all (or 3 s).
- **Found on the way:** a simulator the GUI started could outlive it. The
  GUI sent `quit` and closed the socket; the simulator first answered the
  requests before it, found the socket closed and dropped the client
  without reading `quit`. It now reads what a closed client sent; the GUI
  waits up to 10 s for the simulator before it terminates it; and
  `tierra-multi` passes SIGTERM, SIGINT and SIGHUP on to its soups, which
  were left running.
- Also: changing the side layout while the window was being laid out
  crashed GTK (a view stack lost a page during its transition); the side
  now shows or hides its panes instead of moving them.
- **Checks:** screenshots at 1280, 1920 and 2560 px with GTK criticals
  fatal, recorded and live, one and four soups, also with ASan and UBSan;
  six GUI runs and a SIGTERM to `tierra-multi` left no simulator running.

## Ray's network ancestor, and every soup in the GUI (Phase 7)

- **Ray's `0960aad` reproduces.** The earlier test soup took `si0`'s
  reproduction parameters; the ancestor allocates three times its size
  for the daughter and needs `si-Net`'s `MovPropThrDiv = .3`,
  `MaxCpuPerCell = 256` and `MaxMalMult = 3`, found with an instruction
  trace (every `divide` failed on the copied share). **`tools/net-setup
  DIR`** builds such a soup.
- **`divide` with an address** (model 7b, `netdivide` in the
  `tierra-multi` configuration or per soup): as in V6.02's network
  version, another node's address ships the daughter there through the
  mailboxes, 0 or the own node keeps it, a non-node makes `divide` fail,
  checked before anything changes (`MsDivideTarget`, `MsShipDaughter`).
  Off by default, so that ancestors that call `divide` with any register
  value are unchanged; `MS_MAGIC` is now "TSM2".
- **Stopping a multi-soup run:** an observer `quit` to any soup ends every
  soup at the same epoch (the request is published before the barrier),
  where before the other soups were left at the barrier.
- **For the GUI:** `tierra-multi` writes `soups.list` and takes a global
  `observe`; the observer sends a `MIGRATION` frame (migrants mailed to
  and inserted from each soup); each client's frame queue holds 8 frames.
- **`tierra-gui` shows every soup** (`--multi DIR/soups.list`, or New run
  with several soups or the network ancestor): the soups' maps side by
  side, the cells of all soups on one time axis, a matrix of migrants
  from soup to soup in the last interval; clicking a map shows that soup
  in the other views. New run takes the number of soups, the migration
  and the topology.
- **Found on the way:** a round of five requests overflowed the queue of
  four frames whenever a soup map could not go out at once; the simulator
  dropped the oldest waiting frame as the protocol says, but the GUI and
  `tierra-observe` kept waiting for it, so a soup's view froze. Clients
  now count dropped frames as answered, and the queue holds 8.
- **Checks:** two `0960aad` soups with `netdivide`, 1,000 epochs: about
  420 daughters shipped each way, identical pinned, again and reversed;
  G7 on R0-a unchanged (6 of 6); `tools/compare-ref --all` 17 of 17,
  `tools/compare-resume --all` 2 of 2, `tools/compare-observe --all` 48
  of 48 `IDENTICAL`. Headless: New run with three soups, all three maps,
  lines and matrix updated, Stop ended all three at epoch 2467. No
  warnings with GCC and Clang, also with `-Dwerror=true`.

## Observer: paused start and the end of a step

For the experiment tools, which sample a run at fixed instruction counts
(`docs/self-improvement-sketch.md`, X5; `docs/observer.md`).

- **`--observe-paused[=PATH]`** starts the observer as `--observe` does,
  with the run paused before its first slice. Before, a client could only
  pause the run where its request happened to be read, every 100,000
  instructions, so a sample point depended on timing.
- **`STEP_DONE` (`0x93`)**, sent to the client that asked for a step when
  the step ends: the request id and InstExe at the pause. Before, a client
  could not tell when a step had ended, and a request sent during the step
  was answered at the next poll, inside the step. A pause, resume, quit or
  newer step cancels the notice. Existing clients ignore the new type.
- **Gate G5** has a fourth run per case, `stepper`: the run starts paused
  and `tools/obs-sample` steps it a million instructions at a time and
  asks for genotypes and statistics at every pause. The `observer:` lines
  its commands add to `tierra.log` are removed before hashing.
- **Checks:** `tools/compare-ref --all` `IDENTICAL` for all 17,
  `tools/compare-resume --all` `IDENTICAL` for both,
  `tools/compare-observe --all` `IDENTICAL` for all 64 runs (16 of them
  stepped). No warnings with GCC and Clang, debug and release, also with
  `-Dwerror=true`.

## Experiment tools (self-improvement sketch, M0)

Milestone M0 of `docs/self-improvement-sketch.md`, described in
`exp/README.md`. The tools are new programs; the simulator is unchanged
apart from the observer above.

- `tools/assay`: competition assay of two genotypes (X5), with the
  protocol the user decided for SI-Q2 as its defaults: soup `si0`,
  50 million instructions, 20 seeds, ratios 1:1, 1:9 and 9:1, a census
  from the observer every million instructions, a two-sided sign test at
  0.05.
- `tools/lineage`: the parent tree of a genebank, with gaps, roots, the
  chains of the most populous genotypes and a clade measure (X6).
- `tools/classify`: classifier levels L0-L2 (X7): edit distance to the
  parent, behaviour alone, dependence on a host, and the class against
  the parent.
- `tools/tobs.py`, `tools/gbank.py`, `tools/soup.py`, `tools/expkit.py`:
  the observer client, the genebank reader, the soup runner with its
  census, manifests.
- **Found while building them**, both in V6.02 and kept:
  - a genotype injected into a fresh soup keeps its label only when the
    label's index is below 20 (`a_num` starts at 20, `rambank.c`); others,
    such as `0029adp`, get a new label. The tools therefore rename every
    genotype they inoculate to `aaa` or `aab` and record the original name
    and genome hash in the manifest;
  - cells spaced far apart cannot interact: a parasite 30,000 cells from
    its host does not reach the host's templates within `SearchLimit` and
    dies. The tools place inoculated cells next to each other by default.
- **Checks:** two runs of the same assay and of the same classification
  give identical census, sample and class files.

## Experiment S0 (self-improvement sketch, M1)

Plain Tierra measured, pre-registered in `exp/S0-si0/exp.toml`; results
in `exp/S0-si0/README.md`.

- **`tools/evolve`** runs a soup file with its own inoculation list and
  counts it through the observer at every census, like the assay soups.
- **`tools/s0`** runs every step of the experiment for one seed
  (evolution, replication check, lineage, classification, assays),
  resumable step by step and the assays pair by pair. **`tools/s0-report`**
  gives the measures M1-M6 per run and across runs.
- **`tools/lineage --samples`** continues chains through genotypes that
  were never saved but were alive at a census.
- **Fixes found while running it.** Tierra gives the label of a genotype
  that was not saved to a later genotype. `tools/lineage` and
  `tools/classify` took a parent by its name alone and so could take a
  later genotype for it: the census lineage closed a chain on itself when
  parent and child had the same name; the genebank lineage and the
  classifier compared a quarter to a third of all children with a later
  genotype. A parent is now only a genotype that arose before the child.
  The assay pairs did not change (`exp/S0-si0/README.md`, Corrections).

## Observer: birth events

For the full parent tree of a run, which neither the genebank nor a
census every million instructions gives (`exp/S0-si0/README.md`,
finding 5; `docs/observer.md`).

- **`SUB_BIRTHS` (`0x09`)** subscribes to **`BIRTHS` frames (kind 8)**:
  at every poll, every division, mutation of a living cell and injection
  since the last one, counted by kind, parent genotype and child
  genotype. A genotype is its size, label and origin, because labels are
  reused. These frames are never dropped: while a subscriber's queue is
  full, the simulator waits.
- **In the simulator** two calls, `ObsOrigin` and `ObsEvent`, after the
  genebank bookkeeping of a division and a mutation (`bookeep.c`) and of
  an injection (`diskbank.c`). They return at once unless a client is
  subscribed, and then only read the genebank in memory.
- **Tools.** `tools/tobs.py` collects the frames; `tools/obs-sample -B`
  writes them; `tools/soup.py` and `tools/evolve` write `births.tsv`, per
  census interval (on by default in `evolve`, `-B` turns it off);
  `tools/lineage --births` follows the chains through the births and
  writes `producers.tsv`, the parents each saved genotype's cells came
  from.
- **Gate G5**: the `stepper` run takes every `BIRTHS` frame.
- **Checks:** `tools/compare-ref --all` `IDENTICAL` for all 17,
  `tools/compare-resume --all` `IDENTICAL` for both,
  `tools/compare-observe --all` `IDENTICAL` for all 64 runs; in the 16
  `stepper` runs the client took every `BIRTHS` frame (about 20,000 to
  23,000 births each in the R0 cases). No warnings with GCC and Clang,
  debug and release, also with `-Dwerror=true`. A 30 M run of si0 gives
  the same census and genebank with and without the subscription; the
  divisions counted equal the births in `run.out` less the inoculation,
  and every genotype seen at a census has its creating event.

## Experiment infrastructure (self-improvement sketch, M2)

X2, X3, X4 and X8 of `docs/self-improvement-sketch.md`, with the S1-A
instructions and their shams (SI-Q1, SI-Q3 and SI-Q9, decided
2026-12-08). Nothing changes for a map that names no experiment
instruction, which covers every existing map.

- **Activation (SI-Q9).** `tierra/experiment.c` and `tierra/s1a.c`, always
  compiled in. `ExpInit` runs after the opcode map is read and turns the
  experiment on when the map names `movix` or `rndD`. Without that,
  nothing new draws from the simulator's RNG, writes to `soup_out` or
  adds to the checkpoint.
- **64-entry maps (X2, SI-Q3).** `tierra/gb-SI1-sham64/` and
  `tierra/gb-SI1-treat64/` each hold an `opcode.map` and the ancestor
  `0080aaa`. Slots 00-1f are set 0. Slots 20-27 duplicate set 0 slots
  02-09, and 28-3f duplicate 08-1f, as in `gb8` but without `nop`
  duplicates. S1-A puts `movix` at 20 and `rndD` at 21. The soup files
  are `tierra/si-SI1-sham64` and `tierra/si-SI1-treat64`, which are si0
  with their own `GenebankPath`.
- **Shams (X2).** A new map flag, `N`, marks the sham of an experiment
  instruction: same opcode, mnemonic, cost and stream draws, but no
  function. A sham `movix` is `movii`; a sham `rndD` makes its draw and
  sets `dx = 0`. The genome and its `.tie` text are the same in both
  maps; only the map differs. `N` on any other instruction is an error
  (622).
- **`movix` and `rndD` (`s1a.c`, sketch 9.1).**
  - `movix` decodes as `movii` (`pmovii`) and copies through `MovCopy`.
    That is the body of `movii`, split out unchanged, with an XOR mask:
    `[ax] = [bx] XOR (dx & mask)`, where the mask is the low `InstBitNum`
    bits. It counts toward `mov_daught`, and copy mutation, flaws and
    write protection apply as for `movii`. It makes no draws.
  - `rndD` sets `dx` to the high 32 bits of the next stream value, then
    sets the flags as `not0` does. It has its own decode function,
    because `dec1d` treats a leading `r` as `ret`. It makes one draw.
- **Work units (X3).** `ExpWork` adds up the cost (cycle field) of every
  executed instruction, which `TimeSlice` already charged. With an
  experiment on, `alive` counts millions of work units instead of
  instructions. With cost 1 everywhere, the two are equal. Census and
  stepping (observer) still count instructions.
- **Experiment stream (X4).** SplitMix64, seeded with the run seed (taken
  as a 32-bit unsigned value) XOR `0x5449455252415831` (`"TIERRAX1"`).
  `tools/s1a.py` computes its first value, so the tests can predict a
  mask.
- **Checkpoint (X8), version 2.**
  - With an experiment on, `core_out` ends with `"EXPR"`, `ExpWork` and
    the stream state. A checkpoint whose experiment section does not
    match the map is refused.
  - **K3, found by gate GSR.** `soup_out` keeps `AvgPop`, `Generations`,
    `RepInstEffSum` and `TimePop` only to six decimals (`%f`), so a
    resumed run went on from rounded values. GR had passed only because
    its two cases happen to round the same way. Version 2 saves the four
    at full precision after the genotype statistics and applies them over
    the `soup_out` values, as K2 did for `MaxPropPop`. A version 1
    checkpoint is still read.
- **Tools.**
  - `tools/s1a-check` is a functional check. Three variants of `0080aaa`
    (`tools/s1a.py`) run alone without mutations in both maps, and the
    soup in `core_out` must hold the expected copies:
    - sham-64: every variant breeds true;
    - treat-64: `movix` with `dx = 4` gives daughters equal to the genome
      XOR 4; `rndD` gives daughters equal to the genome XOR the predicted
      first stream value; `rndD0` (`rndD`, then `dx = 0`) breeds true.
  - `tools/compare-exp` runs gates GS0 (two runs identical) and GSR
    (resume identical). It covers four cases: sham-64 and treat-64, each
    with `0080aaa` and with `rndD0`, evolving, 20 M work units. It also
    compares the experiment section of `core_out`.
- **Checks.**
  - With the experiment code compiled in, `tools/compare-ref --all` gives
    `IDENTICAL` for all 17 cases (GS1).
  - `tools/compare-resume --all` gives `IDENTICAL` for both cases, and
    `tools/compare-observe --all` for all 64 runs.
  - `tools/compare-exp` gives `IDENTICAL` for all four cases in GS0 and
    in GSR.
  - `tools/s1a-check` passes: in treat-64 `rndD` gives the predicted
    mask, 18 for seed 20261208.
  - No warnings with GCC and Clang, debug and release, also with
    `-Dwerror=true`.
  - A version 1 checkpoint resumes, and is written again as version 2.
- **Sham-64 runs** (the M2 exit criterion). `tools/evolve` ran on
  `si-SI1-sham64` with `0080aaa`, for the five S0 seeds, 700 M each. These
  runs are local, in `runs/m2/sham64/`, with `summary.md`. All five end
  at the budget. Rerun on commit 2d3cc2d, seed 20261129 gives the same
  census, samples and births.
  - In every seed the pop-weighted mean size falls below 60 later than in
    S0's base-32 runs: after 21-34 M, against 8-25 M (medians 25 and
    14).
  - At 700 M the two configurations look alike. The mean size is
    22-29 against 21-32, and the smallest size with two cells or more is
    12 (13 once in base-32).
  - In 82-97 % of the saved genotypes, at least one instruction uses a
    slot from 20 up (4-13 % of the instructions).
  - These are descriptive numbers, not a pre-registered test. The
    sham-64 against base-32 comparison belongs in the pre-registration of
    S1 (M3).

## Experiment S1 (self-improvement sketch, M3): ancestor and tools

`exp/S1-SI1/exp.toml` (pre-registered and approved 2026-12-08) compares
treat-64 with sham-64, starting from a new ancestor. These are the
additions it needs:

- **`0080aab`**, in `tierra/gb-SI1-sham64/` and `tierra/gb-SI1-treat64/`.
  It is `0080aaa` with `movix` in the copy loop, and with `movDC` moved
  after `zero` so that `dx = 0` before the copy loop. Same size, same
  instructions in another order. It breeds true alone in both maps
  (`tools/s1a-check`).
- **Use counters (simulator).** These count `movix` executions, those
  with `dx & mask != 0`, and `rndD` executions. The shams count the same,
  so in sham-64 the second counter is how many copies a working `movix`
  would have changed. The counters are kept in the checkpoint's
  experiment section, which now begins with a count of its values
  (checkpoint version 3; version 1 and 2 files are still read). The new
  observer request `REQ_EXP` (`0x0a`) returns them in frame `EXP`
  (kind 9). `tools/tobs.py` reads it with `exp()`.
- **`tools/evolve`** writes `genomes.tsv` (the genome of every genotype a
  census sees, through the observer) and `exp.tsv` (the counters at every
  census). `-G` turns the genomes off, and `-A NAME` inoculates NAME
  alone. In a 30 M treat-64 run, the census, samples and counters are
  the same with and without `genomes.tsv` and `births.tsv`.
- **`tools/s1`** drives one configuration and seed through the steps of
  `exp.toml`. **`tools/s1-report`** gives the measures R, E1, E2 and U
  and the primary tests.
- **`tools/expstat.py`** holds the sign test, Holm, the reproduction rule
  and the reading of assay results, now shared by both reports.
  `tools/s0-report` gives byte-identical reports for all five S0 runs.

## World W, step W1: a soup of 1,000,000

The first step of world W (`docs/world-plan.md`, design in
`docs/world-sketch.md`).

- **Soup files:** `tierra/si-SI1-treat64-1M` and `tierra/si-SI1-sham64-1M`
  are the S1 soup files with `SoupSize = 1000000`, and with the
  genebank thresholds `SavThrMem` and `SavThrPop` cut from .02 to .001.
  The thresholds are shares of the soup, so this keeps the number of
  cells a genotype needs to be saved about where it was at 60,000.
- **Gate case:** `tools/compare-exp treat64-1M` runs GS0 and GSR at 1M.
  Both are IDENTICAL, and the four existing cases still are.
- **Checks at 1M** (treat-64, `0080aab`, 2 G instructions, seed
  20261209): the simulator, checkpoint and resume, the observer (the
  soup map is chunked, so its frame works at any size), `tools/evolve`,
  `tools/lineage`, `tools/assay` and the GUI (soup map, heatmap, genome
  view) all work without change. Speed was 1.36 M instructions per
  second with census every 1 M. The run took 1.1 GB on disk and lineage
  took 1 GB of memory; `docs/world-plan.md` section 8 has the numbers
  and what they mean for the pilot.

## World W, step W2: processor W, tasks and reward

World W as designed in `docs/world-sketch.md`. It is on only when the
opcode map names `inp` or `out`; every other configuration runs as
before.

- **Instructions** (`tierra/world.c`, entries in `soup_in.h`):
  - `nand`: `cx = ~(ax & bx)`, kept to `WorldBits` bits;
  - `inp`: the cell's next input into `bx`;
  - `out`: offer `cx` to the world;
  - `nopX`: a no-op that is not a template.

  `add` and `shr` are the V6.02 instructions, newly placed in the map.
  The maps `tierra/gb-W` and `gb-W-sham` (flag `N` on `out`) put them in
  slots 0x22-0x27; slots 0x00-0x21 and 0x28-0x3f are those of the S1
  maps.
- **Inputs and tasks.** Every cell gets three inputs from the experiment
  stream when `GetFreeCell` gives it a slot: at inoculation, immigration
  or division. The inputs are drawn again until they are in general
  position, so that every value `out` can earn belongs to one task only.
  `out` checks the value against nine logic functions of the inputs, with
  an echo rule and a limit of `WorldOutMax` checks per life. A task done
  counts for the cell's life.
- **Reward.** `TimeSlice` multiplies the slice by the product of the
  factors of the done tasks that the current phase rewards, capped at
  `WorldMeritMax`. The phase is `(ExpWork + WorldOffset) / WorldPeriod`;
  even phases reward set A, odd ones set B. In the sham the tasks are
  recorded and counted, but merit stays 1.
- **State and checkpoint.** The per-cell state is a side table indexed
  by cell slot, because `struct cell` is written raw into `core_out`.
  Checkpoint version 4 adds a world section before the experiment
  section. The experiment counters grow to 14 (`inp`, `out` and the
  first credit of each task); version 3 files read with the new counters
  at 0. The world variables are written to `soup_out` only with world W
  on.
- **Soup files and ancestor.**
  - `tierra/si-W`, `si-W-sham` and `si-W-static` (1M, `WorldPeriod` 0 for
    the static control).
  - `0120aaa` in both genebanks: `0080aab` with 40 `nopX` before the end
    template.
- **Checks.**
  - `tools/w-check`: 19 cases. Every task routine is credited its task
    and no other; the rules hold; and by competition the rewarded task
    takes the soup in its phase and not in the sham.
  - `tools/compare-exp` gained the world cases `W-anc`, `W-xor` and
    `W-sham-xor` (gates GW0 and GWR). They compare the world section
    too.
- **Found on the way.** Random inputs often have one's bits inside the
  other's, and then different tasks give the same value, so a cell was
  credited tasks it did not compute (5-15 % of the credits in
  `w-check`). General position removed it. Also, `movBA` is `bx = ax`,
  which the first task routines had backwards.

## Ecology E, step E1: base and the world view

The first step of ecology E (`docs/ecology-plan.md`, design in
`docs/ecology-sketch.md`). Nothing changes for maps that do not name
`divc`, `lay`, `take` or `try`.

- **`tierra/ecology.c` (new).** The mode, taken from the map: `EcoOn`
  when it names one of the four, `EcoColonies` when `divc` is not a sham,
  `EcoArtifacts` when `lay` is not; E needs world W, and a map without
  `inp` and `out` is refused. A side table of records per cell slot,
  filled at every birth (with colonies, each cell starts as a colony of
  one). The four instructions are stubs that set the error flag until
  their own step; `split` and `join` are V6.02's. `out` adds the tasks it
  credits to the colony's union (merit does not use it yet). The soup
  variables `ColonyMax` (8, 1..16), `TakeMax` (32, 1..126) and `TryMax`
  (64, 1..126), written to `soup_out` only with E on.
- **Counters.** 18 new experiment counters (32 in all), listed in
  `docs/observer.md` under `EXP`.
- **Checkpoint version 5.** With E on, an ecology section `ECOL` sits
  between the world and the experiment sections: a length, the serial
  counters and every live record. Versions 1-4 still read; an `ECOL`
  section missing or present against the map is refused.
- **Maps and soup files.** `tierra/gb-E` and `gb-E-sham`: `gb-W` with six
  duplicate slots replaced (0x2f `split`, 0x36 `try`, 0x37 `join`, 0x3a
  `take`, 0x3e `lay`, 0x3f `divc`); the sham flags `divc`, `lay`, `take`,
  `try` and `out`. Both hold `0120aaa`. `tierra/si-E` and `si-E-sham`
  are `si-W` with these genebanks and `MaxCpuPerCell = 4`.
- **Observer.** New opt-in requests: `REQ_WORLD` (frame `WORLD`: phase,
  rewarded set, cells per task, the E summary), `REQ_EMAP` (frame `EMAP`:
  every cell's memory, tasks, colony and instruction pointers, then the
  artifacts), `SUB_EVENTS` (frame `EVENTS`; nothing sends events before
  E3) and `REQ_SOUP` (frame `SOUP`: the opcodes of a stretch of the soup;
  decision ED28). `tierra-observe -w` takes `world`, `emap`, `soup` and
  `events`; `tools/tobs.py` reads all four.
- **GUI** (the GUI part of world W's W5): zoom and pan of the soup map,
  with each instruction drawn in its opcode's colour when a slot is 8 px
  or more; colouring by tasks; a World tile with the rewarded set and the
  phase; a strip of task shares under the heatmap; tasks and the
  instruction on hover. `--color` and `--zoom` for screenshots.
- **Checks.** `tools/e-check` (new): the ancestor breeds true in `gb-E`
  and `gb-E-sham` with no E counter moving, every live cell a colony of
  one in `gb-E` and none in the sham; a map with `divc` but no world W is
  refused, and so is `ColonyMax = 17`. `tools/compare-exp` gained `E-anc`
  and `E-sham-anc` (gates GE0 and GER), which compare the ecology section
  too.

## Ecology E, step E7: demo and prototype

- **`tools/e-demo`** prepares the demo soup of E7: two of each demo
  creature of `tools/egen.py` (librarian, borrower, donor, taker, tester,
  tissue, colonial creature) side by side in a soup of 1,000,000 from
  `si-E`, with the genetic operators on, `WorldPeriod` 200 M, the size
  cost of ED34 (`SizDepSlice` 1, `SlicePow` 0.8) and `WorldFactor` 1
  (ED35). `-k N` makes a multi-soup run for `tierra-multi` (a ring, 1
  daughter in 100 emigrating, soup j with `WorldOffset` j/N of the world's
  cycle); `-r BUDGET` runs it headless: one soup through `tools/soup.py`,
  or with `-k` all soups with a probe of each through its observer into
  `probe.tsv`. `-x` and `-y` override settings for all soups or one.
- **Observer: two frame queues** of up to 8 frames per client, one for
  the `EVENTS` and `SIZEPOP` streams and one for everything else. With
  one queue, a client subscribed to the events of a soup running at full
  speed lost nearly every reply to its requests: the GUI and recordings
  of the E7 demo showed no cells, genotypes or statistics after the
  start. Clients that subscribe to neither stream see no change (gate
  G5).
- **GUI, live:** the frames of a round arrive one by one and each rebuilt
  the soup map; changes are now gathered and shown every 200 ms, and the
  genotype table is rebuilt at most once a second. With three soups of
  1,000,000 the GUI fell behind within 30 M instructions before.
- **`tools/expkit.py`:** `make_si` replaces a value of several words
  (`WorldFactor`) whole; before, only the first word was replaced and the
  rest of the old value stayed on the line. The simulator reads nine
  numbers, so the runs were right, but the soup file was misleading.
- **`tools/soup.py`:** `counters='all'` writes every counter of world W
  and ecology E into `exp.tsv`; `counters=True` keeps the S1 columns.
- Decisions ED34 to ED36 (`docs/ecology-plan.md`).
- **Demo defaults (ED37):** `WorldFactor` 8 for every task, `SlicePow`
  0.9 and `WorldPeriod` 50 M, the variant that kept tasks and colonies in
  headless probes of three soups.
- **Task pools (ED38, B5)**, world W, off while `WorldInflow` is 0: each
  task has a pool that gains `WorldInflow` full bonuses per million work
  units, up to `WorldPoolMax`. A cell first credited with a task that is
  rewarded now takes min(1, pool / `WorldTakeDiv`) of a full bonus, and
  its factor for the task is 1 + (F - 1) times that share for its life;
  a colony counts each task with the largest share among its members.
  The checkpoint keeps the pools and shares in a new `WPOL` section only
  when they are on; the `WORLD` frame of the observer carries the pool
  levels (flag bit 3), shown in the tooltip of the GUI's World tile and
  in the `pool_*` columns of the e-demo probe.
- **Artifact discount (ED38, B6)**, off while `ArtDiscount` is 0 or 1:
  an instruction executed inside an artifact costs its work units and
  slice only on every `ArtDiscount`-th instruction of the soup.
- The demo uses pools 200 / 1000 / 100 and `ArtDiscount` 4; new e-check
  cases `pool-dry`, `pool-ckpt`, `art-discount` and compare-exp case
  `E-pool`; `expkit.make_si` takes variables the base soup file lacks.
  With both off every earlier run is unchanged (gates G1, GR, G5,
  GS0/GSR).
- **Fix (ecology E, since E3):** when one colony was the whole reaper
  queue, the reaper called from a member's `mal` reaped that colony with
  the executing cell; `mal` then gave the block to the dead cell and the
  memory was lost for good. A soup of the demo lost 273,646 slots and
  stopped at the first cosmic ray into them (`WhichCell() error`). With
  ecology E the reaper now reaps nothing when the only entry holds the
  executing cell, as V6.02 does for a single cell. `CheckpointRead`
  checks that every soup slot is free or in a block of a live record, and
  refuses lost memory. e-check case `colony-alone`.
- **`docs/ecology-prototype.md`:** the demo runs, what evolution kept and
  the bugs the demos found; the user accepted the prototype (ED40
  settings) on 2026-12-10.
- **`MaxCellSize` (ED39)**, off while 0: `mal` refuses a daughter larger,
  and a genetic operator at birth that would make the daughter larger is
  refused (`SharedGenOps`). The demo uses 2000 and `WorldInflow` 50 (the
  first demo's pools at 200 stayed nearly full); e-check case `cell-max`.
- **Fix (V6.02):** when the `mal` of a size-changing operator at birth
  (`SharedGenOps`) failed, the daughter was left empty (`MovOffMax` -1)
  and the next `DeletionInst` divided by 0 (SIGFPE); `CrossoverInst` and
  `CrossoverInstSamSiz` could do the same with a daughter or mate of 1.
  They now return, as the segment operators of V6.02 do. Only runs that
  crashed change. The second demo with `MaxCellSize` stopped on it after
  ~600 M; e-check case `cell-max-ops`.

## Ecology E, step E6: `try`

- **`try`** (ED10, ED15) finds the nearest complement of its template,
  the own genome included, and runs the code after it in a sandbox on
  the cell's CPU: at most `TryMax` steps, or until a `ret` at call depth
  0. Only `nop`, `not0`, `shl`, `shr`, `movdd`, `ifz`, `add` (the math
  group), `nand`, `push`, `pop`/`ret`, `adr` (jumps and address
  searches) and `call` execute; every other instruction fails without
  effect. `inp` reads through a private input pointer; `out` checks its
  value against all nine tasks without budget, credit or counters. No
  flaw is drawn and no template watched. Afterwards the CPU and the
  decode state are as before, except `cx`, the mask of the tasks the
  code offered; the cost is `1 + steps`. An entry in an artifact is a
  use. The sham, in `gb-E-sham`, runs the whole trial and returns
  `cx = 0`. Counters `EXP_TRY`, `EXP_TRYHIT`, `EXP_TRYSTEP`; event
  "trial" (kind 6) with the cell's slot, the entry, the steps, the mask
  (bit 15 the sham) and, as fifth field, the cell's address.
- **`WorldMatch`** (`world.c`): the tasks a value matches, all nine, with
  the echo rule; `WorldCheck` now uses it, with the same results.
- **`SaveFreq` with an experiment** (ED33): counts millions of work
  units, as `alive` does; the save is taken at the end of the slice that
  crosses the mark (`SaveSoup`, `tierra.c`). Gate GSR found the mismatch
  with `E-try`: the stopped leg saved at 10 M work units, the
  uninterrupted leg at 10 M instructions, and the extra save left a
  `.tmp` genebank file for a size that died out later. Without an
  experiment nothing changes.
- **GUI.** Each trial flashes a ring at the trying cell for a second,
  green when the code offered a task, white otherwise, dashed for the
  sham. A ninth tile, "Trials with a task", gives the share of the last
  ten seconds' trials whose mask was not 0 (live only).
- **Checks.** `tools/egen.py` gained a tryer per task and an echo
  (`try-NOT` ... `try-EQU`, `try-ECHO`), `try-blocked`, `try-limit`, a
  tester (`try-tester`, which takes only after a non-zero mask) and a
  decoy (`try-decoy`, an echo after a `1000`); `tools/e-check` gained
  `try-mask`, `try-blocked`, `try-limit`, `try-tester`, `try-sham`,
  `try-art` and `matrix`, and places three or more genomes side by side;
  `tools/compare-exp` gained `E-try`.
- **Found on the way.** In the tester, take's template `0111` ran into
  the jump target `1001`; the run `01111001` holds a `1100`, which the
  copy procedure's `call 0011` found, and the tester looped for ever.
  A `nopX` now separates them. And a `1000` shows wherever code is being
  written into free memory (the last `nop1` copied, then zeros) and after
  a cell whose end template `1110` is followed by free memory: about 2 %
  of the trials in `try-mask` found one and returned 0.

## Ecology E, step E5: `take`

- **`take`** (ED4, ED9, ED14, ED24) finds the nearest complement of its
  template outside the own cell and daughter, outward as `adro` does,
  and copies `min(cx, TakeMax)` instructions after it to `[ax]`, slot by
  slot under the write rule of `movii`, stopping at the first refused
  slot. `ax += n`, `cx = n`, error if `n = 0`, cost `1 + n`. The source
  is a living cell, an artifact (a use, so it moves down the reaper
  queue and shields its layer) or dead code. Copies into the daughter
  are part of her genome but do not count toward the 70 % rule of
  `divide`. The sham, in `gb-E-sham`, does everything but the writes.
  Counters `EXP_TAKE`, `EXP_TAKEN`, `EXP_TAKECELL`, `EXP_TAKEART`,
  `EXP_TAKEDEAD`; event "transfer" (kind 5) for every `take` that found
  a source, with source, destination, `n`, class, sham and the FNV-1a
  hash of the copied code.
- **Thread cost.** A `take` on a second CPU costs its cell the slice
  steps of its cost (ED20, built in E2): `thread-cost` shows it.
- **Checkpoint K4.** `AgeSum`, the sum of the ages at death in the
  current million, was saved nowhere: a run resumed after deaths in that
  million printed a wrong `aa` in `tierra.log` at its end. Gate GSR found
  it with `E-take`, whose soup is full when it is saved; no earlier case
  had deaths at that point. The sums section of `core_out` now ends with
  `AgeSum`. Checkpoint version 6; version 1-5 files still read, with
  `AgeSum` 0 as before.
- **GUI.** Each transfer draws an arc from source to destination over
  the soup map, blue from a cell, orange from an artifact, grey from
  dead code, dashed for the sham, fading in two seconds. The live GUI
  subscribes to events once it sees an `EMAP` frame.
- **Checks.** `tools/egen.py` gained the donor (`take-donor`, the NAND
  routine after a `1000`, never called), the taker (`take-copy`, which
  takes it into a landing in its daughter's prologue), `take-wild`,
  `take-short`, `take-short-ctl` and `thread-take`; `tools/e-check`
  gained `take-copy`, `take-art`, `take-dead`, `take-max`, `take-wild`,
  `take-70`, `take-self`, `take-sham` and `thread-cost`;
  `tools/compare-exp` gained `E-take`.
- **Found on the way.** `mo()` and `ad()` evaluate their argument more
  than once, so `flaw()` inside them draws more than once and can give
  a value out of range: in the first `ptake` a register pointer one
  before the CPU's registers, and heap corruption after some 15 M
  instructions. The draws now come before the macros.

## Ecology E, step E4b: the layer's gain

The E4 demo (1M soup, 777 M instructions) showed librarians paying for
`lay` without any return: they died out, while borrowers, and then
hosts that carried a copy of the library in their own genome, took the
tasks. ED29 amends ED13: the layer now gains from its artifacts while it
lives.

- **Royalty.** A task credited to a cell for an `out` executed in an
  artifact is credited to the artifact's living layer too: its own tasks
  (and so its merit) and its colony's union. A layer that runs its own
  artifact gains nothing more.
- **Shield.** Every use of an artifact also moves the living layer's
  reaper entry (its colony's, in a colony) one place down.
- **Layer identity.** Every cell record with E on gets an identity from
  a counter; an artifact keeps its layer's slot and identity, so a later
  cell in the same slot gains nothing. Each artifact counts its
  royalties (tasks) and shields.
- **Checkpoint.** The ecology section gets a tail: the identity counter,
  then per record a cell's identity, or an artifact's layer slot and
  identity, royalties and shields. Sections without the tail (written by
  E1-E4) still read: their artifacts have no layer. The reader now
  checks the section's length.
- **Observer.** `ARTIFACT` gains royalties, shields and the living
  layer's slot (plus 1, 0 when dead) before n; the GUI shows them above
  the artifact's code.
- **Checks.** `tools/e-check` gained `art-royalty`: librarians, which
  never compute NAND, are credited it; every use of an artifact whose
  layer lives shielded the layer. With the same seed, `art-call` now
  sees 307 lays where E4 saw 86.

## Ecology E, step E4: artifacts

- **`lay`** (ED13) turns the daughter block into an artifact after the
  checks of `divide`: a cell record outside `NumCells` (`ArtNum`), with
  no world inputs, colony or `RanID` draw, at the bottom of the reaper
  queue and not in the slicer queue, so not in the owner map, the
  genebank or the population statistics. The layer's copy counts are
  reset; nothing else of it changes. The sham frees the block. Counter
  `EXP_LAY`; event "laid".
- **Uses.** A CPU that enters an artifact's memory (a call, a jump, a
  return or running into it) moves the artifact one place down the
  reaper queue and sets its last use (`EXP_ARTUSE`).
- **Reaping.** An artifact the reaper takes frees its memory and keeps
  its code as dead code (`EXP_ARTREAP`, event "reaped"); no genebank
  bookkeeping, no death counted.
- **Write protection** is V6.02's: the memory of an artifact is no cell's,
  so `MemModeProt` (write bit set in every E soup file) applies to every
  cell, its layer included.
- **Loops over cell records** that compute statistics or the genebank
  (`CalcAverages`, `MkGBFromSoup`, `VerifyGB`, the genome rebuild after a
  load, the genebank reset) skip artifacts; `GetFreeCell` counts them as
  records in use.
- **Checkpoint.** The ecology section's artifact records rebuild the
  artifact map and `ArtNum`; the reader checks them against the records
  and the reaper queue.
- **Observer.** `REQ_ARTIFACT` (0x0e) answers with frame `ARTIFACT`: the
  record, the hash of the code when laid and the code. `EMAP` ends with
  the work units now.
- **GUI.** Artifacts filled and hatched in their layer's colour, more
  opaque the more recently used; serial, layer, size, uses and age on
  hover; a click shows the code next to the layer's genome.
- **Checks.** `tools/egen.py` gained a librarian (`art-lib`, which keeps
  the NAND routine encoded and decodes it with `movix` into the block it
  lays), `art-scribe` (which then tries to write its artifact) and a
  borrower (`art-borrow`); `tools/e-check` gained `art-call`,
  `art-count`, `art-life`, `art-write` and `art-sham`, which watch the
  run through the observer; `tools/tobs.py` gained `soupmap()` and
  `artifact()`; `tools/compare-exp` gained `E-art`.

## Ecology E, step E3: colonies

- **`divc`** runs `divide` (mode 2) without shipping or emigrating the
  daughter. In a colony with fewer than `ColonyMax` members she joins it:
  she enters the slicer queue but not the reaper queue, with a copy of
  her mother's registers; in a full colony she is free. The sham, in
  `gb-E-sham`, acts as `divide`. Counters `EXP_DIVC`, `EXP_DIVCJOIN`,
  `EXP_DIVCFULL`; event "joined".
- **One reaper entry per colony** (ED7, ED25): errors of any member move
  the founder's entry up by the sum of the members' error counts; `mal`
  and divisions move it down; `reaper()` walks `EcoReapLen` entries and
  skips the entry that holds the executing cell; reaping any cell of a
  colony reaps all of it, the executing cell last (`EcoReapColony`,
  `EXP_COLDEATH`, `EXP_COLDEAD`, event "colony died").
- **Laziness** (ED8, ED21): only the founder is checked; the division of
  any member resets its count.
- **Merit** (ED6): with colonies, `WorldMerit` multiplies over the
  colony's union of credited tasks.
- **Checkpoint.** The reader also checks the colonies against the
  restored queues: no member in the reaper queue, one entry per colony.
- **GUI.** A colouring "By colony" (`--color colony`), the colony under
  the pointer outlined and linked to its founder at zoom 4x and more, a
  Colonies tile, and the colony on hover.
- **Checks.** `tools/egen.py` gained four colony genomes (a role carried
  in `dx`); `tools/e-check` gained `colony-grow`, `colony-reap`,
  `colony-role`, `colony-union`, `colony-lazy`, `colony-sham` and an
  option `-c` to run a subset; `tools/compare-exp` gained `E-colony`.

## Ecology E, step E2: threads

- **`split` and `join`** (V6.02) count in `EXP_SPLIT` and `EXP_JOIN` with
  E on.
- **Slice cost.** With E on, a step of `TimeSlice` costs the largest cost
  any CPU of the cell executed in it (ED20); with one CPU, or while every
  cost is 1, this is the old rule.
- **GUI.** A tile "CPUs per cell" (the mean, and the cells with 2, 3, 4 or
  more CPUs); with E on the seven tiles go in two rows. When a slot of the
  zoomed soup map is 4 px or more, each instruction pointer is a dot.
- **`tools/egen.py` (new):** ecology E test genomes built on `0120aaa`:
  a two-thread copier after `0082aaa`, a creature whose second CPU
  computes XOR, one whose second CPU splits four times, one whose CPUs
  share inputs and `out`, and an idle-thread creature with its control.
- **Checks.** `tools/e-check` gained `thread-copy`, `thread-task`,
  `thread-max-4`, `thread-max-16`, `thread-share` and `thread-work`;
  `tools/compare-exp` gained `E-thread`. `thread-cost` needs `take` and
  moved to E5.

## Agora track, step A0: multi-soup runs with world W and ecology E

Step A0 of `docs/agora-plan.md`, and the exit of W4 of
`docs/world-plan.md`.

- **`tierra-multi` soup option `offset=N`** (AD4, D16): the soup's
  `WorldOffset` in place of the value in its `si` file. It reaches the
  soup through the shared memory (`MsShm.woffset`, `setwoffset`; the magic
  is now `TSM3`). `WorldInit` (`tierra/world.c`) takes it through
  `MsWorldOffset` (`tierra/multisoup.c`); a soup without world W ignores
  it. A negative or malformed value stops `tierra-multi`. Without
  `offset=` nothing changes.
- **`tools/e-demo -k`** writes each soup's offset both to its `si` and as
  `offset=N` on its soup line of `run.conf`.
- **`tools/compare-multi` case `eco`:** the E7 demo settings of
  `tools/e-demo -k` in soups of 100,000 (`WorldBits` 14, `WorldPeriod`
  5 M). The soups' `si` files say `WorldOffset` 0, the shifts come only as
  `offset=N`, and each soup's `soup_out` must show its own offset.
- **Checks.**
  - G7 on `eco`, 3 soups, 3,000 epochs of 10,000, 1 daughter in 5
    emigrating (`tools/compare-multi -n 3 -e 3000 -m 5 eco`): 12 of 12
    `IDENTICAL`.
    - About 47 M instructions a soup, 1,281 to 1,295 migrants each way.
    - In every soup, over the run: 29 k to 34 k splits, 2.4 k to 3.0 k
      colony joins by `divc`, 6 to 8 artifacts laid, `take` 3 to 209
      times, `try` 3 to 39 times, and all nine tasks credited.
    - The same results as with the offsets in `si`.
  - G7 on R0-a, 2 soups: 8 of 8 `IDENTICAL`.
  - G3: 8 builds, no warnings. G1: 17 `IDENTICAL`. GR: 2. G5: 64.
    GS0/GSR: 32 of 32. `s1a-check`, `w-check`, `e-check` pass.

## Agora track, step A2: the block, the mirror, the fallback search

Step A2 of `docs/agora-plan.md`, as designed in `docs/agora-sketch.md`
(AD1, AD5, AD9 to AD11). Without an `agora` line in `run.conf` nothing
changes.

- **`tierra/agora.c` (new).**
  - **The table of entries:** aid, origin, place, size, hash, uses.
  - **The block:** the last `AgoraSize` slots of every soup, kept out of
    the allocator's tree (`MemInit`, `tierra/memtree.c`).
  - **The mirror:** each entry's code in the block, with an artifact
    record marked as the agora's (`EcoAgoraRecord`, `tierra/ecology.c`).
    It is outside both queues and has no layer.
  - **Seeds:** `agora-seed NAME` enters genotypes of each soup's genebank
    at the start.
  - **The fallback search (AD5):** an index of every nop pattern of 1 to
    16 instructions in the entries, rebuilt when the entries change.
  - **The self-check:** a hash of the table and the block, published and
    compared at every barrier.
  - **The `AGOR` section** of `core_out`, before `EXPR`.
- **`tierra-multi`:** the lines `agora size=N [entries=N] [promote=N]
  [halflife=N] [floor=N] [sham]` and `agora-seed NAME` reach the soups
  through the shared memory (`MsAgora`, `aghash`; the magic is now
  `TSM4`).
- **`tierra/multisoup.c`:**
  - `AgoraConfigure` in `MsStart`;
  - `MsAgoraStart` after `GetSoup` (`tierra/tierra.c`);
  - at every barrier, the hash, the comparison and the reset of the
    epoch's uses.
- **Searches.** `ctemplate` (`tierra/instruct.c`) and E's `search`
  (`take`, `try`) look in the agora's entries when their local search
  fails: the first match by aid, then by address, wholly inside one
  entry, with the usual `flaw()`. The index is not used for templates
  longer than 16 instructions; they are matched by a scan.
- **Protection.**
  - The block is neither free nor any cell's, so `PrivWrite` refuses
    writes into it (`MemModeProt` with the write bit is required).
  - `mutate` (`tierra/operator.c`) still draws for a slot of the block
    but restores it.
  - When the soup dies, `AgoraRestore` gives the entries their records
    again (`tierra/bookeep.c`).
- **Ecology E.**
  - A use of an agora entry counts for the entry, not in the reaper
    queue.
  - Agora records are skipped by the `ECOL` section, `EcoSummary` and
    the checkpoint check.
  - `EcoArtNum` counts them for the record capacity.
- **Refusals.**
  - An agora in a resumed soup (`AgoraFresh`, set by `tsetup.c` for a
    new soup).
  - An agora in a run of one soup.
  - An agora without artifacts, or without write protection.
  - A block of half the soup or more.
  - Reading a checkpoint with `AGOR`.
- **`tools/agora-check` (new):** the cases `reach`, `mirror`, `resume`,
  `reach-off`, `reach-sham`, `block-write`, `differ`, `one-soup` and
  `no-art`.
- **`tools/compare-multi` case `agora`:** `eco` with an agora of 8,192
  slots, seeded with the library of `tools/egen.py`.
- **Checks.**
  - `agora-check`: 9 of 9 pass.
    - Borrowers about 28,000 slots from the block were credited NAND 991
      and 993 times through the fallback, with 2,072 and 2,430 uses of
      the entry.
    - Without the agora and with the sham: no NAND.
    - `take-wild` at address 0 wrote into the last 64 slots of the soup
      without the agora; with it, the block was unchanged.
  - G7 `agora`, 3 soups, 3,000 epochs, `-m 5`: 12 of 12 `IDENTICAL`.
  - G7 R0-a 8, `eco` 12.
  - G3: 8 builds, no warnings. G1: 17. GR: 2. G5: 64. GS0/GSR: 32 of 32.
  - `s1a-check`, `w-check` and `e-check` pass.

## Agora track, step A3: promotion and the quota

Step A3 of `docs/agora-plan.md` (AD2, AD3, AD6, AD8; sketch sections 7
to 9).

- **The publication** (`tierra/multisoup.h`, `MsAgPub`, one per soup and
  epoch parity). Before the barrier each soup writes there:
  - its uses of every entry in the epoch;
  - its promotions: `EcoPromote` (`tierra/ecology.c`) publishes every own
    artifact used `promote` times or more, once, in order of laying.
- **The update** (`AgoraUpdate`, `tierra/agora.c`). After the barrier
  every soup computes the same, in soup order:
  - the uses by the other soups and their decay every `halflife`
    barriers;
  - the shares, `floor + (size - N floor) u(i) / U`, in 128-bit
    integers;
  - the least-used entries of a soup over its share leave;
  - the promotions: duplicates of an entry are dropped, as is code
    larger than its soup's share; the soup's least-used entries make
    room; then first fit, with compaction when no gap fits.
  - Records and slots of entries that leave are freed (`EcoAgoraFree`).
- **`AGOR`** gains the counters of the update (promotions; dropped as
  duplicates, as too big, for no room; entries that left; compactions).
- **`tierra-multi`:** `entries` may not exceed 1,024.
- **`tools/agora-check`:** the cases `promote`, `promote-none`, `dedupe`,
  `quota`, `big` and `sham-promote`.
- **`tools/compare-multi` case `agora`** now promotes after 2 uses.
- **Checks.**
  - `agora-check`: 15 of 15 pass.
    - Soup 0's library entered the agora, and borrowers alone in soup 1
      were credited NAND 982 times through it.
    - With flaws, 36 entries were promoted and 563 copies dropped as
      duplicates.
    - In an agora of 96 slots, 75 entries left. The soup whose code the
      other used held 84 slots, its share; the other held its floor, 12.
  - G7 `agora`, 3 soups, 3,000 epochs, `-m 5`: 12 of 12 `IDENTICAL`, with
    3 promotions and 5 duplicates dropped.
  - G7 R0-a 8, `eco` 12.
  - G3: 8 builds, no warnings. G1: 17. GR: 2. G5: 64. GS0/GSR: 32 of 32.
  - `s1a-check`, `w-check` and `e-check` pass.

## Agora track, step A4: observer, GUI and demo tooling

Step A4 of `docs/agora-plan.md` (sketch section 10).

- **The observer** (`tierra/observer.c`, `docs/observer.md`):
  - `REQ_AGORA` (`0x16`) and frame `AGORA` (kind 15), built by
    `AgoraFrame` (`tierra/agora.c`): the parameters, the counters, the
    shares and every entry with this soup's uses;
  - `EMAP` lists the agora records after the work units, with aid and
    origin; `ARTIFACT` appends both after the code.
- **`tierra-observe -w ... agora`** requests and records the frame.
- **`tools/tobs.py`:** `agora()`; `emap()` and `artifact()` decode the
  marks.
- **`tierra-gui`** (`docs/gui.md`):
  - a strip under the maps of the All soups page: the block with each
    entry in its origin soup's colour, more opaque the more the other
    soups use it, a white tick while used this epoch, and each soup's
    share and the slots it fills; the same strip on the Soup page with
    one soup's uses, also in a recording;
  - on the soup map the entries are filled in their origin soup's colour
    and hatched the other way; hover and click show the entry and its
    code.
- **`tools/e-demo -k N -g ARGS`** adds the agora line; with `-r` it
  writes `agora.tsv` and `agora-entries.tsv`.
- **`tools/agora-check`:** the case `observe`.
- **Checks.**
  - `agora-check`: 16 of 16 pass. In `observe`, both soups' frames list
    the seed at the block's first address with the same parameters, and
    `ARTIFACT`, `EMAP` and `tierra-observe` show it with aid 1 and
    origin 0.
  - A 3-soup `e-demo -k 3 -g size=65536` run, live in the GUI and in a
    recording of soup a: by epoch 600 soup c had promoted two entries
    of 12 and 160 instructions.
  - G7 `agora` 12 of 12 `IDENTICAL`, R0-a 8, `eco` 12.
  - G3: 8 builds, no warnings. G1: 17. GR: 2. G5: 64. GS0/GSR: 32 of 32.
  - `s1a-check`, `w-check` and `e-check` pass.

## Agora track, step A5: the demo, and A5b: use events

Steps A5 and A5b of `docs/agora-plan.md` (AD12).

- **The A5 analysis:** `docs/agora-demo.md`. Three soups ran 2,238
  epochs, and the same run repeated headless gave the same soups,
  `AGOR` tables and counters. Two entries reached the agora, both from
  soup c, with about 1,650 uses and no effect on tasks.
- **`EVENTS` kind 7** (`tierra/ecology.c`, `docs/observer.md`): a use of
  an agora entry, with the user's genotype, its slot and the kind of
  use. It is gathered, like every event, only for a subscribed client.
- **`tools/e-demo -k -r`** reads every soup's ecology events on a
  second connection and writes `artifacts.tsv` (every local artifact:
  laid, size, reaped, uses, age) and `agora-uses.tsv` (uses by soup,
  entry, user genotype and kind).
- **The probes** (`runs/a5b-base`, `runs/a5b-p3`):
  - The baseline repeats A5 exactly; observing the events changes
    nothing.
  - Local artifacts live 7 to 9 M work units (median). About 75 % are
    never used; 2 of 302 reached 10 uses.
  - Every agora use entered the code; none was a take or a try.
  - The uses come in bursts from single genotypes within 1 to 5 M work
    units.
  - With `promote=3` five entries came from all three soups. Two
    genotypes of soup a made 6,156 of its 6,455 uses, passing through
    two adjacent entries as often as each other.
- **Checks:** G3 8 builds, no warnings; G1 17; GR 2; G5 64; GS0/GSR 32
  of 32; `s1a-check`, `w-check` and `e-check` pass; G7 R0-a 8, `eco` 12,
  `agora` 12; `agora-check` 16 of 16.

## Agora track, step A5b: `ArtUseDown` and `ArtUseOnce`

Step A5b of `docs/agora-plan.md` (AD13, AD14).

- **`ArtUseDown`** (`tierra/ecology.c`, default 1): the places a use
  moves an artifact down the reaper queue (ED13's one). It is written to
  `soup_out` only when not 1.
- **`ArtUseOnce`** (default 0; multi-soup runs only, refused otherwise):
  - a use counts once per cell, artifact or agora entry, and epoch;
  - running on from one artifact into the next is no use;
  - a repeated use does nothing: no move, no count, no shield, no event;
  - the set of pairs is cleared at every barrier (`EcoEpoch`,
    `tierra/multisoup.c`).
- **`tools/e-demo`:** `-x ArtUseDown=N`, `-x ArtUseOnce=1`.
- **`tools/agora-check`:** the cases `once` and `once-single`.
- **The probes:** `docs/agora-demo.md`, section "The supply probe".
- **Checks:** `agora-check` 18 of 18; G3 8 builds, no warnings; G1 17;
  GR 2; G5 64; GS0/GSR 32 of 32; `s1a-check`, `w-check` and `e-check`
  pass; G7 R0-a 8, `eco` 12, `agora` 12.

## Agora track, step A6: the tournament

Step A6 of `docs/agora-plan.md` (AD16-AD18), `docs/tournament-sketch.md`.

- **`tournament every=N [top=K] [copies=C] [sham]`** in `tierra-multi`'s
  configuration (`tierra/multisoup.c`, `tierra/tierra-multi.c`):
  - every N epochs each soup publishes its tasks of the round, its uses
    of the agora entries (once per cell, entry and epoch) and its top K
    genotypes;
  - all soups compute the same scores; the lowest is killed and
    reseeded with C cells of each of the highest's genotypes;
  - `sham` keeps all but the reseed;
  - each soup writes `tournament.tsv`.
- **Shared memory:** `TSM5`, with `MsTourney`, `MsTnPub` and the `top`
  boxes.
- **`REAP_TOURNAMENT`:** termination code `tourn`.
- **A fix in the whole-soup death path** (`tierra/bookeep.c`). With the
  agora, a soup that died restarted its queues at an agora record, and
  the next cell's first slice ran that record. The queues now start at
  the first free cell. Without the agora nothing changes.
- **`tools/e-demo -T`**, **`tools/agora-check`** (the `tourney-*`
  cases), and **`tools/compare-multi tournament`** (G7).
- **Checks:** `agora-check` 22 of 22; G3 8 builds, no warnings; G1 17;
  GR 2; G5 64; GS0/GSR 32 of 32; `s1a-check`, `w-check` and `e-check`
  pass; G7 R0-a 8, `eco` 12, `agora` 12, `tournament` 12.

## Agora track, step A7: RAM (part 1)

Step A7 of `docs/agora-plan.md` (AD20-AD22), `docs/ram-sketch.md`.

- **`RamSize`** (default 0): a block of that many slots before the
  agora's.
  - `lay` moves a new artifact into it (first fit).
  - When the artifact does not fit, the least recently used artifacts
    in RAM leave and die.
  - An artifact larger than RAM stays outside.
  - No cell can write RAM, and cosmic rays leave it unchanged.
- **`RamDiscount`** (default 4): an instruction in RAM costs only every
  N-th.
- **Reach (AD22):** a template search that finds nothing within its
  limit looks in RAM, then in the agora.
- **The checkpoint section `RAMC`** (only with `RamSize`): its counters
  in, out, skip and exe. `memcheck` accepts RAM's free slots.
- **`tools/ram-check`** (10 cases), **`tools/compare-multi ram`** (G7),
  and `tools/e-demo -x RamSize=N`.
- **Part 2:** `HELLO` ends with RAM's first slot and size
  (`docs/observer.md`). `tierra-gui` frames RAM with a dashed line, and
  its tooltip says "in RAM" or "RAM, free" (`docs/gui.md`).
- **Checks:** `ram-check` 10 of 10; `agora-check` 22 of 22; G3 8 builds,
  no warnings; G1 17; GR 2; G5 64; GS0/GSR 32 of 32; `s1a-check`,
  `w-check` and `e-check` pass; G7 R0-a 8, `eco` 12, `agora` 12,
  `tournament` 12, `ram` 12.

## Experiment S1-SI1: the result (M3)

All ten seed pairs of `exp/S1-SI1/exp.toml` ran: phase 1 on 2026-12-08,
and the other nine on 2026-12-12, after the user decided. The phase-1
evolution, run again with the current code, was byte-identical.
`exp/S1-SI1/README.md` reports the result:

- **Pre-registered tests:** no difference between treat-64 and sham-64
  in R (7 : 3, p 0.344), E1 (5 : 5) or E2 (6 : 4); Holm p is 1 for all
  three.
- **U, descriptive:** treat-64 changes the copy with `movix` far less
  often than the sham would have, in all 10 pairs (median 1.3 % against
  8.4 % of executions).

## S1a, the build (M4)

`docs/s1a-sketch.md`:

- **`nnx`** (`tierra/s1nn.c`), in place of `movix` at 0x20 of the
  S1a maps `tierra/gb-SI1a-{treat,sham}64`. It copies one cell through a
  network of 25 weights in the genome. It finds the weights by the
  template after it, and its sham copies faithfully.
  - The soup variables `NnxS1`, `NnxS2` and `NnxT` default to 5, 5, 4,
    calibrated (SA5), and go to `soup_out` with `nnx` in the map.
  - `nnx` reuses the S1 use counters.
  - Maps without `nnx` are unchanged.
- **The ancestor `0113aaa`:** `0080aab` with `nnx` and 25 zero weights.
  The soup files are `tierra/si-SI1a-{treat,sham}64`.
- **Tools:** `tools/nnx.py`, `tools/nnx-check` and `tools/nnx-scan`
  (the exhaustive analysis and the calibration).
- **The pilot** (`docs/s1a-sketch.md`) led to cost 1 (SA7), and to
  accepting that a cell may read its weights anywhere (SA6).
- **Where `nnx` found its weights** (SA8): four new use counters, after
  the old ones, in checkpoint version 7 (versions 5 and 6 still read), in
  the observer's `EXP` frame and in `tools/evolve -N`.
  - `tools/nnx-check source` checks them.
  - `tools/nnx-ends` reports measure N of `exp/S1a-SI1/exp.toml`.

## Data

- **`tierra/gb2/0094aaa.tie` (new).** A 6-register port of Ray's
  instruction-set-2 ancestor `0093aaa`, which is kept unchanged.
  - V6.02 has `NUMREG = 6`, and `0093aaa` assumes 4 registers. Its prologue
    `rollu` therefore rotated the start address into `fx` instead of `ax`.
    `mal` then received an address as its size, and the soup died with no
    births.
  - The port adds a `push` after the first `sub` and replaces that `rollu`
    with `pop`. The rest of the genome is unchanged. Its other rotations
    either cancel in pairs or depend only on the top of the register stack.
  - Alone and without mutations, it breeds true at size 94.
- **`tierra/si2`** now inoculates `0094aaa` instead of `0093aaa`. Comment
  lines at the top record why.

## Documentation

- `README.md`: a section on building with Fedora 44.
- `docs/modernization-plan.md`: the plan for a C23 core, a new GUI and the
  later extensions, with the Phase 0 reference results.
- `exp/README.md`: the experiment layout and the M0 tools.
