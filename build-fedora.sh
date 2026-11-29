#!/bin/sh
# Local build of tierra/ on Fedora 44 (GCC 16, glibc without SunRPC/termio).
# Needs: gcc make ncurses-devel libXt-devel libXaw-devel libtirpc-devel rpcgen
#
#   -std=gnu89          K&R-era code and autoconf 2.13 tests (implicit int)
#   -I compat           <termio.h> shim, see compat/termio.h
#   tirpc               <rpc/xdr.h> and XDR routines moved out of glibc
#   ac_cv_type_*=yes    configure would otherwise add -Dbool_t=int
#                       -Denum_t=int, which clashes with tirpc typedefs
#
# Plain `make`, not `make clean`: clean deletes the tracked rpcgen outputs
# (genebank.h, tiexdrcom.h, ...) and Fedora's rpcgen regenerates them
# without upstream's #ifdef guards.
set -eu
root=$(cd "$(dirname "$0")" && pwd)
cd "$root/tierra"
ac_cv_type_bool_t=yes ac_cv_type_enum_t=yes \
CC="gcc -std=gnu89 -I$root/compat $(pkg-config --cflags libtirpc) $(pkg-config --libs libtirpc)" \
    ./configure
make -j"$(nproc)"
