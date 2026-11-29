#!/bin/sh
# Local build of tierra/ on Fedora 44 (GCC 16, glibc without SunRPC/termio).
# Needs: gcc make ncurses-devel libXt-devel libXaw-devel libtirpc-devel rpcgen
#
#   -std=gnu89          K&R-era code and autoconf 2.13 tests (implicit int)
#   -DSHADOW            shadow registers (configur.h leaves it commented out).
#                       Instruction set 1 (si1, gb1) needs it, and for the
#                       other sets the results are bit-identical to a build
#                       without it (Phase 0, 2026-11-29). This is the
#                       reference build.
#   -I compat           <termio.h> shim, see compat/termio.h
#   tirpc               <rpc/xdr.h> and XDR routines moved out of glibc
#   ac_cv_type_*=yes    configure would otherwise add -Dbool_t=int
#                       -Denum_t=int, which clashes with tirpc typedefs
#
# Plain `make`, not `make clean`: clean deletes the tracked rpcgen outputs
# (genebank.h, tiexdrcom.h, ...) and Fedora's rpcgen regenerates them
# without upstream's #ifdef guards.
#
# Usage:
#   ./build-fedora.sh              in-tree build of tierra/, PLOIDY=1
#   EXTRA_CFLAGS=... ./build-fedora.sh DIR
#                                  out-of-tree build of tierra/ only, in DIR,
#                                  from the committed tree (git archive HEAD),
#                                  with extra compiler flags, e.g. -O3 for
#                                  profiling.
#   PLOIDY=N                       is still passed to make, but only PLOIDY=1
#                                  builds: any other value stops at the guard
#                                  in tierra.h, because the diploid code was
#                                  removed (D10).
set -eu
root=$(cd "$(dirname "$0")" && pwd)
ploidy=${PLOIDY:-1}
cc="gcc -std=gnu89 -DSHADOW ${EXTRA_CFLAGS:-} -I$root/compat $(pkg-config --cflags libtirpc)"
tirpc_libs=$(pkg-config --libs libtirpc)

if [ $# -ge 1 ]; then
    out=$1
    mkdir -p "$out"
    git -C "$root" archive HEAD | tar -x -C "$out"
    cd "$out/tierra"
else
    cd "$root/tierra"
fi
ac_cv_type_bool_t=yes ac_cv_type_enum_t=yes \
CC="$cc $tirpc_libs" \
    ./configure
make -j"$(nproc)" PLOIDY="$ploidy"
