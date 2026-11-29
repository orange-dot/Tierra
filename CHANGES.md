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

- `build-fedora.sh` builds V6.02 with GCC 16 and current glibc:
  `-std=gnu89`, libtirpc for XDR, configure cache values for `bool_t` and
  `enum_t`, and `compat/termio.h` for the removed `<termio.h>`. Until
  Phase 1, step 3, it also built the Beagle Explorer X11 client.
- Out-of-tree builds: `PLOIDY=N ./build-fedora.sh DIR`. Extra compiler
  flags: `EXTRA_CFLAGS=... ./build-fedora.sh DIR`.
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
      their `.x` sources, which are replaced in Phase 2c;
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
