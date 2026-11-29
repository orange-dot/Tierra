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
#
# Also builds the Beagle Explorer X11 client (Bglclnt/bgl-GUI_X11-Linux)
# from Bglclnt/Makefile.Bgl with the same compiler flags. Same rule: no
# `make clean` there either, it deletes tracked rpcgen outputs too.
set -eu
root=$(cd "$(dirname "$0")" && pwd)
cc="gcc -std=gnu89 -I$root/compat $(pkg-config --cflags libtirpc)"
tirpc_libs=$(pkg-config --libs libtirpc)

cd "$root/tierra"
ac_cv_type_bool_t=yes ac_cv_type_enum_t=yes \
CC="$cc $tirpc_libs" \
    ./configure
make -j"$(nproc)"

cd "$root/Bglclnt"
make -f Makefile.Bgl -j"$(nproc)" OS_CC="$cc" OS_LIBS="$tirpc_libs"
