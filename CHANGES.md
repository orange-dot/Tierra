# Changes against Tierra V6.02

This repository is an **altered version** of the Tierra Simulator V6.02,
Copyright (c) 1990-2004 Thomas S. Ray. It is not the original software. The
original source is at <http://tomray.me/tierra/source/> and on the
`v6.02-original` branch. The Linux patches by bioerrorlog are on `main`.
Credits are listed in `Tierra.doc` and `tierra/license.h`.

The Tierra license requires every change to be documented. Simulator source
files (`*.c`, `*.h`) are unchanged unless an entry below says otherwise.

## Build (fedora-build branch)

- `build-fedora.sh` builds V6.02 with GCC 16 and current glibc:
  `-std=gnu89`, libtirpc for XDR, configure cache values for `bool_t` and
  `enum_t`, and `compat/termio.h` for the removed `<termio.h>`. It also
  builds the Beagle Explorer X11 client.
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
