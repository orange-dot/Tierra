# Tierra
[![Build check](https://github.com/bioerrorlog/Tierra/actions/workflows/build.yml/badge.svg)](https://github.com/bioerrorlog/Tierra/actions/workflows/build.yml)


Source code of Tom Ray's artificial life model "Tierra" from http://tomray.me/tierra/source/

Tierra Simulator V6.02: Copyright (c) 1990 - 2004 Thomas S. Ray

## Versions
- Patched for Linux (Ubuntu 20.04): [main branch](https://github.com/bioerrorlog/Tierra/tree/main)
- Original v6.02: [v6.02-original branch](https://github.com/bioerrorlog/Tierra/tree/v6.02-original)

## How to run Tierra
On Linux (Ubuntu 20.04), run following commands.

WARNING: At this time, a build error occurs on Ubuntu 22.04
```sh
# Install required libraries
sudo apt update
sudo apt install -y build-essential libncurses-dev libxt-dev libxaw7-dev libtirpc-dev x11-apps

# Clone this repository
git clone https://github.com/bioerrorlog/Tierra.git

# Build Tierra
cd Tierra/tierra
./configure
make clean
make

# Generate gb (gene bank)
cd ./gb0
../arg c 0080.gen 0080aaa.tie
../arg x 0080.gen aaa
cp 0080.gen 0080gen.vir

# Execute Tierra
cd ..
HOSTNAME=localhost ./tierra si0
```

The Beagle Explorer client is part of the `main` and `v6.02-original`
branches. The `fedora-build` branch has removed it; a new GUI is planned
(see `docs/modernization-plan.md`).
For more detail, see [Tierra.doc](https://github.com/bioerrorlog/Tierra/blob/main/Tierra.doc).

### Building on Fedora 44

Newer toolchains (GCC 14+, glibc without SunRPC or `<termio.h>`) break the
plain `./configure && make` above. The `fedora-build` branch builds with
Meson instead. On Fedora 44 (GCC 16):

```sh
sudo dnf install -y gcc meson ninja-build libXt-devel libXaw-devel
CC=gcc meson setup build/meson-debug
ninja -C build/meson-debug
```

The programs are then in `build/meson-debug/tierra/`. Meson never writes
into `tierra/`.

- The default is the debug configuration (`-O0 -g`), the one the reference
  gates use. For an optimized build, use another build directory with
  `--buildtype=release -Doptimization=2` (`-O2`).
- `-Dtieaudio=true` also builds the audio server into `tierra` and the
  audio clients `tieaudcl` and `tie2pd`.
- It compiles with `-std=gnu89` and `-DSHADOW` (needed by instruction set
  1). XDR for the genebank files comes from a local codec
  (`tierra/xdr_codec.c`), so libtirpc and rpcgen are not needed.
- `libXt` and `libXaw` are for `threadtree`, the X11 thread-tree viewer.

All changes against V6.02 are listed in `CHANGES.md`. Run Tierra as in the
quick start above, with these binaries:

```sh
cd tierra/gb0
../../build/meson-debug/tierra/arg c 0080.gen 0080aaa.tie
../../build/meson-debug/tierra/arg x 0080.gen aaa
cp 0080.gen 0080gen.vir
cd ..
HOSTNAME=localhost ../build/meson-debug/tierra/tierra si0
```

## Running Tierra (Video)

[![Running Tierra - Artificial Life](https://user-images.githubusercontent.com/51422347/204118501-448ab941-a367-4b3d-b698-7aa20d6ba054.png)](https://youtu.be/X5QBazw4NF4)

## Blog post

- [Running "Tierra": Tom Ray's Artificial Life Simulation - BioErrorLog Tech Blog](https://en.bioerrorlog.work/entry/run-tierra-artificial-life)

## Reference

- http://tomray.me/tierra/source/
- https://github.com/Mortal/tierra/commit/92ff9f2a9ad76b0c08ea93cb10d2d8f539c5cbae
