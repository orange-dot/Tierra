# Tierra: an altered version of Tierra V6.02

**This branch (`fedora-build`) is an altered version of Tierra V6.02, not
the original.** It is a modernization of Tom Ray's artificial life
simulator: the same simulator, rebuilt for current Linux systems, with
every change listed in [`CHANGES.md`](CHANGES.md). The original source is
at <http://tomray.me/tierra/source/> and, unchanged, on the
[`v6.02-original`](https://github.com/bioerrorlog/Tierra/tree/v6.02-original)
branch.

Tierra Simulator V6.02: Copyright (c) 1990 - 2004 Thomas S. Ray

## Credits

From `Tierra.doc`, the documentation of V6.02:

- Tom Ray: the bulk of the code
- Joseph F. Hart: general programming, Linux/Unix/Windows/AmigaOS support,
  sockets, thread/tissue/genetic analysis
- Matt Jones: Mac support
- Agnes Charrel: tping code for the network version
- Tsukasa Kimezawa: early socket code for the network version
- Tooru Yoshikawa: Beagle explorer, network version
- Kurt Thearling: CM5 adaptation, parallel creatures
- Dan Pirone: frontend, crossover
- Tom Uffner: rework of the genebanker and assembler

This repository's earlier Linux patches come from
[bioerrorlog/Tierra](https://github.com/bioerrorlog/Tierra) (`main`
branch).

## License

Tierra is not open source. Its license is in
[`tierra/license.h`](tierra/license.h) and `Tierra.doc`: the source code,
documentation and executables may be copied and distributed freely and
without fees, as long as the notice is not removed or altered, nobody
tries to make money by distributing the package or by using the process
that the code creates, and nobody is prevented from copying it freely.
Altered versions must be plainly marked as such and document their
changes, which this README and `CHANGES.md` do.

The whole of this branch, including its new parts (the observer, the GUI
and the tools), is distributed under the same license. It declares no
other.

## Versions

- Original V6.02: [`v6.02-original`](https://github.com/bioerrorlog/Tierra/tree/v6.02-original)
- Patched for Ubuntu 20.04, autoconf build: [`main`](https://github.com/bioerrorlog/Tierra/tree/main)
- Modernized for current Linux, Meson build: `fedora-build` (this branch)

## What this branch changes

The plan is [`docs/modernization-plan.md`](docs/modernization-plan.md);
every change is in [`CHANGES.md`](CHANGES.md). In short:

- **The same evolution.** Every change was checked against reference runs
  of V6.02: the soup, the genebank, the log and the exit status of 17
  reference cases are bit for bit the same (`tools/compare-ref`), and so
  is a run stopped and resumed from its checkpoint (`tools/compare-resume`).
- **Scope.** The single-machine simulator and its tools. The network
  version, the Beagle Explorer client, the curses frontend and the
  MS-DOS, Windows and Mac builds are removed; they remain on
  `v6.02-original`.
- **Build.** Meson instead of autoconf, C23 instead of gnu89, a local XDR
  codec instead of libtirpc and rpcgen, no warnings with GCC and Clang,
  and no reports from AddressSanitizer, UndefinedBehaviorSanitizer and
  MemorySanitizer on the short reference cases they were run on (R0-a and
  R1 `si1`-`si3`).
- **Checkpoint.** A portable checkpoint format: a run resumes exactly where
  it stopped. V6.02's memory-dump `core_out` cannot be read; genebank
  archives (`.gen`) are compatible both ways.
- **Speed.** About 11 times faster than V6.02 on the long reference case,
  with identical results (`CHANGES.md`, Performance).
- **Multiple soups.** `tierra-multi` runs several soups side by side,
  exchanging creatures deterministically, in place of network Tierra
  ([`docs/multisoup.md`](docs/multisoup.md)).
- **Observer and GUI.** `tierra si --observe` lets other programs watch a
  run without changing it ([`docs/observer.md`](docs/observer.md)), and
  `tierra-gui` shows the soup, the population, the genotypes and their
  genomes, live, from a recording, or from the genebank of a finished run
  ([`docs/gui.md`](docs/gui.md)).
- **Fixed V6.02 crashes.** Among them, thread analysis and gene definition
  files no longer crash the simulator. Behaviour of V6.02 that is
  accidental but changes results is kept for now and written down in
  [`docs/semantics.md`](docs/semantics.md).

## Building on Fedora 44

```sh
sudo dnf install -y gcc meson ninja-build libXt-devel libXaw-devel \
    gtk4-devel libadwaita-devel
CC=gcc meson setup build/meson-debug
ninja -C build/meson-debug
```

The programs are in `build/meson-debug/tierra/` (`tierra`, `arg`,
`tierra-observe` and the analysis tools) and `build/meson-debug/gui/`
(`tierra-gui`). Meson never writes into `tierra/`.

- The default is the debug configuration (`-O0 -g`) that the reference
  gates use. For speed, use another build directory with
  `--buildtype=release -Doptimization=2`.
- `-Dgui=disabled` skips the GUI; it is built when GTK 4 and libadwaita
  are found.
- `-Dtieaudio=true` also builds the audio server into `tierra` and the
  audio clients `tieaudcl` (ALSA; `TIEAUDCL_DEVICE` chooses the device)
  and `tie2pd`.
- `libXt` and `libXaw` are for `threadtree`, the X11 thread-tree viewer.

## Running

Assemble the ancestor into a genebank, then run a soup:

```sh
cd tierra/gb0
../../build/meson-debug/tierra/arg c 0080.gen 0080aaa.tie
../../build/meson-debug/tierra/arg x 0080.gen aaa
cp 0080.gen 0080gen.vir
cd ..
HOSTNAME=localhost ../build/meson-debug/tierra/tierra si0
```

To watch it, start it with `--observe` and open the GUI:

```sh
HOSTNAME=localhost ../build/meson-debug/tierra/tierra si0 --observe &
../build/meson-debug/gui/tierra-gui --connect
```

`Tierra.doc` remains the manual for the simulator, its parameters (the
`si*` files) and its tools.

## Documentation

- [`CHANGES.md`](CHANGES.md): every change against V6.02
- [`docs/modernization-plan.md`](docs/modernization-plan.md): the plan,
  its decisions and gates
- [`docs/semantics.md`](docs/semantics.md): V6.02 behaviour kept on
  purpose
- [`docs/observer.md`](docs/observer.md): the observer protocol
- [`docs/gui.md`](docs/gui.md): `tierra-gui`
- [`docs/multisoup.md`](docs/multisoup.md): several soups on one machine
- [`docs/sound.md`](docs/sound.md): the audio server and the MIDI bridge
- `Tierra.doc`: the V6.02 manual

## From the upstream repository

### Running Tierra (video)

[![Running Tierra - Artificial Life](https://user-images.githubusercontent.com/51422347/204118501-448ab941-a367-4b3d-b698-7aa20d6ba054.png)](https://youtu.be/X5QBazw4NF4)

### Blog post

- [Running "Tierra": Tom Ray's Artificial Life Simulation - BioErrorLog Tech Blog](https://en.bioerrorlog.work/entry/run-tierra-artificial-life)

### References

- <http://tomray.me/tierra/source/>
- <https://github.com/Mortal/tierra/commit/92ff9f2a9ad76b0c08ea93cb10d2d8f539c5cbae>
