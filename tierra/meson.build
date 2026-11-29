# The simulator and its tools. Sources and per-program macros follow
# Makefile.in.
#
# Separate units (Phase 2b). Makefile.in builds tie_inc.c, arg_inc.c and
# the other *_inc.c files, unity builds that #include genio.c, portable.c,
# thrdana.c and queues.c. Here each program compiles those four files
# itself, as separate units, in the place of its *_inc.c, so every
# compilation context (-DTIERRA, -DARGTIE, ...) has its own objects. The
# *_inc.c files stay for autoconf until Phase 2c.

inc = include_directories('.')   # -I. in Makefile.in

tirpc = dependency('libtirpc')
libm = cc.find_library('m')
# Nothing calls crypt() any more. Linked as Makefile.in does, but Meson
# links with --as-needed, which drops it.
libcrypt = cc.find_library('crypt')

# rpcgen writes `#include "<input>.h"` into the .c file, with the input path
# as given. So it runs in this directory on the bare file name, as the rule
# in Makefile.in does, and writes into the build directory: the generated
# .c files then include the generated headers next to them. Meson never
# writes into tierra/. The tracked rpcgen outputs here stay for autoconf
# until Phase 2c; the sources in this directory still include those.
# rpcgen refuses to replace an existing output, hence the rm.
rpcgen = find_program('rpcgen')
sh = find_program('sh')
rpcgen_script = 'cd "$1" && rm -f "$4" && exec "$2" -DHAVE_TDT_FST_LST_OFSTTYP "$3" -o "$4" "$5"'

xdr_sources = []
foreach x : ['genebank', 'tiexdrcom']
  foreach kind : [['-h', x + '.h'], ['-c', x + '_xdr.c']]
    xdr_sources += custom_target(kind[1],
      input: x + '.x',
      output: kind[1],
      command: [sh, '-c', rpcgen_script, 'rpcgen',
                meson.current_source_dir(), rpcgen, kind[0],
                meson.current_build_dir() / kind[1], '@PLAINNAME@'],
    )
  endforeach
endforeach

# The XDR objects, compiled once with the common flags and no program macro,
# as COMOBJS in Makefile.in. The generated headers are listed as sources, so
# that ninja generates them before it compiles the .c files. pic: false keeps
# the compiler's default (PIE), as in the autoconf build.
tiexdr = static_library('tiexdr',
  xdr_sources, 'port_xdr.c',
  include_directories: inc,
  implicit_include_directories: false,
  dependencies: tirpc,
  pic: false,
)

shared = ['genio.c', 'portable.c', 'thrdana.c', 'queues.c']

# Program: sources, macros, libraries. TIEAUDIO is off, so tieaudcl and
# tie2pd are not built; tieaudsrv.c is part of tierra (D3).
x11 = [dependency('xaw7'), dependency('xt'), dependency('x11'),
       dependency('xmu')]
programs = {
  'tierra': [
    ['tierra.c', 'bookeep.c', 'diskbank.c', 'rambank.c'] + shared + [
     'decode.c', 'frontend.c', 'instruct.c', 'memalloc.c', 'memtree.c',
     'slicers.c', 'trand.c', 'tsetup.c', 'ttools.c', 'micromon.c',
     'operator.c', 'tieaudsrv.c'],
    ['-DTIERRA', '-DFRONTEND=0'], [libm, libcrypt]],
  'arg': [['arg.c'] + shared, ['-DARGTIE'], [libm]],
  'diffscan': [['diffscan.c'], ['-DDIFFSCAN', '-DANSI'], []],
  'reseq': [['reseq.c'], ['-DRESEQ', '-DANSI'], []],
  'genalign': [['genalign.c'] + shared + ['stralign.c'],
               ['-DGENALIGN'], []],
  'threadtree': [['threadtree.c'] + shared, ['-DTHREADTREE'],
                 x11 + [libm]],
  'probe': [['probe.c'] + shared, ['-DPROBE'], []],
  'soupupdtrc': [['soupupdtrc.c'] + shared, ['-DSOUPUPDTRC'], []],
}

foreach name, p : programs
  # diffscan and reseq use no XDR; Makefile.in links them without the XDR
  # objects (libtirpc came only from CC there).
  xdr = name in ['diffscan', 'reseq'] ? [] : [tiexdr]
  executable(name, p[0],
    c_args: p[1],
    include_directories: inc,
    implicit_include_directories: false,
    dependencies: [tirpc] + p[2],
    link_with: xdr,
  )
endforeach
