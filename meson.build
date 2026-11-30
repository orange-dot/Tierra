# Meson build of Tierra (Phase 2a of docs/modernization-plan.md).
#
#   CC=gcc meson setup build/meson-debug
#   ninja -C build/meson-debug
#
# The default configuration is debug (-O0 -g), the reference build that the
# gates run. Release is -O2, not Meson's -O3:
#
#   CC=gcc meson setup --buildtype=release -Doptimization=2 build/meson-release
#
# -Dtieaudio=true adds the audio server and clients (meson_options.txt).
#
# This replaced autoconf and build-fedora.sh in Phase 2c. The code of every
# function is that of the V6.02 autoconf build (tools/func-hash), except the
# XDR codec, which tools/xdr-check compares with libtirpc.
project('tierra', 'c',
  version: '6.02',
  meson_version: '>=1.1',
  default_options: [
    'c_std=c23',          # Phase 3, step 2; V6.02 was gnu89
    'buildtype=debug',
    'warning_level=1',    # -Wall, as in the V6.02 Linux build
  ],
)

cc = meson.get_compiler('c')

# The configure checks that the sources still test. configure defines more
# (HAVE_LIB*, HAVE_SGTTY_H, HAVE_SYS_IOCTL_H, STDC_HEADERS, ...), but no
# compiled source tests them. A missing header stops the setup, as the code
# has no tested fallback for any of them.
have_headers = []
foreach h : ['crypt.h', 'dirent.h', 'fcntl.h', 'limits.h', 'stdarg.h',
             'sys/file.h', 'sys/time.h', 'sys/wait.h', 'unistd.h']
  if not cc.has_header(h)
    error('header @0@ not found'.format(h))
  endif
  have_headers += '-DHAVE_@0@=1'.format(h.underscorify().to_upper())
endforeach

add_project_arguments(
  # -std=c23 defines __STRICT_ANSI__, so glibc would hide the POSIX and BSD
  # declarations that gnu89 gave by default. This asks for exactly those.
  '-D_DEFAULT_SOURCE',
  '-DSHADOW',                    # shadow registers; si1 and gb1 need them
  '-DPLOIDY=1',                  # tierra.h stops unless PLOIDY is 1 (D10)
  '-DHAVE_TDT_FST_LST_OFSTTYP',  # also passed to rpcgen (tierra/meson.build)
  '-DTSysV',                     # V6.02 set it for linux-gnu
  have_headers,
  # AC_HEADER_TIME: <time.h> and <sys/time.h> can be included together.
  # True on every system this build supports, so not checked.
  '-DTIME_WITH_SYS_TIME=1',
  # Phase 3, step 1: no old-style definition or declaration comes back.
  # (-Wold-style-declaration is GCC's; it is added below where supported.)
  # -Wno-unused is gone (step 4): unused names are removed or marked
  # [[maybe_unused]].
  '-Wstrict-prototypes',
  '-Wold-style-definition',
  '-Wmissing-prototypes',
  '-Wvla',                       # Phase 3, step 4: no VLAs
  # No FMA contraction in any configuration (plan, Risks: floating point).
  '-ffp-contract=off',
  language: 'c',
)
add_project_arguments(cc.get_supported_arguments('-Wold-style-declaration'),
  language: 'c')

# The audio server (D3). As TIEAUDIO=yes in the former Makefile.in, the macro
# applies to every unit; tierra/meson.build adds the two audio clients.
if get_option('tieaudio')
  add_project_arguments('-DTIEAUDIO', language: 'c')
endif
# Phase 3b: check the host cache against the full scan (slow; gate runs).
if get_option('hostcheck')
  add_project_arguments('-DHOSTCHECK', language: 'c')
endif

subdir('tierra')
subdir('gui')
